#ifndef UI_WEBVIEW2_WEBVIEW2_CONTROL_H_
#define UI_WEBVIEW2_WEBVIEW2_CONTROL_H_

#include "dui/Core/Control.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)
#include "dui/WebView2/ComPtr.h"

#include <combaseapi.h>
#include "third_party/Microsoft.Web.WebView2/build/native/include/WebView2.h"

#include <functional>
#include <memory>

namespace ui {

class Window;
class IBitmap;

/** C++ wrapper class for the WebView2 control
 */
class DUI_API WebView2Control: public Control
{
    typedef Control BaseClass;
public:
    /** Navigation state enum, representing the navigation state of WebView2
     */
    enum class NavigationState
    {
        Started,    /**< Navigation started */
        Completed,  /**< Navigation completed */
        Failed      /**< Navigation failed */
    };

    /** Callback type for initialization completion
     * @param result Initialization result (S_OK means success)
     */
    using InitializeCompletedCallback = std::function<void(HRESULT result)>;

    /** Callback type for receiving web messages
     * @param message The received message content
     */
    using WebMessageReceivedCallback = std::function<void(const std::string& url,
                                                          const std::string& webMessageAsJson, 
                                                          const std::string& webMessageAsString)>;

    /** Callback type for navigation state changes
     * @param state The new navigation state
     * @param errorCode Error code (if navigation failed)
     */
    using NavigationStateChangedCallback = std::function<void(NavigationState state, HRESULT errorCode)>;

    /** Callback type for document title changes
     * @param title The new document title
     */
    using DocumentTitleChangedCallback = std::function<void(const std::string& title)>;

    /** Callback type for source URL changes
     * @param uri The new source URL
     */
    using SourceChangedCallback = std::function<void(const std::string& uri)>;

    /** Callback type for new window requests
     * @param sourceUrl Source URL
     * @param sourceFrame Source frame name
     * @param targetUrl Requested URL
     * @param targetFrame Target frame name
     * @param bUserInitiated Whether the popup was triggered by the user
     * @return Returning true allows creating a popup page, but the new page navigates within the current page without opening a new window; returning false blocks the popup page and the callback manages the new page's display logic
     */
    using NewWindowRequestedCallback = std::function<bool(const std::string& sourceUrl, const std::string& sourceFrame,
                                                          const std::string& targetUrl, const std::string& targetFrame,
                                                          bool bUserInitiated)>;

    /** Callback type for navigation history change events
     */
    using HistoryChangedCallback = std::function<void()>;

    /** Callback type for page zoom factor change events
    * @param [in] zoomFactor The current zoom factor
    */
    using ZoomFactorChangedCallback = std::function<void(double zoomFactor)>;

    /** Callback type for favicon change events
    * @param [in] nWidth Image width
    * @param [in] nHeight Image height
    * @param [in] imageData Image data of the favicon
    */
    using FavIconChangedCallback = std::function<void(int32_t nWidth, int32_t nHeight, const std::vector<uint8_t>& imageData)>;

    /** Callback type for in-page accelerators (when the web page has input focus, the host window does not receive key messages, so they are forwarded through this callback)
    * @param [in] vkCode The virtual key code that was pressed
    * @return Returning true means the key has been handled and WebView2 no longer passes it to the page; returning false means it continues to be passed to the page
    */
    using AcceleratorKeyPressedCallback = std::function<bool(uint32_t vkCode)>;

public:
    /** Constructor
     */
    explicit WebView2Control(Window* pWindow);

    /** Destructor
     */
    virtual ~WebView2Control() override;

    /** Asynchronously initialize the WebView
     * @param userDataFolder User data folder path (optional)
     * @param callback Initialization completion callback (optional)
     */
    bool InitializeAsync(const std::string& userDataFolder = "",
                         InitializeCompletedCallback callback = nullptr);

    /** Check whether the WebView is initializing
     * @return Whether it is initializing
     */
    bool IsInitializing() const;

    /** Check whether the WebView has finished initializing
     * @return Whether it is initialized
     */
    bool IsInitialized() const;
    
    /** Navigate to the specified URL (may complete asynchronously)
     * @param url The URL to navigate to
     */
    bool Navigate(const std::string& url);
    
    /** Navigate to the previous page
     */
    bool NavigateBack();
    
    /** Navigate to the next page
     */
    bool NavigateForward();
    
    /** Refresh the current page
     */
    bool Refresh();
    
    /** Stop loading
     * @return HRESULT error code
     */
    bool Stop();
    
    /** Execute a JavaScript script
     * @param script The JavaScript script to execute
     * @param callback Callback invoked after execution completes (optional)
     */
    bool ExecuteScript(const std::string& script, std::function<void(const std::string& result, HRESULT hr)> callback = nullptr);
    
    /** Send a web message in JSON format
     * @param json The JSON string to send
     */
    bool PostWebMessageAsJson(const std::string& json);
    
    /** Send a web message in string format
     * @param message The message string to send
     */
    bool PostWebMessageAsString(const std::string& message);
    
    /** Set the User-Agent
     * @param userAgent The User-Agent string to set
     */
    bool SetUserAgent(const std::string& userAgent);

    /** Get the User-Agent
    */
    std::string GetUserAgent() const;
    
    /** Set the zoom factor
     * @param zoomFactor The zoom factor
     */
    bool SetZoomFactor(double zoomFactor);

    /** Get the zoom factor
    */
    double GetZoomFactor() const;
    
    /** Set whether JavaScript is enabled
    */
    bool SetScriptEnabled(bool enabled);
    bool IsScriptEnabled() const;
    
    /** Set whether web messages are enabled
    */
    bool SetWebMessageEnabled(bool enabled);
    bool IsWebMessageEnabled() const;

    /** Whether the default script dialog is enabled
    */
    bool SetAreDefaultScriptDialogsEnabled(bool enabled);
    bool AreDefaultScriptDialogsEnabled() const;

    /** Whether the default context menu is allowed
    */
    bool SetAreDefaultContextMenusEnabled(bool enabled);
    bool AreDefaultContextMenusEnabled() const;

    /** Whether zoom control is disabled
    */
    bool SetZoomControlEnabled(bool enabled);
    bool IsZoomControlEnabled() const;
    
    /** Set the web message received callback
     * @param callback Callback function
     */
    bool SetWebMessageReceivedCallback(WebMessageReceivedCallback callback);
    
    /** Set the navigation state changed callback
     * @param callback Callback function
     */
    bool SetNavigationStateChangedCallback(NavigationStateChangedCallback callback);
    
    /** Set the document title changed callback
     * @param callback Callback function
     */
    bool SetDocumentTitleChangedCallback(DocumentTitleChangedCallback callback);
    
    /** Set the source URL changed callback
     * @param callback Callback function
     */
    bool SetSourceChangedCallback(SourceChangedCallback callback);   
  
    /** Set the new window requested callback
     * @param callback Callback function
     */
    bool SetNewWindowRequestedCallback(NewWindowRequestedCallback callback);

    /** Set the navigation history changed callback
     * @param callback Callback function
     */
    bool SetHistoryChangedCallback(HistoryChangedCallback callback);

    /** Set the page zoom factor changed callback
     */
    bool SetZoomFactorChangedCallback(ZoomFactorChangedCallback callback);

    /** Set the favicon changed callback type
    */
    void SetFavIconChangedCallback(FavIconChangedCallback callback);

    /** Set the in-page accelerator callback (used to receive shortcut keys when the web page has input focus)
    */
    void SetAcceleratorKeyPressedCallback(AcceleratorKeyPressedCallback callback);
       
    /** Capture a preview image of the current page asynchronously, saved as PNG or JPG
     * @param filePath File path to save the preview image; the format is determined by the image file extension
     * @param callback Completion callback (optional)
     */
    bool CapturePreview(const std::string& filePath,
                        std::function<void(const std::string& filePath, HRESULT hr)> callback = nullptr);
    
    /** Get the current URL
     * @return Current URL
     */
    std::string GetUrl() const;
    
    /** Get the current document title
     * @return Current document title
     */
    std::string GetTitle() const;

    /** Whether navigation is in progress
    */
    bool IsNavigating() const;
    
    /** Check whether navigating to the previous page is possible
     * @return Whether navigating to the previous page is possible
     */
    bool CanGoBack() const;
    
    /** Check whether navigating to the next page is possible
     * @return Whether navigating to the next page is possible
     */
    bool CanGoForward() const;

    /** Get the error code of the last operation
    */
    HRESULT GetLastErrorCode() const;

public:
    /** Set whether developer tools are enabled
    */
    void SetAreDevToolsEnabled(bool bAreDevToolsEnabled);

    /** Get whether developer tools are enabled
    */
    bool AreDevToolsEnabled() const;

    /** Open developer tools
    */
    bool OpenDevToolsWindow();

public:
    /** Get the ICoreWebView2Environment interface
    */
    ui::ComPtr<ICoreWebView2Environment> GetWebView2Environment() const;

    /** Get the ICoreWebView2Controller interface
    */
    ui::ComPtr<ICoreWebView2Controller> GetWebView2Controller() const;

    /** Get the ICoreWebView2 interface
    */
    ui::ComPtr<ICoreWebView2> GetWebView2() const;

public:
    // Properties related to the control type
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void OnInit() override;
    virtual void SetPos(UiRect rc) override;
    virtual bool OnSetFocus(const EventArgs& msg) override;
    virtual bool OnKillFocus(const EventArgs& msg) override;
    virtual void SetWindow(Window* pWindow) override;

    /** Whether this is a control that displays content using a native child window
    */
    virtual bool IsNativeChildWindow() const override { return true; }

    /** Set whether the F12 shortcut (developer tools) is allowed
    */
    void SetEnableF12(bool bEnableF12);

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool IsEnableF12() const;

    /** Set whether the F11 shortcut (page fullscreen / exit page fullscreen) is allowed
    */
    void SetEnableF11(bool bEnableF11);

    /** Whether the F11 shortcut (page fullscreen / exit page fullscreen) is allowed
    */
    bool IsEnableF11() const;

    /** Set the initial URL to load (only effective when called before control initialization)
    */
    void SetInitURL(const std::string& url);

    /** Get the initial URL to load
    */
    std::string GetInitURL() const;

    /** Set whether the initial URL is a local file
    */
    void SetInitUrlIsLocalFile(bool bUrlIsLocalFile);

    /** Get whether the initial URL is a local file
    */
    bool IsInitUrlIsLocalFile() const;

    /** Download the favicon (requires SetFavIconChangedCallback to have been called first)
    */
    bool DownloadFavIconImage();

    /** Save the web page as an image; the image size matches the control size
    */
    std::shared_ptr<IBitmap> MakeImageSnapshot();

protected:
    /** Set visible state event
    * @param [in] bChanged true means the state changed, false means the state did not change
    */
    virtual void OnSetVisible(bool bChanged) override;

private:
    // PIMPL implementation
    class Impl;
    std::unique_ptr<Impl> m_pImpl;

    /** Initial URL to load
    */
    UiString m_initUrl;

    /** Set whether the initial URL is a local file
    */
    bool m_bUrlIsLocalFile;
};

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2

#endif //UI_WEBVIEW2_WEBVIEW2_CONTROL_H_
