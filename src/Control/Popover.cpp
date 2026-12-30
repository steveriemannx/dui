#include "dui/Control/Popover.h"
#include "dui/Control/Flyout.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/Callback.h"
#include "dui/Core/DpiManager.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>

namespace ui
{

namespace
{
/** Normalize placement side string: ignore case, underscores and hyphens ("top_left"/"topLeft" are both equivalent to "topleft")
*/
std::string NormalizePlacement(const std::string& strValue)
{
    std::string strResult = StringUtil::MakeLowerString(strValue);
    StringUtil::ReplaceAll("_", "", strResult);
    StringUtil::ReplaceAll("-", "", strResult);
    return strResult;
}

/** Parse the placement attribute in XML (falls back to top-center when unrecognized)
*/
PopoverPlacement ParsePlacement(const std::string& strValue)
{
    const std::string strPos = NormalizePlacement(strValue);
    if (strPos == "topleft") {
        return PopoverPlacement::kTopLeft;
    }
    if (strPos == "topright") {
        return PopoverPlacement::kTopRight;
    }
    if (strPos == "bottom") {
        return PopoverPlacement::kBottom;
    }
    if (strPos == "bottomleft") {
        return PopoverPlacement::kBottomLeft;
    }
    if (strPos == "bottomright") {
        return PopoverPlacement::kBottomRight;
    }
    if (strPos == "left") {
        return PopoverPlacement::kLeft;
    }
    if (strPos == "lefttop") {
        return PopoverPlacement::kLeftTop;
    }
    if (strPos == "leftbottom") {
        return PopoverPlacement::kLeftBottom;
    }
    if (strPos == "right") {
        return PopoverPlacement::kRight;
    }
    if (strPos == "righttop") {
        return PopoverPlacement::kRightTop;
    }
    if (strPos == "rightbottom") {
        return PopoverPlacement::kRightBottom;
    }
    return PopoverPlacement::kTop;
}

/** Parse the trigger attribute in XML (case-insensitive; falls back to click trigger when unrecognized)
*/
PopoverTrigger ParseTrigger(const std::string& strValue)
{
    const std::string strTrigger = StringUtil::MakeLowerString(strValue);
    if (strTrigger == "hover") {
        return PopoverTrigger::kHover;
    }
    if (strTrigger == "focus") {
        return PopoverTrigger::kFocus;
    }
    if (strTrigger == "manual") {
        return PopoverTrigger::kManual;
    }
    return PopoverTrigger::kClick;
}

/** Map Popover placement to Flyout placement (Popover's 12 placements are carried by Flyout's 12 placements)
*/
Flyout::Placement ToFlyoutPlacement(PopoverPlacement placement)
{
    switch (placement) {
    case PopoverPlacement::kTop:         return Flyout::Placement::TopCenter;
    case PopoverPlacement::kTopLeft:     return Flyout::Placement::Top;
    case PopoverPlacement::kTopRight:    return Flyout::Placement::TopEnd;
    case PopoverPlacement::kBottom:      return Flyout::Placement::BottomCenter;
    case PopoverPlacement::kBottomLeft:  return Flyout::Placement::Bottom;
    case PopoverPlacement::kBottomRight: return Flyout::Placement::BottomEnd;
    case PopoverPlacement::kLeft:        return Flyout::Placement::LeftCenter;
    case PopoverPlacement::kLeftTop:     return Flyout::Placement::Left;
    case PopoverPlacement::kLeftBottom:  return Flyout::Placement::LeftEnd;
    case PopoverPlacement::kRight:       return Flyout::Placement::RightCenter;
    case PopoverPlacement::kRightTop:    return Flyout::Placement::Right;
    case PopoverPlacement::kRightBottom: return Flyout::Placement::RightEnd;
    default:                             return Flyout::Placement::TopCenter;
    }
}

/** Reverse-map Flyout placement to Popover placement (used to rebuild the card by "actual placement" so the arrow direction matches the card position)
*/
PopoverPlacement FromFlyoutPlacement(Flyout::Placement placement)
{
    switch (placement) {
    case Flyout::Placement::Top:          return PopoverPlacement::kTopLeft;
    case Flyout::Placement::TopEnd:       return PopoverPlacement::kTopRight;
    case Flyout::Placement::TopCenter:    return PopoverPlacement::kTop;
    case Flyout::Placement::Bottom:       return PopoverPlacement::kBottomLeft;
    case Flyout::Placement::BottomEnd:    return PopoverPlacement::kBottomRight;
    case Flyout::Placement::BottomCenter: return PopoverPlacement::kBottom;
    case Flyout::Placement::Left:         return PopoverPlacement::kLeftTop;
    case Flyout::Placement::LeftEnd:      return PopoverPlacement::kLeftBottom;
    case Flyout::Placement::LeftCenter:   return PopoverPlacement::kLeft;
    case Flyout::Placement::Right:        return PopoverPlacement::kRightTop;
    case Flyout::Placement::RightEnd:     return PopoverPlacement::kRightBottom;
    case Flyout::Placement::RightCenter:  return PopoverPlacement::kRight;
    default:                              return PopoverPlacement::kTop;
    }
}

/** Side of the card relative to the anchor (four directions; alignment within the same side does not affect arrow direction)
*/
enum class PopoverSide : uint8_t
{
    kTop = 0,       //Card is above the anchor; arrow points down
    kBottom = 1,    //Card is below the anchor; arrow points up
    kLeft = 2,      //Card is left of the anchor; arrow points right
    kRight = 3      //Card is right of the anchor; arrow points left
};

/** Get the side containing the placement (top/bottom/left/right)
*/
PopoverSide GetPlacementSide(PopoverPlacement placement)
{
    switch (placement) {
    case PopoverPlacement::kTop:
    case PopoverPlacement::kTopLeft:
    case PopoverPlacement::kTopRight:
        return PopoverSide::kTop;
    case PopoverPlacement::kBottom:
    case PopoverPlacement::kBottomLeft:
    case PopoverPlacement::kBottomRight:
        return PopoverSide::kBottom;
    case PopoverPlacement::kLeft:
    case PopoverPlacement::kLeftTop:
    case PopoverPlacement::kLeftBottom:
        return PopoverSide::kLeft;
    default:
        return PopoverSide::kRight;
    }
}

/** Arrow head size and minimum margin (logical values not DPI-scaled)
*/
const int32_t kArrowLength = 16;            //Length of the arrow along the card edge
const int32_t kArrowDepth = 8;              //Depth of the arrow perpendicular to the card edge (length of the tip extending beyond the card edge)
const int32_t kArrowOverlap = 1;            //Length by which the arrow overlaps the card edge (covers the card border so the border does not cross the arrow)
const int32_t kArrowMinEdgeMargin = 12;     //Minimum distance from the arrow to the adjacent card edge when the card has no rounded corners (logical value)

/** Width of the arrow band reserved on the arrow side of the card (logical value, matching kArrowDepth)
*   The card is inset on this side by this amount so the main edge of the window shadow aligns with the card edge (see the shadow configuration in BuildCardXml)
*/
const int32_t kArrowBand = kArrowDepth;

/** Clamp the arrow offset along the card edge to the valid range (offset is the distance from the arrow start edge relative to the card start edge)
* @param [in] nOffset Desired offset (pointing to the anchor center)
* @param [in] nCardLength Length of the card along the arrow direction
* @param [in] nArrowLength Length of the arrow along the card edge
* @param [in] nMinMargin Minimum distance from the arrow to the adjacent card edge (to avoid the card rounded corners)
* @return Returns the clamped offset
*/
int32_t ClampArrowOffset(int32_t nOffset, int32_t nCardLength, int32_t nArrowLength, int32_t nMinMargin)
{
    const int32_t nMaxOffset = nCardLength - nArrowLength - nMinMargin;
    if (nMaxOffset <= nMinMargin) {
        //Card is too narrow (available range is empty): center the arrow
        return std::max(0, (nCardLength - nArrowLength) / 2);
    }
    return std::max(nMinMargin, std::min(nOffset, nMaxOffset));
}
} // namespace

Popover::Popover(Window* pWindow) :
    BaseClass(pWindow)
{
}

Popover::~Popover()
{
    //Do not dispatch events externally during destruction; still close any open card to avoid leaving an overlay without an anchor
    m_bDestroying = true;
    CancelAllTasks();
    Flyout* pFlyout = GetOpenFlyout();
    if (pFlyout != nullptr) {
        pFlyout->Dismiss();
    }
    m_bOpen = false;
}

std::string Popover::GetType() const
{
    return DUI_CTR_POPOVER;
}

void Popover::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "title") {
        SetTitle(strValue);
    }
    else if ((strName == "title_id") || (strName == "titleid")) {
        SetTitleId(strValue);
    }
    else if (strName == "content") {
        SetContent(strValue);
    }
    else if ((strName == "content_id") || (strName == "contentid")) {
        SetContentId(strValue);
    }
    else if ((strName == "content_xml") || (strName == "contentxml")) {
        SetContentXml(strValue);
    }
    else if (strName == "trigger") {
        SetTrigger(ParseTrigger(strValue));
    }
    else if (strName == "placement") {
        SetPlacement(ParsePlacement(strValue));
    }
    else if (strName == "gap") {
        SetGap(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if ((strName == "card_width") || (strName == "cardwidth")) {
        SetCardWidth(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "arrow") {
        SetArrow(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "auto_dismiss") || (strName == "autodismiss")) {
        SetAutoDismiss(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "hover_delay") || (strName == "hoverdelay")) {
        SetHoverDelay(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if ((strName == "close_delay") || (strName == "closedelay")) {
        SetCloseDelay(StringUtil::StringToInt32(strValue.c_str()));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void Popover::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    //Card content is generated when opened; after a language change the old card text becomes stale, so close it directly and let the next open rebuild in the new language
    Hide();
}

void Popover::SetTitle(const std::string& strTitle)
{
    //Title changes only affect the next open: an already open card keeps its content to avoid flicker
    m_strTitle = strTitle;
}

std::string Popover::GetTitle() const
{
    if (!m_strTitleId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strTitleId.c_str());
    }
    return m_strTitle;
}

void Popover::SetTitleId(const std::string& strTitleId)
{
    m_strTitleId = strTitleId;
}

void Popover::SetContent(const std::string& strContent)
{
    m_strContent = strContent;
}

std::string Popover::GetContent() const
{
    if (!m_strContentId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strContentId.c_str());
    }
    return m_strContent;
}

void Popover::SetContentId(const std::string& strContentId)
{
    m_strContentId = strContentId;
}

void Popover::SetContentXml(const std::string& strContentXml)
{
    m_strContentXml = strContentXml;
}

void Popover::SetTrigger(PopoverTrigger trigger)
{
    m_trigger = trigger;
}

void Popover::SetPlacement(PopoverPlacement placement)
{
    m_placement = placement;
}

void Popover::SetGap(int32_t nGap)
{
    m_nGap = std::max(0, nGap);
}

void Popover::SetCardWidth(int32_t nWidth)
{
    m_nCardWidth = std::max(120, nWidth);
}

void Popover::SetArrow(bool bArrow)
{
    //The arrow affects the card XML structure; an already shown card stays as is and takes effect on the next open
    m_bArrow = bArrow;
}

void Popover::SetAutoDismiss(bool bAutoDismiss)
{
    m_bAutoDismiss = bAutoDismiss;
    m_bAutoDismissDefined = true;
}

void Popover::SetHoverDelay(int32_t nDelayMs)
{
    m_nHoverDelayMs = std::max(0, nDelayMs);
}

void Popover::SetCloseDelay(int32_t nDelayMs)
{
    m_nCloseDelayMs = std::max(0, nDelayMs);
}

void Popover::Show()
{
    if (m_bOpen || !IsEnabled() || !IsMouseEnabled() || !IsVisible()) {
        return;
    }
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return;
    }

    //This control keeps only one card at a time
    Flyout* pActive = Flyout::GetActiveFlyout();
    if ((pActive != nullptr) && (pActive->GetAnchor() == this)) {
        return;
    }

    //Mark as open first to prevent reentrancy from Show during open callbacks
    m_bOpen = true;

    //With manual (controlled) trigger, do not close on "click outside" by default: otherwise the card closes the instant the mouse presses an outside button,
    //and the state read in that button's Click event is already "closed", causing Toggle/rebuild-card logic to behave abnormally
    const bool bClickOutsideDismiss = m_bAutoDismiss &&
        (m_bAutoDismissDefined || (m_trigger != PopoverTrigger::kManual));

    //Create the card at the desired placement; if it is flipped to the other side of the anchor due to insufficient space, the displayed arrow points the wrong way,
    //so rebuild the card once using the "actual placement" and fix that placement (no more flipping), ensuring the arrow always points to the anchor
    PopoverPlacement placement = m_placement;
    bool bAllowFlip = true;
    for (int32_t nAttempt = 0; nAttempt < 2; ++nAttempt) {
        //Non-modal overlay; automatically deleted by the framework after closing; the caller does not need to free it
        Flyout* pFlyout = new Flyout(pWindow);
        pFlyout->SetGap(m_nGap);
        pFlyout->SetAutoDismiss(m_bAutoDismiss);
        pFlyout->SetClickOutsideDismiss(bClickOutsideDismiss);
        pFlyout->SetAllowFlip(bAllowFlip);
        //Follow anchor: when the scroll container scrolls (or the anchor shifts due to layout changes), the card repositions and the arrow tip keeps pointing at the anchor center;
        //when the anchor is scrolled out of the scroll area (no longer visible), the card window is temporarily hidden and automatically restored when scrolled back, avoiding pointing at an invisible control
        pFlyout->SetFollowAnchor(true);
        pFlyout->AttachClosed(UiBind(this, [this](Flyout::CloseReason reason) {
            OnFlyoutClosed(static_cast<int32_t>(reason));
            }, std::placeholders::_1));
        //After layout completes (before the first paint), align the arrow tip to the anchor center according to the card's actual layout rectangle:
        //must be registered before ShowAt to avoid missing positioning when the first-frame layout runs before the callback is registered
        pFlyout->AttachLayouted(UiBind(this, [this, pFlyout]() {
            PositionCardArrow(pFlyout);
        }));

        if (!pFlyout->ShowAt(this, BuildCardXml(placement), ToFlyoutPlacement(placement))) {
            //On creation failure ShowAt already destroyed the object; pFlyout must not be accessed again
            m_bOpen = false;
            return;
        }

        const PopoverPlacement actualPlacement = FromFlyoutPlacement(pFlyout->GetActualPlacement());
        if (m_bArrow && (nAttempt == 0) &&
            (GetPlacementSide(placement) != GetPlacementSide(actualPlacement))) {
            //A flip occurred: first close this overlay (close callbacks are ignored and do not change the open state), then rebuild at the actual placement
            m_bRebuilding = true;
            pFlyout->Dismiss();
            m_bRebuilding = false;
            placement = actualPlacement;
            bAllowFlip = false;
            continue;
        }

        InitializeCard(pFlyout);
        Invalidate();
        EmitOpenChanged(true, PopoverCloseReason::kManual);
        return;
    }
    m_bOpen = false;
}

void Popover::Hide()
{
    HideWithReason(PopoverCloseReason::kManual);
}

void Popover::HideWithReason(PopoverCloseReason reason)
{
    Flyout* pFlyout = GetOpenFlyout();
    if (pFlyout != nullptr) {
        //Store the close reason first: Dismiss() synchronously invokes OnFlyoutClosed, which retrieves it and dispatches it externally with the event
        m_pendingCloseReason = reason;
        m_bCloseReasonPending = true;
        pFlyout->Dismiss();
        //In the normal flow OnFlyoutClosed has cleared this flag; clean it up here as a fallback so it does not linger until the next close
        m_bCloseReasonPending = false;
        return;
    }
    if (m_bOpen) {
        //The overlay is already gone (e.g. replaced by another overlay); only sync state
        m_bOpen = false;
        m_bCloseReasonPending = false;
        CancelAllTasks();
        Invalidate();
    }
}

void Popover::Toggle()
{
    if (m_bOpen) {
        Hide();
    }
    else {
        Show();
    }
}

Window* Popover::GetCardWindow() const
{
    Flyout* pFlyout = GetOpenFlyout();
    return pFlyout;
}

Control* Popover::FindCardControl(const std::string& strName) const
{
    Window* pWindow = GetCardWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    return pWindow->FindControl(strName);
}

bool Popover::MouseEnter(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseEnter(msg);
    if (m_trigger == PopoverTrigger::kHover) {
        m_bHoverInside = true;
        CancelCloseTask();
        if (!m_bOpen && IsEnabled() && IsMouseEnabled() && IsVisible()) {
            ScheduleOpen();
        }
    }
    return bRet;
}

bool Popover::MouseLeave(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseLeave(msg);
    if (m_trigger == PopoverTrigger::kHover) {
        m_bHoverInside = false;
        CancelOpenTask();
        if (m_bOpen) {
            ScheduleCloseCheck();
        }
    }
    return bRet;
}

bool Popover::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    //Focus trigger: when the anchor is clicked, give the anchor keyboard focus; OnSetFocus opens the card
    if ((m_trigger == PopoverTrigger::kFocus) && !IsFocused() && IsEnabled() && IsMouseEnabled()) {
        SetFocus();
    }
    return bRet;
}

bool Popover::ButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonUp(msg);
    if (IsEnabled() && IsMouseEnabled() && IsPointInWithScrollOffset(msg.ptMouse)) {
        if (m_trigger == PopoverTrigger::kClick) {
            Toggle();
        }
        else if ((m_trigger == PopoverTrigger::kFocus) && !m_bOpen && IsFocused()) {
            //Focus trigger: clicking again while the anchor already holds keyboard focus will not trigger OnSetFocus (e.g. the card was previously closed due to clicking outside/Esc
            //or similar); in this case clicking the anchor should reopen the card
            Show();
        }
    }
    return bRet;
}

bool Popover::OnSetFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnSetFocus(msg);
    if ((m_trigger == PopoverTrigger::kFocus) && IsEnabled() && IsMouseEnabled()) {
        Show();
    }
    return bRet;
}

bool Popover::OnKillFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnKillFocus(msg);
    if (m_trigger == PopoverTrigger::kFocus) {
        Hide();
    }
    return bRet;
}

void Popover::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    if (!IsVisible()) {
        CancelAllTasks();
        Hide();
    }
}

Flyout* Popover::GetOpenFlyout() const
{
    Flyout* pFlyout = Flyout::GetActiveFlyout();
    if ((pFlyout != nullptr) && (pFlyout->GetAnchor() == this)) {
        return pFlyout;
    }
    return nullptr;
}

std::string Popover::EscapeXmlText(const std::string& strText)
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

std::string Popover::BuildCardBodyXml() const
{
    const bool bHasContent = !m_strContentXml.empty() || !m_strContent.empty() || !m_strContentId.empty();

    //Card content (title + body)
    std::string strCardBody;
    if (!m_strTitle.empty() || !m_strTitleId.empty()) {
        strCardBody += "<Label class=\"popover_title\"";
        if (!m_strTitleId.empty()) {
            strCardBody += " text_id=\"";
            strCardBody += EscapeXmlText(m_strTitleId);
            strCardBody += "\"";
        }
        else {
            strCardBody += " text=\"";
            strCardBody += EscapeXmlText(m_strTitle);
            strCardBody += "\"";
        }
        if (bHasContent) {
            strCardBody += " margin=\"0,0,0,6\"";
        }
        strCardBody += "/>";
    }

    if (!m_strContentXml.empty()) {
        //Rich content: the XML fragment provided by the caller is inserted into the card as-is
        strCardBody += m_strContentXml;
    }
    else if (!m_strContent.empty() || !m_strContentId.empty()) {
        strCardBody += "<Label class=\"popover_content\"";
        if (!m_strContentId.empty()) {
            strCardBody += " text_id=\"";
            strCardBody += EscapeXmlText(m_strContentId);
            strCardBody += "\"";
        }
        else {
            strCardBody += " text=\"";
            strCardBody += EscapeXmlText(m_strContent);
            strCardBody += "\"";
        }
        strCardBody += "/>";
    }
    return strCardBody;
}

std::string Popover::BuildCardXml(PopoverPlacement placement) const
{
    const int32_t nCardWidth = std::max(120, m_nCardWidth);
    //Card content is provided by a hook overridable by derived classes (default "title + body")
    const std::string strCardBody = BuildCardBodyXml();

    //Side of the card relative to the anchor: determines the arrow direction and the edge containing the "arrow band"
    const PopoverSide side = GetPlacementSide(placement);
    const bool bHorizontalSide = (side == PopoverSide::kTop) || (side == PopoverSide::kBottom);

    //When showing the arrow, inset the card by kArrowBand on the arrow side to form an "arrow band":
    //the main edge of the window shadow aligns with the card edge on that side (see the shadow_image selection below),
    //inside the arrow band only the shadow gradient is drawn; no solid white band appears and no hard-clipped boundary appears between it and the window shadow band
    std::string strCardMargin;
    if (m_bArrow) {
        const std::string strBand = StringUtil::Int32ToString(kArrowBand);
        switch (side) {
        case PopoverSide::kTop:
            //Card is above the anchor: arrow is on the card's bottom edge
            strCardMargin = "0,0,0," + strBand;
            break;
        case PopoverSide::kBottom:
            //Card is below the anchor: arrow is on the card's top edge
            strCardMargin = "0," + strBand + ",0,0";
            break;
        case PopoverSide::kLeft:
            //Card is left of the anchor: arrow is on the card's right edge
            strCardMargin = "0,0," + strBand + ",0";
            break;
        default:
            //Card is right of the anchor: arrow is on the card's left edge
            strCardMargin = strBand + ",0,0,0";
            break;
        }
    }

    //Shadow image: select the side-specific shadow image whose main shadow body is inset by kArrowBand on the arrow side (public/shadow/shadow_popover_arrow_*.svg),
    //so that during nine-slice drawing the main shadow edge lands exactly on the card edge (corner = shadow body margin + card corner radius 8):
    //then the arrow band retains only the shadow gradient; the solid fill of the shadow body is covered by the card,
    //so no solid white band appears and the shadow transitions continuously across the "arrow band + window shadow band"
    std::string strShadowFile = "shadow_popover.svg";
    std::string strShadowCorner = "20,20,22,22";
    std::string strArrowClass;
    if (m_bArrow) {
        switch (side) {
        case PopoverSide::kTop:
            strShadowFile = "shadow_popover_arrow_down.svg";
            strShadowCorner = "20,20,22,30";  //bottom: 14 + 8 (arrow band) + 8 (card corner radius)
            strArrowClass = "popover_arrow_down";
            break;
        case PopoverSide::kBottom:
            strShadowFile = "shadow_popover_arrow_up.svg";
            strShadowCorner = "20,28,22,22";  //top: 12 + 8 (arrow band) + 8 (card corner radius)
            strArrowClass = "popover_arrow_up";
            break;
        case PopoverSide::kLeft:
            strShadowFile = "shadow_popover_arrow_right.svg";
            strShadowCorner = "20,20,30,22";  //right: 14 + 8 (arrow band) + 8 (card corner radius)
            strArrowClass = "popover_arrow_right";
            break;
        default:
            strShadowFile = "shadow_popover_arrow_left.svg";
            strShadowCorner = "28,20,22,22";  //left: 12 + 8 (arrow band) + 8 (card corner radius)
            strArrowClass = "popover_arrow_left";
            break;
        }
    }

    std::string xml;
    xml += "<Window size=\"1,1\" caption=\"0,0,0,0\" use_system_caption=\"false\" render_backend_type=\"CPU\"";
    //The card uses a compact self-drawn shadow (blur radius 4, offset (1,2), shadow edges only 12/14 pixels) to avoid the default shadow being too heavy
    //and borders too thick; shadow_border_round disables client-area corner clipping (the card's own border_round already provides rounded corners)
    xml += " shadow_type=\"custom\"";
    xml += " shadow_image=\"file='public/shadow/";
    xml += strShadowFile;
    xml += "' window_shadow_mode='true' corner='";
    xml += strShadowCorner;
    xml += "'\"";
    xml += " shadow_corner=\"12,12,12,12\" shadow_border_round=\"0,0\" shadow_border_size=\"0\" shadow_snap=\"false\"";
    xml += " shadow_attached=\"true\" layered_window=\"true\" size_box=\"0,0,0,0\">";

    //Card root container (its parent container is the "card frame", which positions the pointed arrow)
    std::string strCardXml;
    strCardXml += "<VBox class=\"popover_card\" name=\"popover_card\" width=\"";
    strCardXml += StringUtil::Int32ToString(nCardWidth);
    strCardXml += "\" height=\"auto\"";
    if (!strCardMargin.empty()) {
        strCardXml += " margin=\"";
        strCardXml += strCardMargin;
        strCardXml += "\"";
    }
    strCardXml += ">";
    strCardXml += strCardBody;
    strCardXml += "</VBox>";

    if (!m_bArrow) {
        xml += strCardXml;
        xml += "</Window>";
        return xml;
    }

    //Pointed arrow: a floating control inside the card frame, placed after the card (drawn above the card and able to cover the card border on the arrow side),
    //the arrow band does not receive mouse messages; arrow color is provided by theme classes popover_arrow_* (card background color + card border color)
    std::string strArrow;
    strArrow += "<Control class=\"";
    strArrow += strArrowClass;
    strArrow += "\" name=\"popover_arrow\" float=\"true\" keep_float_pos=\"true\"";
    if (bHorizontalSide) {
        strArrow += " width=\"";
        strArrow += StringUtil::Int32ToString(kArrowLength);
        strArrow += "\" height=\"";
        strArrow += StringUtil::Int32ToString(kArrowDepth + kArrowOverlap);
    }
    else {
        strArrow += " width=\"";
        strArrow += StringUtil::Int32ToString(kArrowDepth + kArrowOverlap);
        strArrow += "\" height=\"";
        strArrow += StringUtil::Int32ToString(kArrowLength);
    }
    strArrow += "\"/>";

    //Card frame: vertical placement uses VBox (card and arrow band stacked vertically); left/right placement uses HBox (side by side)
    std::string strFrame;
    if (bHorizontalSide) {
        strFrame += "<VBox name=\"popover_frame\" width=\"";
        strFrame += StringUtil::Int32ToString(nCardWidth);
        strFrame += "\" height=\"auto\">";
    }
    else {
        strFrame += "<HBox name=\"popover_frame\" width=\"auto\" height=\"auto\">";
    }
    strFrame += strCardXml;
    strFrame += strArrow;
    strFrame += bHorizontalSide ? "</VBox>" : "</HBox>";

    xml += strFrame;
    xml += "</Window>";
    return xml;
}

void Popover::InitializeCard(Flyout* pFlyout)
{
    if (pFlyout == nullptr) {
        return;
    }
    Control* pCard = pFlyout->FindControl("popover_card");
    if (pCard == nullptr) {
        return;
    }
    //Mouse enters card: cancel the pending close so the mouse can move from the anchor into the card for continued interaction
    pCard->AttachEvent(kEventMouseEnter, UiBind(this, [this](const EventArgs& /*msg*/) -> bool {
        CancelCloseTask();
        return true;
        }, std::placeholders::_1), 0);
    //Mouse leaves card: check with hover semantics after a delay (canceled by the anchor's MouseEnter when moving back)
    pCard->AttachEvent(kEventMouseLeave, UiBind(this, [this](const EventArgs& /*msg*/) -> bool {
        if ((m_trigger == PopoverTrigger::kHover) && m_bOpen) {
            ScheduleCloseCheck();
        }
        return true;
        }, std::placeholders::_1), 0);
}

void Popover::PositionCardArrow(Flyout* pFlyout)
{
    if ((pFlyout == nullptr) || !m_bArrow) {
        return;
    }
    Control* pCard = pFlyout->FindControl("popover_card");
    Control* pArrow = pFlyout->FindControl("popover_arrow");
    if ((pCard == nullptr) || (pArrow == nullptr)) {
        return;
    }
    const UiRect rcCard = pCard->GetPos();
    if (rcCard.IsEmpty()) {
        //Invalid layout result (window too small, etc.): keep the arrow at the default position
        return;
    }

    //Position of the anchor center in the overlay client area coordinate system (layout coordinates, physical pixels);
    //card and arrow positions (GetPos) are also in the root container coordinate system, so they can be subtracted directly
    UiRect rcAnchor = GetScreenRect();
    pFlyout->ScreenToClient(rcAnchor);
    const UiPoint ptAnchorCenter((rcAnchor.left + rcAnchor.right) / 2,
                                 (rcAnchor.top + rcAnchor.bottom) / 2);

    const int32_t nLength = pFlyout->Dpi().GetScaleInt(kArrowLength);
    //Arrow thickness takes the total thickness declared in XML (kArrowDepth + kArrowOverlap) after scaling,
    //ensuring the rectangle set here matches the control's fixed size (otherwise re-layout may differ by 1 pixel)
    const int32_t nThickness = pFlyout->Dpi().GetScaleInt(kArrowDepth + kArrowOverlap);
    const int32_t nOverlap = std::max(1, nThickness - pFlyout->Dpi().GetScaleInt(kArrowDepth));
    //Minimum distance from the arrow to the adjacent card edge: use the card corner radius (a pointed tip pressed onto a rounded corner would be clipped into a notch),
    //using the radius rather than a larger fixed value ensures small anchors can still align the arrow tip to the anchor center;
    //only use the fixed fallback when the card has no rounded corners
    int32_t nMinMargin = 0;
    float fRoundWidth = 0.0f;
    float fRoundHeight = 0.0f;
    if (pCard->GetBorderRound(fRoundWidth, fRoundHeight)) {
        nMinMargin = (int32_t)std::max(fRoundWidth, fRoundHeight);
    }
    if (nMinMargin <= 0) {
        nMinMargin = pFlyout->Dpi().GetScaleInt(kArrowMinEdgeMargin);
    }

    //Determine the arrow edge and direction based on the actual placement (may have flipped to the other side of the anchor)
    const PopoverSide side = GetPlacementSide(FromFlyoutPlacement(pFlyout->GetActualPlacement()));
    UiRect rcArrow;
    switch (side) {
    case PopoverSide::kTop:
    {
        //Card is above the anchor: arrow attached to the card's bottom edge, tip points down
        const int32_t nOffsetX = ClampArrowOffset(ptAnchorCenter.x - rcCard.left - nLength / 2,
                                                 rcCard.Width(), nLength, nMinMargin);
        rcArrow.left = rcCard.left + nOffsetX;
        rcArrow.right = rcArrow.left + nLength;
        rcArrow.top = rcCard.bottom - nOverlap;
        rcArrow.bottom = rcArrow.top + nThickness;
        break;
    }
    case PopoverSide::kBottom:
    {
        //Card is below the anchor: arrow attached to the card's top edge, tip points up
        const int32_t nOffsetX = ClampArrowOffset(ptAnchorCenter.x - rcCard.left - nLength / 2,
                                                 rcCard.Width(), nLength, nMinMargin);
        rcArrow.left = rcCard.left + nOffsetX;
        rcArrow.right = rcArrow.left + nLength;
        rcArrow.bottom = rcCard.top + nOverlap;
        rcArrow.top = rcArrow.bottom - nThickness;
        break;
    }
    case PopoverSide::kLeft:
    {
        //Card is left of the anchor: arrow attached to the card's right edge, tip points right
        const int32_t nOffsetY = ClampArrowOffset(ptAnchorCenter.y - rcCard.top - nLength / 2,
                                                 rcCard.Height(), nLength, nMinMargin);
        rcArrow.top = rcCard.top + nOffsetY;
        rcArrow.bottom = rcArrow.top + nLength;
        rcArrow.left = rcCard.right - nOverlap;
        rcArrow.right = rcArrow.left + nThickness;
        break;
    }
    default:
    {
        //Card is right of the anchor: arrow attached to the card's left edge, tip points left
        const int32_t nOffsetY = ClampArrowOffset(ptAnchorCenter.y - rcCard.top - nLength / 2,
                                                 rcCard.Height(), nLength, nMinMargin);
        rcArrow.top = rcCard.top + nOffsetY;
        rcArrow.bottom = rcArrow.top + nLength;
        rcArrow.right = rcCard.left + nOverlap;
        rcArrow.left = rcArrow.right - nThickness;
        break;
    }
    }

    //Floating control (float="true" keep_float_pos="true"): the position set here is preserved in subsequent layout
    pArrow->SetPos(rcArrow);
}

void Popover::EmitOpenChanged(bool bOpen, PopoverCloseReason reason)
{
    SendEvent(kEventPopoverOpenChanged,
              static_cast<WPARAM>(bOpen ? 1 : 0),
              static_cast<LPARAM>(static_cast<uint32_t>(reason)));
}

void Popover::OnFlyoutClosed(int32_t nCloseReason)
{
    if (m_bDestroying) {
        m_bOpen = false;
        m_bCloseReasonPending = false;
        return;
    }
    if (m_bRebuilding) {
        //Rebuilding the card due to placement flip: closing the old overlay is an internal process; do not change the open state or dispatch events
        return;
    }
    if (!m_bOpen) {
        m_bCloseReasonPending = false;
        return;
    }
    //Reason specified by HideWithReason() takes precedence (e.g. closing triggered by the "OK"/"Cancel" button inside the card)
    const PopoverCloseReason closeReason = m_bCloseReasonPending
        ? m_pendingCloseReason
        : static_cast<PopoverCloseReason>(static_cast<uint32_t>(nCloseReason));
    m_bCloseReasonPending = false;

    m_bOpen = false;
    CancelAllTasks();
    Invalidate();
    EmitOpenChanged(false, closeReason);
}

bool Popover::IsMouseOverAnchorOrCard() const
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return false;
    }
    UiPoint ptCursor;
    pWindow->GetCursorPos(ptCursor);

    UiRect rcAnchor = GetScreenRect();
    if (rcAnchor.ContainsPt(ptCursor)) {
        return true;
    }

    Flyout* pFlyout = GetOpenFlyout();
    if (pFlyout != nullptr) {
        //Use the visible area (excluding window shadow) for hit-testing; shadow areas should not count as "on the card"
        UiRect rcCard;
        pFlyout->GetVisualRect(rcCard);
        if (rcCard.ContainsPt(ptCursor)) {
            return true;
        }
    }
    return false;
}

UiRect Popover::GetScreenRect() const
{
    UiRect rcAnchor;
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return rcAnchor;
    }
    rcAnchor = GetPos();
    //Subtract accumulated scroll offsets from scroll containers at all levels and convert to window client visual coordinates
    UiPoint ptScrollOffset = GetScrollOffsetInScrollBox();
    rcAnchor.Offset(-ptScrollOffset.x, -ptScrollOffset.y);

    //Client layout coordinates -> screen coordinates: ClientToScreen already converts by pixel density,
    //do not apply density conversion again (otherwise the anchor rectangle would shift under high DPI)
    pWindow->ClientToScreen(rcAnchor);
    return rcAnchor;
}

void Popover::ScheduleOpen()
{
    CancelOpenTask();
    if (m_nHoverDelayMs <= 0) {
        Show();
        return;
    }
    m_nOpenTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        UiBind(this, [this]() {
            m_nOpenTaskId = 0;
            if (m_bHoverInside) {
                Show();
            }
        }),
        m_nHoverDelayMs);
}

void Popover::ScheduleCloseCheck()
{
    CancelCloseTask();
    m_nCloseTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        UiBind(this, [this]() {
            m_nCloseTaskId = 0;
            if (m_bOpen && !IsMouseOverAnchorOrCard()) {
                Hide();
            }
        }),
        std::max(0, m_nCloseDelayMs));
}

void Popover::CancelOpenTask()
{
    if (m_nOpenTaskId != 0) {
        GlobalManager::Instance().Thread().CancelTask(m_nOpenTaskId);
        m_nOpenTaskId = 0;
    }
}

void Popover::CancelCloseTask()
{
    if (m_nCloseTaskId != 0) {
        GlobalManager::Instance().Thread().CancelTask(m_nCloseTaskId);
        m_nCloseTaskId = 0;
    }
}

void Popover::CancelAllTasks()
{
    CancelOpenTask();
    CancelCloseTask();
}

} // namespace ui
