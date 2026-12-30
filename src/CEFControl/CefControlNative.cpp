#include "include/dui/CEFControl/CefControlNative.h"

#ifdef DUI_BUILD_FOR_CEF

#include "dui/CEFControl/CefWindowUtils.h"
#include "dui/CEFControl/internal/CefBrowserHandler.h"

#include "dui/Core/Box.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/LogUtil.h"

#if defined (DUI_BUILD_FOR_SDL)
    #include "dui/Core/VideoDriverUtil_SDL.h"
#endif

namespace ui {

CefControlNative::CefControlNative(ui::Window* pWindow):
    CefControl(pWindow),
    m_bWindowFirstShown(false),
    m_bSetCefWindowParentNull(false),
    m_bInGotFocusEvent(false)
{
}

CefControlNative::~CefControlNative(void)
{
    DoCloseAllNativeBrowsers(true);
    if (m_pBrowserHandler.get()) {
        m_pBrowserHandler->SetHostWindow(nullptr);
        m_pBrowserHandler->SetHandlerDelegate(nullptr);
    }
}

void CefControlNative::Init()
{
    GlobalManager::Instance().AssertUIThread();
    if (m_pBrowserHandler.get() == nullptr) {
#ifdef DUI_BUILD_FOR_WIN
        // Check whether the control is being created in a layered window
        HWND hWnd = GetWindow()->NativeWnd()->GetHWND();
        LONG style = ::GetWindowLong(hWnd, GWL_STYLE);
        ::SetWindowLong(hWnd, GWL_STYLE, style | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
        // This control cannot be used in a layered window; Native mode does not support layered windows
        ASSERT((::GetWindowLong(hWnd, GWL_EXSTYLE) & WS_EX_LAYERED) == 0 && "CefControlNative::Init WS_EX_LAYERED error!");

        // The CEF control uses native child window mode: after the CEF page (child window) gets keyboard focus,
        // the SDL platform mistakenly assumes the window still has focus, so clicking normal controls such as
        // the address bar cannot move keyboard focus back from the page to the control (the page and control
        // both appear focused, and the address bar cannot accept IME input). Enabling this switch sets the
        // window focus back as well when focusing normal controls (setting focus on the CEF control itself
        // does not contend with the native child window for input focus).
        GetWindow()->SetCheckSetWindowFocus(true);
#elif defined (DUI_BUILD_FOR_LINUX_LIKE) && defined (DUI_BUILD_FOR_SDL)
        // CEF's real-window (child window) mode does not support layered windows:
        // On Linux (X11), layered windows are 32-bit ARGB windows (depth=32); the child window created by CEF
        // (depth=24) fails, so the web page cannot be displayed. Such windows must disable custom shadows
        // (layered_window="false", shadow_attached="false").
        const bool bIsLayeredWindow = GetWindow()->NativeWnd()->IsLayeredWindow();
        if (bIsLayeredWindow) {
            LogUtil::OutputLine("CefControlNative::Init: CEF real-window mode does not support layered windows (Linux/X11); "
                                _T("please set shadow_attached=\"false\" and layered_window=\"false\" for this window, ")
                                "or switch to off-screen rendering mode (bEnableOffScreenRendering = true)");
        }
        ASSERT(!bIsLayeredWindow && "CefControlNative::Init layered window error!");
#endif
        m_pBrowserHandler = new CefBrowserHandler;
        m_pBrowserHandler->SetHostWindow(GetWindow());
        m_pBrowserHandler->SetHandlerDelegate(this);

        // Create the Browser object asynchronously to avoid blocking parsing and display of the main UI
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, UiBind(&CefControlNative::ReCreateBrowser, this));
    }

    if (!m_jsBridge.get()) {
        m_jsBridge.reset(new ui::CefJSBridge);
    }
    BaseClass::Init();
}

void CefControlNative::ReCreateBrowser()
{
    GlobalManager::Instance().AssertUIThread();
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return;
    }
    ASSERT(pWindow->IsWindow());
    ASSERT(m_pBrowserHandler != nullptr);
    if (m_pBrowserHandler == nullptr) {
        return;
    }
    if (m_pBrowserHandler->GetBrowser() != nullptr) {
        // Already created; do not create the Browser object again
        return;
    }

    // If the window has not been shown for the first time yet, wait until first shown to create it and avoid a black flash
    if (!pWindow->IsWindowFirstShown()) {
        if (!m_bWindowFirstShown) {
            std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
            pWindow->AttachWindowFirstShown([weakFlag, this](const EventArgs& /*args*/) {
                if (!weakFlag.expired()) {
                    ReCreateBrowser();
                }
                return true;
                });
            m_bWindowFirstShown = true;
        }
        return;
    }

    // Use windowed mode
    CefWindowInfo window_info;
    // This parameter must be explicitly initialized; do not rely on the default value
#if CEF_VERSION_MAJOR > 109
    window_info.runtime_style = CEF_RUNTIME_STYLE_ALLOY;
#endif
    UiRect rc = GetRect();
    Dpi().ClientSizeToWindowSize(rc);
    // Note: the third/fourth parameters of CefRect are width and height; do not pass UiRect right/bottom
    CefRect rect = { rc.left, rc.top, rc.Width(), rc.Height() };
#ifdef DUI_BUILD_FOR_WIN
    //Windows
    window_info.SetAsChild(pWindow->NativeWnd()->GetHWND(), rect);
#elif defined (DUI_BUILD_FOR_LINUX_LIKE)
    //Linux
    CefWindowHandle hParenWindow = (CefWindowHandle)pWindow->NativeWnd()->GetX11WindowNumber();
    if (VideoDriverUtil::IsWayland()) {
        hParenWindow = (CefWindowHandle)pWindow->NativeWnd()->GetWaylandDisplayPointer();
    }
    window_info.SetAsChild(hParenWindow, rect);
#elif defined DUI_BUILD_FOR_MACOS
    //MacOS
    window_info.SetAsChild(pWindow->NativeWnd()->GetNSView(), rect);
#endif

    CefBrowserSettings browser_settings;
    CefString url = GetInitURL();// URL loaded immediately after successful creation
    CefBrowserHost::CreateBrowser(window_info, m_pBrowserHandler, url, browser_settings, nullptr, nullptr);
}

void CefControlNative::SetPos(ui::UiRect rc)
{
    GlobalManager::Instance().AssertUIThread();
    BaseClass::SetPos(rc);

    // Update the position of the page child window
    SetCefWindowPos(GetCefWindowHandle(), this);
}

void CefControlNative::OnGotFocus()
{
    if (!IsVisible() || !IsEnabled()) {
        return;
    }

    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        // When the page gains focus, disable text input in the main UI (fixes: on macOS, typing in the page triggers multiple inputs per key press, likely because SDL triggers input internally again)
        pWindow->NativeWnd()->SetImeOpenStatus(false);
        pWindow->NativeWnd()->SetTextInputArea(nullptr, 0);
    }

    if (!IsFocused()) {
        // Avoid two controls being focused at once
        m_bInGotFocusEvent = true;
        SetFocus();
        m_bInGotFocusEvent = false;
    }
}

bool CefControlNative::OnSetFocus(const EventArgs& msg)
{
    if (!m_bInGotFocusEvent) {
        // Avoid calling CefBrowserHost::SetFocus inside the OnGotFocus callback, which easily causes an infinite loop
        CefRefPtr<CefBrowserHost> browserHost = GetCefBrowserHost();
        if (browserHost != nullptr) {
            browserHost->SetFocus(true);
        }
    }
    return BaseClass::OnSetFocus(msg);
}

bool CefControlNative::OnKillFocus(const EventArgs& msg)
{
    CefRefPtr<CefBrowserHost> browserHost = GetCefBrowserHost();
    if (browserHost != nullptr) {
        browserHost->SetFocus(false);
    }
    return BaseClass::OnKillFocus(msg);
}

void CefControlNative::OnSetVisible(bool bChanged)
{
    GlobalManager::Instance().AssertUIThread();
    BaseClass::OnSetVisible(bChanged);

    // Update the visibility of the page child window
    SetCefWindowVisible(GetCefWindowHandle(), this);
}

void CefControlNative::UpdateCefWindowPos()
{
    if (GetCefWindowHandle() == 0) {
        // The CEF page window has not been created yet
        return;
    }

    BaseClass::UpdateCefWindowPos();
    // Update window position and visibility after the Browser control is created
    SetPos(GetPos());
    SetVisible(IsVisible());
}

void CefControlNative::DoCloseAllNativeBrowsers(bool bForceClose)
{
    // Detach the parent-child relationship between the CEF child window and its parent window (avoid closing the parent window, and thus exiting the process, when the child window closes)
    if (!m_bSetCefWindowParentNull) {
        m_bSetCefWindowParentNull = true;
        RemoveCefWindowFromParent(GetCefWindowHandle());
    }
    DoCloseAllBrowsers(bForceClose);
}

void CefControlNative::CloseAllBrowsers()
{
    DoCloseAllNativeBrowsers(true);
}

void CefControlNative::SetWindow(ui::Window* pWindow)
{
    GlobalManager::Instance().AssertUIThread();
    if ((pWindow == nullptr) || (BaseClass::GetWindow() == pWindow)) {
        return;
    }
    BaseClass::SetWindow(pWindow);

    if (m_pBrowserHandler) {
        m_pBrowserHandler->SetHostWindow(pWindow);
        m_pBrowserHandler->SetHandlerDelegate(this);
    }

    // Update the parent window of the page child window
    SetCefWindowParent(GetCefWindowHandle(), this);
}

std::shared_ptr<IBitmap> CefControlNative::MakeImageSnapshot()
{
    std::vector<uint8_t> bitmap;
    int32_t width = 0;
    int32_t height = 0;
    bool bRet = CaptureCefWindowBitmap(GetCefWindowHandle(), bitmap, width, height);
    if (bRet && (width > 0) && (height > 0) && (bitmap.size() == (size_t)width * height * 4)) {
        std::shared_ptr<IBitmap> spBitmap;
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            spBitmap.reset(pRenderFactory->CreateBitmap());
            if (spBitmap != nullptr) {
                if (!spBitmap->Init(width, height, bitmap.data())) {
                    spBitmap.reset();
                }
            }
        }
        return spBitmap;
    }
    return nullptr;
}

bool CefControlNative::IsCefNative() const
{
    return true;
}

} //namespace ui

#endif //DUI_BUILD_FOR_CEF
