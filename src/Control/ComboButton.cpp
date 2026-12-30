#include "dui/Control/ComboButton.h"
#include "dui/Core/Window.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowAnchorFollower.h"
#include "dui/Core/VideoDriverUtil_SDL.h"
#include "dui/Box/HBox.h"

namespace ui
{

/** Drop-down list window
*/
class ComboButtonWnd: public Window
{
    typedef Window BaseClass;
public:
    void InitComboWnd(ComboButton* pOwner, bool bActivated);
    void UpdateComboWnd();
    virtual void PreInitWindow() override;
    virtual void OnInitWindow() override;
    virtual void OnCloseWindow() override;
    virtual void OnFinalMessage() override;
    virtual void OnWindowShadowTypeChanged() override;

    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Close the drop-down box
    * @param [in] bCanceled true means cancel, otherwise normal close
    */
    void CloseComboWnd(bool bCanceled);

    /** Close the drop-down window when the host control is destroyed (without calling back the host, avoiding access to an object being destroyed)
    */
    void CloseComboWndOnOwnerDestroy();

private:
    /** Calculate the display rectangle of the drop-down window (screen coordinates, including the shadow area)
    */
    UiRect GetComboWndRect() const;

    /** Register the host window mouse-down message (close the drop-down window when clicking outside it)
    */
    void RegisterOwnerWindowMouseEvents();

    /** Unregister the host window mouse-down message
    */
    void UnregisterOwnerWindowMouseEvents();

    /** Handler for mouse-down on the host window
    */
    bool OnOwnerWindowMouseDown(const EventArgs& args);

private:
    //Associated host control (weak reference; automatically becomes invalid after the host is destroyed)
    ControlPtrT<ComboButton> m_pOwner;

    //Whether it has been closed
    bool m_bIsClosed = false;

    //Callback ID of the host window mouse-down message
    EventCallbackID m_ownerMouseDownID = 0;

    //Follow host control position changes (host window move, parent scroll container scroll)
    WindowAnchorFollower m_anchorFollower;
};

void ComboButtonWnd::InitComboWnd(ComboButton* pOwner, bool bActivated)
{
    ASSERT(pOwner != nullptr);
    if (pOwner == nullptr) {
        return;
    }
    m_pOwner = pOwner;
    m_bIsClosed = false;

    //Set the display position and size of the drop-down box: use the final position at creation to avoid position jumps when popping up
    //(macOS/Cocoa displays the window for one frame at the creation position before applying subsequent positioning)
    const UiRect rcWnd = GetComboWndRect();
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    if (!rcWnd.IsEmpty()) {
        createWndParam.m_nX = rcWnd.left;
        createWndParam.m_nY = rcWnd.top;
        createWndParam.m_nWidth = rcWnd.Width();
        createWndParam.m_nHeight = rcWnd.Height();
    }
    CreateWnd(pOwner->GetWindow(), createWndParam);
    RegisterOwnerWindowMouseEvents();
    UpdateComboWnd();
    if (bActivated) {
        ShowWindow(ui::kSW_SHOW_NORMAL);
        KeepParentActive();
        pOwner->SetState(kControlStateHovered);
    }
    else {
        ShowWindow(ui::kSW_SHOW_NA);
    }

    //Follow the host control: update the drop-down window position synchronously when the window moves or the scroll container scrolls
    m_anchorFollower.Start(
        [this]() -> UiRect {
            ComboButton* pOwner = m_pOwner.get();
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

void ComboButtonWnd::UpdateComboWnd()
{
    const UiRect rc = GetComboWndRect();
    if (rc.IsEmpty()) {
        return;
    }
    //Under Wayland, when the popup size changes, the popup is internally rebuilt by hiding and re-showing it
    SetPopupWindowPos(rc, kSW_SHOW_NORMAL);
}

UiRect ComboButtonWnd::GetComboWndRect() const
{
    ComboButton* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return UiRect();
    }
    ui::Box* pComboBox = pOwner->GetComboBox();
    if (pComboBox == nullptr) {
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
    rc.top = rc.bottom + Dpi().GetScaleInt(1);  // Use the parent window's left and bottom positions as the popup origin
    rc.bottom = rc.top + szDrop.cy;             // Calculate the popup height
    if (szDrop.cx > 0) {
        rc.right = rc.left + szDrop.cx;         // Calculate the popup width
    }

    //If all controls in the child container are stretch type, size estimation is unnecessary (and would fail), so display using the configured size of the drop-down box
    bool bCanEstimateSize = true;
    if (pComboBox->GetFixedHeight().IsStretch() && pComboBox->GetFixedWidth().IsStretch()) {
        size_t nItemCount = pComboBox->GetItemCount();
        if (nItemCount > 0) {
            bCanEstimateSize = false;
            for (size_t nItemIndex = 0; nItemIndex < nItemCount; nItemIndex++) {
                Control* pControl = pComboBox->GetItemAt(nItemIndex);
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
    if (bCanEstimateSize && pComboBox->GetItemCount() > 0) {
        UiSize szAvailable(rc.Width(), rc.Height());
        UiFixedInt oldFixedHeight = pComboBox->GetFixedHeight();
        pComboBox->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
        UiEstSize estSize = pComboBox->EstimateSize(szAvailable);
        pComboBox->SetFixedHeight(oldFixedHeight, false, false);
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
    return rc;
}

void ComboButtonWnd::OnFinalMessage()
{
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    ComboButton* pOwner = m_pOwner.get();
    if (pOwner != nullptr) {
        if (pOwner->GetComboBox()->GetWindow() == this) {
            pOwner->GetComboBox()->SetWindow(nullptr);
            pOwner->GetComboBox()->SetParent(nullptr);
        }
        if (pOwner->m_pWindow == this) {            
            pOwner->m_pWindow = nullptr;
            pOwner->SetState(kControlStateNormal);
            pOwner->Invalidate();
        }
    }
    BaseClass::OnFinalMessage();
}

void ComboButtonWnd::OnWindowShadowTypeChanged()
{
    if (IsWindow() && (GetRoot() != nullptr)) {
        UpdateComboWnd();
    }
}

void ComboButtonWnd::CloseComboWnd(bool bCanceled)
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    Box* pRootBox = GetRoot();
    ComboButton* pOwner = m_pOwner.get();
    if ((pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        pOwner->GetComboBox()->SetWindow(nullptr);
        pOwner->GetComboBox()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //Switch the foreground window to the parent window first, avoiding switching to another window after the foreground window closes
    if ((pOwner != nullptr) && (pOwner->GetWindow() != nullptr)) {
        if (IsWindowForeground()) {
            pOwner->GetWindow()->SetWindowForeground();
        }
    }
    CloseWnd();
    if (pOwner != nullptr) {
        pOwner->OnComboWndClosed(bCanceled);
    }
}

void ComboButtonWnd::CloseComboWndOnOwnerDestroy()
{
    if (m_bIsClosed) {
        return;
    }
    m_bIsClosed = true;
    UnregisterOwnerWindowMouseEvents();
    m_anchorFollower.Stop();
    Box* pRootBox = GetRoot();
    ComboButton* pOwner = m_pOwner.get();
    if (pRootBox != nullptr) {
        if (pOwner != nullptr) {
            pOwner->GetComboBox()->SetWindow(nullptr);
            pOwner->GetComboBox()->SetParent(nullptr);
        }
        pRootBox->RemoveAllItems();
    }
    //The host is being destroyed; do not access the host again
    m_pOwner.reset();
    CloseWnd();
}

void ComboButtonWnd::PreInitWindow()
{
    BaseClass::PreInitWindow();
    //Drop-down popups uniformly force the CPU rendering backend to avoid being affected by the global rendering backend configuration
    SetRenderBackendType(RenderBackendType::kRaster_BackendType, 0, false);
}

void ComboButtonWnd::OnInitWindow()
{
    BaseClass::OnInitWindow();
    ComboButton* pOwner = m_pOwner.get();
    if (pOwner == nullptr) {
        return;
    }
    SetResourcePath(pOwner->GetWindow()->GetResourcePath());
    SetShadowType(pOwner->GetComboWndShadowType());

    Box* pRoot = new Box(this);
    pRoot->AddBorrowedItem(pOwner->GetComboBox());
    AttachBox(AttachShadow(pRoot));

    //Update the window position
    UpdateComboWnd();
}

void ComboButtonWnd::OnCloseWindow()
{
    m_anchorFollower.Stop();
    Box* pRootBox = GetRoot();
    ComboButton* pOwner = m_pOwner.get();
    if ((pOwner != nullptr) && (pRootBox != nullptr) && (pRootBox->GetItemCount() > 0)) {
        pOwner->GetComboBox()->SetWindow(nullptr);
        pOwner->GetComboBox()->SetParent(nullptr);
        pRootBox->RemoveAllItems();
    }
    //The host control may have been destroyed before the drop-down window finishes closing; check for null
    if ((pOwner != nullptr) && (pOwner->GetWindow() != nullptr) && pOwner->GetWindow()->IsWindow()) {
        pOwner->SetPos(pOwner->GetPos());
        pOwner->SetFocus();
    }
    BaseClass::OnCloseWindow();
}

LRESULT ComboButtonWnd::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
    if (vkCode == kVK_ESCAPE) {
        //ESC key pressed: cancel
        CloseComboWnd(true);
    }
    else if (vkCode == kVK_RETURN) {
        //Enter key pressed: close the window normally
        CloseComboWnd(false);
    }
    return lResult;
}

LRESULT ComboButtonWnd::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(pSetFocusWindow, nativeMsg, bHandled);
    //Focus lost: close the window normally
    if (pSetFocusWindow != this) {
        CloseComboWnd(false);
    }
    return lResult;
}

void ComboButtonWnd::RegisterOwnerWindowMouseEvents()
{
#if defined (DUI_BUILD_FOR_LINUX_LIKE)
    //Under Wayland, popup windows do not receive keyboard focus (pressing ESC can close the drop-down list),
    //and clicking other controls or blank areas in the host window does not generate a window focus-lost event, so the drop-down list cannot close automatically;
    //therefore the host window mouse-down message is monitored here to actively close the drop-down list when clicking outside the drop-down window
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

void ComboButtonWnd::UnregisterOwnerWindowMouseEvents()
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

bool ComboButtonWnd::OnOwnerWindowMouseDown(const EventArgs& args)
{
    if (!m_bIsClosed && IsWindow()) {
        //Messages from clicks inside the drop-down window are not sent to the host window; mouse messages in the shadow area of the drop-down window pass through,
        //and are forwarded to the host window, so it is necessary to check whether the click position is inside the drop-down window
        UiPoint ptMouse = args.ptMouse;
        WindowBase* pOwnerWindow = GetParentWindow();
        if (pOwnerWindow != nullptr) {
            pOwnerWindow->ClientToScreen(ptMouse);
        }
        UiRect rcWindow;
        GetWindowRect(rcWindow);
        if (!rcWindow.ContainsPt(ptMouse)) {
            CloseComboWnd(false);
        }
    }
    return true;
}

////////////////////////////////////////////////////////

ComboButton::ComboButton(Window* pWindow) :
    Box(pWindow),
    m_pWindow(nullptr),
    m_nShadowType(ShadowType::kShadowSmallRound),
    m_szDropBox(),
    m_bPopupTop(false),
    m_pComboBox(std::make_unique<Box>(pWindow)),
    m_pLeftButtonPending(nullptr),
    m_pLabelTopPending(nullptr),
    m_pLabelBottomPending(nullptr),
    m_pRightButtonPending(nullptr),
    m_pLeftButtonView(nullptr),
    m_pLabelTopView(nullptr),
    m_pLabelBottomView(nullptr),
    m_pRightButtonView(nullptr),
    m_bDropListShown(false)
{
    SetDropBoxSize({0, 150}, true);
}

ComboButton::~ComboButton()
{
    //When the host is destroyed, close the drop-down window first to avoid it continuing to hold the drop-down container that is about to be destroyed
    if (m_pWindow != nullptr) {
        m_pWindow->CloseComboWndOnOwnerDestroy();
        m_pWindow = nullptr;
    }
    // Pending controls and m_pComboBox are released by unique_ptr; controls
    // already transferred on OnInit are owned and destroyed by the Box tree.
}

bool ComboButton::DestroyControl(Control* pControl)
{
    if ((pControl == nullptr) || !IsInited() || (GetItemCount() == 0)) {
        return false;
    }
    HBox* pBox = dynamic_cast<HBox*>(GetItemAt(0));
    if (pBox == nullptr) {
        return false;
    }
    Control* pReleased = pBox->ReleaseItem(pControl);
    if (pReleased == nullptr) {
        return false;
    }
    // Ownership came back through ReleaseItem; destroy the detached subtree.
    std::unique_ptr<Control> owned(pReleased);
    return true;
}

ButtonVBox* ComboButton::EnsureLeftButton()
{
    if (ButtonVBox* pExisting = GetLeftButtonBox()) {
        return pExisting;
    }
    if (m_pLeftButtonPending != nullptr) {
        return m_pLeftButtonPending.get();
    }
    auto pNewButton = std::make_unique<ButtonVBox>(GetWindow());
    ButtonVBox* pRaw = pNewButton.get();
    if (IsInited()) {
        HBox* pBox = (GetItemCount() > 0) ? dynamic_cast<HBox*>(GetItemAt(0)) : nullptr;
        if ((pBox != nullptr) && pBox->AddOwnedItem(std::move(pNewButton))) {
            m_pLeftButtonView = pRaw;
            BindLeftButton(pRaw);
            AttachPendingLabels(pRaw);
            return pRaw;
        }
        return nullptr;
    }
    m_pLeftButtonPending = std::move(pNewButton);
    return pRaw;
}

Button* ComboButton::EnsureRightButton()
{
    if (Button* pExisting = GetRightButton()) {
        return pExisting;
    }
    if (m_pRightButtonPending != nullptr) {
        return m_pRightButtonPending.get();
    }
    auto pNewButton = std::make_unique<Button>(GetWindow());
    Button* pRaw = pNewButton.get();
    if (IsInited()) {
        HBox* pBox = (GetItemCount() > 0) ? dynamic_cast<HBox*>(GetItemAt(0)) : nullptr;
        if ((pBox != nullptr) && pBox->AddOwnedItem(std::move(pNewButton))) {
            m_pRightButtonView = pRaw;
            BindRightButton(pRaw);
            return pRaw;
        }
        return nullptr;
    }
    m_pRightButtonPending = std::move(pNewButton);
    return pRaw;
}

void ComboButton::BindLeftButton(ButtonVBox* pLeft)
{
    if (pLeft == nullptr) {
        return;
    }
    pLeft->SetNoFocus();
    pLeft->AttachClick(UiBind(&ComboButton::OnLeftButtonClicked, this, std::placeholders::_1));
    pLeft->AttachStateChanged(UiBind(&ComboButton::OnButtonStateChanged, this, std::placeholders::_1));
}

void ComboButton::BindRightButton(Button* pRight)
{
    if (pRight == nullptr) {
        return;
    }
    pRight->SetNoFocus();
    pRight->AttachButtonDown(UiBind(&ComboButton::OnRightButtonDown, this, std::placeholders::_1));
    pRight->AttachClick(UiBind(&ComboButton::OnRightButtonClicked, this, std::placeholders::_1));
    pRight->AttachStateChanged(UiBind(&ComboButton::OnButtonStateChanged, this, std::placeholders::_1));
}

void ComboButton::ConfigureLabel(Label* pLabel)
{
    if (pLabel == nullptr) {
        return;
    }
    pLabel->SetMouseEnabled(false);
    pLabel->SetKeyboardEnabled(false);
    pLabel->SetNoFocus();
}

void ComboButton::AttachPendingLabels(ButtonVBox* pLeft)
{
    if (pLeft == nullptr) {
        return;
    }
    if (m_pLabelTopPending != nullptr) {
        Label* pRaw = m_pLabelTopPending.get();
        if (pLeft->AddOwnedItem(std::move(m_pLabelTopPending))) {
            m_pLabelTopView = pRaw;
            ConfigureLabel(pRaw);
        }
        m_pLabelTopPending.reset();
    }
    if (m_pLabelBottomPending != nullptr) {
        Label* pRaw = m_pLabelBottomPending.get();
        if (pLeft->AddOwnedItem(std::move(m_pLabelBottomPending))) {
            m_pLabelBottomView = pRaw;
            ConfigureLabel(pRaw);
        }
        m_pLabelBottomPending.reset();
    }
}

std::string ComboButton::GetType() const { return DUI_CTR_COMBO_BUTTON; }

void ComboButton::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "dropbox_size") || (strName == "dropboxsize") ) {
        //Set the size (width and height) of the drop-down list
        UiSize szDropBoxSize;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szDropBoxSize);
        SetDropBoxSize(szDropBoxSize, true);
    }
    else if ((strName == "popup_top") || (strName == "popuptop")) {
        //Whether the drop-down list pops up upward
        SetPopupTop(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "combo_box_class") {
        SetComboBoxClass(strValue);
    }
    else if (strName == "left_button_class") {
        SetLeftButtonClass(strValue);
    }
    else if (strName == "left_button_top_label_class") {
        SetLeftButtonTopLabelClass(strValue);
    }
    else if (strName == "left_button_bottom_label_class") {
        SetLeftButtonBottomLabelClass(strValue);
    }
    else if (strName == "left_button_top_label_text") {
        if (Label* pLabel = GetLabelTop()) {
            pLabel->SetText(strValue);
        }
    }
    else if (strName == "left_button_bottom_label_text") {
        if (Label* pLabel = GetLabelBottom()) {
            pLabel->SetText(strValue);
        }
    }
    else if (strName == "left_button_top_label_bkcolor") {
        if (Label* pLabel = GetLabelTop()) {
            pLabel->SetBkColor(strValue);
        }
    }
    else if (strName == "left_button_bottom_label_bkcolor") {
        if (Label* pLabel = GetLabelBottom()) {
            pLabel->SetBkColor(strValue);
        }
    }
    else if (strName == "right_button_class") {
        SetRightButtonClass(strValue);
    }
    else if (strName == "shadow_type") {
        //Set the shadow type of the drop-down window
        ShadowType nShadowType = ShadowType::kShadowDefault;
        if (Shadow::GetShadowType(strValue, nShadowType)) {
            SetComboWndShadowType(nShadowType);
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void ComboButton::SetComboWndShadowType(ShadowType nShadowType)
{
    m_nShadowType = nShadowType;
    if (m_pWindow != nullptr) {
        m_pWindow->SetShadowType(nShadowType);
    }
}

ShadowType ComboButton::GetComboWndShadowType() const
{
    return m_nShadowType;
}

void ComboButton::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }

    UiSize szDropBoxSize = GetDropBoxSize();
    szDropBoxSize = Dpi().GetScaleSize(szDropBoxSize, nOldDpiScale);
    SetDropBoxSize(szDropBoxSize, false);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void ComboButton::SetLeftButtonClass(const std::string& classValue)
{
    if (classValue.empty()) {
        if (ButtonVBox* pLeft = GetLeftButtonBox()) {
            if (IsInited()) {
                DestroyControl(pLeft);
            }
            else {
                m_pLeftButtonPending.reset();
            }
        }
        if (!IsInited()) {
            m_pLabelTopPending.reset();
            m_pLabelBottomPending.reset();
        }
        m_pLeftButtonView = nullptr;
        m_pLabelTopView = nullptr;
        m_pLabelBottomView = nullptr;
    }
    else {
        if (ButtonVBox* pLeft = EnsureLeftButton()) {
            SetAttributeList(pLeft, classValue);
        }
    }
}

void ComboButton::SetLeftButtonTopLabelClass(const std::string& classValue)
{
    if (classValue.empty()) {
        if (Label* pLabel = GetLabelTop()) {
            if (IsInited()) {
                if (ButtonVBox* pLeft = GetLeftButtonBox()) {
                    pLeft->RemoveItem(pLabel);
                }
            }
            else {
                m_pLabelTopPending.reset();
            }
        }
        m_pLabelTopPending.reset();
        m_pLabelTopView = nullptr;
    }
    else {
        Label* pLabel = GetLabelTop();
        if (pLabel == nullptr) {
            auto pNewLabel = std::make_unique<Label>(GetWindow());
            Label* pRaw = pNewLabel.get();
            if (IsInited()) {
                if (ButtonVBox* pLeft = EnsureLeftButton()) {
                    if (pLeft->AddOwnedItem(std::move(pNewLabel))) {
                        m_pLabelTopView = pRaw;
                        ConfigureLabel(pRaw);
                        pLabel = pRaw;
                    }
                }
            }
            else {
                m_pLabelTopPending = std::move(pNewLabel);
                pLabel = pRaw;
            }
        }
        if (pLabel != nullptr) {
            SetAttributeList(pLabel, classValue);
        }
    }
}

void ComboButton::SetLeftButtonBottomLabelClass(const std::string& classValue)
{
    if (classValue.empty()) {
        if (Label* pLabel = GetLabelBottom()) {
            if (IsInited()) {
                if (ButtonVBox* pLeft = GetLeftButtonBox()) {
                    pLeft->RemoveItem(pLabel);
                }
            }
            else {
                m_pLabelBottomPending.reset();
            }
        }
        m_pLabelBottomPending.reset();
        m_pLabelBottomView = nullptr;
    }
    else {
        Label* pLabel = GetLabelBottom();
        if (pLabel == nullptr) {
            auto pNewLabel = std::make_unique<Label>(GetWindow());
            Label* pRaw = pNewLabel.get();
            if (IsInited()) {
                if (ButtonVBox* pLeft = EnsureLeftButton()) {
                    if (pLeft->AddOwnedItem(std::move(pNewLabel))) {
                        m_pLabelBottomView = pRaw;
                        ConfigureLabel(pRaw);
                        pLabel = pRaw;
                    }
                }
            }
            else {
                m_pLabelBottomPending = std::move(pNewLabel);
                pLabel = pRaw;
            }
        }
        if (pLabel != nullptr) {
            SetAttributeList(pLabel, classValue);
        }
    }
}

void ComboButton::SetRightButtonClass(const std::string& classValue)
{
    if (classValue.empty()) {
        if (Button* pRight = GetRightButton()) {
            if (IsInited()) {
                DestroyControl(pRight);
            }
            else {
                m_pRightButtonPending.reset();
            }
        }
        m_pRightButtonPending.reset();
        m_pRightButtonView = nullptr;
    }
    else {
        if (Button* pRight = EnsureRightButton()) {
            SetAttributeList(pRight, classValue);
        }
    }
}

void ComboButton::SetComboBoxClass(const std::string& classValue)
{
    Box* pComboBox = GetComboBox();
    ASSERT(pComboBox != nullptr);
    ASSERT(!classValue.empty());
    if ((pComboBox != nullptr) && !classValue.empty()) {
        SetAttributeList(pComboBox, classValue);
    }
}

void ComboButton::SetAttributeList(Control* pControl, const std::string& classValue)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(classValue, attributeList);
    if (!attributeList.empty()) {
        //Set by property list
        for (const auto& attribute : attributeList) {
            pControl->SetAttribute(attribute.first, attribute.second);
        }
    }
    else if(!classValue.empty()) {
        //Set by Class name
        pControl->SetClass(classValue);
    }
}

bool ComboButton::CanPlaceCaptionBar() const
{
    return true;
}

std::string ComboButton::GetBorderColor(ControlStateType stateType) const
{
    std::string borderColor;
    //When the internal button receives keyboard focus, prefer the focused border color (consistent with edit boxes, hotkeys, and other controls)
    ButtonVBox* pLeft = GetLeftButtonBox();
    Button* pRight = GetRightButton();
    if (((pLeft != nullptr) && pLeft->IsFocused()) ||
        ((pRight != nullptr) && pRight->IsFocused())) {
        borderColor = GetFocusedBorderColor();
    }
    if (borderColor.empty() && (pLeft != nullptr)) {
        if (pLeft->IsFocused() || pLeft->IsMouseFocused() || pLeft->IsHoveredState()) {
            borderColor = BaseClass::GetBorderColor(kControlStateHovered);
        }
    }
    if (borderColor.empty() && (pRight != nullptr)) {
        if (pRight->IsFocused() || pRight->IsMouseFocused() || pRight->IsHoveredState()) {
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

void ComboButton::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    auto pBoxOwned = std::make_unique<HBox>(GetWindow());
    HBox* pBox = pBoxOwned.get();
    if (!AddOwnedItem(std::move(pBoxOwned))) {
        return;
    }
    pBox->SetNoFocus();

    if (m_pLeftButtonPending != nullptr) {
        ButtonVBox* pLeft = m_pLeftButtonPending.get();
        if (pBox->AddOwnedItem(std::move(m_pLeftButtonPending))) {
            m_pLeftButtonView = pLeft;
            BindLeftButton(pLeft);
            AttachPendingLabels(pLeft);
        }
        else {
            m_pLabelTopPending.reset();
            m_pLabelBottomPending.reset();
        }
    }
    else {
        m_pLabelTopPending.reset();
        m_pLabelBottomPending.reset();
    }

    if (m_pRightButtonPending != nullptr) {
        Button* pRight = m_pRightButtonPending.get();
        if (pBox->AddOwnedItem(std::move(m_pRightButtonPending))) {
            m_pRightButtonView = pRight;
            BindRightButton(pRight);
        }
    }
}

Box* ComboButton::GetComboBox() const
{
    return m_pComboBox.get();
}

ButtonVBox* ComboButton::GetLeftButtonBox() const
{
    if (m_pLeftButtonPending != nullptr) {
        return m_pLeftButtonPending.get();
    }
    return m_pLeftButtonView.get();
}

Label* ComboButton::GetLabelTop() const
{
    if (m_pLabelTopPending != nullptr) {
        return m_pLabelTopPending.get();
    }
    return m_pLabelTopView.get();
}

Label* ComboButton::GetLabelBottom() const
{
    if (m_pLabelBottomPending != nullptr) {
        return m_pLabelBottomPending.get();
    }
    return m_pLabelBottomView.get();
}

Button* ComboButton::GetRightButton() const
{
    if (m_pRightButtonPending != nullptr) {
        return m_pRightButtonPending.get();
    }
    return m_pRightButtonView.get();
}

void ComboButton::UpdateComboWndPos()
{
    if (m_pWindow != nullptr) {
        m_pWindow->UpdateComboWnd();
    }
}

const UiSize& ComboButton::GetDropBoxSize() const
{
    return m_szDropBox;
}

void ComboButton::SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi)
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

void ComboButton::OnComboWndClosed(bool bCanceled)
{
    SendEvent(kEventWindowClose, bCanceled ? 1 : 0);
    if (ButtonVBox* pLeft = GetLeftButtonBox()) {
        pLeft->Invalidate();
    }
    if (Button* pRight = GetRightButton()) {
        pRight->Invalidate();
    }
    Invalidate();
}

bool ComboButton::OnLeftButtonClicked(const EventArgs& /*args*/)
{
    SendEvent(kEventClick);
    Invalidate();
    return true;
}

bool ComboButton::OnRightButtonDown(const EventArgs& /*args*/)
{
    m_bDropListShown = (m_pWindow != nullptr) ? true : false;
    if (m_pWindow != nullptr) {
        //If the drop-down box is shown, clicking again closes it
        HideComboList();
    }
    return true;
}

bool ComboButton::OnRightButtonClicked(const EventArgs& /*args*/)
{
    //If the list is showing when the mouse is pressed, do not show the drop-down list after the click
    if (!m_bDropListShown) {        
        ShowComboList();
    }
    return true;
}

bool ComboButton::OnWindowKillFocus(const EventArgs& /*args*/)
{
    if (m_pWindow != nullptr) {
        if (m_pWindow->IsWindowFocused()) {
            return true;
        }
    }
    HideComboList();
    return true;
}

bool ComboButton::OnWindowMove(const EventArgs& /*args*/)
{
    UpdateComboList();
    return true;
}

void ComboButton::ShowComboList()
{
    //Show the drop-down list
    if ((m_pWindow == nullptr) || m_pWindow->IsClosingWnd()) {
        m_pWindow = new ComboButtonWnd();
        m_pWindow->InitComboWnd(this, true);
    }
}

void ComboButton::HideComboList()
{
    if(m_pWindow != nullptr) {
        m_pWindow->CloseComboWnd(false);
    }
}

void ComboButton::UpdateComboList()
{
    if (m_pWindow != nullptr) {
        m_pWindow->UpdateComboWnd();
    }
}

bool ComboButton::OnButtonStateChanged(const EventArgs& /*args*/)
{
    //Refresh the current control and synchronize state
    Invalidate();
    return true;
}

} // namespace ui
