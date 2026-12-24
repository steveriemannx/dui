#include "dui/Utils/ScreenCapture_Wayland.h"
#include "dui/Core/GlobalManager.h"

#if defined (DUI_BUILD_FOR_LINUX_LIKE)
//Linux/FreeBSD OS

#include "dui/Core/VideoDriverUtil_SDL.h"

namespace ui
{
bool ScreenCapture_Wayland::IsWaylandEnvironment()
{
    return VideoDriverUtil::IsWaylandSession();
}

std::shared_ptr<IBitmap> ScreenCapture_Wayland::CaptureBitmap(const ui::Window* pWindow)
{
    if (pWindow == nullptr) {
        return nullptr;
    }

    // Get the native window pointer
    const NativeWindow* pNativeWnd = pWindow->NativeWnd();
    if (pNativeWnd == nullptr) {
        return nullptr;
    }
    
    // Detect the Wayland environment early and return failure directly
    if (!IsWaylandEnvironment()) {
        return nullptr;
    }
    
    return nullptr;
}

} // namespace ui

#endif //defined (DUI_BUILD_FOR_LINUX_LIKE)
