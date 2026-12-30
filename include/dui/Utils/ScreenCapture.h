#ifndef UI_UTILS_SCREEN_CAPTURE_H_
#define UI_UTILS_SCREEN_CAPTURE_H_

#include "dui/Render/IRender.h"
#include "dui/Core/Window.h"
#include <memory>

namespace ui
{
/** Screen capture
 *  Captures the entire screen content of the display containing the window (not the window's own area) and saves it as a bitmap object;
 *  returns a null pointer when capture fails; callers must check for null themselves.
 */
class DUI_API ScreenCapture
{
public:
    /** Capture a screenshot of the screen containing the window
    * @param [in] pWindow The window, which must not be nullptr; returns nullptr immediately if it is nullptr
    * @return Returns the captured screen bitmap; returns nullptr when parameters are invalid, the render factory is unavailable, or the system call fails
    */
    static std::shared_ptr<IBitmap> CaptureBitmap(const Window* pWindow);
};

} // namespace ui

#endif // UI_UTILS_SCREEN_CAPTURE_H_
