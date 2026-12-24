#include "dui/Core/PlaceHolder.h"
#include "dui/Box/ScrollBox.h"
#include "dui/Core/Window.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{

PlaceHolder::PlaceHolder(Window* pWindow) :
    m_pWindow(pWindow),
    m_pParent(nullptr),
    m_horAlignType(HorAlignType::kAlignLeft),
    m_verAlignType(VerAlignType::kAlignTop),
    m_bFloat(false),
    m_bVisible(true),
    m_bAncestorVisible(true),
    m_bEnabled(true),
    m_bAncestorEnabled(true),
    m_bMouseEnabled(true),
    m_bKeyboardEnabled(true),
    m_bIsArranged(true),
    m_bClip(true),
    m_bEnableControlPadding(true),
    m_bInited(false),
    m_bReEstimateSize(true),
    m_pEstResult(nullptr)
{
    // The height and width values of the control are set to stretch by default
    m_cxyFixed.cx.SetStretch();
    m_cxyFixed.cy.SetStretch();
}

PlaceHolder::~PlaceHolder()
{
}

PlaceHolder::TPlaceHolderData::TPlaceHolderData():
    m_cxyMin(0, 0),
    m_cxyMax(INT32_MAX, INT32_MAX),
    m_uiFloatPos(INT32_MIN, INT32_MIN),
    m_bKeepFloatPos(false),
    m_rowSpan(1),
    m_colSpan(1)
{
}

std::string PlaceHolder::GetType() const { return "PlaceHolder"; }

void PlaceHolder::CheckPlaceHolderData()
{
    if (m_pData == nullptr) {
        m_pData = std::make_unique<TPlaceHolderData>();
    }
}

ui::Box* PlaceHolder::GetAncestor(const std::string& strName)
{
    Box* pAncestor = GetParent();
    while ((pAncestor != nullptr) && !pAncestor->IsNameEquals(strName)) {
        pAncestor = pAncestor->GetParent();
    }
    return pAncestor;
}

std::string PlaceHolder::GetUTF8Name() const
{
    std::string strOut = StringConvert::TToUTF8(GetName());
    return strOut;
}

std::string PlaceHolder::GetName() const
{ 
    return m_sName.c_str();
}

bool PlaceHolder::IsNameEquals(const std::string& name) const
{
    return StringUtil::StringCompare(m_sName.c_str(), name.c_str()) == 0;
}

bool PlaceHolder::HasName() const
{
    return !m_sName.empty();
}

void PlaceHolder::SetName(const std::string& strName)
{
    m_sName = strName;
}

void PlaceHolder::SetUTF8Name(const std::string& strName)
{
    std::string strOut = StringConvert::UTF8ToT(strName);
    SetName(strOut);
}

void PlaceHolder::SetParent(Box* pParent)
{
    m_pParent = pParent;
}

void PlaceHolder::SetWindow(Window* pWindow)
{
    m_pWindow = pWindow;
}

void PlaceHolder::Init()
{
    if (!m_bInited) {
        OnInit();
        m_bInited = true;
    }
}

bool PlaceHolder::IsInited() const
{
    return m_bInited;
}

void PlaceHolder::OnInit()
{
    m_bInited = true;
}

void PlaceHolder::SetVisible(bool bVisible)
{
    bool bOldVisible = IsVisible();
    m_bVisible = bVisible;
    bool bChanged = (bOldVisible != IsVisible());
    OnSetVisible(bChanged);
}

bool PlaceHolder::IsVisible() const
{
    return m_bVisible && m_bAncestorVisible && IsVisibleInternal();
}

void PlaceHolder::SetAncestorVisible(bool bAncestorVisible)
{
    bool bOldVisible = IsVisible();
    m_bAncestorVisible = bAncestorVisible;
    bool bChanged = (bOldVisible != IsVisible());
    OnSetVisible(bChanged);
}

bool PlaceHolder::IsAncestorVisible() const
{
    return m_bAncestorVisible;
}

void PlaceHolder::SetEnabled(bool bEnable)
{
    bool bOldEnabled = IsEnabled();
    m_bEnabled = bEnable;
    bool bChanged = (bOldEnabled != IsEnabled());
    OnSetEnabled(bChanged);
}

bool PlaceHolder::IsEnabled() const
{
    return m_bEnabled && m_bAncestorEnabled;
}

bool PlaceHolder::IsAncestorEnabled() const
{
    return m_bAncestorEnabled;
}

void PlaceHolder::SetAncestorEnabled(bool bAncestorEnable)
{
    bool bOldEnabled = IsEnabled();
    m_bAncestorEnabled = bAncestorEnable;
    bool bChanged = (bOldEnabled != IsEnabled());
    OnSetEnabled(bChanged);
}

void PlaceHolder::SetMouseEnabled(bool bEnabled)
{
    bool bChanged = (m_bMouseEnabled != bEnabled);
    m_bMouseEnabled = bEnabled;
    OnSetMouseEnabled(bChanged);
}

void PlaceHolder::SetKeyboardEnabled(bool bEnabled)
{
    bool bChanged = (m_bKeyboardEnabled != bEnabled);
    m_bKeyboardEnabled = bEnabled;
    OnSetKeyboardEnabled(bChanged);
}

void PlaceHolder::SetFloat(bool bFloat)
{
    if (m_bFloat != bFloat) {
        m_bFloat = bFloat;
        ArrangeAncestor();
    }
}

const UiFixedSize& PlaceHolder::GetFixedSize() const
{
    return m_cxyFixed;
}

const UiFixedInt& PlaceHolder::GetFixedHeight() const
{ 
    return m_cxyFixed.cy; 
}

const UiFixedInt& PlaceHolder::GetFixedWidth() const
{ 
    return m_cxyFixed.cx; 
}

void PlaceHolder::SetFixedWidth(UiFixedInt cx, bool bArrange, bool bNeedDpiScale)
{
    if (!cx.IsValid()) {
        return;
    }
    if (bNeedDpiScale && cx.IsInt32()) {
        Dpi().ScaleInt(cx.value);
    }        

    if (m_cxyFixed.cx != cx) {
        m_cxyFixed.cx = cx;

        if (bArrange) {
            ArrangeAncestor();
        }
        else {
            SetReEstimateSize(true);
        }
    }
}

void PlaceHolder::SetFixedHeight(UiFixedInt cy, bool bArrange, bool bNeedDpiScale)
{
    if (!cy.IsValid()) {
        return;
    }

    if (bNeedDpiScale && cy.IsInt32()) {
        Dpi().ScaleInt(cy.value);
    }

    if (m_cxyFixed.cy != cy) {
        m_cxyFixed.cy = cy;

        if (bArrange) {
            ArrangeAncestor();
        }
        else {
            SetReEstimateSize(true);
        }
    }
}

bool PlaceHolder::IsReEstimateSize(const UiSize& szAvailable) const
{ 
    if (!m_bReEstimateSize && (m_pEstResult != nullptr) && szAvailable.Equals(m_pEstResult->m_szAvailable)) {
        return false;
    }
    return true;
}

void PlaceHolder::SetReEstimateSize(bool bReEstimateSize)
{
    m_bReEstimateSize = bReEstimateSize;
}

UiEstSize PlaceHolder::GetEstimateSize() const
{
    if (m_pEstResult != nullptr) {
        return m_pEstResult->m_szEstimateSize;
    }
    return UiEstSize();
}

void PlaceHolder::SetEstimateSize(const UiEstSize& szEstimateSize, const UiSize& szAvailable)
{
    if (m_pEstResult == nullptr) {
        m_pEstResult = std::make_unique<UiEstResult>();
    }
    m_pEstResult->m_szAvailable = szAvailable;
    m_pEstResult->m_szEstimateSize = szEstimateSize;
}

int32_t PlaceHolder::GetMinWidth() const
{
    if (m_pData != nullptr) {
        ASSERT(m_pData->m_cxyMin.cx >= 0);
        return m_pData->m_cxyMin.cx;
    }
    return 0;
}

void PlaceHolder::SetMinWidth(int32_t cx, bool bNeedDpiScale)
{
    ASSERT(cx >= 0);
    if (cx < 0) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(cx);
    }

    CheckPlaceHolderData();
    if (m_pData->m_cxyMin.cx == cx) {
        return;
    }
    m_pData->m_cxyMin.cx = cx;
    if (!m_bFloat) {
        ArrangeAncestor();
    }
    else {
        Arrange();
    }
}

int32_t PlaceHolder::GetMaxWidth() const
{
    if (m_pData != nullptr) {
        ASSERT(m_pData->m_cxyMax.cx >= 0);
        ASSERT(m_pData->m_cxyMax.cx >= m_pData->m_cxyMin.cx);
        if (m_pData->m_cxyMax.cx >= m_pData->m_cxyMin.cx) {            
            return m_pData->m_cxyMax.cx;
        }
    }
    return INT32_MAX;// Return the default value
}

void PlaceHolder::SetMaxWidth(int32_t cx, bool bNeedDpiScale)
{
    ASSERT(cx >= 0);
    if (cx < 0) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(cx);
    }
    CheckPlaceHolderData();
    if (m_pData->m_cxyMax.cx == cx) {
        return;
    }

    m_pData->m_cxyMax.cx = cx;
    if (!m_bFloat) {
        ArrangeAncestor();
    }
    else {
        Arrange();
    }
}
int32_t PlaceHolder::GetMinHeight() const
{
    if (m_pData != nullptr) {
        ASSERT(m_pData->m_cxyMin.cy >= 0);
        return m_pData->m_cxyMin.cy;
    }
    return 0;
}

void PlaceHolder::SetMinHeight(int32_t cy, bool bNeedDpiScale)
{
    ASSERT(cy >= 0);
    if (cy < 0) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(cy);
    }
    CheckPlaceHolderData();
    if (m_pData->m_cxyMin.cy == cy) {
        return;
    }
    m_pData->m_cxyMin.cy = cy;
    if (!m_bFloat) {
        ArrangeAncestor();
    }
    else {
        Arrange();
    }
}

int32_t PlaceHolder::GetMaxHeight() const
{
    if (m_pData != nullptr) {
        ASSERT(m_pData->m_cxyMax.cy >= 0);
        ASSERT(m_pData->m_cxyMax.cy >= m_pData->m_cxyMin.cy);
        if (m_pData->m_cxyMax.cy >= m_pData->m_cxyMin.cy) {
            return m_pData->m_cxyMax.cy;
        }
    }
    return INT32_MAX; // Return the default value
}

void PlaceHolder::SetMaxHeight(int32_t cy, bool bNeedDpiScale)
{
    ASSERT(cy >= 0);
    if (cy < 0) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(cy);
    }
    CheckPlaceHolderData();
    if (m_pData->m_cxyMax.cy == cy) {
        return;
    }

    m_pData->m_cxyMax.cy = cy;
    if (!m_bFloat) {
        ArrangeAncestor();
    }
    else {
        Arrange();
    }
}

void PlaceHolder::SetHorAlignType(HorAlignType horAlignType)
{
    if (m_horAlignType != horAlignType) {
        m_horAlignType = horAlignType;
        if (!m_bFloat) {
            ArrangeAncestor();
        }
        else {
            Arrange();
        }
    }
}

HorAlignType PlaceHolder::GetHorAlignType() const
{ 
    return m_horAlignType;
}

void PlaceHolder::SetVerAlignType(VerAlignType verAlignType)
{
    if (m_verAlignType != verAlignType) {
        m_verAlignType = verAlignType;
        if (!m_bFloat) {
            ArrangeAncestor();
        }
        else {
            Arrange();
        }
    }    
}

VerAlignType PlaceHolder::GetVerAlignType() const
{ 
    return m_verAlignType;
}

UiMargin PlaceHolder::GetMargin() const
{
    return UiMargin(m_rcMargin.left, m_rcMargin.top, m_rcMargin.right, m_rcMargin.bottom);
}

void PlaceHolder::SetMargin(UiMargin rcMargin, bool bNeedDpiScale)
{
    ASSERT((rcMargin.left >= 0) && (rcMargin.top >= 0) && (rcMargin.right >= 0) && (rcMargin.bottom >= 0));
    rcMargin.Validate();
    if (bNeedDpiScale) {
        Dpi().ScaleMargin(rcMargin);
    }
    if (rcMargin.left < 0) {
        rcMargin.left = 0;
    }
    if (rcMargin.top < 0) {
        rcMargin.top = 0;
    }
    if (rcMargin.right < 0) {
        rcMargin.right = 0;
    }
    if (rcMargin.bottom < 0) {
        rcMargin.bottom = 0;
    }

    if (!GetMargin().Equals(rcMargin)) {
        m_rcMargin.left = TruncateToUInt16(rcMargin.left);
        m_rcMargin.top = TruncateToUInt16(rcMargin.top);
        m_rcMargin.right = TruncateToUInt16(rcMargin.right);
        m_rcMargin.bottom = TruncateToUInt16(rcMargin.bottom);
        ArrangeAncestor();
    }
}

UiPadding PlaceHolder::GetPadding() const
{
    return UiPadding(m_rcPadding.left, m_rcPadding.top, m_rcPadding.right, m_rcPadding.bottom);
}

void PlaceHolder::SetPadding(UiPadding rcPadding, bool bNeedDpiScale /*= true*/)
{
    ASSERT((rcPadding.left >= 0) && (rcPadding.top >= 0) && (rcPadding.right >= 0) && (rcPadding.bottom >= 0));
    rcPadding.Validate();
    if (bNeedDpiScale) {
        Dpi().ScalePadding(rcPadding);
    }
    if (!GetPadding().Equals(rcPadding)) {
        m_rcPadding.left = TruncateToUInt16(rcPadding.left);
        m_rcPadding.top = TruncateToUInt16(rcPadding.top);
        m_rcPadding.right = TruncateToUInt16(rcPadding.right);
        m_rcPadding.bottom = TruncateToUInt16(rcPadding.bottom);
        if (!m_bFloat) {
            ArrangeAncestor();
        }
        else {
            Arrange();
        }
    }
}

void PlaceHolder::SetEnableControlPadding(bool bEnable)
{
    m_bEnableControlPadding = bEnable;
}

bool PlaceHolder::IsEnableControlPadding() const
{
    return m_bEnableControlPadding;
}

UiPadding PlaceHolder::GetControlPadding() const
{
    // When the control itself is prohibited from applying padding, return empty
    UiPadding rcPadding;
    if (IsEnableControlPadding()) {        
        rcPadding = GetPadding();
    }
    return rcPadding;
}

void PlaceHolder::Arrange()
{
    if (GetFixedWidth().IsAuto() || GetFixedHeight().IsAuto()) {
        ArrangeAncestor();
    }
    else {
        ArrangeSelf();
    }
}

void PlaceHolder::ArrangeAncestor()
{
    SetReEstimateSize(true);
    if ((m_pWindow == nullptr) || (m_pWindow->GetRoot() == nullptr)) {
        if (GetParent()) {
            GetParent()->ArrangeSelf();
        }
        else {
            ArrangeSelf();
        }
    }
    else {
        Control* parent = GetParent();
        while (parent && (parent->GetFixedWidth().IsAuto() || parent->GetFixedHeight().IsAuto())) {
            parent->SetReEstimateSize(true);
            parent = parent->GetParent();
        }
        if (parent) {
            parent->ArrangeSelf();
        }
        else {
            // It means the root has the AutoAdjustSize attribute
            m_pWindow->GetRoot()->ArrangeSelf();
        }
    }
}

void PlaceHolder::ArrangeSelf()
{
    if (!IsVisible()) {
        return;
    }
    SetReEstimateSize(true);
    SetArranged(true);
    Invalidate();

    if (m_pWindow != nullptr) {
        m_pWindow->SetArrange(true);
    }
}

void PlaceHolder::SetPos(UiRect rc)
{ 
    SetRect(rc);
}

void PlaceHolder::SetArranged(bool bArranged)
{ 
    m_bIsArranged = bArranged; 
}

void PlaceHolder::SetRect(const UiRect& rc)
{
    // All operations that adjust the rectangular area are ultimately set here
    m_uiRect = rc;
    if ((GetParent() != nullptr) && IsFloat()) {
        // For floating controls, the relative position and size with respect to the parent control need to be recorded
        UiRect rcParent = GetParent()->GetRect();

        CheckPlaceHolderData();
        m_pData->m_uiFloatPos.cx = rc.left - rcParent.left;
        m_pData->m_uiFloatPos.cy = rc.top - rcParent.top;
    }
    else {
        if (m_pData != nullptr) {
            m_pData->m_uiFloatPos = UiSize(INT32_MIN, INT32_MIN);
        }
    }
}

void PlaceHolder::SetRowSpan(int32_t rowSpan)
{
    ASSERT(rowSpan > 0);
    if (rowSpan > 0) {
        CheckPlaceHolderData();
        m_pData->m_rowSpan = ui::TruncateToInt16(rowSpan);
    }
}

int32_t PlaceHolder::GetRowSpan() const
{
    if (m_pData != nullptr) {
        return m_pData->m_rowSpan;
    }
    return 1;
}

void PlaceHolder::SetColumnSpan(int32_t colSpan)
{
    ASSERT(colSpan > 0);
    if (colSpan > 0) {
        CheckPlaceHolderData();
        m_pData->m_colSpan = ui::TruncateToInt16(colSpan);
    }
}

int32_t PlaceHolder::GetColumnSpan() const
{
    if (m_pData != nullptr) {
        return m_pData->m_colSpan;
    }
    return 1;
}

UiSize PlaceHolder::GetFloatPos() const
{
    if (IsFloat() && IsKeepFloatPos()) {
        if (m_pData != nullptr) {
            return m_pData->m_uiFloatPos;
        }
    }
    return UiSize(INT32_MIN, INT32_MIN);
}

void PlaceHolder::SetKeepFloatPos(bool bKeepFloatPos)
{
    CheckPlaceHolderData();
    m_pData->m_bKeepFloatPos = bKeepFloatPos;
}

bool PlaceHolder::IsKeepFloatPos() const
{
    if (m_pData != nullptr) {
        return m_pData->m_bKeepFloatPos;
    }
    return false;
}

void PlaceHolder::Invalidate()
{
    if (!IsVisible()) {
        return;
    }

    // If box-shadow is included, its drawing expansion area needs to be included
    UiRect rcInvalidate = GetBoxShadowExpandedRect(GetRect());
    if (!rcInvalidate.IsEmpty()) {
        ui::UiPoint scrollBoxOffset = GetScrollOffsetInScrollBox();
        rcInvalidate.Offset(-scrollBoxOffset.x, -scrollBoxOffset.y);
        if (m_pWindow != nullptr) {
            m_pWindow->Invalidate(rcInvalidate);
        }
    }
}

void PlaceHolder::InvalidateRect(const UiRect& rc)
{
    if (!IsVisible()) {
        return;
    }

    // If box-shadow is included, its drawing expansion area needs to be included
    UiRect rcInvalidate = GetBoxShadowExpandedRect(GetRect());
    if (!rc.IsEmpty()) {
        // Take the intersection
        rcInvalidate.Intersect(rc);
    }
    if (!rcInvalidate.IsEmpty()) {
        ui::UiPoint scrollBoxOffset = GetScrollOffsetInScrollBox();
        rcInvalidate.Offset(-scrollBoxOffset.x, -scrollBoxOffset.y);
        if (m_pWindow != nullptr) {
            m_pWindow->Invalidate(rcInvalidate);
        }
    }
}

UiRect PlaceHolder::GetBoxShadowExpandedRect(const UiRect& rc) const
{
    return rc;
}

void PlaceHolder::RelayoutOrRedraw()
{
    if ((GetFixedWidth().IsAuto()) || (GetFixedHeight().IsAuto())) {
        // If the width/height of the current control is AUTO, the parent control Box needs to re-arrange the layout (generally called when layout changes may occur); after re-arrangement, a redraw will be performed
        ArrangeAncestor();
    }
    else {
        // Only redraw
        Invalidate();
    }
}

UiPoint PlaceHolder::GetScrollOffsetInScrollBox() const
{
    UiPoint scrollPos;
    Control* parent = GetParent();
    while (parent != nullptr) {
        ScrollBox* pScrollBox = dynamic_cast<ScrollBox*>(parent);
        if ((pScrollBox != nullptr) &&
            (pScrollBox->IsVScrollBarValid() || pScrollBox->IsHScrollBarValid())) {
            // This parent control is a ScrollBox, and the parent control has a horizontal scroll bar or a vertical scroll bar
            if (IsFloat() && (pScrollBox == GetParent())) {
                // The current control is floating and the parent control is a ScrollBox; it is not counted in the statistics
            }
            else {
                const UiSize childScrollOffset = pScrollBox->GetScrollOffsetForChild(this);
                scrollPos.x += childScrollOffset.cx;
                scrollPos.y += childScrollOffset.cy;
            }
        }
        parent = parent->GetParent();
    }
    return scrollPos;
}

bool PlaceHolder::IsControlRelated(const PlaceHolder* pAncestor, const PlaceHolder* pChild)
{
    while ((pChild != nullptr) && (pChild != pAncestor)) {
        pChild = pChild->GetParent();
    }
    return pChild != nullptr;
}

const DpiManager& PlaceHolder::Dpi() const
{
    return (m_pWindow != nullptr) ? m_pWindow->Dpi() : GlobalManager::Instance().Dpi();
}

UiSize64 PlaceHolder::GetScrollOffsetInScrollBox64() const
{
    UiSize64 scrollPos;
    Control* parent = GetParent();
    while (parent != nullptr) {
        if (parent->IsScrollBox()) {
            ScrollBox* pScrollBox = static_cast<ScrollBox*>(parent);
            if (pScrollBox->IsVScrollBarValid() || pScrollBox->IsHScrollBarValid()) {
                if (!(IsFloat() && (pScrollBox == GetParent()))) {
                    const UiSize64 childOffset = pScrollBox->GetScrollOffset64ForChild(this);
                    scrollPos.cx += childOffset.cx;
                    scrollPos.cy += childOffset.cy;
                }
            }
        }
        parent = parent->GetParent();
    }
    return scrollPos;
}

std::string PlaceHolder::GetExpandVarStrings(const std::string& varValue) const
{
    // DUI does not currently have the upstream variable-expansion table;
    // keep the value unchanged instead of dropping configuration text.
    return varValue;
}

}
