#include "dui/Control/ToolBar.h"
#include "dui/Control/Button.h"
#include "dui/Control/Flyout.h"
#include "dui/Core/DpiManager.h"
#include "dui/Layout/Layout.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>
#include <memory>

namespace ui
{

namespace
{
/** Escape XML special characters in text, used for dynamically generating flyout XML text
*/
std::string EscapeXmlText(const std::string& strText)
{
    std::string strResult;
    strResult.reserve(strText.size() + 16);
    for (std::string::value_type ch : strText) {
        switch (ch) {
        case '&':  strResult += "&amp;";  break;
        case '<':  strResult += "&lt;";   break;
        case '>':  strResult += "&gt;";   break;
        case '\"': strResult += "&quot;"; break;
        case '\'': strResult += "&apos;"; break;
        default:       strResult += ch;           break;
        }
    }
    return strResult;
}

//Fixed size of flyout list items (DPI logical values; automatically DPI-scaled in XML)
constexpr int32_t kOverflowFlyoutWidthDip = 180;
constexpr int32_t kOverflowFlyoutItemHeightDip = 30;
constexpr int32_t kOverflowFlyoutPaddingDip = 4;
} // namespace

////////////////////////////////////////////////////////////////////////////////

ToolBar::ToolBar(Window* pWindow) :
    HBox(pWindow),
    m_bOverflowEnabled(true),
    m_nOverflowButtonWidth(0),
    m_overflowButtonText(">>"),
    m_bInLayout(false)
{
}

ToolBar::~ToolBar() = default;

std::string ToolBar::GetType() const { return DUI_CTR_TOOL_BAR; }

void ToolBar::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "overflow") || (strName == "overflow_enabled") || (strName == "overflowenabled")) {
        SetOverflowEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "overflow_button_class") || (strName == "overflowbuttonclass")) {
        SetOverflowButtonClass(strValue);
    }
    else if ((strName == "overflow_button_width") || (strName == "overflowbuttonwidth")) {
        SetOverflowButtonWidth(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "overflow_button_text") || (strName == "overflowbuttontext")) {
        SetOverflowButtonText(strValue);
    }
    else if ((strName == "tool_class") || (strName == "toolclass")) {
        SetToolClass(strValue);
    }
    else if ((strName == "tool_checkbox_class") || (strName == "toolcheck_box_class") ||
             (strName == "toolcheckboxclass")) {
        SetToolCheckBoxClass(strValue);
    }
    else if ((strName == "tool_separator_class") || (strName == "toolseparatorclass")) {
        SetToolSeparatorClass(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void ToolBar::AttachOverflowItemActivated(OverflowItemActivatedEvent callback)
{
    if (callback != nullptr) {
        m_callbackList.push_back(callback);
    }
}

void ToolBar::ClearOverflowItemActivated()
{
    m_callbackList.clear();
}

void ToolBar::AttachToolItemClick(ToolItemClickEvent callback)
{
    if (callback != nullptr) {
        m_toolClickCallbacks.push_back(callback);
    }
}

void ToolBar::ClearToolItemClick()
{
    m_toolClickCallbacks.clear();
}

void ToolBar::AttachToolItemCheckedChanged(ToolItemCheckedChangedEvent callback)
{
    if (callback != nullptr) {
        m_toolCheckedCallbacks.push_back(callback);
    }
}

void ToolBar::ClearToolItemCheckedChanged()
{
    m_toolCheckedCallbacks.clear();
}

void ToolBar::SetToolClass(const std::string& strClass)
{
    m_toolClass = strClass;
}

std::string ToolBar::GetToolClass() const
{
    return m_toolClass.c_str();
}

void ToolBar::SetToolCheckBoxClass(const std::string& strClass)
{
    m_toolCheckBoxClass = strClass;
}

std::string ToolBar::GetToolCheckBoxClass() const
{
    return m_toolCheckBoxClass.c_str();
}

void ToolBar::SetToolSeparatorClass(const std::string& strClass)
{
    m_toolSeparatorClass = strClass;
}

std::string ToolBar::GetToolSeparatorClass() const
{
    return m_toolSeparatorClass.c_str();
}

bool ToolBar::AddItem(Control* pControl)
{
    if (!BaseClass::AddItem(pControl)) {
        return false;
    }
    BindToolEvents(pControl);
    return true;
}

bool ToolBar::AddItemAt(Control* pControl, size_t iIndex)
{
    if (!BaseClass::AddItemAt(pControl, iIndex)) {
        return false;
    }
    BindToolEvents(pControl);
    return true;
}

Button* ToolBar::AddToolButton(const std::string& strName, const std::string& strText,
                               const std::string& strClass, bool bTextId)
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    // Guard until AddTool transfers ownership to the container.
    auto pOwnedButton = std::make_unique<Button>(pWindow);
    Button* pButton = pOwnedButton.get();
    const std::string strFinalClass = strClass.empty() ? std::string(m_toolClass.c_str()) : strClass;
    if (!strFinalClass.empty()) {
        pButton->SetClass(strFinalClass);
    }
    if (bTextId) {
        pButton->SetTextId(strText);
    }
    else {
        pButton->SetText(strText);
    }
    if (!AddTool(pButton, strName)) {
        return nullptr;
    }
    pOwnedButton.release();
    return pButton;
}

CheckBox* ToolBar::AddToolCheckBox(const std::string& strName, const std::string& strText,
                                   bool bChecked, const std::string& strClass, bool bTextId)
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    // Guard until AddTool transfers ownership to the container.
    auto pOwnedCheckBox = std::make_unique<CheckBox>(pWindow);
    CheckBox* pCheckBox = pOwnedCheckBox.get();
    std::string strFinalClass = strClass;
    if (strFinalClass.empty()) {
        strFinalClass = m_toolCheckBoxClass.c_str();
    }
    if (strFinalClass.empty()) {
        strFinalClass = m_toolClass.c_str();
    }
    if (!strFinalClass.empty()) {
        pCheckBox->SetClass(strFinalClass);
    }
    if (bTextId) {
        pCheckBox->SetTextId(strText);
    }
    else {
        pCheckBox->SetText(strText);
    }
    if (!AddTool(pCheckBox, strName)) {
        return nullptr;
    }
    pOwnedCheckBox.release();
    pCheckBox->Selected(bChecked, false);
    return pCheckBox;
}

Line* ToolBar::AddToolSeparator(const std::string& strName, const std::string& strClass)
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    // Guard until AddTool transfers ownership to the container.
    auto pOwnedLine = std::make_unique<Line>(pWindow);
    Line* pLine = pOwnedLine.get();
    pLine->SetLineVertical(true);
    const std::string strFinalClass = strClass.empty() ? std::string(m_toolSeparatorClass.c_str()) : strClass;
    if (!strFinalClass.empty()) {
        pLine->SetClass(strFinalClass);
    }
    if (!AddTool(pLine, strName)) {
        return nullptr;
    }
    pOwnedLine.release();
    return pLine;
}

bool ToolBar::AddTool(Control* pControl, const std::string& strName)
{
    return InsertTool(GetToolCount(), pControl, strName);
}

bool ToolBar::InsertTool(size_t nIndex, Control* pControl, const std::string& strName)
{
    Window* pWindow = GetWindow();
    if ((pControl == nullptr) || (pWindow == nullptr)) {
        return false;
    }
    if (IsChildControl(pControl)) {
        //Already a child control of this container; do not add it again
        return false;
    }

    std::string strFinalName = strName;
    if (strFinalName.empty()) {
        strFinalName = pControl->GetName();
    }
    if (strFinalName.empty()) {
        strFinalName = MakeToolName();
    }
    else if (!IsToolNameAvailable(strFinalName)) {
        return false;
    }
    if (!pControl->GetName().empty() && (pControl->GetName() != strFinalName)) {
        //When the control already has another name, do not overwrite the caller's setting
        return false;
    }
    pControl->SetName(strFinalName);

    //Convert the tool item index to the actual child index (skipping the internal "More" button)
    size_t nItemIndex = GetItemCount();
    if (nIndex < GetToolCount()) {
        size_t nToolIndex = 0;
        for (size_t i = 0; i < GetItemCount(); ++i) {
            if (GetItemAt(i) == m_pOverflowButton.get()) {
                continue;
            }
            if (nToolIndex == nIndex) {
                nItemIndex = i;
                break;
            }
            ++nToolIndex;
        }
    }

    bool bOk = false;
    if (nItemIndex >= GetItemCount()) {
        bOk = AddItem(pControl);
    }
    else {
        bOk = AddItemAt(pControl, nItemIndex);
    }
    if (bOk) {
        Invalidate();
    }
    return bOk;
}

size_t ToolBar::GetToolCount() const
{
    size_t nCount = 0;
    const size_t nItemCount = GetItemCount();
    for (size_t i = 0; i < nItemCount; ++i) {
        if (GetItemAt(i) != m_pOverflowButton.get()) {
            ++nCount;
        }
    }
    return nCount;
}

Control* ToolBar::GetToolAt(size_t nIndex) const
{
    size_t nToolIndex = 0;
    const size_t nItemCount = GetItemCount();
    for (size_t i = 0; i < nItemCount; ++i) {
        Control* pItem = GetItemAt(i);
        if (pItem == m_pOverflowButton.get()) {
            continue;
        }
        if (nToolIndex == nIndex) {
            return pItem;
        }
        ++nToolIndex;
    }
    return nullptr;
}

Control* ToolBar::FindTool(const std::string& strName) const
{
    if (strName.empty()) {
        return nullptr;
    }
    const size_t nItemCount = GetItemCount();
    for (size_t i = 0; i < nItemCount; ++i) {
        Control* pItem = GetItemAt(i);
        if ((pItem != nullptr) && (pItem != m_pOverflowButton.get()) &&
            (pItem->GetName() == strName)) {
            return pItem;
        }
    }
    return nullptr;
}

size_t ToolBar::GetToolIndex(const std::string& strName) const
{
    if (strName.empty()) {
        return Box::InvalidIndex;
    }
    size_t nToolIndex = 0;
    const size_t nItemCount = GetItemCount();
    for (size_t i = 0; i < nItemCount; ++i) {
        Control* pItem = GetItemAt(i);
        if (pItem == m_pOverflowButton.get()) {
            continue;
        }
        if ((pItem != nullptr) && (pItem->GetName() == strName)) {
            return nToolIndex;
        }
        ++nToolIndex;
    }
    return Box::InvalidIndex;
}

bool ToolBar::HasTool(const std::string& strName) const
{
    return FindTool(strName) != nullptr;
}

bool ToolBar::RemoveTool(const std::string& strName)
{
    Control* pControl = FindTool(strName);
    if (pControl == nullptr) {
        return false;
    }
    return RemoveToolAt(GetToolIndex(strName));
}

bool ToolBar::RemoveToolAt(size_t nIndex)
{
    Control* pControl = GetToolAt(nIndex);
    if (pControl == nullptr) {
        return false;
    }
    // RemoveItem destroys owned controls; borrowed controls remain caller-owned and are only unlinked.
    ForgetHiddenItem(pControl);
    auto iter = std::find(m_boundToolItems.begin(), m_boundToolItems.end(), pControl);
    if (iter != m_boundToolItems.end()) {
        m_boundToolItems.erase(iter);
    }
    if (!RemoveItem(pControl)) {
        return false;
    }
    Invalidate();
    return true;
}

void ToolBar::RemoveAllTools()
{
    for (size_t nIndex = GetToolCount(); nIndex > 0; --nIndex) {
        RemoveToolAt(nIndex - 1);
    }
}

bool ToolBar::SetToolChecked(const std::string& strName, bool bChecked, bool bTriggerEvent)
{
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(FindTool(strName));
    if (pCheckBox == nullptr) {
        return false;
    }
    if (pCheckBox->IsSelected() == bChecked) {
        return true;
    }
    //Do not trigger Select/UnSelect events to avoid misinterpreting it as a click; dispatch the check-state change callback separately when needed
    pCheckBox->Selected(bChecked, false);
    if (bTriggerEvent) {
        FireToolItemCheckedChanged(strName, bChecked);
    }
    return true;
}

bool ToolBar::IsToolChecked(const std::string& strName) const
{
    const CheckBox* pCheckBox = dynamic_cast<const CheckBox*>(FindTool(strName));
    if (pCheckBox == nullptr) {
        return false;
    }
    return pCheckBox->IsSelected();
}

bool ToolBar::SetToolEnabled(const std::string& strName, bool bEnabled)
{
    Control* pControl = FindTool(strName);
    if (pControl == nullptr) {
        return false;
    }
    pControl->SetEnabled(bEnabled);
    return true;
}

bool ToolBar::IsToolEnabled(const std::string& strName) const
{
    Control* pControl = FindTool(strName);
    if (pControl == nullptr) {
        return false;
    }
    return pControl->IsEnabled();
}

bool ToolBar::SetToolVisible(const std::string& strName, bool bVisible)
{
    Control* pControl = FindTool(strName);
    if (pControl == nullptr) {
        return false;
    }
    if (!bVisible) {
        //When hidden by application code, remove it from the auto-overflow list to avoid incorrectly showing it again after the width is restored
        ForgetHiddenItem(pControl);
    }
    pControl->SetVisible(bVisible);
    return true;
}

bool ToolBar::IsToolVisible(const std::string& strName) const
{
    Control* pControl = FindTool(strName);
    if (pControl == nullptr) {
        return false;
    }
    return pControl->IsVisible();
}

void ToolBar::FireToolItemClick(const std::string& itemName)
{
    std::vector<ToolItemClickEvent> callbackList(m_toolClickCallbacks);
    for (const ToolItemClickEvent& callback : callbackList) {
        if (callback != nullptr) {
            callback(itemName);
        }
    }
}

void ToolBar::FireToolItemCheckedChanged(const std::string& itemName, bool bChecked)
{
    std::vector<ToolItemCheckedChangedEvent> callbackList(m_toolCheckedCallbacks);
    for (const ToolItemCheckedChangedEvent& callback : callbackList) {
        if (callback != nullptr) {
            callback(itemName, bChecked);
        }
    }
}

void ToolBar::ActivateTool(Control* pControl)
{
    if ((pControl == nullptr) || (pControl == m_pOverflowButton.get())) {
        return;
    }
    if (!IsChildControl(pControl) || !pControl->IsEnabled() || !pControl->IsVisible()) {
        return;
    }
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(pControl);
    if (pCheckBox != nullptr) {
        //Toggle the selected state: triggers kEventSelect/kEventUnSelect, and bound events dispatch the click and check callbacks
        pCheckBox->Selected(!pCheckBox->IsSelected(), true);
    }
    else {
        FireToolItemClick(pControl->GetName().c_str());
    }
}

void ToolBar::BindToolEvents(Control* pControl)
{
    if ((pControl == nullptr) || (pControl == m_pOverflowButton.get())) {
        return;
    }
    if (ContainsItem(m_boundToolItems, pControl)) {
        return;
    }
    if (dynamic_cast<Button*>(pControl) == nullptr) {
        return;
    }
    m_boundToolItems.push_back(pControl);

    const std::weak_ptr<WeakFlag> toolbarFlag = GetWeakFlag();
    const std::string strItemName = pControl->GetName().c_str();
    Button* pButton = dynamic_cast<Button*>(pControl);
    if (pButton != nullptr) {
        pButton->AttachClick([this, toolbarFlag, strItemName](const EventArgs& /*args*/) {
            if (!toolbarFlag.expired()) {
                FireToolItemClick(strItemName);
            }
            return true;
            });
    }
    CheckBox* pCheckBox = dynamic_cast<CheckBox*>(pControl);
    if (pCheckBox != nullptr) {
        pCheckBox->AttachSelect([this, toolbarFlag, strItemName](const EventArgs& /*args*/) {
            if (!toolbarFlag.expired()) {
                FireToolItemClick(strItemName);
                FireToolItemCheckedChanged(strItemName, true);
            }
            return true;
            });
        pCheckBox->AttachUnSelect([this, toolbarFlag, strItemName](const EventArgs& /*args*/) {
            if (!toolbarFlag.expired()) {
                FireToolItemClick(strItemName);
                FireToolItemCheckedChanged(strItemName, false);
            }
            return true;
            });
    }
}

std::string ToolBar::MakeToolName() const
{
    for (int32_t nIndex = 1; ; ++nIndex) {
        std::string strName = "tool_" + StringUtil::Int32ToString(nIndex);
        if (FindTool(strName) == nullptr) {
            return strName;
        }
    }
}

bool ToolBar::IsToolNameAvailable(const std::string& strName) const
{
    if (strName.empty()) {
        return true;
    }
    return FindTool(strName) == nullptr;
}

void ToolBar::ForgetHiddenItem(Control* pControl)
{
    auto iter = std::find(m_hiddenItems.begin(), m_hiddenItems.end(), pControl);
    if (iter != m_hiddenItems.end()) {
        m_hiddenItems.erase(iter);
    }
}

void ToolBar::SetOverflowEnabled(bool bEnabled)
{
    if (m_bOverflowEnabled != bEnabled) {
        m_bOverflowEnabled = bEnabled;
        if (!bEnabled) {
            //When overflow containment is disabled, restore all automatically hidden items
            for (Control* pItem : m_hiddenItems) {
                if (IsChildControl(pItem)) {
                    pItem->SetVisible(true);
                }
            }
            m_hiddenItems.clear();
            Control* pButton = m_pOverflowButton.get();
            if ((pButton != nullptr) && pButton->IsVisible()) {
                pButton->SetVisible(false);
            }
        }
        Invalidate();
    }
}

bool ToolBar::IsOverflowEnabled() const
{
    return m_bOverflowEnabled;
}

void ToolBar::SetOverflowButtonClass(const std::string& strClass)
{
    if (m_overflowButtonClass != strClass) {
        m_overflowButtonClass = strClass;
        Control* pButton = m_pOverflowButton.get();
        if (pButton != nullptr) {
            pButton->SetClass(m_overflowButtonClass.c_str());
        }
        Invalidate();
    }
}

std::string ToolBar::GetOverflowButtonClass() const
{
    return m_overflowButtonClass.c_str();
}

void ToolBar::SetOverflowButtonWidth(int32_t nWidth)
{
    if (m_nOverflowButtonWidth != nWidth) {
        m_nOverflowButtonWidth = nWidth;
        Control* pButton = m_pOverflowButton.get();
        if (pButton != nullptr) {
            if (m_nOverflowButtonWidth > 0) {
                pButton->SetFixedWidth(UiFixedInt(m_nOverflowButtonWidth), true, true);
            }
            else {
                pButton->SetFixedWidth(UiFixedInt::MakeAuto(), true, false);
            }
        }
        Invalidate();
    }
}

int32_t ToolBar::GetOverflowButtonWidth() const
{
    return m_nOverflowButtonWidth;
}

void ToolBar::SetOverflowButtonText(const std::string& strText)
{
    if (m_overflowButtonText != strText) {
        m_overflowButtonText = strText;
        Label* pButton = dynamic_cast<Label*>(m_pOverflowButton.get());
        if (pButton != nullptr) {
            pButton->SetText(m_overflowButtonText.c_str());
        }
        Invalidate();
    }
}

std::string ToolBar::GetOverflowButtonText() const
{
    return m_overflowButtonText.c_str();
}

bool ToolBar::IsOverflowing() const
{
    return !m_hiddenItems.empty();
}

bool ToolBar::IsChildControl(Control* pControl) const
{
    if (pControl == nullptr) {
        return false;
    }
    const size_t nCount = GetItemCount();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (GetItemAt(nIndex) == pControl) {
            return true;
        }
    }
    return false;
}

bool ToolBar::ContainsItem(const std::vector<Control*>& items, Control* pControl)
{
    for (Control* pItem : items) {
        if (pItem == pControl) {
            return true;
        }
    }
    return false;
}

void ToolBar::CreateOverflowButton()
{
    if (m_pOverflowButton != nullptr) {
        return;
    }
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return;
    }
    auto pOwnedButton = std::make_unique<Button>(pWindow);
    Button* pButton = pOwnedButton.get();
    pButton->SetText(m_overflowButtonText.c_str());
    if (!m_overflowButtonClass.empty()) {
        pButton->SetClass(m_overflowButtonClass.c_str());
    }
    if (m_nOverflowButtonWidth > 0) {
        pButton->SetFixedWidth(UiFixedInt(m_nOverflowButtonWidth), false, true);
    }
    else {
        pButton->SetFixedWidth(UiFixedInt::MakeAuto(), false, false);
    }
    pButton->SetVisible(false);
    pButton->AttachClick([this](const EventArgs& /*args*/) {
        ShowOverflowFlyout();
        return true;
        });
    // AddOwnedItem takes ownership on success and destroys the button on rejection.
    Button* pRawButton = pOwnedButton.get();
    if (BaseClass::AddOwnedItem(std::move(pOwnedButton))) {
        m_pOverflowButton = pRawButton;
    }
}

void ToolBar::SetPos(UiRect rc)
{
    if (!m_bOverflowEnabled || m_bInLayout) {
        BaseClass::SetPos(rc);
        return;
    }
    if (m_pOverflowButton == nullptr) {
        CreateOverflowButton();
    }
    m_bInLayout = true;
    UpdateOverflow(rc);
    m_bInLayout = false;
}

void ToolBar::UpdateOverflow(const UiRect& rc)
{
    Control* pButton = m_pOverflowButton.get();
    if (pButton == nullptr) {
        //When the "More" button has not been created, lay out as a normal container
        BaseClass::SetPos(rc);
        return;
    }

    //Ensure the "More" button always stays at the end (dynamically added tool items later could push it into the middle)
    const size_t nOverflowIndex = GetItemIndex(pButton);
    if ((nOverflowIndex != Box::InvalidIndex) && ((nOverflowIndex + 1) != GetItemCount())) {
        SetItemIndex(pButton, GetItemCount() - 1);
    }

    const UiPadding padding = GetPadding();
    const int32_t nContentLeft = rc.left + padding.left;
    const int32_t nContentRight = rc.right - padding.right;
    const int32_t nAvailable = nContentRight - nContentLeft;

    //Collect child controls participating in layout (excluding the "More" button, floating controls, and controls hidden by application code)
    std::vector<Control*> items;
    bool bHasStretch = false;
    if (nAvailable > 0) {
        const size_t nCount = GetItemCount();
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            Control* pItem = GetItemAt(nIndex);
            if ((pItem == nullptr) || (pItem == pButton) || pItem->IsFloat()) {
                continue;
            }
            const bool bAutoHidden = ContainsItem(m_hiddenItems, pItem);
            if (!pItem->IsVisible() && !bAutoHidden) {
                //Controls hidden by application code do not participate in overflow containment
                continue;
            }
            if (pItem->EstimateSize(UiSize(nAvailable, rc.Height())).cx.IsStretch()) {
                //Do not perform overflow containment when a stretch child control exists
                bHasStretch = true;
                break;
            }
            items.push_back(pItem);
        }
    }

    //Compute items to contain (accumulate width from front to back; start containing once available width is exceeded)
    std::vector<Control*> desiredHidden;
    if ((nAvailable > 0) && !bHasStretch && !items.empty()) {
        //Width occupied by the "More" button
        int32_t nButtonWidth = 0;
        if (m_nOverflowButtonWidth > 0) {
            nButtonWidth = Dpi().GetScaleInt(m_nOverflowButtonWidth);
        }
        else {
            UiEstSize estButton = pButton->EstimateSize(UiSize(nAvailable, rc.Height()));
            nButtonWidth = std::max(estButton.cx.GetInt32(), 0);
        }

        const int32_t nLimit = nContentRight - nButtonWidth;
        const int32_t nMarginX = (GetLayout() != nullptr) ? GetLayout()->GetChildMarginX() : 0;
        int32_t nPosX = nContentLeft;
        bool bFirstItem = true;
        for (size_t nIndex = 0; nIndex < items.size(); ++nIndex) {
            Control* pItem = items[nIndex];
            if (!bFirstItem) {
                nPosX += nMarginX;
            }
            bFirstItem = false;
            const UiMargin margin = pItem->GetMargin();
            nPosX += margin.left;
            UiEstSize estItem = pItem->EstimateSize(UiSize(nAvailable, rc.Height()));
            int32_t nItemWidth = std::clamp(estItem.cx.GetInt32(), pItem->GetMinWidth(), pItem->GetMaxWidth());
            nItemWidth = std::max(nItemWidth, 0);
            if ((nPosX + nItemWidth) > nLimit) {
                desiredHidden.assign(items.begin() + nIndex, items.end());
                break;
            }
            nPosX += nItemWidth + margin.right;
        }
    }
    const bool bNeedOverflow = !desiredHidden.empty();

    //Modify child visibility only when the containment state changes, to avoid repeatedly triggering layout
    bool bChanged = (desiredHidden.size() != m_hiddenItems.size());
    if (!bChanged) {
        for (size_t nIndex = 0; nIndex < desiredHidden.size(); ++nIndex) {
            if (desiredHidden[nIndex] != m_hiddenItems[nIndex]) {
                bChanged = true;
                break;
            }
        }
    }
    if (bChanged) {
        for (Control* pItem : m_hiddenItems) {
            if (!ContainsItem(desiredHidden, pItem) && IsChildControl(pItem)) {
                pItem->SetVisible(true);
            }
        }
        for (Control* pItem : desiredHidden) {
            if (!ContainsItem(m_hiddenItems, pItem)) {
                pItem->SetVisible(false);
            }
        }
        m_hiddenItems = desiredHidden;
    }

    if (pButton->IsVisible() != bNeedOverflow) {
        pButton->SetVisible(bNeedOverflow);
    }

    //Apply layout
    BaseClass::SetPos(rc);

    if (bNeedOverflow) {
        //Align the "More" button to the right edge of the content area
        UiRect rcButton = pButton->GetRect();
        int32_t nWidth = rcButton.Width();
        if (nWidth <= 0) {
            nWidth = Dpi().GetScaleInt(24);
        }
        rcButton.right = nContentRight;
        rcButton.left = std::max(nContentRight - nWidth, nContentLeft);
        pButton->SetPos(rcButton);
    }
}

void ToolBar::ShowOverflowFlyout()
{
    if (m_hiddenItems.empty()) {
        return;
    }
    Window* pWindow = GetWindow();
    Control* pButton = m_pOverflowButton.get();
    if ((pWindow == nullptr) || (pButton == nullptr)) {
        return;
    }

    //Clicking the same anchor again: close the flyout that is already open
    Flyout* pActive = Flyout::GetActiveFlyout();
    if ((pActive != nullptr) && (pActive->GetAnchor() == pButton)) {
        pActive->Dismiss();
        return;
    }

    //Collect names and display texts of contained items
    std::vector<std::string> itemNames;
    std::vector<std::string> itemTexts;
    for (Control* pItem : m_hiddenItems) {
        if (!IsChildControl(pItem)) {
            continue;
        }
        std::string strText;
        Label* pLabel = dynamic_cast<Label*>(pItem);
        if (pLabel != nullptr) {
            strText = pLabel->GetText();
        }
        if (strText.empty()) {
            strText = pItem->GetToolTipText();
        }
        if (strText.empty()) {
            strText = pItem->GetName();
        }
        itemNames.push_back(pItem->GetName().c_str());
        itemTexts.push_back(strText.c_str());
    }
    if (itemNames.empty()) {
        return;
    }

    //Dynamically generate flyout content (XML text)
    const int32_t nWidthDip = kOverflowFlyoutWidthDip;
    const int32_t nItemHeightDip = kOverflowFlyoutItemHeightDip;
    const int32_t nPaddingDip = kOverflowFlyoutPaddingDip;
    const int32_t nHeightDip = (int32_t)itemTexts.size() * nItemHeightDip + nPaddingDip * 2;

    std::string xml;
    xml += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
    xml += "<Window size=\"";
    xml += StringUtil::Int32ToString(nWidthDip);
    xml += ",";
    xml += StringUtil::Int32ToString(nHeightDip);
    xml += "\"";
    xml += " class=\"popup_window\"";
    xml += " icon=\"public/caption/logo.ico\">";
    xml += "<VBox bkcolor=\"bg_menu\" width=\"";
    xml += StringUtil::Int32ToString(nWidthDip);
    xml += "\" height=\"auto\" padding=\"";
    xml += StringUtil::Int32ToString(nPaddingDip);
    xml += ",";
    xml += StringUtil::Int32ToString(nPaddingDip);
    xml += ",";
    xml += StringUtil::Int32ToString(nPaddingDip);
    xml += ",";
    xml += StringUtil::Int32ToString(nPaddingDip);
    xml += "\">";
    for (size_t nIndex = 0; nIndex < itemTexts.size(); ++nIndex) {
        xml += "<Button name=\"ovf_";
        xml += StringUtil::Int32ToString((int32_t)nIndex);
        xml += "\" text=\"";
        xml += EscapeXmlText(itemTexts[nIndex]);
        xml += "\" width=\"stretch\" height=\"";
        xml += StringUtil::Int32ToString(nItemHeightDip);
        xml += "\" text_align=\"left,vcenter\" text_padding=\"12,0,0,0\"";
        xml += " normal_text_color=\"text_default\" hot_text_color=\"color_accent\"";
        xml += " cursor_type=\"hand\"/>";
    }
    xml += "</VBox></Window>";

    Flyout* pFlyout = new Flyout(pWindow);
    pFlyout->SetSkinFolder(pWindow->GetResourcePath().ToString());
    if (!pFlyout->ShowAt(pButton, xml, Flyout::Placement::BottomEnd)) {
        //On creation failure, ShowAt has already destroyed the object internally
        return;
    }

    //Bind click events for each list item
    std::weak_ptr<WeakFlag> toolbarFlag = GetWeakFlag();
    for (size_t nIndex = 0; nIndex < itemNames.size(); ++nIndex) {
        std::string strItemControlName = "ovf_" + StringUtil::Int32ToString((int32_t)nIndex);
        Button* pItemButton = dynamic_cast<Button*>(pFlyout->FindControl(strItemControlName));
        if (pItemButton == nullptr) {
            continue;
        }
        std::string strItemName = itemNames[nIndex];
        pItemButton->AttachClick([this, toolbarFlag, strItemName, pFlyout](const EventArgs& /*args*/) {
            if (!toolbarFlag.expired()) {
                //Use the same callbacks as clicking a tool item directly: checkable items toggle their selected state and dispatch the check change
                ActivateTool(FindTool(strItemName));
                FireOverflowItemActivated(strItemName);
            }
            pFlyout->Dismiss();
            return true;
            });
    }
}

void ToolBar::FireOverflowItemActivated(const std::string& itemName)
{
    std::vector<OverflowItemActivatedEvent> callbackList(m_callbackList);
    for (const OverflowItemActivatedEvent& callback : callbackList) {
        if (callback != nullptr) {
            callback(itemName);
        }
    }
}

} // namespace ui
