#include "dui/Control/CalendarWeekdayUtil.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

uint32_t ParseDisabledWeekdays(const std::string& disabledWeekdays)
{
    // Convert to lowercase and normalize common separators to commas
    std::string normalized = StringUtil::MakeLowerString(disabledWeekdays);
    for (auto& ch : normalized) {
        if ((ch == ';') || (ch == '|') || (ch == ' ')) {
            ch = ',';
        }
    }

    uint32_t mask = 0;
    size_t startPos = 0;
    while (startPos <= normalized.size()) {
        size_t endPos = normalized.find(',', startPos);
        if (endPos == std::string::npos) {
            endPos = normalized.size();
        }
        std::string token = normalized.substr(startPos, endPos - startPos);
        token = StringUtil::Trim(token);

        int32_t dayOfWeek = -1;
        if ((token == "sunday") || (token == "sun")) {
            dayOfWeek = 0;
        }
        else if ((token == "monday") || (token == "mon")) {
            dayOfWeek = 1;
        }
        else if ((token == "tuesday") || (token == "tue")) {
            dayOfWeek = 2;
        }
        else if ((token == "wednesday") || (token == "wed")) {
            dayOfWeek = 3;
        }
        else if ((token == "thursday") || (token == "thu")) {
            dayOfWeek = 4;
        }
        else if ((token == "friday") || (token == "fri")) {
            dayOfWeek = 5;
        }
        else if ((token == "saturday") || (token == "sat")) {
            dayOfWeek = 6;
        }
        else if (!token.empty()) {
            // Accept only pure digits (0~6): StringToInt32 returns 0 for non-numeric text,
            // so without validating characters, invalid entries would be treated as Sunday and disabled incorrectly
            bool bNumeric = true;
            for (auto ch : token) {
                if ((ch < '0') || (ch > '9')) {
                    bNumeric = false;
                    break;
                }
            }
            if (bNumeric) {
                dayOfWeek = StringUtil::StringToInt32(token);
                if ((dayOfWeek < 0) || (dayOfWeek > 6)) {
                    dayOfWeek = -1;
                }
            }
        }
        if ((dayOfWeek >= 0) && (dayOfWeek <= 6)) {
            mask |= (1u << dayOfWeek);
        }
        if (endPos >= normalized.size()) {
            break;
        }
        startPos = endPos + 1;
    }
    return mask;
}

bool IsCalendarWeekdayDisabled(uint32_t weekdayMask, int32_t dayOfWeek)
{
    if ((dayOfWeek < 0) || (dayOfWeek > 6)) {
        return false;
    }
    return (weekdayMask & (1u << dayOfWeek)) != 0;
}

}//namespace ui
