#ifndef UI_UTILS_SCREEN_CAPTURE_X11_H_
#define UI_UTILS_SCREEN_CAPTURE_X11_H_

#include "dui/Render/IRender.h"
#include "dui/Core/Window.h"
#include <memory>

namespace ui
{
/** Screen capture (Linux X11 implementation)
 *  Captures the entire display containing the window via X11 and converts it to a bitmap; compiled only on Linux/FreeBSD.
 */
class DUI_API ScreenCapture_X11
{
public:
    /** Captures a screenshot of the screen containing the window
    * @param [in] pWindow Window; must not be nullptr; returns nullptr immediately if it is nullptr
    * @return Returns the captured screen bitmap; returns nullptr if the argument is invalid, the X server cannot be connected to, or capture fails
    */
    static std::shared_ptr<IBitmap> CaptureBitmap(const Window* pWindow);
};

} // namespace ui

#endif // UI_UTILS_SCREEN_CAPTURE_X11_H_
