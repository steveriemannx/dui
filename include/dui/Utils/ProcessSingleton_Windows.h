#ifndef UI_UTILS_PROCESS_SINGLETON_WINDOWS_H_
#define UI_UTILS_PROCESS_SINGLETON_WINDOWS_H_

#include "dui/Utils/ProcessSingletonData.h"
#include "dui/Utils/StringConvert.h"

#ifdef DUI_BUILD_FOR_WIN

#include <wincrypt.h>
#include <sddl.h>
#include <userenv.h>

namespace ui
{
/** Cross-process singleton implementation (communication part, Windows implementation)
*  1. Uses a named mutex (whose name includes the current user SID) to detect whether an instance is already running.
*  2. Uses a named pipe (overlapped I/O) to pass the new process's launch arguments to the running instance.
*/
class DUI_API ProcessSingletonImpl : public ProcessSingleton
{
public:
    explicit ProcessSingletonImpl(const std::string& strAppName) :
        ProcessSingleton(strAppName)
    {
        InitializePlatformComponents();
    }

    virtual ~ProcessSingletonImpl() override
    {
        m_bRunning = false;
        CleanupPlatformComponents();
    }

protected:
    ProcessSingletonImpl(const ProcessSingleton&) = delete;
    ProcessSingletonImpl& operator=(const ProcessSingletonImpl&) = delete;

public:
    /** Initializes platform components: creates the named mutex and the cancel event used for exit monitoring
    * @note Throws std::system_error and other exceptions on creation failure, after cleaning up already-created resources
    */
    virtual void InitializePlatformComponents() override final
    {
        try {
            SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES) };
            sa.bInheritHandle = FALSE;

            // Set low integrity level
            ::ConvertStringSecurityDescriptorToSecurityDescriptorW(L"S:(ML;;NW;;;LW)", SDDL_REVISION_1, &sa.lpSecurityDescriptor, nullptr);
            std::wstring wstrMutexName = GetUserSpecificName();
            m_hMutex = ::CreateMutexW(&sa, FALSE, wstrMutexName.c_str());
            m_dwLastError = ::GetLastError();
            if (!m_hMutex) {
                ::LocalFree(sa.lpSecurityDescriptor);
                throw std::system_error(GetLastError(), std::system_category(), "CreateMutex failed");
            }
            ::LocalFree(sa.lpSecurityDescriptor);

            if (m_hCancelEvent == nullptr) {
                m_hCancelEvent = ::CreateEvent(nullptr, TRUE, FALSE, nullptr); // Manually reset cancel event
                ASSERT(m_hCancelEvent != nullptr);
                if (m_hCancelEvent) {
                    ::ResetEvent(m_hCancelEvent);
                }
            }
        }
        catch (const std::exception& /*ex*/) {
            CleanupPlatformComponents();
            throw;
        }
    }

    /** Checks whether another process is already running
    * @return Returns true if the mutex already existed (an instance is already running), otherwise false
    */
    virtual bool PlatformCheckInstance() override final
    {
        return m_dwLastError == ERROR_ALREADY_EXISTS;
    }

    /** Sends data to the already running process (via named pipe)
    * @param [in] strData Serialized protocol data
    * @return Returns true if all data was written successfully, otherwise false
    */
    virtual bool PlatformSendData(const std::string& strData) override final
    {
        try {
            std::wstring wstrPipeName = L"\\\\.\\pipe\\" + GetUserSpecificName();
            HANDLE hPipe = ::CreateFileW(wstrPipeName.c_str(),
                                        GENERIC_WRITE,
                                        0,
                                        nullptr,
                                        OPEN_EXISTING,
                                        FILE_FLAG_OVERLAPPED,
                                        nullptr);
            if (hPipe == INVALID_HANDLE_VALUE) {
                return false;
            }

            OVERLAPPED overlapped = { 0 };
            overlapped.hEvent = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
            if (overlapped.hEvent == nullptr) {
                ::CloseHandle(hPipe);
                return false;
            }

            DWORD dwWritten = 0;
            bool bSendOk = false;
            if (::WriteFile(hPipe, strData.data(), static_cast<DWORD>(strData.size()), &dwWritten, &overlapped)) {
                bSendOk = (dwWritten == static_cast<DWORD>(strData.size()));
            }
            else if (::GetLastError() == ERROR_IO_PENDING) {
                // After waiting for the asynchronous write to complete, confirm the actual result via GetOverlappedResult so a failed write is not reported as success
                ::WaitForSingleObject(overlapped.hEvent, INFINITE);
                if (::GetOverlappedResult(hPipe, &overlapped, &dwWritten, FALSE)) {
                    bSendOk = (dwWritten == static_cast<DWORD>(strData.size()));
                }
            }

            ::CloseHandle(hPipe);
            ::CloseHandle(overlapped.hEvent);
            return bSendOk;
        }
        catch (const std::exception& ex) {
            LogError("Windows send error: " + std::string(ex.what()));
            return false;
        }
    }

    /** Listens for other-process startup events: creates a named pipe in a loop, receives and parses data, and notifies the caller via callback
    */
    virtual void PlatformListen() override final
    {
        while (m_bRunning) {
            try {
                std::wstring wstrPipeName = L"\\\\.\\pipe\\" + GetUserSpecificName();
                m_hPipe = ::CreateNamedPipeW(wstrPipeName.c_str(),
                                             PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED,
                                             PIPE_TYPE_BYTE | PIPE_WAIT,
                                             PIPE_UNLIMITED_INSTANCES,
                                             ProcessSingletonData::MAX_DATA_SIZE + sizeof(ProcessSingletonData::ProtocolHeader),
                                             ProcessSingletonData::MAX_DATA_SIZE + sizeof(ProcessSingletonData::ProtocolHeader),
                                             0,
                                             nullptr);

                if (m_hPipe == INVALID_HANDLE_VALUE) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }

                OVERLAPPED overlapped = { 0 };
                overlapped.hEvent = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
                if (overlapped.hEvent == nullptr) {
                    ::CloseHandle(m_hPipe);
                    m_hPipe = INVALID_HANDLE_VALUE;
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }

                bool bConnected = true;
                if (!::ConnectNamedPipe(m_hPipe, &overlapped)) {
                    const DWORD dwConnectError = ::GetLastError();
                    if (dwConnectError == ERROR_IO_PENDING) {
                        if (!WaitForPipe(m_hPipe, overlapped, m_hCancelEvent)) {
                            bConnected = false;
                        }
                    }
                    else if (dwConnectError == ERROR_PIPE_CONNECTED) {
                        // The client connected before ConnectNamedPipe was called; this is normal and not an error
                        bConnected = true;
                    }
                    else {
                        ::CloseHandle(m_hPipe);
                        m_hPipe = INVALID_HANDLE_VALUE;
                        continue;
                    }
                }

                char pBuffer[ProcessSingletonData::MAX_DATA_SIZE + sizeof(ProcessSingletonData::ProtocolHeader)] = { 0 };
                DWORD dwRead = 0;
                bool bReadOk = false;
                if (bConnected && m_bRunning) {
                    if (::ReadFile(m_hPipe, pBuffer, sizeof(pBuffer), &dwRead, &overlapped)) {
                        bReadOk = true;
                    }
                    else if (::GetLastError() == ERROR_IO_PENDING) {
                        // With overlapped I/O, ReadFile typically returns ERROR_IO_PENDING; wait for completion and retrieve the actual bytes read.
                        // The original implementation treated this case directly as a read failure, causing parameters sent by the new process to be silently dropped
                        bReadOk = WaitForPipe(m_hPipe, overlapped, m_hCancelEvent, &dwRead);
                    }
                }
                if (bReadOk && (dwRead > 0)) {
                    try {
                        auto vecArgs = ProcessSingletonData::DeserializeData(std::string(pBuffer, dwRead));
                        OnAlreadyRunningAppRelaunch(vecArgs);
                    }
                    catch (const std::exception& ex) {
                        LogError("Invalid data received: " + std::string(ex.what()));
                    }
                }

                ::DisconnectNamedPipe(m_hPipe);
                ::CloseHandle(m_hPipe);
                ::CloseHandle(overlapped.hEvent);
                m_hPipe = INVALID_HANDLE_VALUE;
            }
            catch (const std::exception& ex) {
                LogError("Windows listener error: " + std::string(ex.what()));
            }
        }
    }
    
    /** Cleans up platform components: notifies and waits for the listener thread to exit, then closes the cancel event and mutex handles
    */
    virtual void CleanupPlatformComponents() override final
    {
        m_bRunning = false;
        if (m_hCancelEvent) {
            ::SetEvent(m_hCancelEvent);
        }        
        if (m_thListener.joinable()) {
            m_thListener.join();
        }
        if (m_hCancelEvent != nullptr) {
            ::CloseHandle(m_hCancelEvent);
            m_hCancelEvent = nullptr;
        }
        if (m_hMutex) {
            ::CloseHandle(m_hMutex);
            m_hMutex = nullptr;
        }
    }
    
private:
    /** Waits for an overlapped I/O operation to complete (also monitoring the cancel event)
    * @param [in] hPipe Named pipe handle
    * @param [in,out] overlapped Overlapped I/O structure (its hEvent is the operation completion event)
    * @param [in] hCancelEvent Cancel event handle; when signaled, cancels the current I/O operation
    * @param [out] pBytesTransferred Returns the actual number of bytes transferred; may be nullptr
    * @return Returns true if the operation completed successfully, otherwise false (cancelled or error)
    */
    bool WaitForPipe(HANDLE hPipe, OVERLAPPED& overlapped, HANDLE hCancelEvent, DWORD* pBytesTransferred = nullptr) const
    {
        HANDLE waitHandles[2] = {overlapped.hEvent, hCancelEvent};
        DWORD waitResult = ::WaitForMultipleObjects(2, waitHandles, FALSE, INFINITE);

        bool bRet = false;
        switch (waitResult) {
            case WAIT_OBJECT_0: // Connection completed or cancelled
                {
                    DWORD bytesTransferred = 0;
                    BOOL success = ::GetOverlappedResult(hPipe, &overlapped, &bytesTransferred, FALSE);
                    if (!success) {
                        // Operation cancelled or other error
                        bRet = false;
                    }
                    else {
                        // Operation succeeded
                        bRet = true;
                        if (pBytesTransferred != nullptr) {
                            *pBytesTransferred = bytesTransferred;
                        }
                    }
                    break;
                }
            case WAIT_OBJECT_0 + 1: // Cancel event signaled
                {
                    // Cancel the I/O operation
                    ::CancelIo(hPipe);

                    // Wait for the overlapped operation to complete
                    ::WaitForSingleObject(overlapped.hEvent, INFINITE);
                    DWORD error = ::GetLastError();
                    if (error == ERROR_OPERATION_ABORTED) {
                        // Confirm cancellation
                        bRet = false;
                    }
                    break;
                }
            default:
                // Handle wait error
                break;
        }
        return bRet;
    }

    /** Gets a unique name including the current user SID (used for mutex and pipe naming)
    * @return Returns a name of the form "Local\\AppName_SID" (app name converted from UTF-8 to UTF-16)
    * @throw std::system_error or std::runtime_error if obtaining the user SID fails
    */
    std::wstring GetUserSpecificName() 
    {
        HANDLE hToken = nullptr;
        if (!::OpenProcessToken(GetCurrentProcess(), TOKEN_READ, &hToken)) {
            throw std::system_error(GetLastError(), std::system_category(), "OpenProcessToken failed");
        }

        DWORD dwSize = 0;
        SECURITY_INFORMATION siRequested = OWNER_SECURITY_INFORMATION;
        ::GetUserObjectSecurity(hToken, &siRequested, nullptr, 0, &dwSize);
        if (::GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            ::CloseHandle(hToken);
            throw std::system_error(GetLastError(), std::system_category(), "GetUserObjectSecurity failed");
        }

        std::vector<BYTE> vecBuffer(dwSize);
        PSECURITY_DESCRIPTOR pSD = reinterpret_cast<PSECURITY_DESCRIPTOR>(vecBuffer.data());
        siRequested = OWNER_SECURITY_INFORMATION;
        if (!::GetUserObjectSecurity(hToken, &siRequested, pSD, dwSize, &dwSize)) {
            ::CloseHandle(hToken);
            throw std::system_error(GetLastError(), std::system_category(), "GetUserObjectSecurity failed");
        }

        PSID pSid = nullptr;
        BOOL bOwnerDefaulted = FALSE;
        if (!::GetSecurityDescriptorOwner(pSD, &pSid, &bOwnerDefaulted) || pSid == nullptr) {
            ::CloseHandle(hToken);
            throw std::runtime_error("GetSecurityDescriptorOwner failed");
        }

        LPWSTR pszSid = nullptr;
        if (!::ConvertSidToStringSidW(pSid, &pszSid)) {
            ::CloseHandle(hToken);
            throw std::system_error(GetLastError(), std::system_category(), "ConvertSidToStringSid failed");
        }

        std::wstring wstrSid(pszSid);
        ::LocalFree(pszSid);
        ::CloseHandle(hToken);

        // m_strAppName is UTF-8 encoded; convert it to UTF-16 before concatenating to prevent non-ASCII app names from becoming garbled
        return L"Local\\" + StringConvert::UTF8ToWString(m_strAppName) + L"_" + wstrSid;
    }

private:
    // Windows implementation
    HANDLE m_hMutex = nullptr;
    HANDLE m_hPipe = INVALID_HANDLE_VALUE;
    DWORD m_dwLastError = 0;
    HANDLE m_hCancelEvent = nullptr;
};

}

#endif //DUI_BUILD_FOR_WIN

#endif // UI_UTILS_PROCESS_SINGLETON_WINDOWS_H_
