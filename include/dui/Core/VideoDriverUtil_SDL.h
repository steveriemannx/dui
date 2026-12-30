#ifndef UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_
#define UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_

#include "dui/dui_defs.h"

#ifdef DUI_BUILD_FOR_SDL

namespace ui {

/** Video driver utility class
* Notes:
*   1. The video driver is a process-level attribute and is independent of any specific window,
*      so it is checked centrally in this utility class to avoid repeatedly calling SDL APIs
*      and comparing strings in multiple places;
*   2. This class is available in SDL builds on Windows, macOS, Linux and FreeBSD. On non-Linux platforms,
*      IsWayland()/IsX11() return false, so call sites do not need platform-specific conditional compilation;
*   3. Determining the desktop session type (via environment variables) is separate from determining the video driver:
*      under XWayland, the video driver is "x11", but the desktop session is still Wayland.
*/
class DUI_API VideoDriverUtil
{
public:
    /** Video driver type
    */
    enum class Type
    {
        kUnknown,   //Unknown (SDL is not initialized or the driver cannot be obtained)
        kWindows,   //Windows driver
        kX11,       //X11 driver
        kWayland,   //Wayland driver
        kMacOS,     //macOS driver
        kOther      //Other driver
    };

    /** Gets the current SDL video driver type
    *   Note: returns kUnknown if called before SDL is initialized.
    */
    static Type GetType();

    /** Gets the current SDL video driver name (for example "wayland", "x11", "cocoa", "windows") for logging
    */
    static DString GetName();

    /** Whether the Wayland video driver is currently in use
    */
    static bool IsWayland();

    /** Whether the X11 video driver is currently in use
    */
    static bool IsX11();

    /** Whether the current desktop session is a Wayland session (detected via environment variables, compatible with XWayland)
    *   Returns false on non-Linux/FreeBSD platforms
    */
    static bool IsWaylandSession();

    /** Whether the current desktop session is an X11 session (detected via environment variables)
    * @param [in] bCheckDisplayEnv When true, falls back to the DISPLAY environment variable if the session type is not X11
    *                              (for compatibility with systems that do not set XDG_SESSION_TYPE)
    *                              When false, relies only on XDG_SESSION_TYPE
    *   Returns false on non-Linux/FreeBSD platforms
    */
    static bool IsX11Session(bool bCheckDisplayEnv = false);
};

} //namespace ui

#endif //DUI_BUILD_FOR_SDL

#if !defined(DUI_BUILD_FOR_SDL)

namespace ui {

/** Native-backend equivalent of the SDL video-driver helper.
 *
 * Dui's native backends choose Wayland versus X11 at compile time; there is no
 * runtime video-driver switch to inspect. The common code still uses the same
 * helper API, so provide a small, compile-time implementation for those builds.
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

#endif //!DUI_BUILD_FOR_SDL

#endif //UI_CORE_VIDEO_DRIVER_UTIL_SDL_H_
