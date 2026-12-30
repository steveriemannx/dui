#ifndef UI_UTILS_SCREEN_CAPTURE_WAYLAND_H_
#define UI_UTILS_SCREEN_CAPTURE_WAYLAND_H_

#include "dui/Render/IRender.h"
#include "dui/Core/Window.h"
#include <memory>

namespace ui
{
/** Screen capture (Linux Wayland implementation)
 *  Screen capture under Wayland is not implemented yet; CaptureBitmap only performs environment detection and returns nullptr;
 *  It also provides a Wayland desktop environment detection interface (compiled only on Linux/FreeBSD platforms).
 */
class DUI_API ScreenCapture_Wayland
{
public:
    /** Capture a screenshot of the screen containing the window
    * @param [in] pWindow Window, must not be nullptr
    * @return The current implementation always returns nullptr (Wayland screen capture is not implemented; also returns nullptr when pWindow is nullptr or not in a Wayland environment)
    */
    static std::shared_ptr<IBitmap> CaptureBitmap(const Window* pWindow);
        
    /** Check whether the current environment is a Wayland desktop (implementation delegates to VideoDriverUtil::IsWaylandSession)
    * @return Returns true when the current environment is a Wayland desktop, otherwise false
    */
    static bool IsWaylandEnvironment();
};

} // namespace ui

#endif // UI_UTILS_SCREEN_CAPTURE_WAYLAND_H_
