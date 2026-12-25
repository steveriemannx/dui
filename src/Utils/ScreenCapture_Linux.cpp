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
#if defined(DUI_BUILD_FOR_WAYLAND)
    return ScreenCapture_Wayland::CaptureBitmap(pWindow);
#elif defined(DUI_BUILD_FOR_X11)
    return ScreenCapture_X11::CaptureBitmap(pWindow);
#else
    (void)pWindow;
    return nullptr;
#endif
}

} // namespace ui

#endif //defined (DUI_BUILD_FOR_LINUX_LIKE)
