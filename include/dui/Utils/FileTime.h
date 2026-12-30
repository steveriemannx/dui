#ifndef UI_UTILS_FILE_TIME_H_
#define UI_UTILS_FILE_TIME_H_

#include "dui/Core/UiTypes.h"

namespace ui
{
/** File time class
 *  Used to store timestamps of files and directories and to convert to/from platform system time structures:
 *  Windows uses FILETIME (since January 1, 1601 UTC, unit 100 nanoseconds),
 *  other platforms use seconds since January 1, 1970 UTC (Epoch).
 *  The default-constructed time value is 0; ToString() formats it in local time as "year-month-day hour:minute:second".
 */
class DUI_API FileTime
{
public:
    FileTime();
    ~FileTime();

public:
#ifdef DUI_BUILD_FOR_WIN
    /** Convert from Windows FILETIME
    * @param [in] ft Windows file time, counted from January 1, 1601 UTC, unit 100 nanoseconds
    */
    void FromFileTime(const FILETIME& ft);

    /** Convert to Windows FILETIME
    * @return Returns the FILETIME structure corresponding to this file time (all fields are 0 when the time value is 0)
    */
    FILETIME ToFileTime() const;
#else
    /** Convert from Linux system time
    * @param [in] secondsSinceEpoch Linux file time, counted from January 1, 1970 UTC (Epoch), unit seconds
    */
    void FromSecondsSinceEpoch(uint64_t secondsSinceEpoch);

    /** Convert to Linux system time
    * @return Linux file time, counted from January 1, 1970 UTC (Epoch), unit seconds
    */
    uint64_t ToSecondsSinceEpoch() const;

#endif

    /** Get the time value as an integer; the concrete meaning of the file time differs by system:
    *  Windows: counted from January 1, 1601 UTC, unit 100 nanoseconds
    *  Linux: counted from January 1, 1970 UTC (Epoch), unit seconds
    * @return Returns the integer value of the file time; see the description above for the unit meaning
    */
    uint64_t GetValue() const;

    /** Convert the file time to a string (local time: year-month-day hour:minute:second)
    * @return Returns the formatted time string; returns an empty string when the time value is invalid (beyond the representable range)
    */
    std::string ToString() const;

private:
    /** Concrete time value of the file time; its meaning differs by system:
     *    Windows: counted from January 1, 1601 UTC, unit 100 nanoseconds
     *    Linux: counted from January 1, 1970 UTC (Epoch), unit seconds
     */
    uint64_t m_uFileTime;
};

} //namespace ui

#endif // UI_UTILS_FILE_TIME_H_
