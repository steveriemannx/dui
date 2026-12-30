#include "include/dui/CEFControl/CefManager_Windows.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_CEF)

#include "dui/Core/Control.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/ProcessSingleton.h"
#include "dui/Utils/StringConvert.h"
#include "dui/CEFControl/internal/CefClientApp.h"
#include "dui/CEFControl/internal/CefBrowserHandler.h"

#pragma warning (push)
#pragma warning (disable:4100)
#include "include/wrapper/cef_closure_task.h"
#include "include/base/cef_bind.h"
#include "include/base/cef_callback.h"
#pragma warning (pop)

namespace ui
{
CefManager_Windows::CefManager_Windows():
    m_pfnAlreadyRunningAppRelaunch(nullptr),
    m_bAddedCefDllToPath(false)
{
}

CefManager_Windows::~CefManager_Windows()
{
}

std::string CefManager_Windows::GetCefMoudlePath() const
{
    std::string cefMoudlePath = BaseClass::GetCefMoudlePath();
    if (cefMoudlePath.empty()) {
        //Use the default rules
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    #ifdef _WIN64
        cefMoudlePath = "libcef_win_109\\x64";
    #else
        cefMoudlePath = "libcef_win_109\\Win32";
    #endif
#else
    //Higher CEF versions
    #ifdef _WIN64
        cefMoudlePath = "libcef_win\\x64";
    #else
        cefMoudlePath = "libcef_win\\Win32";
    #endif
#endif
    }
    return cefMoudlePath;
}

// We found a very odd bug: in off-screen rendering + multithreaded message loop mode, a context menu shown by right-clicking a browser object cannot be closed normally
// After looking through the CEF source, we found the menu is created with the TrackPopupMenu function; checking MSDN showed that before calling TrackPopupMenu
// SetForegroundWindow needs to be called on its parent window. However, the CEF source does not call it
// The eventual solution found by reading the CEF source is to create a window on CEF's UI thread whose parent window must be created on the main program's UI thread
// After doing this the menu-cannot-close bug no longer occurs; we do not know why, but the bug is fixed

// There is another issue: without this approach, dragging in off-screen rendered pages misbehaves — dragging data out hangs
//
static void FixContextMenuBug(HWND hwnd)
{
    ::CreateWindow("Static", "", WS_CHILD, 0, 0, 0, 0, hwnd, nullptr, nullptr, nullptr);
    ::PostMessage(hwnd, WM_CLOSE, 0, 0);
}

bool CefManager_Windows::InitEnv()
{
    if (!BaseClass::InitEnv()) {
        return false;
    }
    if (!m_bAddedCefDllToPath) {
        m_bAddedCefDllToPath = true;
        AddCefDllToPath();
    }
    return true;
}

bool CefManager_Windows::Initialize(bool bEnableOffScreenRendering,
                                    const std::string& appName,
                                    int argc,
                                    char** argv,
                                    OnCefSettingsEvent callback,
                                    int32_t& nExitCode)
{
    if (!BaseClass::Initialize(bEnableOffScreenRendering, appName, argc, argv, callback, nExitCode)) {
        return false;
    }

    // Add the directory containing libcef.dll to the program's "path" environment variable
    if (!m_bAddedCefDllToPath) {
        m_bAddedCefDllToPath = true;
        AddCefDllToPath();
    }

#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version: control process singleton
    // Parse command-line arguments to identify whether this is the Browser process
    if (!appName.empty()) {
        CefRefPtr<CefCommandLine> command_line = CefCommandLine::CreateCommandLine();
        command_line->InitFromString(::GetCommandLineW());
        if (!command_line->HasSwitch("type")) {
            // Browser process logic
            m_pProcessSingleton = ProcessSingleton::Create(appName);
            if ((m_pProcessSingleton != nullptr) && m_pProcessSingleton->IsAnotherInstanceRunning()) {
                // Another Browser process is already running; send the launch arguments, then exit
                std::vector<CefString> cmdLineArgv;
                command_line->GetArgv(cmdLineArgv);
                std::vector<std::string> argumentList;
                std::string arg;
                for (size_t i = 1; i < cmdLineArgv.size(); ++i) {
                    arg = StringConvert::WStringToUTF8(cmdLineArgv[i]);
                    if (!arg.empty()) {
                        argumentList.push_back(arg);
                    }
                }
                m_pProcessSingleton->SendArgumentsToExistingInstance(argumentList);
                return false;
            }
        }
    }
#endif

    CefMainArgs main_args(::GetModuleHandle(nullptr));
    CefRefPtr<CefClientApp> app(new CefClientApp);

    // When called in a child process, blocks until the child process exits, and exit_code is >= 0
    // When called in the Browser process, returns -1 immediately
    int exit_code = CefExecuteProcess(main_args, app.get(), nullptr);
    if (exit_code >= 0) {
        nExitCode = exit_code;
        return false;
    }

    CefSettings settings;
    GetCefSetting(settings);

    bool bRet = CefInitialize(main_args, settings, app.get(), nullptr);
    if (!bRet) {
        return false;
    }

    if (IsEnableOffScreenRendering()) {
        HWND hwnd = ::CreateWindow("Static", "", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr);
        CefPostTask(TID_UI, base::BindOnce(&FixContextMenuBug, hwnd));
    }

#if CEF_VERSION_MAJOR <= 109
    //Start singleton process monitoring
    if (m_pProcessSingleton != nullptr) {
        m_pProcessSingleton->StartListener(OnBrowserAlreadyRunningAppRelaunch);
    }
#endif
    return true;
}

void CefManager_Windows::UnInitialize()
{
#if CEF_VERSION_MAJOR <= 109
    //Start singleton process monitoring
    if (m_pProcessSingleton != nullptr) {
        m_pProcessSingleton.reset();
    }
#endif
    BaseClass::UnInitialize();
}

void CefManager_Windows::SetAlreadyRunningAppRelaunch(const OnAlreadyRunningAppRelaunchEvent& callback)
{
    m_pfnAlreadyRunningAppRelaunch = callback;
}

OnAlreadyRunningAppRelaunchEvent CefManager_Windows::GetAlreadyRunningAppRelaunch() const
{
    return m_pfnAlreadyRunningAppRelaunch;
}

void CefManager_Windows::AddCefDllToPath()
{
    std::string cefMoudlePath = GetCefMoudlePath();
    if (cefMoudlePath.empty()) {
        return;
    }

    //Get the current process's PATH environment variable (PATH can be up to 32767 characters; use a dynamic buffer to avoid truncation with a fixed buffer)
    //Note: always use the wide-character interface to avoid losing PATH content when ANSI conversion fails in non-Unicode builds (PATH may contain directories with Chinese characters)
    std::stringW path_envirom;
    DWORD nPathLen = ::GetEnvironmentVariableW(L"path", nullptr, 0);
    if (nPathLen > 0) {
        std::vector<std::stringW::value_type> path_buffer(nPathLen, 0);
        DWORD nRet = ::GetEnvironmentVariableW(L"path", path_buffer.data(), nPathLen);
        if ((nRet > 0) && (nRet < nPathLen)) {
            path_envirom.assign(path_buffer.data(), nRet);
        }
    }

    FilePath cefDllDir = ui::FilePathUtil::GetCurrentModuleDirectory();
    cefDllDir /= FilePath(cefMoudlePath);
    cefDllDir.NormalizeDirectoryPath();
    FilePath cefDllPath = cefDllDir;
    cefDllPath /= FilePath(L"libcef.dll");
    if (!cefDllDir.IsExistsDirectory() || !cefDllPath.IsExistsFile()) {
        //Note: use Win32 interfaces without the A/W suffix; the prompt message is converted to the encoding expected by the interface according to the build mode
        std::string errMsg = "Load libcef.dll failed:\n";
        errMsg += cefDllDir.ToString();
        ::MessageBox(nullptr, StringConvert::ToWindowText(errMsg).c_str(),
                     StringConvert::ToWindowText(std::string("CefManager Error")).c_str(), MB_OK);
        exit(0);
    }
    std::stringW new_envirom = cefDllDir.ToStringW();
    new_envirom.append(L";").append(path_envirom);
    ::SetEnvironmentVariableW(L"path", new_envirom.c_str());
}

#if CEF_VERSION_MAJOR <= 109
/** Browser singleton control callback function
*/
void CefManager_Windows::OnBrowserAlreadyRunningAppRelaunch(const std::vector<std::string>& argumentList)
{
    OnAlreadyRunningAppRelaunchEvent pfnAlreadyRunningAppRelaunch = CefManager::GetInstance()->GetAlreadyRunningAppRelaunch();
    if (pfnAlreadyRunningAppRelaunch != nullptr) {
        pfnAlreadyRunningAppRelaunch(argumentList);
    }
}
#endif

} //namespace ui

#endif //defined (DUI_BUILD_FOR_WIN/DUI_BUILD_FOR_CEF)
