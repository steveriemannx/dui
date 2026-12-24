#include "dui/Utils/ScreenCapture.h"
#include "dui/Utils/ScreenCapture_X11.h"
#include "dui/Utils/ScreenCapture_Wayland.h"
#include "dui/Core/GlobalManager.h"

#if defined (DUI_BUILD_FOR_LINUX_LIKE)
//Linux/FreeBSD OS

namespace ui
{
std::shared_ptr<IBitmap> ScreenCapture::CaptureBitmap(const ui::Window* pWindow)
{
    if (ScreenCapture_Wayland::IsWaylandEnvironment()) {
        // Wayland环境
        return ScreenCapture_Wayland::CaptureBitmap(pWindow);
    }
    else {
        // X11环境
        return ScreenCapture_X11::CaptureBitmap(pWindow);
    }    
}

} // namespace ui

#endif //defined (DUI_BUILD_FOR_LINUX_LIKE)
