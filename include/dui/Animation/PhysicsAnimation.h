#ifndef UI_ANIMATION_PHYSICS_ANIMATION_H_
#define UI_ANIMATION_PHYSICS_ANIMATION_H_

#include "dui/dui_defs.h"

namespace ui
{

/** Physics animation type
*/
enum class AnimationPhysicsType: int8_t
{
    kNone    = 0,   // Do not use physics animation (play using an easing function)
    kSpring  = 1,   // Spring animation (for scenarios with a definite target value, such as panel expand/collapse)
    kInertia = 2    // Inertia animation (for scenarios with only an initial velocity and no target value, such as inertial list scrolling)
};

/** Global configuration and master switch for physics animations
*
*  Notes:
*  1. Enabled by default; when disabled, all physics animations automatically fall back to easing function animations with the same behavior as before enabling;
*  2. Each control still needs to enable it individually (such as Panel's collapse_physics, ScrollBox's inertia_scroll),
*     so enabling by default does not change the behavior of existing interfaces.
*/
class DUI_API PhysicsAnimation final
{
public:
    PhysicsAnimation() = delete;

    /** Set the master switch for physics animations
    */
    static void SetEnabled(bool bEnabled);

    /** Whether the physics animation master switch is enabled
    */
    static bool IsEnabled();

    /** Set the default spring parameters (stiffness, damping, mass)
    * @param [in] stiffness Stiffness; larger values spring back faster
    * @param [in] damping Damping; larger values reduce rebound
    * @param [in] mass Mass; larger values increase inertia
    */
    static void SetDefaultSpringParameters(double stiffness, double damping, double mass);

    /** Get the default spring parameters
    */
    static void GetDefaultSpringParameters(double& stiffness, double& damping, double& mass);

    /** Set the default inertia parameters
    * @param [in] friction Friction coefficient (1/second); larger values stop faster
    * @param [in] minVelocity Minimum velocity threshold (pixels/second); motion stops below this velocity
    */
    static void SetDefaultInertiaParameters(double friction, double minVelocity);

    /** Get the default inertia parameters
    */
    static void GetDefaultInertiaParameters(double& friction, double& minVelocity);
};

/** Spring integrator (damped harmonic oscillator, semi-implicit Euler integration)
*
*  Used for animations with a definite target value (such as a panel height smoothly changing from A to B).
*  Supports sub-pixel precision and integrates internally with a fixed small step size to avoid numerical divergence caused by frame rate fluctuations.
*/
class DUI_API SpringSimulation
{
public:
    SpringSimulation();
    ~SpringSimulation();

public:
    /** Set spring parameters
    * @param [in] stiffness Stiffness
    * @param [in] damping Damping
    * @param [in] mass Mass
    */
    void SetParameters(double stiffness, double damping, double mass);

    /** Set spring parameters by damping ratio (convenient for tuning the feel)
    * @param [in] stiffness Stiffness
    * @param [in] dampingRatio Damping ratio: 1.0 is critically damped (no rebound), values less than 1.0 rebound
    * @param [in] mass Mass
    */
    void SetParametersByDampingRatio(double stiffness, double dampingRatio, double mass);

    /** Reset integration state
    * @param [in] startValue Start value
    * @param [in] targetValue Target value
    * @param [in] startVelocity Initial velocity (pixels/second)
    */
    void Reset(double startValue, double targetValue, double startVelocity = 0.0);

    /** Change the target value (changing the target during playback transitions smoothly from the current state without jumping back)
    */
    void SetTarget(double targetValue);

    /** Advance by a time interval
    * @param [in] deltaSeconds Time delta (seconds)
    * @param [out] outValue Current value after advancing
    * @return Returns true if still moving, false if already at rest
    */
    bool Advance(double deltaSeconds, double& outValue);

    /** Whether it is already at rest
    */
    bool IsFinished() const { return m_bFinished; }

    /** Get the current value
    */
    double GetValue() const { return m_value; }

    /** Get the current velocity (pixels/second)
    */
    double GetVelocity() const { return m_velocity; }

private:
    // Stiffness
    double m_stiffness;

    // Damping
    double m_damping;

    // Mass
    double m_mass;

    // Current value
    double m_value;

    // Target value
    double m_targetValue;

    // Current velocity (pixels/second)
    double m_velocity;

    // Whether it is already at rest
    bool m_bFinished;
};

/** Inertia integrator (exponential friction decay)
*
*  Used for animations with only an initial velocity and no definite target value (such as inertial list scrolling):
*  Velocity decays as v(t) = v0 * exp(-friction * t), and the total coasting distance is v0 / friction.
*/
class DUI_API InertiaSimulation
{
public:
    InertiaSimulation();
    ~InertiaSimulation();

public:
    /** Set inertia parameters
    * @param [in] friction Friction coefficient (1/second); larger values stop faster
    * @param [in] minVelocity Minimum velocity threshold (pixels/second); motion stops below this velocity
    * @param [in] maxMillSeconds Maximum duration (milliseconds), used as a safety cap; <=0 means unlimited
    */
    void SetParameters(double friction, double minVelocity, int32_t maxMillSeconds);

    /** Set the value range (stops immediately upon reaching a boundary, for naturally halting when scrolling to the top/bottom)
    * @param [in] minValue Minimum value
    * @param [in] maxValue Maximum value
    */
    void SetValueRange(double minValue, double maxValue);

    /** Reset integration state
    * @param [in] startValue Start value
    * @param [in] startVelocity Initial velocity (pixels/second, sign indicates direction)
    */
    void Reset(double startValue, double startVelocity);

    /** Advance by a time interval
    * @param [in] deltaSeconds Time delta (seconds)
    * @param [out] outValue Current value after advancing
    * @return Returns true if still moving, false if already stopped
    */
    bool Advance(double deltaSeconds, double& outValue);

    /** Whether it is already stopped
    */
    bool IsFinished() const { return m_bFinished; }

    /** Get the current value
    */
    double GetValue() const { return m_value; }

    /** Get the current velocity (pixels/second)
    */
    double GetVelocity() const { return m_velocity; }

private:
    // Friction coefficient (1/second)
    double m_friction;

    // Minimum velocity threshold (pixels/second)
    double m_minVelocity;

    // Current value
    double m_value;

    // Current velocity (pixels/second)
    double m_velocity;

    // Lower value bound
    double m_minValue;

    // Upper value bound
    double m_maxValue;

    // Maximum duration (milliseconds)
    int32_t m_maxMillSeconds;

    // Elapsed duration (milliseconds)
    int32_t m_elapsedMillSeconds;

    // Whether it is already stopped
    bool m_bFinished;
};

} // namespace ui

#endif // UI_ANIMATION_PHYSICS_ANIMATION_H_
