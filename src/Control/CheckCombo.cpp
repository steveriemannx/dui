#include "dui/Control/CheckCombo.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Box/VBox.h"
#include "dui/Box/ListBox.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Core/WindowAnchorFollower.h"
#include "dui/Core/VideoDriverUtil.h"

namespace ui
{
class CCheckComboWnd : public Window
{
    typedef Window BaseClass;
public:
    /** Creates and shows the dropdown window
    */
    void InitComboWnd(CheckCombo* pOwner);

    /** Updates the dropdown window's position and size
    */
    void UpdateComboWnd();

    /** Closes the dropdown window
    */
    void CloseComboWnd();

    /** Closes the dropdown window when the host control is destroyed (without calling back into the host, avoiding access to a destroying object)
    */
    void CloseComboWndOnOwnerDestroy();

    //Overrides of base class virtual functions
    virtual void PreInitWindow() override;
    virtual void OnInitWindow() override;
    virtual void OnCloseWindow() override;
    virtual void OnFinalMessage() override;
    virtual void OnWindowShadowTypeChanged() override;

    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Calculates the display rectangle of the dropdown
    */
    UiRect GetComboWndRect() const;

    /** Sets the current item for keyboard navigation (updates highlight state and ensures the item is visible)
    */
    void SetKeyIndex(size_t nIndex);

    /** Toggles the check state of the current keyboard navigation item
    */
    void ToggleKeyIndexItem();

    /** Clears the highlight of the current keyboard navigation item
    */
    void ResetKeyIndex();

    /** Registers the host window's mouse-down message (closes the dropdown when clicking outside it)
    */
    void RegisterOwnerWindowMouseEvents();

    /** Unregisters the host window's mouse-down message
    */
    void UnregisterOwnerWindowMouseEvents();

    /** Handler for mouse down on the host window
    */
    bool OnOwnerWindowMouseDown(const EventArgs& args);

private:
    //Associated host control (weak reference; becomes invalid automatically after host destruction)
    ControlPtrT<CheckCombo> m_pOwner;
    //Whether it has been closed
    bool m_bIsClosed = false;
    //Index of the current keyboard navigation item (Box::InvalidIndex means not located)
    size_t m_nKeyIndex = Box::InvalidIndex;

    //Callback ID for the host window's mouse-down message
    EventCallbackID m_ownerMouseDownID = 0;

    //Follows host control position changes (host window moves, containing scroll container scrolls)
    WindowAnchorFollower m_anchorFollower;
};

void CCheckComboWnd::InitComboWnd(CheckCombo* pOwner)
{
    ASSERT(pOwner != nullptr);
    if (pOwner == nullptr) {
        return;
    }
    m_pOwner = pOwner;
    m_bIsClosed = false;

    //Sets the dropdown's display position and size to avoid a black screen when showing the popup
    UiRect rcWnd = GetComboWndRect();
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    createWndParam.m_nX = rcWnd.left;
    createWndParam.m_nY = rcWnd.top;
    createWndParam.m_nWidth = rcWnd.Width();
    createWndParam.m_nHeight = rcWnd.Height();
    CreateWnd(pOwner->GetWindow(), createWndParam);
    RegisterOwnerWindowMouseEvents();
    UpdateComboWnd();

    ShowWindow(ui::kSW_SHOW_NORMAL);
    KeepParentActive();

    //Initialises the current keyboard navigation item
    if (pOwner->GetListBox()->GetItemCount() > 0) {
        SetKeyIndex(0);
    }

    //Follows the host control: when the window moves or the scroll container scrolls, the dropdown window updates its position
    m_anchorFollower.Start(
        [this]() -> UiRect {
            CheckCombo* pOwner = m_pOwner.get();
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

    //Fires an event
    pOwner->SendEvent(kEventWindowCreate);
}

UiRect CCheckComboWnd::GetComboWndRect() const
{
    CheckCombo* pOwner = m_pOwner.get();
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
    rc.top = rc.bottom + Dpi().GetScaleInt(1);  // Use parent window left/bottom positions as popup start point
    rc.bottom = rc.top + szDrop.cy;             // Calculate popup height
    if (szDrop.cx > 0) {
        rc.right = rc.left + szDrop.cx;         // Calculate popup width
    }

    //If all children in the sub-container are stretch type, there is no need to estimate size (which would report an error and cannot be estimated); instead display using the dropdown's configured size
    bool bCanEstimateSize = true;
    if (pOwner->GetListBox()->GetFixedHeight().IsStretch() && pOwner->GetListBox()->GetFixedWidth().IsStretch()) {
        size_t nItemCount = pOwner->GetListBox()->GetItemCount();
        if (nItemCount > 0) {
            bCanEstimateSize = false;
            for (size_t nItemIndex = 0; nItemIndex < nItemCount; nItemIndex++) {
                Control* pControl = pOwner->GetListBox()->GetItemAt(nItemIndex);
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
    if (bCanEstimateSize && (pOwner->GetListBox()->GetItemCount() > 0)) {
        UiSize szAvailable(rc.Width(), rc.Height());
        UiFixedInt oldFixedHeight = pOwner->GetListBox()->GetFixedHeight();
        pOwner->GetListBox()->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
        UiEstSize estSize = pOwner->GetListBox()->EstimateSize(szAvailable);
        pOwner->GetListBox()->SetFixedHeight(oldFixedHeight, false, false);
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
    if (rc.bottom > rcWork.bottom || pOwner->IsPopupTop()) {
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
    //Clamp to the monitor work area to avoid the dropdown overflowing at screen edges
    if (rc.right > rcWork.right) {
        rc.Offset(-(rc.right - rcWork.right), 0);
    }
    if (rc.left < rcWork.left) {
        rc.Offset(rcWork.left - rc.left, 0);
    }
    return rc;
}

void CCheckComboWnd::SetKeyIndex(size_t nIndex)
{
    CheckCombo* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return;
    }
    ScrollBox* pListBox = pOwner->GetListBox();
    if (pListBox == nullptr) {
        return;
    }
    ListBox* pDropListBox = dynamic_cast<ListBox*>(pListBox);
    if (m_nKeyIndex != nIndex) {
        if (Box::IsValidItemIndex(m_nKeyIndex)) {
            Control* pOldItem = pListBox->GetItemAt(m_nKeyIndex);
            if (pOldItem != nullptr) {
                pOldItem->SetState(kControlStateNormal);
            }
        }
        m_nKeyIndex = nIndex;
        Control* pNewItem = pListBox->GetItemAt(m_nKeyIndex);
        if (pNewItem != nullptr) {
            pNewItem->SetState(kControlStateHovered);
        }
    }
    if (Box::IsValidItemIndex(m_nKeyIndex) && (pDropListBox != nullptr)) {
        pDropListBox->EnsureVisible(m_nKeyIndex);
    }
}

void CCheckComboWnd::ToggleKeyIndexItem()
{
    CheckCombo* pOwner = m_pOwner.get();
    if ((pOwner == nullptr) || !Box::IsValidItemIndex(m_nKeyIndex)) {
        return;
    }
    ScrollBox* pListBox = pOwner->GetListBox();
    if (pListBox == nullptr) {
        return;
    }
    Control* pItem = pListBox->GetItemAt(m_nKeyIndex);
    if (pItem == nullptr) {
        return;
    }
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(pItem);
    if (pCheckBox != nullptr) {
        pCheckBox->Selected(!pCheckBox->IsSelected(), true);
        return;
    }
    CheckBoxBox* pCheckBoxBox = dynamic_cast<CheckBoxBox*>(pItem);
    if (pCheckBoxBox != nullptr) {
        pCheckBoxBox->Selected(!pCheckBoxBox->IsSelected(), true);
    }
}

void CCheckComboWnd::ResetKeyIndex()
{
    CheckCombo* pOwner = m_pOwner.get();
    if ((pOwner != nullptr) && Box::IsValidItemIndex(m_nKeyIndex)) {
        ScrollBox* pListBox = pOwner->GetListBox();
        if (pListBox != nullptr) {
            Control* pItem = pListBox->GetItemAt(m_nKeyIndex);
            if (pItem != nullptr) {
                pItem->SetState(kControlStateNormal);
            }
        }
    }
    m_nKeyIndex = Box::InvalidIndex;
}

void CCheckComboWnd::UpdateComboWnd()
{
    UiRect rc = GetComboWndRect();
    if (rc.IsEmpty()) {
        return;
    }
    //Under Wayland, when the popup window is resized, it is internally recreated by hiding and showing it again
    SetPopupWindowPos(rc, kSW_SHOW_NORMAL);
}

void CCheckComboWnd::CloseComboWnd()
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    ResetKeyIndex();
    Box* pRootBox = GetRoot();
    CheckCombo* pOwner = m_pOwner.get();
    if ((pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        pOwner->GetListBox()->SetWindow(nullptr);
        pOwner->GetListBox()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //Switch the foreground window to the parent window first, avoiding switching to other windows after this foreground window closes
    if ((pOwner != nullptr) && (pOwner->GetWindow() != nullptr)) {
        if (IsWindowForeground()) {
            pOwner->GetWindow()->SetWindowForeground();
        }
    }
    CloseWnd();
}

void CCheckComboWnd::CloseComboWndOnOwnerDestroy()
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    ResetKeyIndex();
    Box* pRootBox = GetRoot();
    CheckCombo* pOwner = m_pOwner.get();
    if (pRootBox != nullptr) {
        if (pOwner != nullptr) {
            pOwner->GetListBox()->SetWindow(nullptr);
            pOwner->GetListBox()->SetParent(nullptr);
        }
        pRootBox->RemoveAllItems();
    }
    //The host is being destroyed; do not access the host afterwards
    m_pOwner.reset();
    CloseWnd();
}

void CCheckComboWnd::OnFinalMessage()
{
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    CheckCombo* pOwner = m_pOwner.get();
    if (pOwner != nullptr) {
        if (pOwner->GetListBox()->GetWindow() == this) {
            pOwner->GetListBox()->SetWindow(nullptr);
            pOwner->GetListBox()->SetParent(nullptr);
        }
        if (pOwner->m_pCheckComboWnd == this) {
            pOwner->m_pCheckComboWnd = nullptr;
            pOwner->SetState(kControlStateNormal);
            pOwner->Invalidate();
        }
    }    
    BaseClass::OnFinalMessage();
}

void CCheckComboWnd::OnWindowShadowTypeChanged()
{
    if (IsWindow() && (GetRoot() != nullptr)) {
        UpdateComboWnd();
    }
}

void CCheckComboWnd::PreInitWindow()
{
    BaseClass::PreInitWindow();
    //Dropdown popups uniformly force the CPU rendering backend to avoid being affected by the global backend setting
    SetRenderBackendType(RenderBackendType::kRaster_BackendType, 0, false);
}

void CCheckComboWnd::OnInitWindow()
{
    BaseClass::OnInitWindow();
    CheckCombo* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return;
    }
    SetResourcePath(pOwner->GetWindow()->GetResourcePath());
    SetShadowType(pOwner->GetComboWndShadowType());
    //Border consistent with menus: the 1px rounded border is drawn by the window shadow, and the dropdown list no longer draws its own border
    SetShadowBorderSize(1);
    SetShadowBorderColor("border_window");

    Box* pRoot = new Box(this);
    pRoot->AddBorrowedItem(pOwner->GetListBox());
    AttachBox(AttachShadow(pRoot));

    //Update window position
    UpdateComboWnd();
}

void CCheckComboWnd::OnCloseWindow()
{
    m_anchorFollower.Stop();
    Box* pRootBox = GetRoot();
    CheckCombo* pOwner = m_pOwner.get();
    if ((pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        pOwner->GetListBox()->SetWindow(nullptr);
        pOwner->GetListBox()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //The host control may have been destroyed before the dropdown finishes closing; null-check it
    if ((pOwner != nullptr) && (pOwner->GetWindow() != nullptr) && pOwner->GetWindow()->IsWindow()) {
        pOwner->SetPos(pOwner->GetPos());
        if (IsWindowForeground() || IsWindowFocused()) {
            pOwner->SetFocus();
        }
    }
    BaseClass::OnCloseWindow();
}

LRESULT CCheckComboWnd::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
    if ((vkCode == kVK_ESCAPE) || (vkCode == kVK_RETURN)) {
        //Esc cancels; Enter closes normally
        CloseComboWnd();
        return lResult;
    }
    CheckCombo* pOwner = m_pOwner.get();
    if ((pOwner == nullptr) || (pOwner->GetListBox() == nullptr)) {
        return lResult;
    }
    const size_t itemCount = pOwner->GetListBox()->GetItemCount();
    if (itemCount == 0) {
        return lResult;
    }
    if ((vkCode == kVK_DOWN) || (vkCode == kVK_UP)) {
        //Up/Down arrows: switch the current keyboard navigation item
        size_t nIndex = m_nKeyIndex;
        if (!Box::IsValidItemIndex(nIndex) || (nIndex >= itemCount)) {
            nIndex = (vkCode == kVK_DOWN) ? 0 : (itemCount - 1);
        }
        else if (vkCode == kVK_DOWN) {
            if (nIndex + 1 < itemCount) {
                ++nIndex;
            }
        }
        else {
            if (nIndex > 0) {
                --nIndex;
            }
        }
        SetKeyIndex(nIndex);
    }
    else if (vkCode == kVK_SPACE) {
        //Space key: toggle the current item's check state
        ToggleKeyIndexItem();
    }
    return lResult;
}

LRESULT CCheckComboWnd::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(pSetFocusWindow, nativeMsg, bHandled);
    //Focus lost: close the window normally
    if (pSetFocusWindow != this) {
        CloseComboWnd();
    }
    return lResult;
}

void CCheckComboWnd::RegisterOwnerWindowMouseEvents()
{
#if defined (DUI_BUILD_FOR_LINUX_LIKE)
    //Under Wayland, popup windows do not receive keyboard focus (Esc can still close the dropdown list),
    //and clicking other controls or blank areas in the host window does not generate a window focus-loss event, so the dropdown cannot close automatically;
    //therefore the host window's mouse-down message is monitored here to actively close the dropdown when clicking outside it
    WindowBase* pOwnerWindow = GetParentWindow();
    if ((pOwnerWindow == nullptr) || (pOwnerWindow->NativeWnd() == nullptr) || !VideoDriverUtil::IsWayland()) {
        return;
    }
    m_ownerMouseDownID = reinterpret_cast<EventCallbackID>(this);
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    const EventCallback callback = [this, windowFlag](const EventArgs& args) {
        if (!windowFlag.expired()) {
            OnOwnerWindowMouseDown(args);
        }
        return true;
        };
    pOwnerWindow->AttachWindowLButtonDownMsg(callback, m_ownerMouseDownID);
    pOwnerWindow->AttachWindowRButtonDownMsg(callback, m_ownerMouseDownID);
    pOwnerWindow->AttachWindowMButtonDownMsg(callback, m_ownerMouseDownID);
#endif
}

void CCheckComboWnd::UnregisterOwnerWindowMouseEvents()
{
    if (m_ownerMouseDownID == 0) {
        return;
    }
    WindowBase* pOwnerWindow = GetParentWindow();
    if (pOwnerWindow != nullptr) {
        pOwnerWindow->DetachWindowEventCallbackByID(m_ownerMouseDownID);
    }
    m_ownerMouseDownID = 0;
}

bool CCheckComboWnd::OnOwnerWindowMouseDown(const EventArgs& args)
{
    if (!m_bIsClosed && IsWindow()) {
        //Clicks inside the dropdown window are not sent to the host window; mouse messages in the dropdown's shadow area pass through,
        //so they are forwarded to the host window; therefore the click position must be checked against the dropdown window
        UiPoint ptMouse = args.ptMouse;
        WindowBase* pOwnerWindow = GetParentWindow();
        if (pOwnerWindow != nullptr) {
            pOwnerWindow->ClientToScreen(ptMouse);
        }
        UiRect rcWindow;
        GetWindowRect(rcWindow);
        if (!rcWindow.ContainsPt(ptMouse)) {
            CloseComboWnd();
        }
    }
    return true;
}

////////////////////////////////////////////////////////

#define CHECK_COMBO_DEFAULT_HEIGHT 20 

CheckCombo::CheckCombo(Window* pWindow) :
    Box(pWindow),
    m_pCheckComboWnd(nullptr),
    m_szDropBox(0, 0),
    m_bPopupTop(false),
    m_iOrgHeight(CHECK_COMBO_DEFAULT_HEIGHT),
    m_nShadowType(ShadowType::kShadowSmallRound)
{
    //Participates in TAB focus traversal by default (can be disabled via the tab_stop attribute) and shows a focus rectangle
    SetTabStop(true);
    SetShowFocusedRect(true);
    SetDropBoxSize({0, 150}, true);
    SetMaxHeight(m_iOrgHeight * 3, true);
    SetMinHeight(m_iOrgHeight, true);

    // ListBox's legacy constructor takes ownership of the raw Layout*; wrap both allocations in make_unique.
    m_pDropList = std::make_unique<ui::ListBox>(pWindow, std::make_unique<ui::VLayout>().release());
    m_pDropList->EnableScrollBar();
    
    m_pList = std::make_unique<ui::ListBox>(pWindow, std::make_unique<ui::VTileLayout>().release());
    m_pList->SetNoFocus();//The inner list does not take focus; focus is managed by CheckCombo itself
    m_pList->SetMouseEnabled(false); //The inner list does not respond to mouse messages
    m_pList->SetMouseChildEnabled(false);//The inner list's child controls also do not respond to mouse messages
    m_pList->EnableScrollBar();

    Box::AddBorrowedItem(m_pList.get());

    //Hint text control: shown when no item is selected, telling the user how to operate
    //Uses stretched width/height to cover the whole content area of the control and does not participate in layout size calculation
    m_pPrompt = std::make_unique<ui::Label>(pWindow);
    m_pPrompt->SetFixedWidth(ui::UiFixedInt::MakeStretch(), false, false);
    m_pPrompt->SetFixedHeight(ui::UiFixedInt::MakeStretch(), false, false);
    m_pPrompt->SetMouseEnabled(false);
    m_pPrompt->SetKeyboardEnabled(false);
    m_pPrompt->SetVisible(false);
    m_pPrompt->SetAttribute("text_color", "text_richedit_prompt");
    m_pPrompt->SetAttribute("text_padding", "4,0,0,0");
    Box::AddBorrowedItem(m_pPrompt.get());
}

CheckCombo::~CheckCombo()
{
    //When the host is destroyed, close the dropdown window first so it does not keep holding the list container about to be destroyed
    if (m_pCheckComboWnd != nullptr) {
        m_pCheckComboWnd->CloseComboWndOnOwnerDestroy();
        m_pCheckComboWnd = nullptr;
    }
    Box::RemoveItem(m_pList.get());
    if (m_pPrompt != nullptr) {
        Box::RemoveItem(m_pPrompt.get());
    }
    m_pList.reset();
    m_pPrompt.reset();
    m_pDropList.reset();
}

std::string CheckCombo::GetType() const { return DUI_CTR_CHECK_COMBO; }

uint32_t CheckCombo::GetControlFlags() const
{
    //Supports TAB focus switching (the Box base class does not support it by default)
    return (IsEnabled() && IsKeyboardEnabled() && IsAllowTabStop()) ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

bool CheckCombo::OnKeyDown(const EventArgs& msg)
{
    if (!IsEnabled()) {
        return false;
    }
    const VirtualKeyCode vkCode = (VirtualKeyCode)msg.vkCode;
    if (m_pCheckComboWnd != nullptr) {
        //When the dropdown list is shown, key presses are handled by the dropdown window
        if (vkCode == kVK_ESCAPE) {
            m_pCheckComboWnd->CloseComboWnd();
            return true;
        }
        return false;
    }
    if ((vkCode == kVK_DOWN) || (vkCode == kVK_UP) || (vkCode == kVK_RETURN) ||
        (vkCode == kVK_SPACE) || (vkCode == kVK_F4)) {
        //Up/Down, Enter, Space, or F4 opens the dropdown list
        Activate(nullptr);
        return true;
    }
    return false;
}

void CheckCombo::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "dropbox") {
        SetDropBoxAttributeList(strValue);
    }
    else if (strName == "dropbox_item_class") {
        SetDropboxItemClass(strValue);
    }
    else if (strName == "selected_item_class") {
        SetSelectedItemClass(strValue);
    }
    else if (strName == "vscrollbar") {
    }
    else if ((strName == "dropbox_size") || (strName == "dropboxsize")) {
        UiSize szDropBoxSize;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szDropBoxSize);
        SetDropBoxSize(szDropBoxSize, true);
    }
    else if ((strName == "popup_top") || (strName == "popuptop")) {
        SetPopupTop(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "height") {
        BaseClass::SetAttribute(strName, strValue);
        if (strValue != "stretch" && strValue != "auto") {
            m_iOrgHeight = StringUtil::StringToInt32(strValue);
            ASSERT(m_iOrgHeight >= 0);
            SetMaxHeight(m_iOrgHeight * 3, true);
            SetMinHeight(m_iOrgHeight, true);
        }
    }
    else if (strName == "shadow_type") {
        //Sets the dropdown window's shadow type
        ShadowType nShadowType = ShadowType::kShadowDefault;
        if (Shadow::GetShadowType(strValue, nShadowType)) {
            SetComboWndShadowType(nShadowType);
        }
    }
    else if ((strName == "prompt_text") || (strName == "prompttext")) {
        SetPromptText(strValue);
    }
    else if ((strName == "prompt_text_id") || (strName == "prompt_textid") || (strName == "prompttextid")) {
        SetPromptTextId(strValue);
    }
    else if ((strName == "prompt_color") || (strName == "promptcolor")) {
        SetPromptTextColor(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

bool CheckCombo::AddItem(Control* pControl)
{
    ui::CheckBox* pCheckBox = dynamic_cast<ui::CheckBox*>(pControl);
    if (pCheckBox) {
        pCheckBox->AttachSelect(UiBind(&CheckCombo::OnSelectItem, this, std::placeholders::_1));
        pCheckBox->AttachUnSelect(UiBind(&CheckCombo::OnUnSelectItem, this, std::placeholders::_1));
    }
    else    {
        ui::CheckBoxBox* pCheckBoxBox = dynamic_cast<ui::CheckBoxBox*>(pControl);
        if (pCheckBoxBox) {
            pCheckBoxBox->AttachSelect(UiBind(&CheckCombo::OnSelectItem, this, std::placeholders::_1));
            pCheckBoxBox->AttachUnSelect(UiBind(&CheckCombo::OnUnSelectItem, this, std::placeholders::_1));
        }
        else {
            ASSERT(0);
            return false;
        }
    }
    return m_pDropList->AddItem(pControl);
}

bool CheckCombo::AddItemAt(Control* pControl, size_t iIndex)
{
    ui::CheckBox* pCheckBox = dynamic_cast<ui::CheckBox*>(pControl);
    if (pCheckBox) {
        pCheckBox->AttachSelect(UiBind(&CheckCombo::OnSelectItem, this, std::placeholders::_1));
        pCheckBox->AttachUnSelect(UiBind(&CheckCombo::OnUnSelectItem, this, std::placeholders::_1));
    }
    else {
        ui::CheckBoxBox* pCheckBoxBox = dynamic_cast<ui::CheckBoxBox*>(pControl);
        if (pCheckBoxBox) {
            pCheckBoxBox->AttachSelect(UiBind(&CheckCombo::OnSelectItem, this, std::placeholders::_1));
            pCheckBoxBox->AttachUnSelect(UiBind(&CheckCombo::OnUnSelectItem, this, std::placeholders::_1));
        }
        else {
            ASSERT(0);
            return false;
        }
    }
    return m_pDropList->AddItemAt(pControl, iIndex);
}

bool CheckCombo::RemoveItem(Control* pControl)
{
    return m_pDropList->RemoveItem(pControl);
}

bool CheckCombo::RemoveItemAt(size_t iIndex)
{
    return m_pDropList->RemoveItemAt(iIndex);
}

void CheckCombo::RemoveAllItems()
{
    m_pDropList->RemoveAllItems();
}

Control* CheckCombo::GetItemAt(size_t iIndex) const
{
    return m_pDropList->GetItemAt(iIndex);
}

size_t CheckCombo::GetItemIndex(Control* pControl) const
{
    return m_pDropList->GetItemIndex(pControl);
}

bool CheckCombo::SetItemIndex(Control* pControl, size_t iIndex)
{
    return m_pDropList->SetItemIndex(pControl, iIndex);
}

size_t CheckCombo::GetItemCount() const
{
    return m_pDropList->GetItemCount();
}

bool CheckCombo::AddTextItem(const std::string& itemText)
{
    if (itemText.empty()) {
        return false;
    }
    //Avoid duplicate names
    const size_t itemCount = GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        CheckBox* pCheckBox = dynamic_cast<CheckBox*>(GetItemAt(index));
        if (pCheckBox != nullptr) {
            if (itemText == pCheckBox->GetText()) {
                return false;
            }
        }
    }

    CheckBox* item = new CheckBox(GetWindow());
    SetAttributeList(item, m_dropboxItemClass.c_str());
    item->SetText(itemText);
    return AddItem(item);
}

bool CheckCombo::AddTextIdItem(const std::string& itemTextId)
{
    if (itemTextId.empty()) {
        return false;
    }
    //Avoid duplicate names
    const size_t itemCount = GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        CheckBox* pCheckBox = dynamic_cast<CheckBox*>(GetItemAt(index));
        if (pCheckBox != nullptr) {
            if (itemTextId == pCheckBox->GetTextId()) {
                return false;
            }
        }
    }

    CheckBox* item = new CheckBox(GetWindow());
    SetAttributeList(item, m_dropboxItemClass.c_str());
    item->SetTextId(itemTextId);
    return AddItem(item);
}

bool CheckCombo::SelectTextItem(const std::string& itemText, bool bSelect)
{
    if (itemText.empty()) {
        return false;
    }
    const size_t itemCount = GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        CheckBox* pCheckBox = dynamic_cast<CheckBox*>(GetItemAt(index));
        if (pCheckBox != nullptr) {
            if (itemText == pCheckBox->GetText()) {
                pCheckBox->Selected(bSelect, true);
                return true;
            }
        }
    }
    return false;
}

bool CheckCombo::SelectTextIdItem(const std::string& itemTextId, bool bSelect)
{
    if (itemTextId.empty()) {
        return false;
    }
    const size_t itemCount = GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        CheckBox* pCheckBox = dynamic_cast<CheckBox*>(GetItemAt(index));
        if (pCheckBox != nullptr) {
            if (itemTextId == pCheckBox->GetTextId()) {
                pCheckBox->Selected(bSelect, true);
                return true;
            }
        }
    }
    return false;
}

bool CheckCombo::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    if (!IsActivatable()) {
        return bRet;
    }
    if (m_pCheckComboWnd != nullptr) {
        //If already shown, the switch property causes an external focus-loss close
        return bRet;
    }

    m_pCheckComboWnd = new CCheckComboWnd();
    m_pCheckComboWnd->AttachWindowCreateMsg(ToWeakCallback([this](const ui::EventArgs& /*args*/) {
        //Send message to the application layer (dropdown window created)
        EventArgs msg;
        msg.SetSender(this);
        msg.eventType = kEventWindowCreate;
        FireNormalEvents(msg);
        return true;
        }));
    m_pCheckComboWnd->InitComboWnd(this);
    m_pCheckComboWnd->AttachWindowCloseMsg(ToWeakCallback([this](const ui::EventArgs& /*args*/) {
        //Send message to the application layer (dropdown window destroyed)
        EventArgs msg;
        msg.SetSender(this);
        msg.eventType = kEventWindowClose;
        FireNormalEvents(msg);
        return true;
    }));
    Invalidate();
    return bRet;
}

void CheckCombo::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }

    UiSize szDropBoxSize = GetDropBoxSize();
    szDropBoxSize = Dpi().GetScaleSize(szDropBoxSize, nOldDpiScale);
    SetDropBoxSize(szDropBoxSize, false);

    if (m_pDropList != nullptr) {
        if (m_pDropList->GetWindow() == nullptr) {
            m_pDropList->SetWindow(GetWindow());
        }
        if ((m_pDropList->GetWindow() == GetWindow()) && (m_pDropList->GetParent() == nullptr)) {
            m_pDropList->ChangeDpiScale(nOldDpiScale, nNewDpiScale);
        }
    }

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void CheckCombo::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    //Update the selection list height
    UpdateSelectedListHeight();
}

void CheckCombo::SetDropBoxAttributeList(const std::string& pstrList)
{
    SetAttributeList(m_pDropList.get(), pstrList);
}

void CheckCombo::SetDropboxItemClass(const std::string& classValue)
{
    m_dropboxItemClass = classValue;
}

void CheckCombo::SetSelectedItemClass(const std::string& classValue)
{
    m_selectedItemClass = classValue;
}

void CheckCombo::SetPromptText(const std::string& promptText)
{
    if (m_pPrompt == nullptr) {
        return;
    }
    m_pPrompt->SetText(promptText);
    UpdatePromptVisible();
}

void CheckCombo::SetPromptTextId(const std::string& promptTextId)
{
    if (m_pPrompt == nullptr) {
        return;
    }
    m_pPrompt->SetTextId(promptTextId);
    UpdatePromptVisible();
}

void CheckCombo::SetPromptTextColor(const std::string& promptColor)
{
    if (m_pPrompt == nullptr) {
        return;
    }
    m_pPrompt->SetAttribute("text_color", promptColor);
}

void CheckCombo::UpdatePromptVisible()
{
    if (m_pPrompt == nullptr) {
        return;
    }
    //When no hint text is set, or an item is already selected, do not show the hint text
    const bool bHasPrompt = !m_pPrompt->GetText().empty() || !m_pPrompt->GetTextId().empty();
    const bool bShowPrompt = bHasPrompt && (m_pList->GetItemCount() == 0);
    if (m_pPrompt->IsVisible() != bShowPrompt) {
        m_pPrompt->SetVisible(bShowPrompt);
    }
}

void CheckCombo::UpdateComboWndPos()
{
    if (m_pCheckComboWnd != nullptr) {
        m_pCheckComboWnd->UpdateComboWnd();
    }
}

Window* CheckCombo::GetCheckComboWnd() const
{
    return m_pCheckComboWnd.get();
}

void CheckCombo::SetComboWndShadowType(ShadowType nShadowType)
{
    m_nShadowType = nShadowType;
    if (m_pCheckComboWnd != nullptr) {
        m_pCheckComboWnd->SetShadowType(nShadowType);
    }
}

ShadowType CheckCombo::GetComboWndShadowType() const
{
    return m_nShadowType;
}

void CheckCombo::SetAttributeList(Control* pControl, const std::string& classValue)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(classValue, attributeList);
    if (!attributeList.empty()) {
        //Apply settings from the property list
        for (const auto& attribute : attributeList) {
            pControl->SetAttribute(attribute.first, attribute.second);
        }
    }
    else if (!classValue.empty()) {
        //Apply settings by class name
        pControl->SetClass(classValue);
    }
}

const UiSize& CheckCombo::GetDropBoxSize() const
{
    return m_szDropBox;
}

void CheckCombo::SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi)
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

bool CheckCombo::OnSelectItem(const ui::EventArgs& args)
{
    if (args.GetSender() == nullptr) {
        return true;
    }
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(args.GetSender());
    if (pCheckBox == nullptr) {
        return true;
    }
    std::string itemText = pCheckBox->GetText();
    if (itemText.empty()) {
        return true;
    }
    std::string itemTextId = pCheckBox->GetTextId();

    Label* item = new Label(m_pList->GetWindow());
    SetAttributeList(item, m_selectedItemClass.c_str());
    if (!itemTextId.empty()) {
        item->SetTextId(itemTextId);
    }
    else {
        item->SetText(itemText);
    }    
    m_pList->AddItem(item);
    UpdateSelectedListHeight();
    //When an item is selected, hide the hint text
    UpdatePromptVisible();
    return true;
}

bool CheckCombo::OnUnSelectItem(const ui::EventArgs& args)
{
    if (args.GetSender() == nullptr) {
        return true;
    }
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(args.GetSender());
    if (pCheckBox == nullptr) {
        return true;
    }
    std::string itemText = pCheckBox->GetText();
    if (itemText.empty()) {
        return true;
    }

    size_t itemCount = m_pList->GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        Label* pLabel = dynamic_cast<Label*>(m_pList->GetItemAt(index));
        if (pLabel != nullptr) {
            if (pLabel->GetText() == itemText) {
                m_pList->RemoveItem(pLabel);
                break;
            }
        }
    }
    UpdateSelectedListHeight();
    //When no item is selected, show the hint text
    UpdatePromptVisible();
    return true;
}

void CheckCombo::UpdateSelectedListHeight()
{
    UiFixedInt oldFixedHeight = m_pList->GetFixedHeight();
    m_pList->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
    UiSize szAvailable(GetWidth(), 0);
    const UiPadding rcPadding = GetPadding();
    szAvailable.cx -= (rcPadding.top + rcPadding.bottom);
    UiEstSize estSize = m_pList->EstimateSize(szAvailable);
    m_pList->SetFixedHeight(oldFixedHeight, false, false);
    if (estSize.cy.IsInt32()) {
        int32_t nFixedHeight = estSize.cy.GetInt32();
        const UiPadding rcListPadding = m_pList->GetPadding();
        nFixedHeight -= (rcListPadding.top + rcListPadding.bottom);
        nFixedHeight += (rcPadding.top + rcPadding.bottom);
        if (nFixedHeight > 1) {
            SetFixedHeight(ui::UiFixedInt(nFixedHeight), true, false);
        }        
    }
    else {
        SetFixedHeight(ui::UiFixedInt((int)m_pList->GetItemCount() * m_iOrgHeight), true, true);
    }
}

void CheckCombo::GetSelectedText(std::vector<std::string>& selectedText) const
{
    size_t itemCount = m_pList->GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        Label* pLabel = dynamic_cast<Label*>(m_pList->GetItemAt(index));
        if (pLabel != nullptr) {
            selectedText.push_back(pLabel->GetText());
        }
    }
}

void CheckCombo::ClearAll()
{
    m_pList->RemoveAllItems();
    m_pDropList->RemoveAllItems();
    SetFixedHeight(ui::UiFixedInt(m_iOrgHeight), true, true);
    //When no item is selected, show the hint text
    UpdatePromptVisible();
}

} //namespace ui
