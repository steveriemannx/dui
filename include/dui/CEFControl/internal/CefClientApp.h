/** @brief Defines the CefApp class for the Browser process, managing the lifecycle of the Cef module
  * @copyright (c) 2016, NetEase Inc. All rights reserved
  * @author Redrain
  * @date 2016/7/19
*/
#ifndef UI_CEF_CONTROL_CLIENT_APP_H_
#define UI_CEF_CONTROL_CLIENT_APP_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/internal/CefJSBridge.h"

#pragma warning (push)
#pragma warning (disable:4100)
    #include "include/cef_app.h"
    #include "include/cef_version.h"
#pragma warning (pop)

namespace ui
{
/** CefApp implementation class for the Browser process, responsible for managing the lifecycle of the CEF module
*   Also implements the CefBrowserProcessHandler and CefRenderProcessHandler interfaces,
*   handling custom scheme registration, command-line argument processing, JS context creation, inter-process messaging, and more.
*/
class CefClientApp:
    public CefApp,
    public CefBrowserProcessHandler,
    public CefRenderProcessHandler
{
public:
    CefClientApp();

private:
    // Implementation of the CefApp interface
    virtual void OnBeforeCommandLineProcessing(const CefString& process_type, CefRefPtr<CefCommandLine> command_line) override;
    virtual void OnRegisterCustomSchemes(CefRawPtr<CefSchemeRegistrar> registrar) override;
    virtual CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override;
    virtual CefRefPtr<CefRenderProcessHandler> GetRenderProcessHandler() override;

    // Implementation of the CefBrowserProcessHandler interface
    virtual void OnRegisterCustomPreferences(cef_preferences_type_t type, CefRawPtr<CefPreferenceRegistrar> registrar) override;
    virtual void OnContextInitialized() override;
    virtual void OnBeforeChildProcessLaunch(CefRefPtr<CefCommandLine> command_line) override;
#if CEF_VERSION_MAJOR > 109
    // Higher CEF versions
    virtual bool OnAlreadyRunningAppRelaunch(CefRefPtr<CefCommandLine> command_line, const CefString& current_directory) override;
#endif
    virtual void OnScheduleMessagePumpWork(int64_t delay_ms) override;
    virtual CefRefPtr<CefClient> GetDefaultClient() override;

#if CEF_VERSION_MAJOR > 109
    // Higher CEF versions
    virtual CefRefPtr<CefRequestContextHandler> GetDefaultRequestContextHandler() override;
#endif

    // Implementation of the CefRenderProcessHandler interface
    virtual void OnWebKitInitialized() override;
    virtual void OnBrowserCreated(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDictionaryValue> extra_info) override;
    virtual void OnBrowserDestroyed(CefRefPtr<CefBrowser> browser) override;
    virtual CefRefPtr<CefLoadHandler> GetLoadHandler() override;
    virtual void OnContextCreated(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) override;
    virtual void OnContextReleased(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) override;
    virtual void OnUncaughtException(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefV8Context> context,
                                     CefRefPtr<CefV8Exception> exception,
                                     CefRefPtr<CefV8StackTrace> stackTrace) override;
    virtual void OnFocusedNodeChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefDOMNode> node) override;
    virtual bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefFrame> frame,
                                          CefProcessId source_process,
                                          CefRefPtr<CefProcessMessage> message) override;
private:
    /** JS bridge interface used by the Render process
    */
    std::shared_ptr<CefJSBridge> m_renderJsBridge;

    // Reference counting implementation (used by both the Browser process and the Render process)
    IMPLEMENT_REFCOUNTING(CefClientApp);
};
}

#endif //DUI_BUILD_FOR_CEF

#endif //UI_CEF_CONTROL_CLIENT_APP_H_
