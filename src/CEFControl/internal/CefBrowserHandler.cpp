#include "dui/CEFControl/internal/CefBrowserHandler.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/CefManager.h"
#include "dui/CEFControl/CefWindowUtils.h"
#include "dui/CEFControl/internal/CefIPCStringDefs.h"
#include "dui/CEFControl/internal/CefJSBridge.h"
#include "dui/CEFControl/internal/CefBrowserHandlerDelegate.h"

#ifdef DUI_BUILD_FOR_WIN
    #include "dui/CEFControl/internal/Windows/osr_dragdrop_win.h"
    #include "dui/CEFControl/internal/Windows/CefOsrDropTarget.h"
#endif

#include "dui/Core/GlobalManager.h"
#include "dui/Core/Control.h"
#include "dui/Core/Window.h"

#if defined (DUI_BUILD_FOR_SDL)
    #include "dui/Core/VideoDriverUtil_SDL.h"
#endif

#pragma warning (push)
#pragma warning (disable:4100 4324)

namespace ui
{
/** 判断当前是否使用Wayland视频驱动
*   说明：视频驱动是进程级属性，与窗口无关，这里保留窗口参数以兼容现有调用点
*/
static bool IsWindowOnWayland(const ui::Window* pWindow)
{
    (void)pWindow;
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_LINUX_LIKE)
    return VideoDriverUtil::IsWayland();
#else
    return false;
#endif
}

CefBrowserHandler::CefBrowserHandler():
    m_pHandlerDelegate(nullptr),
    m_hCefWindowHandle(0),
    m_bHostWindowClosed(false)
{
}

CefBrowserHandler::~CefBrowserHandler()
{
    ASSERT(m_browserList.empty());
}

void CefBrowserHandler::SetHostWindow(ui::Window* window)
{
    GlobalManager::Instance().AssertUIThread();
    m_spWindow = window;
}

void CefBrowserHandler::SetHandlerDelegate(CefBrowserHandlerDelegate* handler)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_pHandlerDelegate != nullptr) {
        // Unregister the DragDrop interface
        UnregisterDropTarget();
    }
    m_pHandlerDelegate = handler;
    if (m_pHandlerDelegate != nullptr) {
        // Register the DragDrop interface
        RegisterDropTarget();
    }
}

void CefBrowserHandler::RegisterDropTarget()
{
    GlobalManager::Instance().AssertUIThread();
#ifdef DUI_BUILD_FOR_WIN
    if (CefManager::GetInstance()->IsEnableOffScreenRendering()) {
        // Off-screen rendering mode
        if ((m_pHandlerDelegate != nullptr) && (m_pDropTarget == nullptr)) {
            HWND hWnd = nullptr;
            Control* pCefControl = m_pHandlerDelegate->GetCefControl();
            if ((pCefControl != nullptr) && (pCefControl->GetWindow() != nullptr)) {
                hWnd = pCefControl->GetWindow()->NativeWnd()->GetHWND();
                ASSERT(::IsWindow(hWnd));
                if (::IsWindow(hWnd)) {
                    std::shared_ptr<client::DropTargetWin> pDropTargetWin = std::make_shared<client::DropTargetWin>(hWnd, this);
                    m_pDropTarget = std::make_shared<CefOsrDropTarget>(pDropTargetWin);
                }
            }
        }
    }
#endif
}

void CefBrowserHandler::UnregisterDropTarget()
{
    GlobalManager::Instance().AssertUIThread();
#ifdef DUI_BUILD_FOR_WIN
    m_pDropTarget.reset();
#endif
}

ControlDropTarget_Windows* CefBrowserHandler::GetControlDropTarget()
{
    GlobalManager::Instance().AssertUIThread();
#ifdef DUI_BUILD_FOR_WIN
    return m_pDropTarget.get();
#else
    return nullptr;
#endif
}

void CefBrowserHandler::SetViewRect(const UiRect& rc)
{
    if (m_bHostWindowClosed) {
        return;
    }
    else {
        std::lock_guard<std::mutex> threadGuard(m_dataMutex);
        m_rcCefControl = rc;
    }
    // Call the WasResized interface. After the call, CefBrowserHandler will call the GetViewRect interface to obtain the new position of the browser object
    CefRefPtr<CefBrowserHost> pCefBrowserHost = GetBrowserHost();
    if (pCefBrowserHost != nullptr) {
        pCefBrowserHost->WasResized();
    }
}

UiRect CefBrowserHandler::GetViewRect()
{
    std::lock_guard<std::mutex> threadGuard(m_dataMutex);
    UiRect rc = m_rcCefControl;
    return rc;
}

CefRefPtr<CefBrowserHost> CefBrowserHandler::GetBrowserHost()
{
    std::lock_guard<std::mutex> threadGuard(m_dataMutex);
    if (m_browser.get()) {
        return m_browser->GetHost();
    }
    return nullptr;
}

CefWindowHandle CefBrowserHandler::GetCefWindowHandle()
{
    std::lock_guard<std::mutex> threadGuard(m_dataMutex);
    CefWindowHandle hWindowHandle = 0;
    if (m_browser.get() && m_browser->GetHost().get()) {
        hWindowHandle = m_browser->GetHost()->GetWindowHandle();
        if (hWindowHandle == 0) {
            hWindowHandle = m_hCefWindowHandle;
        }
    }
    return hWindowHandle;
}

CefUnregisterCallback CefBrowserHandler::AddAfterCreateTask(const ui::StdClosure& cb)
{
    return m_taskListAfterCreated.AddCallback(cb);
}

void CefBrowserHandler::SetHostWindowClosed(bool bHostWindowClosed)
{
    m_bHostWindowClosed = bHostWindowClosed;
}

bool CefBrowserHandler::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                                 CefRefPtr<CefFrame> frame,
                                                 CefProcessId /*source_process*/,
                                                 CefRefPtr<CefProcessMessage> message)
{
    if (m_bHostWindowClosed) {
        return false;
    }
    // Handle messages sent from the render process
    std::string message_name = message->GetName();
    CefRefPtr<CefListValue> args = message->GetArgumentList();
    if (args == nullptr) {
        return false;
    }
    if (message_name == kFocusedNodeChangedMessage) {
        CefDOMNode::Type type = (CefDOMNode::Type)args->GetInt(0);
        bool bText = args->GetBool(1);
        bool bEditable = args->GetBool(2);

        CefRect nodeRect;
        nodeRect.x = args->GetInt(3);
        nodeRect.y = args->GetInt(4);
        nodeRect.width = args->GetInt(5);
        nodeRect.height = args->GetInt(6);

        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, browser, frame, type, bText, bEditable, nodeRect]() {
                if (m_pHandlerDelegate) {
                    m_pHandlerDelegate->OnFocusedNodeChanged(browser, frame, type, bText, bEditable, nodeRect);
                }
            }));
        return true;
    }
    else if (message_name == kCallCppFunctionMessage) {
        CefString fun_name = args->GetString(0);
        CefString param = args->GetString(1);
        int js_callback_id = args->GetInt(2);

        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, fun_name, param, js_callback_id, browser, frame]() {
                if (m_pHandlerDelegate) {
                    m_pHandlerDelegate->OnExecuteCppFunc(fun_name, param, js_callback_id, browser, frame);
                }
            }));
        return true;
    }
    else if (message_name == kExecuteCppCallbackMessage) {
        CefString param = args->GetString(0);
        int callback_id = args->GetInt(1);

        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, callback_id, param]() {
            if (m_pHandlerDelegate) {
                m_pHandlerDelegate->OnExecuteCppCallbackFunc(callback_id, param);
            }
        }));
        return true;
    }
    return false;
}

bool CefBrowserHandler::DoOnBeforePopup(CefRefPtr<CefBrowser> browser,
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
                                        bool* no_javascript_access)
{
    // Let the new link open in the original browser object
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        //返回true表示取消CEF创建新窗口（由业务在控件内加载新链接），返回false表示允许CEF创建新窗口
        return m_pHandlerDelegate->OnBeforePopup(browser, frame, popup_id, target_url, target_frame_name, target_disposition, user_gesture, popupFeatures, windowInfo, client, settings, extra_info, no_javascript_access);
    }
    // By default, popup windows are prohibited
    return true;
}

#if CEF_VERSION_MAJOR > 109
//CEF newer versions
// CefLifeSpanHandler methods
bool CefBrowserHandler::OnBeforePopup(CefRefPtr<CefBrowser> browser,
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
                                      bool* no_javascript_access)
{
    if (m_bHostWindowClosed) {
        return true;
    }
    return DoOnBeforePopup(browser, frame, popup_id,
                           target_url, target_frame_name, target_disposition,
                           user_gesture, popupFeatures, windowInfo,
                           client, settings, extra_info,
                           no_javascript_access);
}

void CefBrowserHandler::OnBeforePopupAborted(CefRefPtr<CefBrowser> browser, int popup_id)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnBeforePopupAborted)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnBeforePopupAborted, m_pHandlerDelegate, browser, popup_id));
    }
}

void CefBrowserHandler::OnBeforeDevToolsPopup(CefRefPtr<CefBrowser> /*browser*/,
                                              CefWindowInfo& /*windowInfo*/,
                                              CefRefPtr<CefClient>& /*client*/,
                                              CefBrowserSettings& /*settings*/,
                                              CefRefPtr<CefDictionaryValue>& /*extra_info*/,
                                              bool* /*use_default_window*/)
{
}
#else
bool CefBrowserHandler::OnBeforePopup(CefRefPtr<CefBrowser> browser,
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
                                      bool* no_javascript_access)
{
    if (m_bHostWindowClosed) {
        return true;
    }
    return DoOnBeforePopup(browser, frame, 0,
                           target_url, target_frame_name, target_disposition,
                           user_gesture, popupFeatures, windowInfo,
                           client, settings, extra_info,
                           no_javascript_access);
}
#endif

void CefBrowserHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (browser == nullptr) {
        return;
    }
    else {
        std::lock_guard<std::mutex> threadGuard(m_dataMutex);
        // This window handle can be obtained on the TID_UI thread immediately, but it can no longer be obtained when the call is transferred to the main thread (there is a delay).
        auto hWndowHandle = browser->GetHost()->GetWindowHandle();//when the browser is dev tools, this returns nullptr, otherwise it is a non-null value
        if (m_browserList.empty()) {
            m_hCefWindowHandle = hWndowHandle;
            m_browser = browser;
        }
        else {
            ASSERT(browser->IsPopup());
        }
        auto it = std::find_if(m_browserList.begin(), m_browserList.end(), [browser](const CefRefPtr<CefBrowser>& item) {
            return item->IsSame(browser);
            });
        if (it == m_browserList.end()) {
            m_browserList.push_back(browser);
            CefManager::GetInstance()->AddBrowserCount();
        }
    }

    if (m_bHostWindowClosed) {
        return;
    }

    if (CefManager::GetInstance()->IsEnableOffScreenRendering() && (browser->GetHost() != nullptr)) {
        //通知CEF屏幕信息已变化：
        //CEF创建浏览器时，可能早于窗口的DPI和尺寸最终确定，这里在创建完成后刷新一次，
        //确保device_scale_factor和屏幕区域信息生效(影响页面布局的缩放比例和弹出窗口区域)。
        browser->GetHost()->NotifyScreenInfoChanged();
    }

    GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, browser](){
        if (m_pHandlerDelegate != nullptr) {
            // In windowed mode, after the browser is created, let the upper layer update its own position; because in the asynchronous state, the Cef window may not have been created yet when the upper layer updates the position
            m_pHandlerDelegate->UpdateCefWindowPos();
        }

        m_taskListAfterCreated();
        m_taskListAfterCreated.Clear();

        if (m_pHandlerDelegate) {
            m_pHandlerDelegate->OnAfterCreated(browser);
        }
    }));
}

void CefBrowserHandler::CloseAllBrowsers(bool bForceClose)
{
    std::vector<CefRefPtr<CefBrowserHost>> cefBrowserHostList;
    {
        std::lock_guard<std::mutex> threadGuard(m_dataMutex);
        for (auto pCefBrowser : m_browserList) {
            CefRefPtr<CefBrowserHost> spCefBrowserHost;
            if (pCefBrowser != nullptr) {
                spCefBrowserHost = pCefBrowser->GetHost();
            }
            if (spCefBrowserHost != nullptr) {
                cefBrowserHostList.push_back(spCefBrowserHost);
            }
        }
        // When there are multiple browsers, close them in reverse order
        if (!cefBrowserHostList.empty()) {
            std::reverse(cefBrowserHostList.begin(), cefBrowserHostList.end());
        }
    }
    for (CefRefPtr<CefBrowserHost> spCefBrowserHost : cefBrowserHostList) {
        if (spCefBrowserHost != nullptr) {
            spCefBrowserHost->CloseBrowser(bForceClose);
        }
    }
}

bool CefBrowserHandler::DoClose(CefRefPtr<CefBrowser> browser)
{
    return false;
}

void CefBrowserHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (browser == nullptr) {
        return;
    }
    else {
        std::lock_guard<std::mutex> threadGuard(m_dataMutex);
        auto it = std::find_if(m_browserList.begin(), m_browserList.end(), [&](const CefRefPtr<CefBrowser>& item) {
            return item->IsSame(browser);
            });
        if (it != m_browserList.end()) {
            auto closed_browser = *it;
            m_browserList.erase(it);
            if (closed_browser->IsSame(m_browser)) {
                ASSERT(m_browserList.empty());
                m_browser = nullptr;
                m_hCefWindowHandle = 0;
            }
            CefManager::GetInstance()->SubBrowserCount();
        }
    }

    if (m_bHostWindowClosed) {
        return;
    }
    GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, browser](){
        if (m_pHandlerDelegate) {
            m_pHandlerDelegate->OnBeforeClose(browser);
        }
    }));
}

// CefRenderHandler methods

CefRefPtr<CefAccessibilityHandler> CefBrowserHandler::GetAccessibilityHandler()
{
    return nullptr;
}

bool CefBrowserHandler::GetRootScreenRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    rect = { 0, 0, 1, 1 }; //Avoid returning 0, which would trigger a DCHECK error inside CEF
    if (m_bHostWindowClosed) {        
        return false;
    }
    ControlPtrT<ui::Window> spWindow = m_spWindow;
    if ((spWindow == nullptr) || !spWindow->IsWindow()) {
        return false;
    }
#ifdef DUI_BUILD_FOR_WIN
    //Windows platform
    RECT window_rect = { 0 };
    HWND root_window = GetAncestor(spWindow->NativeWnd()->GetHWND(), GA_ROOT);
    if (::GetWindowRect(root_window, &window_rect)) {
        rect = CefRect(window_rect.left, window_rect.top, window_rect.right - window_rect.left, window_rect.bottom - window_rect.top);
    }
    else {
        UiRect rcWindow;
        spWindow->GetWindowRect(rcWindow);
        rect = CefRect(rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height());
    }
#else
    //Other platforms
    UiRect rcWindow;
    spWindow->GetWindowRect(rcWindow);
    rect = CefRect(rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height());
#endif
    if (rect.width <= 0) {
        rect.width = 1;
    }
    if (rect.height <= 0) {
        rect.height = 1;
    }
    return true;
}

void CefBrowserHandler::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    rect = { 0, 0, 1, 1 }; //Avoid returning 0, which would trigger a DCHECK error inside CEF
    if (m_bHostWindowClosed) {
        return;
    }
    ControlPtrT<ui::Window> spWindow = m_spWindow;
    if ((spWindow == nullptr) || !spWindow->IsWindow()) {
        return;
    }
    if (m_pHandlerDelegate) {
        UiRect rect_cef_control;
        {
            std::lock_guard<std::mutex> threadGuard(m_dataMutex);
            rect_cef_control = m_rcCefControl;
        }
        rect.x = 0;
        rect.y = 0;
        rect.width = rect_cef_control.right - rect_cef_control.left;
        rect.height = rect_cef_control.bottom - rect_cef_control.top;
        if (CefManager::GetInstance()->IsEnableOffScreenRendering() && !IsWindowOnWayland(spWindow.get())) {
            //离屏渲染模式，需要传给原始宽度和高度，因为CEF内部会进一步做DPI自适应
            //(Wayland下例外：CEF的视图坐标使用设备像素，见GetScreenPoint)
            spWindow->Dpi().UnscaleInt(rect.width);
            spWindow->Dpi().UnscaleInt(rect.height);
        }
    }
    if (rect.width <= 0) {
        rect.width = 1;
    }
    if (rect.height <= 0) {
        rect.height = 1;
    }
}

bool CefBrowserHandler::GetScreenPoint(CefRefPtr<CefBrowser> browser, int viewX, int viewY, int& screenX, int& screenY)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (m_bHostWindowClosed) {
        return false;
    }
    ControlPtrT<ui::Window> spWindow = m_spWindow;
    if ((spWindow == nullptr) || !spWindow->IsWindow()) {
        return false;
    }

    // Convert the point from view coordinates to actual screen coordinates.
    ui::UiPoint screen_pt = { viewX, viewY};
    if (CefManager::GetInstance()->IsEnableOffScreenRendering() && !IsWindowOnWayland(spWindow.get())) {
        //离屏渲染模式下，给到的参数是原始坐标，未经DPI自适应，所以需要做DPI自适应处理
        //(Wayland下例外：CEF的视图坐标使用设备像素，无需换算)
        spWindow->Dpi().ScaleInt(screen_pt.x);
        spWindow->Dpi().ScaleInt(screen_pt.y);
    }
    // Convert the page coordinates to window client area coordinates, otherwise the position of the context menu popped up by the page is incorrect
    UiRect rect_cef_control;
    {
        std::lock_guard<std::mutex> threadGuard(m_dataMutex);
        rect_cef_control = m_rcCefControl;
    }
    screen_pt.x = screen_pt.x + rect_cef_control.left;
    screen_pt.y = screen_pt.y + rect_cef_control.top;
#if defined (DUI_BUILD_FOR_WIN)  || defined (DUI_BUILD_FOR_MACOS) 
    //Windows/MacOS: need to convert to screen coordinates; the Linux platform does not
    spWindow->ClientToScreen(screen_pt);
#endif
    screenX = screen_pt.x;
    screenY = screen_pt.y;

#if defined (DUI_BUILD_FOR_MACOS)
    //MacOS: screen coordinates have the bottom-left corner of the screen as the origin, so conversion is required
    UiRect rcMonitor;
    spWindow->GetMonitorRect(rcMonitor);
    screenY = rcMonitor.Height() - screenY;
#endif
    return true;
}

bool CefBrowserHandler::GetScreenInfo(CefRefPtr<CefBrowser> browser, CefScreenInfo& screen_info)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    // Only in off-screen rendering mode is the DPI scale factor handled
    if (!CefManager::GetInstance()->IsEnableOffScreenRendering()) {
        return false;
    }
    if (m_bHostWindowClosed) {
        return false;
    }
    ControlPtrT<ui::Window> spWindow = m_spWindow;
    if ((spWindow == nullptr) || !spWindow->IsWindow()) {
        return false;
    }
#if defined (DUI_BUILD_FOR_LINUX_LIKE)
    if (VideoDriverUtil::IsWayland()) {
        //Wayland下，客户端无法获取窗口在全局屏幕中的位置，需要为CEF提供一个“虚拟屏幕”：
        //坐标单位为DIP，原点为窗口客户区左上角，与GetScreenPoint返回的坐标保持一致。
        //注意：
        //1. 如果屏幕信息中的矩形为空，CEF会使用GetViewRect的返回值，
        //   导致device_scale_factor不生效(页面内容不按显示缩放比渲染)，
        //   同时右键菜单等弹出窗口因缺少有效的可用区域而显示在视图中心；
        //2. 因此这里始终填充rect和available_rect，并返回true(即使缩放比例为100%)。
        UiRect rcClient;
        spWindow->GetClientRect(rcClient);
        int32_t nWidth = rcClient.Width();
        int32_t nHeight = rcClient.Height();
        spWindow->Dpi().UnscaleInt(nWidth);  //窗口客户区宽度(DIP)
        spWindow->Dpi().UnscaleInt(nHeight); //窗口客户区高度(DIP)
        if (nWidth < 1) {
            nWidth = 1;
        }
        if (nHeight < 1) {
            nHeight = 1;
        }
        screen_info.rect = CefRect(0, 0, nWidth, nHeight);
        screen_info.available_rect = screen_info.rect;
        screen_info.device_scale_factor = spWindow->Dpi().GetDisplayScale();
        return true;
    }
#endif

    if (!spWindow->Dpi().IsDisplayScaled()) {
        return false;
    }
    else {
        screen_info.device_scale_factor = spWindow->Dpi().GetDisplayScale();
        return true;
    }    
}

void CefBrowserHandler::OnPopupShow(CefRefPtr<CefBrowser> browser, bool show)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnPopupShow, m_pHandlerDelegate, browser, show));
    }
}

void CefBrowserHandler::OnPopupSize(CefRefPtr<CefBrowser> browser, const CefRect& rect)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnPopupSize, m_pHandlerDelegate, browser, rect));
    }
}

void CefBrowserHandler::OnPaint(CefRefPtr<CefBrowser> browser,
                                PaintElementType type,
                                const RectList& dirtyRects,
                                const void* buffer,
                                int width,
                                int height)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnPaint(browser, type, dirtyRects, buffer, width, height);
    }
}
#if CEF_VERSION_MAJOR <= 109
//CEF 109 version
void CefBrowserHandler::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList& dirtyRects, void* shared_handle)
{
}
#else
//CEF newer versions
void CefBrowserHandler::OnAcceleratedPaint(CefRefPtr<CefBrowser> browser, PaintElementType type, const RectList& dirtyRects, const CefAcceleratedPaintInfo& info)
{
}
#endif

void CefBrowserHandler::GetTouchHandleSize(CefRefPtr<CefBrowser> browser,
                                           cef_horizontal_alignment_t orientation,
                                           CefSize& size)
{
}

void CefBrowserHandler::OnTouchHandleStateChanged(CefRefPtr<CefBrowser> browser, const CefTouchHandleState& state)
{
}

void CefBrowserHandler::OnScrollOffsetChanged(CefRefPtr<CefBrowser> browser, double x, double y)
{
}

void CefBrowserHandler::OnImeCompositionRangeChanged(CefRefPtr<CefBrowser> browser,
                                                     const CefRange& selected_range,
                                                     const RectList& character_bounds)
{
    // This function only has callback events in OSR mode
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnImeCompositionRangeChanged(browser, selected_range, character_bounds);
    }
}

void CefBrowserHandler::OnTextSelectionChanged(CefRefPtr<CefBrowser> browser, const CefString& selected_text, const CefRange& selected_range)
{
}

void CefBrowserHandler::OnVirtualKeyboardRequested(CefRefPtr<CefBrowser> browser, TextInputMode input_mode)
{
}

bool CefBrowserHandler::StartDragging(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefDragData> drag_data,
                                      CefRenderHandler::DragOperationsMask allowed_ops,
                                      int x,
                                      int y)
{
    if (m_bHostWindowClosed) {
        return false;
    }
    ASSERT(CefCurrentlyOn(TID_UI));
    // Function: drag-and-drop inside the web page starts (this interface is only called in off-screen rendering mode)
    if (!CefManager::GetInstance()->IsEnableOffScreenRendering()) {
        return false;
    }
#ifdef DUI_BUILD_FOR_WIN
    if (!m_pHandlerDelegate) {
        return false;
    }

    if ((browser == nullptr) || (browser->GetHost() == nullptr)) {
        return false;
    }
    
    // Switch to the UI thread and perform the DoDragDrop operation
    GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandler::DoDragDrop, this, browser, drag_data, allowed_ops, x, y));
    return true;
#else
    return false;
#endif
}

#ifdef DUI_BUILD_FOR_WIN

void CefBrowserHandler::DoDragDrop(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> drag_data, CefRenderHandler::DragOperationsMask allowed_ops, int x, int y)
{
    if (m_bHostWindowClosed) {
        return;
    }
    if (!m_pHandlerDelegate) {
        return;
    }

    if ((browser == nullptr) || (browser->GetHost() == nullptr)) {
        return;
    }
    ControlPtrT<ui::Window> spWindow = m_spWindow;
    if ((spWindow == nullptr) || !spWindow->IsWindow()) {
        return;
    }

    CefBrowserHost::DragOperationsMask result = client::OsrStartDragging(drag_data, allowed_ops, x, y);
    UiPoint pt = {};
    if (spWindow != nullptr) {
        spWindow->GetCursorPos(pt);
        spWindow->ScreenToClient(pt);
    }
    if (m_pHandlerDelegate != nullptr) {
        m_pHandlerDelegate->ClientToControl(pt);
    }
    if (browser->GetHost() != nullptr) {
        browser->GetHost()->DragSourceEndedAt(pt.x, pt.y, result);
        browser->GetHost()->DragSourceSystemDragEnded();
    }
}

#endif

void CefBrowserHandler::UpdateDragCursor(CefRefPtr<CefBrowser> browser, CefRenderHandler::DragOperation operation)
{
    if (m_bHostWindowClosed) {
        return;
    }
    ASSERT(CefCurrentlyOn(TID_UI));
    m_currentDragOperation = operation;
}

CefBrowserHost::DragOperationsMask CefBrowserHandler::OnDragEnter(CefRefPtr<CefDragData> drag_data, CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect)
{
    if (m_bHostWindowClosed) {
        return DRAG_OPERATION_NONE;
    }
    if ((m_browser != nullptr) && (m_browser->GetHost() != nullptr)) {
        UiPoint pt = { ev.x, ev.y };
        if (m_pHandlerDelegate) {
            m_pHandlerDelegate->ClientToControl(pt);
        }
        ev.x = pt.x;
        ev.y = pt.y;
        m_browser->GetHost()->DragTargetDragEnter(drag_data, ev, effect);
        m_browser->GetHost()->DragTargetDragOver(ev, effect);
    }
    return m_currentDragOperation;
}

CefBrowserHost::DragOperationsMask CefBrowserHandler::OnDragOver(CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect)
{
    if (m_bHostWindowClosed) {
        return DRAG_OPERATION_NONE;
    }
    if ((m_browser != nullptr) && (m_browser->GetHost() != nullptr)) {
        UiPoint pt = { ev.x, ev.y };
        if (m_pHandlerDelegate) {
            m_pHandlerDelegate->ClientToControl(pt);
        }
        ev.x = pt.x;
        ev.y = pt.y;
        m_browser->GetHost()->DragTargetDragOver(ev, effect);
    }
    return m_currentDragOperation;
}

void CefBrowserHandler::OnDragLeave()
{
    if (m_bHostWindowClosed) {
        return;
    }
    if ((m_browser != nullptr) && (m_browser->GetHost() != nullptr)) {
        m_browser->GetHost()->DragTargetDragLeave();
    }
}

CefBrowserHost::DragOperationsMask CefBrowserHandler::OnDrop(CefMouseEvent ev, CefBrowserHost::DragOperationsMask effect)
{
    if (m_bHostWindowClosed) {
        return DRAG_OPERATION_NONE;
    }
    if ((m_browser != nullptr) && (m_browser->GetHost() != nullptr)) {
        UiPoint pt = { ev.x, ev.y };
        if (m_pHandlerDelegate != nullptr) {
            m_pHandlerDelegate->ClientToControl(pt);
        }
        ev.x = pt.x;
        ev.y = pt.y;
        m_browser->GetHost()->DragTargetDragOver(ev, effect);
        m_browser->GetHost()->DragTargetDrop(ev);
    }
    return m_currentDragOperation;
}

// CefContextMenuHandler methods
void CefBrowserHandler::OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
                                            CefRefPtr<CefFrame> frame,
                                            CefRefPtr<CefContextMenuParams> params,
                                            CefRefPtr<CefMenuModel> model)
{
    if (m_bHostWindowClosed) {
        return;
    }
    ASSERT(CefCurrentlyOn(TID_UI));

    if (m_pHandlerDelegate) {
        m_pHandlerDelegate->OnBeforeContextMenu(browser, frame, params, model);
    }
    else  if ((params != nullptr) && (model != nullptr)) {
        // Customize the context menu...
        if ((params->GetTypeFlags() & (CM_TYPEFLAG_PAGE | CM_TYPEFLAG_FRAME)) != 0) {
            if (model->GetCount() > 0) {
                // Disable the context menu
                model->Clear();
            }
        }
    }
}

bool CefBrowserHandler::RunContextMenu(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, CefRefPtr<CefMenuModel> model, CefRefPtr<CefRunContextMenuCallback> callback)
{
    return false;
}

bool CefBrowserHandler::OnContextMenuCommand(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefContextMenuParams> params, int command_id, EventFlags event_flags)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnContextMenuCommand(browser, frame, params, command_id, event_flags);
    }
    return false;        
}

void CefBrowserHandler::OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnContextMenuDismissed(browser, frame);
    }
}

bool CefBrowserHandler::RunQuickMenu(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     const CefPoint& location,
                                     const CefSize& size,
                                     QuickMenuEditStateFlags edit_state_flags,
                                     CefRefPtr<CefRunQuickMenuCallback> callback)
{
    return false;
}

bool CefBrowserHandler::OnQuickMenuCommand(CefRefPtr<CefBrowser> browser,
                                           CefRefPtr<CefFrame> frame,
                                           int command_id,
                                           EventFlags event_flags)
{
    return false;
}

void CefBrowserHandler::OnQuickMenuDismissed(CefRefPtr<CefBrowser> browser,
                                             CefRefPtr<CefFrame> frame)
{
}

// CefDisplayHandler methods
void CefBrowserHandler::OnAddressChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const CefString& url)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnAddressChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnAddressChange, m_pHandlerDelegate, browser, frame, url));
    }
}

void CefBrowserHandler::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnTitleChange, m_pHandlerDelegate, browser, title));
    }
}

void CefBrowserHandler::OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString>& icon_urls)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnFaviconURLChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnFaviconURLChange, m_pHandlerDelegate, browser, icon_urls));
    }
}

void CefBrowserHandler::OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool fullscreen)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnFullscreenModeChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnFullscreenModeChange, m_pHandlerDelegate, browser, fullscreen));
    }
}

bool CefBrowserHandler::OnTooltip(CefRefPtr<CefBrowser> browser, CefString& text)
{
    return false;
}

void CefBrowserHandler::OnStatusMessage(CefRefPtr<CefBrowser> browser, const CefString& value)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnStatusMessage)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnStatusMessage, m_pHandlerDelegate, browser, value));
    }
}

bool CefBrowserHandler::OnConsoleMessage(CefRefPtr<CefBrowser> /*browser*/,
                                         cef_log_severity_t /*level*/,
                                         const CefString& /*message*/,
                                         const CefString& /*source*/,
                                         int /*line*/)
{
    // Log a console message...
    return true;
}

bool CefBrowserHandler::OnAutoResize(CefRefPtr<CefBrowser> browser, const CefSize& new_size)
{
    return false;
}

void CefBrowserHandler::OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnLoadingProgressChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnLoadingProgressChange, m_pHandlerDelegate, browser, progress));
    }
}

bool CefBrowserHandler::OnCursorChange(CefRefPtr<CefBrowser> browser,
                                       CefCursorHandle cursor,
                                       cef_cursor_type_t type,
                                       const CefCursorInfo& custom_cursor_info)
{
    if (m_bHostWindowClosed) {
        return false;
    }
    if (!CefManager::GetInstance()->IsEnableOffScreenRendering()) {
        // In child window mode, the cursor does not need to be set, otherwise the cursor will be abnormal
        return false;
    }
    else {
        // Off-screen rendering mode: the cursor needs to be set        
#ifdef DUI_BUILD_FOR_WAYLAND
        // Since native backend does not expose cursor setting events internally, the native backend cursor must be set proactively to ensure the cursor is correct (native backend internally sets the cursor, which overrides the cursor set here)
        if (m_pHandlerDelegate && !m_bHostWindowClosed) {
            GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnCursorChange, m_pHandlerDelegate, type));
        }
#else
        // In non-native backend mode, the cursor must be set proactively
        SetCefWindowCursor(GetCefWindowHandle(), cursor);
#endif
        return true;
    }
}

void CefBrowserHandler::OnMediaAccessChange(CefRefPtr<CefBrowser> browser,
                                            bool has_video_access,
                                            bool has_audio_access)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnMediaAccessChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnMediaAccessChange, m_pHandlerDelegate, browser, has_video_access, has_audio_access));
    }
}

bool CefBrowserHandler::OnDragEnter(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> dragData, CefDragHandler::DragOperationsMask mask)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnDragEnter(browser, dragData, mask);
    }
    return false;
}

void CefBrowserHandler::OnDraggableRegionsChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::vector<CefDraggableRegion>& regions)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnDraggableRegionsChanged)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnDraggableRegionsChanged, m_pHandlerDelegate, browser, frame, regions));
    }
}

// CefLoadHandler methods
void CefBrowserHandler::OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnLoadingStateChange)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnLoadingStateChange, m_pHandlerDelegate, browser, isLoading, canGoBack, canGoForward));
    }
}

void CefBrowserHandler::OnLoadStart(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    TransitionType transition_type)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnLoadStart)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnLoadStart, m_pHandlerDelegate, browser, frame, transition_type));
    }
}

void CefBrowserHandler::OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnLoadEnd)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnLoadEnd, m_pHandlerDelegate, browser, frame, httpStatusCode));
    }
}

void CefBrowserHandler::OnLoadError(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, ErrorCode errorCode, const CefString& errorText, const CefString& failedUrl)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnLoadError)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnLoadError, m_pHandlerDelegate, browser, frame, errorCode, errorText, failedUrl));
    }
}

bool CefBrowserHandler::OnJSDialog(CefRefPtr<CefBrowser> /*browser*/,
                                   const CefString& /*origin_url*/,
                                   JSDialogType /*dialog_type*/,
                                   const CefString& /*message_text*/,
                                   const CefString& /*default_prompt_text*/,
                                   CefRefPtr<CefJSDialogCallback> callback,
                                   bool& suppress_message)
{
    if (m_bHostWindowClosed) {
        suppress_message = true;
        return false;
    }
    // Prevent the JS dialog from popping up in release mode
    (void)suppress_message;
#ifndef _DEBUG
    suppress_message = true;
#endif

    return false;
}

bool CefBrowserHandler::OnBeforeUnloadDialog(CefRefPtr<CefBrowser> browser,
                                             const CefString& message_text,
                                             bool is_reload,
                                             CefRefPtr<CefJSDialogCallback> callback)
{
    return false;
}

void CefBrowserHandler::OnResetDialogState(CefRefPtr<CefBrowser> browser)
{
}

void CefBrowserHandler::OnDialogClosed(CefRefPtr<CefBrowser> browser)
{
}

bool CefBrowserHandler::OnPreKeyEvent(CefRefPtr<CefBrowser> browser, const CefKeyEvent& event, CefEventHandle os_event, bool* is_keyboard_shortcut)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnPreKeyEvent(browser, event, os_event, is_keyboard_shortcut);
    }
    return false;
}

bool CefBrowserHandler::OnKeyEvent(CefRefPtr<CefBrowser> browser, const CefKeyEvent& event, CefEventHandle os_event)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnKeyEvent(browser, event, os_event);
    }
    return false;
}

// CefRequestHandler methods
bool CefBrowserHandler::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                                       CefRefPtr<CefFrame> frame,
                                       CefRefPtr<CefRequest> request,
                                       bool user_gesture,
                                       bool is_redirect)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnBeforeBrowse(browser, frame, request, user_gesture, is_redirect);
    }    
    return false;
}

bool CefBrowserHandler::OnOpenURLFromTab(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefFrame> frame,
                                         const CefString& target_url,
                                         CefRequestHandler::WindowOpenDisposition target_disposition,
                                         bool user_gesture)
{
    return false;
}

CefRefPtr<CefResourceRequestHandler> CefBrowserHandler::GetResourceRequestHandler(CefRefPtr<CefBrowser> browser,
                                                                                  CefRefPtr<CefFrame> frame,
                                                                                  CefRefPtr<CefRequest> request,
                                                                                  bool is_navigation,
                                                                                  bool is_download,
                                                                                  const CefString& request_initiator,
                                                                                  bool& disable_default_handling)
{
    return this;
}

bool CefBrowserHandler::GetAuthCredentials(CefRefPtr<CefBrowser> browser,
                                           const CefString& origin_url,
                                           bool isProxy,
                                           const CefString& host,
                                           int port,
                                           const CefString& realm,
                                           const CefString& scheme,
                                           CefRefPtr<CefAuthCallback> callback)
{
    return false;
}

bool CefBrowserHandler::OnCertificateError(CefRefPtr<CefBrowser> browser,
                                           cef_errorcode_t cert_error,
                                           const CefString& request_url,
                                           CefRefPtr<CefSSLInfo> ssl_info,
                                           CefRefPtr<CefCallback> callback)
{
    return false;
}

bool CefBrowserHandler::OnSelectClientCertificate(CefRefPtr<CefBrowser> browser,
                                                  bool isProxy,
                                                  const CefString& host,
                                                  int port,
                                                  const X509CertificateList& certificates,
                                                  CefRefPtr<CefSelectClientCertificateCallback> callback)
{
    return false;
}

void CefBrowserHandler::OnRenderViewReady(CefRefPtr<CefBrowser> browser)
{
}

#if CEF_VERSION_MAJOR > 109
//CEF newer versions
bool CefBrowserHandler::OnRenderProcessUnresponsive(CefRefPtr<CefBrowser> browser,
                                                    CefRefPtr<CefUnresponsiveProcessCallback> callback)
{
    return false;
}

void CefBrowserHandler::OnRenderProcessResponsive(CefRefPtr<CefBrowser> browser)
{
}

void CefBrowserHandler::OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser,
                                                  TerminationStatus status,
                                                  int error_code,
                                                  const CefString& error_string)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnRenderProcessTerminated)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnRenderProcessTerminated, m_pHandlerDelegate, browser, status, error_code, error_string));
    }
}
#else
void CefBrowserHandler::OnRenderProcessTerminated(CefRefPtr<CefBrowser> browser, TerminationStatus status)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnRenderProcessTerminated)) {
        ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnRenderProcessTerminated, m_pHandlerDelegate, browser, status, 0, ""));
    }
}
#endif

void CefBrowserHandler::OnDocumentAvailableInMainFrame(CefRefPtr<CefBrowser> browser)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && m_pHandlerDelegate->IsCallbackExists(CefCallbackID::OnDocumentAvailableInMainFrame)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnDocumentAvailableInMainFrame, m_pHandlerDelegate, browser));
    }
}

CefRefPtr<CefCookieAccessFilter> CefBrowserHandler::GetCookieAccessFilter(CefRefPtr<CefBrowser> browser,
                                                                          CefRefPtr<CefFrame> frame,
                                                                          CefRefPtr<CefRequest> request)
{
    if (m_bHostWindowClosed) {
        return nullptr;
    }
    return this;
}

CefResourceRequestHandler::ReturnValue CefBrowserHandler::OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                                                               CefRefPtr<CefFrame> frame,
                                                                               CefRefPtr<CefRequest> request,
                                                                               CefRefPtr<CefCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnBeforeResourceLoad(browser, frame, request, callback);
    }
    return RV_CONTINUE;
}

CefRefPtr<CefResourceHandler> CefBrowserHandler::GetResourceHandler(CefRefPtr<CefBrowser> browser,
                                                                    CefRefPtr<CefFrame> frame,
                                                                    CefRefPtr<CefRequest> request)
{
    return nullptr;
}

void CefBrowserHandler::OnResourceRedirect(CefRefPtr<CefBrowser> browser,
                                           CefRefPtr<CefFrame> frame,
                                           CefRefPtr<CefRequest> request,
                                           CefRefPtr<CefResponse> response,
                                           CefString& new_url)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnResourceRedirect(browser, frame, request, response, new_url);
    }
}

bool CefBrowserHandler::OnResourceResponse(CefRefPtr<CefBrowser> browser,
                                           CefRefPtr<CefFrame> frame,
                                           CefRefPtr<CefRequest> request,
                                           CefRefPtr<CefResponse> response)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnResourceResponse(browser, frame, request, response);
    }
    return false;
}

CefRefPtr<CefResponseFilter> CefBrowserHandler::GetResourceResponseFilter(CefRefPtr<CefBrowser> browser,
                                                                          CefRefPtr<CefFrame> frame,
                                                                          CefRefPtr<CefRequest> request,
                                                                          CefRefPtr<CefResponse> response)
{
    return nullptr;
}

void CefBrowserHandler::OnResourceLoadComplete(CefRefPtr<CefBrowser> browser,
                                               CefRefPtr<CefFrame> frame,
                                               CefRefPtr<CefRequest> request,
                                               CefRefPtr<CefResponse> response,
                                               URLRequestStatus status,
                                               int64_t received_content_length)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnResourceLoadComplete(browser, frame, request, response, status, received_content_length);
    }
}

void CefBrowserHandler::OnProtocolExecution(CefRefPtr<CefBrowser> browser,
                                            CefRefPtr<CefFrame> frame,
                                            CefRefPtr<CefRequest> request,
                                            bool& allow_os_execution)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnProtocolExecution(browser, frame, request, allow_os_execution);
    }
}

bool CefBrowserHandler::CanSendCookie(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame,
                                      CefRefPtr<CefRequest> request,
                                      const CefCookie& cookie)
{
    return true;
}

bool CefBrowserHandler::CanSaveCookie(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame,
                                      CefRefPtr<CefRequest> request,
                                      CefRefPtr<CefResponse> response,
                                      const CefCookie& cookie)
{
    return true;
}

bool CefBrowserHandler::CanDownload(CefRefPtr<CefBrowser> browser,
                                    const CefString& url,
                                    const CefString& request_method)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnCanDownload(browser, url, request_method);
    }
    return true;
}

#if CEF_VERSION_MAJOR <= 109
//CEF 109 version
void CefBrowserHandler::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefDownloadItem> download_item,
                                         const CefString& suggested_name,
                                         CefRefPtr<CefBeforeDownloadCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnBeforeDownload(browser, download_item, suggested_name, callback);
    }
}
#else
//CEF newer versions
bool CefBrowserHandler::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefDownloadItem> download_item,
                                         const CefString& suggested_name,
                                         CefRefPtr<CefBeforeDownloadCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnBeforeDownload(browser, download_item, suggested_name, callback);
    }
    return true;
}
#endif

void CefBrowserHandler::OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefDownloadItem> download_item,
                                          CefRefPtr<CefDownloadItemCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        m_pHandlerDelegate->OnDownloadUpdated(browser, download_item, callback);
    }
}

#if CEF_VERSION_MAJOR <= 109
//CEF 109 version
bool CefBrowserHandler::OnFileDialog(CefRefPtr<CefBrowser> browser,
                                     FileDialogMode mode,
                                     const CefString& title,
                                     const CefString& default_file_path,
                                     const std::vector<CefString>& accept_filters,
                                     CefRefPtr<CefFileDialogCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnFileDialog(browser, mode, title, default_file_path, accept_filters, std::vector<CefString>(), std::vector<CefString>(), callback);
    }
    return false;
}
#else
//CEF newer versions
bool CefBrowserHandler::OnFileDialog(CefRefPtr<CefBrowser> browser,
                                     FileDialogMode mode,
                                     const CefString& title,
                                     const CefString& default_file_path,
                                     const std::vector<CefString>& accept_filters,
                                     const std::vector<CefString>& accept_extensions,
                                     const std::vector<CefString>& accept_descriptions,
                                     CefRefPtr<CefFileDialogCallback> callback)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed) {
        return m_pHandlerDelegate->OnFileDialog(browser, mode, title, default_file_path, accept_filters, accept_extensions, accept_descriptions, callback);
    }
    return false;
}
#endif

void CefBrowserHandler::OnTakeFocus(CefRefPtr<CefBrowser> browser, bool next)
{
}

bool CefBrowserHandler::OnSetFocus(CefRefPtr<CefBrowser> browser, FocusSource source)
{
    return false;
}

void CefBrowserHandler::OnGotFocus(CefRefPtr<CefBrowser> browser)
{
    if (m_pHandlerDelegate && !m_bHostWindowClosed && (browser != nullptr) && (m_browser != nullptr) && browser->IsSame(m_browser)) {
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefBrowserHandlerDelegate::OnGotFocus, m_pHandlerDelegate));
    }
}


} //namespace ui

#pragma warning (pop)

#endif //DUI_BUILD_FOR_CEF
