#ifndef UI_ANIMATION_EASING_FUNCTIONS_H_
#define UI_ANIMATION_EASING_FUNCTIONS_H_

////////////////////////////////////////////////////////////////
// Effect reference: https://easings.net/

#include "dui/dui_defs.h"

namespace ui
{
/** Easing function type enumeration
 * Covers common easing curves: sine, quadratic, cubic, quartic, quintic, exponential, circular, back, elastic, bounce
 * Each curve comes in three forms: In (ease in), Out (ease out), InOut (ease in-out)
 */
enum DUI_API EasingFunctionType: uint8_t
{
    EaseLinear,          // Linear

    EaseInSine,          // Sine ease in
    EaseOutSine,         // Sine ease out
    EaseInOutSine,       // Sine ease in-out
    EaseInQuad,          // Quadratic ease in
    EaseOutQuad,         // Quadratic ease out
    EaseInOutQuad,       // Quadratic ease in-out
    EaseInCubic,         // Cubic ease in
    EaseOutCubic,        // Cubic ease out
    EaseInOutCubic,      // Cubic ease in-out
    EaseInQuart,         // Quartic ease in
    EaseOutQuart,        // Quartic ease out
    EaseInOutQuart,      // Quartic ease in-out
    EaseInQuint,         // Quintic ease in
    EaseOutQuint,        // Quintic ease out
    EaseInOutQuint,      // Quintic ease in-out
    EaseInExpo,          // Exponential ease in
    EaseOutExpo,         // Exponential ease out
    EaseInOutExpo,       // Exponential ease in-out
    EaseInCirc,          // Circular ease in
    EaseOutCirc,         // Circular ease out
    EaseInOutCirc,       // Circular ease in-out
    EaseInBack,          // Back ease in (moves backward first, then forward)
    EaseOutBack,         // Back ease out (overshoots the target then settles back)
    EaseInOutBack,       // Back ease in-out
    EaseInElastic,       // Elastic ease in
    EaseOutElastic,      // Elastic ease out
    EaseInOutElastic,    // Elastic ease in-out
    EaseInBounce,        // Bounce ease in
    EaseOutBounce,       // Bounce ease out
    EaseInOutBounce      // Bounce ease in-out
};

/** Forward declaration of the easing function pointer type
*/
typedef double(*EasingFunction)(double);

/** Interpolation helper class for easing functions (for application-layer use)
*/
class DUI_API EasingFunctions
{
public:
    /** Get the corresponding easing function pointer from the enumeration type
     * @param function Easing function enumeration value
     * @return Pointer to the corresponding easing function, or nullptr if it does not exist
     */
    static EasingFunction GetEasingFunction(EasingFunctionType function);

    /** Get the easing function type from its string name
    * @param [in] easingFunctionName Name of the easing function; the string name exactly matches the enumerator definition of EasingFunctionType
    */
    static EasingFunctionType GetEasingFunctionType(std::string easingFunctionName);

public:
    /** Constructor
    * @param [in] nStartValue Start value
    * @param [in] nEndValue End value
    * @param [in] nFrameCount Total number of animation frames
    * @param [in] easingFunctionType Easing function type to use
    */
    EasingFunctions(int32_t nStartValue, int32_t nEndValue, int32_t nFrameCount, EasingFunctionType easingFunctionType);
    ~EasingFunctions();

public:
    /** Get the eased value
    * @param [in] nCurrentFrame Current frame index, starting from 0; valid range is [0, nFrameCount], inclusive
    * @return Returns the eased value in the range [nStartValue, nEndValue], inclusive
    */
    int32_t GetEasingValue(int32_t nCurrentFrame) const;

    /** Get the eased value at the specified playback progress (supports sub-frame precision)
    * @param [in] progress Playback progress, valid range [0.0, 1.0]; 0.0 is the start value and 1.0 is the end value
    * @return Returns the eased value in the range [nStartValue, nEndValue], inclusive
    */
    int32_t GetEasingValue(double progress) const;

    /** Get animation playback start value
    */
    int32_t GetStartValue() const;

    /** Get animation playback end value
    */
    int32_t GetEndValue() const;

    /** Get total number of animation frames
    */
    int32_t GetFrameCount() const;

private:
    /** Start value (may be width, height, opacity, etc.)
    */
    int32_t m_nStartValue;

    /** End value (may be width, height, opacity, etc.)
    */
    int32_t m_nEndValue;

    /** Total number of animation frames
    */
    int32_t m_nFrameCount;

    /** Easing function used by the animation
    */
    EasingFunction m_easingFunction;
};

} //namespace ui

#endif //#define UI_ANIMATION_EASING_FUNCTIONS_H_
