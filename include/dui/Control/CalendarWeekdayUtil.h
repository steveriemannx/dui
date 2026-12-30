#ifndef UI_CONTROL_CALENDAR_WEEKDAY_UTIL_H_
#define UI_CONTROL_CALENDAR_WEEKDAY_UTIL_H_

#include "dui/dui_defs.h"

namespace ui
{
/** Parses the "disabled weekdays" list and returns a weekday mask (bit0=Sunday, bit1=Monday, ... bit6=Saturday)
* @param [in] disabledWeekdays List text; multiple items are separated by ',' or ';' (also accepts '|' and spaces);
*            each item is sunday/sun ... saturday/sat, or a number 0 (Sunday) ... 6 (Saturday); invalid items are ignored
* @return The weekday mask; returns 0 when no weekday is disabled
*/
DUI_API uint32_t ParseDisabledWeekdays(const std::string& disabledWeekdays);

/** Determines whether a weekday is disabled
* @param [in] weekdayMask The mask returned by ParseDisabledWeekdays
* @param [in] dayOfWeek Weekday (0=Sunday ... 6=Saturday); returns false for an invalid value
*/
DUI_API bool IsCalendarWeekdayDisabled(uint32_t weekdayMask, int32_t dayOfWeek);

}//namespace ui

#endif //UI_CONTROL_CALENDAR_WEEKDAY_UTIL_H_
