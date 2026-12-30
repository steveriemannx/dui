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

    /** Cancel editing (discard the editing result and do not update the DateTime value)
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

    /** End editing
    * @param [in] bApply true means apply the editing result, false means discard the editing result
    * @param [in] bFromEnter true means it was triggered by the Enter key (the outside needs to be notified, for example the property page exits the editing state)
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

    /** Whether editing was canceled (when canceled, the editing result is not applied)
    */
    bool m_bCanceled;

    /** The date editing format used for the current initialization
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
