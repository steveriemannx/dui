#include "dui/Utils/FileTime.h"
#include "dui/Utils/StringUtil.h"

#include <iomanip>
#include <sstream>
#include <ctime>

namespace ui
{
FileTime::FileTime():
    m_uFileTime(0)
{
}

FileTime::~FileTime()
{
}

uint64_t FileTime::GetValue() const
{
    return m_uFileTime;
}

#ifdef DUI_BUILD_FOR_WIN
void FileTime::FromFileTime(const FILETIME& ft)
{
    ULARGE_INTEGER li;
    li.LowPart = ft.dwLowDateTime;
    li.HighPart = ft.dwHighDateTime;

    m_uFileTime = li.QuadPart;
}

FILETIME FileTime::ToFileTime() const
{
    ULARGE_INTEGER li;
    li.QuadPart = m_uFileTime;

    FILETIME ft;
    ft.dwHighDateTime = li.HighPart;
    ft.dwLowDateTime = li.LowPart;
    return ft;
}

std::string FileTime::ToString() const
{
    FILETIME ft = ToFileTime();

    // Convert to UTC time
    SYSTEMTIME stUTC = { 0 };
    if (::FileTimeToSystemTime(&ft, &stUTC) == FALSE) {
        // Invalid file time (such as abnormal value defaulting to 0); return an empty string to avoid using uninitialized SYSTEMTIME
        return std::string();
    }

    // Convert to local time zone SYSTEMTIME
    SYSTEMTIME stLocal = { 0 };
    if (::SystemTimeToTzSpecificLocalTime(nullptr, &stUTC, &stLocal) == FALSE) {
        stLocal = stUTC;
    }

    // Format as a string
    return StringUtil::Printf("%04d-%02d-%02d %02d:%02d:%02d",
                              stLocal.wYear, stLocal.wMonth, stLocal.wDay,
                              stLocal.wHour, stLocal.wMinute, stLocal.wSecond);
}

#else

void FileTime::FromSecondsSinceEpoch(uint64_t secondsSinceEpoch)
{
    m_uFileTime = secondsSinceEpoch;
}

uint64_t FileTime::ToSecondsSinceEpoch() const
{
    return m_uFileTime;
}

std::string FileTime::ToString() const
{
    uint64_t secondsSinceEpoch = ToSecondsSinceEpoch();
    
    struct tm tm = { 0 };
    std::time_t time = (std::time_t)secondsSinceEpoch;
    if (localtime_r(&time, &tm) == nullptr) {
        // When the time value is invalid (outside the representable range of time_t), return an empty string
        return std::string();
    }

    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

#endif

} //namespace ui
