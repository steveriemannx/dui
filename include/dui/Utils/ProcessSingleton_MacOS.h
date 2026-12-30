#ifndef UI_UTILS_PROCESS_SINGLETON_MACOS_H_
#define UI_UTILS_PROCESS_SINGLETON_MACOS_H_

#include "dui/Utils/ProcessSingletonData.h"

#ifdef DUI_BUILD_FOR_MACOS

#include <sys/file.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <pwd.h>
#include <libproc.h>  // macOS-specific process-related header

namespace ui
{
/** Cross-process singleton implementation (communication part, macOS implementation)
*  1. Uses a lock file in the user's temp directory (fcntl write lock) to detect whether an instance is already running;
*  2. Uses a Unix domain socket (SOCK_STREAM) to pass the new process's startup parameters to the running instance.
*/
class DUI_API ProcessSingletonImpl: public ProcessSingleton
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
    /** Initialize components: create the runtime directory and lock file, and acquire a write lock on the lock file
    * @note Returns directly without throwing if the lock is held by another process (an instance is already running); other errors throw std::system_error
    */
    virtual void InitializePlatformComponents() override final
    {
        try {
            std::string strRuntimeDir = GetUserRuntimePath();
            CreateDirectoryRecursive(strRuntimeDir);

            // macOS requires stricter temporary file paths
            std::string strLockFile = strRuntimeDir + "/" + m_strAppName + ".lock";
            
            // macOS requires unlinking an existing file first
            ::unlink(strLockFile.c_str());
            
            m_nLockFile = ::open(strLockFile.c_str(), O_RDWR | O_CREAT, 0600);
            if (m_nLockFile == -1) {
                throw std::system_error(errno, std::system_category(), "Open lock file failed");
            }

            // macOS recommends using fcntl rather than flock
            struct flock fl;
            fl.l_start = 0;
            fl.l_len = 0;
            fl.l_pid = getpid();
            fl.l_type = F_WRLCK;
            fl.l_whence = SEEK_SET;
            
            if (::fcntl(m_nLockFile, F_SETLK, &fl) == -1) {
                if (errno == EAGAIN || errno == EACCES) {
                    return;  // An instance already exists
                }
                throw std::system_error(errno, std::system_category(), "File lock failed");
            }

            // macOS requires setting file permissions explicitly
            ::fchmod(m_nLockFile, 0600);
        }
        catch (const std::exception& ex) {
            CleanupPlatformComponents();
            throw;
        }
    }

    /** Check whether another process is running
    * @return Returns true if the lock is held by another process (an instance is already running), otherwise false
    */
    virtual bool PlatformCheckInstance() override final
    {
        return errno == EAGAIN || errno == EACCES;
    }

    /** Send data to the running process (via a Unix domain socket)
    * @param [in] strData Serialized protocol data
    * @return Returns true if all data was written successfully, otherwise false (e.g., socket connection failure)
    */
    virtual bool PlatformSendData(const std::string& strData) override final
    {
        try {
            int nSocket = ::socket(AF_UNIX, SOCK_STREAM, 0);
            if (nSocket == -1) {
                throw std::system_error(errno, std::system_category(), "Socket creation failed");
            }

            sockaddr_un addr = { 0 };
            addr.sun_family = AF_UNIX;
            
            // macOS has stricter limits on socket path length
            std::string strSocketPath = GetUserRuntimePath() + "/" + m_strAppName + ".sock";
            if (strSocketPath.size() > sizeof(addr.sun_path) - 1) {
                strSocketPath = "/tmp/" + m_strAppName + ".sock";  // Fall back to /tmp
            }
            
            ::strlcpy(addr.sun_path, strSocketPath.c_str(), sizeof(addr.sun_path));

            if (::connect(nSocket, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
                ::close(nSocket);
                return false;
            }

            ssize_t nSent = ::write(nSocket, strData.data(), strData.size());
            ::close(nSocket);
            return nSent == static_cast<ssize_t>(strData.size());
        }
        catch (const std::exception& ex) {
            LogError("macOS send error: " + std::string(ex.what()));
            return false;
        }
    }

    /** Listen for other processes starting: create and bind a Unix domain socket, receive and parse data, then notify the caller via callback
    */
    virtual void PlatformListen() override final
    {
        try {
            m_nSocket = ::socket(AF_UNIX, SOCK_STREAM, 0);
            if (m_nSocket == -1) {
                throw std::system_error(errno, std::system_category(), "Socket creation failed");
            }

            sockaddr_un addr = { 0 };
            addr.sun_family = AF_UNIX;
            
            // Handle macOS socket path length limits
            std::string strSocketPath = GetUserRuntimePath() + "/" + m_strAppName + ".sock";
            if (strSocketPath.size() > sizeof(addr.sun_path) - 1) {
                strSocketPath = "/tmp/" + m_strAppName + ".sock";
            }
            
            ::strlcpy(addr.sun_path, strSocketPath.c_str(), sizeof(addr.sun_path));

            // macOS requires unlinking an existing socket first
            ::unlink(strSocketPath.c_str());
            
            if (::bind(m_nSocket, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
                ::close(m_nSocket);
                throw std::system_error(errno, std::system_category(), "Socket bind failed");
            }

            // macOS requires setting permissions explicitly
            ::fchmod(m_nSocket, 0600);
            
            if (::listen(m_nSocket, 5) == -1) {
                ::close(m_nSocket);
                throw std::system_error(errno, std::system_category(), "Socket listen failed");
            }

            while (m_bRunning) {
                int nClient = ::accept(m_nSocket, nullptr, nullptr);
                if (nClient == -1) continue;

                char pBuffer[ProcessSingletonData::MAX_DATA_SIZE + sizeof(ProcessSingletonData::ProtocolHeader)] = { 0 };
                ssize_t nRead = ::recv(nClient, pBuffer, sizeof(pBuffer), 0);  // macOS does not need MSG_NOSIGNAL
                if (nRead > 0) {
                    try {
                        auto vecArgs = ProcessSingletonData::DeserializeData(std::string(pBuffer, nRead));
                        OnAlreadyRunningAppRelaunch(vecArgs);
                    }
                    catch (const std::exception& ex) {
                        LogError("Invalid data received: " + std::string(ex.what()));
                    }
                }
                ::close(nClient);
            }

            ::close(m_nSocket);
            ::unlink(strSocketPath.c_str());
        }
        catch (const std::exception& ex) {
            LogError("macOS listener error: " + std::string(ex.what()));
        }
    }
    
    /** Clean up components: unlock and close the lock file, close the listening socket, and wait for the listener thread to exit
    */
    virtual void CleanupPlatformComponents() override final
    {
        if (m_nLockFile != -1) {
            // macOS uses fcntl to unlock
            struct flock fl;
            fl.l_start = 0;
            fl.l_len = 0;
            fl.l_pid = getpid();
            fl.l_type = F_UNLCK;
            fl.l_whence = SEEK_SET;
            ::fcntl(m_nLockFile, F_SETLK, &fl);
            
            ::close(m_nLockFile);
            m_nLockFile = -1;
        }
        if (m_nSocket != -1) {
            ::close(m_nSocket);
            m_nSocket = -1;
        }
        if (m_thListener.joinable()) {
            m_thListener.join();
        }
    }

private:
    /** Get the current user's runtime directory (prefers $TMPDIR, then $HOME/Library/Caches, finally falls back to /tmp)
    * @return Returns the runtime directory path (the directory is not guaranteed to exist)
    */
    std::string GetUserRuntimePath() 
    {
        // macOS prefers $TMPDIR
        const char* pszTmpDir = ::getenv("TMPDIR");
        if (pszTmpDir && *pszTmpDir) {
            return std::string(pszTmpDir) + ".cppapp_" + m_strAppName;
        }

        // Next is $HOME/Library/Caches
        struct passwd* pwd = ::getpwuid(getuid());
        if (pwd && pwd->pw_dir) {
            return std::string(pwd->pw_dir) + "/Library/Caches/.cppapp_" + m_strAppName;
        }

        // Finally fall back to /tmp
        return "/tmp/.cppapp_" + m_strAppName + "_" + std::to_string(getuid());
    }
    
    /** Create directories level by level (permissions 0700); existing directories are skipped
    * @param [in] strPath Directory path to create
    * @throw std::system_error Thrown when directory creation fails
    */
    static void CreateDirectoryRecursive(const std::string& strPath)
    {
        std::string::size_type nPos = 0;
        do {
            nPos = strPath.find('/', nPos + 1);
            std::string strSubDir = strPath.substr(0, nPos);
            if (::mkdir(strSubDir.c_str(), 0700) == -1 && errno != EEXIST) {
                throw std::system_error(errno, std::system_category(), "Create directory failed");
            }
        } while (nPos != std::string::npos);
    }
    
private:
    // macOS implementation
    int m_nLockFile = -1;
    int m_nSocket = -1;
};

} // namespace ui

#endif // DUI_BUILD_FOR_MACOS
#endif // UI_UTILS_PROCESS_SINGLETON_MACOS_H_
