#ifndef UI_RENDER_SKIA_SK_OFFSCREEN_GL_CONTEXT_H_
#define UI_RENDER_SKIA_SK_OFFSCREEN_GL_CONTEXT_H_

#include "dui/dui_config.h"

class GrDirectContext;

namespace skwindow {
    class WindowContext;
}

namespace ui
{

/** GL context management for GPU off-screen rendering (one shared per thread)
*
* Key constraints:
*  1. A GL context is thread-private; GPU off-screen rendering objects must be used and destroyed on the thread that created them;
*  2. When a window GL context already exists on the same thread, reuse one window's GrDirectContext (multiple windows supported; later-registered windows take priority);
*  3. Otherwise lazily create a hidden-window-backed background GL context (1x1, not shown);
*  4. Supported only on Windows platforms with non-ARM64 and non-SDL builds (Windows ARM64 has no WGL implementation;
*     SDL builds have no corresponding GL WindowContext implementation, so GPU off-screen rendering is never supported).
*/
class OffscreenGLContext
{
public:
    /** Whether the current thread supports GPU off-screen rendering
    */
    static bool IsSupported();

    /** Get the GrDirectContext shared by the current thread
    * @return Returns the GrDirectContext pointer (its lifetime is managed by this class; callers must not release it); returns nullptr when unavailable
    */
    static GrDirectContext* GetDirectContext();

    /** Register the current thread's window GL context (called after the window render object is created successfully)
    */
    static void RegisterWindowContext(skwindow::WindowContext* pContext);

    /** Unregister the current thread's window GL context (called before the window render object is destroyed)
    */
    static void UnregisterWindowContext(skwindow::WindowContext* pContext);
};

} // namespace ui

#endif // UI_RENDER_SKIA_SK_OFFSCREEN_GL_CONTEXT_H_
