/** @brief Implements the CefClient interface, handles events and messages emitted by the CEF browser object, and exchanges data with upper-layer controls
  * @copyright (c) 2016, NetEase Inc. All rights reserved
  * @author Redrain
  * @date 2016/7/19
*/
#ifndef UI_CEF_CONTROL_BROWSER_HANDLER_H_
#define UI_CEF_CONTROL_BROWSER_HANDLER_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/internal/CefAutoUnregister.h"
#include "dui/CEFControl/internal/CefJSBridge.h"
#include "dui/CEFControl/internal/osr_dragdrop_events.h"

#pragma warning (push)
#pragma warning (disable:4100)
    #include "include/cef_client.h"
    #include "include/cef_browser.h"
    #include "include/cef_version.h"
#pragma warning (pop)

#include "dui/Core/Window.h"
#include "dui/Core/ControlPtrT.h"
#include <mutex>
#include <atomic>

namespace ui
{
class CefBrowserHandlerDelegate;
class ControlDropTarget_Windows;

#ifdef DUI_BUILD_FOR_WIN

//Windows platform DropTarget implementation
class CefOsrDropTarget;

#endif

/** CefClient interface implementation class; handles events and messages from the CEF browser object
*   and forwards events that require interaction with upper layers to the CefBrowserHandlerDelegate delegate interface.
*   Also implements various handler interfaces including off-screen rendering, context menu, display, drag, keyboard, load, request, and download.
*/
class CefBrowserHandler : public ui::SupportWeakCallback,
    public CefClient,
    public CefLifeSpanHandler,
    public CefRenderHandler,
    public CefContextMenuHandler,
    public CefDisplayHandler,
    public CefDragHandler,
    public CefJSDialogHandler,
    public CefKeyboardHandler,    
    public CefLoadHandler,
    public CefRequestHandler,
    public CefResourceRequestHandler,
    public CefCookieAccessFilter,
    public CefDownloadHandler,
    public CefDialogHandler,
    public CefFocusHandler,
    public client::OsrDragEvents
{
public:
    CefBrowserHandler();
    virtual ~CefBrowserHandler() override;

public:

    /** Sets the window that owns the CEF browser object
    */
    void SetHostWindow(ui::Window* window);

    // Sets the delegate pointer; some browser object events are handled by the object this pointer refers to
    // Pass nullptr when the object referred to by the pointer does not need to handle events
    void SetHandlerDelegate(CefBrowserHandlerDelegate* handler);

    /** Sets the size of the CEF rendered content
    * @param [in] rc Rectangle of the rendered content (control coordinates)
    */
    void SetViewRect(const UiRect& rc);

    /** Gets the size of the CEF rendered content
    * @return Returns the rectangle of the rendered content (control coordinates)
    */
    UiRect GetViewRect();

    /** Gets the CEF browser object
    * @return Returns the browser object
    */
    CefRefPtr<CefBrowser> GetBrowser(){ return m_browser; }

    /** Gets the CEF browser host object
    * @return Returns the browser host object
    */
    CefRefPtr<CefBrowserHost> GetBrowserHost();

    /** Gets the handle of the CEF browser window
    * @return Returns the handle of the browser window
    */
    CefWindowHandle GetCefWindowHandle();

    /** Adds a task to the queue; these tasks are triggered in order after the Browser object is created successfully
    *   For example, LoadUrl may be called to load a page right after creating the browser, while the Browser may not have been created successfully yet;
    *   in that case the LoadUrl task can be added to the queue and executed after the Browser creation completes
    * @param [in] cb Task to execute after the Browser is created
    * @return Returns a callback object that can be used to cancel the task
    */
     CefUnregisterCallback AddAfterCreateTask(const ui::StdClosure& cb);

     /** Closes all Browser objects
     */
     void CloseAllBrowsers(bool bForceClose);

     /** Sets whether the associated window has been closed
     */
     void SetHostWindowClosed(bool bHostWindowClosed);

     /** Gets the drag-and-drop interface
    * @return Returns the drop target interface; nullptr means drag-and-drop is not supported
    */
     ControlDropTarget_Windows* GetControlDropTarget();

public:
    
    // CefClient interface implementation
    virtual CefRefPtr<CefAudioHandler> GetAudioHandler() override { return nullptr; }
    virtual CefRefPtr<CefCommandHandler> GetCommandHandler() override { return nullptr; }
    virtual CefRefPtr<CefFindHandler> GetFindHandler() override { return nullptr; }    
    virtual CefRefPtr<CefFrameHandler> GetFrameHandler() override { return nullptr; }
    virtual CefRefPtr<CefPermissionHandler> GetPermissionHandler() override { return nullptr; }
    virtual CefRefPtr<CefPrintHandler> GetPrintHandler() override { return nullptr; }    

    virtual CefRefPtr<CefContextMenuHandler> GetContextMenuHandler() override {    return this; }
    virtual CefRefPtr<CefRenderHandler>  GetRenderHandler() override { return this; }
    virtual CefRefPtr<CefDisplayHandler> GetDisplayHandler() override{ return this; }
    virtual CefRefPtr<CefDragHandler> GetDragHandler() override{ return this; }
    virtual CefRefPtr<CefJSDialogHandler> GetJSDialogHandler() override { return this; }
    virtual CefRefPtr<CefKeyboardHandler> GetKeyboardHandler() override{ return this; }
    virtual CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override{ return this; }
    virtual CefRefPtr<CefLoadHandler> GetLoadHandler() override{ return this; }
    virtual CefRefPtr<CefRequestHandler> GetRequestHandler() override{ return this; }
    virtual CefRefPtr<CefDownloadHandler> GetDownloadHandler() override { return this; }
    virtual CefRefPtr<CefDialogHandler> GetDialogHandler() override { return this; }
    virtual CefRefPtr<CefFocusHandler> GetFocusHandler() override { return this; }

    virtual bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefFrame> frame,
                                          CefProcessId source_process,
                                          CefRefPtr<CefProcessMessage> message) override;

    // CefLifeSpanHandler interface implementation
#if CEF_VERSION_MAJOR > 109
    //Newer CEF versions
    virtual bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               int popup_id,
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
    virtual void OnBeforeDevToolsPopup(CefRefPtr<CefBrowser> browser,
                                       CefWindowInfo& windowInfo,
                                       CefRefPtr<CefClient>& client,
                                       CefBrowserSettings& settings,
                                       CefRefPtr<CefDictionaryValue>& extra_info,
                                       bool* use_default_window) override;
#else
    //CEF 109 version
    virtual bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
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
#endif
    virtual void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    virtual bool DoClose(CefRefPtr<CefBrowser> browser) override;
    virtual void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

    // CefRenderHandler interface implementation
    virtual CefRefPtr<CefAccessibilityHandler> GetAccessibilityHandler() override;
    virtual bool GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect& rect) override;
    virtual void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect) override;
    virtual bool GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int& screenX, int& screenY) override;
    virtual bool GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo& screen_info) override;
    virtual void OnPopupShow(CefRefPtr<CefBrowser> browser, bool show) override;
    virtual void OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect) override;
    virtual void OnPaint(CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList& dirtyRects, const void* buffer, int width, int height) override;
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    virtual void OnAcceleratedPaint(CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList& dirtyRects, void* shared_handle) override;
#else
    //Newer CEF versions
    virtual void OnAcceleratedPaint(CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList& dirtyRects, const CefAcceleratedPaintInfo& info) override;
#endif
    virtual void GetTouchHandleSize(CefRefPtr<CefBrowser> browser, cef_horizontal_alignment_t orientation, CefSize& size) override;
    virtual void OnTouchHandleStateChanged(CefRefPtr<CefBrowser> browser, const CefTouchHandleState& state) override;
    virtual bool StartDragging(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> drag_data, CefRenderHandler::DragOperationsMask allowed_ops, int x, int y) override;
    virtual void UpdateDragCursor(CefRefPtr<CefBrowser> browser, CefRenderHandler::DragOperation operation) override;
    virtual void OnScrollOffsetChanged(CefRefPtr<CefBrowser> browser, double x, double y) override;
    virtual void OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser, const CefRange& selected_range, const RectList& character_bounds) override;
    virtual void OnTextSelectionChanged(CefRefPtr<CefBrowser> browser, const CefString& selected_text, const CefRange& selected_range) override;
    virtual void OnVirtualKeyboardRequested(CefRefPtr<CefBrowser> browser, TextInputMode input_mode) override;

    // OsrDragEvents interface implementation
    virtual CefBrowserHost::DragOperationsMask OnDragEnter( CefRefPtr<CefDragData> drag_data, CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect) override;
    virtual CefBrowserHost::DragOperationsMask OnDragOver(CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect) override;
    virtual void OnDragLeave() override;
    virtual CefBrowserHost::DragOperationsMask OnDrop(CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect) override;

    // CefContextMenuHandler interface implementation
    virtual void OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefContextMenuParams> params,
                                     CefRefPtr<CefMenuModel> model) override;
    virtual bool RunContextMenu(CefRefPtr<CefBrowser> browser,
                                CefRefPtr<CefFrame> frame,
                                CefRefPtr<CefContextMenuParams> params,
                                CefRefPtr<CefMenuModel> model,
                                CefRefPtr<CefRunContextMenuCallback> callback)  override;
    virtual bool OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame,
                                      CefRefPtr<CefContextMenuParams> params,
                                      int command_id,
                                      EventFlags event_flags) override;

    virtual void OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame) override;
    virtual bool RunQuickMenu(CefRefPtr<CefBrowser> browser,
                              CefRefPtr<CefFrame> frame,
                              const CefPoint& location,
                              const CefSize& size,
                              QuickMenuEditStateFlags edit_state_flags,
                              CefRefPtr<CefRunQuickMenuCallback> callback) override;
    virtual bool OnQuickMenuCommand(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    int command_id,
                                    EventFlags event_flags) override;
    virtual void OnQuickMenuDismissed(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame) override;

    // CefDisplayHandler interface implementation
    virtual void OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString& url) override;
    virtual void OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title) override;
    virtual void OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString>& icon_urls) override;
    virtual void OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen) override;
    virtual bool OnTooltip(CefRefPtr<CefBrowser> browser, CefString& text) override;
    virtual void OnStatusMessage(CefRefPtr<CefBrowser> browser, const CefString& value) override;
    virtual bool OnConsoleMessage(CefRefPtr<CefBrowser> browser,
                                  cef_log_severity_t level,
                                  const CefString& message,
                                  const CefString& source,
                                  int line) override;
    virtual bool OnAutoResize(CefRefPtr<CefBrowser> browser, const CefSize& new_size) override;
    virtual void OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress) override;
    virtual bool OnCursorChange(CefRefPtr<CefBrowser> browser, CefCursorHandle cursor, cef_cursor_type_t type, const CefCursorInfo& custom_cursor_info) override;
    virtual void OnMediaAccessChange(CefRefPtr<CefBrowser> browser, bool has_video_access, bool has_audio_access) override;

    // CefDragHandler interface implementation
    virtual bool OnDragEnter(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> dragData, CefDragHandler::DragOperationsMask mask) override;
    virtual void OnDraggableRegionsChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::vector<CefDraggableRegion>& regions) override;

    // CefLoadHandler interface implementation
    virtual void OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward) override;
    virtual void OnLoadStart(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, TransitionType transition_type) override;
    virtual void OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode) override;
    virtual void OnLoadError(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, ErrorCode errorCode, const CefString& errorText, const CefString& failedUrl) override;

    // CefJSDialogHandler interface implementation
    virtual bool OnJSDialog(CefRefPtr<CefBrowser> browser,
                            const CefString& origin_url,
                            JSDialogType dialog_type,
                            const CefString& message_text,
                            const CefString& default_prompt_text,
                            CefRefPtr<CefJSDialogCallback> callback,
                            bool& suppress_message) override;
    virtual bool OnBeforeUnloadDialog(CefRefPtr<CefBrowser> browser,
                                      const CefString& message_text,
                                      bool is_reload,
                                      CefRefPtr<CefJSDialogCallback> callback) override;
    virtual void OnResetDialogState(CefRefPtr<CefBrowser> browser) override;
    virtual void OnDialogClosed(CefRefPtr<CefBrowser> browser) override;

    // CefKeyboardHandler interface implementation
    virtual bool OnPreKeyEvent(CefRefPtr<CefBrowser> browser, const CefKeyEvent& event, CefEventHandle os_event, bool* is_keyboard_shortcut) override;
    virtual bool OnKeyEvent(CefRefPtr<CefBrowser> browser, const CefKeyEvent& event, CefEventHandle os_event) override;

    // CefRequestHandler interface implementation
    virtual bool OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                                CefRefPtr<CefFrame> frame,
                                CefRefPtr<CefRequest> request,
                                bool user_gesture,
                                bool is_redirect) override;
    virtual bool OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefFrame> frame,
                                  const CefString& target_url,
                                  CefRequestHandler::WindowOpenDisposition target_disposition,
                                  bool user_gesture) override;
    virtual CefRefPtr<CefResourceRequestHandler> GetResourceRequestHandler(CefRefPtr<CefBrowser> browser,
                                                                           CefRefPtr<CefFrame> frame,
                                                                           CefRefPtr<CefRequest> request,
                                                                           bool is_navigation,
                                                                           bool is_download,
                                                                           const CefString& request_initiator,
                                                                           bool& disable_default_handling) override;
    virtual bool GetAuthCredentials(CefRefPtr<CefBrowser> browser,
                                    const CefString& origin_url,
                                    bool isProxy,
                                    const CefString& host,
                                    int port,
                                    const CefString& realm,
                                    const CefString& scheme,
                                    CefRefPtr<CefAuthCallback> callback) override;
    virtual bool OnCertificateError(CefRefPtr<CefBrowser> browser,
                                    cef_errorcode_t cert_error,
                                    const CefString& request_url,
                                    CefRefPtr<CefSSLInfo> ssl_info,
                                    CefRefPtr<CefCallback> callback) override;

    virtual bool OnSelectClientCertificate(CefRefPtr<CefBrowser> browser,
                                           bool isProxy,
                                           const CefString& host,
                                           int port,
                                           const X509CertificateList& certificates,
                                           CefRefPtr<CefSelectClientCertificateCallback> callback) override;
    virtual void OnRenderViewReady(CefRefPtr<CefBrowser> browser) override;

#if CEF_VERSION_MAJOR > 109
    //Newer CEF versions
    virtual bool OnRenderProcessUnresponsive(CefRefPtr<CefBrowser> browser,
                                             CefRefPtr<CefUnresponsiveProcessCallback> callback) override;
    virtual void OnRenderProcessResponsive(CefRefPtr<CefBrowser> browser) override;

    virtual void OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser,
                                           TerminationStatus status,
                                           int error_code,
                                           const CefString& error_string) override;
#else
    //CEF 109 version
    virtual void OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser, TerminationStatus status) override;
#endif

    virtual void OnDocumentAvailableInMainFrame(CefRefPtr<CefBrowser> browser) override;

    // CefResourceRequestHandler interface implementation
    virtual CefRefPtr<CefCookieAccessFilter> GetCookieAccessFilter(CefRefPtr<CefBrowser> browser,
                                                                   CefRefPtr<CefFrame> frame,
                                                                   CefRefPtr<CefRequest> request) override;
    virtual CefResourceRequestHandler::ReturnValue OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                                                        CefRefPtr<CefFrame> frame,
                                                                        CefRefPtr<CefRequest> request,
                                                                        CefRefPtr<CefCallback> callback) override;
    virtual CefRefPtr<CefResourceHandler> GetResourceHandler(CefRefPtr<CefBrowser> browser,
                                                             CefRefPtr<CefFrame> frame,
                                                             CefRefPtr<CefRequest> request) override;
    virtual void OnResourceRedirect(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response,
                                    CefString& new_url) override;
    virtual bool OnResourceResponse(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response) override;
    virtual CefRefPtr<CefResponseFilter> GetResourceResponseFilter(CefRefPtr<CefBrowser> browser,
                                                                   CefRefPtr<CefFrame> frame,
                                                                   CefRefPtr<CefRequest> request,
                                                                   CefRefPtr<CefResponse> response) override;
    virtual void OnResourceLoadComplete(CefRefPtr<CefBrowser> browser,
                                        CefRefPtr<CefFrame> frame,
                                        CefRefPtr<CefRequest> request,
                                        CefRefPtr<CefResponse> response,
                                        URLRequestStatus status,
                                        int64_t received_content_length) override;
    virtual void OnProtocolExecution(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefRequest> request,
                                     bool& allow_os_execution) override;

    // CefCookieAccessFilter interface implementation
    virtual bool CanSendCookie(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               CefRefPtr<CefRequest> request,
                               const CefCookie& cookie) override;
    virtual bool CanSaveCookie(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               CefRefPtr<CefRequest> request,
                               CefRefPtr<CefResponse> response,
                               const CefCookie& cookie) override;

    // CefDownloadHandler interface implementation
    virtual bool CanDownload(CefRefPtr<CefBrowser> browser,
                             const CefString& url,
                             const CefString& request_method) override;
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    virtual void OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefDownloadItem> download_item,
                                  const CefString& suggested_name,
                                  CefRefPtr<CefBeforeDownloadCallback> callback) override;
#else
    //Newer CEF versions
    virtual bool OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefDownloadItem> download_item,
                                  const CefString& suggested_name,
                                  CefRefPtr<CefBeforeDownloadCallback> callback) override;
#endif
    virtual void OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                                   CefRefPtr<CefDownloadItem> download_item,
                                   CefRefPtr<CefDownloadItemCallback> callback) override;

    // CefDialogHandler interface implementation
#if CEF_VERSION_MAJOR <= 109
    //CEF 109 version
    virtual bool OnFileDialog(CefRefPtr<CefBrowser> browser,
                              FileDialogMode mode,
                              const CefString& title,
                              const CefString& default_file_path,
                              const std::vector<CefString>& accept_filters,
                              CefRefPtr<CefFileDialogCallback> callback) override;
#else
    //Newer CEF versions
    virtual bool OnFileDialog(CefRefPtr<CefBrowser> browser,
                              FileDialogMode mode,
                              const CefString& title,
                              const CefString& default_file_path,
                              const std::vector<CefString>& accept_filters,
                              const std::vector<CefString>& accept_extensions,
                              const std::vector<CefString>& accept_descriptions,
                              CefRefPtr<CefFileDialogCallback> callback) override;
#endif

    // CefFocusHandler related interfaces
    virtual void OnTakeFocus(CefRefPtr<CefBrowser> browser, bool next) override;
    virtual bool OnSetFocus(CefRefPtr<CefBrowser> browser, FocusSource source) override;
    virtual void OnGotFocus(CefRefPtr<CefBrowser> browser) override;

private:
    /** Handles popup window creation (internal implementation of OnBeforePopup)
    * @param [in] browser Browser object
    * @param [in] frame Frame that initiated the popup
    * @param [in] popup_id Popup window ID (only valid in newer CEF versions)
    * @param [in] target_url Target URL of the popup window
    * @param [in] target_frame_name Name of the target frame
    * @param [in] target_disposition How the window is opened
    * @param [in] user_gesture Whether it was triggered by a user gesture
    * @param [in] popupFeatures Popup window features
    * @param [in] windowInfo Window information for the popup window
    * @param [in] client CefClient object for the popup window
    * @param [in] settings Browser settings for the popup window
    * @param [in] extra_info Additional information
    * @param [out] no_javascript_access Returns whether JS access is disallowed
    * @return Returns true if the application creates the popup itself, false if it is handed to the default implementation
    */
    bool DoOnBeforePopup(CefRefPtr<CefBrowser> browser,
                         CefRefPtr<CefFrame> frame,
                         int popup_id,
                         const CefString& target_url,
                         const CefString& target_frame_name,
                         CefLifeSpanHandler::WindowOpenDisposition target_disposition,
                         bool user_gesture,
                         const CefPopupFeatures& popupFeatures,
                         CefWindowInfo& windowInfo,
                         CefRefPtr<CefClient>& client,
                         CefBrowserSettings& settings,
                         CefRefPtr<CefDictionaryValue>& extra_info,
                         bool* no_javascript_access);

#ifdef DUI_BUILD_FOR_WIN
    /** Performs a system drag-and-drop operation (Windows platform)
    * @param [in] browser Browser object
    * @param [in] drag_data Data being dragged
    * @param [in] allowed_ops Allowed drag operation types
    * @param [in] x X coordinate of the drag start point (view coordinates)
    * @param [in] y Y coordinate of the drag start point (view coordinates)
    */
    void DoDragDrop(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> drag_data, CefRenderHandler::DragOperationsMask allowed_ops, int x, int y);
#endif

    /** Registers the DragDrop interface
    */
    void RegisterDropTarget();

    /** Unregisters the DragDrop interface
    */
    void UnregisterDropTarget();

private:
    /** Multithreaded data synchronization lock
    */
    std::mutex m_dataMutex;

    CefRefPtr<CefBrowser> m_browser;
    CefWindowHandle m_hCefWindowHandle;
    std::vector<CefRefPtr<CefBrowser>> m_browserList;
    ControlPtrT<ui::Window> m_spWindow; 

    // Delegate interface for handling browser events
    CefBrowserHandlerDelegate* m_pHandlerDelegate;

    // Control position
    UiRect m_rcCefControl;

    // List of tasks to execute after the Browser object is created
    CefUnregistedCallbackList<ui::StdClosure> m_taskListAfterCreated;

    // Drag type of the current drag operation
    CefRenderHandler::DragOperation m_currentDragOperation;

    // Whether the associated window has been closed
    std::atomic<bool> m_bHostWindowClosed;

#ifdef DUI_BUILD_FOR_WIN
    // Windows platform drop target interface
    std::shared_ptr<CefOsrDropTarget> m_pDropTarget;
#endif

    // CEF reference-counting macro implementation
    IMPLEMENT_REFCOUNTING(CefBrowserHandler);
};
}

#endif //DUI_BUILD_FOR_CEF

#endif //UI_CEF_CONTROL_BROWSER_HANDLER_H_
