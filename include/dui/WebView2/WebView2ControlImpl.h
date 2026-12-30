#ifndef UI_WEBVIEW2_WEBVIEW2_CONTROL_IMPL_H_
#define UI_WEBVIEW2_WEBVIEW2_CONTROL_IMPL_H_

#include "dui/WebView2/WebView2Control.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

#ifdef DUI_COMPILER_MINGW
    //Use "WebView2Loader.dll"
    #define DUI_USE_WEBVIEW2_LOADER_DLL 1
#endif

namespace ui {

class Control;

/** Implementation class of WebView2Control (PIMPL pattern)
        Contains the concrete implementation details of the WebView2 wrapper class, using pure asynchronous initialization
 */
class WebView2Control::Impl
{
public:
    explicit Impl(Control* pControl);
    ~Impl();

    // Initialization and lifecycle management
    HRESULT InitializeAsync(const std::string& userDataFolder, InitializeCompletedCallback callback);
    void Cleanup();

    // Navigation control
    HRESULT Navigate(const std::string& url);
    HRESULT NavigateBack();
    HRESULT NavigateForward();
    HRESULT Refresh();
    HRESULT Stop();

    // JavaScript interaction
    HRESULT ExecuteScript(const std::string& script, std::function<void(const std::string& result, HRESULT hr)> callback);
    HRESULT PostWebMessageAsJson(const std::string& json);
    HRESULT PostWebMessageAsString(const std::string& message);

    // Settings
    /** Set the User-Agent string (uses the WebView2 default when empty)
    * @param [in] userAgent User-Agent to set
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetUserAgent(const std::string& userAgent);

    /** Get the currently effective User-Agent
    * @return Returns the User-Agent string
    */
    std::string GetUserAgent() const;

    /** Set the page zoom factor
    * @param [in] zoomFactor Zoom factor (1.0 means 100%)
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetZoomFactor(double zoomFactor);

    /** Get the page zoom factor
    * @return Returns the zoom factor (1.0 means 100%)
    */
    double GetZoomFactor() const;

    /** Set whether JavaScript is enabled
    * @param [in] enabled true means enabled, false means disabled
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetScriptEnabled(bool enabled);

    /** Whether JavaScript is enabled
    * @return Returns true if enabled
    */
    bool IsScriptEnabled() const;

    /** Set whether web messages are enabled
    * @param [in] enabled true means enabled, false means disabled
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetWebMessageEnabled(bool enabled);

    /** Whether web messages are enabled
    * @return Returns true if enabled
    */
    bool IsWebMessageEnabled() const;

    /** Whether default script dialogs are enabled
    * @param [in] enabled true means enabled, false means disabled
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetAreDefaultScriptDialogsEnabled(bool enabled);

    /** Whether default script dialogs are enabled
    * @return Returns true if enabled
    */
    bool AreDefaultScriptDialogsEnabled() const;

    /** Whether the default context menu is allowed
    * @param [in] enabled true means allowed, false means disabled
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetAreDefaultContextMenusEnabled(bool enabled);

    /** Whether the default context menu is allowed
    * @return Returns true if allowed
    */
    bool AreDefaultContextMenusEnabled() const;

    /** Whether zoom control is disabled
    * @param [in] enabled true means zoom control enabled, false means disabled
    * @return Returns S_OK on success, otherwise an error code
    */
    HRESULT SetZoomControlEnabled(bool enabled);

    /** Whether zoom control is enabled
    * @return Returns true if enabled
    */
    bool IsZoomControlEnabled() const;

    // Event registration
    HRESULT SetWebMessageReceivedCallback(WebMessageReceivedCallback callback);
    HRESULT SetNavigationStateChangedCallback(NavigationStateChangedCallback callback);
    HRESULT SetDocumentTitleChangedCallback(DocumentTitleChangedCallback callback);
    HRESULT SetSourceChangedCallback(SourceChangedCallback callback);
    HRESULT SetNewWindowRequestedCallback(NewWindowRequestedCallback callback);
    HRESULT SetHistoryChangedCallback(HistoryChangedCallback callback);
    HRESULT SetZoomFactorChangedCallback(ZoomFactorChangedCallback callback);
    void SetFavIconChangedCallback(FavIconChangedCallback callback);
    void SetAcceleratorKeyPressedCallback(AcceleratorKeyPressedCallback callback);

    // Content management
    /** Capture the current web page content as an image and save it to a file
    * @param [in] filePath Image save path
    * @param [in] callback Callback after capture completes; parameters are the save path and execution result
    * @return Returns S_OK if the capture request was initiated successfully, otherwise an error code
    */
    HRESULT CapturePreview(const std::string& filePath,
                           std::function<void(const std::string& filePath, HRESULT hr)> callback);

    // Accessors
    /** Whether initialization is in progress
    * @return Returns true if initialization is in progress
    */
    bool IsInitializing() const;

    /** Whether initialization is complete
    * @return Returns true if initialization is complete
    */
    bool IsInitialized() const;

    /** Get the current page URL
    * @return Returns the URL of the current page
    */
    std::string GetUrl() const;

    /** Get the current page title
    * @return Returns the title of the current page
    */
    std::string GetTitle() const;

    /** Whether navigation (page loading) is in progress
    * @return Returns true if navigation is in progress
    */
    bool IsNavigating() const;

    /** Whether navigating back is possible
    * @return Returns true if back navigation is possible
    */
    bool CanGoBack() const;

    /** Whether navigating forward is possible
    * @return Returns true if forward navigation is possible
    */
    bool CanGoForward() const;

    // Window management
    /** Resize the display area of the WebView2 control
    * @param [in] rect New display area (control coordinates)
    */
    void Resize(RECT rect);

    //Set the error code of the last operation
    void SetLastErrorCode(HRESULT hr);

    //Get the error code of the last operation
    HRESULT GetLastErrorCode() const;

    /** Set the associated window
    */
    void SetWindow(Window* pWindow);

    /** Set the visibility property
    */
    void SetVisible(bool bVisible);

    /** Set whether developer tools are enabled
    */
    void SetAreDevToolsEnabled(bool bAreDevToolsEnabled);

    /** Get whether developer tools are enabled
    */
    bool AreDevToolsEnabled() const;

    /** Open developer tools
    */
    bool OpenDevToolsWindow();

    /** Download the website favicon
    */
    bool DownloadFavIconImage();

    /** Set whether the F12 shortcut (developer tools) is enabled
    */
    void SetEnableF12(bool bEnableF12);

    /** Whether the F12 shortcut (developer tools) is enabled
    */
    bool IsEnableF12() const;

    /** Set whether the F11 shortcut (page fullscreen/exit fullscreen) is enabled
    */
    void SetEnableF11(bool bEnableF11);

    /** Whether the F11 shortcut (page fullscreen/exit fullscreen) is enabled
    */
    bool IsEnableF11() const;

public:
    /** Get the ICoreWebView2Environment interface
    */
    ui::ComPtr<ICoreWebView2Environment> GetWebView2Environment() const { return m_spWebView2Environment; }

    /** Get the ICoreWebView2Controller interface
    */
    ui::ComPtr<ICoreWebView2Controller> GetWebView2Controller() const { return m_spWebView2Controller; }

    /** Get the ICoreWebView2 interface
    */
    ui::ComPtr<ICoreWebView2> GetWebView2() const { return m_spWebView2; }

private:

    //Initialization flow
    /** Create the WebView2 runtime environment (wraps the ICoreWebView2Environment creation interface)
    * @param [in] browserExecutableFolder Directory containing the WebView2 runtime; nullptr means use the installed version
    * @param [in] userDataFolder User data directory
    * @param [in] environmentOptions Options for the runtime environment
    * @param [in] environmentCreatedHandler Callback handler after environment creation completes
    * @return Returns S_OK if the creation request was initiated successfully, otherwise an error code
    */
    HRESULT CallCreateCoreWebView2EnvironmentWithOptions(PCWSTR browserExecutableFolder,
                                                         PCWSTR userDataFolder,
                                                         ICoreWebView2EnvironmentOptions* environmentOptions,
                                                         ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler* environmentCreatedHandler);

    /** Create the options object for the WebView2 runtime environment (filled according to the current control configuration)
    * @return Returns the runtime environment options object
    */
    ui::ComPtr<ICoreWebView2EnvironmentOptions> CreateCoreWebView2EnvironmentOptionsObj();

    /** Asynchronously create the WebView2 runtime environment
    * @return Returns S_OK if the creation request was initiated successfully, otherwise an error code
    */
    HRESULT CreateEnvironmentAsync();

    /** Asynchronously create the WebView2 controller
    * @return Returns S_OK if the creation request was initiated successfully, otherwise an error code
    */
    HRESULT CreateControllerAsync();

    /** Initialize the various WebView2 settings (JS, context menu, zoom, developer tools, etc.)
    */
    void InitializeSettings();

    /** Initialize focus change events
    */
    void InitializeFocusChanged();//Focus change event
    void InitializeAcceleratorKeyPressed();//Support for F11/F12/ESC shortcuts

    /** Unified handling after initialization completes
    * @param [in] result Initialization result
    */
    void OnInitializationCompleted(HRESULT result);

    //Add new window requested callback
    void AddNewWindowRequestedCallback();

    //Add navigation state changed event
    void AddNavigationStateChangedCallback();

private:
    // COM objects
    ui::ComPtr<ICoreWebView2Environment> m_spWebView2Environment;
    ui::ComPtr<ICoreWebView2Controller> m_spWebView2Controller;
    ui::ComPtr<ICoreWebView2> m_spWebView2;

    // Event tokens
    EventRegistrationToken m_webMessageReceivedToken = {0};
    EventRegistrationToken m_documentTitleChangedToken = {0};
    EventRegistrationToken m_navigationStartingToken = { 0 };
    EventRegistrationToken m_navigationCompletedToken = {0};
    EventRegistrationToken m_sourceChangedToken = {0};
    EventRegistrationToken m_newWindowRequestedToken = {0};
    EventRegistrationToken m_historyChangedToken = {0};
    EventRegistrationToken m_zoomFactorChangedToken = { 0 };
    EventRegistrationToken m_faviconChangedToken = { 0 };
    EventRegistrationToken m_gotFocusToken = { 0 };

    // Event tokens, internal use
    EventRegistrationToken m_myAcceleratorKeyPressedToken = { 0 };

    // Callback functions
    InitializeCompletedCallback m_initializeCompletedCallback = nullptr;
    WebMessageReceivedCallback m_webMessageReceivedCallback = nullptr;
    NavigationStateChangedCallback m_navigationStateChangedCallback = nullptr;
    DocumentTitleChangedCallback m_documentTitleChangedCallback = nullptr;
    SourceChangedCallback m_sourceChangedCallback = nullptr;
    NewWindowRequestedCallback m_newWindowRequestedCallback = nullptr;
    HistoryChangedCallback m_historyChangedCallback = nullptr;
    ZoomFactorChangedCallback m_zoomFactorChangedCallback = nullptr;
    FavIconChangedCallback m_favIconChangedCallback = nullptr;
    AcceleratorKeyPressedCallback m_acceleratorKeyPressedCallback = nullptr;

    //Initial URL
    std::string m_navigateUrl;

    //Favicon URL
    std::stringW m_favIconImageUrl;

    // State variables
    Control* m_pControl;
    std::string m_userDataFolder;
    std::string m_userAgent;

    HRESULT m_lastError;
    bool m_bInitializing;
    bool m_bInitialized;
    bool m_bNavigating;

    /** Liveness flag for asynchronous initialization callbacks
                Set to false when the control is destroyed, preventing pending asynchronous callbacks from accessing the freed object
    */
    std::shared_ptr<bool> m_bAlive;

    //Whether developer tools are enabled
    bool m_bAreDevToolsEnabled;
    bool m_bAreDevToolsEnabledSet;

    //Whether the context menu is enabled
    bool m_bAreDefaultContextMenusEnabled;
    bool m_bAreDefaultContextMenusEnabledSet;

    //Whether JS dialogs are allowed
    bool m_bAreDefaultScriptDialogsEnabled;
    bool m_bAreDefaultScriptDialogsEnabledSet;

    //Whether web messages are allowed
    bool m_bWebMessageEnabled;
    bool m_bWebMessageEnabledSet;

    //Whether JS is allowed
    bool m_bScriptEnabled;
    bool m_bScriptEnabledSet;

    //Whether page zoom is allowed
    bool m_bZoomControlEnabled;
    bool m_bZoomControlEnabledSet;

    //Whether the F12 shortcut (developer tools) is allowed
    bool m_bEnableF12;

    //Whether the F11 shortcut (page fullscreen/exit fullscreen) is allowed
    bool m_bEnableF11;

#ifdef DUI_USE_WEBVIEW2_LOADER_DLL
private:
    /** Handle to WebView2Loader.dll
    */
    HMODULE m_hWebView2Loader = nullptr;
#endif
};

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2

#endif //UI_WEBVIEW2_WEBVIEW2_CONTROL_IMPL_H_
