#include "dui/Box/TabBox.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Control/TabCtrl.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Core/Window.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>
#include <memory>

namespace ui
{

TabBox::TabBox(Window* pWindow, Layout* pLayout):
    Box(pWindow, pLayout),
    m_nCurSel(Box::InvalidIndex),
    m_nInitSel(Box::InvalidIndex),
    m_fadeSwithType(FadeSwitchType::kFadeInOut),
    m_frameIntervalMillSeconds(1000 / 60),
    m_totalMillSeconds(200),
    m_easingFunctionType(EasingFunctionType::EaseOutCubic)
{
}

TabBox::~TabBox() = default;

void TabBox::AddTabSelectListener(TabCtrl* pTabCtrl)
{
    if ((pTabCtrl == nullptr) ||
        (std::find(m_tabSelectListeners.begin(), m_tabSelectListeners.end(), pTabCtrl) != m_tabSelectListeners.end())) {
        return;
    }
    m_tabSelectListeners.push_back(pTabCtrl);
}

void TabBox::RemoveTabSelectListener(TabCtrl* pTabCtrl)
{
    auto it = std::find(m_tabSelectListeners.begin(), m_tabSelectListeners.end(), pTabCtrl);
    if (it != m_tabSelectListeners.end()) {
        m_tabSelectListeners.erase(it);
    }
}

std::string TabBox::GetType() const { return DUI_CTR_TABBOX; }

void TabBox::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "selected_id") || (strName == "selectedid")) {
        size_t iSel = (size_t)StringUtil::StringToInt32(strValue);
        if (IsInited()) {
            SelectItem(iSel);
        }
        else {
            m_nInitSel = iSel;
        }
    }
    else if ((strName == "fade_switch") || (strName == "fadeswitch")) {
        if (StringUtil::IsValueTrue(strValue)) {
            SetFadeSwitch(true);
        }
        else if (strValue == "false") {
            SetFadeSwitch(false);
        }
        else {
            SetFadeSwitchTypeByString(strValue);
        }
    }
    else if (strName == "fade_switch_type") {
        SetFadeSwitchTypeByString(strValue);
    }
    else if (strName == "fade_switch_frame_interval_ms") {
        SetFadeSwitchFrameIntervalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "fade_switch_total_ms") {
        SetFadeSwitchTotalMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "fade_switch_easing_function") {
        SetFadeSwitchEasingFunctionType(EasingFunctions::GetEasingFunctionType(strValue));
    }
    else {
        Box::SetAttribute(strName, strValue);
    }
}

void TabBox::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);

    if (!IsInited() || !IsVisible()) {
        // Do nothing when not initialized or hidden
        return;
    }

    // When showing, only one page may be shown; other pages must be hidden
    size_t nCurSel = GetCurSel();
    bool bSelected = false;
    if (Box::IsValidItemIndex(nCurSel)) {
        bSelected = DoSelectItem(nCurSel, false, false);
    }
    if (!bSelected && (GetItemCount() > 0) && (GetCurSel() >= GetItemCount())) {
        // Default to selecting the first page to prevent all pages from being displayed at once
        DoSelectItem(0, false, false);
    }
}

void TabBox::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    bool bSelected = false;
    if (Box::IsValidItemIndex(m_nInitSel)) {
        bSelected = DoSelectItem(m_nInitSel, false, true);
    }

    if (!bSelected && (GetItemCount() > 0) && (m_nCurSel >= GetItemCount())) {
        // At initialization, default to selecting the first page to prevent all pages from being displayed at once
        DoSelectItem(0, false, true);
    }
}

bool TabBox::AddItem(Control* pControl)
{
    return AddItemAt(pControl, GetItemCount());
}

bool TabBox::AddItemAt(Control* pControl, size_t iIndex)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return false;
    }
    bool ret = Box::AddItemAt(pControl, iIndex);
    if (!ret) {
        return ret;
    }        

    if(!Box::IsValidItemIndex(m_nCurSel) && pControl->IsVisible()) {
        // If there is no currently selected page, select the newly inserted page
        size_t iCurSel = GetItemIndex(pControl);
        ASSERT(iCurSel == iIndex);
        ret = SelectItem(iCurSel);
    }
    else if(Box::IsValidItemIndex(m_nCurSel) && (iIndex <= m_nCurSel)) {
        // A new page is inserted before the currently selected page
        m_nCurSel += 1;
    }

    if (m_nCurSel != iIndex) {
        // If it is not the selected page, hide it
        pControl->SetVisible(false);
        OnHideTabItem(iIndex);
    }
    return ret;
}

bool TabBox::RemoveItem(Control* pControl)
{
    if (pControl == nullptr) {
        return false;
    }

    size_t index = GetItemIndex(pControl);
    ASSERT(Box::IsValidItemIndex(index));
    bool ret = Box::RemoveItem(pControl);
    if (!ret) {
        return false;
    }

    if(m_nCurSel == index)    {
        if (GetItemCount() > 0) {
            // After removing the currently selected tab page, select the tab page before the removed one
            size_t newSel = m_nCurSel > 0 ? m_nCurSel - 1 : 0;
            if (newSel >= GetItemCount()) {
                newSel = Box::InvalidIndex;
            }
            m_nCurSel = Box::InvalidIndex;
            ret = DoSelectItem(newSel, false, true);
        }
        else {
            // There was only one tab page; after it is removed, update the selection to none
            m_nCurSel = Box::InvalidIndex;
        }
        ArrangeAncestor();
    }
    else if(Box::IsValidItemIndex(m_nCurSel) && (m_nCurSel > index)) {
        // Update the index of the currently selected page so it stays the same
        // Note: when m_nCurSel is InvalidIndex (size_t(-1)), it must not be decremented, otherwise it underflows to a "valid index"
        m_nCurSel -= 1;
    }
    return ret;
}

bool TabBox::RemoveItemAt(size_t iIndex)
{
    Control* pControl = GetItemAt(iIndex);
    if (pControl == nullptr) {
        return false;
    }
    return RemoveItem(pControl);
}

void TabBox::RemoveAllItems()
{
    m_nCurSel = Box::InvalidIndex;
    Box::RemoveAllItems();
    ArrangeAncestor();
}

size_t TabBox::GetCurSel() const
{
    return m_nCurSel;
}
    
bool TabBox::DoSelectItem(size_t nItemIndex, bool bFadeSwith, bool bCheckChanged)
{
    ASSERT(!Box::IsValidItemIndex(nItemIndex) || (nItemIndex < m_items.size()));
    if (!Box::IsValidItemIndex(nItemIndex) || (nItemIndex >= m_items.size())) {
        return false;
    }
    if (bCheckChanged) {
        if (nItemIndex == m_nCurSel) {
            return true;
        }
    }
    if (nItemIndex == m_nCurSel) {
        // If the selection has not changed, do not enable the switch animation
        bFadeSwith = false;
    }
    if (m_nCurSel >= m_items.size()) {
        // There is no old selection, do not enable the switch animation
        bFadeSwith = false;
    }

    const size_t nOldSelIndex = m_nCurSel;
    Control* pNewItemControl = nullptr;
    Control* pOldItemControl = nullptr;

    m_nCurSel = nItemIndex;
    const size_t itemCount = m_items.size();
    for(size_t it = 0; it < itemCount; ++it ){
        Control* pItemControl = m_items.at(it);
        ASSERT(pItemControl != nullptr);
        if (it == nItemIndex) {
            // The currently selected tab item
            OnShowTabItem(it);
            if (bFadeSwith) {
                // Trigger the animation effect
                pNewItemControl = pItemControl;
            }
            else {
                pItemControl->SetFadeVisible(true);
            }
        }
        else {
            // Not the currently selected tab page
            OnHideTabItem(it);
            if ((it == nOldSelIndex) && bFadeSwith) {
                // Trigger the animation effect
                pOldItemControl = pItemControl;
            }
            else {                
                pItemControl->SetFadeVisible(false);
            }
        }
    }

    // Trigger the tab switch animation
    bool bSwitchResult = false;
    if (bFadeSwith && (pNewItemControl != nullptr) && (pOldItemControl != nullptr)) {
        bSwitchResult = StartSwitchItemAnimation(pNewItemControl, pOldItemControl);
    }
    if (!bSwitchResult) {
        if (pOldItemControl != nullptr) {
            pOldItemControl->SetFadeVisible(false);
        }
        if (pNewItemControl != nullptr) {
            pNewItemControl->SetFadeVisible(true);
        }
    }
    if (bCheckChanged && (nOldSelIndex != m_nCurSel)) {
        // Establish lifetime protection first to avoid dangling pointers if a callback deletes the control
        std::vector<ControlPtrT<TabCtrl>> listeners;
        listeners.reserve(m_tabSelectListeners.size());
        for (TabCtrl* pListener : m_tabSelectListeners) {
            listeners.emplace_back(pListener);
        }
        // The event callback may destroy this control; only local variables may be used afterwards, members must not be accessed
        const size_t nNewSelIndex = m_nCurSel;
        SendEvent(kEventTabSelect, nNewSelIndex, nOldSelIndex);
        // Notify TabCtrl controls bound to this control to sync back (reentrancy guard is inside)
        for (ControlPtrT<TabCtrl>& pTabCtrl : listeners) {
            if (pTabCtrl != nullptr) {
                pTabCtrl->OnBoundTabBoxSelectChanged(nNewSelIndex);
            }
        }
    }    
    return true;
}

void TabBox::OnHideTabItem(size_t index)
{
    ASSERT(index < m_items.size());
    if (index >= m_items.size()) {
        return;
    }
    Control* pContol = m_items.at(index);
    ASSERT(pContol != nullptr);
    if (pContol == nullptr) {
        return;
    }
    pContol->SetMouseEnabled(false);
    Box* pBox = dynamic_cast<Box*>(pContol);
    if (pBox != nullptr) {
        pBox->SetMouseChildEnabled(false);
    }
}

void TabBox::OnShowTabItem(size_t index)
{
    ASSERT(index < m_items.size());
    if (index >= m_items.size()) {
        return;
    }
    Control* pContol = m_items.at(index);
    ASSERT(pContol != nullptr);
    if (pContol == nullptr) {
        return;
    }
    pContol->SetMouseEnabled(true);
    Box* pBox = dynamic_cast<Box*>(pContol);
    if (pBox != nullptr) {
        pBox->SetMouseChildEnabled(true);
    }
}

bool TabBox::SelectItem(size_t iIndex)
{
    return DoSelectItem(iIndex, IsFadeSwitch(), true);
}

bool TabBox::SelectItem(Control* pControl)
{
    size_t iIndex = GetItemIndex(pControl);
    if (!Box::IsValidItemIndex(iIndex)) {
        return false;
    }
    else {
        return SelectItem(iIndex);
    }
}

bool TabBox::SelectItem(const std::string& pControlName)
{
    Control* pControl = FindSubControl(pControlName);
    ASSERT(pControl != nullptr);
    return SelectItem(pControl);
}

void TabBox::SetFadeSwitch(bool bFadeSwitch)
{
    if (bFadeSwitch) {
        if (m_fadeSwithType == FadeSwitchType::kNone) {
            // The default animation effect is fade in/out
            m_fadeSwithType = FadeSwitchType::kFadeInOut;
        }
    }
    else {
        m_fadeSwithType = FadeSwitchType::kNone;
    }
}

bool TabBox::IsFadeSwitch() const
{
    return m_fadeSwithType != FadeSwitchType::kNone;
}

void TabBox::SetFadeSwitchType(FadeSwitchType fadeSwitchType)
{
    m_fadeSwithType = fadeSwitchType;
}

TabBox::FadeSwitchType TabBox::GetFadeSwitchType() const
{
    return m_fadeSwithType;
}

void TabBox::SetFadeSwitchTypeByString(const std::string& fadeSwitchType)
{
    if (fadeSwitchType == "FadeInOutX") {
        SetFadeSwitchType(FadeSwitchType::kFadeInOutX);
    }
    else if (fadeSwitchType == "FadeInOut") {
        SetFadeSwitchType(FadeSwitchType::kFadeInOut);
    }
}

void TabBox::SetFadeSwitchFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds)
{
    m_frameIntervalMillSeconds = frameIntervalMillSeconds;
}

int32_t TabBox::GetFadeSwitchFrameIntervalMillSeconds() const
{
    return m_frameIntervalMillSeconds;
}

void TabBox::SetFadeSwitchTotalMillSeconds(int32_t totalMillSeconds)
{
    m_totalMillSeconds = totalMillSeconds;
}

int32_t TabBox::GetFadeSwitchTotalMillSeconds() const
{
    return m_totalMillSeconds;
}

void TabBox::SetFadeSwitchEasingFunctionType(EasingFunctionType easingFunctionType)
{
    m_easingFunctionType = easingFunctionType;
}

EasingFunctionType TabBox::GetFadeSwitchEasingFunctionType() const
{
    return m_easingFunctionType;
}

bool TabBox::StartSwitchItemAnimation(Control* pNewItemControl, Control* pOldItemControl)
{
    switch (GetFadeSwitchType()) {
    case FadeSwitchType::kFadeInOutX:
        return StartSwitchItemAnimationFadeInOutX(pNewItemControl, pOldItemControl);
    case FadeSwitchType::kFadeInOut:
        return StartSwitchItemAnimationFadeInOut(pNewItemControl, pOldItemControl);
    default:
        break;
    }
    return false;
}

bool TabBox::StartSwitchItemAnimationFadeInOutX(Control* pNewItemControl, Control* pOldItemControl)
{
    // Dynamically switch the X coordinate so the content area slides horizontally
    if ((pNewItemControl == nullptr) || (pOldItemControl == nullptr)) {
        return false;
    }
    size_t nNewSelIndex = GetItemIndex(pNewItemControl);
    size_t nOldSelIndex = GetItemIndex(pOldItemControl);
    if ((nNewSelIndex == Box::InvalidIndex) || (nOldSelIndex == Box::InvalidIndex)) {
        return false;
    }

    // Stop the old animation first
    if ((m_pAnimationPlayer != nullptr) && m_pAnimationPlayer->IsPlaying()) {
        AnimationCompleteCallback completeCallback = m_pAnimationPlayer->GetCompleteCallback();
        if (completeCallback != nullptr) {
            completeCallback();
        }
        m_pAnimationPlayer->SetCompleteCallback(nullptr);
        m_pAnimationPlayer->Stop();        
    }
    m_pAnimationPlayer = std::make_unique<AnimationPlayer>();
    AnimationPlayer* pAnimationPlayer = m_pAnimationPlayer.get();

    pAnimationPlayer->SetAnimationType(AnimationType::kAnimationNone);
    pAnimationPlayer->SetTotalMillSeconds(GetFadeSwitchTotalMillSeconds());
    pAnimationPlayer->SetFrameIntervalMillSeconds(GetFadeSwitchFrameIntervalMillSeconds());
    pAnimationPlayer->SetEasingFunctionType(GetFadeSwitchEasingFunctionType());

    // Start and end values
    const int32_t nMaxValue = 255;
    pAnimationPlayer->SetStartValue(0);
    pAnimationPlayer->SetEndValue(nMaxValue);

    ControlPtrT<TabBox> pTabBox(this);
    ControlPtr pNewItem(pNewItemControl);
    ControlPtr pOldItem(pOldItemControl);
    bool bRightToLeft = nNewSelIndex > nOldSelIndex; // Whether to slide from right to left

    AnimationPlayCallback playCallback = [pTabBox, pNewItem, pOldItem, nMaxValue, bRightToLeft](int32_t nNewValue) {
            if ((pTabBox == nullptr) || (pNewItem == nullptr) || (pOldItem == nullptr)) {
                return;
            }
            // Ensure both pages are visible
            if (!pOldItem->IsVisible()) {
                pOldItem->SetVisible(true);
            }
            if (!pNewItem->IsVisible()) {
                pNewItem->SetVisible(true);
            }

            // Calculate the current offset and update
            const int32_t nBoxWidth = pTabBox->GetPos().Width(); // Total width
            const int32_t nBoxItemOffset = static_cast<int32_t>((int64_t)nBoxWidth * nNewValue / nMaxValue);
            if (bRightToLeft) {
                pNewItem->SetRenderOffsetX(-(nBoxWidth - nBoxItemOffset));
                pOldItem->SetRenderOffsetX(nBoxItemOffset);
            }
            else {
                pNewItem->SetRenderOffsetX(nBoxWidth - nBoxItemOffset);
                pOldItem->SetRenderOffsetX(-nBoxItemOffset);
            }
        };
    pAnimationPlayer->SetPlayCallback(playCallback);

    AnimationCompleteCallback compelteCallback = [pTabBox, pNewItem, pOldItem]() {
            // Animation finished
            if ((pTabBox != nullptr) && (pOldItem != nullptr)) {
                size_t itemIndex = pTabBox->GetItemIndex(pOldItem.get());
                if (itemIndex < pTabBox->GetItemCount()) {
                    pOldItem->SetRenderOffsetX(0);
                    pOldItem->SetRenderOffsetY(0);
                    if (pTabBox->GetCurSel() != itemIndex) {
                        pOldItem->SetVisible(false);
                    }
                }
            }
            if ((pTabBox != nullptr) && (pNewItem != nullptr)) {
                size_t itemIndex = pTabBox->GetItemIndex(pNewItem.get());
                if (itemIndex < pTabBox->GetItemCount()) {
                    pNewItem->SetRenderOffsetX(0);
                    pNewItem->SetRenderOffsetY(0);
                    if (pTabBox->GetCurSel() == itemIndex) {
                        pNewItem->SetVisible(true);
                    }
                }
            }
        };
    pAnimationPlayer->SetCompleteCallback(compelteCallback);    
    pAnimationPlayer->Start();
    return true;
}

bool TabBox::StartSwitchItemAnimationFadeInOut(Control* pNewItemControl, Control* pOldItemControl)
{
    // Content area fades in and out
    if ((pNewItemControl == nullptr) || (pOldItemControl == nullptr)) {
        return false;
    }
    size_t nNewSelIndex = GetItemIndex(pNewItemControl);
    size_t nOldSelIndex = GetItemIndex(pOldItemControl);
    if ((nNewSelIndex == Box::InvalidIndex) || (nOldSelIndex == Box::InvalidIndex)) {
        return false;
    }

    // Stop the old animation first
    if ((m_pAnimationPlayer != nullptr) && m_pAnimationPlayer->IsPlaying()) {
        AnimationCompleteCallback completeCallback = m_pAnimationPlayer->GetCompleteCallback();
        if (completeCallback != nullptr) {
            completeCallback();
        }
        m_pAnimationPlayer->SetCompleteCallback(nullptr);
        m_pAnimationPlayer->Stop();
    }
    m_pAnimationPlayer = std::make_unique<AnimationPlayer>();
    AnimationPlayer* pAnimationPlayer = m_pAnimationPlayer.get();

    pAnimationPlayer->SetAnimationType(AnimationType::kAnimationNone);
    pAnimationPlayer->SetTotalMillSeconds(GetFadeSwitchTotalMillSeconds());
    pAnimationPlayer->SetFrameIntervalMillSeconds(GetFadeSwitchFrameIntervalMillSeconds());
    pAnimationPlayer->SetEasingFunctionType(GetFadeSwitchEasingFunctionType());

    // Start and end values
    const int32_t nMaxValue = 255;
    pAnimationPlayer->SetStartValue(0);
    pAnimationPlayer->SetEndValue(nMaxValue);

    ControlPtrT<TabBox> pTabBox(this);
    ControlPtr pNewItem(pNewItemControl);
    ControlPtr pOldItem(pOldItemControl);

    uint8_t nNewItemAlpha = pNewItem->GetAlpha();
    uint8_t nOldItemAlpha = pOldItem->GetAlpha();

    // Paint the newly selected tab page last so it is not covered by the old page
    pNewItem->SetPaintOrder(1);

    pOldItem->SetAnimationMode(true);
    pNewItem->SetAnimationMode(true);

    AnimationPlayCallback playCallback = [pTabBox, pNewItem, pOldItem, nMaxValue, nNewItemAlpha, nOldItemAlpha](int32_t nNewValue) {
            if ((pTabBox == nullptr) || (pNewItem == nullptr) || (pOldItem == nullptr)) {
                return;
            }
            // Ensure both pages are visible
            if (!pOldItem->IsVisible()) {
                pOldItem->SetVisible(true);
            }
            if (!pNewItem->IsVisible()) {
                pNewItem->SetVisible(true);
            }
            if (nNewValue < 0) {
                nNewValue = 0;
            }
            if (nNewValue > nMaxValue) {
                nNewValue = nMaxValue;
            }

            // Calculate the current alpha values and update
            uint8_t nCurrentNewItemAlpha = static_cast<uint8_t>(nNewItemAlpha * nNewValue / nMaxValue);
            uint8_t nCurrentOldItemAlpha = static_cast<uint8_t>(nOldItemAlpha * (nMaxValue - nNewValue) / nMaxValue);

            pNewItem->SetAlpha(nCurrentNewItemAlpha);
            pOldItem->SetAlpha(nCurrentOldItemAlpha);
        };
    pAnimationPlayer->SetPlayCallback(playCallback);

    AnimationCompleteCallback compelteCallback = [pTabBox, pNewItem, pOldItem, nNewItemAlpha, nOldItemAlpha]() {
            // Animation finished
            if ((pTabBox != nullptr) && (pOldItem != nullptr)) {
                size_t itemIndex = pTabBox->GetItemIndex(pOldItem.get());
                if (itemIndex < pTabBox->GetItemCount()) {
                    pOldItem->SetAnimationMode(false);
                    pOldItem->SetRenderOffsetX(0);
                    pOldItem->SetRenderOffsetY(0);
                    pOldItem->SetAlpha(nOldItemAlpha);
                    if (pTabBox->GetCurSel() != itemIndex) {
                        pOldItem->SetVisible(false);
                    }
                }
            }
            if ((pTabBox != nullptr) && (pNewItem != nullptr)) {
                size_t itemIndex = pTabBox->GetItemIndex(pNewItem.get());
                if (itemIndex < pTabBox->GetItemCount()) {
                    pNewItem->SetAnimationMode(false);
                    pNewItem->SetRenderOffsetX(0);
                    pNewItem->SetRenderOffsetY(0);
                    pNewItem->SetAlpha(nNewItemAlpha);
                    pNewItem->SetPaintOrder(0); // Restore the paint order to normal
                    if (pTabBox->GetCurSel() == itemIndex) {
                        pNewItem->SetVisible(true);
                    }
                }
            }
        };
    pAnimationPlayer->SetCompleteCallback(compelteCallback);
    pAnimationPlayer->Start();
    return true;
}

} //namespace ui
