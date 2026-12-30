#include "dui/RenderSkia/Render_Skia_SDL.h"
#include "dui/RenderSkia/SkRasterWindowContext_SDL.h"

#ifdef DUI_BUILD_FOR_SDL

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include "include/core/SkRegion.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

#ifdef DUI_BUILD_FOR_WIN
    #include "dui/RenderSkia/WindowRgn_Windows.h"
    #include "SDL3/SDL.h"
#endif

namespace ui {

/** Create a Raster-based WindowContext
* @param [in] hWnd The associated window handle; may be nullptr
* @param [in] params Display-related parameters
*/
std::unique_ptr<skwindow::WindowContext> MakeRasterForSDL(SDL_Window* sdlWindow, std::unique_ptr<const skwindow::DisplayParams> params)
{
    std::unique_ptr<skwindow::WindowContext> ctx(new SkRasterWindowContext_SDL(sdlWindow, std::move(params)));
    return ctx;
}

//Note: The SDL build mode does not yet implement a GPU (OpenGL) WindowContext, so there is no corresponding MakeGLForSDL function.
//When the caller requests kNativeGL_BackendType, it falls back to CPU rendering (see the Render_Skia_SDL constructor).

Render_Skia_SDL::Render_Skia_SDL(SDL_Window* sdlWindow, RenderBackendType backendType):
    m_sdlWindow(sdlWindow),
    m_backendType(backendType)
{
    //The SDL build mode does not yet support the kNativeGL_BackendType backend (there is no GL WindowContext implementation based on an SDL window).
    //Regardless of which backend is requested, it ultimately falls back to CPU rendering; the actual backend is determined by the return value of GetRenderBackendType().
    if (backendType == RenderBackendType::kNativeGL_BackendType) {
        //GPU rendering must be bound to a window
        ASSERT(m_sdlWindow != nullptr);
        if (m_sdlWindow == nullptr) {
            backendType = RenderBackendType::kRaster_BackendType;
        }
    }
    //The SDL backend does not support GL rendering; directly create a CPU-rendered context
    if (m_pWindowContext == nullptr) {
        //CPU rendering
        m_pWindowContext = MakeRasterForSDL(m_sdlWindow, std::make_unique<skwindow::DisplayParams>());
        ASSERT(m_pWindowContext != nullptr);
        if (m_pWindowContext != nullptr) {
            m_backendType = RenderBackendType::kRaster_BackendType;
        }        
    }
}

Render_Skia_SDL::~Render_Skia_SDL()
{
}

RenderBackendType Render_Skia_SDL::GetRenderBackendType() const
{
    return m_backendType;
}

bool Render_Skia_SDL::Resize(int32_t width, int32_t height)
{
    ASSERT((width > 0) && (height > 0));
    if ((width <= 0) || (height <= 0)) {
        return false;
    }
    if ((GetWidth() == width) && (GetHeight() == height)) {
        return true;
    }

    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return false;
    }
    m_pWindowContext->resize(width, height);
    ASSERT(GetSkCanvas() != nullptr);
    return true;
}

int32_t Render_Skia_SDL::GetWidth() const
{
    if (m_pWindowContext != nullptr) {
        return m_pWindowContext->width();
    }
    return 0;
}

int32_t Render_Skia_SDL::GetHeight() const
{
    if (m_pWindowContext != nullptr) {
        return m_pWindowContext->height();
    }
    return 0;
}

std::unique_ptr<ui::IRender> Render_Skia_SDL::Clone() const
{
    std::unique_ptr<ui::IRender> pClone = std::make_unique<ui::Render_Skia_SDL>(m_sdlWindow, m_backendType);
    pClone->Resize(GetWidth(), GetHeight());
    pClone->SetRenderDpi(GetRenderDpi());
    pClone->SetRenderFactory(GetRenderFactory());
    pClone->SetImageSamplingQuality(GetImageSamplingQuality());
    pClone->BitBlt(0, 0, GetWidth(), GetHeight(), this, 0, 0, RopMode::kSrcCopy);
    return pClone;
}

bool Render_Skia_SDL::PaintAndSwapBuffers(IRenderPaint* pRenderPaint)
{
    ASSERT(pRenderPaint != nullptr);
    ASSERT(m_pWindowContext != nullptr);
    if ((m_pWindowContext != nullptr) && (pRenderPaint != nullptr)) {
        if (m_backendType == RenderBackendType::kNativeGL_BackendType) {
            //The SDL build mode does not support the GL backend: it has already fallen back to CPU rendering at construction, so this branch will not be entered
            ASSERT(false);
        }
        else if (m_backendType == RenderBackendType::kRaster_BackendType) {
            SkRasterWindowContext_SDL* pWindowContext = dynamic_cast<SkRasterWindowContext_SDL*>(m_pWindowContext.get());
            ASSERT(pWindowContext != nullptr);
            if (pWindowContext != nullptr) {
                return pWindowContext->PaintAndSwapBuffers(this, pRenderPaint);
            }
        }
        else {
            ASSERT(false);
        }
    }
    return false;
}

bool Render_Skia_SDL::IsBackBufferValid() const
{
    if (m_pWindowContext == nullptr) {
        return false;
    }
    if (m_backendType == RenderBackendType::kRaster_BackendType) {
        SkRasterWindowContext_SDL* pWindowContext = dynamic_cast<SkRasterWindowContext_SDL*>(m_pWindowContext.get());
        if (pWindowContext != nullptr) {
            return pWindowContext->IsBackBufferValid();
        }
    }
    return false;
}

SkSurface* Render_Skia_SDL::GetSkSurface() const
{
    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return nullptr;
    }
    //Because m_pWindowContext stores internal member variables, returning the raw SkSurface pointer is safe
    sk_sp<SkSurface> backbuffer = m_pWindowContext->getBackbufferSurface();
    ASSERT(backbuffer != nullptr);
    return backbuffer.get();
}

SkCanvas* Render_Skia_SDL::GetSkCanvas() const
{
    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return nullptr;
    }
    sk_sp<SkSurface> backbuffer = m_pWindowContext->getBackbufferSurface();
    ASSERT(backbuffer != nullptr);
    if (backbuffer == nullptr) {
        return nullptr;
    }
    ASSERT(backbuffer->getCanvas() != nullptr);
    return backbuffer->getCanvas();
}

#ifdef DUI_BUILD_FOR_WIN

HDC Render_Skia_SDL::GetRenderDC(HWND /*hWnd*/)
{
    ASSERT(0);
    return nullptr;
}

void Render_Skia_SDL::ReleaseRenderDC(HDC /*hdc*/)
{
    ASSERT(0);
}

bool Render_Skia_SDL::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
    if (m_sdlWindow != nullptr) {
        SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
        HWND hWnd = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (::IsWindow(hWnd)) {
            return WindowRgn::SetWindowRoundRectRgn(hWnd, rcWnd, rx, ry, bRedraw);
        }
    }
    return false;
}

bool Render_Skia_SDL::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
    if (m_sdlWindow != nullptr) {
        SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
        HWND hWnd = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (::IsWindow(hWnd)) {
            return WindowRgn::SetWindowRectRgn(hWnd, rcWnd, bRedraw);
        }
    }
    return false;
}

void Render_Skia_SDL::ClearWindowRgn(bool bRedraw)
{
    if (m_sdlWindow != nullptr) {
        SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
        HWND hWnd = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (::IsWindow(hWnd)) {
            WindowRgn::ClearWindowRgn(hWnd, bRedraw);
        }
    }
}

#endif // DUI_BUILD_FOR_WIN

} // namespace ui

#endif //DUI_BUILD_FOR_SDL
