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

/** Calendar previous/next month navigation button: draws a vector chevron (left/right) itself, replacing the font-dependent single guillemet characters.
 *
 *  背景：原实现用 text="&#x2039;"(‹) / "&#x203A;"(›) 作为导航箭头。这两枚字符属"通用标点"区块，
 *        依赖运行字体有对应字形；在字体缺失或回退链不达的环境下可能变豆腐块。
 *        改为矢量绘制（IRender + IPath）后，全平台一致、字体内存无关。
 *
 *  行为：图标颜色跟随按钮文本当前状态色（普通/悬停/按下）；方向由 XML 的 direction 属性指定
 *        （left=上一月，right=下一月，left_year/right_year=上一年/下一年，双 chevron）。
 *        导航按钮在浮层生命周期内始终可用，故始终绘制。
 */
class DUI_API CalendarNavButton : public Button
{
    typedef Button BaseClass;
public:
    enum class Direction
    {
        kLeft,      // 上一月：‹
        kRight,     // 下一月：›
        kLeftYear,  // 上一年：«
        kRightYear, // 下一年：»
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

    /** 设置时间选择模式（必须在 ShowAt 之前调用）
    * @param [in] bShowCalendar true=日历+时间；false=仅时间选择（无日历）
    * @param [in] bShowSeconds true=显示秒列；false=仅时:分
    */
    void SetTimeMode(bool bShowCalendar, bool bShowSeconds);

    /** 设置业务禁用日期
    * @param [in] disabledDates 列表文本，多个项用 ',' 或 ';' 分隔；
    *            每项为 yyyy-mm-dd 或 yyyy-mm-dd~yyyy-mm-dd；非法项忽略
    */
    void SetDisabledDates(const std::string& disabledDates);

    /** 清空业务禁用日期
    */
    void ClearDisabledDates();

    /** 设置每周禁用的星期
    * @param [in] disabledWeekdays 列表文本，多个项用 ',' 或 ';' 分隔；
    *            每项为 sunday/sun/0 ... saturday/sat/6（0=周日）
    */
    void SetDisabledWeekdays(const std::string& disabledWeekdays);

    /** 清空每周禁用的星期
    */
    void ClearDisabledWeekdays();

    /** 日期时间选择完成事件回调类型（时间模式下点击"确定"时触发）
    * @param [in] dateTime 完整日期时间（已归一化）
    */
    typedef std::function<void(const struct tm& dateTime)> DateTimeSelectedEvent;

    /** 监听日期时间选择完成事件
    */
    void AttachDateTimeSelected(const DateTimeSelectedEvent& callback);

    /** 日期选择完成事件回调类型（选择日期/范围后自动关闭前触发）
    * @param [in] wParam 0=单选模式，1=范围模式
    * @param [in] lParam 单选模式时为选中日期的 time_t 值；范围模式时无意义。
    * @note 该回调仅适用于单选模式；范围模式请改用 DateSelectedExEvent（可读取完整 64 位起止值）。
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
    //WindowImplBase 接口
    //注意：不要重写 GetSkinFolder/GetSkinFile——Flyout 基类实现返回 m_skinFolder（父窗口资源路径）
    //和 m_xml（ShowAt 传入的内嵌 XML），重写为空会导致窗口 XML 加载失败、创建被销毁
    /// 重写父类方法，提供个性化功能，请参考父类声明
    virtual void OnInitWindow() override;

    /** Keyboard navigation: intercept the arrow keys/PgUp/PgDn/Enter/Space and forward them to the inner Calendar;
     *  Esc is still handled by the Flyout base class (it closes the flyout).
     */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Initialize the inner controls
    */
    void InitControls();

    /** 按当前模式生成浮层 XML（日历/日历+时间/仅时间）
    */
    std::string BuildXml() const;

    /** 组合当前选择的完整日期时间（已归一化）
    */
    struct tm ComposeValue() const;

    /** 确定按钮点击
    */
    void OnOkClicked();

    /** 取消按钮点击
    */
    void OnCancelClicked();

    /** 更新标题文本（根据当前视图模式）
    */
    void UpdateTitle();

    /** Click handler for the previous month/previous year
    */
    void OnPrevClicked();

    /** Click handler for the next month/next year
    */
    void OnNextClicked();

    /** 上一年点击处理（月视图下按年切换）
    */
    void OnPrevYearClicked();

    /** 下一年点击处理（月视图下按年切换）
    */
    void OnNextYearClicked();

    /** 标题点击（切换视图模式）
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

    /** 业务禁用日期列表文本
    */
    std::string m_disabledDates;

    /** 每周禁用的星期列表文本
    */
    std::string m_disabledWeekdays;

    /** 时间选择模式：是否显示时间/是否显示日历/是否显示秒
    */
    bool m_bTimeMode;
    bool m_bShowCalendar;
    bool m_bShowSeconds;

    /** 内部控件指针
    */
    Button* m_pTitleBtn;
    Control* m_pPrevYearBtn;
    Control* m_pNextYearBtn;
    Control* m_pCalendar;
    SpinBox* m_pHourSpin;
    SpinBox* m_pMinSpin;
    SpinBox* m_pSecSpin;

    /** 日期时间选择完成回调（时间模式）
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
