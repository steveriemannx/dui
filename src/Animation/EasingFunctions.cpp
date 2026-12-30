#include "dui/Animation/EasingFunctions.h"
#include <cstddef>
#include <cmath>

////////////////////////////////////////////////////////////////
// Effect reference: https://easings.net/

namespace ui
{
// Define PI constant (if not defined by the system)
#ifndef PI
#define PI 3.14159265358979323846
#endif

/**
 * @brief Linear easing function (floating-point version, normalized output)
 * @param t Normalized time (0=start, 1=end); clamped to 0~1 internally
 * @return double Eased value (0~1, identical to the input t)
 */
static double easeLinear(double t)
{
    // Boundary guard: ensure t stays in 0~1 to avoid out-of-range values
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t; // Core of linear easing: output = input
}

/**
* @brief Sine ease-in: starts slow and gradually accelerates
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInSine(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return 1.0 - cos(t * PI / 2.0); // Standard formula: 1 - cos(pi*t/2)
}

/**
* @brief Sine ease-out: starts fast and gradually decelerates
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutSine(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return sin(t * PI / 2.0); // Standard formula: sin(pi*t/2); no need to modify t
}

/**
* @brief Sine ease-in-out: starts slow, fast in the middle, slow at the end
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutSine(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return -0.5 * (cos(PI * t) - 1.0); // Standard formula: -0.5*(cos(pi*t)-1)
}

/**
* @brief Quadratic ease-in (t^2)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInQuad(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t * t;
}

/**
* @brief Quadratic ease-out (t*(2-t))
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutQuad(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t * (2.0 - t);
}

/**
* @brief Quadratic ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutQuad(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        return 2.0 * t * t;
    }
    else {
        // Standard formula: 1 - 2*(1-t)^2
        // The original implementation mistakenly used (t-0.5), jumping from 0.5 to 1.0 at t=0.5 and causing skipped animation frames
        const double temp = 1.0 - t;
        return 1.0 - 2.0 * temp * temp;
    }
}

/**
* @brief Cubic ease-in (t^3)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInCubic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t * t * t;
}

/**
* @brief Cubic ease-out (1+(t-1)^3)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutCubic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    double temp = t - 1.0; // Temporary variable; does not modify t
    return 1.0 + temp * temp * temp;
}

/**
* @brief Cubic ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutCubic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        return 4.0 * t * t * t; // First half: 4t^3
    }
    else {
        double temp = 2.0 * t - 2.0; // Temporary variable; does not modify t
        return 1.0 + 0.5 * temp * temp * temp; // Second half: 1 - 4(1-t)^3
    }
}

/**
* @brief Quartic ease-in (t^4)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInQuart(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    t *= t;
    return t * t;
}

/**
* @brief Quartic ease-out (1-(t-1)^4)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutQuart(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    double temp = t - 1.0; // Temporary variable; does not modify t
    temp *= temp;
    return 1.0 - temp * temp;
}

/**
* @brief Quartic ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutQuart(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        double temp = 2.0 * t;
        temp *= temp;
        return 0.5 * temp * temp;
    }
    else {
        double temp = 2.0 * (t - 1.0);
        temp *= temp;
        return 1.0 - 0.5 * temp * temp;
    }
}

/**
* @brief Quintic ease-in (t^5)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInQuint(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    double t2 = t * t;
    return t * t2 * t2; // t*t^2*t^2 = t^5
}

/**
* @brief Quintic ease-out (1+(t-1)^5)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutQuint(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    double temp = t - 1.0; // Temporary variable; does not modify t
    double temp2 = temp * temp;
    return 1.0 + temp * temp2 * temp2;
}

/**
* @brief Quintic ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutQuint(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        double temp = 2.0 * t;
        double temp2 = temp * temp;
        return 0.5 * temp * temp2 * temp2; // 16t^5 / 2 = 8t^5
    }
    else {
        double temp = 2.0 * (t - 1.0);
        double temp2 = temp * temp;
        return 1.0 + 0.5 * temp * temp2 * temp2; // 1 - 8(1-t)^5
    }
}

/**
* @brief Exponential ease-in ((2^(8t)-1)/255)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInExpo(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t == 0.0 ? 0.0 : (pow(2.0, 8.0 * t) - 1.0) / 255.0;
}

/**
* @brief Exponential ease-out (1-2^(-8t))
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutExpo(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return t == 1.0 ? 1.0 : 1.0 - pow(2.0, -8.0 * t);
}

/**
* @brief Exponential ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutExpo(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t == 0.0 || t == 1.0) {
        return t;
    }
    if (t < 0.5) {
        return (pow(2.0, 16.0 * t) - 1.0) / 510.0;
    }
    else {
        return 1.0 - 0.5 * pow(2.0, -16.0 * (t - 0.5));
    }
}

/**
* @brief Circular ease-in (1-sqrt(1-t^2))
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInCirc(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return 1.0 - sqrt(1.0 - t * t);
}

/**
* @brief Circular ease-out (sqrt(1-(t-1)^2))
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutCirc(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    double temp = t - 1.0;
    return sqrt(1.0 - temp * temp);
}

/**
* @brief Circular ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutCirc(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        double temp = 2.0 * t;
        return 0.5 * (1.0 - sqrt(1.0 - temp * temp));
    }
    else {
        double temp = 2.0 * (t - 1.0);
        return 0.5 * (sqrt(1.0 - temp * temp) + 1.0);
    }
}

/**
* @brief Back ease-in (moves backward first, then forward)
* @param t Normalized time (0~1)
* @return Eased value (may briefly be < 0)
*/
static double easeInBack(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c1 = 1.70158; // Classic overshoot coefficient
    const double c3 = c1 + 1.0;
    return c3 * t * t * t - c1 * t * t;
}

/**
* @brief Back ease-out (overshoots the target then settles back)
* @param t Normalized time (0~1)
* @return Eased value (may briefly be > 1)
*/
static double easeOutBack(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c1 = 1.70158;
    const double c3 = c1 + 1.0;
    double temp = t - 1.0;
    return 1.0 + c3 * temp * temp * temp + c1 * temp * temp;
}

/**
* @brief Back ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (may briefly leave 0~1)
*/
static double easeInOutBack(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c1 = 1.70158;
    const double c2 = c1 * 1.525; // Ease-in-out coefficient
    if (t < 0.5) {
        double temp = 2.0 * t;
        return 0.5 * (temp * temp * ((c2 + 1.0) * temp - c2));
    }
    else {
        double temp = 2.0 * (t - 1.0);
        return 0.5 * (2.0 + temp * temp * ((c2 + 1.0) * temp + c2));
    }
}

/**
* @brief Elastic ease-in (simulates elastic stretching)
* @param t Normalized time (0~1)
* @return Eased value (may oscillate)
*/
static double easeInElastic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c4 = (2.0 * PI) / 3.0; // Elasticity coefficient
    if (t == 0.0 || t == 1.0) {
        return t;
    }
    return -pow(2.0, 10.0 * t - 10.0) * sin((t * 10.0 - 10.75) * c4);
}

/**
* @brief Elastic ease-out (simulates elastic rebound)
* @param t Normalized time (0~1)
* @return Eased value (may oscillate)
*/
static double easeOutElastic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c4 = (2.0 * PI) / 3.0;
    if (t == 0.0 || t == 1.0) {
        return t;
    }
    return pow(2.0, -10.0 * t) * sin((t * 10.0 - 0.75) * c4) + 1.0;
}

/**
* @brief Elastic ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (may oscillate)
*/
static double easeInOutElastic(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double c5 = (2.0 * PI) / 4.5;
    if (t == 0.0 || t == 1.0) {
        return t;
    }
    if (t < 0.5) {
        return -0.5 * pow(2.0, 20.0 * t - 10.0) * sin((20.0 * t - 11.125) * c5);
    }
    else {
        return pow(2.0, -20.0 * t + 10.0) * sin((20.0 * t - 11.125) * c5) * 0.5 + 1.0;
    }
}

/**
* @brief Bounce ease-out (simulates bouncing upward)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeOutBounce(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    const double n1 = 7.5625; // Bounce coefficient
    const double d1 = 2.75;    // Bounce divisor
    if (t < 1.0 / d1) {
        return n1 * t * t;
    }
    else if (t < 2.0 / d1) {
        t -= 1.5 / d1;
        return n1 * t * t + 0.75;
    }
    else if (t < 2.5 / d1) {
        t -= 2.25 / d1;
        return n1 * t * t + 0.9375;
    }
    else {
        t -= 2.625 / d1;
        return n1 * t * t + 0.984375;
    }
}

/**
* @brief Bounce ease-in (simulates bouncing downward)
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInBounce(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    return 1.0 - easeOutBounce(1.0 - t); // Reuse ease-out logic in reverse
}

/**
* @brief Bounce ease-in-out
* @param t Normalized time (0~1)
* @return Eased value (0~1)
*/
static double easeInOutBounce(double t) {
    t = std::fmax(0.0, std::fmin(1.0, t));
    if (t < 0.5) {
        return (1.0 - easeOutBounce(1.0 - 2.0 * t)) * 0.5;
    }
    else {
        return (easeOutBounce(2.0 * t - 1.0) + 1.0) * 0.5;
    }
}

/**
 * @brief Gets the easing function pointer from the enum value
 * @param function Easing function enum value
 * @return Corresponding easing function pointer, or nullptr if not found
 */
EasingFunction EasingFunctions::GetEasingFunction(EasingFunctionType function)
{
    // Static array: indices correspond one-to-one with EasingFunctionType enum values
    // Faster than std::map lookup, and static initialization is thread-safe (avoids races from lazy initialization across threads)
    static const EasingFunction s_easingFunctionList[] =
    {
        easeLinear,         // EaseLinear
        easeInSine,         // EaseInSine
        easeOutSine,        // EaseOutSine
        easeInOutSine,      // EaseInOutSine
        easeInQuad,         // EaseInQuad
        easeOutQuad,        // EaseOutQuad
        easeInOutQuad,      // EaseInOutQuad
        easeInCubic,        // EaseInCubic
        easeOutCubic,       // EaseOutCubic
        easeInOutCubic,     // EaseInOutCubic
        easeInQuart,        // EaseInQuart
        easeOutQuart,       // EaseOutQuart
        easeInOutQuart,     // EaseInOutQuart
        easeInQuint,        // EaseInQuint
        easeOutQuint,       // EaseOutQuint
        easeInOutQuint,     // EaseInOutQuint
        easeInExpo,         // EaseInExpo
        easeOutExpo,        // EaseOutExpo
        easeInOutExpo,      // EaseInOutExpo
        easeInCirc,         // EaseInCirc
        easeOutCirc,        // EaseOutCirc
        easeInOutCirc,      // EaseInOutCirc
        easeInBack,         // EaseInBack
        easeOutBack,        // EaseOutBack
        easeInOutBack,      // EaseInOutBack
        easeInElastic,      // EaseInElastic
        easeOutElastic,     // EaseOutElastic
        easeInOutElastic,   // EaseInOutElastic
        easeInBounce,       // EaseInBounce
        easeOutBounce,      // EaseOutBounce
        easeInOutBounce,    // EaseInOutBounce
    };
    constexpr size_t nFunctionCount = sizeof(s_easingFunctionList) / sizeof(s_easingFunctionList[0]);
    const size_t nIndex = static_cast<size_t>(function);
    if (nIndex < nFunctionCount) {
        return s_easingFunctionList[nIndex];
    }
    return nullptr;
}

EasingFunctionType EasingFunctions::GetEasingFunctionType(std::string easingFunctionName)
{
    /** Table mapping easing function names to types
    */
    struct TEasingName
    {
        const std::string::value_type* szName; // Easing function name
        EasingFunctionType functionType;   // Easing function type
    };
    // Static array: thread-safe and requires no dynamic memory allocation
    static const TEasingName s_easingNameList[] =
    {
        { "EaseLinear",         EaseLinear },
        { "EaseInSine",         EaseInSine },
        { "EaseOutSine",        EaseOutSine },
        { "EaseInOutSine",      EaseInOutSine },
        { "EaseInQuad",         EaseInQuad },
        { "EaseOutQuad",        EaseOutQuad },
        { "EaseInOutQuad",      EaseInOutQuad },
        { "EaseInCubic",        EaseInCubic },
        { "EaseOutCubic",       EaseOutCubic },
        { "EaseInOutCubic",     EaseInOutCubic },
        { "EaseInQuart",        EaseInQuart },
        { "EaseOutQuart",       EaseOutQuart },
        { "EaseInOutQuart",     EaseInOutQuart },
        { "EaseInQuint",        EaseInQuint },
        { "EaseOutQuint",       EaseOutQuint },
        { "EaseInOutQuint",     EaseInOutQuint },
        { "EaseInExpo",         EaseInExpo },
        { "EaseOutExpo",        EaseOutExpo },
        { "EaseInOutExpo",      EaseInOutExpo },
        { "EaseInCirc",         EaseInCirc },
        { "EaseOutCirc",        EaseOutCirc },
        { "EaseInOutCirc",      EaseInOutCirc },
        { "EaseInBack",         EaseInBack },
        { "EaseOutBack",        EaseOutBack },
        { "EaseInOutBack",      EaseInOutBack },
        { "EaseInElastic",      EaseInElastic },
        { "EaseOutElastic",     EaseOutElastic },
        { "EaseInOutElastic",   EaseInOutElastic },
        { "EaseInBounce",       EaseInBounce },
        { "EaseOutBounce",      EaseOutBounce },
        { "EaseInOutBounce",    EaseInOutBounce },
    };

    if (!easingFunctionName.empty()) {
        if ((easingFunctionName[0] >= 'a') && (easingFunctionName[0] <= 'z')) {
            // Convert the first letter to uppercase (allows passing a lowercase initial letter)
            easingFunctionName[0] = easingFunctionName[0] - ('a' - 'A');
        }
    }
    for (const TEasingName& easingName : s_easingNameList) {
        if (easingFunctionName == easingName.szName) {
            return easingName.functionType;
        }
    }
    return EaseLinear;
}

EasingFunctions::EasingFunctions(int32_t nStartValue, int32_t nEndValue, int32_t nFrameCount, EasingFunctionType easingFunctionType) :
    m_nStartValue(nStartValue),
    m_nEndValue(nEndValue),
    m_nFrameCount(nFrameCount)
{
    m_easingFunction = GetEasingFunction(easingFunctionType);
    ASSERT(m_easingFunction != nullptr);
    if (m_easingFunction == nullptr) {
        m_easingFunction = easeLinear;
    }
    ASSERT(m_nFrameCount > 0);
    if (m_nFrameCount < 1) {
        m_nFrameCount = 1;
    }
}

EasingFunctions::~EasingFunctions()
{

}

/** Easing interpolation function: eliminates floating-point precision error and supports optional precision truncation
 * @details Converts normalized time t in 0~1 through the easing function to the [start, end] range.
 *          Key optimization: forces the return of end when t=1, completely eliminating floating-point precision error.
 *
 * @param start Start value of interpolation (e.g. initial coordinate, opacity, volume, etc.)
 * @param end Target value of interpolation (e.g. target coordinate, opacity, volume, etc.)
 * @param t Normalized time, theoretically 0~1 (0=start of interpolation, 1=end); clamped internally to 0~1
 * @param func Easing function pointer, optional (default nullptr); uses the given easing when provided, linear interpolation otherwise
 * @return double Final interpolated value without floating-point error (returns end exactly when t=1)
 */
static double InterpolateFunction(double start, double end, double t, EasingFunction func = nullptr)
{
    // Boundary clamping: ensure t always stays in 0~1 to avoid unexpected results from out-of-range values
    t = (t < 0) ? 0 : (t > 1.0) ? 1.0 : t;

    double result = 0.0;
    if (!func) {
        // Without an easing function, use linear interpolation
        result = start + (end - start) * t;
    }
    else {
        // With an easing function, compute the eased t first, then map to [start, end]
        double easedT = func(t);
        result = start + (end - start) * easedT;
    }

    // Key optimization: force the target value when t=1 to eliminate accumulated floating-point error
    if (t >= 1.0) {
        result = end;
    }
    else if (t <= 0.0) {
        result = start;
    }
    return result;
}

int32_t EasingFunctions::GetEasingValue(int32_t nCurrentFrame) const
{
    ASSERT(nCurrentFrame >= 0);
    if (nCurrentFrame <= 0) {
        // When the frame number is <= 0, return the start value
        return m_nStartValue;
    }
    if ((nCurrentFrame >= m_nFrameCount) || (m_nFrameCount <= 0)) {
        return m_nEndValue;
    }
    // Convert to playback progress and reuse the sub-frame precision calculation logic
    return GetEasingValue(static_cast<double>(nCurrentFrame) / static_cast<double>(m_nFrameCount));
}

int32_t EasingFunctions::GetEasingValue(double progress) const
{
    if (progress <= 0.0) {
        return m_nStartValue;
    }
    if ((progress >= 1.0) || (m_nEndValue == m_nStartValue)) {
        return m_nEndValue;
    }
    const double fValue = InterpolateFunction(static_cast<double>(m_nStartValue),
                                              static_cast<double>(m_nEndValue),
                                              progress,
                                              m_easingFunction);
    if (std::isnan(fValue) || std::isinf(fValue)) {
        return m_nEndValue;
    }
    return static_cast<int32_t>(std::round(fValue));
}

int32_t EasingFunctions::GetStartValue() const
{
    return m_nStartValue;
}

int32_t EasingFunctions::GetEndValue() const
{
    return m_nEndValue;
}

int32_t EasingFunctions::GetFrameCount() const
{
    return m_nFrameCount;
}

} //namespace ui
