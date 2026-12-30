#ifndef UI_CORE_NATIVE_WINDOW_SHADOW_H_
#define UI_CORE_NATIVE_WINDOW_SHADOW_H_

#include "dui/Core/UiTypes.h"

namespace ui
{
/** System shadow type (implementation differs across operating system platforms)
*/
enum class NativeWindowShadowType
{
    kShadowSystemDisabled   = -1,   //Disable the operating system shadow
    kShadowSystemDefault    =  0,   //Operating system default shadow (rounded corners by default)
    kShadowSystemDoNotRound =  1,   //Operating system shadow with square corners
    kShadowSystemRound      =  2,   //Operating system shadow with rounded corners
    kShadowSystemSmallRound =  3,   //Operating system shadow with slightly rounded corners
};

} // namespace ui

#endif // UI_CORE_NATIVE_WINDOW_SHADOW_H_
