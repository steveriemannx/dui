#ifndef UI_RENDER_SKIA_GL_WINDOW_CONTEXT_WINDOWS_H_
#define UI_RENDER_SKIA_GL_WINDOW_CONTEXT_WINDOWS_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_WIN
#include "dui/dui_config_windows.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkSurface.h"
#include "tools/window/GLWindowContext.h"

// DisplayParams.fGrContextOptions has type GrContextOptions:
// The struct size differs depending on whether the GR_TEST_UTILS macro is defined; a mismatch can crash the program, so verify that the macro definition is consistent
#ifndef SK_GL
    #error Please check the macro definition: SK_GL must be consistent with the Skia build options
#endif

#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui 
{
class UiRect;
class IRender;
class IRenderPaint;

/** This class is derived from skia\tools\window\win\GLWindowContext_win.cpp with modifications
*   Function and variable naming follows Skia conventions to make it easy to compare modifications when syncing code later.
*/
class SkGLWindowContext_Windows: public skwindow::internal::GLWindowContext
{
public:
    SkGLWindowContext_Windows(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params);
    SkGLWindowContext_Windows(const SkGLWindowContext_Windows& r) = delete;
    SkGLWindowContext_Windows& operator = (const SkGLWindowContext_Windows& r) = delete;
    virtual ~SkGLWindowContext_Windows() override;

public:
    /** Paint and present to the screen (the Render implementation is already associated with the window), synchronously
    * @param [in] pRender Render engine interface
    * @param [in] pRenderPaint Callback interface required for UI painting
    */
    bool PaintAndSwapBuffers(IRender* pRender, IRenderPaint* pRenderPaint);

    /** Whether the back buffer content is complete and valid (when valid, it can be committed directly to the window without repainting)
    */
    bool IsBackBufferValid() const;

    /** Set this window's OpenGL context as the current context
    * @return Returns true on success, false on failure
    * @note A thread may contain multiple windows that draw with OpenGL, while each thread can have only one current context;
    *       all OpenGL access entry points (painting, reading the back buffer, destroying, etc.) must first call this function;
    *       off-screen rendering reusing the window context must also call this function first (hence it is public)
    */
    bool MakeCurrent();

protected:
    /// Override parent class methods; please refer to the parent class declaration
    virtual void resize(int w, int h) override;
    virtual void onSwapBuffers() override;
    virtual sk_sp<SkSurface> getBackbufferSurface() override;
    virtual sk_sp<const GrGLInterface> onInitializeContext() override;
    virtual void onDestroyContext() override;

private:
    /** Release the window DC
    */
    void ReleaseWindowDC();

    /** Get the SkSurface corresponding to the window back buffer (created lazily and cached; rebuilt after the window is resized)
    * @return Returns the SkSurface wrapping the window's default framebuffer; returns nullptr if the window size is invalid or the context is unavailable
    * @note This function must be called while this window's OpenGL context is current
    */
    sk_sp<SkSurface> GetWindowSurface();

    /** Get the sample count used when creating Skia draw surfaces
    * Normally uses the sample count reported by the WGL pixel format (i.e. the multisample count);
    * when the GPU does not support multisampled render targets, falls back to single sampling (see m_bSingleSampleSurfaces)
    */
    int GetSurfaceSampleCount() const;

private:
    /** Window handle
    */
    HWND m_hWnd;

    /** The window DC used when creating the OpenGL context; matches the context lifetime
    */
    HDC m_hDC;

    /** OpenGL rendering context
    */
    HGLRC m_fHGLRC;

    /** Persistent GPU draw surface (FBO)
    * Both full and partial UI updates are drawn to this surface, and then the whole content is copied to the window back buffer:
    *  1. For partial incremental refresh, only the dirty region is repainted each frame and the rest comes from the previous frame,
    *     avoiding repainting the entire window every frame (small animations in large windows can significantly reduce CPU/GPU usage);
    *  2. For a full repaint, this surface is completely overwritten and its content remains valid across frames,
    *     so when the window is exposed (uncovering, restore from minimize) it can be committed directly without repainting the whole control tree.
    * This surface is rebuilt only when the window size changes or the context is destroyed, and is no longer released on full repaints
    */
    sk_sp<SkSurface> m_persistentSurface;

    /** The SkSurface corresponding to the window back buffer (OpenGL default framebuffer, i.e. FBO 0)
    * Note: do not use the base class getBackbufferSurface(), because the base class wraps according to the "currently bound FBO",
    *     and after the persistent surface is created or used, the currently bound FBO may no longer be the window's default framebuffer
    */
    sk_sp<SkSurface> m_windowSurface;

    /** Whether a full repaint is needed (true on first paint, size change, or after the persistent surface is rebuilt)
    */
    bool m_bNeedFullRedraw;

    /** Whether the draw surface falls back to single sampling
    * Some GPUs support multisampled window buffers (default framebuffer) but not multisampled render targets (render-to-texture),
    * in which case creating a Skia draw surface with the sample count reported by the pixel format fails, making the entire GL backend unusable;
    * in that case it falls back to a single-sampled surface so the GL backend remains usable (only losing MSAA anti-aliasing)
    */
    bool m_bSingleSampleSurfaces;
};

} // namespace ui

#endif // UI_RENDER_SKIA_GL_WINDOW_CONTEXT_WINDOWS_H_

#endif //DUI_BUILD_FOR_WIN
