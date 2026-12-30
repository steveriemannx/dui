#ifndef UI_RENDER_SKIA_RENDER_SDL_H_
#define UI_RENDER_SKIA_RENDER_SDL_H_

#include "dui/RenderSkia/Render_Skia.h"

#ifdef DUI_BUILD_FOR_SDL

namespace skwindow {
    class WindowContext;
}

//SDL types, forward declared
struct SDL_Window;

namespace ui 
{
#if defined(_MSC_VER)
//C4250: Render_Skia_SDL inherits both Render_Skia (implementation) and IRenderWindow (interface, virtually inheriting IRender);
//due to virtual base dominance, the compiler inherits IRender members through Render_Skia's implementation;
//this is the intended structure of the design, so suppress this warning.
#pragma warning(push)
#pragma warning(disable: 4250)
#endif

/** SDL implementation of the rendering engine interface
*/
class Render_Skia_SDL: public Render_Skia, public IRenderWindow
{
public:
    /** Constructor
    * @param [in] sdlWindow Associated window, may be nullptr
    * @param [in] backendType Backend drawing mode
    */
    Render_Skia_SDL(SDL_Window* sdlWindow, RenderBackendType backendType);
    Render_Skia_SDL(const Render_Skia_SDL& r) = delete;
    Render_Skia_SDL& operator = (const Render_Skia_SDL& r) = delete;
    virtual ~Render_Skia_SDL() override;

public:
    /** Get the backend rendering type
    */
    virtual RenderBackendType GetRenderBackendType() const override;

    /** The size has changed
    */
    virtual bool Resize(int32_t width, int32_t height) override;

    /** Get the width
    */
    virtual int32_t GetWidth() const override;

    /** Get the height
    */
    virtual int32_t GetHeight() const override;

    /** Clone a new render object
    */
    virtual std::unique_ptr<IRender> Clone() const override;

    /** Draw and flush to the screen (the Render implementation is already associated with the window), completes synchronously
    * @param [in] pRenderPaint Callback interface required for rendering the UI
    */
    virtual bool PaintAndSwapBuffers(IRenderPaint* pRenderPaint) override;

    /** Whether the window back buffer content is complete and valid
    */
    virtual bool IsBackBufferValid() const override;

#ifdef DUI_BUILD_FOR_WIN
    /** Get a DC handle; after use, call ReleaseDC to release the resource (Windows platform only)
    * @param [in] hWnd Window handle
    * @return Returns the DC handle associated with the window handle
    */
    virtual HDC GetRenderDC(HWND hWnd) override;

    /** Release DC resources (Windows platform only)
    * @param [in] hdc The DC handle to release
    */
    virtual void ReleaseRenderDC(HDC hdc) override;

    /** Set the window shape to a rounded rectangle (Windows platform only)
    * @param [in] rcWnd The region for which RGN is set, in screen coordinates
    * @param [in] rx Width of the rounded corners; must not be 0
    * @param [in] ry Height of the rounded corners; must not be 0
    * @param [in] bRedraw Whether to redraw
    * @return Returns true on success; false if unsupported on the platform or the arguments are invalid
    */
    virtual bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw) override;

    /** Set the window shape to a square-cornered rectangle (Windows platform only)
    * @param [in] rcWnd The region for which RGN is set, in screen coordinates
    * @param [in] bRedraw Whether to redraw
    * @return Returns true on success; false if unsupported on the platform or the arguments are invalid
    */
    virtual bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw) override;

    /** Clear the window shape setting and restore the system default shape (Windows platform only)
    * @param [in] bRedraw Whether to redraw
    */
    virtual void ClearWindowRgn(bool bRedraw) override;
#endif

    /** Get the SkSurface interface
    */
    virtual SkSurface* GetSkSurface() const override;

    /** Get the SkCanvas interface
    */
    virtual SkCanvas* GetSkCanvas() const override;
   
private:
    /** WindowContext object
    */
    std::unique_ptr<skwindow::WindowContext> m_pWindowContext;

    /** Backend drawing mode
    */
    RenderBackendType m_backendType;

    /** Associated window
    */
    SDL_Window* m_sdlWindow;
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

} // namespace ui

#endif //DUI_BUILD_FOR_SDL

#endif // UI_RENDER_SKIA_RENDER_SDL_H_
