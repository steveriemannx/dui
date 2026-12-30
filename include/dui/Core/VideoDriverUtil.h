#ifndef UI_CORE_VIDEO_DRIVER_UTIL_H_
#define UI_CORE_VIDEO_DRIVER_UTIL_H_

#include "dui/dui_defs.h"

namespace ui {

/** Compile-time video backend helper for the native platform backends.
*
* Dui's native backends choose Wayland versus X11 at compile time; there is no
* runtime video-driver switch to inspect. The common code uses this small
* compile-time implementation.
*/
class DUI_API VideoDriverUtil
{
public:
    static bool IsWayland()
    {
#if defined(DUI_BUILD_FOR_WAYLAND)
        return true;
#else
        return false;
#endif
    }

    static bool IsX11()
    {
#if defined(DUI_BUILD_FOR_X11)
        return true;
#else
        return false;
#endif
    }

    static bool IsWaylandSession() { return IsWayland(); }
    static bool IsX11Session(bool = false) { return IsX11(); }
};

} //namespace ui

#endif //UI_CORE_VIDEO_DRIVER_UTIL_H_
