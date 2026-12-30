#ifndef _UI_CONTROL_DATETIME_H_
#define _UI_CONTROL_DATETIME_H_

#include "dui/Control/Label.h"
#include "dui/Box/HBox.h"
#include <dui/Core/ControlPtrT.h>
#include <ctime>
#include <memory>

namespace ui
{
/** Date time selection control
*/
class DateTimeWnd;
class CalendarFlyout;
class DUI_API DateTime : public LabelTemplate<HBox>
{
    typedef LabelTemplate<HBox> BaseClass;
    friend class DateTimeWnd;
public:
    explicit DateTime(Window* pWindow);
    DateTime(const DateTime& r) = delete;
    DateTime& operator=(const DateTime& r) = delete;
    virtual ~DateTime() override;

public:
    /** Initialize with the local time
    */
    void InitLocalTime();

    /** Clear the date time value
    */
    void ClearTime();

    /** Reset the "suppress reopen" state of the calendar flyout
    *  Note: after the calendar flyout closes, the DateTime control sets an internal suppress flag so that the flyout is not reopened immediately when focus returns to the control;
    *  when the control is reused as an editor (for example the date cell editor of ListCtrl), this function must be called before entering edit mode to clear that state,
    *  so the flyout can open normally when the control regains focus.
    */
    void ResetCalendarFlyoutState();

    /** Close the open calendar flyout (a no-op when it is not open)
    *  Note: when the control is reused as an editor (for example the date cell editor of ListCtrl),
    *  hiding the control while the flyout is open would leave the flyout as a dangling topmost window because its anchor is invisible;
    *  call this function before leaving edit mode to close the flyout first.
    */
    void CloseCalendarFlyout();

    /** Get the date time value
    */
    const struct tm& GetDateTime() const;

    /** Set the date time value
    */
    void SetDateTime(const struct tm& dateTime);

    /** Whether the current date time value is a valid date time
    */
    bool IsValidDateTime() const;

    /** Get the date time string; the date format can be set via the SetStringFormat() function
    */
    std::string GetDateTimeString() const;

    /** Set the date time string and update the date time value according to the format specified by GetStringFormat()
    */
    bool SetDateTimeString(const std::string& dateTime);

    /** Get the string format of the date
    */
    std::string GetStringFormat() const;

    /** Set the date format; the default value depends on the EditFormat value
    * @param [in] sFormat The date format; for details, refer to the description of the std::put_time function:
        %a Abbreviated weekday name
        %A Full weekday name
        %b Abbreviated month name
        %B Full month name
        %c Standard date and time string
        %C The last two digits of the year
        %d Day of the month as a decimal number
        %D Month/day/year
        %e Day of the month as a decimal number in a two-character field
        %F Year-month-day
        %g The last two digits of the year, using the week-based year
        %G The year, using the week-based year
        %h Abbreviated month name
        %H The hour in 24-hour format
        %I The hour in 12-hour format
        %j Day of the year as a decimal number
        %m Month as a decimal number
        %M Minutes as a decimal number
        %n Newline character
        %p The equivalent display of local AM or PM
        %r The time in 12-hour format
        %R Display hour and minute: hh:mm
        %S Seconds as a decimal number
        %t Horizontal tab character
        %T Display hour, minute and second: hh:mm:ss
        %u Day of the week, Monday as the first day (values from 0 to 6, Monday is 0)
        %U Week number of the year, Sunday as the first day (values from 0 to 53)
        %V Week number of the year, using the week-based year
        %w Weekday as a decimal number (values from 0 to 6, Sunday is 0)
        %W Week number of the year, Monday as the first day (values from 0 to 53)
        %x Standard date string
        %X Standard time string
        %y The decimal year without the century (values from 0 to 99)
        %Y The decimal year including the century
        %z, %Z Time zone name; if the time zone name cannot be obtained, an empty character is returned.
        %% Percent sign
    */
    void SetStringFormat(const std::string& sFormat);

    /** The edit format of the date time
    */
    enum class EditFormat
    {
        kDateCalendar,      //Shown in edit mode: year-month-day; date is changed via a drop-down month calendar; time selection is not supported
        kDateUpDown,        //Shown in edit mode: year-month-day; date is changed via an up-down control on the right side of the control; time selection is not supported
        kDateTimeUpDown,    //Shown in edit mode: year-month-day hour:minute:second; date and time are changed via an up-down control on the right side of the control
        kDateMinuteUpDown,  //Shown in edit mode: year-month-day hour:minute; date and time are changed via an up-down control on the right side of the control
        kTimeUpDown,        //Shown in edit mode: hour:minute:second; time is changed via an up-down control on the right side of the control; date modification is not supported
        kMinuteUpDown,      //Shown in edit mode: hour:minute; time is changed via an up-down control on the right side of the control; date modification is not supported
        kDateTimeCalendar,  //Shown in edit mode: year-month-day hour:minute:second; calendar + time picker popup; click "OK" to commit
        kTimeCalendar,      //Shown in edit mode: hour:minute:second; time picker popup only (no calendar); click "OK" to commit
    };

    /** Set the edit format
    */
    void SetEditFormat(EditFormat editFormat);

    /** Get the edit mode
    */
    EditFormat GetEditFormat() const;

    /** Get the separator of the year, month and day
    */
    std::string::value_type GetDateSeparator() const;

    /** Update the position of the edit window
    */
    void UpdateEditWndPos();

    /** Set the Class name of the Spin feature
    */
    void SetSpinClass(const std::string& spinClass);

    /** Get the Class name of the Spin feature
    */
    std::string GetSpinClass() const;

    /** Sets the selectable date range (effective only for calendar edit formats)
    * @param [in] minDate Minimum date (yyyy-mm-dd; empty means no limit)
    * @param [in] maxDate Maximum date (yyyy-mm-dd; empty means no limit)
    */
    void SetDateLimit(const std::string& minDate, const std::string& maxDate);

    /** Gets the minimum selectable date
    */
    std::string GetMinDate() const;

    /** Gets the maximum selectable date
    */
    std::string GetMaxDate() const;

    /** Sets business-disabled dates (effective only for calendar edit formats)
    * @param [in] disabledDates List text; multiple items are separated by ',' or ';';
    *            each item is yyyy-mm-dd or yyyy-mm-dd~yyyy-mm-dd
    */
    void SetDisabledDates(const std::string& disabledDates);

    /** Gets the business-disabled dates list text
    */
    std::string GetDisabledDates() const;

    /** Sets weekly disabled weekdays (effective only for calendar edit formats)
    * @param [in] disabledWeekdays List text; multiple items are separated by ',' or ';';
    *            each item is sunday/sun/0 ... saturday/sat/6 (0=Sunday)
    */
    void SetDisabledWeekdays(const std::string& disabledWeekdays);

    /** Gets the weekly disabled weekdays list text
    */
    std::string GetDisabledWeekdays() const;

    /** Sets the first day of the week (effective only for calendar edit formats)
    * @param [in] dayOfWeek 0=Sunday, 1=Monday (default 1)
    */
    void SetFirstDayOfWeek(int32_t dayOfWeek);

    /** Gets the first day of the week
    */
    int32_t GetFirstDayOfWeek() const;

    /** Sets whether the time popup shows seconds (effective for kDateTimeCalendar / kTimeCalendar)
    * @note The popup XML is generated when it opens; calling this while the flyout is open takes effect only on the next open
    */
    void SetShowSeconds(bool bShow);

    /** Whether the time popup shows seconds
    */
    bool IsShowSeconds() const;

    /** Adds a listener for date/time value changes
    * @param [in] callback The callback function to bind
    * @param [in] callbackID The ID corresponding to this callback function (used to remove the callback function)
    */
    void AttachTimeChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

public:
    //Virtual functions of the base class
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void HandleEvent(const EventArgs& msg) override;

    /** Calculate the size of the text area (width and height)
     *  When no date is set (the display text is empty), estimate with a sample string as wide as the date format,
     *  so that a width/height of auto is not estimated as 0 and the control does not collapse.
     */
    virtual UiSize EstimateText(UiSize szAvailable) override;

    //Used to initialize the xml attributes
    virtual void OnInit() override;

    /** Dispatch the message to the message handler
     * @param[in] msg The message content
     */
    virtual void SendEventMsg(const EventArgs& msg) override;

public:
    /** Cancels editing (discards input entered during editing without modifying the date/time value)
    */
    void CancelEditDateTime();

private:
    /** Compare whether two times are the same
    */
    bool IsEqual(const struct tm& a, const struct tm& b) const;

    /** Generate a sample date string as wide as the current date format; used only for the auto-size estimate
     *  (a fixed date 2000-01-01 00:00:00 is used, whose width matches a real date)
     */
    std::string GetSampleDateTimeString() const;

    /** Calculate the width occupied by the spin-button container (used for the auto-size estimate)
     *  spin_class format: "spin container class, up button class, down button class"; the width of the first segment (the container) is used;
     *  only a fixed pixel width is supported: auto / percentage / stretch cannot be determined statically while estimating, so 0 is returned.
     *  @return the DPI-scaled spin width in pixels; 0 when invalid
     */
    int32_t GetSpinBoxWidth(const std::string& spinClass) const;

    /** End the editing
    */
    void EndEditDateTime();

    /** Whether this is a calendar edit format (kDateCalendar / kDateTimeCalendar / kTimeCalendar)
    */
    bool IsCalendarEditFormat() const;

    /** Whether this is a calendar format with time selection (kDateTimeCalendar / kTimeCalendar)
    */
    bool IsCalendarTimeFormat() const;

    /** Creates and shows the calendar flyout
    */
    void OpenCalendarFlyout();

    /** Creates and shows the edit window for the non-calendar formats
    */
    void OpenEditWindow();

private:
    /** The current date time value
    */
    struct tm m_dateTime;

    /* The display format of the date time
    */
    UiString m_sFormat;

    /** The edit format of the date time
    */
    EditFormat m_editFormat;

    /** The separator of the year, month and day
    */
    std::string::value_type m_dateSeparator;

    /** The window interface of the date control (checked observer)
    */
    ControlPtrT<DateTimeWnd> m_pDateWindow;

    /** Exclusive owner of the edit window until editing ends or the control is destroyed
    */
    std::unique_ptr<DateTimeWnd> m_pDateWindowOwner;

    /** The calendar flyout (used only by the date_calendar edit format)
    */
    ControlPtrT<CalendarFlyout> m_pCalendarFlyout;

    /** Flag: the calendar flyout just closed because of a selection/today/clear action; suppress the subsequent focus event that would reopen it
    */
    bool m_bSuppressCalendarReopen;

    /** The Class name of the Spin feature
    */
    UiString m_spinClass;

    /** Selectable date range limit
    */
    UiString m_minDate;
    UiString m_maxDate;

    /** Business-disabled dates list text
    */
    UiString m_disabledDates;

    /** Weekly disabled weekdays list text
    */
    UiString m_disabledWeekdays;

    /** First day of the week (0=Sunday, 1=Monday)
    */
    int32_t m_firstDayOfWeek;

    /** Whether the time popup shows seconds
    */
    bool m_bShowSeconds;
};

}//namespace ui

#endif // _UI_CONTROL_DATETIME_H_
