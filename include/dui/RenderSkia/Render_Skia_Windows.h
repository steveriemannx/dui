#ifndef UI_RENDER_SKIA_RENDER_WINDOWS_H_
#define UI_RENDER_SKIA_RENDER_WINDOWS_H_

#include "dui/RenderSkia/Render_Skia.h"

#ifdef DUI_BUILD_FOR_WIN
#include "dui/dui_config_windows.h"

namespace skwindow {
    class WindowContext;
}

namespace ui 
{
#if defined(_MSC_VER)
//C4250: Render_Skia_Windows inherits both Render_Skia (implementation) and IRenderWindow (interface, virtually inheriting IRender),
//Due to virtual base dominance, the compiler inherits IRender members through the Render_Skia implementation;
//This is the intended structure of this design, so suppress this warning.
#pragma warning(push)
#pragma warning(disable: 4250)
#endif

/** Windows implementation of the render engine interface
*/
class Render_Skia_Windows : public Render_Skia, public IRenderWindow
{
public:
    /** Constructor
    * @param [in] hWnd Associated window handle; may be nullptr
    * @param [in] backendType Backend rendering mode
    * @param [in] nMsaaSampleCount MSAA sample count (0 means use the default; minimum is 1, invalid values are treated as 1)
    * @param [in] bDisableVsync Whether to disable vertical sync (true disables it, false enables it)
    */
    Render_Skia_Windows(HWND hWnd, RenderBackendType backendType,
                        int32_t nMsaaSampleCount = 0, bool bDisableVsync = kDefaultDisableVsync);
    Render_Skia_Windows(const Render_Skia_Windows& r) = delete;
    Render_Skia_Windows& operator = (const Render_Skia_Windows& r) = delete;
    virtual ~Render_Skia_Windows() override;

public:
    /** Get the backend rendering type
    */
    virtual RenderBackendType GetRenderBackendType() const override;

    /** Size changed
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

    /** Paint and present to the screen (the Render implementation is already associated with the window), completed synchronously
    * @param [in] pRenderPaint Callback interface required for painting the UI
    */
    virtual bool PaintAndSwapBuffers(IRenderPaint* pRenderPaint) override;

    /** Whether the window back buffer content is complete and valid
    */
    virtual bool IsBackBufferValid() const override;

    /** Get a DC handle; call ReleaseRenderDC to release resources when no longer needed (Windows platform only)
    * @param [in] hWnd Window handle
    * @return Returns the DC handle associated with the window handle
    */
    virtual HDC GetRenderDC(HWND hWnd) override;

    /** Release DC resources (Windows platform only)
    * @param [in] hdc DC handle to release
    */
    virtual void ReleaseRenderDC(HDC hdc) override;

    /** Set the window shape to a rounded rectangle
    * @param [in] rcWnd Region to set the RGN for, in screen coordinates
    * @param [in] rx Width of the rounded corners; must not be 0
    * @param [in] ry Height of the rounded corners; must not be 0
    * @param [in] bRedraw Whether to redraw
    */
    virtual bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw) override;

    /** Set the window shape to a sharp rectangle
    * @param [in] rcWnd Region to set the RGN for, in screen coordinates
    * @param [in] bRedraw Whether to redraw
    */
    virtual bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw) override;

    /** Clear the window shape setting and restore the system default shape
    * @param [in] bRedraw Whether to redraw
    */
    virtual void ClearWindowRgn(bool bRedraw) override;

    /** Get the SkSurface interface
    */
    virtual SkSurface* GetSkSurface() const override;

    /** Get the SkCanvas interface
    */
    virtual SkCanvas* GetSkCanvas() const override;
    
private:
    /** Release the DC
    */
    void DeleteDC();

private:
    /** WindowContext object
    */
    std::unique_ptr<skwindow::WindowContext> m_pWindowContext;

    /** Backend rendering mode
    */
    RenderBackendType m_backendType;

    /** Associated window handle
    */
    HWND m_hWnd;

    /** Associated DC handle
    */
    HDC m_hDC;

    /** Original bitmap of the DC
    */
    HGDIOBJ m_hOldObj;
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

} // namespace ui

#endif // UI_RENDER_SKIA_RENDER_WINDOWS_H_

#endif //DUI_BUILD_FOR_WIN
