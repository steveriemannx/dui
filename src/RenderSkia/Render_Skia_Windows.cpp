#include "dui/RenderSkia/Render_Skia_Windows.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/RenderSkia/SkRasterWindowContext_Windows.h"
#include "dui/RenderSkia/SkGLWindowContext_Windows.h"
#include "dui/RenderSkia/WindowRgn_Windows.h"

#include "dui/Utils/LogUtil.h"
#include "dui/Utils/StringUtil.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include "include/core/SkRegion.h"
#include "include/gpu/ganesh/GrContextOptions.h"
#include "tools/window/DisplayParams.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui {

/** Creates a Raster-implemented WindowContext
* @param [in] hWnd Associated window handle; may be nullptr
* @param [in] params Display-related parameters
*/
std::unique_ptr<skwindow::WindowContext> MakeRasterForWin(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params)
{
    std::unique_ptr<skwindow::WindowContext> ctx =
        std::make_unique<SkRasterWindowContext_Windows>(hWnd, std::move(params));
    return ctx;
}

/** Creates a GPU-implemented WindowContext
* @param [in] hWnd Associated window handle; may be nullptr
* @param [in] params Display-related parameters
*/
std::unique_ptr<skwindow::WindowContext> MakeGLForWin(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params)
{
#if defined(_M_ARM64)
    // Skia upstream has no WGL/OpenGL implementation for Windows ARM64 (SkWGL_win.cpp and
    // GrGLMakeNativeInterface are both empty under _M_ARM64), so ARM64 uses CPU drawing only.
    (void)hWnd;
    (void)params;
    return nullptr;
#else
    if (!::IsWindow(hWnd)) {
        LogUtil::OutputLine("MakeGLForWin: hWnd is not a valid window");
        return nullptr;
    }
    std::unique_ptr<skwindow::WindowContext> ctx =
        std::make_unique<SkGLWindowContext_Windows>(hWnd, std::move(params));
    if (!ctx->isValid()) {
        LogUtil::OutputLine("MakeGLForWin: ctx is not valid (WGL context creation failed or directContext is null)");
        return nullptr;
    }
    // In some runtime environments (remote desktop, virtual machines, driver anomalies) a WGL context can be created but creating GrDirectContext fails:
    // at that point this backend has no usable drawing canvas, so it must fall back to CPU drawing; otherwise GetSkCanvas() always returns a null pointer
    if (ctx->directContext() == nullptr) {
        LogUtil::OutputLine("Render_Skia_Windows: failed to create GrDirectContext, fall back to CPU rendering");
        return nullptr;
    }
    // Further verify whether the render target can be created: on failure also fall back to CPU drawing,
    // to avoid subsequent drawing flows (such as text measurement during window creation) being unable to get a canvas
    if ((ctx->width() > 0) && (ctx->height() > 0) && (ctx->getBackbufferSurface() == nullptr)) {
        LogUtil::OutputLine(StringUtil::Printf("Render_Skia_Windows: failed to create GL surface (size=%dx%d, samples=%d, stencil=%d), fall back to CPU rendering",
                                              ctx->width(), ctx->height(), ctx->sampleCount(), ctx->stencilBits()));
        return nullptr;
    }
    return ctx;
#endif
}

Render_Skia_Windows::Render_Skia_Windows(HWND hWnd, RenderBackendType backendType,
                                         int32_t nMsaaSampleCount, bool bDisableVsync):
    m_hWnd(hWnd),
    m_backendType(backendType),
    m_hDC(nullptr),
    m_hOldObj(nullptr)
{
    if (backendType == RenderBackendType::kNativeGL_BackendType) {
        // GPU drawing must be bound to a window
        ASSERT(::IsWindow(hWnd));
        if (!::IsWindow(hWnd)) {
            backendType = RenderBackendType::kRaster_BackendType;
        }
    }
    // Create WindowContext
    if (backendType == RenderBackendType::kNativeGL_BackendType) {
        // GPU drawing: configure MSAA sample count and vertical sync from settings
        skwindow::DisplayParamsBuilder displayParamsBuilder;
        if (nMsaaSampleCount > 0) {
            displayParamsBuilder.msaaSampleCount(nMsaaSampleCount);
        }
        if (bDisableVsync) {
            displayParamsBuilder.disableVsync(true);
        }
        // Set GrContextOptions to optimize GPU rendering performance
        // - fAllowMultipleGlyphCacheTextures: allow the glyph atlas to use multiple textures,
        //   reducing purge + rebuild thrashing when the atlas is full (DrawString is a major CPU cost)
        // - fMinimumStagingBufferSize: increase to 128KB so more small texture uploads
        //   are merged into one buffer, reducing glBufferData call count
        // - fRuntimeProgramCacheSize: increase to 512 to cache more shader programs,
        //   reducing shader compilation (shader compilation is expensive on initial window creation)
        GrContextOptions ctxOptions;
        ctxOptions.fAllowMultipleGlyphCacheTextures = GrContextOptions::Enable::kYes;
        ctxOptions.fMinimumStagingBufferSize = 128 * 1024;
        ctxOptions.fRuntimeProgramCacheSize = 512;
        displayParamsBuilder.grContextOptions(ctxOptions);
        m_pWindowContext = MakeGLForWin(hWnd, displayParamsBuilder.detach());
#if !defined(_M_ARM64)
        if (m_pWindowContext == nullptr) {
            // Some runtime environments (remote desktop, virtual machines, missing OpenGL drivers, etc.) cannot create an OpenGL context;
            // this is a normal scenario: automatically fall back to CPU drawing here without asserting
            LogUtil::OutputLine("Render_Skia_Windows: OpenGL is not available, fall back to CPU rendering");
        }
#endif
        if (m_pWindowContext != nullptr) {
            m_backendType = RenderBackendType::kNativeGL_BackendType;
        }        
    }
    // If GL fails, create a CPU-drawn context
    if (m_pWindowContext == nullptr) {
        // CPU drawing
        m_pWindowContext = MakeRasterForWin(hWnd, std::make_unique <skwindow::DisplayParams>());
        ASSERT(m_pWindowContext != nullptr);
        if (m_pWindowContext != nullptr) {
            m_backendType = RenderBackendType::kRaster_BackendType;
        }        
    }
}

Render_Skia_Windows::~Render_Skia_Windows()
{
    DeleteDC();
}

RenderBackendType Render_Skia_Windows::GetRenderBackendType() const
{
    return m_backendType;
}

bool Render_Skia_Windows::Resize(int32_t width, int32_t height)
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
    // Release the drawing DC first, then adjust the window context:
    // Adjusting the window context deletes the old back buffer; if the bitmap is still selected into m_hDC, DeleteObject fails and leaks GDI objects
    DeleteDC();
    m_pWindowContext->resize(width, height);
    ASSERT(GetSkCanvas() != nullptr);
    return true;
}

int32_t Render_Skia_Windows::GetWidth() const
{
    if (m_pWindowContext != nullptr) {
        return m_pWindowContext->width();
    }
    return 0;
}

int32_t Render_Skia_Windows::GetHeight() const
{
    if (m_pWindowContext != nullptr) {
        return m_pWindowContext->height();
    }
    return 0;
}

std::unique_ptr<ui::IRender> Render_Skia_Windows::Clone() const
{
    if (m_backendType == RenderBackendType::kNativeGL_BackendType) {
        // OpenGL drawing must be bound to a window, and a second OpenGL context cannot be created on the same window (otherwise it degrades to CPU drawing),
        // so return an offscreen render object here and copy the current window content into it
        IRenderFactory* pRenderFactory = GetRenderFactory();
        if (pRenderFactory == nullptr) {
            return nullptr;
        }
        std::unique_ptr<ui::IRender> pClone = pRenderFactory->CreateOffscreenRender(
            (uint32_t)GetWidth(), (uint32_t)GetHeight(), GetRenderDpi());
        if (pClone == nullptr) {
            return nullptr;
        }
        pClone->SetImageSamplingQuality(GetImageSamplingQuality());
        pClone->BitBlt(0, 0, GetWidth(), GetHeight(), this, 0, 0, RopMode::kSrcCopy);
        return pClone;
    }
    std::unique_ptr<ui::IRender> pClone = std::make_unique<ui::Render_Skia_Windows>(m_hWnd, m_backendType);
    pClone->Resize(GetWidth(), GetHeight());
    pClone->SetRenderDpi(GetRenderDpi());
    pClone->SetRenderFactory(GetRenderFactory());
    pClone->SetImageSamplingQuality(GetImageSamplingQuality());
    pClone->BitBlt(0, 0, GetWidth(), GetHeight(), this, 0, 0, RopMode::kSrcCopy);
    return pClone;
}

bool Render_Skia_Windows::PaintAndSwapBuffers(IRenderPaint* pRenderPaint)
{
    ASSERT(pRenderPaint != nullptr);
    ASSERT(m_pWindowContext != nullptr);
    if ((m_pWindowContext != nullptr) && (pRenderPaint != nullptr)) {
#if defined(_M_ARM64)
        // ARM64 has no OpenGL backend (not implemented by Skia); only CPU drawing is used
        if (m_backendType == RenderBackendType::kRaster_BackendType) {
#else
        if (m_backendType == RenderBackendType::kNativeGL_BackendType) {
            SkGLWindowContext_Windows* pWindowContext = dynamic_cast<SkGLWindowContext_Windows*>(m_pWindowContext.get());
            ASSERT(pWindowContext != nullptr);
            if (pWindowContext != nullptr) {
                return pWindowContext->PaintAndSwapBuffers(this, pRenderPaint);
            }
        }
        else if (m_backendType == RenderBackendType::kRaster_BackendType) {
#endif
            SkRasterWindowContext_Windows* pWindowContext = dynamic_cast<SkRasterWindowContext_Windows*>(m_pWindowContext.get());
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

bool Render_Skia_Windows::IsBackBufferValid() const
{
    if (m_pWindowContext == nullptr) {
        return false;
    }
#if !defined(_M_ARM64)
    if (m_backendType == RenderBackendType::kNativeGL_BackendType) {
        SkGLWindowContext_Windows* pWindowContext = dynamic_cast<SkGLWindowContext_Windows*>(m_pWindowContext.get());
        if (pWindowContext != nullptr) {
            return pWindowContext->IsBackBufferValid();
        }
        return false;
    }
#endif
    if (m_backendType == RenderBackendType::kRaster_BackendType) {
        SkRasterWindowContext_Windows* pWindowContext = dynamic_cast<SkRasterWindowContext_Windows*>(m_pWindowContext.get());
        if (pWindowContext != nullptr) {
            return pWindowContext->IsBackBufferValid();
        }
    }
    return false;
}

SkSurface* Render_Skia_Windows::GetSkSurface() const
{
    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return nullptr;
    }
    // Since m_pWindowContext stores member variables internally, returning the raw SkSurface pointer is safe
    // Note: The drawing surface is created lazily and may be temporarily unavailable when the window is minimized or the size is invalid; return nullptr then, and do not assert
    sk_sp<SkSurface> backbuffer = m_pWindowContext->getBackbufferSurface();
    return backbuffer.get();
}

SkCanvas* Render_Skia_Windows::GetSkCanvas() const
{
    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return nullptr;
    }
    // Note: The drawing surface is created lazily and may be temporarily unavailable when the window is minimized or the size is invalid; return nullptr for the caller to handle
    // (e.g. text measurement does not need a canvas); do not assert failure
    sk_sp<SkSurface> backbuffer = m_pWindowContext->getBackbufferSurface();
    if (backbuffer == nullptr) {
        return nullptr;
    }
    ASSERT(backbuffer->getCanvas() != nullptr);
    return backbuffer->getCanvas();
}

HDC Render_Skia_Windows::GetRenderDC(HWND hWnd)
{
    if (m_hDC != nullptr) {
        return m_hDC;
    }
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return nullptr;
    }
    ASSERT(m_pWindowContext != nullptr);
    if (m_pWindowContext == nullptr) {
        return nullptr;
    }
    SkRasterWindowContext_Windows* pWindowContext = dynamic_cast<SkRasterWindowContext_Windows*>(m_pWindowContext.get());
    if (pWindowContext == nullptr) {
        // If it is not CPU-rendered, do not provide a DC; currently only RichEdit uses GetRenderDC, so return nullptr here to let RichEdit use another drawing method
        ASSERT(GetRenderBackendType() != RenderBackendType::kRaster_BackendType);
        return nullptr;
    }

    HBITMAP hBitmap = pWindowContext->GetHBitmap();
    ASSERT(hBitmap != nullptr);
    if (hBitmap == nullptr) {
        return nullptr;
    }
    HDC hDeskDC = ::GetDC(hWnd);
    HDC hGetDC = ::CreateCompatibleDC(hDeskDC);
    ::ReleaseDC(hWnd, hDeskDC);
    hDeskDC = nullptr;

    m_hOldObj = ::SelectObject(hGetDC, hBitmap);

    if (skCanvas->isClipEmpty()) {
        ::IntersectClipRect(hGetDC, 0, 0, 0, 0);
    }
    else if (skCanvas->isClipRect()) {
        SkRect rcClip;
        if (skCanvas->getLocalClipBounds(&rcClip)) {
            RECT rc = { (int)rcClip.left(),(int)rcClip.top(),(int)rcClip.right(),(int)rcClip.bottom() };
            ::InflateRect(&rc, -1, -1); // Note: shrink inward by one pixel
            ::IntersectClipRect(hGetDC, rc.left, rc.top, rc.right, rc.bottom);
        }
    }
    else
    {
        SkRegion rgn;
        skCanvas->temporary_internal_getRgnClip(&rgn);
        SkRegion::Iterator it(rgn);
        int nCount = 0;
        for (; !it.done(); it.next()) {
            ++nCount;
        }
        it.rewind();

        int nSize = sizeof(RGNDATAHEADER) + nCount * sizeof(RECT);
        RGNDATA* rgnData = (RGNDATA*)::malloc(nSize);
        ASSERT(rgnData != nullptr);
        if (rgnData != nullptr) {
            memset(rgnData, 0, nSize);
            rgnData->rdh.dwSize = sizeof(RGNDATAHEADER);
            rgnData->rdh.iType = RDH_RECTANGLES;
            rgnData->rdh.nCount = nCount;
            rgnData->rdh.rcBound.right = GetWidth();
            rgnData->rdh.rcBound.bottom = GetHeight();

            nCount = 0;
            LPRECT pRc = (LPRECT)rgnData->Buffer;
            for (; !it.done(); it.next()) {
                SkIRect skrc = it.rect();
                RECT rc = { skrc.fLeft,skrc.fTop,skrc.fRight,skrc.fBottom };
                pRc[nCount++] = rc;
            }

            HRGN hRgn = ::ExtCreateRegion(nullptr, nSize, rgnData);
            ::free(rgnData);
            ::SelectClipRgn(hGetDC, hRgn);
            ::DeleteObject(hRgn);
        }
    }

    ::SetGraphicsMode(hGetDC, GM_ADVANCED);
    const SkPoint& ptOrg = GetPointOrg();
    ::SetViewportOrgEx(hGetDC, (int)ptOrg.x(), (int)ptOrg.y(), nullptr);

    struct IxForm
    {
        enum Index {
            kMScaleX = 0,
            kMSkewX,
            kMTransX,
            kMSkewY,
            kMScaleY,
            kMTransY,
            kMPersp0,
            kMPersp1,
            kMPersp2
        };
    };
    SkMatrix mtx = skCanvas->getTotalMatrix();
    XFORM xForm = { mtx.get(IxForm::kMScaleX),mtx.get(IxForm::kMSkewY),
                    mtx.get(IxForm::kMSkewX),mtx.get(IxForm::kMScaleY),
                    mtx.get(IxForm::kMTransX),mtx.get(IxForm::kMTransY) };
    ::SetWorldTransform(hGetDC, &xForm);
    m_hDC = hGetDC;
    return hGetDC;
}

void Render_Skia_Windows::ReleaseRenderDC(HDC hdc)
{
    if (hdc == m_hDC) {
        DeleteDC();
    }
}

void Render_Skia_Windows::DeleteDC()
{
    if (m_hDC != nullptr) {
        if (m_hOldObj != nullptr) {
            ::SelectObject(m_hDC, m_hOldObj);
            m_hOldObj = nullptr;
        }
        ::DeleteDC(m_hDC);
        m_hDC = nullptr;
    }
}

bool Render_Skia_Windows::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
    return WindowRgn::SetWindowRoundRectRgn(m_hWnd, rcWnd, rx, ry, bRedraw);
}

bool Render_Skia_Windows::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
    return WindowRgn::SetWindowRectRgn(m_hWnd, rcWnd, bRedraw);
}

void Render_Skia_Windows::ClearWindowRgn(bool bRedraw)
{
    return WindowRgn::ClearWindowRgn(m_hWnd, bRedraw);
}

} // namespace ui

#endif //DUI_BUILD_FOR_WIN
