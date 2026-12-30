#include "dui/Control/Combo.h"
#include "dui/Core/Window.h"
#include "dui/Core/Keyboard.h"
#include "dui/Box/ListBox.h"
#include "dui/Box/HBox.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Animation/PopupAnimation.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/WindowAnchorFollower.h"
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    #include <SDL3/SDL.h>
    #include "dui/Utils/StringConvert.h"
#endif

namespace ui
{

/** Delay before confirming the focus state after focus is lost (milliseconds)
*/
constexpr uint32_t kFocusLostCheckDelayMs = 20;

/** Drop-down list window
*/
class CComboWnd: public Window
{
    typedef Window BaseClass;
public:
    /** Create and show the drop-down window
    */
    void InitComboWnd(Combo* pOwner, bool bActivated);

    /** Update the position and size of the drop-down window
    */
    void UpdateComboWnd();

    //Overrides of base class virtual functions
    virtual void PreInitWindow() override;
    virtual void OnInitWindow() override;
    virtual void OnCloseWindow() override;
    virtual void OnFinalMessage() override;
    virtual void OnWindowShadowTypeChanged() override;

    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    virtual LRESULT OnSetFocusMsg(WindowBase* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Keyboard message filter callback in SDL mode: forwards text input and editable keys to the host Combo's edit box
    *   After the drop-down window is activated (SDL + Windows), keyboard focus is on the drop-down window and the edit box receives no keyboard messages;
    *   here, keyboard messages other than arrow keys and special function keys are forwarded to the edit box so text can be entered and edited while the drop-down list is expanded
    * @return true indicates the message was forwarded to the edit box and is no longer dispatched to the drop-down window's focused control
    */
    bool OnKeyboardFilterMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
#endif

    /** Close the drop-down box
    * @param [in] bCanceled true indicates cancel; otherwise indicates normal close
    * @param [in] needUpdateSelItem true indicates the selected item needs to be updated; otherwise no update is needed
    */
    void CloseComboWnd(bool bCanceled, bool needUpdateSelItem);

    /** Close the drop-down window when the host control is destroyed (do not call back the host, to avoid accessing an object being destroyed)
    */
    void CloseComboWndOnOwnerDestroy();

private:
    /** Calculate the display rectangle of the drop-down box
    */
    UiRect GetComboWndRect() const;

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    /** Start forwarding keyboard input: install the message filter and enable text input for the drop-down window */
    void StartKeyboardForward();

    /** Stop forwarding keyboard input: remove the message filter and disable text input for the drop-down window */
    void StopKeyboardForward();

    /** Update the IME candidate window positioning area: convert from the edit box caret position to the drop-down window client area coordinates */
    void UpdateTextInputArea();

    //Keyboard input filter (used in SDL mode when the drop-down window is active)
    std::unique_ptr<IUIMessageFilter> m_pKeyboardFilter;

    //Whether keyboard input is currently being forwarded to the edit box
    bool m_bKeyboardForwarding = false;
#endif

private:
    //Associated Combo interface
    ControlPtrT<Combo> m_pOwner;

    //Index of the previous selected item
    size_t m_iOldSel = Box::InvalidIndex;

    //Previous text content of the Edit control
    UiString m_editText;

    //Whether it has already been closed
    bool m_bIsClosed = false;

    //ShowWindow command used when showing the window (used under Wayland when re-showing after resizing the drop-down window)
    ShowWindowCommands m_nShowWindowCmd = kSW_SHOW_NA;

    //Fade-in animation player used when showing the window (controlled by the global PopupAnimation switch)
    std::unique_ptr<AnimationPlayer> m_pFadeInPlayer;

    //Follow position changes of the host control (host window moves, or the containing scroll container scrolls)
    WindowAnchorFollower m_anchorFollower;
};

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
/** Convert SDL modifier key flags to dui ModifierKey flags
*/
uint32_t SDLKeyModToModifierKey(SDL_Keymod keymod)
{
    uint32_t modifierKey = 0;
    if (keymod & SDL_KMOD_CTRL) {
        modifierKey |= ModifierKey::kControl;
    }
    if (keymod & SDL_KMOD_SHIFT) {
        modifierKey |= ModifierKey::kShift;
    }
    if (keymod & SDL_KMOD_ALT) {
        modifierKey |= ModifierKey::kAlt;
    }
    if (keymod & SDL_KMOD_GUI) {
        modifierKey |= ModifierKey::kWin;
    }
    return modifierKey;
}

/** Determine whether a key needs to be forwarded to the edit box: arrow keys and special function keys are handled by the drop-down window itself; the rest are forwarded to the edit box
*/
bool IsEditForwardKey(VirtualKeyCode vkCode)
{
    if ((vkCode >= kVK_F1) && (vkCode <= kVK_F24)) {
        //Function keys
        return false;
    }
    if ((vkCode >= kVK_BROWSER_BACK) && (vkCode <= kVK_LAUNCH_APP2)) {
        //Browser keys, media keys, launch keys
        return false;
    }
    switch (vkCode) {
    //case kVK_LEFT:
    case kVK_UP:
    //case kVK_RIGHT:
    case kVK_DOWN:
        //Arrow keys: used for drop-down list navigation
        return false;
    case kVK_HOME:
    case kVK_END:
    case kVK_PRIOR:
    case kVK_NEXT:
        //Home/End keys, page keys: used for drop-down list navigation
        return false;
    case kVK_ESCAPE:
    case kVK_RETURN:
    case kVK_TAB:
        //Window control keys
        return false;
    case kVK_SHIFT:
    case kVK_LSHIFT:
    case kVK_RSHIFT:
    case kVK_CONTROL:
    case kVK_LCONTROL:
    case kVK_RCONTROL:
    case kVK_MENU:
    case kVK_LMENU:
    case kVK_RMENU:
    case kVK_LWIN:
    case kVK_RWIN:
    case kVK_APPS:
    case kVK_CAPITAL:
    case kVK_NUMLOCK:
    case kVK_SCROLL:
    case kVK_SNAPSHOT:
    case kVK_PAUSE:
    case kVK_SLEEP:
        //Modifier keys, lock keys and system keys
        return false;
    case kVK_PROCESSKEY:
    case kVK_PACKET:
        //IME processing keys
        return false;
    default:
        break;
    }
    return true;
}

/** Keyboard input filter for the drop-down window (SDL mode)
*   In SDL mode, the drop-down window must be activated to drag the list scrollbar normally; at that point keyboard focus is on the drop-down window,
*   and IME/text input events do not reach the Combo edit box, making it impossible to type and edit text.
*   This filter forwards keys other than arrow keys and special function keys, along with text input, to the edit box,
*   keeping editing behavior consistent with when the edit box has focus while the drop-down list is expanded.
*/
class ComboKeyboardFilter : public IUIMessageFilter
{
public:
    explicit ComboKeyboardFilter(CComboWnd* pComboWnd) : m_pComboWnd(pComboWnd) { }

    virtual LRESULT FilterMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) override
    {
        if (m_pComboWnd != nullptr) {
            bHandled = m_pComboWnd->OnKeyboardFilterMessage(uMsg, wParam, lParam);
        }
        return 0;
    }

private:
    //Drop-down window (lifetime is guaranteed by the drop-down window: this filter is removed before closing)
    CComboWnd* m_pComboWnd;
};
#endif

void CComboWnd::InitComboWnd(Combo* pOwner, bool bActivated)
{
    ASSERT(pOwner != nullptr);
    if (pOwner == nullptr) {
        return;
    }
    m_pOwner = pOwner;
    m_iOldSel = m_pOwner->GetCurSel();
    m_editText = m_pOwner->GetText();
    m_bIsClosed = false;

    //Set the display position and size of the drop-down box to avoid a black screen when the popup appears
    UiRect rcWnd = GetComboWndRect();
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
#if defined (DUI_BUILD_FOR_SDL) && !defined (DUI_BUILD_FOR_WIN)
    createWndParam.m_dwExStyle |= kWS_EX_NOACTIVATE;
#endif
    createWndParam.m_nX = rcWnd.left;
    createWndParam.m_nY = rcWnd.top;
    createWndParam.m_nWidth = rcWnd.Width();
    createWndParam.m_nHeight = rcWnd.Height();
    CreateWnd(pOwner->GetWindow(), createWndParam);

    //Drop-down window fade-in animation: set Alpha to 0 before showing, then animate to fully opaque when shown
    PopupAnimation::PlayFadeIn(this, m_pFadeInPlayer);

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    //SDL mode requires an activated window; otherwise scrollbars in the list do not work (clicking the scrollbar with the mouse cannot scroll)
    bActivated = true;
#endif
    UpdateComboWnd();
    if (bActivated) {
        m_nShowWindowCmd = kSW_SHOW_NORMAL;
        ShowWindow(ui::kSW_SHOW_NORMAL);
        SetWindowForeground();
        KeepParentActive();
        pOwner->GetTreeView()->SetFocus();
        pOwner->SetState(kControlStateHovered);
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
        //After the drop-down window is activated, keyboard focus is on the drop-down window: forward text input to the edit box
        StartKeyboardForward();
#endif
    }
    else {
        m_nShowWindowCmd = kSW_SHOW_NA;
        ShowWindow(ui::kSW_SHOW_NA);
        //Non-activating popup: showing the drop-down list clears the host's dui focus.
        //An editable DropDown must return focus to the edit box, otherwise text input cannot continue after expansion.
        if (pOwner->GetComboType() == Combo::kCombo_DropDown) {
            if (RichEdit* pEditControl = pOwner->GetEditControl()) {
                pEditControl->SetFocus();
            }
        }
    }
    if (Box::IsValidItemIndex(m_iOldSel)) {
        //When expanding, ensure the selected item is visible
        UpdateWindow();
        pOwner->GetTreeView()->EnsureVisible(m_iOldSel, ListBoxVerVisible::kVisibleAtCenter);
    }

    //Follow the host control: update the drop-down window position synchronously when the window moves or the scroll container scrolls
    m_anchorFollower.Start(
        [this]() -> UiRect {
            Combo* pOwner = m_pOwner.get();
            if ((pOwner == nullptr) || (pOwner->GetWindow() == nullptr)) {
                return UiRect();
            }
            UiRect rcOwner = pOwner->GetPos();
            UiPoint scrollOffset = pOwner->GetScrollOffsetInScrollBox();
            rcOwner.Offset(-scrollOffset.x, -scrollOffset.y);
            pOwner->GetWindow()->ClientToScreen(rcOwner);
            return rcOwner;
        },
        [this]() {
            if (!m_bIsClosed) {
                UpdateComboWnd();
            }
        });

    //Send an event
    pOwner->SendEvent(kEventWindowCreate);
}

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
bool CComboWnd::OnKeyboardFilterMessage(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    Combo* pOwner = m_pOwner.get();
    if ((pOwner == nullptr) || m_bIsClosed || (pOwner->GetComboType() != Combo::kCombo_DropDown)) {
        return false;
    }
    RichEdit* pEditControl = pOwner->GetEditControl();
    if ((pEditControl == nullptr) || !pEditControl->IsVisible() ||
        !pEditControl->IsEnabled() || pEditControl->IsReadOnly()) {
        return false;
    }

    if (uMsg == SDL_EVENT_TEXT_INPUT) {
        //Text input event (including text committed by the IME): dispatch to the edit box to insert text (consistent with the native window text input dispatch convention)
        const SDL_Event* pEvent = (const SDL_Event*)wParam;
        if ((pEvent == nullptr) || (pEvent->text.text == nullptr)) {
            return false;
        }
        std::wstring textW = StringConvert::UTF8ToWString(pEvent->text.text);
        if (textW.empty()) {
            return false;
        }
        EventArgs msg;
        msg.eventType = kEventChar;
        msg.eventData = SDL_EVENT_TEXT_INPUT;
        msg.vkCode = kVK_None;
        msg.modifierKey = SDLKeyModToModifierKey(SDL_GetModState());
        msg.wParam = (WPARAM)textW.c_str();
        msg.lParam = (LPARAM)textW.size();
        pEditControl->SendEvent(kEventChar, msg);

        //Caret position changes after text insertion: update the IME candidate window positioning area for the next composition input
        UpdateTextInputArea();
        return true;
    }

    if ((uMsg == SDL_EVENT_KEY_DOWN) || (uMsg == SDL_EVENT_KEY_UP)) {
        //Key messages (other than arrow keys and special function keys): dispatch to the edit box, e.g. Backspace, Delete, Ctrl+C/V/X, etc.
        const SDL_Event* pEvent = (const SDL_Event*)wParam;
        if (pEvent == nullptr) {
            return false;
        }
        if ((uMsg == SDL_EVENT_KEY_DOWN) && (NativeWnd() != nullptr)) {
            //Focus changes and similar scenarios disable the IME: ensure subsequent key presses still produce text input events
            NativeWnd()->SetImeOpenStatus(true);
            //Update the IME candidate window positioning area to avoid the candidate window appearing in the upper-left corner of the screen
            UpdateTextInputArea();
        }
        VirtualKeyCode vkCode = Keycode::GetVirtualKeyCode(pEvent->key.key);
        if (!IsEditForwardKey(vkCode)) {
            return false;
        }
        EventArgs msg;
        msg.eventType = (uMsg == SDL_EVENT_KEY_DOWN) ? kEventKeyDown : kEventKeyUp;
        msg.eventData = (int32_t)uMsg;
        msg.vkCode = vkCode;
        msg.modifierKey = SDLKeyModToModifierKey(pEvent->key.mod);
        msg.wParam = wParam;
        msg.lParam = lParam;
        pEditControl->SendEvent(msg.eventType, msg);
        return true;
    }
    return false;
}

void CComboWnd::StartKeyboardForward()
{
    if (m_pKeyboardFilter == nullptr) {
        m_pKeyboardFilter = std::make_unique<ComboKeyboardFilter>(this);
    }
    AddMessageFilter(m_pKeyboardFilter.get());
    m_bKeyboardForwarding = true;

    //After the drop-down window is activated, enable text input for that window; otherwise SDL does not generate text input events
    if (NativeWnd() != nullptr) {
        NativeWnd()->SetImeOpenStatus(true);
    }
    //Text input is owned by this window, so the IME candidate window positioning area must be set in this window's coordinates
    UpdateTextInputArea();
}

void CComboWnd::UpdateTextInputArea()
{
    Combo* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return;
    }
    RichEdit* pEditControl = pOwner->GetEditControl();
    Window* pOwnerWindow = pOwner->GetWindow();
    if ((pEditControl == nullptr) || (pOwnerWindow == nullptr) || (NativeWnd() == nullptr)) {
        return;
    }
    //Get the edit box caret position (layout coordinates, including the control position and subtracting internal control scroll offsets)
    UiRect rcCaret = pEditControl->GetCaretRect();
    UiPoint scrollOffset = pEditControl->GetScrollOffsetInScrollBox();
    rcCaret.Offset(-scrollOffset.x, -scrollOffset.y);

    //Convert to screen coordinates, then to this window's (drop-down window's) client area coordinates:
    //The edit box belongs to the host window, while text input is owned by this window, so the candidate window can only be positioned in this window's coordinates
    pOwnerWindow->ClientToScreen(rcCaret);
    ScreenToClient(rcCaret);
    NativeWnd()->SetTextInputArea(&rcCaret, Dpi().GetScaleInt(1));
}

void CComboWnd::StopKeyboardForward()
{
    m_bKeyboardForwarding = false;
    if (m_pKeyboardFilter != nullptr) {
        RemoveMessageFilter(m_pKeyboardFilter.get());
    }
    //Disable text input for the drop-down window to avoid affecting the host window's IME state after window destruction
    if (NativeWnd() != nullptr) {
        NativeWnd()->SetImeOpenStatus(false);
    }
}
#endif

UiRect CComboWnd::GetComboWndRect() const
{
    ControlPtrT<Combo> pOwner = m_pOwner;
    if (pOwner == nullptr) {
        return UiRect();
    }
    //Shadow size
    ui::UiPadding rcPadding;
    if (IsWindow()) {
        rcPadding = GetCurrentShadowCorner();
    }

    // Position the popup window in absolute space
    UiSize szDrop = pOwner->GetDropBoxSize();
    UiRect rcOwner = pOwner->GetPos();
    UiPoint scrollBoxOffset = pOwner->GetScrollOffsetInScrollBox();
    rcOwner.Offset(-scrollBoxOffset.x, -scrollBoxOffset.y);

    UiRect rc = rcOwner;
    rc.top = rc.bottom + Dpi().GetScaleInt(1);  // Use the parent window left/bottom position as the popup window origin
    rc.bottom = rc.top + szDrop.cy;             // Calculate the popup window height
    if (szDrop.cx > 0) {
        rc.right = rc.left + szDrop.cx;         // Calculate the popup window width
    }

    //If the child container contains only stretch items, there is no need to estimate the size (it would fail and cannot be estimated); instead display using the configured drop-down box size
    bool bCanEstimateSize = true;
    if (pOwner->GetTreeView()->GetFixedHeight().IsStretch() && pOwner->GetTreeView()->GetFixedWidth().IsStretch()) {
        size_t nItemCount = pOwner->GetTreeView()->GetItemCount();
        if (nItemCount > 0) {
            bCanEstimateSize = false;
            for (size_t nItemIndex = 0; nItemIndex < nItemCount; nItemIndex++) {
                Control* pControl = pOwner->GetTreeView()->GetItemAt(nItemIndex);
                if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
                    continue;
                }
                if (!pControl->GetFixedHeight().IsStretch() || !pControl->GetFixedWidth().IsStretch()) {
                    bCanEstimateSize = true;
                    break;
                }
            }
        }
    }

    int32_t cyFixed = 0;
    if (bCanEstimateSize && pOwner->GetTreeView()->GetItemCount() > 0) {
        UiSize szAvailable(rc.Width(), rc.Height());
        UiFixedInt oldFixedHeight = pOwner->GetTreeView()->GetFixedHeight();
        pOwner->GetTreeView()->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
        UiEstSize estSize = pOwner->GetTreeView()->EstimateSize(szAvailable);
        pOwner->GetTreeView()->SetFixedHeight(oldFixedHeight, false, false);
        cyFixed = estSize.cy.GetInt32();
    }
    if (cyFixed == 0) {
        cyFixed = szDrop.cy;
    }
    rc.bottom = rc.top + std::min(cyFixed, szDrop.cy);

    rc.Inflate(rcPadding);
    pOwner->GetWindow()->ClientToScreen(rc);

    UiRect rcWork;
    pOwner->GetWindow()->GetMonitorWorkRect(rcWork);
    if (rc.bottom > rcWork.bottom || m_pOwner->IsPopupTop()) {
        rc.left = rcOwner.left;
        rc.right = rcOwner.right;
        if (szDrop.cx > 0) {
            rc.right = rc.left + szDrop.cx;
        }
        rc.top = rcOwner.top - std::min(cyFixed, szDrop.cy);
        rc.bottom = rcOwner.top;
        rc.Inflate(rcPadding);
        pOwner->GetWindow()->ClientToScreen(rc);
    }

    //Clamp within the monitor work area to avoid the drop-down window overflowing at screen edges
    if (rc.right > rcWork.right) {
        rc.Offset(-(rc.right - rcWork.right), 0);
    }
    if (rc.left < rcWork.left) {
        rc.Offset(rcWork.left - rc.left, 0);
    }
    return rc;
}

void CComboWnd::UpdateComboWnd()
{
    UiRect rc = GetComboWndRect();
    if (rc.IsEmpty()) {
        return;
    }
    if (m_bIsClosed) {
        SetWindowPos(InsertAfterWnd(), rc.left, rc.top, rc.Width(), rc.Height(), kSWP_NOZORDER | kSWP_NOACTIVATE);
        return;
    }
    //Under Wayland, when the popup window size changes, it is internally rebuilt by hiding and showing it again
    SetPopupWindowPos(rc, m_nShowWindowCmd);
}

void CComboWnd::OnFinalMessage()
{
    m_anchorFollower.Stop();
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    StopKeyboardForward();
#endif
    if (m_pOwner != nullptr) {
        if (m_pOwner->GetTreeView()->GetWindow() == this) {
            m_pOwner->GetTreeView()->SetWindow(nullptr);
            m_pOwner->GetTreeView()->SetParent(nullptr);
        }
        if (m_pOwner->m_pWindow == this) {            
            m_pOwner->m_pWindow = nullptr;
            m_pOwner->SetState(kControlStateNormal);
            m_pOwner->Invalidate();
        }
    }
    BaseClass::OnFinalMessage();
}

void CComboWnd::OnWindowShadowTypeChanged()
{
    if (IsWindow() && (GetRoot() != nullptr)) {
        UpdateComboWnd();
    }
}

void CComboWnd::CloseComboWnd(bool bCanceled, bool needUpdateSelItem)
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    m_anchorFollower.Stop();
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    StopKeyboardForward();
#endif
    Box* pRootBox = GetRoot();
    if ((m_pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        m_pOwner->GetTreeView()->SetWindow(nullptr);
        m_pOwner->GetTreeView()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //Switch the foreground window to the parent window first, to avoid switching to another window after the foreground window closes
    ControlPtrT<Combo> pOwner = m_pOwner;
    if ((pOwner != nullptr) && (pOwner->GetWindow() != nullptr)) {
        if (IsWindowForeground()) {
            pOwner->GetWindow()->SetWindowForeground();
        }
    }

    CloseWnd();
    if (m_pOwner != nullptr) {
        if (bCanceled) {
            m_pOwner->GetTreeView()->SelectItem(m_iOldSel, false, false);
        }
        m_pOwner->OnComboWndClosed(bCanceled, needUpdateSelItem, m_editText.c_str());
    }
}

void CComboWnd::PreInitWindow()
{
    BaseClass::PreInitWindow();
    //The drop-down popup uniformly forces the CPU rendering backend to avoid being affected by the global rendering backend configuration
    SetRenderBackendType(RenderBackendType::kRaster_BackendType, 0, false);
}

void CComboWnd::OnInitWindow()
{
    BaseClass::OnInitWindow();

    Combo* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return;
    }
    SetResourcePath(pOwner->GetWindow()->GetResourcePath());
    SetShadowType(pOwner->GetComboWndShadowType());
    //Keep the border consistent with the menu: the 1px rounded border is drawn uniformly by the window shadow, and TreeView no longer draws its own border
    SetShadowBorderSize(1);
    SetShadowBorderColor("border_window");

    Box* pRoot = new Box(this);
    pRoot->SetAutoDestroyChild(false);
    pRoot->AddItem(pOwner->GetTreeView());
    AttachBox(AttachShadow(pRoot));

    //Update the window position
    UpdateComboWnd();
}

void CComboWnd::CloseComboWndOnOwnerDestroy()
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    m_anchorFollower.Stop();
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    StopKeyboardForward();
#endif
    Box* pRootBox = GetRoot();
    if (pRootBox != nullptr) {
        if (m_pOwner != nullptr) {
            m_pOwner->GetTreeView()->SetWindow(nullptr);
            m_pOwner->GetTreeView()->SetParent(nullptr);
        }
        pRootBox->RemoveAllItems();
    }
    //The host is being destroyed; do not access the host afterwards
    m_pOwner.reset();
    CloseWnd();
}

void CComboWnd::OnCloseWindow()
{
    m_anchorFollower.Stop();
#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
    StopKeyboardForward();
#endif
    Box* pRootBox = GetRoot();
    if ((m_pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        m_pOwner->GetTreeView()->SetWindow(nullptr);
        m_pOwner->GetTreeView()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //The host control may have been destroyed before the drop-down window finishes closing (for example, the host rebuilt child controls in a selection event); check for null
    if ((m_pOwner != nullptr) && (m_pOwner->GetWindow() != nullptr) && m_pOwner->GetWindow()->IsWindow()) {
        m_pOwner->SetPos(m_pOwner->GetPos());
        m_pOwner->SetFocus();
    }    
    BaseClass::OnCloseWindow();
}

LRESULT CComboWnd::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    if (((vkCode == kVK_UP) || (vkCode == kVK_DOWN)) &&
        (m_pOwner != nullptr) &&
        (m_pOwner->GetComboType() == Combo::kCombo_DropDown)) {
        //After the drop-down window is activated by a mouse click, keyboard messages are received by this window and need to be forwarded to Combo to handle arrow keys
        m_pOwner->ProcessDropListKeyDown(vkCode);
        bHandled = true;
        return 0;
    }

    LRESULT lResult = BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
    if (vkCode == kVK_ESCAPE) {
        //Press ESC to cancel
        CloseComboWnd(true, false);
    }
    else if (vkCode == kVK_RETURN) {
        //Press Enter to close the window normally
        CloseComboWnd(false, true);
    }
    return lResult;
}

LRESULT CComboWnd::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(pSetFocusWindow, nativeMsg, bHandled);
    //Focus lost; close the window normally
    //Note: a "does not steal focus" drop-down window does not hold keyboard focus: in SDL, when the mouse clicks this window (or the window is shown),
    //the system briefly moves keyboard focus to this window and then returns it to the host window; the focus loss produced at this point
    //is not a real focus transfer. If the drop-down window were closed here, clicking list items would not respond and
    //in DropList mode the drop-down list would close immediately after a click.
    //Closing such windows is handled by these paths: host window loses focus, ESC/Enter pressed, list item selected, host control clicked again.
    const bool bNoActivateWnd = (NativeWnd() != nullptr) && NativeWnd()->IsWindowNoActivate();
    if (!bNoActivateWnd && pSetFocusWindow != this) {
        CloseComboWnd(false, false);
    }
    return lResult;
}

#if defined (DUI_BUILD_FOR_SDL) && defined (DUI_BUILD_FOR_WIN)
LRESULT CComboWnd::OnSetFocusMsg(WindowBase* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnSetFocusMsg(pLostFocusWindow, nativeMsg, bHandled);
    //When the drop-down window gains focus, the focused control's event handling disables the IME, so SDL no longer generates text input events;
    //here text input is re-enabled to ensure keyboard input can be forwarded to the edit box through the message filter
    if (m_bKeyboardForwarding && (NativeWnd() != nullptr)) {
        NativeWnd()->SetImeOpenStatus(true);
        UpdateTextInputArea();
    }
    return lResult;
}
#endif

////////////////////////////////////////////////////////

Combo::Combo(Window* pWindow) :
    Box(pWindow),
    m_treeView(pWindow),
    m_pWindow(nullptr),
    m_bPopupTop(false),
    m_iCurSel(Box::InvalidIndex),
    m_pIconControl(nullptr),
    m_pEditControl(nullptr),
    m_pButtonControl(nullptr),
    m_comboType(kCombo_DropDown),
    m_bDropListShown(false),
    m_nShadowType(ShadowType::kShadowSmallRound)
{
    SetDropBoxSize({0, 150}, true);
    m_treeView.SetSelectNextWhenActiveRemoved(false);
    m_treeView.AttachSelect(UiBind(&Combo::OnSelectItem, this, std::placeholders::_1));
    //Keyboard focus feedback for interactive controls: show the focus rectangle by default (drawn only after keyboard operation, not after mouse operation)
    SetShowFocusedRect(true);
}

Combo::~Combo()
{
    //Close the drop-down window when the host is destroyed, so it does not keep referencing members such as TreeView that are about to be destroyed
    if (m_pWindow != nullptr) {
        m_pWindow->CloseComboWndOnOwnerDestroy();
        m_pWindow = nullptr;
    }
    if (!IsInited()) {
        if (m_pIconControl != nullptr) {
            delete m_pIconControl.get();
            m_pIconControl = nullptr;
        }
        if (m_pEditControl != nullptr) {
            delete m_pEditControl.get();
            m_pEditControl = nullptr;
        }
        if (m_pButtonControl != nullptr) {
            delete m_pButtonControl.get();
            m_pButtonControl = nullptr;
        }
    }
}

std::string Combo::GetType() const { return DUI_CTR_COMBO; }

void Combo::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "combo_type") {
        if (strValue == "drop_list") {
            SetComboType(kCombo_DropList);
        }
        else if (strValue == "drop_down") {
            SetComboType(kCombo_DropDown);
        }
    }
    else if (strName == "shadow_type") {
        //Set the drop-down window shadow type
        ShadowType nShadowType = ShadowType::kShadowDefault;
        if (Shadow::GetShadowType(strValue, nShadowType)) {
            SetComboWndShadowType(nShadowType);
        }
    }
    else if ((strName == "dropbox_size") || (strName == "dropboxsize") ) {
        //Set the drop-down list size (width and height)
        UiSize szDropBoxSize;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szDropBoxSize);
        SetDropBoxSize(szDropBoxSize, true);
    }
    else if ((strName == "popup_top") || (strName == "popuptop")) {
        //Whether the drop-down list pops up upward
        SetPopupTop(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "combo_tree_view_class") {
        SetComboTreeClass(strValue);
    }
    else if (strName == "combo_tree_node_class") {
        SetComboTreeNodeClass(strValue);
    }
    else if (strName == "combo_icon_class") {
        SetIconControlClass(strValue);
    }
    else if (strName == "combo_edit_class") {
        SetEditControlClass(strValue);
    }
    else if (strName == "combo_button_class") {
        SetButtonControlClass(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void Combo::SetComboWndShadowType(ShadowType nShadowType)
{
    m_nShadowType = nShadowType;
    if (m_pWindow != nullptr) {
        m_pWindow->SetShadowType(nShadowType);
    }
}

ShadowType Combo::GetComboWndShadowType() const
{
    return m_nShadowType;
}

void Combo::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }

    UiSize szDropBoxSize = GetDropBoxSize();
    szDropBoxSize = Dpi().GetScaleSize(szDropBoxSize, nOldDpiScale);
    SetDropBoxSize(szDropBoxSize, false);

    if (m_treeView.GetWindow() == nullptr) {
        m_treeView.SetWindow(GetWindow());
    }
    if ((m_treeView.GetWindow() == GetWindow()) && (m_treeView.GetParent() == nullptr)) {
        m_treeView.ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void Combo::SetComboTreeClass(const std::string& classValue)
{
    if (m_treeView.GetWindow() == nullptr) {
        m_treeView.SetWindow(GetWindow());
    }
    SetAttributeList(&m_treeView, classValue);
}

void Combo::SetComboTreeNodeClass(const std::string& classValue)
{
    m_treeNodeClass = classValue;
}

void Combo::SetIconControlClass(const std::string& classValue)
{
    if (classValue.empty()) {
        RemoveControl(m_pIconControl.get());
        if (m_pIconControl != nullptr) {
            delete m_pIconControl.get();
            m_pIconControl = nullptr;
        }
    }
    else {
        if (m_pIconControl == nullptr) {
            m_pIconControl = new Control(GetWindow());
        }
        SetAttributeList(m_pIconControl.get(), classValue);
    }
}

void Combo::SetEditControlClass(const std::string& classValue)
{
    if (classValue.empty()) {
        RemoveControl(m_pEditControl.get());
        if (m_pEditControl != nullptr) {
            delete m_pEditControl.get();
            m_pEditControl = nullptr;
        }
    }
    else {
        if (m_pEditControl == nullptr) {
            m_pEditControl = new RichEdit(GetWindow());
        }
        SetAttributeList(m_pEditControl.get(), classValue);
    }    
}

void Combo::SetButtonControlClass(const std::string& classValue)
{
    if (classValue.empty()) {
        RemoveControl(m_pButtonControl.get());
        if (m_pButtonControl != nullptr) {
            delete m_pButtonControl.get();
            m_pButtonControl = nullptr;
        }
    }
    else {
        if (m_pButtonControl == nullptr) {
            m_pButtonControl = new Button(GetWindow());
        }
        SetAttributeList(m_pButtonControl.get(), classValue);
    }
}

void Combo::SetAttributeList(Control* pControl, const std::string& classValue)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(classValue, attributeList);
    if (!attributeList.empty()) {
        //Configure from the attribute list
        for (const auto& attribute : attributeList) {
            pControl->SetAttribute(attribute.first, attribute.second);
        }
    }
    else if(!classValue.empty()) {
        //Configure by Class name
        pControl->SetClass(classValue);
    }
}

void Combo::RemoveControl(Control* pControl)
{
    if (IsInited() && (GetItemCount() > 0)) {
        HBox* pBox = dynamic_cast<HBox*>(GetItemAt(0));
        if (pBox != nullptr) {
            pBox->RemoveItem(pControl);
        }
    }
}

bool Combo::CanPlaceCaptionBar() const
{
    return true;
}

std::string Combo::GetBorderColor(ControlStateType stateType) const
{
    std::string borderColor;
    //When an inner child control receives keyboard focus, prefer the focused border color (consistent with controls such as edit boxes and hotkeys)
    if (((m_pIconControl != nullptr) && m_pIconControl->IsFocused()) ||
        ((m_pEditControl != nullptr) && m_pEditControl->IsFocused()) ||
        ((m_pButtonControl != nullptr) && m_pButtonControl->IsFocused())) {
        borderColor = GetFocusedBorderColor();
    }
    if (borderColor.empty() && (m_pIconControl != nullptr)) {
        if (m_pIconControl->IsFocused() || m_pIconControl->IsMouseFocused()) {
            borderColor = BaseClass::GetBorderColor(kControlStateHovered);
        }
    }
    if (borderColor.empty() && (m_pEditControl != nullptr)) {
        if (m_pEditControl->IsFocused() || m_pEditControl->IsMouseFocused()) {
            borderColor = BaseClass::GetBorderColor(kControlStateHovered);
        }
    }
    if (borderColor.empty() && (m_pButtonControl != nullptr)) {
        if (m_pButtonControl->IsFocused() || m_pButtonControl->IsMouseFocused()) {
            borderColor = BaseClass::GetBorderColor(kControlStateHovered);
        }
    }
    if (borderColor.empty() && (m_pWindow != nullptr) && !m_pWindow->IsClosingWnd()) {
        borderColor = BaseClass::GetBorderColor(kControlStateHovered);
    }
    if (borderColor.empty()) {
        borderColor = BaseClass::GetBorderColor(stateType);
    }
    return borderColor;
}

void Combo::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    HBox* pBox = new HBox(GetWindow());
    AddItem(pBox);
    pBox->SetNoFocus();
    AttachMouseEvents(pBox);

    if (m_pIconControl != nullptr) {        
        pBox->AddItem(m_pIconControl.get());
        AttachMouseEvents(m_pIconControl.get());
    }
    if (m_pEditControl != nullptr) {
        pBox->AddItem(m_pEditControl.get());
    }
    if (m_pButtonControl != nullptr) {
        pBox->AddItem(m_pButtonControl.get());
        AttachMouseEvents(m_pButtonControl.get());
    }

    if (m_pIconControl != nullptr) {
        m_pIconControl->SetNoFocus();
    }
    if (m_pButtonControl != nullptr) {
        m_pButtonControl->SetNoFocus();        
        m_pButtonControl->AttachButtonDown(UiBind(&Combo::OnButtonDown, this, std::placeholders::_1));
        m_pButtonControl->AttachClick(UiBind(&Combo::OnButtonClicked, this, std::placeholders::_1));
    }
    if (m_pEditControl != nullptr) {
        m_pEditControl->SetWantReturn(false);
        m_pEditControl->SetWantCtrlReturn(false);
        m_pEditControl->AttachButtonDown(UiBind(&Combo::OnEditButtonDown, this, std::placeholders::_1));
        m_pEditControl->AttachButtonUp(UiBind(&Combo::OnEditButtonUp, this, std::placeholders::_1));
        m_pEditControl->AttachEvent(kEventKeyDown, UiBind(&Combo::OnEditKeyDown, this, std::placeholders::_1), 0);
        m_pEditControl->AttachSetFocus(UiBind(&Combo::OnEditSetFocus, this, std::placeholders::_1));
        m_pEditControl->AttachKillFocus(UiBind(&Combo::OnEditKillFocus, this, std::placeholders::_1));
        m_pEditControl->AttachEvent(kEventWindowKillFocus, UiBind(&Combo::OnWindowKillFocus, this, std::placeholders::_1), 0);
        m_pEditControl->AttachEvent(kEventWindowMove, UiBind(&Combo::OnWindowMove, this, std::placeholders::_1), 0);
        m_pEditControl->AttachEvent(kEventWindowPosChanged, UiBind(&Combo::OnWindowMove, this, std::placeholders::_1), 0);
        m_pEditControl->AttachTextChanged(UiBind(&Combo::OnEditTextChanged, this, std::placeholders::_1));
    }
    SetNoFocus();
    SetComboType(GetComboType());
}

TreeView* Combo::GetTreeView()
{
    return &m_treeView;
}

Control* Combo::GetIconControl() const
{
    return m_pIconControl.get();
}

RichEdit* Combo::GetEditControl() const
{
    return m_pEditControl.get();
}

Button* Combo::GetButtonContrl() const
{
    return m_pButtonControl.get();
}

void Combo::SetComboType(ComboType comboType)
{
    if (comboType == kCombo_DropList) {
        m_comboType = kCombo_DropList;
        if (m_pEditControl != nullptr) {
            //Set read-only and hide the caret
            m_pEditControl->SetReadOnly(true);
            m_pEditControl->SetNoCaretReadonly();
            m_pEditControl->SetCursorType(CursorType::kCursorArrow);
            m_pEditControl->SetUseControlCursor(true);
        }
    }
    else if (comboType == kCombo_DropDown) {
        m_comboType = kCombo_DropDown;
        if (m_pEditControl != nullptr) {
            m_pEditControl->SetReadOnly(false);
            m_pEditControl->SetUseControlCursor(false);
        }
    }
}

Combo::ComboType Combo::GetComboType() const
{
    if (m_comboType == kCombo_DropList) {
        return kCombo_DropList;
    }
    else if (m_comboType == kCombo_DropDown) {
        return kCombo_DropDown;
    }
    return kCombo_DropList;
}

const UiSize& Combo::GetDropBoxSize() const
{
    return m_szDropBox;
}

void Combo::SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi)
{
    ASSERT(szDropBox.cy > 0);
    if (szDropBox.cy <= 0) {
        return;
    }
    szDropBox.Validate();
    if (bNeedScaleDpi) {
        Dpi().ScaleSize(szDropBox);
    }
    m_szDropBox = szDropBox;
}

size_t Combo::GetCount() const
{
    return m_treeView.GetRootNode()->GetDescendantNodeCount();
}

size_t Combo::GetCurSel() const
{ 
    return m_treeView.GetCurSel();
}

bool Combo::SetCurSel(size_t iIndex, bool bTriggerEvent)
{
    size_t iOldSel = m_iCurSel;
    bool bRet = m_treeView.SelectItem(iIndex, false, false);
    m_iCurSel = m_treeView.GetCurSel();
    OnSelectedItemChanged();
    if (m_iCurSel != iOldSel) {
        Invalidate();

        //Trigger the selection change event
        if (bTriggerEvent) {
            SendEvent(kEventSelect, m_iCurSel, iOldSel);
        }        
    }  
    return bRet;
}

size_t Combo::GetItemData(size_t iIndex) const
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        ASSERT(dynamic_cast<TreeNode*>(pControl) != nullptr);
        return pControl->GetUserDataID();
    }
    return 0;
}

bool Combo::HasItemData(size_t iIndex) const
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        ASSERT(dynamic_cast<TreeNode*>(pControl) != nullptr);
        return true;
    }
    return false;
}

bool Combo::SetItemData(size_t iIndex, size_t itemData)
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        ASSERT(dynamic_cast<TreeNode*>(pControl) != nullptr);
        pControl->SetUserDataID(itemData);
        return true;
    }
    return false;
}

std::string Combo::GetItemText(size_t iIndex) const
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
        ASSERT(pTreeNode != nullptr);
        if (pTreeNode != nullptr) {
            return pTreeNode->GetText();
        }        
    }
    return std::string();
}

std::string Combo::GetItemTextId(size_t iIndex) const
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
        ASSERT(pTreeNode != nullptr);
        if (pTreeNode != nullptr) {
            return pTreeNode->GetTextId();
        }
    }
    return std::string();
}

bool Combo::SetItemText(size_t iIndex, const std::string& itemText)
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
        ASSERT(pTreeNode != nullptr);
        if (pTreeNode != nullptr) {
            pTreeNode->SetText(itemText);
            OnSelectedItemChanged();
            return true;
        }
    }
    return false;
}

bool Combo::SetItemTextId(size_t iIndex, const std::string& itemTextId)
{
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
        ASSERT(pTreeNode != nullptr);
        if (pTreeNode != nullptr) {
            pTreeNode->SetTextId(itemTextId);
            OnSelectedItemChanged();
            return true;
        }
    }
    return false;
}

size_t Combo::AddTextItem(const std::string& itemText)
{
    return InsertTextItem(GetCount(), itemText);
}

size_t Combo::AddTextIdItem(const std::string& itemTextId)
{
    return PrivateInsertTextItem(GetCount(), itemTextId, true);
}

size_t Combo::InsertTextItem(size_t iIndex, const std::string& itemText)
{
    return PrivateInsertTextItem(iIndex, itemText, false);
}

size_t Combo::InsertTextIdItem(size_t iIndex, const std::string& itemTextId)
{
    return PrivateInsertTextItem(iIndex, itemTextId, true);
}

size_t Combo::PrivateInsertTextItem(size_t iIndex, const std::string& itemText, bool bTextId)
{
    ASSERT(iIndex <= GetCount());
    if (iIndex > GetCount()) {
        return Box::InvalidIndex;
    }
    size_t newIndex = Box::InvalidIndex;
    if (iIndex == GetCount()) {
        //Insert a new node at the end
        TreeNode* pNewNode = CreateTreeNode(itemText, bTextId);
        m_treeView.GetRootNode()->AddChildNode(pNewNode);
        newIndex = m_treeView.GetItemIndex(pNewNode);
    }
    else {
        //Insert a new node at the specified position
        Control* pControl = m_treeView.GetItemAt(iIndex);
        if (pControl != nullptr) {
            TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
            ASSERT(pTreeNode != nullptr);
            if (pTreeNode != nullptr) {
                TreeNode* pParentNode = pTreeNode->GetParentNode();
                ASSERT(pParentNode != nullptr);
                if (pParentNode != nullptr) {
                    size_t iChildIndex = pParentNode->GetChildNodeIndex(pTreeNode);
                    TreeNode* pNewNode = CreateTreeNode(itemText, bTextId);
                    pParentNode->AddChildNodeAt(pNewNode, iChildIndex);
                    newIndex = m_treeView.GetItemIndex(pNewNode);
                }
            }
        }
    }
    ASSERT(newIndex != Box::InvalidIndex);
    return newIndex;
}

bool Combo::DeleteItem(size_t iIndex)
{
    bool bRemoved = false;
    Control* pControl = m_treeView.GetItemAt(iIndex);
    if (pControl != nullptr) {
        TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
        ASSERT(pTreeNode != nullptr);
        if (pTreeNode != nullptr) {
            TreeNode* pParentNode = pTreeNode->GetParentNode();
            ASSERT(pParentNode != nullptr);
            if (pParentNode != nullptr) {
                bRemoved = pParentNode->RemoveChildNode(pTreeNode);
            }
        }
    }
    if (bRemoved) {
        OnSelectedItemChanged();
    }
    return bRemoved;
}

void Combo::DeleteAllItems()
{
    m_iCurSel = Box::InvalidIndex;
    m_treeView.GetRootNode()->RemoveAllChildNodes();
    OnSelectedItemChanged();
}

size_t Combo::SelectTextItem(const std::string& itemText, bool bTriggerEvent)
{
    size_t nSelIndex = Box::InvalidIndex;
    size_t itemCount = m_treeView.GetItemCount();
    for (size_t nIndex = 0; nIndex < itemCount; ++nIndex) {
        Control* pControl = m_treeView.GetItemAt(nIndex);
        if (pControl != nullptr) {
            TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
            ASSERT(pTreeNode != nullptr);
            if (pTreeNode != nullptr) {
                if (pTreeNode->GetText() == itemText) {
                    nSelIndex = nIndex;
                    break;
                }
            }
        }
    }
    m_treeView.SelectItem(nSelIndex, false, bTriggerEvent);
    if (!bTriggerEvent) {
        OnSelectedItemChanged();
    }
    return nSelIndex;
}

TreeNode* Combo::CreateTreeNode(const std::string& itemText, bool bTextId)
{
    TreeNode* pNewNode = new TreeNode(GetWindow());
    if (!m_treeNodeClass.empty()) {
        SetAttributeList(pNewNode, m_treeNodeClass.c_str());
    }
    if (bTextId) {
        pNewNode->SetTextId(itemText);
    }
    else {
        pNewNode->SetText(itemText);
    }    
    return pNewNode;
}

std::string Combo::GetText() const
{
    if (m_pEditControl != nullptr) {
        return m_pEditControl->GetText();
    }
    return std::string();
}

void Combo::SetText(const std::string& text)
{
    if (m_pEditControl != nullptr) {
        m_pEditControl->SetText(text);
    }
}

bool Combo::OnSelectItem(const EventArgs& /*args*/)
{
    size_t iOldSel = m_iCurSel;
    m_iCurSel = m_treeView.GetCurSel();
    OnSelectedItemChanged();
    if (m_iCurSel != iOldSel) {
        SendEvent(kEventSelect, m_iCurSel, iOldSel);
        Invalidate();
    }
    if (Box::IsValidItemIndex(m_iCurSel) && (m_pWindow != nullptr) && !m_pWindow->IsClosingWnd()) {
        const Control* pControl = m_treeView.GetItemAt(m_iCurSel);
        if (pControl != nullptr) {
            //If selection is triggered by the mouse, close the drop-down list:
            //1. The clicked control in the drop-down window is not necessarily the item control itself (for example, clicking a child control inside an item);
            //2. Selection may already be triggered on mouse down, while the left button is still pressed.
            //Selection triggered by the keyboard does not close the drop-down list; wait for the user to press Enter before closing.
            const Control* pEventClick = m_pWindow->GetEventClick();
            const bool bMouseSelect = (pEventClick != nullptr) || Keyboard::IsKeyDown(kVK_LBUTTON);
            if (bMouseSelect) {
                m_pWindow->CloseComboWnd(false, false);
            }
        }
    }
    return true;
}

void Combo::OnComboWndClosed(bool bCanceled, bool needUpdateSelItem, const std::string& oldEditText)
{
    if (bCanceled) {
        size_t iOldSel = m_iCurSel;
        m_iCurSel = m_treeView.GetCurSel();
        if (m_iCurSel != iOldSel) {
            SendEvent(kEventSelect, m_iCurSel, iOldSel);
            Invalidate();
        }
        SetText(oldEditText);
    }
    if (needUpdateSelItem) {
        OnSelectedItemChanged();
    }
    //WPARAM: non-zero means cancel close; 0 means normal close
    SendEvent(kEventWindowClose, bCanceled ? 1 : 0);
    Invalidate();
}

bool Combo::OnButtonDown(const EventArgs& /*args*/)
{
    m_bDropListShown = (m_pWindow != nullptr) ? true : false;
    if (m_pWindow != nullptr) {
        //If the drop-down box is visible, clicking again closes it
        HideComboList();
    }
    return true;
}

bool Combo::OnButtonClicked(const EventArgs& /*args*/)
{
    //If the list is showing when the mouse is pressed, do not show the drop-down list after the click
    if (!m_bDropListShown) {        
        ShowComboList();
    }
    if (m_comboType == kCombo_DropDown) {
        if (m_pEditControl != nullptr) {
            m_pEditControl->SetFocus();
        }
    }
    return true;
}

bool Combo::OnEditButtonDown(const EventArgs& /*args*/)
{
    if (m_comboType == kCombo_DropList) {
        m_bDropListShown = (m_pWindow != nullptr) ? true : false;
    }
    return true;
}

bool Combo::OnEditButtonUp(const EventArgs& /*args*/)
{
    if (m_comboType == kCombo_DropList) {
        if (m_bDropListShown) {
            //If the list is showing when the mouse is pressed, do not show the drop-down list after the click
            return true;
        }
        //Show the drop-down list
        ShowComboList();
    }
    return true;
}

bool Combo::OnEditKeyDown(const EventArgs& args)
{
    const VirtualKeyCode vkCode = (VirtualKeyCode)args.vkCode;
    const bool bListShown = (m_pWindow != nullptr) && !m_pWindow->IsClosingWnd();
    const bool bAltDownOpen = (vkCode == kVK_DOWN) && IsKeyDown(args, ModifierKey::kAlt);

    //When opening the drop-down list with an arrow key: if nothing is selected, position at the first/last item
    auto selectOnOpen = [this](bool bSelectLast) {
        if (Box::IsValidItemIndex(m_treeView.GetCurSel())) {
            return;
        }
        const size_t itemCount = GetCount();
        if (itemCount == 0) {
            return;
        }
        m_treeView.SelectItem(bSelectLast ? (itemCount - 1) : 0, false, true);
        };

    if (vkCode == kVK_ESCAPE) {
        //Press ESC to cancel
        if (bListShown) {
            m_pWindow->CloseComboWnd(true, false);
            return false;
        }
        return true;
    }

    if (m_comboType == kCombo_DropList) {
        //Non-editable mode: Alt+Down and F4 toggle between opening and closing the drop-down list
        if ((vkCode == kVK_F4) || bAltDownOpen) {
            if (bListShown) {
                m_pWindow->CloseComboWnd(false, false);
            }
            else {
                ShowComboList();
            }
            return false;
        }
        //Non-editable mode: Up/Down open the drop-down list and select; Enter/Space opens or confirms
        if ((vkCode == kVK_UP) || (vkCode == kVK_DOWN) ||
            (vkCode == kVK_RETURN) || (vkCode == kVK_SPACE)) {
            if (!bListShown) {
                if (vkCode == kVK_UP) {
                    selectOnOpen(true);
                }
                else if (vkCode == kVK_DOWN) {
                    selectOnOpen(false);
                }
                ShowComboList();
            }
            else if ((vkCode == kVK_RETURN) || (vkCode == kVK_SPACE)) {
                m_pWindow->CloseComboWnd(false, false);
            }
            return false;
        }
        return true;
    }

    //Editable mode (kCombo_DropDown): Alt+Down and F4 toggle between opening and closing the drop-down list
    if ((vkCode == kVK_F4) || bAltDownOpen) {
        if (bListShown) {
            m_pWindow->CloseComboWnd(false, false);
        }
        else {
            ShowComboList();
        }
        return false;
    }

    //Editable mode (kCombo_DropDown)
    if (vkCode == kVK_DOWN) {
        if (!bListShown) {
            //When opening the drop-down list with the Down arrow, the selected item is positioned at the first item
            selectOnOpen(false);
            ShowComboList();
        }
        else {
            //When pressing Down: if already visible, change the selection
            const size_t itemCount = GetCount();
            const size_t nCurSel = m_treeView.GetCurSel();
            if (!Box::IsValidItemIndex(nCurSel)) {
                //If nothing is selected, start selecting the first item
                if (itemCount > 0) {
                    m_treeView.SelectItem(0, false, true);
                    m_treeView.EnsureVisible(0);
                }
            }
            else {
                if ((itemCount > 0) && (nCurSel < itemCount)) {
                    if (nCurSel == (itemCount - 1)) {
                        //If already the last item, cancel selection
                        m_treeView.SelectItem(Box::InvalidIndex, false, true);
                    }
                    else {
                        //If not the last item, select the next item
                        m_treeView.SelectItem(nCurSel + 1, false, true);
                        m_treeView.EnsureVisible(nCurSel + 1);
                    }
                }
            }
        }
        return false;
    }
    else if (vkCode == kVK_UP) {
        //Press the Up arrow
        if (!bListShown) {
            //Open the drop-down list and position at the last item
            selectOnOpen(true);
            ShowComboList();
        }
        else {
            const size_t itemCount = GetCount();
            const size_t nCurSel = m_treeView.GetCurSel();
            if (Box::IsValidItemIndex(nCurSel)) {
                if (nCurSel == 0) {
                    //Already the first item; cancel selection
                    m_treeView.SelectItem(Box::InvalidIndex, false, true);
                }
                else {
                    //Not the first item; select the previous item
                    m_treeView.SelectItem(nCurSel - 1, false, true);
                    m_treeView.EnsureVisible(nCurSel - 1);
                }
            }
            else {
                //If nothing is selected, select the last item
                m_treeView.SelectItem(itemCount - 1, false, true);
                m_treeView.EnsureVisible(itemCount - 1);
            }
        }
        return false;
    }
    else if (vkCode == kVK_RETURN) {
        //Press Enter to close the window normally
        if (bListShown) {
            m_pWindow->CloseComboWnd(false, false);
            return false;
        }
        return true;
    }
    return true;
}

bool Combo::ProcessDropListKeyDown(VirtualKeyCode vkCode)
{
    EventArgs args;
    args.eventType = kEventKeyDown;
    args.wParam = vkCode;
    args.vkCode = vkCode;
    return OnEditKeyDown(args);
}

bool Combo::OnEditSetFocus(const EventArgs& /*args*/)
{
    //Use the RichEdit control's focus state as the Combo's focus state
    SendEvent(kEventSetFocus);
    return true;
}

bool Combo::OnEditKillFocus(const EventArgs& /*args*/)
{
    if (m_pWindow != nullptr) {
        if (m_pWindow->IsWindowFocused()) {
            return true;
        }
    }
    HideComboListOnFocusLost();
    Invalidate();
    //Use the RichEdit control's focus state as the Combo's focus state
    SendEvent(kEventKillFocus);
    return true;
}

bool Combo::OnWindowKillFocus(const EventArgs& /*args*/)
{
    if (m_pWindow != nullptr) {
        if (m_pWindow->IsWindowFocused()) {
            return true;
        }
    }
    HideComboListOnFocusLost();
    return true;
}

bool Combo::OnWindowMove(const EventArgs& /*args*/)
{
    UpdateComboList();
    return true;
}

void Combo::OnSelectedItemChanged()
{
    if (m_pEditControl != nullptr) {
        size_t nSelIndex = GetCurSel();
        if (Box::IsValidItemIndex(nSelIndex)) {
            m_pEditControl->SetTextNoEvent(GetItemText(nSelIndex));
        }
        else {
            m_pEditControl->SetTextNoEvent(std::string());
        }
    }
}

void Combo::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    //Language changed
    ComboType comboType = GetComboType();
    if (comboType == ComboType::kCombo_DropList) {
        //When not editable, overwrite the edit box directly
        OnSelectedItemChanged();
    }
    else {
        //When editable, also overwrite the edit box directly (consider changing if a better strategy becomes available later)
        if (m_pEditControl != nullptr) {
            size_t nSelIndex = GetCurSel();
            if (Box::IsValidItemIndex(nSelIndex)) {
                m_pEditControl->SetTextNoEvent(GetItemText(nSelIndex));
            }
        }
    }
}

bool Combo::OnEditTextChanged(const ui::EventArgs& /*args*/)
{
    if ((m_pWindow != nullptr) && !m_pWindow->IsClosingWnd()) {
        std::string editText = GetText();
        //Convert to lowercase so comparison is case-insensitive
        editText = StringUtil::MakeLowerString(editText);
        size_t itemCount = m_treeView.GetItemCount();
        for (size_t iIndex = 0; iIndex < itemCount; ++iIndex) {
            Control* pControl = m_treeView.GetItemAt(iIndex);
            if (pControl != nullptr) {
                TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pControl);
                ASSERT(pTreeNode != nullptr);
                if (pTreeNode != nullptr) {
                    pTreeNode->SetExpand(true, false);
                    std::string nodeText = StringUtil::MakeLowerString(pTreeNode->GetText());
                    if (nodeText.find(editText) != std::string::npos) {
                        m_treeView.EnsureVisible(iIndex, ListBoxVerVisible::kVisibleAtCenter);
                        break;
                    }
                }
            }
        }
    }
    return true;
}

void Combo::ShowComboList()
{
    //Show the drop-down list
    if ((m_pWindow == nullptr) || m_pWindow->IsClosingWnd()) {
        m_pWindow = new CComboWnd();
        if (m_comboType == kCombo_DropList) {
            m_pWindow->InitComboWnd(this, true);
        }
        else {
            m_pWindow->InitComboWnd(this, false);
        }        
    }
}

void Combo::HideComboList()
{
    if(m_pWindow != nullptr) {
        m_pWindow->CloseComboWnd(false, false);
    }
}

void Combo::HideComboListOnFocusLost()
{
    if (m_pWindow == nullptr) {
        return;
    }
    if (m_nFocusLostTimerId != 0) {
        GlobalManager::Instance().Timer().RemoveTimer(m_nFocusLostTimerId);
        m_nFocusLostTimerId = 0;
    }
    Window* pComboWnd = m_pWindow;
    m_nFocusLostTimerId = GlobalManager::Instance().Timer().AddTimer(
        GetWeakFlag(),
        [this, pComboWnd]() {
            m_nFocusLostTimerId = 0;
            if ((m_pWindow == nullptr) || (m_pWindow != pComboWnd)) {
                //The drop-down window has been closed or replaced by a new drop-down window
                return;
            }
            Window* pOwnerWindow = GetWindow();
            if ((pOwnerWindow != nullptr) && !pOwnerWindow->IsWindowFocused()) {
                //The host window is no longer the active window (for example, switched to another window or application): close the drop-down list
                //to avoid the drop-down list lingering after the application loses activation
                HideComboList();
                return;
            }
            if (m_pWindow->IsWindowFocused() || m_pWindow->IsWindowForeground()) {
                //Focus is in the drop-down window; it handles closing itself
                return;
            }
            if ((m_pEditControl != nullptr) && m_pEditControl->IsFocused()) {
                //Focus is still in this control's edit box; keep the drop-down list expanded
                return;
            }
            if (IsFocused()) {
                //Focus is still in this control
                return;
            }
            HideComboList();
        },
        kFocusLostCheckDelayMs, 1);
    if (m_nFocusLostTimerId == 0) {
        //Timer creation failed: close directly
        HideComboList();
    }
}

void Combo::UpdateComboList()
{
    if (m_pWindow != nullptr) {
        m_pWindow->UpdateComboWnd();
    }
}

void Combo::UpdateComboWndPos()
{
    if (m_pWindow != nullptr) {
        m_pWindow->UpdateComboWnd();
    }
}

Window* Combo::GetComboWnd() const
{
    return m_pWindow;
}

void Combo::AttachMouseEvents(Control* pControl)
{
    if (pControl == nullptr) {
        return;
    }
    auto SetRichEditFocus = [this]() {
        if ((m_pEditControl != nullptr) && m_pEditControl->IsVisible()) {
            if (!m_pEditControl->IsFocused()) {
                m_pEditControl->SetFocus();
            }
        }
        };
    pControl->AttachButtonDown([SetRichEditFocus](const EventArgs&) {
        SetRichEditFocus();
        return true;
        });
    pControl->AttachRButtonDown([SetRichEditFocus](const EventArgs&) {
        SetRichEditFocus();
        return true;
        });
}

void Combo::SetFocus()
{
    //Set focus on the Edit control
    if (IsNoFocus()) {
        if ((m_pEditControl != nullptr) && m_pEditControl->IsVisible()) {
            if (!m_pEditControl->IsFocused()) {
                m_pEditControl->SetFocus();
            }
        }
    }
    else {
        BaseClass::SetFocus();
    }
}

} // namespace ui
