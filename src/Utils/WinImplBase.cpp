#include "dui/Utils/WinImplBase.h"
#include <stdio.h>
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/Box.h"
#include "dui/Control/Button.h"
#include "dui/Control/Label.h"
#include "dui/Utils/FilePath.h"

#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
#include "dui/Control/TrafficLights.h"
#endif

namespace ui
{

WindowImplBase::WindowImplBase():
    m_pMaxButton(nullptr),
    m_pMinButton(nullptr),
    m_pRestoreButton(nullptr)
{
}

WindowImplBase::~WindowImplBase()
{
}

void WindowImplBase::PreInitWindow()
{
    BaseClass::PreInitWindow();
    BindCaptionButtons();
}

void WindowImplBase::BindCaptionButtons()
{
#if defined(DUI_BUILD_FOR_WIN)
    BindCaptionButtons_Windows();
#elif defined(DUI_BUILD_FOR_MACOS)
    BindCaptionButtons_MacOS();
#elif defined(DUI_BUILD_FOR_LINUX)
    BindCaptionButtons_Linux();
#elif defined(DUI_BUILD_FOR_FREEBSD)
    BindCaptionButtons_FreeBSD();
#else
    BindCaptionButtons_Default();
#endif
}

void WindowImplBase::BindCaptionButtons_Default()
{
    if (m_bCaptionButtonsBound || IsUseSystemCaption()) {
        return;
    }
    bool bFoundAny = false;

    //Close button
    Control* pControl = FindControl(DUI_CTR_BUTTON_CLOSE);
    if (pControl) {
        ASSERT(pControl->GetType() == DUI_CTR_BUTTON);
        pControl->AttachClick(UiBind(&WindowImplBase::OnButtonClick, this, std::placeholders::_1));
        bFoundAny = true;
    }

    //Minimize button
    pControl = FindControl(DUI_CTR_BUTTON_MIN);
    if (pControl) {
        ASSERT(pControl->GetType() == DUI_CTR_BUTTON);
        pControl->AttachClick(UiBind(&WindowImplBase::OnButtonClick, this, std::placeholders::_1));

        m_pMinButton = pControl;
        m_minButtonFlag = pControl->GetWeakFlag();
        bFoundAny = true;
    }

    //Maximize button
    pControl = FindControl(DUI_CTR_BUTTON_MAX);
    if (pControl) {
        ASSERT(pControl->GetType() == DUI_CTR_BUTTON);
        pControl->AttachClick(UiBind(&WindowImplBase::OnButtonClick, this, std::placeholders::_1));

        m_pMaxButton = pControl;
        m_maxButtonFlag = pControl->GetWeakFlag();
        bFoundAny = true;
    }

    //Restore button
    pControl = FindControl(DUI_CTR_BUTTON_RESTORE);
    if (pControl) {
        ASSERT(pControl->GetType() == DUI_CTR_BUTTON);
        pControl->AttachClick(UiBind(&WindowImplBase::OnButtonClick, this, std::placeholders::_1));

        m_pRestoreButton = pControl;
        m_restoreButtonFlag = pControl->GetWeakFlag();
        bFoundAny = true;
    }

    //Fullscreen button
    pControl = FindControl(DUI_CTR_BUTTON_FULLSCREEN);
    if (pControl) {
        ASSERT(pControl->GetType() == DUI_CTR_BUTTON);
        pControl->AttachClick(UiBind(&WindowImplBase::OnButtonClick, this, std::placeholders::_1));
        bFoundAny = true;
    }

#if !defined (DUI_BUILD_FOR_WIN)
    //Title bar: since native backend does not support double-clicking the title bar to maximize/restore the window, implement this logic ourselves (non-Windows platforms)
    pControl = FindControl(DUI_CTR_CAPTION_BAR);
    if (pControl) {
        BindCaptionDoubleClick(pControl);
        bFoundAny = true;
    }
#endif
    // Only mark as bound if at least one caption control was actually found.
    // For pure-code windows, the control tree is built in OnInitWindow, so the
    // first call (from PreInitWindow) finds nothing and leaves the flag false,
    // allowing the second call (from OnInitWindow) to retry after the controls exist.
    if (bFoundAny) {
        m_bCaptionButtonsBound = true;
    }
}

void WindowImplBase::BindCaptionDoubleClick(Control* pControl)
{
    if (pControl == nullptr) {
        return;
    }
    //Buttons keep their own click behavior; the self-drawn traffic lights are
    //handled by OnTrafficLightsClick.
    if ((pControl->GetType() == DUI_CTR_BUTTON) ||
        (pControl->GetName() == "traffic_lights")) {
        return;
    }
    //A child control consumes kEventMouseDoubleClick inside ButtonDoubleClick
    //before it reaches the caption bar, so bind every descendant directly.
    pControl->AttachBubbledEvent(
        ui::kEventMouseDoubleClick,
        UiBind(&WindowImplBase::OnTitleBarDoubleClick, this, std::placeholders::_1), 0);

    Box* pBox = dynamic_cast<Box*>(pControl);
    if (pBox != nullptr) {
        for (size_t nItem = 0; nItem < pBox->GetItemCount(); ++nItem) {
            BindCaptionDoubleClick(pBox->GetItemAt(nItem));
        }
    }
}

#if defined(DUI_BUILD_FOR_WIN)
void WindowImplBase::BindCaptionButtons_Windows()
{
    BindCaptionButtons_Default();
    if (!IsUseSystemCaption()) {
        if (Label* pTitle = dynamic_cast<Label*>(FindControl(DUI_CTR_CAPTION_TITLE))) {
            const std::string strTitle = GetText();
            pTitle->SetText(IsShowCaptionTitle() ? strTitle : "");
            pTitle->SetVisible(IsShowCaptionTitle() && !strTitle.empty());
        }
    }
}
#elif defined(DUI_BUILD_FOR_MACOS)
void WindowImplBase::BindCaptionButtons_MacOS()
{
    BindCaptionButtons_Default();
    BindSelfDrawnCaptionBar();
}
#elif defined(DUI_BUILD_FOR_LINUX)
void WindowImplBase::BindCaptionButtons_Linux()
{
    BindCaptionButtons_Default();
}
#elif defined(DUI_BUILD_FOR_FREEBSD)
void WindowImplBase::BindCaptionButtons_FreeBSD()
{
    BindCaptionButtons_Default();
#if defined(DUI_BUILD_FOR_POLLUXOS)
    BindSelfDrawnCaptionBar();
#endif
}
#endif

#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
void WindowImplBase::BindSelfDrawnCaptionBar()
{
    //Only a self-drawn caption can put the traffic lights inside the window; the
    //system caption bar belongs to the OS (macOS) or the compositor (PolluxOS).
    if (IsUseSystemCaption() || (GetRoot() == nullptr)) {
        return;
    }
#if defined(DUI_BUILD_FOR_MACOS)
    //Popup windows (menus, tooltips) have no title bar on macOS.
    if ((NativeWnd() != nullptr) && NativeWnd()->IsPopupWindow()) {
        return;
    }
#endif
    if (m_pTrafficLights != nullptr) {
        //Already applied (called from OnInitLayout and/or OnInitWindow).
        return;
    }
    Control* pCaptionBar = FindControl(DUI_CTR_CAPTION_BAR);
    if (pCaptionBar == nullptr) {
        return;
    }

#if defined(DUI_BUILD_FOR_MACOS)
    //Native macOS metrics, measured on an NSWindow: 32pt bar, 14pt traffic lights
    //with centers at 16/39/62.
    const int32_t nCaptionHeight = 32;
    const int32_t nTrafficLightsWidth = 76;
    const TrafficLights::Style trafficLightsStyle = TrafficLights::Style::kMacOS;
    const char* pCaptionBkColor = "#FFFFFFFF";
    const char* pCaptionTitleAttributes = "width='stretch' height='stretch' text_align='hcenter,vcenter' font='system_14' normal_text_color='#FF000000' mouse_enabled='false'";
    const bool bShowCaptionTitle = IsShowCaptionTitle() && !GetText().empty();
#else
    //PolluxOS runs on a 1x display (no HiDPI), so the macOS title bar design is
    //scaled by the bar height ratio (38px here vs 32pt native): 38px tall with
    //17px traffic lights, 10px inset and 27px spacing. The PolluxDesk
    //compositor draws its own title bar with exactly the same metrics, so
    //self-drawn and compositor-drawn windows line up. Background/styling: the
    //frosted light bar (RGB 0.93/0.94/0.96 at 94%, dui fills it opaque), a 1px
    //#24000000 separator and a centered 16px window title.
    const int32_t nCaptionHeight = 38;
    const int32_t nTrafficLightsWidth = 90;
    const TrafficLights::Style trafficLightsStyle = TrafficLights::Style::kPolluxOS;
    //Matches what the compositor's title bar renders on this 1x desktop: the
    //frosted 0.93/0.94/0.96 at 94% over the white window body composites to
    //#FCFFFF, so self-drawn and compositor-drawn title bars look the same. The
    //1px separator uses the same #24000000 black the compositor draws.
    const char* pCaptionBkColor = "#FFFCFFFF";
    const char* pCaptionTitleAttributes = "width='stretch' height='stretch' text_align='hcenter,vcenter' font='system_16' normal_text_color='#FF2B2F36' mouse_enabled='false'";
    //The compositor always shows the window title, so a PolluxOS caption does too.
    const bool bShowCaptionTitle = !GetText().empty();
#endif

    //The self-drawn traffic lights replace the custom window buttons, so hide
    //the XML/code-declared caption buttons.
    const std::string captionButtonNames[] = {
        DUI_CTR_BUTTON_CLOSE,
        DUI_CTR_BUTTON_MIN,
        DUI_CTR_BUTTON_MAX,
        DUI_CTR_BUTTON_RESTORE,
        DUI_CTR_BUTTON_FULLSCREEN,
    };
    for (const std::string& strButtonName : captionButtonNames) {
        Control* pButton = FindControl(strButtonName);
        if (pButton != nullptr) {
            pButton->SetVisible(false);
        }
    }

    pCaptionBar->SetBkColor(pCaptionBkColor);
    pCaptionBar->SetFixedHeight(UiFixedInt(nCaptionHeight), true, true);
    UiRect rcCaption = GetCaptionRect();
    rcCaption.bottom = Dpi().GetScaleInt(nCaptionHeight);
    SetCaptionRect(rcCaption, false);
#if defined(DUI_BUILD_FOR_MACOS)
    //No extra separator line: the examples use a clean caption bar without one.
    pCaptionBar->SetBorderSize(UiRectF(0.0f, 0.0f, 0.0f, 0.0f), true);
#else
    //The compositor draws a 1px #24000000 line between titlebar and content.
    pCaptionBar->SetBorderColor("#24000000");
    pCaptionBar->SetBorderSize(UiRectF(0.0f, 0.0f, 0.0f, 1.0f), true);
#endif

    Box* pCaptionBox = dynamic_cast<Box*>(pCaptionBar);
    if (pCaptionBox == nullptr) {
        return;
    }

    //Insert the self-drawn traffic lights at the far left of the caption bar.
    //The control's fixed width also acts as the left gutter, so the rest of the
    //caption content shifts right like a native title bar.
    TrafficLights* pTrafficLights = new TrafficLights(this);
    pTrafficLights->SetName("traffic_lights");
    pTrafficLights->SetStyle(trafficLightsStyle);
    pTrafficLights->SetFixedWidth(UiFixedInt(nTrafficLightsWidth), true, true);
    pTrafficLights->SetFixedHeight(UiFixedInt(nCaptionHeight), true, true);
    if (!pCaptionBox->AddItemAt(pTrafficLights, 0)) {
        delete pTrafficLights;
        return;
    }
    pTrafficLights->AttachClick(
        UiBind(&WindowImplBase::OnTrafficLightsClick, this, std::placeholders::_1));
    m_pTrafficLights = pTrafficLights;

    //Centered window title. A theme class "caption_title" in global.xml can
    //override the framework defaults (font/align/color), and a per-window
    //caption_title_style="..." applies on top of the class.
    if (bShowCaptionTitle && (m_pCaptionTitleLabel == nullptr)) {
        Label* pTitle = new Label(this);
        pTitle->SetName(DUI_CTR_CAPTION_TITLE);
        pTitle->SetText(GetText());
        pTitle->ApplyAttributeList(pCaptionTitleAttributes);
        pTitle->SetClass("caption_title");
        if (!GetCaptionTitleStyle().empty()) {
            pTitle->ApplyAttributeList(GetCaptionTitleStyle());
        }
        if (pCaptionBox->AddItemAt(pTitle, 1)) {
            m_pCaptionTitleLabel = pTitle;
#if defined(DUI_BUILD_FOR_MACOS)
            SetCaptionTitleActive(true);
#endif
        }
        else {
            delete pTitle;
        }
    }

    //Mirror the traffic-light gutter on the right so the title's stretch region
    //is symmetric and its text truly centers on the title bar.
    Control* pTrailingGutter = new Control(this);
    pTrailingGutter->SetMouseEnabled(false);
    pTrailingGutter->SetFixedWidth(UiFixedInt(nTrafficLightsWidth), true, true);
    if (!pCaptionBox->AddItemAt(pTrailingGutter, (m_pCaptionTitleLabel != nullptr) ? 2 : 1)) {
        delete pTrailingGutter;
    }

    //The traffic lights, title and gutter own the caption bar now; hide what the
    //theme put there. macOS keeps named/fixed-width controls (logo, settings) and
    //only drops plain stretch spacers; the PolluxOS bar is a faithful copy of the
    //compositor titlebar, which has nothing but the lights and the title.
    for (size_t nItem = 0; nItem < pCaptionBox->GetItemCount(); ++nItem) {
        Control* pChild = pCaptionBox->GetItemAt(nItem);
        if ((pChild == nullptr) || (pChild == pTrafficLights) ||
            (pChild == pTrailingGutter) || (pChild == m_pCaptionTitleLabel)) {
            continue;
        }
#if defined(DUI_BUILD_FOR_MACOS)
        if ((pChild->GetType() == DUI_CTR_CONTROL) &&
            pChild->GetName().empty() &&
            pChild->GetFixedWidth().IsStretch()) {
            pChild->SetVisible(false);
        }
#else
        pChild->SetVisible(false);
#endif
    }
}
#endif

std::string WindowImplBase::GetSkinFolder()
{
    return BaseClass::GetSkinFolder();
}

std::string WindowImplBase::GetSkinFile()
{
    return BaseClass::GetSkinFile();
}

Control* WindowImplBase::CreateControl(const std::string& strClass)
{
    return BaseClass::CreateControl(strClass);
}

void WindowImplBase::OnInitWindow()
{
    BaseClass::OnInitWindow();

    // For pure-code windows (no layout XML), the control tree is built in the
    // derived class's OnInitWindow, so PreInitWindow could not find the caption
    // buttons yet. Bind them now (BindCaptionButtons is idempotent).
    BindCaptionButtons();
}

void WindowImplBase::OnWindowTextChanged(const std::string& strText)
{
    BaseClass::OnWindowTextChanged(strText);
#if defined(DUI_BUILD_FOR_WIN)
    if (!IsUseSystemCaption()) {
        if (Label* pTitle = dynamic_cast<Label*>(FindControl(DUI_CTR_CAPTION_TITLE))) {
            pTitle->SetText(IsShowCaptionTitle() ? strText : "");
            pTitle->SetVisible(IsShowCaptionTitle() && !strText.empty());
        }
    }
#elif defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
    if (m_pCaptionTitleLabel != nullptr) {
        static_cast<Label*>(m_pCaptionTitleLabel)->SetText(strText);
#if defined(DUI_BUILD_FOR_MACOS)
        m_pCaptionTitleLabel->SetVisible(IsShowCaptionTitle() && !strText.empty());
#else
        m_pCaptionTitleLabel->SetVisible(!strText.empty());
#endif
    }
#endif
}

void WindowImplBase::OnInitLayout()
{
    BaseClass::OnInitLayout();

    // Some win-adjusted example overrides do not call WindowImplBase::OnInitWindow(),
    // so also bind/apply the platform title-bar style from OnInitLayout. This is
    // idempotent: BindCaptionButtons no-ops once the work is done.
    BindCaptionButtons();
}

void WindowImplBase::OnPreCloseWindow()
{
    BaseClass::OnPreCloseWindow();
}

void WindowImplBase::OnCloseWindow()
{
    BaseClass::OnCloseWindow();
}

void WindowImplBase::OnFinalMessage()
{
    BaseClass::OnFinalMessage();
}

bool WindowImplBase::OnButtonClick(const EventArgs& msg)
{
    if (IsUseSystemCaption()) {
        return true;
    }
    Control* pSender = msg.GetSender();
    if (pSender == nullptr) {
        return false;
    }
    std::string sCtrlName = pSender->GetName();
    if (sCtrlName == DUI_CTR_BUTTON_CLOSE) {
        //Close button
        CloseWnd();
    }
    else if (sCtrlName == DUI_CTR_BUTTON_MIN) {
        //Minimize button
        ShowWindow(kSW_MINIMIZE);
    }
    else if (sCtrlName == DUI_CTR_BUTTON_MAX) {
        //Maximize button        
        ShowWindow(kSW_SHOW_MAXIMIZED);
    }
    else if (sCtrlName == DUI_CTR_BUTTON_RESTORE) {
        //Restore button        
        ShowWindow(kSW_RESTORE);
    }
    else if (sCtrlName == DUI_CTR_BUTTON_FULLSCREEN) {
        //Fullscreen button
        EnterFullscreen();
    }

    return true;
}

bool WindowImplBase::OnTitleBarDoubleClick(const EventArgs& /*param*/)
{
#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
    //Native behavior of the self-drawn title bar: double-clicking it maximizes
    //(zooms) the window, or restores it when it is already maximized. The
    //self-drawn max/restore buttons are hidden, so base it on the window state.
    if (IsWindowMaximized()) {
        ShowWindow(kSW_RESTORE);
    }
    else {
        ShowWindow(kSW_SHOW_MAXIMIZED);
    }
#else
    Control* pControl = FindControl(DUI_CTR_BUTTON_MAX);
    if ((pControl != nullptr) && pControl->IsVisible()) {
        //Maximize button
        if (!IsWindowMaximized()) {
            ShowWindow(kSW_SHOW_MAXIMIZED);
        }
    }
    else {
        //Restore button
        pControl = FindControl(DUI_CTR_BUTTON_RESTORE);
        if ((pControl != nullptr) && pControl->IsVisible()) {
            if (IsWindowMaximized()) {
                ShowWindow(kSW_RESTORE);
            }            
        }
    }
#endif
    return true;
}

LRESULT WindowImplBase::OnSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    LRESULT lResult = BaseClass::OnSizeMsg(sizeType, newWindowSize, nativeMsg, bHandled);
    if (windowFlag.expired()) {
        return lResult;
    }
    if (sizeType == WindowSizeType::kSIZE_MAXIMIZED) {
        //Window maximized
        if (!IsWindowFullscreen()) {
            OnWindowMaximized();
        }
    }
    else if (sizeType == WindowSizeType::kSIZE_RESTORED) {
        //Window restored
        if (!IsWindowFullscreen()) {
            OnWindowRestored();
        }
    }
    else if (sizeType == WindowSizeType::kSIZE_MINIMIZED) {
        //Window minimized
        if (!IsWindowFullscreen()) {
            OnWindowMinimized();
        }
    }
    return lResult;
}

void WindowImplBase::OnWindowEnterFullscreen()
{
    if (!IsUseSystemCaption()) {
        Control* pCaptionBar = FindControl(DUI_CTR_CAPTION_BAR);
        if (pCaptionBar != nullptr) {
            pCaptionBar->SetVisible(false);
        }
    }
}

void WindowImplBase::OnWindowExitFullscreen()
{
    if (!IsUseSystemCaption()) {
        Control* pCaptionBar = FindControl(DUI_CTR_CAPTION_BAR);
        if (pCaptionBar != nullptr) {
            pCaptionBar->SetVisible(true);
        }
        ProcessMaxRestoreStatus();
    }
}

void WindowImplBase::OnWindowMaximized()
{
    ProcessMaxRestoreStatus();
}

void WindowImplBase::OnWindowRestored()
{
    ProcessMaxRestoreStatus();
}

void WindowImplBase::OnWindowMinimized()
{
}

void WindowImplBase::OnUseSystemCaptionBarChanged()
{
    BaseClass::OnUseSystemCaptionBarChanged();
    if (GetRoot() == nullptr) {
        return;
    }
    Control* pCaptionBar = FindControl(DUI_CTR_CAPTION_BAR);
    if (pCaptionBar != nullptr) {
        pCaptionBar->SetVisible(!IsUseSystemCaption());
        if (!IsUseSystemCaption()) {
            ProcessMaxRestoreStatus();
#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
            //The window may have been created with the system caption bar and
            //switched afterwards; apply the self-drawn caption now.
            BindSelfDrawnCaptionBar();
#endif
        }
    }
}

void WindowImplBase::OnWindowDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor)
{
    BaseClass::OnWindowDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);
}

void WindowImplBase::ProcessMaxRestoreStatus()
{
    if (IsUseSystemCaption() || (GetRoot() == nullptr)) {
        return;
    }
    Control* pMaxButton = FindControl(DUI_CTR_BUTTON_MAX);
    Control* pRestoreButton = FindControl(DUI_CTR_BUTTON_RESTORE);
    bool bWindowMax = IsWindowMaximized();
    if (pMaxButton != nullptr) {
        pMaxButton->SetFadeVisible(bWindowMax ? false : true);
    }
    if (pRestoreButton != nullptr) {
        pRestoreButton->SetFadeVisible(bWindowMax ? true : false);
    }
}

bool WindowImplBase::HasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const
{
    bMinimizeBox = false;
    bMaximizeBox = false;
    if ((m_pMinButton != nullptr) && !m_minButtonFlag.expired()) {
        bMinimizeBox = true;
    }
    if ((m_pMaxButton != nullptr) && !m_maxButtonFlag.expired()) {
        bMaximizeBox = true;
    }
    return true;
}

bool WindowImplBase::IsPtInMaximizeRestoreButton(const UiPoint& pt) const
{
    bool bInButton = false;
    if ((m_pMaxButton != nullptr) && !m_maxButtonFlag.expired() && m_pMaxButton->IsVisible()) {
        bInButton = m_pMaxButton->GetRect().ContainsPt(pt);
    }
    else if ((m_pRestoreButton != nullptr) && !m_restoreButtonFlag.expired() && m_pRestoreButton->IsVisible()) {
        bInButton = m_pRestoreButton->GetRect().ContainsPt(pt);
    }
    return bInButton;
}

#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
bool WindowImplBase::OnTrafficLightsClick(const EventArgs& args)
{
    Control* pSender = args.GetSender();
    TrafficLights* pTrafficLights = dynamic_cast<TrafficLights*>(pSender);
    if (pTrafficLights == nullptr) {
        return false;
    }
    switch (pTrafficLights->GetClickedZone()) {
    case TrafficLights::ClickZone::kClose:
        CloseWnd();
        break;
    case TrafficLights::ClickZone::kMinimize:
        ShowWindow(kSW_MINIMIZE);
        break;
    case TrafficLights::ClickZone::kZoom:
        //Both macOS and the PolluxDesk compositor toggle fullscreen with the
        //green traffic light (not maximize/restore)
        if (IsWindowFullscreen()) {
            ExitFullscreen();
        }
        else {
            EnterFullscreen();
        }
        break;
    default:
        break;
    }
    return true;
}
#endif // DUI_BUILD_FOR_MACOS || DUI_BUILD_FOR_FREEBSD

LRESULT WindowImplBase::OnSetFocusMsg(WindowBase* /*pLostFocusWindow*/, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnSetFocusMsg(nullptr, nativeMsg, bHandled);
#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
    if (m_pTrafficLights != nullptr) {
        m_pTrafficLights->SetWindowActive(true);
    }
#endif
#if defined(DUI_BUILD_FOR_MACOS)
    SetCaptionTitleActive(true);
#else
    if (m_pCaptionTitleLabel != nullptr) {
        static_cast<Label*>(m_pCaptionTitleLabel)->SetStateTextColor(kControlStateNormal, "#FF2B2F36");
        m_pCaptionTitleLabel->Invalidate();
    }
#endif
    return lResult;
}

LRESULT WindowImplBase::OnKillFocusMsg(WindowBase* /*pSetFocusWindow*/, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(nullptr, nativeMsg, bHandled);
#if defined(DUI_BUILD_FOR_MACOS) || defined(DUI_BUILD_FOR_FREEBSD)
    if (m_pTrafficLights != nullptr) {
        m_pTrafficLights->SetWindowActive(false);
    }
#endif
#if defined(DUI_BUILD_FOR_MACOS)
    SetCaptionTitleActive(false);
#else
    if (m_pCaptionTitleLabel != nullptr) {
        static_cast<Label*>(m_pCaptionTitleLabel)->SetStateTextColor(kControlStateNormal, "#FF7E838D");
        m_pCaptionTitleLabel->Invalidate();
    }
#endif
    return lResult;
}

#if defined(DUI_BUILD_FOR_MACOS)
void WindowImplBase::SetCaptionTitleActive(bool bActive)
{
    if (m_pCaptionTitleLabel != nullptr) {
        //Native macOS dims the caption title when the window is inactive; the
        //color names come from global.xml (caption_title_color /
        //caption_title_inactive_color) and may be restyled by a theme.
        //m_pCaptionTitleLabel is a ui::Label (set in BindSelfDrawnCaptionBar).
        ui::Label* pTitle = static_cast<ui::Label*>(m_pCaptionTitleLabel);
        pTitle->SetStateTextColor(kControlStateNormal,
            bActive ? "caption_title_color" : "caption_title_inactive_color");
        pTitle->Invalidate();
    }
}
#endif // DUI_BUILD_FOR_MACOS

}
