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
    m_pEstResult(nullptr),
    m_bEnableVars(true)
{
    //Height and width values of the control; default to stretch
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

const ui::Box* PlaceHolder::GetAncestor(const std::string& strName) const
{
    const Box* pAncestor = GetParent();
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
    if (m_pData != nullptr) {
        return m_pData->m_sName.c_str();
    }
    return std::string();
}

bool PlaceHolder::IsNameEquals(const std::string& name) const
{
    if (m_pData == nullptr) {
        return name.empty();
    }
    return StringUtil::StringCompare(m_pData->m_sName.c_str(), name.c_str()) == 0;
}

bool PlaceHolder::HasName() const
{
    return (m_pData != nullptr) && !m_pData->m_sName.empty();
}

void PlaceHolder::SetName(const std::string& strName)
{
    if (strName.empty()) {
        //When the name is empty, only clear the existing name (do not create data)
        if (m_pData != nullptr) {
            m_pData->m_sName.clear();
        }
        return;
    }
    CheckPlaceHolderData();
    m_pData->m_sName = strName;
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
    ASSERT(cx.IsValid());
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
    ASSERT(cy.IsValid());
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

    if ((GetMinWidth() == cx) && (GetMaxWidth() >= cx)) {
        //Return directly when the value is unchanged and the min <= max invariant is not broken, avoiding data allocation for default values
        return;
    }
    CheckPlaceHolderData();
    m_pData->m_cxyMin.cx = cx;
    if (m_pData->m_cxyMax.cx < cx) {
        //When minimum width exceeds maximum width, both converge synchronously to the same value:
        //ensuring min <= max always holds and the result is independent of the SetMinWidth/SetMaxWidth call order
        m_pData->m_cxyMax.cx = cx;
    }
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
        //Defensive check: max < min should not occur normally; when internal state is abnormal, use min to avoid undefined behavior in downstream std::clamp
        return m_pData->m_cxyMin.cx;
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
    if ((GetMaxWidth() == cx) && (GetMinWidth() <= cx)) {
        //Return directly when the value is unchanged and the min <= max invariant is not broken, avoiding data allocation for default values
        return;
    }
    CheckPlaceHolderData();
    m_pData->m_cxyMax.cx = cx;
    if (m_pData->m_cxyMin.cx > cx) {
        //When maximum width is less than minimum width, both converge synchronously to the same value:
        //ensuring min <= max always holds and the result is independent of the SetMinWidth/SetMaxWidth call order
        m_pData->m_cxyMin.cx = cx;
    }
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
    if ((GetMinHeight() == cy) && (GetMaxHeight() >= cy)) {
        //Return directly when the value is unchanged and the min <= max invariant is not broken, avoiding data allocation for default values
        return;
    }
    CheckPlaceHolderData();
    m_pData->m_cxyMin.cy = cy;
    if (m_pData->m_cxyMax.cy < cy) {
        //When minimum height exceeds maximum height, both converge synchronously to the same value:
        //ensuring min <= max always holds and the result is independent of the SetMinHeight/SetMaxHeight call order
        m_pData->m_cxyMax.cy = cy;
    }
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
        //Defensive check: max < min should not occur normally; when internal state is abnormal, use min to avoid undefined behavior in downstream std::clamp
        return m_pData->m_cxyMin.cy;
    }
    return INT32_MAX; //Return the default value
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
    if ((GetMaxHeight() == cy) && (GetMinHeight() <= cy)) {
        //Return directly when the value is unchanged and the min <= max invariant is not broken, avoiding data allocation for default values
        return;
    }
    CheckPlaceHolderData();
    m_pData->m_cxyMax.cy = cy;
    if (m_pData->m_cxyMin.cy > cy) {
        //When maximum height is less than minimum height, both converge synchronously to the same value:
        //ensuring min <= max always holds and the result is independent of the SetMinHeight/SetMaxHeight call order
        m_pData->m_cxyMin.cy = cy;
    }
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
    if (m_bEnableControlPadding == bEnable) {
        return;
    }
    m_bEnableControlPadding = bEnable;
    //This attribute determines whether padding is applied to internal child controls; re-layout is needed when it changes
    if (!m_bFloat) {
        ArrangeAncestor();
    }
    else {
        Arrange();
    }
}

bool PlaceHolder::IsEnableControlPadding() const
{
    return m_bEnableControlPadding;
}

UiPadding PlaceHolder::GetControlPadding() const
{
    //Return empty when the control itself is disallowed from applying padding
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
            //The root has the AutoAdjustSize attribute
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
    //All operations that adjust the rect area ultimately set it here
    m_uiRect = rc;
    if ((GetParent() != nullptr) && IsFloat()) {
        //For float controls, the position and size relative to the parent control must be recorded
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
        const int32_t nNewSpan = ui::TruncateToInt16(rowSpan);
        if (GetRowSpan() == nNewSpan) {
            return;
        }
        CheckPlaceHolderData();
        m_pData->m_rowSpan = ui::TruncateToInt16(nNewSpan);
        //After the number of merged cells changes, GridLayout needs to recalculate row and column sizes
        if (!m_bFloat) {
            ArrangeAncestor();
        }
        else {
            Arrange();
        }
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
        const int32_t nNewSpan = ui::TruncateToInt16(colSpan);
        if (GetColumnSpan() == nNewSpan) {
            return;
        }
        CheckPlaceHolderData();
        m_pData->m_colSpan = ui::TruncateToInt16(nNewSpan);
        //After the number of merged cells changes, GridLayout needs to recalculate row and column sizes
        if (!m_bFloat) {
            ArrangeAncestor();
        }
        else {
            Arrange();
        }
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

    //If a box-shadow is present, its expanded drawing region must also be included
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

    //If a box-shadow is present, its expanded drawing region must also be included
    UiRect rcInvalidate = GetBoxShadowExpandedRect(GetRect());
    if (!rc.IsEmpty()) {
        //Take intersection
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
        //If the current control has any AUTO width or height, the parent Box needs to re-layout (typically called when layout may change); redraw occurs after re-layout
        ArrangeAncestor();
    }
    else {
        //Only redraw
        Invalidate();
    }
}

UiPoint PlaceHolder::GetScrollOffsetInScrollBox() const
{
    UiPoint scrollPos;
    Control* parent = GetParent();
    while (parent != nullptr) {
        //Note: IsScrollBox() is used here to avoid the performance overhead of dynamic_cast (RTTI) on hot paths such as redraw and layout
        if (parent->IsScrollBox()) {
            //Defensive check: confirm the type check matches the actual inheritance to avoid static_cast to the wrong type (this assertion is not compiled in Release builds)
            ASSERT(dynamic_cast<ScrollBox*>(parent) != nullptr);
            ScrollBox* pScrollBox = static_cast<ScrollBox*>(parent);
            if (pScrollBox->IsVScrollBarValid() || pScrollBox->IsHScrollBarValid()) {
                //This parent is a ScrollBox and has a horizontal or vertical scrollbar
                if (IsFloat() && (pScrollBox == GetParent())) {
                    //The current control is float and its parent is a ScrollBox; it is not counted
                }
                else {
                    const UiSize childScrollOffset = pScrollBox->GetScrollOffsetForChild(this);
                    scrollPos.x += childScrollOffset.cx;
                    scrollPos.y += childScrollOffset.cy;
                }
            }
        }
        parent = parent->GetParent();
    }
    return scrollPos;
}

UiSize64 PlaceHolder::GetScrollOffsetInScrollBox64() const
{
    UiSize64 scrollPos;
    Control* parent = GetParent();
    while (parent != nullptr) {
        //Note: IsScrollBox() is used here to avoid the performance overhead of dynamic_cast (RTTI) on hot paths such as redraw and layout
        if (parent->IsScrollBox()) {
            //Defensive check: confirm the type check matches the actual inheritance to avoid static_cast to the wrong type (this assertion is not compiled in Release builds)
            ASSERT(dynamic_cast<ScrollBox*>(parent) != nullptr);
            ScrollBox* pScrollBox = static_cast<ScrollBox*>(parent);
            if (pScrollBox->IsVScrollBarValid() || pScrollBox->IsHScrollBarValid()) {
                //This parent is a ScrollBox and has a horizontal or vertical scrollbar
                if (IsFloat() && (pScrollBox == GetParent())) {
                    //The current control is float and its parent is a ScrollBox; it is not counted
                }
                else {
                    //Note: keep the same semantics as the 32-bit version by using GetScrollOffset64ForChild,
                    //so ScrollBox subclasses (such as frozen columns) can override offsets for different child controls
                    const UiSize64 childScrollOffset = pScrollBox->GetScrollOffset64ForChild(this);
                    scrollPos.cx += childScrollOffset.cx;
                    scrollPos.cy += childScrollOffset.cy;
                }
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

void PlaceHolder::SetEnableVars(bool bEnableVars)
{
    m_bEnableVars = bEnableVars;
}

bool PlaceHolder::IsEnableVars() const
{
    return m_bEnableVars;
}

std::string& PlaceHolder::ExpandVarStrings(std::string& varValue) const
{
    if (IsEnableVars()) {
        GlobalManager::Instance().ExpandVarStrings(varValue);
    }
    return varValue;
}

std::string PlaceHolder::GetExpandVarStrings(const std::string& varValue) const
{
    if (IsEnableVars()) {
        return GlobalManager::Instance().GetExpandVarStrings(varValue);
    }
    return varValue;
}

}
