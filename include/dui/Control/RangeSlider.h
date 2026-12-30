#ifndef UI_CONTROL_RANGE_SLIDER_H_
#define UI_CONTROL_RANGE_SLIDER_H_

#include "dui/Control/Progress.h"
#include "dui/Image/StateImage.h"
#include <string>
#include <vector>

namespace ui
{

/** Dual-thumb range selection control
*  Two thumbs, low and high, sit on a single track; dragging a thumb adjusts the range, and the selected range is highlighted.
*  Commonly used for range filtering scenarios such as prices / time.
*/
class DUI_API RangeSlider : public Progress
{
    typedef Progress BaseClass;
public:
    /** Range value (used for the kEventValueChanged event, carrying both the low and high values)
    */
    struct RangeValue
    {
        double lowValue = 0;    //Low value
        double highValue = 0;   //High value
    };

    /** Scale marks: tick dots on the track and their labels
    */
    struct SliderMark
    {
        double value = 0;       //Numeric value corresponding to the tick
        std::string label;          //Tick label text (when empty, only the tick dot is drawn)
        std::string labelColor;     //Tick label color (semantic color name or color value; uses mark_label_color when empty)
    };

public:
    explicit RangeSlider(Window* pWindow);
    virtual ~RangeSlider() override;

    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void HandleEvent(const EventArgs& msg) override;
    virtual void PaintStateImages(IRender* pRender) override;
    virtual void ClearImageCache() override;

    /** Update the control size and layout when DPI changes
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Get the low value
    */
    double GetLowValue() const { return m_fLowValue; }

    /** Set the low value (automatically clamped to [min, high - min_range], triggers the value changed event)
    * @param [in] fValue Low value to set
    */
    void SetLowValue(double fValue);

    /** Set the low value (does not trigger the kEventValueChanged event; used internally to synchronize values)
    */
    void SetLowValueNoEvent(double fValue);

    /** Get the high value (equivalent to GetValue())
    */
    double GetHighValue() const { return GetValue(); }

    /** Set the high value (automatically clamped to [low + min_range, max], triggers the value changed event)
    * @param [in] fValue High value to set
    */
    void SetHighValue(double fValue);

    /** Set the high value (does not trigger the kEventValueChanged event)
    */
    void SetHighValueNoEvent(double fValue);

    /** Set both the low and high values at once (automatically clamped; triggers one value changed event)
    * @param [in] fLowValue  Low value
    * @param [in] fHighValue High value
    */
    void SetRange(double fLowValue, double fHighValue);

    /** Set both the low and high values at once (does not trigger the kEventValueChanged event)
    */
    void SetRangeNoEvent(double fLowValue, double fHighValue);

    /** Get the minimum gap between the two thumbs (minimum difference between low and high), default 0
    */
    double GetMinRange() const { return m_fMinRange; }

    /** Set the minimum gap between the two thumbs
    * @param [in] fMinRange Minimum gap; values less than 0 are treated as 0
    */
    void SetMinRange(double fMinRange);

    /** Set the thumb size (both thumbs share the same size)
    * @param [in] szXY Size to set
    * @param [in] bNeedDpiScale Whether to apply DPI scaling
    */
    void SetThumbSize(UiSize szXY, bool bNeedDpiScale);

    /** Get the thumb size
    */
    UiSize GetThumbSize() const;

    /** Get the rectangle of the low thumb (left / bottom)
    */
    UiRect GetLowThumbRect() const { return ThumbRectFromValue(GetLowValue()); }

    /** Get the rectangle of the high thumb (right / top)
    */
    UiRect GetHighThumbRect() const { return ThumbRectFromValue(GetHighValue()); }

    /** Get the low thumb image for the specified state
    * @param[in] stateType State identifier to get; see the ControlStateType enum
    */
    std::string GetThumbStateImage(ControlStateType stateType) const;

    /** Set the low thumb image for the specified state
    * @param[in] stateType State identifier to set; see the ControlStateType enum
    * @param[in] strImage Image location to set
    */
    void SetThumbStateImage(ControlStateType stateType, const std::string& strImage);

    /** Get the high thumb image for the specified state
    * @param[in] stateType State identifier to get; see the ControlStateType enum
    */
    std::string GetHighThumbStateImage(ControlStateType stateType) const;

    /** Set the high thumb image for the specified state (falls back to the low thumb image when empty)
    * @param[in] stateType State identifier to set; see the ControlStateType enum
    * @param[in] strImage Image location to set
    */
    void SetHighThumbStateImage(ControlStateType stateType, const std::string& strImage);

    /** Set the color of the highlighted range (selected portion) (semantic color name or color value; falls back to progress_color when empty)
    */
    void SetRangeColor(const std::string& strColor);

    /** Get the color of the highlighted range
    */
    const std::string& GetRangeColor() const { return m_strRangeColor; }

    /** Set the corner radius of the highlighted range (pixels; scaled by the current DPI when drawing; default 0 for square corners)
    */
    void SetRangeRadius(int32_t nRadius);

    /** Get the corner radius of the highlighted range
    */
    int32_t GetRangeRadius() const { return m_nRangeRadius; }

    /** Set whether pressing the left mouse button (on the track area) immediately jumps the value to the click position
    * @param [in] bEnable true to jump immediately (default), false to keep the old behavior of "jump only when the mouse button is released"
    */
    void SetClickToJump(bool bEnable);

    /** Get whether pressing the left mouse button (on the track area) immediately jumps the value
    */
    bool IsClickToJump() const { return m_bClickToJump; }

    /** Whether to always show the value tooltips (true: both thumbs' tooltips are always shown; false: shown while dragging or hovering that thumb, and hidden 1 second after releasing the mouse button)
    */
    bool IsTooltipOpen() const { return m_bTooltipOpen; }

    /** Set whether to always show the value tooltips
    */
    void SetTooltipOpen(bool bOpen);

    /** Get the text format for value tooltips (automatically formats the value when empty)
    */
    const std::string& GetTooltipFormat() const { return m_strTooltipFormat; }

    /** Set the text format for value tooltips (uses floating-point placeholders such as %f / %.0f, for example "%.0f")*/
    void SetTooltipFormat(const std::string& strFormat);

    /** Set the language ID of the value tooltip text format (takes priority over tooltip_format; refreshes automatically when the language changes)*/
    void SetTooltipFormatId(const std::string& strFormatId);

    /** Set the background color of value tooltips (semantic color name or color value, default bg_tooltip)*/
    void SetTooltipBkColor(const std::string& strColor);

    /** Set the text color of value tooltips (semantic color name or color value, default text_tooltip)*/
    void SetTooltipTextColor(const std::string& strColor);

    /** Get the list of scale marks
    */
    const std::vector<SliderMark>& GetMarks() const { return m_marks; }

    /** Set the list of scale marks
    */
    void SetMarks(const std::vector<SliderMark>& marks);

    /** Set scale marks (string form)
    * Syntax: value=label@color|value=label|value; multiple marks are separated by |;
    * For example "0=0°C|26=26°C|37=37°C|100=100°C@color_error" (label and color are optional)
    */
    void SetMarks(const std::string& strMarks);

    /** Set the color of tick dots (semantic color name or color value, default text_disabled)*/
    void SetMarkColor(const std::string& strColor);

    /** Set the color of tick labels (semantic color name or color value, default text_muted)*/
    void SetMarkLabelColor(const std::string& strColor);

    /** Set the diameter of tick dots (pixels, default 4, automatically DPI-scaled)*/
    void SetMarkDotSize(int32_t nSize, bool bNeedDpiScale);

    /** Set the distance between tick labels and the track (pixels, default 6, automatically DPI-scaled)*/
    void SetMarkLabelGap(int32_t nGap, bool bNeedDpiScale);

    /** Whether to snap values to the nearest scale mark (default false)
    * When enabled, dragging / clicking the track and values set via SetXXX all snap to the tick values in marks
    */
    void SetSnapToMarks(bool bSnap);
    bool IsSnapToMarks() const { return m_bSnapToMarks; }

    /** Whether to highlight the range between the two thumbs (default true; when false, highlights the two ranges outside the thumbs)*/
    void SetIncluded(bool bIncluded);
    bool IsIncluded() const { return m_bIncluded; }

    /** Called when the language changes (the tooltip_format_id text needs to be refreshed)
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** Listen for the range value change event
    * @param [in] callback Callback function after the range value changes
    * @param [in] callbackID ID corresponding to the callback function (used to remove the callback function)
    * Parameter description:
    *   wParam: 1 (range mode flag)
    *   lParam: 0
    *   pEventData: Points to RangeValue (containing lowValue / highValue),
    *               valid only during this callback dispatch; do not save this pointer
    * Recommended usage:
    *   if (msg.pEventData != nullptr) {
    *       auto* pRange = static_cast<const ui::RangeSlider::RangeValue*>(msg.pEventData);
    *       // Read pRange->lowValue / pRange->highValue
    *   }
    */
    void AttachRangeChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

protected:
    /** Calculate the thumb rectangle for the specified value (including clamping)
    * @param [in] fValue Progress value
    */
    UiRect ThumbRectFromValue(double fValue) const;

    /** Calculate the range rectangle for the specified value (relative coordinates with the control's top-left corner as origin, including clamping)
    *  Horizontal: rc.right is the horizontal fill amount for this value; Vertical: rc.top is the vertical start position for this value
    * @param [in] fValue Progress value
    */
    UiRect CalcRangeRect(double fValue) const;

    /** Calculate the corresponding progress value from the mouse position (with clamping)
    * @param [in] ptMouse Coordinates within the control
    */
    double ValueFromMousePt(const UiPoint& ptMouse) const;

    /** Snap the value to the nearest mark (returned unchanged when snapping is disabled or there are no marks)
    */
    double SnapValueToMark(double fValue) const;

    /** Clamp the low value to the interval [min, high - min_range]
    */
    void ClampLowValue();

private:
    /** Thumb identifier
    */
    enum ThumbPart : uint8_t
    {
        kThumbNone = 0, //None
        kThumbLow,      //Low thumb
        kThumbHigh      //High thumb
    };

    /** Dispatch the range value change event (not dispatched when m_bMuteRangeEvent is true)
    */
    void EmitRangeChanged();

    /** Draw a single thumb
    * @param [in] pRender Drawing interface
    * @param [in] part Thumb to draw (low / high)
    */
    void PaintThumb(IRender* pRender, ThumbPart part);

    /** Draw tick dots and tick labels
    */
    void PaintMarks(IRender* pRender);

    /** Draw value tooltips (drawing is decided by tooltip_open and the dragging / hovering / delayed-hide state)
    */
    void PaintTooltips(IRender* pRender);

    /** Draw the value tooltip for a single thumb
    */
    void PaintTooltip(IRender* pRender, ThumbPart part);

    /** Get the text to display in the value tooltip
    */
    std::string GetTooltipText(double fValue) const;

    /** Default number formatting (integers have no decimal point; decimals keep at most two digits with trailing zeros removed)
    */
    std::string AutoFormatValue(double fValue) const;

    /** Calculate the position of a tick value within the control (x coordinate for horizontal, y coordinate for vertical, both relative to the control's top-left corner)
    */
    int32_t MarkPosFromValue(double fValue) const;

    /** Invalidate the extended area including value tooltips / tick labels (this content may be drawn outside the control rectangle)
    */
    void InvalidateExtras();

    /** Cancel the pending tooltip hide task
    */
    void CancelTooltipHideTask();

    /** Start keeping the tooltip of the specified thumb visible (valid until dragging / hovering ends)
    */
    void KeepTooltip(ThumbPart part);

    /** Hide the tooltip with a delay (called after dragging ends)
    */
    void ScheduleTooltipHide();

    /** Low value
    */
    double m_fLowValue;

    /** Minimum gap between the two thumbs
    */
    double m_fMinRange;

    /** Thumb size (raw value before scaling)
    */
    UiSize m_szThumb;

    /** Image of the low thumb
    */
    StateImage m_thumbStateImage;

    /** Image of the high thumb (falls back to the low thumb image when empty)
    */
    StateImage m_highThumbStateImage;

    /** Highlighted range color
    */
    std::string m_strRangeColor;

    /** Corner radius of the highlighted range (raw value before scaling)
    */
    int32_t m_nRangeRadius;

    /** Whether pressing the track jumps immediately (default true)
    */
    bool m_bClickToJump;

    /** Whether range value change events are suppressed (true during SetXXXNoEvent)
    */
    bool m_bMuteRangeEvent;

    /** Whether the high value has been set (when not set, the low value is not constrained by the "minimum gap", allowing free assignment during initialization)
    */
    bool m_bHighValueSet;

    /** Thumb currently being dragged
    */
    ThumbPart m_dragThumb;

    /** Thumb currently hovered by the mouse
    */
    ThumbPart m_hoverThumb;

    /** Whether to always show value tooltips
    */
    bool m_bTooltipOpen;

    /** Thumb whose tooltip remains visible after dragging / hovering ends (kThumbNone means none)
    */
    ThumbPart m_keepTooltipThumb;

    /** Timer task ID for delayed tooltip hiding (0 means no pending task)
    */
    size_t m_nTooltipHideTaskId;

    /** Suppress hover tooltip display after delayed hiding, until the mouse leaves the control and enters again
    */
    bool m_bTooltipSuppressed;

    /** Value tooltip text format (automatically formats the value when empty)
    */
    std::string m_strTooltipFormat;

    /** Language ID of the value tooltip text format
    */
    std::string m_strTooltipFormatId;

    /** Value tooltip background color
    */
    std::string m_strTooltipBkColor;

    /** Value tooltip text color
    */
    std::string m_strTooltipTextColor;

    /** List of scale marks (in ascending order by value)
    */
    std::vector<SliderMark> m_marks;

    /** Tick dot color
    */
    std::string m_strMarkColor;

    /** Tick label color
    */
    std::string m_strMarkLabelColor;

    /** Tick dot diameter (raw value before scaling)
    */
    int32_t m_nMarkDotSize;

    /** Distance between tick labels and the track (raw value before scaling)
    */
    int32_t m_nMarkLabelGap;

    /** Whether to snap values to the nearest mark
    */
    bool m_bSnapToMarks;

    /** Whether to highlight the range between the two thumbs (when false, highlights the two ranges outside the thumbs)
    */
    bool m_bIncluded;

    /** Cached drawing parameters for thumb images
    */
    UiString m_sImageModify;
};

} // namespace ui

#endif // UI_CONTROL_RANGE_SLIDER_H_
