#ifndef UI_CONTROL_CALENDAR_FLYOUT_H_
#define UI_CONTROL_CALENDAR_FLYOUT_H_

#include "dui/Control/Flyout.h"
#include "dui/Control/Button.h"
#include "dui/Control/Calendar.h"
#include <ctime>
#include <functional>
#include <vector>

namespace ui
{

class Calendar;
class SpinBox;

/** Calendar previous/next month navigation button: custom-drawn vector chevron (left/right), replacing the previous font-dependent ‹ / › characters.
 *
 *  Background: the original implementation used text="&#x2039;"(‹) / "&#x203A;"(›) as navigation arrows. These two characters belong to the "General Punctuation" block
 *        and depend on the runtime font having the corresponding glyphs; they may render as tofu boxes when the font is missing or the fallback chain cannot reach a suitable font.
 *        After switching to vector drawing (IRender + IPath), rendering is consistent across platforms and independent of font memory.
 *
 *  Behavior: the icon color follows the button text's current state color (normal/hovered/pushed); direction is specified by the XML direction attribute
 *        (left=previous month, right=next month, left_year/right_year=previous year/next year, double chevron).
 *        Navigation buttons remain available throughout the flyout's lifetime, so they are always drawn.
 */
class DUI_API CalendarNavButton : public Button
{
    typedef Button BaseClass;
public:
    enum class Direction
    {
        kLeft,      // Previous month: ‹
        kRight,     // Next month: ›
        kLeftYear,  // Previous year: «
        kRightYear, // Next year: »
    };

    explicit CalendarNavButton(Window* pWindow) : Button(pWindow), m_direction(Direction::kLeft) {}
    CalendarNavButton(const CalendarNavButton&) = delete;
    CalendarNavButton& operator=(const CalendarNavButton&) = delete;
    virtual ~CalendarNavButton() override = default;

    /** Custom painting: paint the button itself first (background/border), then draw the vector chevron (left/right) in the center
     */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;

protected:
    /** Parse the direction attribute from the XML (left/right); the other attributes are handled by the base class
     */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

private:
    /** Resolve the icon color: it matches the current state color of the button text (falling back normal -> hovered -> pushed)
     */
    UiColor GetArrowColor() const;

    Direction m_direction; // Direction of the arrow
};

/** Calendar flyout window (CalendarFlyout): hosts the Calendar control on top of Flyout
 *
 *  Features:
 *  1. Creates the Calendar control, the header navigation (previous month/title/next month) and the bottom buttons (today/clear) internally
 *  2. Three-level view navigation (month/year/ten-year): click the title to switch
 *  3. Single mode: closes automatically after a date is selected and fires the callback
 *  4. Range mode: closes automatically after a range is selected and fires the callback
 *
 *  Usage:
 *  @code
 *      ui::CalendarFlyout* pFlyout = new ui::CalendarFlyout(this);
 *      pFlyout->ShowAt(pAnchorButton, initialDate, ui::Flyout::Placement::Bottom);
 *      pFlyout->AttachDateSelectedEx([](WPARAM wParam, LPARAM lParam, const ui::Calendar::DateRange* pRange) {
 *          // wParam: 0 = single mode, 1 = range mode
 *          // lParam: in single mode, the time_t value of the selected date; meaningless in range mode
 *          // pRange: non-null only in range mode, holds the complete 64-bit start/end
 *          return true;
 *      });
 *  @endcode
 */
class DUI_API CalendarFlyout : public Flyout
{
    typedef Flyout BaseClass;
public:
    /** Constructor
    * @param [in] pParentWindow The parent window (the anchor control must belong to this window)
    */
    explicit CalendarFlyout(Window* pParentWindow);
    CalendarFlyout(const CalendarFlyout& r) = delete;
    CalendarFlyout& operator=(const CalendarFlyout& r) = delete;
    virtual ~CalendarFlyout() override = default;

    /** Show the calendar flyout around the anchor control
    * @param [in] pAnchor The anchor control
    * @param [in] initDate The initially selected date (single mode) or the range start date (range mode)
    * @param [in] placement The desired popup placement
    * @return Returns true on success
    */
    bool ShowAt(Control* pAnchor, const struct tm& initDate, Placement placement = Placement::Bottom);

    /** Set the selection mode
    * @param [in] mode 0 = single mode, 1 = range mode
    */
    void SetMode(int32_t mode);

    /** Get the selection mode
    */
    int32_t GetMode() const { return m_mode; }

    /** Set the initial range used by range selection
    * @param [in] start The start date
    * @param [in] end The end date
    */
    void SetInitRange(const struct tm& start, const struct tm& end);

    /** Set the first day of the week
    * @param [in] dayOfWeek 0 = Sunday, 1 = Monday (default 1)
    */
    void SetFirstDayOfWeek(int32_t dayOfWeek);

    /** Set the limits of the selectable date range
    * @param [in] minDate The minimum date (yyyy-mm-dd, empty means unlimited)
    * @param [in] maxDate The maximum date (yyyy-mm-dd, empty means unlimited)
    */
    void SetDateLimit(const std::string& minDate, const std::string& maxDate);

    /** Set the time selection mode (must be called before ShowAt)
    * @param [in] bShowCalendar true=calendar+time; false=time selection only (no calendar)
    * @param [in] bShowSeconds true=show the seconds column; false=hours:minutes only
    */
    void SetTimeMode(bool bShowCalendar, bool bShowSeconds);

    /** Set application-disabled dates
    * @param [in] disabledDates List text; separate multiple items with ',' or ';';
    *            each item is yyyy-mm-dd or yyyy-mm-dd~yyyy-mm-dd; invalid items are ignored
    */
    void SetDisabledDates(const std::string& disabledDates);

    /** Clear application-disabled dates
    */
    void ClearDisabledDates();

    /** Set disabled weekdays
    * @param [in] disabledWeekdays List text; separate multiple items with ',' or ';';
    *            each item is sunday/sun/0 ... saturday/sat/6 (0=Sunday)
    */
    void SetDisabledWeekdays(const std::string& disabledWeekdays);

    /** Clear disabled weekdays
    */
    void ClearDisabledWeekdays();

    /** Callback type for the date-time selection completed event (fired when "OK" is clicked in time mode)
    * @param [in] dateTime Complete date-time (normalized)
    */
    typedef std::function<void(const struct tm& dateTime)> DateTimeSelectedEvent;

    /** Listen for the date-time selection completed event
    */
    void AttachDateTimeSelected(const DateTimeSelectedEvent& callback);

    /** Callback type for the date selection completed event (fired after selecting a date/range and before closing automatically)
    * @param [in] wParam 0=single mode, 1=range mode
    * @param [in] lParam In single mode, the time_t value of the selected date; meaningless in range mode.
    * @note This callback applies only to single mode; for range mode use DateSelectedExEvent instead (which can read the complete 64-bit start/end values).
    */
    typedef std::function<void(WPARAM wParam, LPARAM lParam)> DateSelectedEvent;

    /** Listen for the date selection event (two-parameter signature, single mode only)
    * @param [in] callback The callback function
    */
    void AttachDateSelected(const DateSelectedEvent& callback);

    /** Callback type of the date selection event (recommended, carries the complete 64-bit start and end values)
    * @param [in] wParam 0 = single mode, 1 = range mode
    * @param [in] lParam In single mode, the time_t value of the selected date; meaningless in range mode
    * @param [in] pRange Non-null only in range mode (wParam == 1), points to Calendar::DateRange (which holds the complete 64-bit
    *            start/end); it is nullptr in single mode. The pointer is valid only during this callback and must not be kept.
    */
    typedef std::function<void(WPARAM wParam, LPARAM lParam, const Calendar::DateRange* pRange)> DateSelectedExEvent;

    /** Listen for the date selection event (three-parameter signature, which can obtain the complete 64-bit range values)
    * @param [in] callback The callback function
    */
    void AttachDateSelectedEx(const DateSelectedExEvent& callback);

    /** Listen for the clear-date event (fired when the "Clear" button is clicked)
    */
    typedef std::function<void()> DateClearedEvent;
    void AttachDateCleared(const DateClearedEvent& callback);

public:
    //WindowImplBase interface
    //Note: do not override GetSkinFolder/GetSkinFile — the Flyout base class implementation returns m_skinFolder (the parent window resource path)
    //and m_xml (the embedded XML passed to ShowAt); overriding them to return empty will cause window XML loading to fail and creation to be destroyed
    /// Override base class methods to provide custom behavior; see the base class declaration
    virtual void OnInitWindow() override;

    /** Keyboard navigation: intercept the arrow keys/PgUp/PgDn/Enter/Space and forward them to the inner Calendar;
     *  Esc is still handled by the Flyout base class (it closes the flyout).
     */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Initialize the inner controls
    */
    void InitControls();

    /** Generate the flyout XML for the current mode (calendar/calendar+time/time only)
    */
    std::string BuildXml() const;

    /** Compose the complete currently selected date-time (normalized)
    */
    struct tm ComposeValue() const;

    /** OK button click
    */
    void OnOkClicked();

    /** Cancel button click
    */
    void OnCancelClicked();

    /** Update the title text (according to the current view mode)
    */
    void UpdateTitle();

    /** Click handler for the previous month/previous year
    */
    void OnPrevClicked();

    /** Click handler for the next month/next year
    */
    void OnNextClicked();

    /** Previous year click handler (switches by year in month view)
    */
    void OnPrevYearClicked();

    /** Next year click handler (switches by year in month view)
    */
    void OnNextYearClicked();

    /** Title click handler (switch view mode)
    */
    void OnTitleClicked();

    /** Today button click
    */
    void OnTodayClicked();

    /** Clear button click
    */
    void OnClearClicked();

    /** Date changed event of the calendar control
    */
    void OnCalendarDateChanged(const EventArgs& msg);

    /** Build a kEventKeyDown event and forward it to Calendar::HandleKeyDown (for OnKeyDownMsg to call)
     */
    bool HandleCalendarKey(Calendar* pCalendar, VirtualKeyCode vkCode, uint32_t modifierKey);

    /** Get the inner Calendar control
    */
    Calendar* GetCalendar() const;

private:
    /** Selection mode: 0 = single mode, 1 = range mode
    */
    int32_t m_mode;

    /** Initial date (single mode)
    */
    struct tm m_initDate;
    bool m_bHasInitDate;

    /** Initial range (range mode)
    */
    struct tm m_initRangeStart;
    struct tm m_initRangeEnd;
    bool m_bHasInitRange;

    /** First day of the week
    */
    int32_t m_firstDayOfWeek;

    /** Limits of the selectable date range
    */
    std::string m_minDate;
    std::string m_maxDate;

    /** Application-disabled dates list text
    */
    std::string m_disabledDates;

    /** Disabled weekdays list text
    */
    std::string m_disabledWeekdays;

    /** Time selection mode: whether to show time / calendar / seconds
    */
    bool m_bTimeMode;
    bool m_bShowCalendar;
    bool m_bShowSeconds;

    /** Inner control pointers
    */
    Button* m_pTitleBtn;
    Control* m_pPrevYearBtn;
    Control* m_pNextYearBtn;
    Control* m_pCalendar;
    SpinBox* m_pHourSpin;
    SpinBox* m_pMinSpin;
    SpinBox* m_pSecSpin;

    /** Date-time selection completed callbacks (time mode)
    */
    std::vector<DateTimeSelectedEvent> m_dateTimeSelectedCallbacks;

    /** Date selection callback (old two-parameter version)
    */
    std::vector<DateSelectedEvent> m_dateSelectedCallbacks;

    /** Date selection callback (extended three-parameter version, carries the complete 64-bit range)
    */
    std::vector<DateSelectedExEvent> m_dateSelectedExCallbacks;

    /** Clear-date callback
    */
    std::vector<DateClearedEvent> m_dateClearedCallbacks;
};

} // namespace ui

#endif // UI_CONTROL_CALENDAR_FLYOUT_H_
