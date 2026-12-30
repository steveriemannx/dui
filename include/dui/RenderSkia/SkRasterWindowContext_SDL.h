#ifndef UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_SDL_H_
#define UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_SDL_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_SDL

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkSurface.h"
#include "include/core/SkCanvas.h"
#include "src/core/SkAutoMalloc.h"
#include "tools/window/RasterWindowContext.h"

// DisplayParams.fGrContextOptions has type GrContextOptions:
// The struct size differs depending on whether GR_TEST_UTILS is defined; a mismatch can crash the program, so check that this macro is consistent
#ifndef SK_GL
    #error Please check the macro definition: SK_GL must match the Skia library build options
#endif

#include "dui/RenderSkia/SkiaHeaderEnd.h"

// SDL types, forward declared
struct SDL_Window;
struct SDL_Texture;
struct SDL_Surface;

/** Diagnostic log switch for the fast path (memory buffer copy / direct draw)
*   Disabled by default: to investigate "fast path inactive, UI not refreshing, abnormal performance", uncomment the line below and rebuild
*/
//#define DUI_SDL_SWAP_BUFFER_DIAGNOSTICS

namespace ui 
{
class UiRect;
class IRender;
class IRenderPaint;

/** Origin of this class: skia\tools\window\win\RasterWindowContext_win.cpp, modified
*   Function and variable naming follow Skia conventions to make comparing modifications easier when syncing code later.
*/
class SkRasterWindowContext_SDL: public skwindow::internal::RasterWindowContext
{
public:
    SkRasterWindowContext_SDL(SDL_Window* sdlWindow, std::unique_ptr<const skwindow::DisplayParams> params);
    SkRasterWindowContext_SDL(const SkRasterWindowContext_SDL& r) = delete;
    SkRasterWindowContext_SDL& operator = (const SkRasterWindowContext_SDL& r) = delete;
    virtual ~SkRasterWindowContext_SDL() override;

public:
    /// Override of base class method; see the base declaration
    virtual sk_sp<SkSurface> getBackbufferSurface() override;
    virtual bool isValid() override { return m_sdlWindow != nullptr; }
    virtual void resize(int w, int h) override;
    virtual void setDisplayParams(std::unique_ptr<const skwindow::DisplayParams> params) override;

public:
    /** Draw and present to the screen (the Render implementation is already associated with the window), synchronously
    * @param [in] pRender Render engine interface
    * @param [in] pRenderPaint Callback interface used for UI drawing
    */
    bool PaintAndSwapBuffers(IRender* pRender, IRenderPaint* pRenderPaint);

    /** Whether the back buffer content is complete and valid (when valid it can be committed to the window without redrawing)
    */
    bool IsBackBufferValid() const { return m_bBackBufferValid; }

protected:
    /// Override of base class method; see the base declaration
    virtual void onSwapBuffers() override;

    /** After drawing finishes, push drawn data from the render engine to the window
    * @param [in] rcPaintList List of painted regions (multiple non-contiguous dirty rectangles)
    * @param [in] nLayeredWindowAlpha Window opacity, used as a parameter to UpdateLayeredWindow
    * @return Returns true on success, false on failure
    */
    bool SwapPaintBuffers(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha);

    /** After drawing finishes, push drawn data from the render engine to the window (directly updating the window device via the window Surface)
    * @param [in] rcPaintList List of painted regions (multiple non-contiguous dirty rectangles)
    * @param [in] nLayeredWindowAlpha Window opacity, used as a parameter to UpdateLayeredWindow
    * @return Returns true on success, false on failure
    */
    bool SwapPaintBuffersFast(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha);

    /** After drawing finishes, commit direct-draw mode data to the window
    * In direct-draw mode, the Skia surface directly wraps the SDL window surface pixels; drawn data is already written to the window surface without copying
    * @param [in] rcPaintList List of painted regions (multiple non-contiguous dirty rectangles)
    * @param [in] nLayeredWindowAlpha Window opacity (direct-draw mode supports only 255)
    * @return Returns true on success, false on failure
    */
    bool SwapPaintBuffersDirect(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha);

    /** Prepare the back buffer:
    * When conditions are met (the SDL window surface color byte order matches Skia), the back buffer directly wraps the SDL window surface pixels,
    * avoiding the memcpy of copying drawing results to the window surface; otherwise fall back to the double-buffered path using an internal memory buffer.
    * @param [in] nLayeredWindowAlpha Window opacity (values other than 255 require per-pixel alpha handling and cannot use direct draw)
    */
    void EnsureBackbufferSurface(uint8_t nLayeredWindowAlpha);

    /** Determine whether the SDL window surface can be used directly for Skia drawing (color byte order, size, and pixel format are compatible)
    * @param [in] sdlSurface SDL window surface
    * @param [in] nLayeredWindowAlpha Window opacity
    * @return Returns true if direct drawing is possible
    */
    bool CanUseDirectSurface(SDL_Surface* sdlSurface, uint8_t nLayeredWindowAlpha);

    /** Fall back to the double-buffered path using an internal memory buffer (the back buffer re-wraps the memory buffer pixels)
    */
    void SwitchToMemoryBackbuffer();

    /** Get the client-area rectangle of the current window
    * @param [out] rcClient Returns the client-area coordinates of the window
    */
    void GetClientRect(UiRect& rcClient) const;

    /** Mark already drawn regions as valid regions
    */
    void ValidateRect(const std::vector<UiRect>& rcPaintList) const;

    /** Release resources
    */
    void Clear();

private:
    /** Get the color value order for Skia
    */
    bool GetSkiaColorByteOrder(SkColorType backSurfaceColorType, int32_t& backR, int32_t& backG, int32_t& backB, int32_t& backA) const;

    /** Get the color value order for SDL
    */
    bool GetSDLColorByteOrder(int32_t sdlFormat, int32_t& sdlR, int32_t& sdlG, int32_t& sdlB, int32_t& sdlA) const;

    /** Get the color value order from a mask
    */
    int32_t GetColorByteOrder(uint32_t mask) const;

    /** Update the color byte order
    */
    void UpdateColorByteOrder(void* surfacePixels, int32_t nSurfaceWidth, const UiRect& rcPaint,
                              int32_t backR, int32_t backG, int32_t backB, int32_t backA,
                              int32_t sdlR, int32_t sdlG, int32_t sdlB, int32_t sdlA) const;

    /** Update the alpha value in colors
    */
    void UpdateColorAlpha(void* surfacePixels, int32_t nSurfaceWidth, const UiRect& rcPaint, uint8_t nLayeredWindowAlpha,
                          int32_t sdlR, int32_t sdlG, int32_t sdlB, int32_t sdlA);

#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS
    /** Output diagnostic logs for the fast path (direct draw / memory buffer copy) to confirm the exact reason the fast path is inactive
    * Each reason is logged only once to avoid log spam every frame
    * @param [in] nReasonCode Diagnostic reason code, values 1-31
    * @param [in] pSdlSurface Current SDL window surface (may be null; fetched internally if null)
    */
    void LogSwapBufferDiagnostics(int32_t nReasonCode, const SDL_Surface* pSdlSurface);
#endif

private:
    /** Surface data
    */
    SkAutoMalloc m_fSurfaceMemory;

    /** Surface interface
    */
    sk_sp<SkSurface> m_fBackbufferSurface;

    /** Associated window
    */
    SDL_Window* m_sdlWindow;

    /** SDL drawing texture
    */
    SDL_Texture* m_sdlTextrue;

    /** Drawing surface of the SDL window (in direct-draw mode, Skia's back buffer directly wraps this surface's pixels)
    */
    SDL_Surface* m_pSDLWindowSurface;

    /** Whether the back buffer directly wraps SDL window surface pixels (true: direct-draw mode, no memcpy)
    */
    bool m_bDirectSurface;

    /** In direct-draw mode, bytes per row of the SDL window surface (used to detect whether the window surface was recreated)
    */
    int32_t m_nDirectSurfacePitch;

    /** In direct-draw mode, pixel buffer pointer of the SDL window surface (used to detect whether the window surface was recreated)
    */
    void* m_pDirectSurfacePixels;

    /** Whether the back buffer content is complete and valid (true after a successful full draw; false after buffer recreation or size change)
    */
    bool m_bBackBufferValid;

#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS
    /** Reasons whose diagnostic log has already been output (bit flags to avoid repeating the same reason)
    */
    int32_t m_nLoggedDiagnosticFlags = 0;
#endif
};

} // namespace ui

#endif //DUI_BUILD_FOR_SDL

#endif // UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_SDL_H_
