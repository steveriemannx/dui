#include "dui/Utils/PerformanceUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/LogUtil.h"

#if defined DUI_BUILD_FOR_WIN
namespace ui
{
/** Windows high-precision timing helper functions (based on QueryPerformanceCounter)
*   Accumulates raw QPC tick values and converts to microseconds only at final output,
*   avoiding the integer truncation error caused by calling duration_cast on every measurement; highest timing precision.
*/
namespace PerformanceUtilHelperInternal
{
    /** Get the QPC frequency (ticks per second); queries the system only on the first call
    */
    static int64_t GetQPCFrequency()
    {
        // A function-local static guarantees thread-safe initialization on the first concurrent call;
        // the original implementation's "read-check-write" had a data race on concurrent first calls
        static const int64_t s_qpcFrequency = []() -> int64_t {
            LARGE_INTEGER freq = { 0, };
            if (::QueryPerformanceFrequency(&freq) == FALSE) {
                return 0;
            }
            return (int64_t)freq.QuadPart;
        }();
        return s_qpcFrequency;
    }

    /** Get the current QPC tick value
    */
    static int64_t GetQPCTick()
    {
        LARGE_INTEGER tick;
        QueryPerformanceCounter(&tick);
        return tick.QuadPart;
    }

    /** Convert a QPC tick delta to microseconds (for maximum precision)
    *   Uses integer division to split into "whole seconds + remainder" before conversion, avoiding large-value multiplication overflow.
    */
    static int64_t QPCTickToMicroseconds(int64_t tickDiff)
    {
        if (tickDiff <= 0) {
            return 0;
        }
        const int64_t qpcFreq = GetQPCFrequency();
        if (qpcFreq <= 0) {
            return 0;
        }
        // Whole seconds part: tickDiff / qpcFreq
        const int64_t wholeSeconds = tickDiff / qpcFreq;
        // Remainder part (ticks less than one second): tickDiff % qpcFreq
        const int64_t remainderTicks = tickDiff - wholeSeconds * qpcFreq;
        // Convert the remainder part to microseconds (integer division, cannot overflow)
        const int64_t remainderMicroseconds = (remainderTicks * 1000000) / qpcFreq;
        return wholeSeconds * 1000000 + remainderMicroseconds;
    }
}
}
#endif

namespace ui 
{
PerformanceUtil::PerformanceUtil(const std::string& statName) :
    m_statName(statName),
    m_nameHash(0)
{
    if (!m_statName.empty()) {
        PerformanceUtilHelper::Instance().AddStat(m_statName);
        m_nameHash = std::hash<std::string>{}(m_statName);
        PerformanceUtilHelper::Instance().BeginStat(m_nameHash);
    }
}
PerformanceUtil::~PerformanceUtil()
{
    if (m_nameHash != 0) {
        PerformanceUtilHelper::Instance().EndStat(m_nameHash);
    }
}

void PerformanceUtil::EndStat()
{
    if (m_nameHash != 0) {
        PerformanceUtilHelper::Instance().EndStat(m_nameHash);
        m_nameHash = 0;
    }
}

////////////////////////////////////////////////////////////////////

PerformanceUtilFast::PerformanceUtilFast(size_t nameHash) :
    m_nameHash(nameHash)
{
    if (m_nameHash != 0) {
        PerformanceUtilHelper::Instance().BeginStat(m_nameHash);
    }
}
PerformanceUtilFast::~PerformanceUtilFast()
{
    if (m_nameHash != 0) {
        PerformanceUtilHelper::Instance().EndStat(m_nameHash);
    }
}

void PerformanceUtilFast::EndStat()
{
    if (m_nameHash != 0) {
        PerformanceUtilHelper::Instance().EndStat(m_nameHash);
        m_nameHash = 0;
    }
}

////////////////////////////////////////////////////////////////////

PerformanceUtilHelper::PerformanceUtilHelper():
    m_nStatIndex(0)
{
}

PerformanceUtilHelper::~PerformanceUtilHelper()
{
#if DUI_PERFORMANCE_STAT_ENABLED
    std::vector<TStat> statList;
    for (const auto& iter : m_stat) {
        if (iter.second.totalCount == 0) {
            continue;
        }
        statList.push_back(iter.second);
    }
    // Sort by name / insertion order
    if (!statList.empty()) {
        std::sort(statList.begin(), statList.end(), [](const TStat& l, const TStat& r) {
            return l.m_name < r.m_name;
            });
    }
    for (const TStat& stat : statList) {
#if defined DUI_BUILD_FOR_WIN
        // Windows: convert the accumulated QPC ticks to microseconds only here (converted once, avoiding accumulated error)
        const int64_t totalMicroseconds = PerformanceUtilHelperInternal::QPCTickToMicroseconds(stat.totalTicks);
        const int64_t maxMicroseconds = PerformanceUtilHelperInternal::QPCTickToMicroseconds(stat.maxTicks);
        const int64_t totalMs = totalMicroseconds / 1000;
        const int32_t totalMsInt32 = (int32_t)totalMs;
        const float totalMsFloat = (float)totalMsInt32 / stat.totalCount;
        std::string log = StringUtil::Printf("%s(%d): %d ms, average: %.03f ms, max: %d ms",
                                        stat.m_name.c_str(),                 // Statistic name
                                        (int32_t)stat.totalCount,            // Total count
                                        (int32_t)(totalMs),                  // Total elapsed (ms)
                                        totalMsFloat,                        // Average elapsed (ms)
                                        (int32_t)(maxMicroseconds / 1000)    // Max elapsed (ms)
                                        );
#else
        auto totalMs = stat.totalTimes.count() / 1000;
        int32_t totalMsInt32 = (int32_t)totalMs;
        float totalMsFloat = (float)totalMsInt32 / stat.totalCount;
        std::string log = StringUtil::Printf("%s(%d): %d ms, average: %.03f ms, max: %d ms",
                                        stat.m_name.c_str(),                 // Statistic name
                                        (int32_t)stat.totalCount,    // Total count
                                        (int32_t)(stat.totalTimes.count() / 1000), // Total elapsed (ms)
                                        totalMsFloat, // Average elapsed (ms)
                                        (int32_t)(stat.maxTime.count() / 1000) // Max elapsed (ms)
                                        );
#endif
        LogUtil::OutputLine(log);
    }
#endif //  DUI_PERFORMANCE_STAT_ENABLED
}

PerformanceUtilHelper& PerformanceUtilHelper::Instance()
{
    static PerformanceUtilHelper self;
    return self;
}

void PerformanceUtilHelper::BeginStat(const std::string& name)
{
    ASSERT(!name.empty());
    size_t nameHash = std::hash<std::string>{}(name);
    TStat& stat = m_stat[nameHash];
    stat.m_name = name;
    BeginStat(nameHash);
}

void PerformanceUtilHelper::EndStat(const std::string& name)
{
    ASSERT(!name.empty());
    size_t nameHash = std::hash<std::string>{}(name);
    EndStat(nameHash);
}

void PerformanceUtilHelper::AddStat(const std::string& name)
{
    ASSERT(!name.empty());
    size_t nameHash = std::hash<std::string>{}(name);
    TStat& stat = m_stat[nameHash];
    ASSERT(stat.m_name.empty() || (stat.m_name == name));
    stat.m_name = name;
    stat.nStatIndex = ++m_nStatIndex;
}

void PerformanceUtilHelper::BeginStat(size_t nameHash)
{
    TStat& stat = m_stat[nameHash];
#if defined DUI_BUILD_FOR_WIN
    // Windows: use QueryPerformanceCounter to get the high-precision start time
    // Key improvement: push the start tick onto a stack instead of overwriting stat.startTick, so even with nested calls
    //          (for example AlphaPaint triggering recursion or callbacks to itself in the Alpha branch), the start time of outer calls
    //          is not lost, avoiding outer timings being undercounted
    const int64_t startTick = PerformanceUtilHelperInternal::GetQPCTick();
    stat.tickStack.push_back(startTick);
    if (stat.tickStack.size() == 1) {
        // Outermost call, recorded to stat.startTick (for debugging/extension)
        stat.startTick = startTick;
    }
#else
    stat.startTime = std::chrono::steady_clock::now();
#endif
    ASSERT(stat.nStartRefCount >= 0);
    stat.nStartRefCount++;
}

void PerformanceUtilHelper::EndStat(size_t nameHash)
{
#if defined DUI_BUILD_FOR_WIN
    // Windows: use QueryPerformanceCounter to get the high-precision end time
    const int64_t endTick = PerformanceUtilHelperInternal::GetQPCTick();
#else
    std::chrono::steady_clock::time_point endTime = std::chrono::steady_clock::now();
#endif
    TStat& stat = m_stat[nameHash];
    ASSERT(stat.nStartRefCount > 0);
    if (stat.nStartRefCount <= 0) {
        return;
    }
    stat.totalCount += 1;
#if defined DUI_BUILD_FOR_WIN
    // Windows: pop the matching start tick from the top of the stack to compute this elapsed time, so timing is correct regardless of nesting depth
    if (stat.tickStack.empty()) {
        // This should not be reached (nStartRefCount > 0 means at least one BeginStat occurred, so there must be a pushed entry)
        // but handled defensively to prevent stack underflow
        return;
    }
    const int64_t thisStartTick = stat.tickStack.back();
    stat.tickStack.pop_back();
    if (stat.tickStack.empty()) {
        // Outermost call ended, recorded to stat.endTick (for debugging/extension)
        stat.endTick = endTick;
    }
    int64_t thisTick = endTick - thisStartTick;
    if (thisTick < 0) {
        thisTick = 0;
    }
    stat.totalTicks += thisTick;
    if (thisTick > stat.maxTicks) {
        stat.maxTicks = thisTick;
    }
#else
    stat.endTime = endTime;
    auto thisTime = std::chrono::duration_cast<std::chrono::microseconds>(stat.endTime - stat.startTime);
    stat.totalTimes += thisTime;
    stat.maxTime = (std::max)(stat.maxTime, thisTime);
#endif
    stat.nStartRefCount--;
}

}
