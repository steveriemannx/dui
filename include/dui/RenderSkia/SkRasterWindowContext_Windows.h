#ifndef UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_WINDOWS_H_
#define UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_WINDOWS_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_WIN
#include "dui/dui_config_windows.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkSurface.h"
#include "tools/window/RasterWindowContext.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

// DisplayParams.fGrContextOptions has type GrContextOptions:
// Its struct size differs depending on whether GR_TEST_UTILS is defined; a mismatch will crash the program, so make sure this macro definition is consistent
#ifndef SK_GL
    #error Check the macro definition: SK_GL must match the Skia library build options
#endif

namespace ui 
{
class UiRect;
class IRenderWindow;
class IRenderPaint;

/** Derived from skia\tools\window\win\RasterWindowContext_win.cpp, with modifications
*   Function and variable naming follows Skia conventions to simplify comparing changes when syncing code later.
*/
class SkRasterWindowContext_Windows: public skwindow::internal::RasterWindowContext
{
public:
    SkRasterWindowContext_Windows(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params);
    SkRasterWindowContext_Windows(const SkRasterWindowContext_Windows& r) = delete;
    SkRasterWindowContext_Windows& operator = (const SkRasterWindowContext_Windows& r) = delete;
    virtual ~SkRasterWindowContext_Windows() override;

public:
    /// Overrides a base class method; see the base class declaration
    virtual sk_sp<SkSurface> getBackbufferSurface() override;
    virtual bool isValid() override { return SkToBool(m_hWnd); }
    virtual void resize(int w, int h) override;
    virtual void setDisplayParams(std::unique_ptr<const skwindow::DisplayParams> params) override;

public:
    /** Paint and present to the screen (the Render implementation is already associated with the window); completes synchronously
    * @param [in] pRender Render engine interface
    * @param [in] pRenderPaint Callback interface required for UI painting
    */
    bool PaintAndSwapBuffers(IRenderWindow* pRender, IRenderPaint* pRenderPaint);

    /** Whether the back buffer content is complete and valid (when valid it can be submitted directly to the window without repainting)
    */
    bool IsBackBufferValid() const { return m_bBackBufferValid; }

    /** Get the bitmap GDI handle
    */
    HBITMAP GetHBitmap() const;

protected:
    /// Overrides a base class method; see the base class declaration
    virtual void onSwapBuffers() override;

    /** After painting finishes, copy the painted data from the render engine to the window
    * @param [in] hPaintDC DC of the current paint operation
    * @param [in] rcPaintList List of painted regions (multiple disjoint dirty rectangles)
    * @param [in] pRender Rendering engine interface used to apply the paint results to the window
    * @param [in] nLayeredWindowAlpha Window opacity, passed as an argument to UpdateLayeredWindow
    * @return true on success, false on failure
    */
    bool SwapPaintBuffers(HDC hPaintDC, const std::vector<UiRect>& rcPaintList, IRenderWindow* pRender, uint8_t nLayeredWindowAlpha) const;

    /** Get the client-area rectangle of the current window
    * @param [out] rcClient Receives the window's client-area coordinates
    */
    void GetClientRect(UiRect& rcClient) const;

    /** Get the window rectangle of the current window
    * @param [out] rcWindow Receives the screen coordinates of the window's top-left and bottom-right corners
    */
    void GetWindowRect(UiRect& rcWindow) const;

    /** Create a device-independent bitmap
    *@return Returns the bitmap handle; the caller is responsible for releasing the bitmap resource
    */
    HBITMAP CreateHBitmap(int32_t nWidth, int32_t nHeight, bool flipHeight, LPVOID* pBits) const;

private:
    /** Surface interface
    */
    sk_sp<SkSurface> m_fBackbufferSurface;

    /** Window handle
    */
    HWND m_hWnd;

    /** Bitmap GDI handle
    */
    HBITMAP m_hBitmap;

    /** Whether the back buffer content is complete and valid (true after a full successful paint; false after buffer rebuild or size change)
    */
    bool m_bBackBufferValid;
};

} // namespace ui

#endif // UI_RENDER_SKIA_RASTER_WINDOW_CONTEXT_WINDOWS_H_

#endif //DUI_BUILD_FOR_WIN
