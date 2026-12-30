#ifndef UI_ANIMATION_POPUP_ANIMATION_H_
#define UI_ANIMATION_POPUP_ANIMATION_H_

#include "dui/Animation/EasingFunctions.h"
#include "dui/dui_defs.h"
#include <memory>

namespace ui
{

class AnimationPlayer;
class WindowBase;

/** Global configuration and master switch for popup animations
*
*  Used for the show transition of popup windows (Flyout / Popover / Popconfirm, Menu and submenus, Combo drop-down windows, etc.):
*  When a window is shown, the layered window alpha fades from 0 to 255, producing an overall fade-in effect.
*
*  Notes:
*  1. Enabled by default; when disabled, popups are shown instantly as before;
*  2. All popups share the same parameters; individual popups do not need separate configuration;
*  3. Applies only to layered windows (Layered Window); non-layered windows automatically skip the animation.
*/
class DUI_API PopupAnimation final
{
public:
    PopupAnimation() = delete;

    /** Set the master switch for popup animations
    */
    static void SetEnabled(bool bEnabled);

    /** Whether the master popup animation switch is enabled
    */
    static bool IsEnabled();

    /** Set the fade-in duration (milliseconds, default 120; <=0 means no animation)
    */
    static void SetTotalMillSeconds(int32_t nTotalMillSeconds);

    /** Get the fade-in duration (milliseconds)
    */
    static int32_t GetTotalMillSeconds();

    /** Set the easing function used for fade-in (default EaseOutCubic)
    */
    static void SetEasingFunctionType(EasingFunctionType easingFunctionType);

    /** Get the easing function used for fade-in
    */
    static EasingFunctionType GetEasingFunctionType();

    /** Play the popup fade-in animation
    * @param [in] pWindow Popup window (must already be created and be a layered window)
    * @param [in,out] pPlayer Animation player: created and assigned internally; the caller is responsible for keeping the object (usually as a window member),
    *                         repeated calls stop the previous animation first
    * @note When the master switch is off, the duration is 0, or the window is not a layered window, the alpha is set directly to the window's target alpha value without animation
    */
    static void PlayFadeIn(WindowBase* pWindow, std::unique_ptr<AnimationPlayer>& pPlayer);
};

} // namespace ui

#endif // UI_ANIMATION_POPUP_ANIMATION_H_
