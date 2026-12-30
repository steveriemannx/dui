#include "dui/Utils/ToastWnd.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/Callback.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Control/Button.h"

#include <chrono>

namespace ui
{
    // Static member initialization
    std::vector<ControlPtrT<ToastWnd>> ToastWnd::s_toasts;
    const int32_t ToastWnd::kToastGap          = 12;  // Vertical gap between notifications
    const int32_t ToastWnd::kAnchorMargin      = 24;  // Margin from the top/bottom of the parent window client area
    const int32_t ToastWnd::kRightMargin       = 24;  // Margin from the right side of the parent window client area
    const int32_t ToastWnd::kEnterAnimMs       = 200; // Fade-in animation duration
    const int32_t ToastWnd::kExitAnimMs        = 180; // Fade-out animation duration
    const int32_t ToastWnd::kEnterSlideOffset  = 12;  // Upward slide distance on entry
    const size_t ToastWnd::kMaxToastCount      = 5;   // Maximum number of notifications shown on screen simultaneously

    ToastWnd::ToastWnd() :
        m_pParentWindow(nullptr),
        m_type(kTypeInfo),
        m_durationMs(3000),
        m_remainingMs(3000),
        m_position(kPosTop),
        m_bTextId(false),
        m_pActionBox(nullptr),
        m_nAutoCloseTaskId(0),
        m_nExpireTick(0),
        m_bClosing(false),
        m_pRootBox(nullptr),
        m_pTextLabel(nullptr),
        m_pIconControl(nullptr),
        m_nWindowX(0),
        m_nWindowY(0),
        m_nWindowWidth(0),
        m_nWindowHeight(0),
        m_nClientWidth(0),
        m_nClientHeight(0)
    {
    }

    ToastWnd::~ToastWnd()
    {
        CancelAutoCloseTimer();
    }

    std::string ToastWnd::GetSkinFolder()
    {
        return "public/toast";
    }

    std::string ToastWnd::GetSkinFile()
    {
        return "toast.xml";
    }

    void ToastWnd::Show(ui::Window* pParentWindow,
                        const std::string& text,
                        ToastType type,
                        int32_t nDurationMs,
                        ToastPosition position,
                        bool bTextId)
    {
        Show(pParentWindow, text, type, {}, nDurationMs, position, bTextId);
    }

    void ToastWnd::Show(ui::Window* pParentWindow,
                        const std::string& text,
                        ToastType type,
                        const std::vector<ToastAction>& actions,
                        int32_t nDurationMs,
                        ToastPosition position,
                        bool bTextId)
    {
        ASSERT(nDurationMs >= 0);
        if (nDurationMs < 0) {
            nDurationMs = 3000;
        }

        // When the count exceeds the limit, close the earliest notification first (the close flow removes it from the list)
        if (s_toasts.size() >= kMaxToastCount) {
            if (s_toasts.front() != nullptr) {
                s_toasts.front()->RequestClose();
            }            
        }

        // Do not steal focus: a TOPMOST overlay may accidentally become the foreground window during creation/showing,
        // causing the parent window (and its edit boxes) to lose activation and keyboard focus, preventing further input.
        // Record the parent window's foreground state before creation and explicitly restore it if taken after showing (consistent with Flyout's no-focus mode).
        const bool bParentWasForeground = (pParentWindow != nullptr) && pParentWindow->IsWindowForeground();

        ToastWnd* pToastWnd = new ToastWnd();
        pToastWnd->m_pParentWindow = pParentWindow;
        pToastWnd->m_text = text;
        pToastWnd->m_type = type;
        pToastWnd->m_durationMs = nDurationMs;
        pToastWnd->m_remainingMs = nDurationMs;
        pToastWnd->m_position = position;
        pToastWnd->m_bTextId = bTextId;
        pToastWnd->m_actions = actions;

        WindowCreateParam createWndParam;
        createWndParam.m_dwStyle = kWS_POPUP;
        createWndParam.m_dwExStyle = kWS_EX_TOPMOST | kWS_EX_NOACTIVATE;
        if (pParentWindow == nullptr) {
            // Without a parent window, use a tool window so it does not appear on the taskbar or in the Alt+Tab list
            createWndParam.m_dwExStyle |= kWS_EX_TOOLWINDOW;
        }

        if (!pToastWnd->CreateWnd(pParentWindow, createWndParam)) {
            delete pToastWnd;
            return;
        }

        // After creation (content filling and size measurement are done in OnInitWindow), add to the active list and position by stack index
        s_toasts.push_back(ToastWndPtr(pToastWnd));
        int32_t nX = 0;
        int32_t nY = 0;
        CalcTargetWindowPos(pToastWnd, nX, nY);
        pToastWnd->m_nWindowX = nX;
        pToastWnd->m_nWindowY = nY;

        // Move to the final position while fully transparent to avoid flicker on first appearance
        pToastWnd->SetLayeredWindowAlpha(0);
        pToastWnd->MoveToWindowPos(nX, nY);
        pToastWnd->ShowWindow(kSW_SHOW_NA);

        // Do not steal focus: if the parent window lost foreground state while the overlay was created/shown, explicitly restore the parent's
        // foreground activation and input focus, avoiding edit boxes losing input after a Toast steals focus (e.g., after pressing Enter in a search box).
        if (bParentWasForeground && (pParentWindow != nullptr) && !pParentWindow->IsWindowForeground()) {
            pParentWindow->SetWindowForeground();
            pParentWindow->SetWindowFocus();
        }

        pToastWnd->PlayEnterAnimation();
        pToastWnd->StartAutoCloseTimer(nDurationMs);
    }

    void ToastWnd::OnInitWindow()
    {
        BaseClass::OnInitWindow();

        m_pRootBox = GetRoot();
        ASSERT(m_pRootBox != nullptr);
        if (m_pRootBox == nullptr) {
            return;
        }

        InitContent();
        InitInteraction();
        InitActions();
        MeasureAndPosition();
    }

    void ToastWnd::OnFinalMessage()
    {
        // When the window is destroyed externally (e.g., parent window closes, program exits), remove it from the active list and rearrange the remaining notifications.
        // The normal close flow already removed it in RequestClose, so removing it again here is a no-op.
        auto it = std::find(s_toasts.begin(), s_toasts.end(), this);
        if (it != s_toasts.end()) {
            s_toasts.erase(it);
            LayoutAllToasts(true);
        }

        // The modeless window base class automatically deletes this after OnFinalMessage returns
        BaseClass::OnFinalMessage();
    }

    LRESULT ToastWnd::OnMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled)
    {
        // When the mouse leaves the notification window directly, the control-level kEventMouseLeave is not dispatched; resume the countdown here
        ResumeAutoCloseTimer();
        return BaseClass::OnMouseLeaveMsg(nativeMsg, bHandled);
    }

    void ToastWnd::InitContent()
    {
        ASSERT(m_pRootBox != nullptr);
        if (m_pRootBox == nullptr) {
            return;
        }

        // Icon
        m_pIconControl = FindControl("toast_icon");
        if (m_pIconControl != nullptr) {
            std::string sIconFile;
            switch (m_type) {
            case kTypeSuccess:
                sIconFile = "file='toast_success.svg'";
                break;
            case kTypeWarning:
                sIconFile = "file='toast_warning.svg'";
                break;
            case kTypeError:
                sIconFile = "file='toast_error.svg'";
                break;
            case kTypeInfo:
            default:
                sIconFile = "file='toast_info.svg'";
                break;
            }
            m_pIconControl->SetBkImage(sIconFile);
            m_pIconControl->SetVisible(true);
        }

        // Text (supports multi-language IDs; the control auto-refreshes after switching language)
        m_pTextLabel = dynamic_cast<Label*>(FindControl("toast_text"));
        if (m_pTextLabel != nullptr) {
            if (m_bTextId) {
                m_pTextLabel->SetTextId(m_text);
            }
            else {
                m_pTextLabel->SetText(m_text);
            }
        }
    }

    void ToastWnd::InitInteraction()
    {
        // Note: GetRoot() returns the shadow container (set by the framework not to receive mouse messages),
        // so events must be bound to the XML root container (the actually visible notification bar).
        Box* pContentBox = GetXmlRoot();
        ASSERT(pContentBox != nullptr);
        if (pContentBox == nullptr) {
            return;
        }

        // Clicking anywhere on the notification closes it immediately (plain containers do not dispatch kEventClick, so use the left mouse button up event)
        pContentBox->AttachButtonUp([this](const EventArgs& /*args*/) {
            RequestClose();
            return true;
        });

        // Mouse enters notification area: pause the auto-close countdown
        pContentBox->AttachMouseEnter([this](const EventArgs& /*args*/) {
            PauseAutoCloseTimer();
            return true;
        });

        // Mouse leaves notification area: resume the countdown for the remaining time
        pContentBox->AttachMouseLeave([this](const EventArgs& /*args*/) {
            ResumeAutoCloseTimer();
            return true;
        });
    }

    void ToastWnd::InitActions()
    {
        if (m_actions.empty()) {
            return;
        }
        Box* pActions = dynamic_cast<Box*>(FindControl("toast_actions"));
        if (pActions == nullptr) {
            return;
        }
        m_pActionBox = pActions;

        for (const ToastAction& action : m_actions) {
            ui::Button* pBtn = new ui::Button(this);
            if (action.bTextId) {
                pBtn->SetTextId(action.text);
            }
            else {
                pBtn->SetText(action.text);
            }
            // Style: same as calendar today/clear buttons (rounded border + hover/pressed feedback), semantic colors adapt to light/dark themes
            pBtn->SetAttribute("width", "auto");
            pBtn->SetAttribute("height", "28");
            pBtn->SetAttribute("margin", "4,0,4,0");
            pBtn->SetAttribute("min_width", "64");
            pBtn->SetAttribute("text_padding", "12,0,12,0");
            pBtn->SetAttribute("font", "system_regular_12");
            pBtn->SetAttribute("text_color", "color_accent");
            pBtn->SetAttribute("border_size", "1");
            pBtn->SetAttribute("border_round", "4,4");
            pBtn->SetAttribute("normal_border_color", "border_control_normal");
            pBtn->SetAttribute("hovered_border_color", "border_btn_hovered");
            pBtn->SetAttribute("hovered_color", "bg_btn_hovered");
            pBtn->SetAttribute("pressed_color", "bg_btn_pressed");
            // Click: run the callback first, then close the notification (button has mouse_enabled=true, so it does not bubble to the root container's close handler)
            pBtn->AttachClick([this, action](const ui::EventArgs& /*args*/) {
                if (action.callback) {
                    action.callback();
                }
                RequestClose();
                return true;
            });
            pActions->AddItem(pBtn);
        }

        pActions->SetVisible(true);
    }

    void ToastWnd::MeasureAndPosition()
    {
        ASSERT(m_pRootBox != nullptr);
        if (m_pRootBox == nullptr) {
            return;
        }

        // Estimate the final size using the monitor work area as available space (the return value includes the window shadow)
        UiRect rcWork;
        GetMonitorWorkRect(rcWork);
        Dpi().WindowSizeToClientSize(rcWork);
        UiSize szAvailable(rcWork.Width(), rcWork.Height());

        UiEstSize estSize = m_pRootBox->EstimateSize(szAvailable);
        UiSize szWindow(szAvailable.cx, szAvailable.cy);
        if (estSize.cx.IsInt32()) {
            szWindow.cx = estSize.cx.GetInt32();
        }
        if (estSize.cy.IsInt32()) {
            szWindow.cy = estSize.cy.GetInt32();
        }

        m_nWindowWidth = szWindow.cx;
        m_nWindowHeight = szWindow.cy;

        // The root container padding is the area occupied by the shadow on all sides (see Menu::ResizeMenu)
        UiPadding rcShadow = m_pRootBox->GetPadding();
        m_nClientWidth = szWindow.cx - rcShadow.left - rcShadow.right;
        m_nClientHeight = szWindow.cy - rcShadow.top - rcShadow.bottom;
        if (m_nClientWidth < 10) {
            m_nClientWidth = 10;
        }
        if (m_nClientHeight < 10) {
            m_nClientHeight = 10;
        }
    }

    void ToastWnd::StartAutoCloseTimer(int32_t nDelayMs)
    {
        CancelAutoCloseTimer();
        m_remainingMs = nDelayMs;
        if (nDelayMs <= 0) {
            // 0 means do not auto-close
            return;
        }

        m_nExpireTick = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count() + nDelayMs;
        m_nAutoCloseTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
            kThreadUI,
            UiBind(this, [this]() {
                m_nAutoCloseTaskId = 0;
                m_nExpireTick = 0;
                RequestClose();
            }),
            nDelayMs);
    }

    void ToastWnd::PauseAutoCloseTimer()
    {
        if (m_bClosing || (m_durationMs <= 0) || (m_nExpireTick == 0)) {
            return;
        }
        int64_t nNow = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        int32_t nRemain = static_cast<int32_t>(m_nExpireTick - nNow);
        if (nRemain < 0) {
            nRemain = 0;
        }
        CancelAutoCloseTimer();
        m_remainingMs = nRemain;
    }

    void ToastWnd::ResumeAutoCloseTimer()
    {
        if (m_bClosing || (m_durationMs <= 0) || (m_nExpireTick != 0)) {
            return;
        }
        if (m_remainingMs > 0) {
            StartAutoCloseTimer(m_remainingMs);
        }
        else {
            // Dwell time has expired (the deadline passed during pause); close immediately
            RequestClose();
        }
    }

    void ToastWnd::CancelAutoCloseTimer()
    {
        if (m_nAutoCloseTaskId != 0) {
            GlobalManager::Instance().Thread().CancelTask(m_nAutoCloseTaskId);
            m_nAutoCloseTaskId = 0;
        }
        m_nExpireTick = 0;
    }

    void ToastWnd::PlayEnterAnimation()
    {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        if (m_pEnterPlayer != nullptr) {
            m_pEnterPlayer->Stop();
        }
        m_pEnterPlayer = std::make_unique<AnimationPlayer>();
        AnimationPlayer* pPlayer = m_pEnterPlayer.get();
        pPlayer->SetAnimationType(AnimationType::kAnimationNone);
        pPlayer->SetStartValue(0);
        pPlayer->SetEndValue(100);
        pPlayer->SetTotalMillSeconds(kEnterAnimMs);
        pPlayer->SetFrameIntervalMillSeconds(1000 / 60);
        pPlayer->SetEasingFunctionType(EaseOutCubic);
        pPlayer->SetPlayCallback([this, weakFlag](int32_t nValue) {
            if (weakFlag.expired()) {
                return;
            }
            int32_t nAlpha = 255 * nValue / 100;
            // Slide distance is in logical pixels and must be converted to layout coordinates (physical pixels)
            int32_t nOffset = Dpi().GetScaleInt(kEnterSlideOffset) * (100 - nValue) / 100;
            SetLayeredWindowAlpha(nAlpha);
            MoveToWindowPos(m_nWindowX, m_nWindowY + nOffset);
        });
        pPlayer->SetCompleteCallback([this, weakFlag]() {
            if (weakFlag.expired()) {
                return;
            }
            SetLayeredWindowAlpha(255);
            MoveToWindowPos(m_nWindowX, m_nWindowY);
        });
        pPlayer->Start();
    }

    void ToastWnd::PlayExitAnimation()
    {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        if (m_pEnterPlayer != nullptr) {
            m_pEnterPlayer->Stop();
        }
        if (m_pMovePlayer != nullptr) {
            m_pMovePlayer->Stop();
        }
        if (m_pExitPlayer != nullptr) {
            m_pExitPlayer->Stop();
        }
        m_pExitPlayer = std::make_unique<AnimationPlayer>();
        AnimationPlayer* pPlayer = m_pExitPlayer.get();
        pPlayer->SetAnimationType(AnimationType::kAnimationNone);
        pPlayer->SetStartValue(0);
        pPlayer->SetEndValue(100);
        pPlayer->SetTotalMillSeconds(kExitAnimMs);
        pPlayer->SetFrameIntervalMillSeconds(1000 / 60);
        pPlayer->SetEasingFunctionType(EaseInCubic);
        pPlayer->SetPlayCallback([this, weakFlag](int32_t nValue) {
            if (weakFlag.expired()) {
                return;
            }
            int32_t nAlpha = 255 * (100 - nValue) / 100;
            SetLayeredWindowAlpha(nAlpha);
        });
        pPlayer->SetCompleteCallback([this, weakFlag]() {
            if (weakFlag.expired()) {
                return;
            }
            SetLayeredWindowAlpha(0);
            CloseWnd();
        });
        pPlayer->Start();
    }

    void ToastWnd::PlayMoveAnimation(int32_t nFromY, int32_t nToY)
    {
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        if (m_pMovePlayer != nullptr) {
            m_pMovePlayer->Stop();
        }
        m_pMovePlayer = std::make_unique<AnimationPlayer>();
        AnimationPlayer* pPlayer = m_pMovePlayer.get();
        pPlayer->SetAnimationType(AnimationType::kAnimationNone);
        pPlayer->SetStartValue(0);
        pPlayer->SetEndValue(100);
        pPlayer->SetTotalMillSeconds(kEnterAnimMs);
        pPlayer->SetFrameIntervalMillSeconds(1000 / 60);
        pPlayer->SetEasingFunctionType(EaseOutCubic);
        pPlayer->SetPlayCallback([this, weakFlag, nFromY, nToY](int32_t nValue) {
            if (weakFlag.expired()) {
                return;
            }
            int32_t nY = nFromY + (nToY - nFromY) * nValue / 100;
            MoveToWindowPos(m_nWindowX, nY);
        });
        pPlayer->SetCompleteCallback([this, weakFlag, nToY]() {
            if (weakFlag.expired()) {
                return;
            }
            MoveToWindowPos(m_nWindowX, nToY);
        });
        pPlayer->Start();
    }

    void ToastWnd::RequestClose()
    {
        if (m_bClosing) {
            return;
        }
        m_bClosing = true;
        CancelAutoCloseTimer();

        // Remove from the active list; the remaining notifications shift up to fill the gap
        auto it = std::find(s_toasts.begin(), s_toasts.end(), this);
        if (it != s_toasts.end()) {
            s_toasts.erase(it);
        }
        LayoutAllToasts(true);

        PlayExitAnimation();
    }

    void ToastWnd::LayoutAllToasts(bool bAnimate)
    {
        for (ToastWndPtr pToast : s_toasts) {
            if ((pToast == nullptr) || pToast->m_bClosing || !pToast->IsWindow()) {
                continue;
            }
            int32_t nNewX = 0;
            int32_t nNewY = 0;
            CalcTargetWindowPos(pToast.get(), nNewX, nNewY);

            const int32_t nOldY = pToast->m_nWindowY;
            pToast->m_nWindowX = nNewX;
            pToast->m_nWindowY = nNewY;

            if (!bAnimate) {
                pToast->MoveToWindowPos(nNewX, nNewY);
                continue;
            }

            // Snap notifications currently playing the enter animation directly to the target position so the two animations do not override each other
            bool bEntering = (pToast->m_pEnterPlayer != nullptr) &&
                             pToast->m_pEnterPlayer->IsPlaying();
            if ((nNewY == nOldY) || bEntering) {
                pToast->MoveToWindowPos(nNewX, nNewY);
                continue;
            }
            pToast->PlayMoveAnimation(nOldY, nNewY);
        }
    }

    void ToastWnd::CalcTargetWindowPos(const ToastWnd* pToast, int32_t& nX, int32_t& nY)
    {
        ASSERT(pToast != nullptr);
        if (pToast == nullptr) {
            nX = 0;
            nY = 0;
            return;
        }

        // 1. Compute the anchor area: prefer the parent window client area, otherwise the monitor work area
        //   Use layout coordinates (physical pixels) consistently during calculation; screen coordinates are converted by pixel density
        UiRect rcAnchor;
        UiRect rcWork;
        WindowPtr pParent = pToast->m_pParentWindow;
        if ((pParent != nullptr) && pParent->IsWindow()) {
            // Parent window client area origin (screen coordinates)
            UiPoint ptOrigin(0, 0);
            pParent->ClientToScreen(ptOrigin);
            // Parent window client area size (layout coordinates -> screen coordinates) so it can be added to the client origin
            UiRect rcClient;
            pParent->GetClientRect(rcClient);
            pParent->Dpi().ClientSizeToWindowSize(rcClient);
            rcAnchor = UiRect(ptOrigin.x, ptOrigin.y,
                              ptOrigin.x + rcClient.Width(), ptOrigin.y + rcClient.Height());
            // Convert the entire anchor rectangle to layout coordinates for subsequent positioning calculations
            pParent->Dpi().WindowSizeToClientSize(rcAnchor);

            pParent->GetMonitorWorkRect(rcWork);
            pParent->Dpi().WindowSizeToClientSize(rcWork);
        }
        else {
            UiPoint ptCursor;
            pToast->GetCursorPos(ptCursor);
            pToast->GetMonitorWorkRect(ptCursor, rcWork);
            pToast->Dpi().WindowSizeToClientSize(rcWork);
            rcAnchor = rcWork;
        }

        // When the parent window has a "custom-drawn shadow", GetClientRect returns the whole window rectangle (content + shadow);
        // using the whole window as the anchor would make the Toast measure margins from the top of the shadow and cover the parent's shadow.
        // Shrink the anchor inward by the parent window shadow to get the "visible content area", ensuring the Toast does not cover the parent's shadow.
        // Note: The system shadow (DWM) is drawn outside the window by the OS, so the whole window is the content area and needs no shrinking;
        //    when shadows are disabled or the window is maximized, GetCurrentShadowCorner returns all zeros and shrinking is a no-op.
        if (pParent != nullptr) {
            UiPadding rcParentShadow = pParent->GetCurrentShadowCorner();
            rcAnchor.left   += rcParentShadow.left;
            rcAnchor.top    += rcParentShadow.top;
            rcAnchor.right  -= rcParentShadow.right;
            rcAnchor.bottom -= rcParentShadow.bottom;
            if ((rcAnchor.left >= rcAnchor.right) || (rcAnchor.top >= rcAnchor.bottom)) {
                // Defensive: fall back to no shrinking when the shadow is abnormal (much larger than the window) to avoid invalidating the anchor rectangle
                rcAnchor.left   -= rcParentShadow.left;
                rcAnchor.top    -= rcParentShadow.top;
                rcAnchor.right  += rcParentShadow.right;
                rcAnchor.bottom += rcParentShadow.bottom;
            }
        }

        // 2. Sum the heights of notifications on the same anchor that precede this notification (stack offset)
        //   Constants are logical pixels and must be converted to layout coordinates (physical pixels) by scale factor
        const DpiManager& toastDpi = pToast->Dpi();
        const int32_t nToastGap = toastDpi.GetScaleInt(kToastGap);
        const int32_t nRightMargin = toastDpi.GetScaleInt(kRightMargin);
        const int32_t nAnchorMargin = toastDpi.GetScaleInt(kAnchorMargin);
        int32_t nStackOffset = 0;
        for (ToastWndPtr pOther : s_toasts) {
            if (pOther.get() == pToast) {
                break;
            }
            if ((pOther != nullptr) &&
                (pOther->m_pParentWindow == pToast->m_pParentWindow) &&
                (pOther->m_position == pToast->m_position) &&
                !pOther->m_bClosing) {
                nStackOffset += pOther->m_nClientHeight + nToastGap;
            }
        }

        const int32_t nClientW = pToast->m_nClientWidth;
        const int32_t nClientH = pToast->m_nClientHeight;

        // 3. Horizontal position
        int32_t nClientX = 0;
        switch (pToast->m_position) {
        case kPosTopRight:
        case kPosBottomRight:
            nClientX = rcAnchor.right - nRightMargin - nClientW;
            break;
        case kPosTop:
        case kPosCenter:
        case kPosBottom:
        default:
            nClientX = rcAnchor.CenterX() - nClientW / 2;
            break;
        }

        // 4. Vertical position
        int32_t nClientY = 0;
        switch (pToast->m_position) {
        case kPosBottom:
        case kPosBottomRight:
            nClientY = rcAnchor.bottom - nAnchorMargin - nStackOffset - nClientH;
            break;
        case kPosCenter:
            nClientY = rcAnchor.CenterY() - nClientH / 2 + nStackOffset;
            break;
        case kPosTop:
        case kPosTopRight:
        default:
            nClientY = rcAnchor.top + nAnchorMargin + nStackOffset;
            break;
        }

        // 5. Clamp to the monitor work area
        if (nClientX < rcWork.left) {
            nClientX = rcWork.left;
        }
        if (nClientX + nClientW > rcWork.right) {
            nClientX = rcWork.right - nClientW;
        }
        if (nClientY < rcWork.top) {
            nClientY = rcWork.top;
        }
        if (nClientY + nClientH > rcWork.bottom) {
            nClientY = rcWork.bottom - nClientH;
        }

        // 6. Convert to window coordinates (including shadow offset)
        UiPadding rcShadow = pToast->m_pRootBox != nullptr ?
                             pToast->m_pRootBox->GetPadding() : UiPadding();
        nX = nClientX - rcShadow.left;
        nY = nClientY - rcShadow.top;
    }

    void ToastWnd::MoveToWindowPos(int32_t nX, int32_t nY)
    {
        int32_t nWindowX = nX;
        int32_t nWindowY = nY;
        UiSize szWindow(m_nWindowWidth, m_nWindowHeight);
        Dpi().ClientSizeToWindowSize(nWindowX);
        Dpi().ClientSizeToWindowSize(nWindowY);
        Dpi().ClientSizeToWindowSize(szWindow);
        SetWindowPos(InsertAfterWnd(InsertAfterFlag::kHWND_TOPMOST),
                     nWindowX, nWindowY, szWindow.cx, szWindow.cy,
                     kSWP_SHOWWINDOW | kSWP_NOACTIVATE);
    }

} //namespace ui
