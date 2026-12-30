#ifndef UI_UTILS_PERFORMANCE_UTIL_H_
#define UI_UTILS_PERFORMANCE_UTIL_H_

#include "dui/dui_config.h"
#include <string>
#include <unordered_map>
#include <chrono>
#include <algorithm>

#if defined DUI_BUILD_FOR_WIN
    //On Windows, std::vector is used as the tick stack for nested calls, supporting BeginStat/EndStat nesting
    #include <vector>
#endif

/** Feature switch (for callers): 1 enables performance statistics logging, 0 disables it
*/
#define DUI_PERFORMANCE_STAT_ENABLED 1

namespace ui 
{
/** Code execution performance profiling tool (statistics by string name)
*  Starts timing on construction (automatically adds the item if it does not exist), and ends the measurement on destruction or when EndStat() is called;
*  Results are aggregated by PerformanceUtilHelper, which outputs the statistics log on destruction.
*/
class DUI_API PerformanceUtil
{
public:
    explicit PerformanceUtil(const std::string& statName);
    ~PerformanceUtil();

    /** Explicitly end the measurement (the destructor will not double-count after this)
    */
    void EndStat();

private:
    std::string m_statName; //Display name of the statistics item
    size_t m_nameHash;  //Hash value of the statistics item's display name
};

/** Code execution performance profiling tool (fast version, avoiding hashing the string on every measurement)
*  Pass a precomputed name hash on construction and start timing; ends the measurement on destruction or when EndStat() is called.
*/
class DUI_API PerformanceUtilFast
{
public:
    explicit PerformanceUtilFast(size_t nameHash);
    ~PerformanceUtilFast();

    /** Explicitly end the measurement (the destructor will not double-count after this)
    */
    void EndStat();

private:
    size_t m_nameHash;  //Hash value of the statistics item's display name
};

/** Implementation class of the code execution performance profiler (singleton)
*  Handles statistics item registration, timing accumulation and result output; whether to output the statistics log is controlled by the DUI_PERFORMANCE_STAT_ENABLED macro.
*/
class DUI_API PerformanceUtilHelper
{
public:
    PerformanceUtilHelper();
    ~PerformanceUtilHelper();

    /** Get the singleton instance
    * @return Reference to the globally unique implementation instance
    */
    static PerformanceUtilHelper& Instance();

    /** Code execution starts; begin timing (automatically adds the item if it does not exist)
    * @param [in] name Name of the statistics item; must not be empty
    */
    void BeginStat(const std::string& name);

    /** Code execution ends; record execution performance
    * @param [in] name Name of the statistics item; must match the name used in BeginStat
    */
    void EndStat(const std::string& name);

public:
    /** Add a statistics item without starting measurement
    * @param [in] name Name of the statistics item; must not be empty
    */
    void AddStat(const std::string& name);

    /** Code execution starts; begin timing (automatically adds the item if it does not exist)
    * @param [in] nameHash Hash value of the statistics item's name (result of std::hash<std::string>)
    */
    void BeginStat(size_t nameHash);

    /** Code execution ends; record execution performance
    * @param [in] nameHash Hash value of the statistics item's name; must match the value used in BeginStat
    */
    void EndStat(size_t nameHash);
    
private:
    /** Record the result of each statistics item
    */
    struct TStat
    {
        //Insertion sequence number
        size_t nStatIndex = 0;

        //Whether start data exists
        int32_t nStartRefCount = 0;

#if defined DUI_BUILD_FOR_WIN
        //Windows platform: time with raw QueryPerformanceCounter tick values, whose precision is far higher than microseconds
        //Accumulate in ticks to avoid truncation errors from converting every measurement, converting to microseconds only on final output
        //Key improvement: use a tickStack to support nested BeginStat/EndStat calls (e.g. recursion or callbacks),
        //          avoiding the outer time being undercounted when startTick is overwritten in nested scenarios
        int64_t startTick = 0;     //Most recent (non-nested) start time, kept for debugging
        int64_t endTick = 0;       //Most recent end time, kept for debugging
        int64_t totalTicks = 0;    //Total code execution time (in QPC ticks, highest precision)
        int64_t maxTicks = 0;      //Maximum single execution time (in QPC ticks)
        std::vector<int64_t> tickStack; //startTick stack for nested calls; push on each BeginStat, pop on each EndStat
#else
        //Start time
        std::chrono::steady_clock::time_point startTime;

        //End time
        std::chrono::steady_clock::time_point endTime;

        //Total code execution time: microseconds (thousandths of a millisecond)
        std::chrono::microseconds totalTimes = std::chrono::microseconds::zero();

        /** Maximum single time: microseconds (thousandths of a millisecond)
        */
        std::chrono::microseconds maxTime = std::chrono::microseconds::zero();
#endif

        //Total statistics count
        uint32_t totalCount = 0;

        /** Name
        */
        std::string m_name;
    };

    std::unordered_map<size_t, TStat> m_stat;
    size_t m_nStatIndex; //Insertion sequence number
};

/** RAII compatibility helper kept for the existing DUI call sites. */
class PerformanceStat
{
public:
    explicit PerformanceStat(const std::string& statName) : m_util(statName) {}
private:
    PerformanceUtil m_util;
};

}

#endif // UI_UTILS_PERFORMANCE_UTIL_H_
