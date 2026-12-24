#include "dui/Control/ChildWindow.h"
#include "dui/Control/ChildWindowImpl.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Core/VideoDriverUtil_SDL.h"
#include "dui/Utils/AttributeUtil.h"

#if defined (DUI_BUILD_FOR_WAYLAND)
#include "dui/Core/NativeWindow_Wayland.h"
#elif defined (DUI_BUILD_FOR_X11)
#include "dui/Core/NativeWindow_X11.h"
#elif defined (DUI_BUILD_FOR_WIN)
#include "dui/Core/NativeWindow_Windows.h"
#elif defined (DUI_BUILD_FOR_MACOS)
#include "dui/Core/NativeWindow_MacOS.h"
#endif

namespace ui
{

ChildWindow::ChildWindow(Window* pWindow) :
    Box(pWindow)
{
    m_callbackID = (EventCallbackID)(Control*)this;
}

ChildWindow::~ChildWindow()
{
    //从父窗口反注册回调，避免控件反复创建/销毁后父窗口的回调表持续增长
    UnregisterWindowCallbacks(GetWindow());
    if ((m_pChildWnd != nullptr) && m_pChildWnd->IsWindow()) {
        //Close the window synchronously
        m_pChildWnd->Close();
    }
    m_pChildWnd.reset();
}

std::string ChildWindow::GetType() const { return DUI_CTR_CHILD_WINDOW; }

void ChildWindow::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "child_window_margin") {
        UiMargin rcMargin;
        AttributeUtil::ParseMarginValue(strValue.c_str(), rcMargin);
        SetChildWindowMargin(rcMargin, true);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

UiMargin ChildWindow::GetChildWindowMargin() const
{
    return m_childWindowMargin;
}

void ChildWindow::SetChildWindowMargin(UiMargin rcMargin, bool bNeedDpiScale)
{
    ASSERT((rcMargin.left >= 0) && (rcMargin.top >= 0) && (rcMargin.right >= 0) && (rcMargin.bottom >= 0));
    rcMargin.Validate();
    if (bNeedDpiScale) {
        Dpi().ScaleMargin(rcMargin);
    }
    if (rcMargin != m_childWindowMargin) {
        m_childWindowMargin = rcMargin;
        ArrangeAncestor();
    }
}

void ChildWindow::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t /*nNewDpiScale*/)
{
    UiMargin rcMargin = GetChildWindowMargin();
    rcMargin = Dpi().GetScaleMargin(rcMargin, nOldDpiScale);
    SetChildWindowMargin(rcMargin, false);
}

void ChildWindow::SetWindow(Window* pWindow)
{
    Window* pOldWindow = GetWindow();
    BaseClass::SetWindow(pWindow);
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->SetParentWindow(pWindow);
    }
    if (pOldWindow != pWindow) {
        UnregisterWindowCallbacks(pOldWindow);
        //仅在子窗口已创建时注册回调，避免重复注册（CreateChildWindow 中也会注册）
        if ((m_pChildWnd != nullptr) && (pWindow != nullptr)) {
            RegisterWindowCallbacks(pWindow);
        }
    }
}

void ChildWindow::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->SetChildWindowVisible(IsVisible());
    }
}

void ChildWindow::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->SetChildWindowEnabled(IsEnabled());
    }
}

void ChildWindow::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    AdjustChildWindowPos();
}

void ChildWindow::AdjustChildWindowPos()
{
    if ((m_pChildWnd != nullptr) && m_pChildWnd->IsWindow()) {
        UiRect rc = GetRect();
        rc.Deflate(GetControlPadding());
        rc.Deflate(GetChildWindowMargin());
        rc.Validate();

        //Window size limit (some platforms do not allow 0)
        if (rc.Width() < 1) {
            rc.right = rc.left + 1;
        }
        if (rc.Height() < 1) {
            rc.bottom = rc.top + 1;
        }
        UiPoint pt;
        pt.x = rc.left;
        pt.y = rc.top;
#if defined (DUI_BUILD_FOR_SDL) && !defined (DUI_BUILD_FOR_WIN)
        //SDL使用的是屏幕坐标，Windows SDK使用的是客户区坐标
        //Wayland下子窗口是xdg_popup，位置必须使用相对父窗口的坐标，不能加父窗口的屏幕坐标
        //(Wayland下无法获取窗口的全局位置，且xdg_popup只支持相对父窗口定位)
        const bool bWayland = VideoDriverUtil::IsWayland();
        UiRect rcWindow;
        if (!bWayland && (GetWindow() != nullptr)) {
            GetWindow()->GetWindowRect(rcWindow);
        }
        Dpi().ClientSizeToWindowSize(pt);
        if (!bWayland) {
            pt.x += rcWindow.left;
            pt.y += rcWindow.top;
        }
#endif
        int32_t nWidth = rc.Width();
        int32_t nHeight = rc.Height();
        Dpi().ClientSizeToWindowSize(nWidth);
        Dpi().ClientSizeToWindowSize(nHeight);
        m_pChildWnd->MoveWindow(pt.x, pt.y, nWidth, nHeight, true);
    }
}

bool ChildWindow::CreateChildWindow(ChildWindowEvents* pChildWindowEvents)
{
    if (m_pChildWnd != nullptr) {
        return false;
    }
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return false;
    }

    m_pChildWnd = std::make_unique<ChildWindowImpl>(pChildWindowEvents);

    //Create the child window
    bool bRet = m_pChildWnd->CreateChildWnd(pWindow, 0, 0, 1, 1);
    if (!bRet) {
        return false;
    }
    m_pChildWnd->ShowWindow(ShowWindowCommands::kSW_SHOW);

    RegisterWindowCallbacks(pWindow);
    //Place the native window at the control's current position right away;
    //later SetPos / window-pos-changed messages keep it in sync
    AdjustChildWindowPos();
    return true;
}

void ChildWindow::RegisterWindowCallbacks(Window* pWindow)
{
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return;
    }
#if !defined (DUI_BUILD_FOR_MACOS)
    pWindow->AttachWindowMoveMsg([this, pWindow](const EventArgs&) {
        if (GetWindow() == pWindow) {
            AdjustChildWindowPos();
        }
        return true;
        }, m_callbackID);
#endif
    pWindow->AttachWindowPosChangedMsg([this, pWindow](const EventArgs&) {
        if (GetWindow() == pWindow) {
            AdjustChildWindowPos();
        }
        return true;
        }, m_callbackID);
}

void ChildWindow::UnregisterWindowCallbacks(Window* pWindow)
{
    //注意：窗口关闭/析构过程中，原生窗口可能已经销毁（Window::IsWindow()为false），
    //      但Window对象仍然有效，且其事件回调表是纯内存数据，此时仍需要移除回调，
    //      否则控件销毁后窗口的回调表中会残留无效指针。
    //      因此这里只校验Window对象指针，不校验原生窗口是否有效。
    if (pWindow == nullptr) {
        return;
    }
    pWindow->DetachWindowEventCallbackByID(m_callbackID);
}

void ChildWindow::CloseChildWindow()
{
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->Close();
    }
}

void ChildWindow::SetChildWindowEvents(ChildWindowEvents* pChildWindowEvents)
{
    if (m_pChildWnd == nullptr) {
        return;
    }
    m_pChildWnd->SetChildWindowEvents(pChildWindowEvents);
}

void ChildWindow::InvalidateChildWindowRect(const UiRect& rect)
{
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->Invalidate(rect);
#if defined (DUI_BUILD_FOR_MACOS)
        //The ChildWindow demo drives continuous painting from the idle loop; run
        //the render pass directly instead of waiting for the vsync-bound
        //display timer so the FPS counter can reach Windows-like rates.
        m_pChildWnd->NativeWnd()->PaintWindow(false);
#endif
    }
}

void ChildWindow::InvalidateChildWindow()
{
    if (m_pChildWnd != nullptr) {
        UiRect rect;
        m_pChildWnd->GetClientRect(rect);
        m_pChildWnd->Invalidate(rect);
#if defined (DUI_BUILD_FOR_MACOS)
        m_pChildWnd->NativeWnd()->PaintWindow(false);
#endif
    }
}

void ChildWindow::UpdateChildWindow() const
{
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->UpdateWindow();
    }
}

void ChildWindow::GetChildWindowRect(UiRect& rect) const
{
    rect = UiRect();
    if (m_pChildWnd != nullptr) {
        UiRect rc = GetRect();
        rc.Deflate(GetControlPadding());
        rc.Deflate(GetChildWindowMargin());
        UiRect rcClient;
        m_pChildWnd->GetClientRect(rcClient);
        rect.left = rc.left;        
        rect.right = rect.left + rcClient.Width();
        rect.top = rc.top;
        rect.bottom = rect.top + rcClient.Height();
    }
}

IRender* ChildWindow::GetChildWindowRender() const
{
    if (m_pChildWnd != nullptr) {
        return m_pChildWnd->GetRender();
    }
    return nullptr;
}

void ChildWindow::SetChildWindowLayered(bool bWindowLayered)
{
    if (m_pChildWnd != nullptr) {
        m_pChildWnd->SetLayeredWindow(bWindowLayered, true);
    }
}

}//namespace ui
