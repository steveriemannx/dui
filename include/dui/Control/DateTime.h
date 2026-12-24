#ifndef _UI_CONTROL_DATETIME_H_
#define _UI_CONTROL_DATETIME_H_

#include "dui/Control/Label.h"
#include "dui/Box/HBox.h"
#include <dui/Core/ControlPtrT.h>
#include <ctime>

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
        kDateCalendar,      //编辑时显示：年-月-日，通过下拉框展示月日历的方式来修改日期，不支持选择时间(SDL实现时，同kDateUpDown)
        kDateUpDown,        //编辑时显示：年-月-日，通过控件的右侧放置一个向上-向下的控件以修改日期，不支持选择时间
        kDateTimeUpDown,    //编辑时显示：年-月-日 时:分:秒，通过控件的右侧放置一个向上-向下的控件以修改日期和时间
        kDateMinuteUpDown,  //编辑时显示：年-月-日 时:分，通过控件的右侧放置一个向上-向下的控件以修改日期和时间
        kTimeUpDown,        //编辑时显示：时:分:秒，通过控件的右侧放置一个向上-向下的控件以修改时间，不支持修改日期
        kMinuteUpDown,      //编辑时显示：时:分，通过控件的右侧放置一个向上-向下的控件以修改时间，不支持修改日期
        kDateTimeCalendar,  //编辑时显示：年-月-日 时:分:秒，日历 + 时间选择弹层，点“确定”提交
        kTimeCalendar,      //编辑时显示：时:分:秒，仅时间选择弹层（无日历），点“确定”提交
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

    /** 设置可选日期范围限制（仅日历类编辑格式生效）
    * @param [in] minDate 最小日期（yyyy-mm-dd，空表示不限制）
    * @param [in] maxDate 最大日期（yyyy-mm-dd，空表示不限制）
    */
    void SetDateLimit(const std::string& minDate, const std::string& maxDate);

    /** 获取最小可选日期
    */
    std::string GetMinDate() const;

    /** 获取最大可选日期
    */
    std::string GetMaxDate() const;

    /** 设置业务禁用日期（仅日历类编辑格式生效）
    * @param [in] disabledDates 列表文本，多个项用 ',' 或 ';' 分隔；
    *            每项为 yyyy-mm-dd 或 yyyy-mm-dd~yyyy-mm-dd
    */
    void SetDisabledDates(const std::string& disabledDates);

    /** 获取业务禁用日期列表文本
    */
    std::string GetDisabledDates() const;

    /** 设置每周禁用的星期（仅日历类编辑格式生效）
    * @param [in] disabledWeekdays 列表文本，多个项用 ',' 或 ';' 分隔；
    *            每项为 sunday/sun/0 ... saturday/sat/6（0=周日）
    */
    void SetDisabledWeekdays(const std::string& disabledWeekdays);

    /** 获取每周禁用的星期列表文本
    */
    std::string GetDisabledWeekdays() const;

    /** 设置每周第一天（仅日历类编辑格式生效）
    * @param [in] dayOfWeek 0=周日, 1=周一（默认 1）
    */
    void SetFirstDayOfWeek(int32_t dayOfWeek);

    /** 获取每周第一天
    */
    int32_t GetFirstDayOfWeek() const;

    /** 设置时间弹层是否显示秒（kDateTimeCalendar / kTimeCalendar 生效）
    * @note 弹层 XML 在打开时生成，浮层已打开时调用仅在下次打开生效
    */
    void SetShowSeconds(bool bShow);

    /** 时间弹层是否显示秒
    */
    bool IsShowSeconds() const;

    /** 添加日期时间值变化监听事件
    * @param [in] callback 要绑定的回调函数
    * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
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
    /** 取消编辑（丢弃编辑过程中输入的内容，不修改日期时间值）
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

    /** 是否为日历类编辑格式（kDateCalendar / kDateTimeCalendar / kTimeCalendar）
    */
    bool IsCalendarEditFormat() const;

    /** 是否为带时间选择的日历格式（kDateTimeCalendar / kTimeCalendar）
    */
    bool IsCalendarTimeFormat() const;

    /** 创建并显示日历浮层
    */
    void OpenCalendarFlyout();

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

    /** The window interface of the date control
    */
    ControlPtrT<DateTimeWnd> m_pDateWindow;

    /** The calendar flyout (used only by the date_calendar edit format)
    */
    ControlPtrT<CalendarFlyout> m_pCalendarFlyout;

    /** Flag: the calendar flyout just closed because of a selection/today/clear action; suppress the subsequent focus event that would reopen it
    */
    bool m_bSuppressCalendarReopen;

    /** The Class name of the Spin feature
    */
    UiString m_spinClass;

    /** 可选日期范围限制
    */
    UiString m_minDate;
    UiString m_maxDate;

    /** 业务禁用日期列表文本
    */
    UiString m_disabledDates;

    /** 每周禁用的星期列表文本
    */
    UiString m_disabledWeekdays;

    /** 每周第一天（0=周日, 1=周一）
    */
    int32_t m_firstDayOfWeek;

    /** 时间弹层是否显示秒
    */
    bool m_bShowSeconds;
};

}//namespace ui

#endif // _UI_CONTROL_DATETIME_H_
