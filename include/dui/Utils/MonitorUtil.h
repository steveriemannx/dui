#ifndef UI_UTILS_MONITOR_UTIL_H_
#define UI_UTILS_MONITOR_UTIL_H_

#include "dui/Core/UiTypes.h"

namespace ui
{
class WindowBase;

/** Helper class for monitor display scaling (all functions are static)
 *  Used to get the DPI scale of the monitor containing a window (or the primary monitor),
 *  as well as the pixel density value of the window;
 *  A scale of 1.0f means 100%, and 1.0f is also returned when retrieval fails.
 */
class DUI_API MonitorUtil
{
public:
    /** Get the DPI scale of the monitor containing the window; if pWindowBase is nullptr, get the primary monitor's DPI scale
    * @param [in] pWindowBase Window pointer, may be nullptr; when it is nullptr or the window has not been created yet, the primary monitor's scale is returned
    * @param [out] fWindowPixelDensity Returns the window's pixel density value; returns 1.0f when the window is invalid
    * @return Returns the DPI scale of the window; 1.0f means 100%
    */
    static float GetWindowDisplayScale(const WindowBase* pWindowBase, float& fWindowPixelDensity);

    /** Get the DPI scale of the primary monitor
    * @return Returns the DPI scale of the primary monitor; 1.0f means 100%; returns 1.0f when retrieval fails
    */
    static float GetPrimaryMonitorDisplayScale();

};

} // namespace ui

#endif // UI_UTILS_MONITOR_UTIL_H_
