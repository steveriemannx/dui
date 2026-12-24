#ifndef _UI_CONTROL_DATETIME_WND_H_
#define _UI_CONTROL_DATETIME_WND_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/Callback.h"

namespace ui
{
class DateTime;
class RichEdit;
class Control;
class VBox;

/** The implementation of the date time selection control (a unified cross-platform implementation)
*/
class DateTimeWnd : public SupportWeakCallback
{
public:
    explicit DateTimeWnd(DateTime* pOwner);
    ~DateTimeWnd();

public:
    //Initialize
    bool Init(DateTime* pOwner);

    //Update the position of the window
    void UpdateWndPos();

    //Show the window
    void ShowWindow();

    /** 取消编辑（丢弃编辑结果，不更新DateTime的值）
    */
    void CancelEdit();

private:
    /** Clear the association with the control
    */
    void Clear();

    /** Create the edit boxes for year, month, day, hour, minute and second
    */
    RichEdit* CreateEditYear() const;
    RichEdit* CreateEditMon() const;
    RichEdit* CreateEditMDay() const;
    RichEdit* CreateEditHour() const;
    RichEdit* CreateEditMin() const;
    RichEdit* CreateEditSec() const;

    /** Create a text control
    */
    Control* CreateLabel(const std::string& text) const;

    /** Control the day range (leap year, etc.)
    */
    void UpdateDayRange();

    /** Set the Class name of the Spin feature
    */
    bool SetSpinClass(const std::string& spinClass);

    /** Adjust the numeric value of the text
    */
    void AdjustTextNumber(int32_t nDelta);

    /** Start the timer to adjust the numeric value of the text
    */
    void StartAutoAdjustTextNumberTimer(int32_t nDelta);

    /** Start automatically adjusting the numeric value of the text
    */
    void StartAutoAdjustTextNumber(int32_t nDelta);

    /** Stop automatically adjusting the numeric value of the text
    */
    void StopAutoAdjustTextNumber();

    /** 结束编辑
    * @param [in] bApply true表示应用编辑结果，false表示丢弃编辑结果
    * @param [in] bFromEnter true表示由回车键触发（需要通知外部，比如属性页退出编辑状态）
    */
    void EndEditDateTime(bool bApply, bool bFromEnter = false);

    /** The focus transfer event of the edit box
    */
    void OnKillFocusEvent(Control* pControl, Control* pNewFocus);

private:
    /** The associated control
    */
    DateTime* m_pOwner;

    /** Whether it has been initialized
    */
    bool m_bInited;

    /** 是否为取消编辑（取消时不应用编辑结果）
    */
    bool m_bCanceled;

    /** 当前初始化的日期编辑格式
    */
    int8_t m_editFormat;

private:
    /** Year, month, day, hour, minute and second
    */
    enum EditType
    {
        YEAR  = 0,
        MON   = 1,
        MDAY  = 2,
        HOUR  = 3,
        MIN   = 4,
        SEC   = 5,
        COUNT = 6
    };
    /** The list of edit boxes
    */
    std::vector<RichEdit*> m_editList;

    /** The container of the Spin feature
    */
    VBox* m_pSpinBox;

    /** Lifecycle management of the timer that automatically adjusts the numeric value of the text
    */
    WeakCallbackFlag m_flagAdjustTextNumber;
};

} //namespace ui

#endif // _UI_CONTROL_DATETIME_WND_H_
