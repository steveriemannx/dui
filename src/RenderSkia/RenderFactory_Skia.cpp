#include "dui/RenderSkia/RenderFactory_Skia.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/FontMgr_Skia.h"
#include "dui/RenderSkia/Bitmap_Skia.h"
#include "dui/RenderSkia/Brush_Skia.h"
#include "dui/RenderSkia/Pen_Skia.h"
#include "dui/RenderSkia/Path_Skia.h"
#include "dui/RenderSkia/Matrix_Skia.h"
#include "dui/RenderSkia/Render_Skia_Offscreen.h"
#include "dui/RenderSkia/Render_Skia_Bitmap.h"
#include "dui/RenderSkia/SkOffscreenGLContext.h"

#if defined (DUI_BUILD_FOR_SDL)
    #include "dui/RenderSkia/Render_Skia_SDL.h"
#elif defined (DUI_BUILD_FOR_WAYLAND)
    #include "dui/Core/MessageLoop_Wayland.h"
    #include "dui/RenderSkia/Render_Skia_Wayland.h"
    #include <wayland-client.h>
#elif defined (DUI_BUILD_FOR_X11)
    #include "dui/Core/MessageLoop_X11.h"
    #include "dui/RenderSkia/Render_Skia_X11.h"
    #include <X11/Xlib.h>
#elif defined (DUI_BUILD_FOR_WIN)
    #include "dui/RenderSkia/Render_Skia_Windows.h"
#elif defined (DUI_BUILD_FOR_MACOS)
    #include "dui/RenderSkia/Render_Skia_MacOS.h"
#endif

namespace ui {

class RenderFactory_Skia::TImpl
{
public:
    /** Skia font manager
    */
    std::shared_ptr<IFontMgr> m_pFontMgr;
};

RenderFactory_Skia::RenderFactory_Skia()
{
    m_impl = new TImpl;

    // Create the Skia font manager object, unique within the process
    m_impl->m_pFontMgr = std::make_shared<FontMgr_Skia>();
    ASSERT(m_impl->m_pFontMgr != nullptr);
}

RenderFactory_Skia::~RenderFactory_Skia()
{
    if (m_impl != nullptr) {
        delete m_impl;
        m_impl = nullptr;
    }
}

IFont* RenderFactory_Skia::CreateIFont()
{
    return new Font_Skia(m_impl->m_pFontMgr);
}

IPen* RenderFactory_Skia::CreatePen(UiColor color, float fWidth)
{
    return new Pen_Skia(color, fWidth);
}

IBrush* RenderFactory_Skia::CreateBrush(UiColor color)
{
    return new Brush_Skia(color);
}

IPath* RenderFactory_Skia::CreatePath()
{
    return new Path_Skia();
}

IMatrix* RenderFactory_Skia::CreateMatrix()
{
    return new Matrix_Skia();
}

IBitmap* RenderFactory_Skia::CreateBitmap()
{
    return new Bitmap_Skia();
}

IBitmap* RenderFactory_Skia::CreateBitmap(uint32_t nWidth, uint32_t nHeight, AlphaType alphaType)
{
    Bitmap_Skia* pBitmap = new Bitmap_Skia;
    if (!pBitmap->Init(nWidth, nHeight, nullptr, 1.0f, alphaType)) {
        delete pBitmap;
        pBitmap = nullptr;
    }
    return pBitmap;
}

std::unique_ptr<IRender> RenderFactory_Skia::CreateBitmapRender(IBitmap* pBitmap, const IRenderDpiPtr& spRenderDpi)
{
    if ((pBitmap == nullptr) || !pBitmap->IsValid()) {
        return nullptr;
    }
    auto pRender = std::make_unique<Render_Skia_Bitmap>(pBitmap);
    if (!pRender->IsValid()) {
        return nullptr;
    }
    pRender->SetRenderDpi(spRenderDpi);
    // Inject the render factory: rich text and other interfaces need it internally to create fonts
    pRender->SetRenderFactory(this);
    return pRender;
}

bool RenderFactory_Skia::IsOffscreenBackendSupported(RenderBackendType backendType) const
{
    if (backendType == RenderBackendType::kRaster_BackendType) {
        // Raster offscreen rendering is supported on all platforms
        return true;
    }
    if (backendType == RenderBackendType::kNativeGL_BackendType) {
        // GPU offscreen rendering depends on a thread-local GL context: either reuse a window context or create a background hidden window context
        return OffscreenGLContext::IsSupported();
    }
    // Other backends are not supported yet
    return false;
}

std::unique_ptr<IRender> RenderFactory_Skia::CreateOffscreenRender(uint32_t nWidth, uint32_t nHeight,
                                                                  const IRenderDpiPtr& spRenderDpi,
                                                                  RenderBackendType backendType,
                                                                  AlphaType alphaType)
{
    if (!IsOffscreenBackendSupported(backendType)) {
        // When the requested backend is unsupported, do not fall back silently
        return nullptr;
    }
    if ((nWidth > (uint32_t)Render_Skia_Offscreen::kMaxOffscreenSize) ||
        (nHeight > (uint32_t)Render_Skia_Offscreen::kMaxOffscreenSize)) {
        return nullptr;
    }
    if (((nWidth == 0) && (nHeight != 0)) || ((nWidth != 0) && (nHeight == 0))) {
        // Width and height must both be 0 (meaning create then Resize) or both be greater than 0
        return nullptr;
    }
    if (((uint64_t)nWidth * (uint64_t)nHeight * 4) > ((uint64_t)0xFFFFFFFF)) {
        // Pixel data length exceeds the uint32_t range; refuse to create
        return nullptr;
    }
    auto pRender = std::make_unique<Render_Skia_Offscreen>(nWidth, nHeight, backendType, alphaType);
    if (((nWidth > 0) && (nHeight > 0)) && !pRender->IsValid()) {
        // Canvas creation failed (e.g. out of memory)
        return nullptr;
    }
    pRender->SetRenderDpi(spRenderDpi);
    // Inject the render factory: rich text and other interfaces need it internally to create fonts
    pRender->SetRenderFactory(this);
    return pRender;
}

IRenderWindow* RenderFactory_Skia::CreateWindowRender(const IRenderDpiPtr& spRenderDpi, void* platformData, RenderBackendType backendType,
                                                     int32_t nMsaaSampleCount, bool bDisableVsync)
{
#if defined (DUI_BUILD_FOR_SDL)
    SDL_Window* sdlWindow = (SDL_Window*)platformData;
    // The SDL platform does not yet support MSAA and vertical sync configuration
    UNUSED_VARIABLE(nMsaaSampleCount);
    UNUSED_VARIABLE(bDisableVsync);
    IRenderWindow* pRender = new Render_Skia_SDL(sdlWindow, backendType);
#elif defined (DUI_BUILD_FOR_WAYLAND)
    wl_surface* wlSurface = static_cast<wl_surface*>(platformData);
    wl_shm* wlShm = MessageLoop_Wayland::GetShm();
    IRenderWindow* pRender = new Render_Skia_Wayland(wlSurface, wlShm, backendType);
#elif defined (DUI_BUILD_FOR_X11)
    Display* display = MessageLoop_X11::GetDisplay();
    ::Window xWindow = static_cast<::Window>(reinterpret_cast<uintptr_t>(platformData));
    XWindowAttributes attrs{};
    if ((display != nullptr) && (xWindow != 0)) {
        XGetWindowAttributes(display, xWindow, &attrs);
    }
    if ((xWindow == 0) && (display != nullptr)) {
        attrs.visual = DefaultVisual(display, DefaultScreen(display));
        attrs.depth = DefaultDepth(display, DefaultScreen(display));
        attrs.width = 1;
        attrs.height = 1;
    }
    IRenderWindow* pRender = new Render_Skia_X11(display, xWindow, attrs.visual, attrs.depth,
                                                 attrs.width, attrs.height, backendType);
#elif defined(DUI_BUILD_FOR_WIN)
    HWND hWnd = (HWND)platformData;
    IRenderWindow* pRender = new Render_Skia_Windows(hWnd, backendType, nMsaaSampleCount, bDisableVsync);
#elif defined(DUI_BUILD_FOR_MACOS)
    //The native macOS window passes its NSView* as platform data.
    IRenderWindow* pRender = new Render_Skia_MacOS(platformData, backendType);
#else
    UNUSED_VARIABLE(platformData);
    UNUSED_VARIABLE(backendType);
    UNUSED_VARIABLE(nMsaaSampleCount);
    UNUSED_VARIABLE(bDisableVsync);
    IRenderWindow* pRender = nullptr;
#endif
    ASSERT(pRender != nullptr);
    if (pRender != nullptr) {
        pRender->SetRenderDpi(spRenderDpi);
        // Inject the render factory: rich text and other interfaces need it internally to create fonts
        pRender->SetRenderFactory(this);
    }
    return pRender;
}

IFontMgr* RenderFactory_Skia::GetFontMgr() const
{
    ASSERT(m_impl->m_pFontMgr != nullptr);
    return m_impl->m_pFontMgr.get();
}

} // namespace ui
