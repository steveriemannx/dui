#ifndef UI_BOX_PANEL_H_
#define UI_BOX_PANEL_H_

#include "dui/Core/Box.h"
#include "dui/Box/HBox.h"
#include "dui/Box/VBox.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Core/GlobalManager.h"
#include <memory>

namespace ui
{

/** Accordion group interface: allows Panel / PanelHBox / PanelVBox template instances to be recognized and operated uniformly.
*
*   No window-level registry is needed: when a panel expands, it finds panels in the same group within its window's control tree and collapses them,
*   The group scope is a single Window, consistent with the Option group scope.
*/
class IPanelGroup
{
public:
    virtual ~IPanelGroup() = default;

    /** Gets the accordion group name (empty string means not in any group)
    */
    virtual std::string GetPanelGroupName() const = 0;

    /** Whether currently collapsed
    */
    virtual bool IsPanelCollapsed() const = 0;

    /** Sets the collapsed state (used by coordinated panels in the same group)
    */
    virtual void SetPanelCollapsed(bool bCollapsed, bool bFireEvent) = 0;
};

/** Panel control: a container with a title bar that supports collapsing/expanding
*
*   Difference from GroupBox: GroupBox outlines a group with lines; Panel has a dedicated title bar area
*   supporting title bar background color/text color/font/height, and clicking the title bar or arrow to collapse or expand the content area.
*
*   XML properties (in addition to common Box/Control properties):
*     title             Title text
*     title_id          Multi-language resource ID for the title text (KEY in the language file); once set, the title refreshes automatically on language change,
*                       consistent with Label's text_id usage. When set together with title, the property set later takes effect
*     title_height      Title bar height (pixels, default 28, DPI adaptive)
*     title_bk_color    Title bar background color (semantic color name; if not set, no background is painted)
*     title_text_color  Title text color (semantic color name, default text_default)
*     title_text_align  Title text horizontal alignment: "left" (default) / "hcenter" / "right"
*     title_font        Title font ID (Font id in global.xml, default system_bold_14)
*     collapsible       Whether collapsing is enabled (true/false, default false)
*     collapsed         Initial collapsed state (true/false, default false; initial setting does not play animation)
*     collapse_trigger  Collapse trigger hot zone: "title" (the whole title bar, default) or "arrow" (arrow area only)
*     collapse_anim     Collapse/expand animation duration (milliseconds; default 0 means no animation; 150~300 recommended)
*     collapse_physics  Whether collapse/expand uses physics animation (spring): true/false, default false;
*                       when enabled, transitions use a spring model for a more natural feel (falls back to easing functions if the global physics animation switch is off)
*     arrow_align       Arrow position: "right" (right side of title bar, default) or "left" (left side of title bar)
*     group             Accordion group name: only one panel in a group may be expanded at a time; expanding one automatically collapses the others
*                       (scope is the current window; all may be collapsed; mark only one expanded in XML for the initial state)
*     title_slot        Title bar slot: the name of a child control; that control (float="true" recommended) is automatically
*                       positioned on the right side of the title bar (left of the arrow) for arbitrary controls such as buttons/checkboxes
*     arrow_expanded_normal_image / arrow_expanded_hovered_image /
*     arrow_expanded_pushed_image / arrow_expanded_disabled_image
*                       Expanded (▼) arrow images for each control state (SVG arrows are configured by default and can be overridden)
*     arrow_collapsed_normal_image / arrow_collapsed_hovered_image /
*     arrow_collapsed_pushed_image / arrow_collapsed_disabled_image
*                       Collapsed (▶) arrow images for each control state (SVG arrows are configured by default and can be overridden)
*                       (falls back to the built-in glyph arrow if the default image fails to load; falls back to the normal image if a state image is missing)
*
*   Layout notes:
*     1. The title bar space is reserved automatically at the top of the content area; the padding property keeps standard semantics,
*        setting the padding of the "content area below the title bar", and works normally.
*     2. When collapsed, it does not change its own height mode (fixed/auto/stretch are all safe) and does not change child visible
*        state; instead, it masks the content area in measurement, painting, and hit testing, with no side effects after expanding.
*
*   Events: triggers kEventCollapse / kEventExpand when collapse/expand completes (immediately if no animation,
*   at animation end if animated); listen with AttachCollapse / AttachExpand.
*   Before collapse/expand, triggers kEventPanelCollapsing / kEventPanelExpanding; a listener returning
*   false cancels the operation (the XML initial collapsed property and internal accordion coordination do not trigger cancel events).
*/
template<typename InheritType = Box>
class PanelTemplate : public InheritType, public IPanelGroup
{
    typedef InheritType BaseClass;
public:
    explicit PanelTemplate(Window* pWindow);
    virtual ~PanelTemplate() override;

    /// Overrides base-class methods to provide custom behavior; see the base-class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;
    virtual void SetPos(UiRect rc) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintText(IRender* pRender) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                 const UiPoint& ptMouse, const UiPoint& scrollPos) override;

    /** Called when DPI changes to update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** On language change, reloads multi-language text by title text ID and refreshes
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged() override;

public:
    /** Sets the title text
    */
    void SetTitle(const std::string& strTitle);

    /** Gets the title text
    */
    std::string GetTitle() const;

    /** Sets the title text ID (multi-language support, consistent with Label::SetTextId)
    * @param [in] strTitleId Title text ID configured in the language file; once set, resolved and displayed immediately in the current language,
    *                        and refreshed automatically to the corresponding language text on language change
    */
    void SetTitleId(const std::string& strTitleId);

    /** Gets the title text ID
    */
    std::string GetTitleId() const;

    /** Sets the title bar height (pixels)
    * @param [in] nHeight Title bar height
    * @param [in] bNeedDpiScale Whether to scale by DPI
    */
    void SetTitleBarHeight(int32_t nHeight, bool bNeedDpiScale);

    /** Gets the title bar height (pixels, already DPI scaled)
    */
    int32_t GetTitleBarHeight() const;

    /** Sets the title bar background color (semantic color name)
    */
    void SetTitleBkColor(const std::string& strColor);

    /** Sets the title text color (semantic color name)
    */
    void SetTitleTextColor(const std::string& strColor);

    /** Sets the title text horizontal alignment
    * @param [in] uHAlign TEXT_LEFT (default) / TEXT_HCENTER / TEXT_RIGHT
    */
    void SetTitleTextHAlign(uint32_t uHAlign);

    /** Sets the title font ID (Font id in global.xml)
    */
    void SetTitleFontId(const std::string& strFontId);

    /** Sets whether collapsing is enabled
    */
    void SetCollapsible(bool bCollapsible);

    /** Whether collapsing is enabled
    */
    bool IsCollapsible() const;

    /** Sets the collapsed state
    * @param [in] bCollapsed true to collapse (show only the title bar), false to expand
    * @param [in] bFireEvent Whether to fire kEventCollapse / kEventExpand events
    * @param [in] bPlayAnim Whether to play the collapse/expand animation; false switches to the final state immediately
    */
    void SetCollapsed(bool bCollapsed, bool bFireEvent = true, bool bPlayAnim = true);

    /** Whether currently collapsed
    */
    bool IsCollapsed() const;

    /** Collapse trigger hot zone type
    */
    enum class CollapseTrigger
    {
        kTitle, ///< The whole title bar is clickable (default)
        kArrow  ///< Only the arrow area is clickable
    };

    /** Arrow position in the title bar
    */
    enum class ArrowAlign
    {
        kRight, ///< Arrow on the right side of the title bar (default)
        kLeft   ///< Arrow on the left side of the title bar (right of the text)
    };

    /** Sets the arrow position
    */
    void SetArrowAlign(ArrowAlign align);

    /** Gets the arrow position
    */
    ArrowAlign GetArrowAlign() const;

    /** Sets the collapse trigger hot zone
    */
    void SetCollapseTrigger(CollapseTrigger trigger);

    /** Gets the collapse trigger hot zone
    */
    CollapseTrigger GetCollapseTrigger() const;

    /** Sets the collapse/expand animation duration
    * @param [in] nMillSeconds Animation duration (milliseconds); 0 means no animation and switches immediately
    */
    void SetCollapseAnimMillSeconds(int32_t nMillSeconds);

    /** Gets the collapse/expand animation duration (milliseconds)
    */
    int32_t GetCollapseAnimMillSeconds() const;

    /** Sets whether collapse/expand uses physics animation (spring)
    *   When the global physics animation switch (PhysicsAnimation::SetEnabled) is off, it falls back to easing-function animation
    */
    void SetCollapsePhysicsEnabled(bool bEnabled);

    /** Whether collapse/expand uses physics animation (spring)
    */
    bool IsCollapsePhysicsEnabled() const;

    /** Sets collapse/expand spring parameters (effective when physics animation is enabled)
    *   Uses PhysicsAnimation default spring parameters when not set
    * @param [in] stiffness Stiffness; higher values rebound faster
    * @param [in] damping Damping; higher values reduce rebound
    * @param [in] mass Mass; higher values increase inertia
    */
    void SetCollapseSpringParameters(double stiffness, double damping, double mass);

    /** Sets the accordion group name
    * @param [in] strGroupName Group name; empty string leaves the group
    */
    void SetGroup(const std::string& strGroupName);

    /** Gets the accordion group name
    */
    std::string GetGroup() const;

    //IPanelGroup interface implementation (for coordinated panels in the same group; recognizes all three Panel types when traversing the control tree)
    virtual std::string GetPanelGroupName() const override;
    virtual bool IsPanelCollapsed() const override;
    virtual void SetPanelCollapsed(bool bCollapsed, bool bFireEvent) override;

    /** Sets content area padding (title bar space is reserved automatically by the control; padding keeps standard semantics)
    * @note Hides PlaceHolder::SetPadding by name: effective when called through a Panel pointer;
    *       the XML padding property also reaches this implementation
    */
    void SetPadding(UiPadding rcPadding, bool bNeedDpiScale);

    /** Listens for expand events
    */
    void AttachExpand(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventExpand, callback, callbackID); }

    /** Listens for collapse events
    */
    void AttachCollapse(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventCollapse, callback, callbackID); }

    /** Listens for the "about to collapse" event: returning false cancels this collapse
    */
    void AttachCollapsing(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventPanelCollapsing, callback, callbackID); }

    /** Listens for the "about to expand" event: returning false cancels this expand
    */
    void AttachExpanding(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventPanelExpanding, callback, callbackID); }

    /** Sets the arrow state image
    * @param [in] bExpanded true sets the expanded (▼) arrow image; false sets the collapsed (▶) arrow image
    * @param [in] stateType Control state (normal/hovered/pressed/disabled)
    * @param [in] strImage Image property string (file='...' width='..' height='..' etc.)
    */
    void SetArrowStateImage(bool bExpanded, ControlStateType stateType, const std::string& strImage);

    /** Gets the arrow state image property string
    */
    std::string GetArrowStateImage(bool bExpanded, ControlStateType stateType) const;

    /** Sets the title bar slot: the value is a child control's name; that child is positioned on the right side of the title bar (left of the arrow)
    * @note It is recommended to set float="true" on the slot child to avoid occupying space in the body layout
    */
    void SetTitleSlotName(const std::string& strSlotName);

    /** Gets the name of the title bar slot child control
    */
    std::string GetTitleSlotName() const;

private:
    /** Applies content area padding (user padding + title bar height) to the base class padding storage
    */
    void ApplyContentPadding();

    /** Toggles the collapsed state (called when the title bar is clicked)
    */
    void ToggleCollapsed();

    /** Gets the title bar area (coordinates relative to the window)
    */
    UiRect GetTitleBarRect() const;

    /** Gets the arrow hot zone (square area on the right side of the title bar)
    */
    UiRect GetArrowRect() const;

    /** Stops the current collapse animation (without firing completion events; used for reversing or control state changes)
    */
    void StopCollapseAnim();

    /** Enters collapsed layout: temporarily relaxes minimum height to the title bar height
    * The layouter clamps EstimateSize with min_height; without relaxing it, the collapsed panel still occupies min_height
    */
    void BeginCollapseLayout();

    /** Exits collapsed layout: restores the user-configured minimum height
    */
    void EndCollapseLayout();

    /** Starts the collapse/expand animation
    * @param [in] bCollapse true to collapse (expanded height → title bar height), false to expand (reverse)
    * @param [in] nFromHeight Animation starting height (pixels)
    * @param [in] bFireEvent Whether to fire kEventCollapse / kEventExpand after the animation completes
    */
    void StartCollapseAnim(bool bCollapse, int32_t nFromHeight, bool bFireEvent);

    /** Estimates the full content height in the expanded state (pixels)
    * @param [in] nFallbackHeight Fallback height when measurement from layout is unavailable (such as stretch mode)
    */
    int32_t EstimateExpandedHeight(int32_t nFallbackHeight);

    /** Animation frame callback: applies the current animation height and requests relayout
    */
    void OnAnimHeightChanged(int32_t nHeight);

    /** Animation completed: exits the animation state and performs final layout based on the logical collapsed state
    * @param [in] bFireEvent Whether to fire kEventCollapse / kEventExpand
    */
    void OnCollapseAnimFinished(bool bFireEvent);

    /** Accordion coordination: collapses other expanded panels in the same group within the current window
    * @param [in] bFireEvent Whether to fire their kEventCollapse events when collapsing other panels
    */
    void CollapseGroupPeers(bool bFireEvent);

    /** Internal implementation of collapse/expand (does not fire the "about to" cancel events; used by internal paths such as accordion coordination)
    */
    void ApplyCollapsed(bool bCollapsed, bool bFireEvent, bool bPlayAnim = true);

    /** Fires the "about to collapse/expand" cancel event
    * @return false if any listener requested canceling the operation
    */
    bool FireBeforeCollapseEvent(bool bCollapsed);

    /** Finds the title bar slot child control (cached; cache invalidates automatically and re-searches after the slot is destroyed)
    */
    Control* GetTitleSlotControl();

    /** Positions the title bar slot child control on the right side of the title bar (left of the arrow)
    */
    void LayoutTitleSlot();

    /** Paints the arrow image (replaces the default glyph when state images are configured)
    * @return true if an image was painted; false if no image is configured and the glyph fallback should be painted
    */
    bool PaintArrowImage(IRender* pRender, const UiRect& rcArrow);

private:
    //Title text
    UiString m_title;

    //Title text ID for multi-language support (empty means the title is not associated with language resources)
    UiString m_titleId;

    //Title bar height (pixels, already DPI scaled)
    int32_t m_nTitleBarHeight;

    //Title bar background color
    UiString m_titleBkColor;

    //Title text color
    UiString m_titleTextColor;

    //Title text horizontal alignment (TEXT_LEFT / TEXT_HCENTER / TEXT_RIGHT)
    uint32_t m_uTitleTextHAlign;

    //Title font ID
    UiString m_titleFontId;

    //Arrow position (right by default)
    ArrowAlign m_arrowAlign;

    //Whether collapsing is enabled
    bool m_bCollapsible;

    //Whether currently collapsed
    bool m_bCollapsed;

    //Collapse trigger hot zone
    CollapseTrigger m_collapseTrigger;

    //User-set content area padding (DPI scaled, excluding reserved title bar space)
    UiPadding m_contentPadding;

    //Collapse/expand animation duration (milliseconds), default 200, 0 means no animation
    int32_t m_nCollapseAnimMs;

    //Whether collapse/expand uses physics animation (spring)
    bool m_bCollapsePhysics;

    //Spring parameters for collapse/expand (0 means use global defaults)
    double m_springStiffness;
    double m_springDamping;
    double m_springMass;

    //Animation player (non-null only while an animation is running)
    std::unique_ptr<AnimationPlayer> m_pAnimationPlayer;

    //Current height during animation (pixels); -1 means no animation is playing
    int32_t m_nAnimHeight;

    //Actual height at the last full expansion (pixels), used as the collapse animation start and expand fallback target
    int32_t m_nExpandedHeight;

    //Temporarily saved user minimum height during collapse (pixels); -1 means not in collapsed layout
    //When collapsed, the layouter still clamps EstimateSize with min_height, so it must be temporarily relaxed to the title bar height
    int32_t m_nSavedMinHeight;

    //Accordion group name (empty means not in any group)
    UiString m_groupName;

    //Name of the title bar slot child control
    UiString m_titleSlotName;

    //Title bar slot child control (weak reference cache; automatically cleared after the control is destroyed)
    ControlPtr m_pTitleSlot;
};

template<typename InheritType>
PanelTemplate<InheritType>::PanelTemplate(Window* pWindow):
    InheritType(pWindow),
    m_nTitleBarHeight(0),
    m_uTitleTextHAlign(TEXT_LEFT),
    m_arrowAlign(ArrowAlign::kRight),
    m_bCollapsible(false),
    m_bCollapsed(false),
    m_collapseTrigger(CollapseTrigger::kTitle),
    m_nCollapseAnimMs(200),
    m_bCollapsePhysics(false),
    m_springStiffness(0.0),
    m_springDamping(0.0),
    m_springMass(0.0),
    m_nAnimHeight(-1),
    m_nExpandedHeight(0),
    m_nSavedMinHeight(-1)
{
    this->SetMouseEnabled(true);
    SetTitleBarHeight(28, true);

    //Default collapse/expand indicator icons: outlined SVG arrows (more refined than the built-in solid vector triangle),
    //with colors mapped to theme colors via svg_replace_colors (SVG icon color in normal state, accent color on hover/press, disabled color when disabled),
    //so they adapt automatically to the theme (light/dark); configuring arrow_*_image properties in XML overrides these defaults
    const std::string expandedImage = "file='public/panel/arrow_expanded.svg' width='16' height='16' svg_replace_colors='";
    const std::string collapsedImage = "file='public/panel/arrow_collapsed.svg' width='16' height='16' svg_replace_colors='";
    const std::string normalColor = "#333333|border_svg_image'";
    const std::string hoveredColor = "#333333|color_accent'";
    const std::string disabledColor = "#333333|border_svg_image_disabled'";
    SetArrowStateImage(true, kControlStateNormal, expandedImage + normalColor);
    SetArrowStateImage(true, kControlStateHot, expandedImage + hoveredColor);
    SetArrowStateImage(true, kControlStatePushed, expandedImage + hoveredColor);
    SetArrowStateImage(true, kControlStateDisabled, expandedImage + disabledColor);
    SetArrowStateImage(false, kControlStateNormal, collapsedImage + normalColor);
    SetArrowStateImage(false, kControlStateHot, collapsedImage + hoveredColor);
    SetArrowStateImage(false, kControlStatePushed, collapsedImage + hoveredColor);
    SetArrowStateImage(false, kControlStateDisabled, collapsedImage + disabledColor);
}

template<typename InheritType>
PanelTemplate<InheritType>::~PanelTemplate()
{
    //Stop the animation timer before destruction to avoid timer callbacks accessing a destroyed object (the callback itself has weak-reference protection)
    if (m_pAnimationPlayer != nullptr) {
        m_pAnimationPlayer->SetCompleteCallback(nullptr);
        m_pAnimationPlayer->SetPlayCallback(nullptr);
        m_pAnimationPlayer->Stop();
    }
}

template<typename InheritType>
inline std::string PanelTemplate<InheritType>::GetType() const { return DUI_CTR_PANEL; }

template<>
inline std::string PanelTemplate<HBox>::GetType() const { return DUI_CTR_PANEL_HBOX; }

template<>
inline std::string PanelTemplate<VBox>::GetType() const { return DUI_CTR_PANEL_VBOX; }

template<typename InheritType>
void PanelTemplate<InheritType>::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = this->GetExpandVarStrings(strValue2);
    if (strName == "title") {
        SetTitle(strValue);
    }
    else if ((strName == "title_id") || (strName == "titleid")) {
        //Multi-language resource ID for the title text
        SetTitleId(strValue);
    }
    else if (strName == "title_height") {
        //Title bar height
        SetTitleBarHeight(StringUtil::StringToInt32(strValue), true);
    }
    else if (strName == "title_bk_color") {
        //Title bar background color
        SetTitleBkColor(strValue);
    }
    else if (strName == "title_text_color") {
        //Title text color
        SetTitleTextColor(strValue);
    }
    else if (strName == "title_text_align") {
        //Title text horizontal alignment: left (default) / hcenter / right
        if (strValue == "hcenter") {
            SetTitleTextHAlign(TEXT_HCENTER);
        }
        else if (strValue == "right") {
            SetTitleTextHAlign(TEXT_RIGHT);
        }
        else {
            SetTitleTextHAlign(TEXT_LEFT);
        }
    }
    else if (strName == "arrow_align") {
        //Arrow position: right (default) / left
        SetArrowAlign(strValue == "left" ? ArrowAlign::kLeft : ArrowAlign::kRight);
    }
    else if (strName == "title_font") {
        //Title font ID
        SetTitleFontId(strValue);
    }
    else if (strName == "collapsible") {
        //Whether collapsing is enabled
        SetCollapsible(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "collapsed") {
        //Initial collapsed state (no events fired, no animation; child controls may not be fully parsed yet,
        //collapse state is handled uniformly in measurement/painting/hit testing)
        SetCollapsed(StringUtil::IsValueTrue(strValue), false, false);
    }
    else if (strName == "collapse_trigger") {
        //Collapse trigger hot zone
        if (strValue == "arrow") {
            SetCollapseTrigger(CollapseTrigger::kArrow);
        }
        else {
            SetCollapseTrigger(CollapseTrigger::kTitle);
        }
    }
    else if (strName == "collapse_anim") {
        //Collapse/expand animation duration (milliseconds; 0 disables)
        SetCollapseAnimMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "collapse_physics") || (strName == "collapse_spring")) {
        //Whether collapse/expand uses physics animation (spring)
        SetCollapsePhysicsEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "group") {
        //Accordion group name
        SetGroup(strValue);
    }
    else if (strName == "title_slot") {
        //Title bar slot child control name
        SetTitleSlotName(strValue);
    }
    else if (strName == "arrow_expanded_normal_image") {
        SetArrowStateImage(true, kControlStateNormal, strValue);
    }
    else if ((strName == "arrow_expanded_hovered_image") || (strName == "arrow_expanded_hot_image")) {
        SetArrowStateImage(true, kControlStateHot, strValue);
    }
    else if ((strName == "arrow_expanded_pushed_image") || (strName == "arrow_expanded_pressed_image")) {
        SetArrowStateImage(true, kControlStatePushed, strValue);
    }
    else if (strName == "arrow_expanded_disabled_image") {
        SetArrowStateImage(true, kControlStateDisabled, strValue);
    }
    else if (strName == "arrow_collapsed_normal_image") {
        SetArrowStateImage(false, kControlStateNormal, strValue);
    }
    else if ((strName == "arrow_collapsed_hovered_image") || (strName == "arrow_collapsed_hot_image")) {
        SetArrowStateImage(false, kControlStateHot, strValue);
    }
    else if ((strName == "arrow_collapsed_pushed_image") || (strName == "arrow_collapsed_pressed_image")) {
        SetArrowStateImage(false, kControlStatePushed, strValue);
    }
    else if (strName == "arrow_collapsed_disabled_image") {
        SetArrowStateImage(false, kControlStateDisabled, strValue);
    }
    else if (strName == "padding") {
        //padding keeps standard semantics: content area padding (title bar space is additionally reserved automatically)
        UiPadding rcPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcPadding);
        SetPadding(rcPadding, true);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitle(const std::string& strTitle)
{
    if (m_title != strTitle) {
        m_title = strTitle;
        this->Invalidate();
    }
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetTitle() const
{
    return m_title.c_str();
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleId(const std::string& strTitleId)
{
    if (m_titleId == strTitleId) {
        return;
    }
    m_titleId = strTitleId;
    //Resolve and display immediately in the current language; keep the existing title if the ID is not found in the language file
    std::string strTitle = GlobalManager::GetTextById(strTitleId);
    if (!strTitle.empty()) {
        SetTitle(strTitle);
    }
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetTitleId() const
{
    return m_titleId.c_str();
}

template<typename InheritType>
void PanelTemplate<InheritType>::OnLanguageChanged()
{
    BaseClass::OnLanguageChanged();
    //When the title is associated with a multi-language ID, re-resolve the title text in the new language
    if (!m_titleId.empty()) {
        std::string strTitle = GlobalManager::GetTextById(m_titleId.c_str());
        if (!strTitle.empty()) {
            SetTitle(strTitle);
        }
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleBarHeight(int32_t nHeight, bool bNeedDpiScale)
{
    if (nHeight < 0) {
        nHeight = 0;
    }
    if (bNeedDpiScale) {
        nHeight = this->Dpi().GetScaleInt(nHeight);
    }
    if (m_nTitleBarHeight != nHeight) {
        m_nTitleBarHeight = nHeight;
        ApplyContentPadding();
        this->ArrangeAncestor();
        this->Invalidate();
    }
}

template<typename InheritType>
int32_t PanelTemplate<InheritType>::GetTitleBarHeight() const
{
    return m_nTitleBarHeight;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleBkColor(const std::string& strColor)
{
    if (m_titleBkColor != strColor) {
        m_titleBkColor = strColor;
        this->Invalidate();
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleTextColor(const std::string& strColor)
{
    if (m_titleTextColor != strColor) {
        m_titleTextColor = strColor;
        this->Invalidate();
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleTextHAlign(uint32_t uHAlign)
{
    if ((uHAlign != TEXT_LEFT) && (uHAlign != TEXT_HCENTER) && (uHAlign != TEXT_RIGHT)) {
        uHAlign = TEXT_LEFT;
    }
    if (m_uTitleTextHAlign != uHAlign) {
        m_uTitleTextHAlign = uHAlign;
        this->Invalidate();
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetArrowAlign(ArrowAlign align)
{
    if (m_arrowAlign != align) {
        m_arrowAlign = align;
        //Changes to the arrow hot zone position affect slot and title text layout, requiring relayout
        this->ArrangeAncestor();
        this->Invalidate();
    }
}

template<typename InheritType>
typename PanelTemplate<InheritType>::ArrowAlign PanelTemplate<InheritType>::GetArrowAlign() const
{
    return m_arrowAlign;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleFontId(const std::string& strFontId)
{
    if (m_titleFontId != strFontId) {
        m_titleFontId = strFontId;
        this->Invalidate();
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapsible(bool bCollapsible)
{
    if (m_bCollapsible != bCollapsible) {
        m_bCollapsible = bCollapsible;
        //Terminate any running animation when toggling collapsibility to avoid inconsistency between animation and final state
        StopCollapseAnim();
        //Relayout after toggling collapsibility: if collapsed=true was previously recorded, enabling it shows the collapsed state directly;
        //disabling restores the expanded state and stops masking the content area
        if (bCollapsible && m_bCollapsed) {
            BeginCollapseLayout();
        }
        else if (!bCollapsible) {
            EndCollapseLayout();
        }
        this->ArrangeAncestor();
        this->Invalidate();
    }
}

template<typename InheritType>
bool PanelTemplate<InheritType>::IsCollapsible() const
{
    return m_bCollapsible;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapsed(bool bCollapsed, bool bFireEvent, bool bPlayAnim)
{
    if (m_bCollapsed == bCollapsed) {
        //Ignore if the target state is the same (whether or not an animation is playing); reverse mid-animation only when the direction is opposite
        return;
    }
    //Allow recording the initial collapsed state before collapsible is set (independent of XML property order);
    //actual collapse behavior is determined uniformly by (m_bCollapsible && m_bCollapsed)
    if (!m_bCollapsible) {
        m_bCollapsed = bCollapsed;
        return;
    }

    //Cancelable events before collapse/expand (not fired for the XML initial collapsed property with bFireEvent=false,
    //when the control tree may not be fully parsed); any listener returning false aborts the operation
    if (bFireEvent && !FireBeforeCollapseEvent(bCollapsed)) {
        return;
    }
    ApplyCollapsed(bCollapsed, bFireEvent, bPlayAnim);
}

template<typename InheritType>
void PanelTemplate<InheritType>::ApplyCollapsed(bool bCollapsed, bool bFireEvent, bool bPlayAnim)
{
    m_bCollapsed = bCollapsed;

    //Accordion coordination: when this panel expands, collapse other panels in the same group within the same window (collapse does not recursively trigger coordination/cancel events)
    if (!bCollapsed) {
        CollapseGroupPeers(bFireEvent);
    }

    if (!bPlayAnim || (m_nCollapseAnimMs <= 0) || (m_nTitleBarHeight <= 0)) {
        //No animation: switch immediately
        StopCollapseAnim();
        if (bCollapsed) {
            BeginCollapseLayout();
        }
        else {
            EndCollapseLayout();
        }
        this->ArrangeAncestor();
        this->Invalidate();
        if (bFireEvent) {
            this->SendEvent(bCollapsed ? kEventCollapse : kEventExpand);
        }
        return;
    }

    //Relax minimum height before the collapse animation starts to avoid clamping at min_height during shrink (restored on completion for expand)
    if (bCollapsed) {
        BeginCollapseLayout();
    }

    //Animation: starts from the currently presented height (supports reversing mid-animation); target height depends on direction
    int32_t nFromHeight = m_nTitleBarHeight;
    if (m_pAnimationPlayer != nullptr && m_pAnimationPlayer->IsPlaying()) {
        nFromHeight = (m_nAnimHeight >= 0) ? m_nAnimHeight : m_nTitleBarHeight;
        StopCollapseAnim();
    }
    else {
        UiRect rc = this->GetRect();
        if (!rc.IsEmpty()) {
            nFromHeight = rc.Height();
        }
        else if (m_nExpandedHeight > m_nTitleBarHeight) {
            nFromHeight = m_nExpandedHeight;
        }
    }
    StartCollapseAnim(bCollapsed, nFromHeight, bFireEvent);
}

template<typename InheritType>
bool PanelTemplate<InheritType>::IsCollapsed() const
{
    return m_bCollapsed;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapseTrigger(CollapseTrigger trigger)
{
    m_collapseTrigger = trigger;
}

template<typename InheritType>
typename PanelTemplate<InheritType>::CollapseTrigger PanelTemplate<InheritType>::GetCollapseTrigger() const
{
    return m_collapseTrigger;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetPadding(UiPadding rcPadding, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        this->Dpi().ScalePadding(rcPadding);
    }
    m_contentPadding = rcPadding;
    ApplyContentPadding();
}

template<typename InheritType>
void PanelTemplate<InheritType>::ApplyContentPadding()
{
    //The title bar reserves space via top padding, so Layout automatically avoids the title bar area when arranging children
    UiPadding rcPadding = m_contentPadding;
    rcPadding.top += m_nTitleBarHeight;
    //Explicitly call the base implementation to write padding storage (SetPadding is hidden by name in this class)
    InheritType::SetPadding(rcPadding, false);
}

template<typename InheritType>
void PanelTemplate<InheritType>::ToggleCollapsed()
{
    SetCollapsed(!m_bCollapsed);
}

template<typename InheritType>
UiRect PanelTemplate<InheritType>::GetTitleBarRect() const
{
    UiRect rc = this->GetRect();
    rc.bottom = rc.top + m_nTitleBarHeight;
    return rc;
}

template<typename InheritType>
UiRect PanelTemplate<InheritType>::GetArrowRect() const
{
    UiRect rcTitle = GetTitleBarRect();
    //The arrow area is square, sized to the title bar height
    if (m_arrowAlign == ArrowAlign::kLeft) {
        rcTitle.right = rcTitle.left + m_nTitleBarHeight;
    }
    else {
        rcTitle.left = rcTitle.right - m_nTitleBarHeight;
    }
    return rcTitle;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapseAnimMillSeconds(int32_t nMillSeconds)
{
    if (nMillSeconds < 0) {
        nMillSeconds = 0;
    }
    m_nCollapseAnimMs = nMillSeconds;
}

template<typename InheritType>
int32_t PanelTemplate<InheritType>::GetCollapseAnimMillSeconds() const
{
    return m_nCollapseAnimMs;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapsePhysicsEnabled(bool bEnabled)
{
    m_bCollapsePhysics = bEnabled;
}

template<typename InheritType>
bool PanelTemplate<InheritType>::IsCollapsePhysicsEnabled() const
{
    return m_bCollapsePhysics;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetCollapseSpringParameters(double stiffness, double damping, double mass)
{
    m_springStiffness = (stiffness > 0.0) ? stiffness : 0.0;
    m_springDamping = (damping > 0.0) ? damping : 0.0;
    m_springMass = (mass > 0.0) ? mass : 0.0;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetGroup(const std::string& strGroupName)
{
    m_groupName = strGroupName;
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetGroup() const
{
    return m_groupName.c_str();
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetPanelGroupName() const
{
    return m_groupName.c_str();
}

template<typename InheritType>
bool PanelTemplate<InheritType>::IsPanelCollapsed() const
{
    return m_bCollapsible && m_bCollapsed;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetPanelCollapsed(bool bCollapsed, bool bFireEvent)
{
    //Internal accordion coordination path: bypasses cancel events and executes directly
    if (m_bCollapsed == bCollapsed) {
        return;
    }
    if (!m_bCollapsible) {
        return;
    }
    ApplyCollapsed(bCollapsed, bFireEvent);
}

namespace PanelGroupDetail
{
    /** Recursively traverses the control tree and collapses other expanded panels with the specified group name
    */
    inline void CollapsePeersRecursive(Control* pControl, const IPanelGroup* pSelf,
                                       const std::string& strGroupName, bool bFireEvent)
    {
        if (pControl == nullptr) {
            return;
        }
        IPanelGroup* pPanel = dynamic_cast<IPanelGroup*>(pControl);
        if ((pPanel != nullptr) && (pPanel != pSelf)
            && (pPanel->GetPanelGroupName() == strGroupName)
            && !pPanel->IsPanelCollapsed()) {
            //Collapse other panels: SetCollapsed(true) does not trigger group coordination again, so there is no recursion
            pPanel->SetPanelCollapsed(true, bFireEvent);
        }
        Box* pBox = dynamic_cast<Box*>(pControl);
        if (pBox != nullptr) {
            const size_t nCount = pBox->GetItemCount();
            for (size_t i = 0; i < nCount; ++i) {
                CollapsePeersRecursive(pBox->GetItemAt(i), pSelf, strGroupName, bFireEvent);
            }
        }
    }
} //namespace PanelGroupDetail

template<typename InheritType>
void PanelTemplate<InheritType>::CollapseGroupPeers(bool bFireEvent)
{
    if (m_groupName.empty()) {
        return;
    }
    Window* pWindow = this->GetWindow();
    if (pWindow == nullptr) {
        return;
    }
    Box* pRoot = pWindow->GetRoot();
    if (pRoot != nullptr) {
        PanelGroupDetail::CollapsePeersRecursive(pRoot, this, m_groupName.c_str(), bFireEvent);
    }
}

template<typename InheritType>
bool PanelTemplate<InheritType>::FireBeforeCollapseEvent(bool bCollapsed)
{
    //Dispatch "about to collapse/expand" event: proceed only if all listeners return true
    //(Does not go through HandleEvent; these two events have no framework-internal handling logic)
    EventArgs msg;
    msg.eventType = bCollapsed ? kEventPanelCollapsing : kEventPanelExpanding;
    msg.SetSender(this);
    Window* pWindow = this->GetWindow();
    if (pWindow != nullptr) {
        msg.ptMouse = pWindow->GetLastMousePos();
    }
    return this->FireAllEvents(msg);
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetArrowStateImage(bool bExpanded, ControlStateType stateType, const std::string& strImage)
{
    this->SetStateImage(bExpanded ? kStateImagePanelArrowExpanded : kStateImagePanelArrowCollapsed,
                        stateType, strImage);
    this->Invalidate();
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetArrowStateImage(bool bExpanded, ControlStateType stateType) const
{
    return this->GetStateImage(bExpanded ? kStateImagePanelArrowExpanded : kStateImagePanelArrowCollapsed,
                               stateType);
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetTitleSlotName(const std::string& strSlotName)
{
    if (m_titleSlotName != strSlotName) {
        m_titleSlotName = strSlotName;
        //Clear cache after the slot name changes; re-search on the next layout
        m_pTitleSlot = nullptr;
        this->ArrangeAncestor();
    }
}

template<typename InheritType>
std::string PanelTemplate<InheritType>::GetTitleSlotName() const
{
    return m_titleSlotName.c_str();
}

template<typename InheritType>
Control* PanelTemplate<InheritType>::GetTitleSlotControl()
{
    if (m_titleSlotName.empty()) {
        return nullptr;
    }
    //Weak reference cache: automatically empty after the control is destroyed, then re-search by name
    if (m_pTitleSlot == nullptr) {
        Control* pSlot = this->FindSubControl(m_titleSlotName.c_str());
        if (pSlot != nullptr) {
            m_pTitleSlot = ControlPtr(pSlot);
        }
    }
    return m_pTitleSlot.get();
}

template<typename InheritType>
void PanelTemplate<InheritType>::LayoutTitleSlot()
{
    Control* pSlot = GetTitleSlotControl();
    if (pSlot == nullptr) {
        return;
    }
    UiRect rcTitle = GetTitleBarRect();
    if (rcTitle.IsEmpty()) {
        return;
    }
    //Slot is vertically centered against the right side; only needs to avoid to the left of the arrow when the arrow is on the right
    const int32_t nMargin = this->Dpi().GetScaleInt(6);
    int32_t nRight = rcTitle.right - nMargin;
    if (m_bCollapsible && (m_arrowAlign == ArrowAlign::kRight)) {
        nRight = GetArrowRect().left;
    }

    UiSize szAvailable(rcTitle.Width(), rcTitle.Height());
    UiEstSize estSize = pSlot->EstimateSize(szAvailable);
    int32_t nWidth = estSize.cx.IsInt32() ? estSize.cx.GetInt32() : (rcTitle.Height() * 2);
    int32_t nHeight = estSize.cy.IsInt32() ? estSize.cy.GetInt32() : rcTitle.Height();
    nWidth = std::min(nWidth, nRight - rcTitle.left - nMargin);
    nHeight = std::min(nHeight, rcTitle.Height() - 2);
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return;
    }

    UiRect rcSlot;
    rcSlot.right = nRight;
    rcSlot.left = nRight - nWidth;
    rcSlot.top = rcTitle.CenterY() - nHeight / 2;
    rcSlot.bottom = rcSlot.top + nHeight;
    pSlot->SetPos(rcSlot);
}

template<typename InheritType>
bool PanelTemplate<InheritType>::PaintArrowImage(IRender* pRender, const UiRect& rcArrow)
{
    //Switch arrow direction only when the animation ends (consistent with glyph arrow behavior)
    const bool bExpanded = !(m_bCollapsed && (m_nAnimHeight < 0));
    const StateImageType imageType = bExpanded ? kStateImagePanelArrowExpanded
                                               : kStateImagePanelArrowCollapsed;
    if (!this->HasStateImage(imageType)) {
        return false;
    }
    //Current control state (Hovered when hovering the title bar); falls back to normal state if a state image is missing
    ControlStateType stateType = this->GetState();
    if (!this->IsEnabled()) {
        stateType = kControlStateDisabled;
    }
    if (this->GetStateImage(imageType, stateType).empty() &&
        !this->GetStateImage(imageType, kControlStateNormal).empty()) {
        stateType = kControlStateNormal;
    }

    //Use the image's natural size, centered within the arrow hot zone and not exceeding the hot zone
    UiSize imageSize = this->GetStateImageSize(imageType, stateType);
    int32_t nW = imageSize.cx;
    int32_t nH = imageSize.cy;
    if ((nW <= 0) || (nH <= 0)) {
        nW = nH = rcArrow.Height() - this->Dpi().GetScaleInt(8);
    }
    const int32_t nMaxSize = rcArrow.Height() - this->Dpi().GetScaleInt(4);
    if ((nW > nMaxSize) || (nH > nMaxSize)) {
        const double dScale = static_cast<double>(nMaxSize) / std::max(nW, nH);
        nW = static_cast<int32_t>(nW * dScale);
        nH = static_cast<int32_t>(nH * dScale);
    }
    UiRect rcDest;
    rcDest.left = rcArrow.CenterX() - nW / 2;
    rcDest.right = rcDest.left + nW;
    rcDest.top = rcArrow.CenterY() - nH / 2;
    rcDest.bottom = rcDest.top + nH;
    //The target rectangle must be passed explicitly: PaintStateImage ignores the outer rectangle and uses the image's own align relative to the whole control,
    //which would draw the arrow on the left side of the panel instead of the right side of the title bar
    Image* pImage = this->GetStateImageData(imageType, stateType);
    if (pImage == nullptr) {
        return false;
    }
    return this->PaintImage(pRender, pImage, "", -1, nullptr, &rcDest, nullptr);
}

template<typename InheritType>
int32_t PanelTemplate<InheritType>::EstimateExpandedHeight(int32_t nFallbackHeight)
{
    //Measure once in the expanded state constrained by the current width and with ample available height
    UiRect rc = this->GetRect();
    int32_t nWidth = rc.Width();
    if (nWidth <= 0) {
        nWidth = INT32_MAX / 2;
    }
    UiSize szAvailable(nWidth, INT32_MAX / 2);
    UiEstSize estSize = BaseClass::EstimateSize(szAvailable);
    if (estSize.cy.IsInt32()) {
        int32_t nHeight = estSize.cy.GetInt32();
        if (nHeight >= m_nTitleBarHeight) {
            return nHeight;
        }
    }
    //Use the fallback height when measurement in stretch and similar modes does not produce a fixed pixel value
    return nFallbackHeight > m_nTitleBarHeight ? nFallbackHeight : m_nTitleBarHeight;
}

template<typename InheritType>
void PanelTemplate<InheritType>::OnAnimHeightChanged(int32_t nHeight)
{
    m_nAnimHeight = nHeight;
    //Request parent relayout: EstimateSize returns the current animation height, so the panel shrinks/expands smoothly
    this->ArrangeAncestor();
    this->Invalidate();
}

template<typename InheritType>
void PanelTemplate<InheritType>::OnCollapseAnimFinished(bool bFireEvent)
{
    m_nAnimHeight = -1;
    m_pAnimationPlayer.reset();
    //Restore the user minimum height after expansion ends (keep it relaxed when collapsed, otherwise the resting height is still clamped by min_height)
    if (!m_bCollapsed) {
        EndCollapseLayout();
    }
    //Perform a final layout after the animation ends to restore natural measurement results (no side effects for fixed/auto/stretch)
    this->ArrangeAncestor();
    this->Invalidate();
    if (bFireEvent) {
        this->SendEvent(m_bCollapsed ? kEventCollapse : kEventExpand);
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::StopCollapseAnim()
{
    if (m_pAnimationPlayer == nullptr) {
        return;
    }
    m_pAnimationPlayer->SetCompleteCallback(nullptr);
    m_pAnimationPlayer->SetPlayCallback(nullptr);
    m_pAnimationPlayer->Stop();
    m_pAnimationPlayer.reset();
    m_nAnimHeight = -1;
}

template<typename InheritType>
void PanelTemplate<InheritType>::BeginCollapseLayout()
{
    if (m_nSavedMinHeight < 0) {
        m_nSavedMinHeight = this->GetMinHeight();
        if (m_nSavedMinHeight > m_nTitleBarHeight) {
            this->SetMinHeight(m_nTitleBarHeight, false);
        }
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::EndCollapseLayout()
{
    if (m_nSavedMinHeight >= 0) {
        this->SetMinHeight(m_nSavedMinHeight, false);
        m_nSavedMinHeight = -1;
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::StartCollapseAnim(bool bCollapse, int32_t nFromHeight, bool bFireEvent)
{
    int32_t nToHeight = bCollapse ? m_nTitleBarHeight : EstimateExpandedHeight(m_nExpandedHeight);
    if (nToHeight == nFromHeight) {
        //Start and end heights are equal; no animation needed, go directly to the final state
        m_nAnimHeight = -1;
        if (!bCollapse) {
            EndCollapseLayout();
        }
        this->ArrangeAncestor();
        this->Invalidate();
        if (bFireEvent) {
            this->SendEvent(bCollapse ? kEventCollapse : kEventExpand);
        }
        return;
    }

    //Placeholder at the starting height first to avoid a height jump before the first timer tick
    m_nAnimHeight = nFromHeight;
    this->ArrangeAncestor();

    m_pAnimationPlayer = std::make_unique<AnimationPlayer>();
    AnimationPlayer* pAnimationPlayer = m_pAnimationPlayer.get();
    pAnimationPlayer->SetAnimationType(AnimationType::kAnimationNone);
    //Ease-in for collapse (faster as it closes) and ease-out for expand (slower as it opens), matching common motion feel
    pAnimationPlayer->SetEasingFunctionType(bCollapse ? EaseInCubic : EaseOutCubic);
    if (m_bCollapsePhysics && PhysicsAnimation::IsEnabled()) {
        //Physics animation: transitions using a spring model; duration is only a fallback cap (springs usually settle naturally first)
        const int32_t nMaxMillSeconds = (m_nCollapseAnimMs > 600) ? m_nCollapseAnimMs : 600;
        pAnimationPlayer->SetTotalMillSeconds(nMaxMillSeconds);
        pAnimationPlayer->SetPhysicsType(AnimationPhysicsType::kSpring);
        if ((m_springStiffness > 0.0) && (m_springDamping > 0.0) && (m_springMass > 0.0)) {
            pAnimationPlayer->SetSpringParameters(m_springStiffness, m_springDamping, m_springMass);
        }
    }
    else {
        pAnimationPlayer->SetTotalMillSeconds(m_nCollapseAnimMs);
    }
    pAnimationPlayer->SetFrameIntervalMillSeconds(16); //About 60 FPS
    pAnimationPlayer->SetStartValue(nFromHeight);
    pAnimationPlayer->SetEndValue(nToHeight);

    ControlPtrT<PanelTemplate> pPanel(this);
    AnimationPlayCallback playCallback = [pPanel](int32_t nNewValue) {
        if (pPanel == nullptr) {
            return;
        }
        pPanel->OnAnimHeightChanged(nNewValue);
    };
    pAnimationPlayer->SetPlayCallback(playCallback);

    AnimationCompleteCallback completeCallback = [pPanel, bFireEvent]() {
        if (pPanel == nullptr) {
            return;
        }
        pPanel->OnCollapseAnimFinished(bFireEvent);
    };
    pAnimationPlayer->SetCompleteCallback(completeCallback);
    pAnimationPlayer->Start();
}

template<typename InheritType>
UiEstSize PanelTemplate<InheritType>::EstimateSize(UiSize szAvailable)
{
    if (m_nAnimHeight >= 0) {
        //Animation running: measured height is the current animation height, driving parent layout changes in real time
        UiEstSize estSize = BaseClass::EstimateSize(szAvailable);
        estSize.cy.SetInt32(m_nAnimHeight);
        return estSize;
    }
    UiEstSize estSize = BaseClass::EstimateSize(szAvailable);
    if (m_bCollapsible && m_bCollapsed) {
        //When collapsed, height is fixed to the title bar height and the layout system shrinks it naturally;
        //do not modify its own fixed/auto/stretch height mode; measurement recovers automatically on expansion
        estSize.cy.SetInt32(m_nTitleBarHeight);
    }
    return estSize;
}

template<typename InheritType>
void PanelTemplate<InheritType>::SetPos(UiRect rc)
{
    if (m_nAnimHeight >= 0) {
        //Animation running: presented at the current animation height
        rc.bottom = rc.top + m_nAnimHeight;
    }
    else if (m_bCollapsible && m_bCollapsed) {
        //When collapsed, occupy only the title bar height regardless of the height allocated by the parent
        rc.bottom = rc.top + m_nTitleBarHeight;
    }
    BaseClass::SetPos(rc);

    //Position the title bar slot accordingly (float children do not participate in body layout; Panel places them manually on the right side of the title bar)
    LayoutTitleSlot();

    //Record the actual height at the last full expansion as the start for future collapse animations and the fallback target for expansion
    if ((m_nAnimHeight < 0) && !(m_bCollapsible && m_bCollapsed)) {
        int32_t nHeight = rc.Height();
        if (nHeight > m_nTitleBarHeight) {
            m_nExpandedHeight = nHeight;
        }
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    if ((m_nAnimHeight < 0) && m_bCollapsible && m_bCollapsed) {
        //Collapsed resting state: no body child controls are painted, but the title bar slot (and its children) remain visible
        Control* pSlot = GetTitleSlotControl();
        if ((pSlot != nullptr) && pSlot->IsVisible()) {
            pSlot->AlphaPaint(pRender, rcPaint);
        }
        return;
    }
    if (m_nAnimHeight >= 0) {
        //Animation running: children are laid out at full positions and clipped to the current panel rectangle, producing a height reveal effect
        UiRect rcClip = this->GetRect();
        float fRoundWidth = 0;
        float fRoundHeight = 0;
        bool bHasRound = this->GetBorderRound(fRoundWidth, fRoundHeight);
        int32_t nClipState = bHasRound
            ? pRender->ClipRoundRect(rcClip, fRoundWidth, fRoundHeight, true)
            : pRender->ClipRect(rcClip, true);
        BaseClass::PaintChild(pRender, rcPaint);
        pRender->RestoreClip(nClipState);
        return;
    }
    BaseClass::PaintChild(pRender, rcPaint);
}

template<typename InheritType>
Control* PanelTemplate<InheritType>::FindControl(FINDCONTROLPROC Proc, void* pProcData,
                                                  uint32_t uFlags, const UiPoint& ptMouse,
                                                  const UiPoint& scrollPos)
{
    if (m_bCollapsible && m_bCollapsed && ((uFlags & UIFIND_HITTEST) != 0)) {
        //Hit testing when collapsed: body children do not receive mouse events, but the title bar slot (and its inner buttons, etc.) remains usable
        Control* pSlot = GetTitleSlotControl();
        if ((pSlot != nullptr) && pSlot->IsVisible() && pSlot->GetRect().ContainsPt(ptMouse)) {
            Control* pHit = pSlot->FindControl(Proc, pProcData, uFlags, ptMouse, scrollPos);
            if (pHit != nullptr) {
                return pHit;
            }
        }
        //Other areas match only the panel itself; lookup by name/condition (non-HITTEST) is unaffected
        return Control::FindControl(Proc, pProcData, uFlags, ptMouse, scrollPos);
    }
    return BaseClass::FindControl(Proc, pProcData, uFlags, ptMouse, scrollPos);
}

template<typename InheritType>
bool PanelTemplate<InheritType>::ButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonUp(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    if (m_bCollapsible && this->IsEnabled()) {
        //Do not toggle collapse state when the click event comes from a child control (such as interactive controls on the title bar)
        Control* pSender = msg.GetSender();
        if (pSender == static_cast<Control*>(this)) {
            //msg.ptMouse is in window client coordinates, while GetRect() returns virtual content coordinates when this control is inside a scroll container,
            //so the scroll offset must be added before hit testing (same as Slider), otherwise clicking the title bar after scrolling will not collapse it
            UiPoint ptMouse(msg.ptMouse);
            ptMouse.Offset(this->GetScrollOffsetInScrollBox());
            bool bHit = false;
            UiRect rcTitle = GetTitleBarRect();
            if (rcTitle.ContainsPt(ptMouse)) {
                if (m_collapseTrigger == CollapseTrigger::kArrow) {
                    bHit = GetArrowRect().ContainsPt(ptMouse);
                }
                else {
                    //The title bar slot area does not trigger collapse (interactive controls are placed in the slot)
                    Control* pSlot = GetTitleSlotControl();
                    bHit = !((pSlot != nullptr) && pSlot->IsVisible()
                             && pSlot->GetRect().ContainsPt(ptMouse));
                }
            }
            if (bHit) {
                ToggleCollapsed();
            }
        }
    }
    return bRet;
}

template<typename InheritType>
void PanelTemplate<InheritType>::PaintText(IRender* pRender)
{
    BaseClass::PaintText(pRender);
    if (pRender == nullptr) {
        return;
    }

    UiRect rcTitle = GetTitleBarRect();
    if (rcTitle.IsEmpty()) {
        return;
    }

    //Paint the title bar background: if the panel has rounded corners, intersect-clip with the panel rounded region so the title bar top corners follow the radius while the bottom stays square
    float fRoundWidth = 0;
    float fRoundHeight = 0;
    bool bHasRound = this->GetBorderRound(fRoundWidth, fRoundHeight);
    int32_t nClipState = -1;
    if (!m_titleBkColor.empty()) {
        if (bHasRound) {
            //Note: the 4th parameter of ClipRoundRect is bIntersect and must be true (paint inside the rounded region);
            //passing false uses kDifference inverse clipping, which cuts out the title background/text/arrow entirely
            nClipState = pRender->ClipRoundRect(this->GetRect(), fRoundWidth, fRoundHeight, true);
        }
        UiColor bkColor = this->GetUiColor(m_titleBkColor.c_str());
        if (!bkColor.IsEmpty()) {
            pRender->FillRect(UiRectF::MakeFromRect(rcTitle), bkColor);
        }
    }

    //Title text color
    UiColor textColor;
    if (!m_titleTextColor.empty()) {
        textColor = this->GetUiColor(m_titleTextColor.c_str());
    }
    if (textColor.IsEmpty()) {
        textColor = this->GetUiColor("text_default");
    }

    //Title font
    std::string fontId = m_titleFontId.c_str();
    if (fontId.empty()) {
        fontId = "system_bold_14";
    }
    IFont* pFont = this->GetIFontById(fontId);

    //Paint the collapse/expand arrow (shown on the right or left side of the title bar when collapsible, determined by arrow_align): prefer state images, otherwise use a glyph
    int32_t nArrowWidth = 0;
    if (m_bCollapsible) {
        nArrowWidth = m_nTitleBarHeight; //Arrow area width equals title bar height, ensuring a square hot zone
        UiRect rcArrow = GetArrowRect();
        if (!PaintArrowImage(pRender, rcArrow)) {
            //When no arrow image is configured, draw a vector triangle to avoid the U+25B6 glyph being rendered as an emoji-style white triangle on blue on Windows:
            //Points right when collapsed and resting; points down in other states (expanded/animation)
            IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
            ASSERT(pRenderFactory != nullptr);
            if (pRenderFactory != nullptr) {
                //Use the accent color on hover, matching the behavior of arrows with hover images (text color unchanged)
                UiColor arrowColor = textColor;
                if (this->GetState() == kControlStateHot) {
                    UiColor accentColor = this->GetUiColor("color_accent");
                    if (!accentColor.IsEmpty()) {
                        arrowColor = accentColor;
                    }
                }
                const float fPad = rcArrow.Width() * 0.32f; //Padding between the triangle and hot zone edges
                const float fL = (float)rcArrow.left + fPad;
                const float fT = (float)rcArrow.top + fPad;
                const float fR = (float)rcArrow.right - fPad;
                const float fB = (float)rcArrow.bottom - fPad;
                const float fCx = (fL + fR) / 2.0f;
                const float fCy = (fT + fB) / 2.0f;
                UiPointF pts[3];
                if (m_bCollapsed && (m_nAnimHeight < 0)) {
                    pts[0] = UiPointF(fL, fT); //Right-pointing triangle
                    pts[1] = UiPointF(fL, fB);
                    pts[2] = UiPointF(fR, fCy);
                }
                else {
                    pts[0] = UiPointF(fL, fT); //Down-pointing triangle
                    pts[1] = UiPointF(fR, fT);
                    pts[2] = UiPointF(fCx, fB);
                }
                std::unique_ptr<IPath> pPath(pRenderFactory->CreatePath());
                pPath->AddPolygon(pts, 3);
                pPath->Close();
                std::unique_ptr<IBrush> pBrush(pRenderFactory->CreateBrush(arrowColor));
                pRender->FillPath(pPath.get(), pBrush.get());
            }
        }
    }

    //Paint the title text (vertically centered; horizontal alignment determined by title_text_align; bounds avoid both slot and arrow areas)
    if (!m_title.empty()) {
        const int32_t nTextPadding = this->Dpi().GetScaleInt(8);
        UiRect rcText = rcTitle;
        rcText.left += nTextPadding;
        rcText.right -= nTextPadding;
        if (nArrowWidth > 0) {
            //Reserve the whole side where the arrow is; text does not overlap the arrow
            if (m_arrowAlign == ArrowAlign::kLeft) {
                rcText.left += nArrowWidth;
            }
            else {
                rcText.right -= nArrowWidth;
            }
        }
        Control* pSlot = GetTitleSlotControl();
        if ((pSlot != nullptr) && pSlot->IsVisible()) {
            UiRect rcSlot = pSlot->GetRect();
            if (!rcSlot.IsEmpty() && (rcSlot.left > rcTitle.left) && (rcSlot.left < rcText.right)) {
                rcText.right = rcSlot.left - this->Dpi().GetScaleInt(6);
            }
        }
        rcText.Validate();

        DrawStringParam drawParam;
        drawParam.textRect = rcText;
        drawParam.dwTextColor = textColor;
        drawParam.pFont = pFont;
        drawParam.uFormat = m_uTitleTextHAlign | TEXT_VCENTER | TEXT_SINGLELINE | TEXT_END_ELLIPSIS;
        pRender->DrawString(m_title.c_str(), drawParam);
    }

    if (nClipState >= 0) {
        pRender->RestoreClip(nClipState);
    }
}

template<typename InheritType>
void PanelTemplate<InheritType>::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!this->Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    //During a DPI change, terminate the collapse animation and jump directly to the logical state to avoid interpolating height with the old scale
    StopCollapseAnim();

    //First scale the title bar height and user content padding
    m_nTitleBarHeight = this->Dpi().GetScaleInt(m_nTitleBarHeight, nOldDpiScale);
    m_contentPadding = this->Dpi().GetScalePadding(m_contentPadding, nOldDpiScale);
    m_nExpandedHeight = this->Dpi().GetScaleInt(m_nExpandedHeight, nOldDpiScale);
    if (m_nSavedMinHeight >= 0) {
        //If a minimum height was saved before collapse, scale it with the new DPI first
        m_nSavedMinHeight = this->Dpi().GetScaleInt(m_nSavedMinHeight, nOldDpiScale);
        if (m_bCollapsed) {
            //Collapsed state: relax again using the new title bar height so collapsed layout remains effective
            if (m_nSavedMinHeight > m_nTitleBarHeight) {
                this->SetMinHeight(m_nTitleBarHeight, false);
            }
        }
        else {
            //Expanded animation interrupted: restore the user-configured minimum height so the minimum is not permanently relaxed
            this->SetMinHeight(m_nSavedMinHeight, false);
            m_nSavedMinHeight = -1;
        }
    }

    //The base class writes old merged padding into base storage (SetPadding is non-virtual and cannot be intercepted),
    //so after returning, re-merge and overwrite using the scaled title bar height and content padding
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    ApplyContentPadding();
}

/** Panel control / horizontal panel / vertical panel
*/
typedef PanelTemplate<Box>  Panel;
typedef PanelTemplate<HBox> PanelHBox;
typedef PanelTemplate<VBox> PanelVBox;

}

#endif // UI_BOX_PANEL_H_
