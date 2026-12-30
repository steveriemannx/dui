#ifndef UI_CEF_CONTROL_CEF_CONTROL_H_
#define UI_CEF_CONTROL_CEF_CONTROL_H_

#include "dui/Core/Control.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/CefControlEvent.h"
#include "dui/CEFControl/internal/CefBrowserHandlerDelegate.h"
#include <memory>

namespace ui {

class CefJSBridge;
class CefBrowserHandler;
class IBitmap;

/**@brief Wraps a CEF browser object as a base class for dui controls
 * @copyright (c) 2016, NetEase Inc. All rights reserved
 * @author Redrain
 * @date 2019/3/20
 */
class DUI_API CefControl: public Control, public CefBrowserHandlerDelegate
{
    typedef Control BaseClass;
public:
    //CefControl inherits from both Control and CefBrowserHandlerDelegate, and both contain the SupportWeakCallback base class,
    //making SupportWeakCallback an ambiguous base class of CefControl;
    //Note: a using declaration resolves this ambiguity under MSVC, but GCC still reports an error ('SupportWeakCallback' is an ambiguous base class of 'CefControl'),
    //so explicit forwarding functions are used here to clearly use the Control implementation (the weak callback flags in both places have the same lifetime and are functionally equivalent)
    std::weak_ptr<WeakFlag> GetWeakFlag()
    {
        return static_cast<BaseClass*>(this)->GetWeakFlag();
    }

    template<typename CallbackType>
    auto ToWeakCallback(const CallbackType& closure)
        ->WeakCallback<CallbackType>
    {
        return static_cast<BaseClass*>(this)->ToWeakCallback(closure);
    }

    explicit CefControl(ui::Window* pWindow);
    virtual ~CefControl() override;

public:
    /** Load a URL
    * @param [in] url Website address
    */
    void LoadURL(const CefString& url);

    /** Go back
    */
    void GoBack();

    /** Go forward
    */
    void GoForward();

    /** Determine whether going back is possible
    * @return Returns true if possible, false otherwise
    */
    bool CanGoBack();

    /** Determine whether going forward is possible
    * @return Returns true if possible, false otherwise
    */
    bool CanGoForward();

    /** Refresh
    */
    void Refresh();

    /** Stop loading
    */
    void StopLoad();

    /** Whether loading is in progress
    * @return Returns true if loading, otherwise false
    */
    bool IsLoading();

    /** Start a download task
    * @param[in] url Address of the file to download
    */
    void StartDownload(const CefString& url);

    /** Set page zoom level
    * @param[in] zoom_level Zoom level value
    */
    void SetZoomLevel(float zoom_level);

    /** Get the window handle that owns the browser object
    * @return Window handle
    */
    CefWindowHandle GetCefWindowHandle() const;

    /** Get the page URL
    * @return Returns the URL address
    */
    CefString GetURL();

    /** Get the URL in UTF-8 format
    * @return Returns the URL address
    */
    std::string GetUTF8URL();

    /** Get the part of the URL before the '#' character
    * @param[in] url The full URL to process
    * @return Returns the truncated address
    */
    CefString GetMainURL(const CefString& url);

    /** Register a C++ method for frontend calls
    * @param[in] function_name Method name
    * @param[in] function Method function body
    * @param[in] global_function Whether it is a global method
    * @return Returns true if registration succeeds; false means it may already be registered
    */
    bool RegisterCppFunc(const std::string& function_name, CppFunction function, bool global_function = false);

    /** Unregister a C++ method
    * @param[in] function_name Method name
    */
    void UnRegisterCppFunc(const std::string& function_name);

    /** Call a method already registered by the frontend
    * @param[in] js_function_name Method name provided by the frontend
    * @param[in] params Parameters passed as a JSON string
    * @param[in] callback Callback function invoked after frontend execution completes
    * @param[in] frame_name Name of the frame whose method to call; the main frame is used by default
    * @return Returns true if the call succeeds; false if the call fails or the method may not exist
    */
    bool CallJSFunction(const std::string& js_function_name, const std::string& params, CallJsFunctionCallback callback, const std::string& frame_name = "");

    /** Call a method already registered by the frontend
    * @param[in] js_function_name Method name provided by the frontend
    * @param[in] params Parameters passed as a JSON string
    * @param[in] callback Callback function invoked after frontend execution completes
    * @param[in] frame_id ID of the frame whose method to call; the main frame is used by default
    * @return Returns true if the call succeeds; false if the call fails or the method may not exist
    */
    bool CallJSFunction(const std::string& js_function_name, const std::string& params, ui::CallJsFunctionCallback callback, const CefString& frame_id);

    /** Repair the browser object (if the Browser object has not been created, create it again)
    */
    virtual void RepairBrowser();

    /** Close all Browser objects
    */
    virtual void CloseAllBrowsers();

    /** Save the web page as an image with the same size as the control
    */
    virtual std::shared_ptr<IBitmap> MakeImageSnapshot();

    /** Associate with the window close event
    */
    virtual void OnHostWindowClosed();

public:

    /** Set the control associated with developer tools (after setting, developer tools content is displayed in that control; if nullptr, developer tools appear as a popup window)
    *   This setting takes effect only during offscreen rendering; it is ignored otherwise
    */
    void SetDevToolsView(CefControl* pDevToolsView);

    /** Open developer tools
    * @return Returns true on success, false on failure
    */
    bool AttachDevTools();

    /** Close developer tools
    */
    void DettachDevTools();

    /** Determine whether developer tools are open
    * @return Returns true if attached, false if not attached
    */
    bool IsAttachedDevTools() const;

    /** Clear the DevTools attached flag and trigger events as needed
    */
    void ResetDevToolAttachedState();

    /** Set whether the F12 shortcut (developer tools) is allowed
    */
    void SetEnableF12(bool bEnableF12);

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool IsEnableF12() const;

    /** Set whether the F11 shortcut (toggle page fullscreen) is allowed
    */
    void SetEnableF11(bool bEnableF11);

    /** Whether the F11 shortcut (toggle page fullscreen) is allowed
    */
    bool IsEnableF11() const;

    /** Set whether to download the website's FavIcon
    * @param [in] bDownload true to download, false not to download
    */
    void SetDownloadFaviconImage(bool bDownload);

    /** Whether to download the website's FavIcon
    */
    bool IsDownloadFaviconImage() const;

    /** Set the URL to load initially (only effective when called before control initialization)
    */
    void SetInitURL(const std::string& url);

    /** Get the URL to load initially
    */
    std::string GetInitURL() const;

    /** Set whether the initially loaded URL is a local file
    */
    void SetInitUrlIsLocalFile(bool bUrlIsLocalFile);

    /** Get whether the initially loaded URL is a local file
    */
    bool IsInitUrlIsLocalFile() const;

public:
    /** Bind a callback function to listen for right-click context menu popup (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnBeforeContextMenuEvent declaration
    */
    void AttachBeforeContextMenu(const OnBeforeContextMenuEvent& callback){ m_pfnBeforeContextMenu = callback; }

    /** Bind a callback function to listen for which context menu item is selected (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnContextMenuCommandEvent declaration
    */
    void AttachContextMenuCommand(const OnContextMenuCommandEvent& callback){ m_pfnContextMenuCommand = callback; }

    /** Bind a callback function to listen for right-click context menu dismissal (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnContextMenuDismissedEvent declaration
    */
    void AttachContextMenuDismissed(const OnContextMenuDismissedEvent& callback) { m_pfnContextMenuDismissed = callback; }

    /** Bind a callback function to listen for page Title changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnTitleChangeEvent declaration
    */
    void AttachTitleChange(const OnTitleChangeEvent& callback){ m_pfnTitleChange = callback; }

    /** Bind a callback function to listen for a frame URL in the page changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnUrlChangeEvent declaration
    */
    void AttachUrlChange(const OnUrlChangeEvent& callback){ m_pfnUrlChange = callback; }

    /** Bind a callback function to listen for the main page URL changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnMainUrlChangeEvent declaration
    */
    void AttachMainUrlChange(OnMainUrlChangeEvent callback){ m_pfnMainUrlChange = callback; }

    /** Bind a callback function to listen for the main page FaviconURL changes (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnFaviconURLChangeEvent declaration
    */
    void AttachFaviconURLChange(OnFaviconURLChangeEvent callback) { m_pfnFaviconURLChange = callback; }

    /** Bind a callback function to listen for the page's fullscreen state changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnFullscreenModeChangeEvent declaration
    */
    void AttachFullscreenModeChange(OnFullscreenModeChangeEvent callback) { m_pfnFullscreenModeChange = callback; }

    /** Bind a callback function to listen for the page's status message changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnStatusMessageEvent declaration
    */
    void AttachStatusMessage(OnStatusMessageEvent callback) { m_pfnStatusMessage = callback; }

    /** Bind a callback function to listen for the page's loading progress changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnLoadingProgressChangeEvent declaration
    */
    void AttachLoadingProgressChange(OnLoadingProgressChangeEvent callback) { m_pfnLoadingProgressChange = callback; }

    /** Bind a callback function to listen for the page's media access state changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnMediaAccessChangeEvent declaration
    */
    void AttachMediaAccessChange(OnMediaAccessChangeEvent callback) { m_pfnMediaAccessChange = callback; }

    /** Bind a callback function to listen for drag operations on the page (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnDragEnterEvent declaration
    */
    void AttachDragEnter(OnDragEnterEvent callback) { m_pfnDragEnter = callback; }

    /** Bind a callback function to listen for changes to the page's draggable regions (thread on which the callback is invoked: main thread UI thread)
    * @param [in] callback A callback function; see the OnDraggableRegionsChangedEvent declaration
    */
    void AttachDraggableRegionsChanged(OnDraggableRegionsChangedEvent callback) { m_pfnDraggableRegionsChanged = callback; }

    /** Bind a callback function to listen for notification that a popup window is being opened (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnBeforePopupEvent declaration
    */
    void AttachBeforePopup(const OnBeforePopupEvent& callback){ m_pfnBeforePopup = callback; }

    /** Bind a callback function to listen for notification that a popup window failed (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnBeforePopupAbortedEvent declaration
    */
    void AttachBeforePopupAborted(const OnBeforePopupAbortedEvent& callback) { m_pfnBeforePopupAborted = callback; }

    /** Bind a callback function to listen for page resource loading events (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnBeforeResourceLoadEvent declaration
    */
    void AttachBeforeResourceLoad(const OnBeforeResourceLoadEvent& callback) { m_pfnBeforeResourceLoad = callback; }

    /** Bind a callback function to listen for page resource loading redirect events (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnResourceRedirectEvent declaration
    */
    void AttachResourceRedirect(const OnResourceRedirectEvent& callback) { m_pfnResourceRedirect = callback; }

    /** Bind a callback function to listen for page resource loading response events (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnResourceResponseEvent declaration
    */
    void AttachResourceResponse(const OnResourceResponseEvent& callback) { m_pfnResourceResponse = callback; }

    /** Bind a callback function to listen for page resource loading completion events (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnResourceLoadCompleteEvent declaration
    */
    void AttachResourceLoadComplete(const OnResourceLoadCompleteEvent& callback) { m_pfnResourceLoadComplete = callback; }

    /** Bind a callback function to listen for an unknown Protocol (thread on which the callback is invoked: CEF UI thread)
    * @param[in] callback A callback function; see the OnProtocolExecutionEvent declaration
    */
    void AttachProtocolExecution(const OnProtocolExecutionEvent& callback) { m_pfnProtocolExecution = callback; }

    /** Bind a callback function to listen for changes in page loading state (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnLoadingStateChangeEvent declaration
    */
    void AttachLoadingStateChange(const OnLoadingStateChangeEvent& callback){ m_pfnLoadingStateChange = callback; }

    /** Bind a callback function to listen for notification that page loading has started (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnLoadStartEvent declaration
    */
    void AttachLoadStart(const OnLoadStartEvent& callback){ m_pfnLoadStart = callback; }

    /** Bind a callback function to listen for notification that page loading has finished (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnLoadEndEvent declaration
    */
    void AttachLoadEnd(const OnLoadEndEvent& callback){ m_pfnLoadEnd = callback; }

    /** Bind a callback function to listen for interface loading error notifications (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnLoadErrorEvent declaration
    */
    void AttachLoadError(const OnLoadErrorEvent& callback){ m_pfnLoadError = callback; }

    /** Bind a callback function to listen for notifications of developer tools state changes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnDevToolAttachedStateChangeEvent declaration
    */
    void AttachDevToolAttachedStateChange(const OnDevToolAttachedStateChangeEvent& callback){ m_pfnDevToolVisibleChange = callback; };

    /** Bind a callback function to listen for notification that a new browser instance has been created (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnAfterCreatedEvent declaration
    */
    void AttachAfterCreated(const OnAfterCreatedEvent& callback){ m_pfnAfterCreated = callback; }

    /** Bind a callback function to listen for notification before a browser instance closes (thread on which the callback is invoked: main process UI thread)
    * @param [in] callback A callback function; see the OnBeforeCloseEvent declaration
    */
    void AttachBeforeClose(const OnBeforeCloseEvent& callback) { m_pfnBeforeClose = callback; }

    /** Bind a callback function to listen for loading notifications for a browser instance (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnBeforeBrowseEvent declaration
    */
    void AttachBeforeBrowse(const OnBeforeBrowseEvent& callback) { m_pfnBeforeBrowse = callback; }

    /** Bind a callback function to listen for notification of whether a download task can be performed (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnCanDownloadEvent declaration
    */
    void AttachCanDownload(const OnCanDownloadEvent& callback) { m_pfnCanDownload = callback; }

    /** Bind a callback function to listen for notification before a download task starts (thread on which the callback is invoked: CEF UI thread)
    * @param [in] callback A callback function; see the OnBeforeDownloadEvent declaration
    */
    void AttachBeforeDownload(const OnBeforeDownloadEvent& callback) { m_pfnBeforeDownload = callback; }

    /** Bind a callback function to listen for notifications of task state changes during download (thread on which the callback is invoked: CEF UI thread)
    * @param[in] callback A callback function; see the OnDownloadUpdatedEvent declaration
    */
    void AttachDownloadUpdated(const OnDownloadUpdatedEvent& callback) { m_pfnDownloadUpdated = callback; }

    /** Bind a callback function to listen for notification of opening a file from a dialog (thread on which the callback is invoked: CEF UI thread)
    * @param[in] callback A callback function; see the OnFileDialogEvent declaration
    */
    void AttachFileDialog(const OnFileDialogEvent& callback) { m_pfnFileDialog = callback; }

    /** Bind a callback function to listen for notification that the main frame document has finished loading (thread on which the callback is invoked: main thread UI thread)
    * @param[in] callback A callback function; see the OnDocumentAvailableInMainFrameEvent declaration
    */
    void AttachDocumentAvailableInMainFrame(const OnDocumentAvailableInMainFrameEvent& callback) { m_pfnDocumentAvailableInMainFrame = callback; }

    /** Bind a callback function to listen for notification that website favicon download has completed (thread on which the callback is invoked: main thread UI thread)
    * @param[in] callback A callback function; see the OnDownloadFavIconFinishedEvent declaration
    */
    void AttachDownloadFavIconFinished(const OnDownloadFavIconFinishedEvent& callback) { m_pfnDownloadFavIconFinished = callback; }

public:
    /** Set the CEF control event callback interface
        (1) If this callback interface is set, the AttachXXX event callbacks above do not need to be used; either one may be used, but they are mutually exclusive in function, with AttachXXX taking higher priority)
        (2) For callback functions in the interface, if the corresponding AttachXXX event callback is also set, AttachXXX takes higher priority and the function in pCefControlEventHandler will not be called back
    * @param [in] pCefControlEventHandler Callback interface for CEF control events
    */
    void SetCefEventHandler(CefControlEvent* pCefControlEventHandler);

    /** Get the CEF control event callback interface
    */
    CefControlEvent* GetCefEventHandler() const;

    /** Get the CEF Browser object
    */
    CefRefPtr<CefBrowser> GetCefBrowser();

    /** Get the CEF BrowserHost object
    */
    CefRefPtr<CefBrowserHost> GetCefBrowserHost();

    /** Re-download the website's FavIcon
    */
    bool ReDownloadFavIcon();

public:
    /** Get the control type
    */
    virtual std::string GetType() const override;

    /** Set the specified control attribute
     */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

protected:
    /** Recreate the Browser object
    */
    virtual void ReCreateBrowser() = 0;

    /** Close all Browser objects
    */
    void DoCloseAllBrowsers(bool bForceClose);

    /** Get the drag-and-drop interface
    * @return Returns the drop target interface; nullptr means drag-and-drop is not supported
    */
    virtual ControlDropTarget_Windows* GetControlDropTarget() override;

protected:
    /** CefRenderHandler interface, called on a non-UI thread
    *   Triggered when browser rendering data changes; at that point the rendering data is saved to a memory DC
        and the window is notified to refresh the control, whose Paint function draws the memory DC bitmap onto the window,
        thereby rendering offscreen data onto the window
    */
    virtual void OnPaint(CefRefPtr<CefBrowser> browser, CefRenderHandler::PaintElementType type,
                         const CefRenderHandler::RectList& dirtyRects, const void* buffer,
                         int width, int height) override;//CefRenderHandler interface
    virtual void OnPopupShow(CefRefPtr<CefBrowser> browser, bool show) override;//CefRenderHandler interface
    virtual void OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect) override;//CefRenderHandler interface
    virtual void OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser, const CefRange& selected_range, const std::vector<CefRect>& character_bounds) override;

    //CefContextMenuHandler interface, called on a non-UI thread
    virtual void OnBeforeContextMenu(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model) override;

    //CefContextMenuHandler interface, called on a non-UI thread
    virtual bool OnContextMenuCommand(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params,
                                      int command_id, CefContextMenuHandler::EventFlags event_flags) override;
    //CefContextMenuHandler interface, called on a non-UI thread
    virtual void OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame) override;

    //CefDisplayHandler interface
    virtual void OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString& url) override;
    virtual void OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title) override;
    virtual void OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString>& icon_urls) override;
    virtual void OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen) override;
    virtual void OnStatusMessage(CefRefPtr<CefBrowser> browser, const std::string& value) override;
    virtual void OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress) override;
    virtual void OnMediaAccessChange(CefRefPtr<CefBrowser> browser, bool has_video_access, bool has_audio_access) override;

    //Implementation of CefDragHandler interface
    virtual bool OnDragEnter(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> dragData, CefDragHandler::DragOperationsMask mask) override;
    virtual void OnDraggableRegionsChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::vector<CefDraggableRegion>& regions) override;

    //CefLoadHandler interface
    virtual void OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward) override;
    virtual void OnLoadStart(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, cef_transition_type_t transition_type) override;
    virtual void OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode) override;
    virtual void OnLoadError(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame,
                             CefLoadHandler::ErrorCode errorCode,
                             const CefString& errorText,
                             const CefString& failedUrl) override;

    //CefLifeSpanHandler interface, called on a non-UI thread
    virtual bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               int popup_id,//Only present in CEF 133 and later versions
                               const CefString& target_url,
                               const CefString& target_frame_name,
                               CefLifeSpanHandler::WindowOpenDisposition target_disposition,
                               bool user_gesture,
                               const CefPopupFeatures& popupFeatures,
                               CefWindowInfo& windowInfo,
                               CefRefPtr<CefClient>& client,
                               CefBrowserSettings& settings,
                               CefRefPtr<CefDictionaryValue>& extra_info,
                               bool* no_javascript_access) override;
    virtual void OnBeforePopupAborted(CefRefPtr<CefBrowser> browser, int popup_id) override;
    virtual void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    virtual void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

    //CefRequestHandler interface, called on a non-UI thread
    virtual bool OnBeforeBrowse(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefRequest> request, bool user_gesture, bool is_redirect) override;

    //CefResourceRequestHandler interface, called on a non-UI thread
    virtual cef_return_value_t OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                                    CefRefPtr<CefFrame> frame,
                                                    CefRefPtr<CefRequest> request,
                                                    CefRefPtr<CefCallback> callback) override;
    virtual void OnResourceRedirect(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response,
                                    CefString& new_url) override;
    virtual bool OnResourceResponse(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response) override;
    virtual void OnResourceLoadComplete(CefRefPtr<CefBrowser> browser,
                                        CefRefPtr<CefFrame> frame,
                                        CefRefPtr<CefRequest> request,
                                        CefRefPtr<CefResponse> response,
                                        cef_urlrequest_status_t status,
                                        int64_t received_content_length) override;
    virtual void OnProtocolExecution(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefRequest> request,
                                     bool& allow_os_execution) override;

    //CefRequestHandler interface
    virtual void OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser,
                                           CefRequestHandler::TerminationStatus status,
                                           int error_code,
                                           CefString error_string) override;
    virtual void OnDocumentAvailableInMainFrame(CefRefPtr<CefBrowser> browser) override;

    //CefDownloadHandler interface, related to file downloads
    virtual bool OnCanDownload(CefRefPtr<CefBrowser> browser,
                               const CefString& url,
                               const CefString& request_method) override;
    virtual bool OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefDownloadItem> download_item,
                                  const CefString& suggested_name,
                                  CefRefPtr<CefBeforeDownloadCallback> callback) override;
    virtual void OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                                   CefRefPtr<CefDownloadItem> download_item,
                                   CefRefPtr<CefDownloadItemCallback> callback) override;

    //CefDialogHandler interface, open file dialog
    virtual bool OnFileDialog(CefRefPtr<CefBrowser> browser,
                              CefBrowserHost::FileDialogMode mode,
                              const CefString& title,
                              const CefString& default_file_path,
                              const std::vector<CefString>& accept_filters,
                              const std::vector<CefString>& accept_extensions,
                              const std::vector<CefString>& accept_descriptions,
                              CefRefPtr<CefFileDialogCallback> callback) override;

    //CefKeyboardHandler interface
    virtual bool OnPreKeyEvent(CefRefPtr<CefBrowser> browser,
                               const CefKeyEvent& event,
                               CefEventHandle os_event,
                               bool* is_keyboard_shortcut) override;
    virtual bool OnKeyEvent(CefRefPtr<CefBrowser> browser,
                            const CefKeyEvent& event,
                            CefEventHandle os_event) override;

protected:
    /** Convert client-area coordinates to control coordinates
    */
    virtual void ClientToControl(UiPoint& pt) override;

    /** Update the position of the CEF control window (child window mode)
    */
    virtual void UpdateCefWindowPos() override;

    /** Execute a C++ function (JS/C++ interaction feature)
    */
    virtual bool OnExecuteCppFunc(const CefString& function_name, const CefString& params, int js_callback_id, CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame) override;

    /** Execute a C++ callback function (JS/C++ interaction feature)
    */
    virtual bool OnExecuteCppCallbackFunc(int cpp_callback_id, const CefString& json_string) override;

    /** Check whether the following callback function exists (to reduce messages to the UI thread and improve efficiency)
    * @param [in] nCallbackID ID of the callback function; see the enum type definition
    */
    virtual bool IsCallbackExists(CefCallbackID nCallbackID) override;

    /** Focused element changed (called on the main thread)
    */
    virtual void OnFocusedNodeChanged(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame,
                                      CefDOMNode::Type type,
                                      bool bText,
                                      bool bEditable,
                                      const CefRect& nodeRect) override;

    /** Set the cursor (effective only in offscreen rendering mode)
    */
    virtual void OnCursorChange(cef_cursor_type_t type) override;

    /** Get the associated CEF control interface
    */
    virtual Control* GetCefControl() override;

    /// Callback after image download completes (called by the internal downloader CefControlDownloadImageCallback)
    /// image_url is the downloaded image URL; http_status_code is the HTTP status code;
    /// image is the downloaded image (may contain multiple scale factors), empty if download failed.
    ///
    /*--cef(optional_param=image)--*/
    friend class CefControlDownloadImageCallback;
    virtual void OnDownloadImageFinished(const CefString& image_url,
                                         int http_status_code,
                                         CefRefPtr<CefImage> image);

protected:
    /** Set the open developer tools flag
    * @param [in] bAttachedDevTools Open/close associated developer tools
    * @param [in] bPopup Whether developer tools use popup window mode
    */
    void SetAttachedDevTools(bool bAttachedDevTools, bool bPopup);

    /** Developer tools visibility changed; trigger interface callback (guaranteed to invoke on the main process UI thread)
    */
    void OnDevToolVisibleChanged(bool bAttachedDevTools, bool bPopup);

protected:
    /** CEF browser object associated with the control
    */
    CefRefPtr<CefBrowserHandler> m_pBrowserHandler;

    /** JS function management interface
    */
    std::shared_ptr<CefJSBridge> m_jsBridge;

private:

    /** Initially loaded URL
    */
    UiString m_initUrl;

    /** Whether the initially loaded URL is a local file
    */
    bool m_bUrlIsLocalFile;

    /** URL of the current main frame
    */
    UiString m_url;

    // Save the thread that received the code calling a CPP function from JS, so that future JS callbacks are dispatched to that thread
    int32_t m_jsCallbackThreadId = -1;

    OnBeforeContextMenuEvent        m_pfnBeforeContextMenu = nullptr;
    OnContextMenuCommandEvent       m_pfnContextMenuCommand = nullptr;
    OnContextMenuDismissedEvent     m_pfnContextMenuDismissed = nullptr;
    OnTitleChangeEvent              m_pfnTitleChange = nullptr;
    OnBeforeResourceLoadEvent       m_pfnBeforeResourceLoad = nullptr;
    OnResourceRedirectEvent         m_pfnResourceRedirect = nullptr;
    OnResourceResponseEvent         m_pfnResourceResponse = nullptr;
    OnResourceLoadCompleteEvent     m_pfnResourceLoadComplete = nullptr;
    OnProtocolExecutionEvent        m_pfnProtocolExecution = nullptr;
    OnUrlChangeEvent                m_pfnUrlChange = nullptr;
    OnMainUrlChangeEvent            m_pfnMainUrlChange = nullptr;
    OnFaviconURLChangeEvent         m_pfnFaviconURLChange = nullptr;
    OnFullscreenModeChangeEvent     m_pfnFullscreenModeChange = nullptr;
    OnStatusMessageEvent            m_pfnStatusMessage = nullptr;
    OnLoadingProgressChangeEvent    m_pfnLoadingProgressChange = nullptr;
    OnMediaAccessChangeEvent        m_pfnMediaAccessChange = nullptr;
    OnBeforePopupEvent              m_pfnBeforePopup = nullptr;
    OnBeforePopupAbortedEvent       m_pfnBeforePopupAborted = nullptr;
    OnLoadingStateChangeEvent       m_pfnLoadingStateChange = nullptr;
    OnLoadStartEvent                m_pfnLoadStart = nullptr;
    OnLoadEndEvent                  m_pfnLoadEnd = nullptr;
    OnLoadErrorEvent                m_pfnLoadError = nullptr;
    OnAfterCreatedEvent             m_pfnAfterCreated = nullptr;
    OnBeforeCloseEvent              m_pfnBeforeClose = nullptr;
    OnBeforeBrowseEvent             m_pfnBeforeBrowse = nullptr;
    OnCanDownloadEvent              m_pfnCanDownload = nullptr;
    OnBeforeDownloadEvent           m_pfnBeforeDownload = nullptr;
    OnDownloadUpdatedEvent          m_pfnDownloadUpdated = nullptr;
    OnFileDialogEvent               m_pfnFileDialog = nullptr;
    OnDevToolAttachedStateChangeEvent   m_pfnDevToolVisibleChange = nullptr;
    OnDocumentAvailableInMainFrameEvent m_pfnDocumentAvailableInMainFrame = nullptr;
    OnDownloadFavIconFinishedEvent      m_pfnDownloadFavIconFinished = nullptr;
    OnDragEnterEvent                    m_pfnDragEnter = nullptr;
    OnDraggableRegionsChangedEvent      m_pfnDraggableRegionsChanged = nullptr;

    /** Event callback interface for the CEF control
    */
    CefControlEvent* m_pCefControlEventHandler = nullptr;

private:
    //Whether developer tools are shown
    bool m_bAttachedDevTools;

    //Whether developer tools are in popup window mode
    bool m_bDevToolsPopup;

    //Control associated with developer tools
    CefControl* m_pDevToolsView;

    //Lifetime of the control associated with developer tools
    std::weak_ptr<WeakFlag> m_pDevToolsViewFlag;

    //Whether the F12 shortcut (developer tools) is allowed
    bool m_bEnableF12;

    //Whether the F11 shortcut (toggle page fullscreen) is allowed
    bool m_bEnableF11;

    //Whether to download the website's FavIcon
    bool m_bDownloadFaviconImage;

    //URL of the website's FavIcon
    CefString m_favIconUrl;
};
} //namespace ui

#endif //DUI_BUILD_FOR_CEF
#endif //UI_CEF_CONTROL_CEF_CONTROL_H_
