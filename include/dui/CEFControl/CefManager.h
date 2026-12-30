#ifndef UI_CEF_CONTROL_CEF_MANAGER_H_
#define UI_CEF_CONTROL_CEF_MANAGER_H_

#include "dui/Core/Callback.h"

#ifdef DUI_BUILD_FOR_CEF

#pragma warning (push)
#pragma warning (disable:4100)
    #include "include/cef_app.h"
    #include "include/cef_version.h"
#pragma warning (pop)

#include <vector>
#include <atomic>
#include <chrono>

namespace ui
{
/** Callback for Browser process singleton control (used only on Windows + CEF 109; not used otherwise)
 * (1) Since one Browser process starts many Render child processes with high resource overhead, it is necessary to ensure only one Browser process runs)
 * (2) CEF 133 and later have built-in singleton control; implementing the interface is enough. CEF 109 lacks this feature, so multiple Browser processes are allowed simultaneously
 * @param [in] argumentList Startup argument list of the relaunched Browser process
 */
typedef std::function<void (const std::vector<std::string>& argumentList)> OnAlreadyRunningAppRelaunchEvent;

/** Callback for setting CEF initialization parameters; parameters can be modified in the callback
 * @param [in] settings Initialization parameters of the CEF module
 */
typedef std::function<void (CefSettings& settings)> OnCefSettingsEvent;

// Forward declaration of the window class
class Window;

/** Manages initialization, destruction, and the message loop of the CEF component
 * @copyright (c) 2016, NetEase Inc. All rights reserved
 * @author Redrain
 * @date 2016/7/19
 */
class DUI_API CefManager : public ui::SupportWeakCallback
{
public:
    CefManager();
    CefManager(const CefManager&) = delete;
    CefManager& operator=(const CefManager&) = delete;
protected:
    virtual ~CefManager();

public:
    /** Singleton object
    */
    static CefManager* GetInstance();

public:
    /** Sets the CEF web cache directory (if not set, the default cache directory rule is used)
    *   May be a relative path; if a relative directory is set, it is created relative to the current program directory
    *   Default rule: "${program directory}/cef_cache/${program name}"
    */
    virtual void SetCefCachePath(const std::string& cefCachePath);

    /** Gets the current CEF web cache directory
    */
    virtual std::string GetCefCachePath() const;

    /** Sets the directory containing the CEF module runtime library file (libcef.dll) (Windows only; if not set, the default directory rule is used)
    *   May be a relative path; if a relative directory is set, it is matched relative to the current program directory
    *   Default rules:
    *       Windows x64: "libcef_win\\x64"
    *       Windows x86: "libcef_win\\Win32"
    *       Windows x64: "libcef_win_109\\x64" (CEF 109)
    *       Windows x86: "libcef_win_109\\Win32" (CEF 109)
    */
    virtual void SetCefMoudlePath(const std::string& cefMoudlePath);

    /** Gets the directory containing the CEF module runtime library file
    */
    virtual std::string GetCefMoudlePath() const;

    /** Sets the default language; defaults to English ("en-US") if not set
    * @param [in] lang Language string, for example "en-US" means English
    */
    virtual void SetCefLanguage(const std::string& lang);

    /** Gets the default language
    */
    virtual std::string GetCefLanguage() const;

    /** Sets the CEF log severity
    */
    virtual void SetLogSeverity(cef_log_severity_t log_severity);

    /** Gets the CEF log severity
    */
    virtual cef_log_severity_t GetLogSeverity() const;

    /** Initializes the runtime environment; must be called before using CEF module features
    */
    virtual bool InitEnv();

    /** Initializes the CEF component (called once per process; must be called before creating any CefControl)
    * @param [in] bEnableOffScreenRendering Whether to enable off-screen rendering. This parameter determines the global rendering mode and cannot be changed after initialization:
    *             - false: native window mode (control class is CefControlNative). CEF creates a native child window directly to render web pages,
    *                      with better performance, suitable for ordinary single-page embedding; however, layered windows are not supported (WS_EX_LAYERED is unsupported on Windows,
    *                      and depth=32 transparent windows with custom shadows are unsupported on Linux/X11), windows cannot use custom shadows/rounded corners/transparency,
    *                      and the native child window always sits above dui controls and cannot be covered by other controls;
    *             - true: off-screen rendering mode (control class is CefControlOffScreen). CEF renders web pages into bitmaps and hands them to dui for painting,
    *                      supporting layered windows, rounded corners/shadows/transparency, clipping, and complex z-order, suitable for scenarios like multi-tab browsers,
    *                      but rendering and input event forwarding are handled by dui, with slightly lower performance than native window mode.
    *             Note: In a Linux + SDL environment, if SDL uses the Wayland video driver, native window mode cannot be embedded (CEF only supports
    *                  embedding X11 windows), so even if false is passed it automatically switches to off-screen rendering; the effective mode can be obtained via
    *                  IsEnableOffScreenRendering().
    * @param [in] appName Product name identifier (required, must not be empty; used to generate the CEF cache path and enforce process uniqueness)
    * @param [in] argc Number of program startup arguments (used on Linux only; other platforms may pass 0)
    * @param [in] argv Program startup argument list (used on Linux only; other platforms may pass nullptr)
    * @param [in] callback Callback for setting CEF module parameters, allowing the application layer to modify initialization parameters
    * @param [in] nExitCode Exit code of the process when the function returns false
    * @return bool true to continue running, false if the program should exit
    */
    virtual bool Initialize(bool bEnableOffScreenRendering,
                            const std::string& appName,
                            int argc,
                            char** argv,
                            OnCefSettingsEvent callback,
                            int32_t& nExitCode);

    /** Cleans up the CEF component
    */
    virtual void UnInitialize();

    /** Whether CEF currently runs in multi-threaded message loop mode (supported on Windows/Linux, not on macOS)
    */
    virtual bool IsMultiThreadedMessageLoop() const;

    /** Whether initialization has completed
    */
    bool IsCefInited() const;

    /** Starts a timer that calls the CEF message processing function CefDoMessageLoopWork (only enabled when IsMultiThreadedMessageLoop() is false)
    *   If the CEF message loop is not enabled, a timer fallback is required (without it, execution is abnormal; the logic of OnScheduleMessagePumpWork does not match expectations)
    */
    void ScheduleCefDoMessageLoopWork();

    /** Sets the timer interval (milliseconds) for calling the CEF message processing function
    */
    void SetCefDoMessageLoopWorkDelayMs(int32_t nCefDoMessageLoopWorkDelayMs);

    /** Gets the timer interval (milliseconds) for calling the CEF message processing function
    */
    int32_t GetCefDoMessageLoopWorkDelayMs() const;

public:
    /** Binds a callback to listen for Browser process launch events (used only on Windows + CEF 109; no need to set otherwise)
    * @param [in] callback A callback, see the OnAlreadyRunningAppRelaunchEvent declaration
    */
    virtual void SetAlreadyRunningAppRelaunch(const OnAlreadyRunningAppRelaunchEvent& callback);

    /** Gets the callback that listens for Browser process launch events
    */
    virtual OnAlreadyRunningAppRelaunchEvent GetAlreadyRunningAppRelaunch() const;

public:
    /** Whether off-screen rendering is enabled (cannot be changed after initialization)
    * @return bool true if enabled, false otherwise
    */
    bool IsEnableOffScreenRendering() const;

    /** Increments the browser object count by 1
    */
    void AddBrowserCount();

    /** Decrements the browser object count by 1
    */
    void SubBrowserCount();

    /** Gets the browser object count
    */
    int32_t GetBrowserCount();

    /** Handles all Browser controls under a window when the window closes, exiting before the window is destroyed
    */
    void ProcessWindowCloseEvent(Window* pWindow);

    /** Posts a QUIT message after the CEF browser object is destroyed to exit the main process message loop
    */
    void PostQuitMessage(int32_t nExitCode);

public:
    /** Adds an extra startup switch for the CEF module (see CefCommandLine::AppendSwitchWithValue in the CEF headers)
    *   This function must be called before CefManager::Initialize
    * @param [in] name Switch name
    * @param [in] value Switch value
    */
    void AppendSwitchWithValue(const std::string& name, const std::string& value);

    /** Gets the extra startup switches for the CEF module
    */
    const std::vector<std::pair<std::string, std::string>>& GetSwitchWithValues() const;

public:
    /** CEF process types
    *   BrowserProcess: Browser process (main process)
    *   RendererProcess: Render child process
    *   ZygoteProcess: Zygote process (used on Linux)
    *   OtherProcess: Other process
    */
    enum ProcessType
    {
        BrowserProcess,
        RendererProcess,
        ZygoteProcess,
        OtherProcess,
    };

    /** Parses the CEF process type from the command line
    */
    static ProcessType GetProcessType(CefRefPtr<CefCommandLine> commandLine);

public:
    /** Sets whether the F12 shortcut (developer tools) is allowed
    */
    void SetEnableF12(bool bEnableF12);

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool IsEnableF12() const;

    /** Sets whether the F11 shortcut (full screen / exit full screen) is allowed
    */
    void SetEnableF11(bool bEnableF11);

    /** Whether the F11 shortcut (page full screen / exit page full screen) is allowed
    */
    bool IsEnableF11() const;

protected:
    /** Generates the CEF configuration data
    */
    virtual void GetCefSetting(CefSettings& settings);

private:
    /** CEF web cache directory (if not set, the default cache directory rule is used)
    *   Default rule: "${program directory}/cef_cache/${program name}"
    */
    std::string m_cefCachePath;

    /** Directory containing the CEF module runtime library file (libcef.dll) (Windows only; if not set, the default directory rule is used)
    */
    std::string m_cefMoudlePath;

    /** Application name
    */
    std::string m_appName;

    /** Default CEF language
    */
    std::string m_lang;

    /** CEF configuration callback
    */
    OnCefSettingsEvent m_cefSettingCallback;

    /** Extra startup switches for the CEF module
    */
    std::vector<std::pair<std::string, std::string>> m_cefSwitchWithValues;

    /** CEF log severity
    */
    cef_log_severity_t m_logSeverity;

    /** Counter of browser controls
    */
    std::atomic<int32_t> m_browserCount;

    /** Sets the timer interval (milliseconds) for calling the CEF message processing function
    */
    int32_t m_nCefDoMessageLoopWorkDelayMs;

    /** Exit code
    */
    int32_t m_nExitCode;

    /** Whether a CEF web cache directory has been set
    */
    bool m_bHasCefCachePath;

    /** Whether off-screen rendering is enabled (cannot be changed after initialization)
    */
    bool m_bEnableOffScreenRendering;

    /** Whether initialization has completed
    */
    bool m_bCefInit;

    /** Whether the CEF message queue is empty
    */
    bool m_bCefMessageLoopEmpty;

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool m_bEnableF12;

    /** Whether the F11 shortcut (page full screen / exit page full screen) is allowed
    */
    bool m_bEnableF11;

#ifdef DUI_BUILD_FOR_MACOS
    /** Timestamp when exit began
    */
    std::chrono::steady_clock::time_point m_exitTime;

    /** Whether exiting is in progress
    */
    bool m_bExiting;
#endif
};

} //namespace ui

#endif //DUI_BUILD_FOR_CEF
#endif //UI_CEF_CONTROL_CEF_MANAGER_H_
