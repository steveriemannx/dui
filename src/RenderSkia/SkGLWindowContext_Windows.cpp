#include "dui/RenderSkia/SkGLWindowContext_Windows.h"
#include "dui/RenderSkia/SkOffscreenGLContext.h"
#include "dui/Render/IRender.h"

// Upstream Skia has no Windows ARM64 WGL implementation: SkWGL_win.cpp is entirely
// excluded under _M_ARM64, and GrGLMakeNativeInterface() directly returns nullptr on ARM64, so this rendering backend
// is unavailable on ARM64 (Render_Skia_Windows automatically falls back to CPU rendering).
#if defined(DUI_BUILD_FOR_WIN) && !defined(_M_ARM64)

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkSurface.h"
#include "tools/ganesh/gl/win/SkWGL.h"
#include "tools/window/GLWindowContext.h"

#include <GL/gl.h>

#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui {

SkGLWindowContext_Windows::SkGLWindowContext_Windows(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params):
    skwindow::internal::GLWindowContext(std::move(params)),
    m_hWnd(hWnd),
    m_hDC(nullptr),
    m_fHGLRC(nullptr),
    m_bNeedFullRedraw(true),
    m_bSingleSampleSurfaces(false)
{
    ASSERT(::IsWindow(hWnd));
    fWidth = 0;
    fHeight = 0;
    this->initializeContext();
    if (isValid()) {
        // Register to the current thread so GPU offscreen rendering can reuse this GL context
        OffscreenGLContext::RegisterWindowContext(this);
    }
}

SkGLWindowContext_Windows::~SkGLWindowContext_Windows()
{
    OffscreenGLContext::UnregisterWindowContext(this);
    // The surface object must be released before destroying the GL context to avoid Skia accessing destroyed GL resources
    // Releasing GPU resources requires this window's context to be current
    MakeCurrent();
    m_persistentSurface.reset();
    m_windowSurface.reset();
    // Offscreen rendering may share this window's GrDirectContext: before destroying the GL context, mark it as abandoned
    // so subsequent draw calls become safe no-ops and avoid accessing a destroyed OpenGL context
    if (auto pDirectContext = this->directContext()) {
        pDirectContext->abandonContext();
    }
    this->destroyContext();
}

void SkGLWindowContext_Windows::resize(int nWidth, int nHeight)
{
    if (nWidth < 0) {
        nWidth = 0;
    }
    if (nHeight < 0) {
        nHeight = 0;
    }
    if ((fWidth == nWidth) && (fHeight == nHeight)) {
        return;
    }
    // When the window resizes, only rebuild SkSurface and keep the WGL context and GrDirectContext unchanged:
    // this avoids repeatedly destroying/creating the OpenGL context while dragging to resize, preventing stutter and flicker
    if (!MakeCurrent()) {
        return;
    }
    fWidth = nWidth;
    fHeight = nHeight;
    // Rebuild the drawing surface at the new size on the next getBackbufferSurface()
    fSurface.reset();
    m_persistentSurface.reset();
    m_windowSurface.reset();
    m_bNeedFullRedraw = true;
    glViewport(0, 0, nWidth, nHeight);
}

void SkGLWindowContext_Windows::onSwapBuffers()
{
    if (m_hDC == nullptr) {
        return;
    }
    ::SwapBuffers(m_hDC);
}

bool SkGLWindowContext_Windows::MakeCurrent()
{
    if (m_fHGLRC == nullptr) {
        return false;
    }
    // If the current context is already this window's context, no need to set it again (this check costs very little and avoids multiple wglMakeCurrent calls per frame)
    if (::wglGetCurrentContext() == m_fHGLRC) {
        return true;
    }
    if (m_hDC == nullptr) {
        ASSERT(::IsWindow(m_hWnd));
        if (!::IsWindow(m_hWnd)) {
            return false;
        }
        m_hDC = ::GetDC(m_hWnd);
        if (m_hDC == nullptr) {
            return false;
        }
    }
    return ::wglMakeCurrent(m_hDC, m_fHGLRC) != FALSE;
}

void SkGLWindowContext_Windows::ReleaseWindowDC()
{
    if (m_hDC != nullptr) {
        if (::IsWindow(m_hWnd)) {
            ::ReleaseDC(m_hWnd, m_hDC);
        }
        m_hDC = nullptr;
    }
}

sk_sp<SkSurface> SkGLWindowContext_Windows::getBackbufferSurface()
{
    // Multiple windows using OpenGL rendering may exist in the same thread; ensure this window's context is current before reading the back buffer
    if (!MakeCurrent()) {
        return nullptr;
    }

    // After a size change, the persistent surface needs to be rebuilt
    if ((m_persistentSurface != nullptr) &&
        ((m_persistentSurface->width() != fWidth) || (m_persistentSurface->height() != fHeight))) {
        m_persistentSurface.reset();
        m_bNeedFullRedraw = true;
    }
    if (m_persistentSurface != nullptr) {
        return m_persistentSurface;
    }

    if ((fWidth <= 0) || (fHeight <= 0)) {
        // Window minimized and similar cases: no usable drawing size
        return nullptr;
    }

    GrDirectContext* pDirectContext = this->directContext();
    if (pDirectContext == nullptr) {
        return nullptr;
    }

    // Create a persistent GPU render target: UI is drawn to this surface, only dirty regions are redrawn each frame, and content persists across frames
    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    SkImageInfo info = SkImageInfo::Make(fWidth, fHeight, kRGBA_8888_SkColorType, kPremul_SkAlphaType,
                                         (pDisplayParams != nullptr) ? pDisplayParams->colorSpace() : nullptr);
    const SkSurfaceProps* pSurfaceProps = (pDisplayParams != nullptr) ? &pDisplayParams->surfaceProps() : nullptr;
    int nSampleCount = GetSurfaceSampleCount();
    m_persistentSurface = SkSurfaces::RenderTarget(pDirectContext,
                                                   skgpu::Budgeted::kNo,
                                                   info,
                                                   nSampleCount,
                                                   kTopLeft_GrSurfaceOrigin,
                                                   pSurfaceProps);
    if ((m_persistentSurface == nullptr) && (nSampleCount > 1)) {
        // Some GPUs support multisampled window buffers (default framebuffer) but not multisampled render targets (render-to-texture):
        // in this case creating the surface with pixel-format sample count fails, making the whole GL backend unusable, so fall back to a single-sample surface
        m_bSingleSampleSurfaces = true;
        nSampleCount = 1;
        m_persistentSurface = SkSurfaces::RenderTarget(pDirectContext,
                                                       skgpu::Budgeted::kNo,
                                                       info,
                                                       nSampleCount,
                                                       kTopLeft_GrSurfaceOrigin,
                                                       pSurfaceProps);
    }
    if (m_persistentSurface == nullptr) {
        // When the GPU render target cannot be created, fall back to drawing directly to the window's back buffer
        return GetWindowSurface();
    }
    // Newly created surface content is undefined: clear it and mark that a full redraw is needed
    m_persistentSurface->getCanvas()->clear(SK_ColorTRANSPARENT);
    m_bNeedFullRedraw = true;
    return m_persistentSurface;
}

sk_sp<SkSurface> SkGLWindowContext_Windows::GetWindowSurface()
{
    // Needs rebuild after size change (fWidth/fHeight have been updated during window resize)
    if ((m_windowSurface != nullptr) &&
        ((m_windowSurface->width() != fWidth) || (m_windowSurface->height() != fHeight))) {
        m_windowSurface.reset();
    }
    if (m_windowSurface != nullptr) {
        return m_windowSurface;
    }
    GrDirectContext* pDirectContext = this->directContext();
    if ((pDirectContext == nullptr) || (fWidth <= 0) || (fHeight <= 0)) {
        return nullptr;
    }

    // Explicitly wrap the window's default framebuffer (FBO 0); cannot use the base class implementation:
    // the base class wraps according to the "currently bound FBO", but after a persistent surface is created or used, the bound FBO may no longer be the default framebuffer,
    // causing the persistent surface itself to be treated as the window back buffer and the UI fails to display
    GrGLFramebufferInfo fbInfo;
    fbInfo.fFBOID = 0;
    fbInfo.fFormat = 0x8058; //GL_RGBA8
    fbInfo.fProtected = skgpu::Protected::kNo;

    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    sk_sp<SkColorSpace> colorSpace;
    const SkSurfaceProps* pSurfaceProps = nullptr;
    if (pDisplayParams != nullptr) {
        colorSpace = pDisplayParams->colorSpace();
        pSurfaceProps = &pDisplayParams->surfaceProps();
    }
    int nSampleCount = GetSurfaceSampleCount();
    GrBackendRenderTarget backendRenderTarget =
        GrBackendRenderTargets::MakeGL(fWidth, fHeight, nSampleCount, fStencilBits, fbInfo);
    m_windowSurface = SkSurfaces::WrapBackendRenderTarget(pDirectContext,
                                                         backendRenderTarget,
                                                         kBottomLeft_GrSurfaceOrigin,
                                                         kRGBA_8888_SkColorType,
                                                         colorSpace,
                                                         pSurfaceProps);
    if ((m_windowSurface == nullptr) && (nSampleCount > 1)) {
        // Same as getBackbufferSurface(): when multisampled render targets are not supported, fall back to a single-sample window surface
        m_bSingleSampleSurfaces = true;
        nSampleCount = 1;
        backendRenderTarget = GrBackendRenderTargets::MakeGL(fWidth, fHeight, nSampleCount, fStencilBits, fbInfo);
        m_windowSurface = SkSurfaces::WrapBackendRenderTarget(pDirectContext,
                                                             backendRenderTarget,
                                                             kBottomLeft_GrSurfaceOrigin,
                                                             kRGBA_8888_SkColorType,
                                                             colorSpace,
                                                             pSurfaceProps);
    }
    return m_windowSurface;
}

int SkGLWindowContext_Windows::GetSurfaceSampleCount() const
{
    if (m_bSingleSampleSurfaces) {
        return 1;
    }
    return (fSampleCount > 0) ? fSampleCount : 1;
}

sk_sp<const GrGLInterface> SkGLWindowContext_Windows::onInitializeContext()
{
    ASSERT(::IsWindow(m_hWnd));
    if (!::IsWindow(m_hWnd)) {
        return nullptr;
    }
    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    ASSERT(pDisplayParams != nullptr);
    if (pDisplayParams == nullptr) {
        return nullptr;
    }

    if (m_fHGLRC != nullptr) {
        destroyContext();
    }

    if (m_hDC == nullptr) {
        m_hDC = ::GetDC(m_hWnd);
    }
    if (m_hDC == nullptr) {
        return nullptr;
    }

    m_fHGLRC = SkCreateWGLContext(m_hDC, pDisplayParams->msaaSampleCount(), false /* deepColor */,
                                  kGLPreferCompatibilityProfile_SkWGLContextRequest);
    if (nullptr == m_fHGLRC) {
        ReleaseWindowDC();
        return nullptr;
    }

    // After successful creation it must immediately be made the current context: subsequent Vsync settings and state initialization depend on the current context
    if (!::wglMakeCurrent(m_hDC, m_fHGLRC)) {
        // When the context is unavailable, must clean up the created context and return failure so the upper layer falls back to CPU rendering
        ::wglDeleteContext(m_fHGLRC);
        m_fHGLRC = nullptr;
        ReleaseWindowDC();
        return nullptr;
    }

    // Vsync must be set after the context becomes current, otherwise the setting has no effect
    SkWGLExtensions extensions;
    if (extensions.hasExtension(m_hDC, "WGL_EXT_swap_control")) {
        extensions.swapInterval(pDisplayParams->disableVsync() ? 0 : 1);
    }

    // Check whether RenderDoc is attached; if so, recreate the context using Core Profile
    {
        sk_sp<const GrGLInterface> glInterface = GrGLMakeNativeInterface();
        const bool renderDocAttached = (glInterface != nullptr) && glInterface->hasExtension("GL_EXT_debug_tool");
        glInterface.reset();
        if (renderDocAttached) {
            // Before deleting the current context, the current context must be unset, otherwise deletion fails
            ::wglMakeCurrent(nullptr, nullptr);
            ::wglDeleteContext(m_fHGLRC);
            m_fHGLRC = SkCreateWGLContext(m_hDC, pDisplayParams->msaaSampleCount(), false /* deepColor */,
                                          kGLPreferCoreProfile_SkWGLContextRequest);
            if (nullptr == m_fHGLRC) {
                ReleaseWindowDC();
                return nullptr;
            }
            if (!::wglMakeCurrent(m_hDC, m_fHGLRC)) {
                ::wglDeleteContext(m_fHGLRC);
                m_fHGLRC = nullptr;
                ReleaseWindowDC();
                return nullptr;
            }
            // After recreating the context, Vsync needs to be set again
            SkWGLExtensions coreExtensions;
            if (coreExtensions.hasExtension(m_hDC, "WGL_EXT_swap_control")) {
                coreExtensions.swapInterval(pDisplayParams->disableVsync() ? 0 : 1);
            }
        }
    }

    glClearStencil(0);
    glClearColor(0, 0, 0, 0);
    glStencilMask(0xffffffff);
    glClear(GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

    // use DescribePixelFormat to get the stencil and color bit depth.
    int pixelFormat = ::GetPixelFormat(m_hDC);
    PIXELFORMATDESCRIPTOR pfd = {0, };
    DescribePixelFormat(m_hDC, pixelFormat, sizeof(pfd), &pfd);
    fStencilBits = pfd.cStencilBits;

    // Get sample count if the MSAA WGL extension is present
    if (extensions.hasExtension(m_hDC, "WGL_ARB_multisample")) {
        static const int kSampleCountAttr = SK_WGL_SAMPLES;
        extensions.getPixelFormatAttribiv(m_hDC,
            pixelFormat,
            0,
            1,
            &kSampleCountAttr,
            &fSampleCount);
        fSampleCount = std::max(fSampleCount, 1);
    }
    else {
        fSampleCount = 1;
    }

    RECT rect;
    ::GetClientRect(m_hWnd, &rect);
    fWidth = rect.right - rect.left;
    fHeight = rect.bottom - rect.top;
    glViewport(0, 0, fWidth, fHeight);
    return GrGLMakeNativeInterface();
}

void SkGLWindowContext_Windows::onDestroyContext()
{
    if (m_fHGLRC != nullptr) {
        // No longer rely on the assumption that "this context happens to be current"; switch to this window's context first, then unset the current context and delete it
        MakeCurrent();
        ::wglMakeCurrent(nullptr, nullptr);
        ::wglDeleteContext(m_fHGLRC);
        m_fHGLRC = nullptr;
    }
    ReleaseWindowDC();
}

bool SkGLWindowContext_Windows::PaintAndSwapBuffers(IRender* pRender, IRenderPaint* pRenderPaint)
{
    HWND hWnd = m_hWnd;
    ASSERT(::IsWindow(hWnd));
    if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
        return false;
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return false;
    }
    ASSERT(pRenderPaint != nullptr);
    if (pRenderPaint == nullptr) {
        return false;
    }

    // Multiple windows using OpenGL rendering may exist in the same thread; must switch to this window's context before drawing
    if (!MakeCurrent()) {
        return false;
    }

    // ---- Only resubmit the back buffer (window expose, occlusion recovery, restore from minimize, etc.) ----
    // When the persistent surface holds a complete client-area image with valid content, copy directly to the window and skip UI repaint
    if (pRenderPaint->IsPresentOnly() && IsBackBufferValid()) {
        PAINTSTRUCT ps = { 0, };
        ::BeginPaint(hWnd, &ps);
        bool bPresented = false;
        sk_sp<SkSurface> backbuffer = GetWindowSurface();
        if (backbuffer != nullptr) {
            SkCanvas* pCanvas = backbuffer->getCanvas();
            if ((pCanvas != nullptr) && (m_persistentSurface != nullptr)) {
                SkPaint paint;
                paint.setBlendMode(SkBlendMode::kSrc);
                m_persistentSurface->draw(pCanvas, 0, 0, SkSamplingOptions(SkFilterMode::kNearest), &paint);
                bPresented = true;
            }
        }
        ::EndPaint(hWnd, &ps);
        if (bPresented) {
            // Asynchronous submission (kNo): SwapBuffers itself synchronizes with the display
            if (auto dContext = this->directContext()) {
                dContext->flushAndSubmit(GrSyncCpu::kNo);
            }
            swapBuffers();
            return true;
        }
        // Back buffer submission failed: fall back to the normal paint flow
    }

    // ---- Query update region ----
    // Must query before BeginPaint: BeginPaint validates (clears) the window update region,
    // after which GetUpdateRect would always return false and partial incremental refresh would not work
    RECT rectClient = { 0, };
    ::GetClientRect(m_hWnd, &rectClient);
    const int32_t clientW = rectClient.right - rectClient.left;
    const int32_t clientH = rectClient.bottom - rectClient.top;
    RECT rectUpdate = { 0, };
    const bool bHasUpdateRect = (::GetUpdateRect(m_hWnd, &rectUpdate, FALSE) != FALSE);

    // ---- Query update region list (multiple non-contiguous dirty rects, for finer partial drawing) ----
    const UiRect rcClient(rectClient.left, rectClient.top, rectClient.right, rectClient.bottom);
    std::vector<UiRect> rcPaintList;
    UiRect rcUpdate;
    if (bHasUpdateRect && pRenderPaint->GetUpdateRects(rcPaintList)) {
        std::vector<UiRect> rcValidList;
        for (UiRect& rcItem : rcPaintList) {
            rcItem.Intersect(rcClient);
            if (!rcItem.IsEmpty()) {
                rcValidList.push_back(rcItem);
                rcUpdate.Union(rcItem);
            }
        }
        rcPaintList.swap(rcValidList);
    }
    if (rcUpdate.IsEmpty() && bHasUpdateRect) {
        // Fallback: use the union boundary of the update region
        rcUpdate = UiRect(rectUpdate.left, rectUpdate.top, rectUpdate.right, rectUpdate.bottom);
    }

    // ---- Determine whether this is a full redraw ----
    bool bFullRedraw = m_bNeedFullRedraw;
    if (!bFullRedraw) {
        if (!bHasUpdateRect || rcUpdate.IsEmpty()) {
            // No update region (e.g. direct paint call, window size 0, etc.): fall back to full redraw,
            // ensuring the window content is always correct (cannot simply skip painting)
            bFullRedraw = true;
        }
        else {
            const int32_t updateW = rcUpdate.Width();
            const int32_t updateH = rcUpdate.Height();
            if ((updateW >= clientW) && (updateH >= clientH)) {
                // Update region covers the entire client area: treat as full redraw
                bFullRedraw = true;
            }
        }
    }

    // ---- Set drawing target: uniformly draw to the persistent surface, then copy the whole image to window FBO 0 ----
    // Cannot bypass the persistent surface and draw directly to FBO 0 on full redraw: FBO 0 content becomes invalid after SwapBuffers,
    // and the persistent surface is the prerequisite for "only submit, no repaint on window expose" (see IsBackBufferValid).
    // If a full redraw releases the persistent surface, the immediately following expose can only trigger another full-page repaint.
    if ((m_persistentSurface == nullptr) && (getBackbufferSurface() == nullptr)) {
        return false;
    }
    if (m_persistentSurface == nullptr) {
        // Persistent surface unavailable (GPU does not support render-to-texture): back buffer content is undefined after swap,
        // inter-frame content cannot be preserved, so can only fall back to full redraw drawing directly to FBO 0
        bFullRedraw = true;
    }
    else if (m_bNeedFullRedraw) {
        // Persistent surface was just created (content cleared to transparent) or rebuilt due to window size change:
        // this time a full paint is required, otherwise after copying the whole surface to the window, content outside dirty regions would be cleared
        bFullRedraw = true;
    }
    const bool bUsePersistentCopy = (m_persistentSurface != nullptr);

    // ---- Determine rcPaint ----
    UiRect rcPaint;
    if (bFullRedraw) {
        rcPaint = rcClient;
        rcPaintList.clear();
        rcPaintList.push_back(rcClient);
    }
    else {
        // Partial redraw: draw only dirty regions
        rcPaint = rcUpdate;
        if (rcPaintList.empty()) {
            rcPaintList.push_back(rcPaint);
        }
    }
    if (rcPaint.IsEmpty()) {
        return false;
    }
    m_bNeedFullRedraw = false;

    // ---- Follow the Win32 PAINT protocol: BeginPaint validates the window update region ----
    PAINTSTRUCT ps = { 0, };
    ::BeginPaint(hWnd, &ps);

    // ---- Set the dirty-rect list and canvas clip region for this paint (union of multiple dirty rects; area outside dirty regions is not re-rasterized) ----
    int32_t nClipState = pRender->BeginPaintRects(rcPaintList);

    // ---- Execute drawing ----
    // DoPaint internally obtains the persistent surface via IRender::GetSkCanvas() -> Render_Skia_Windows::GetSkCanvas()
    //   -> m_pWindowContext->getBackbufferSurface()
    const bool bPaintOk = pRenderPaint->DoPaint(rcPaint);

    // ---- Restore clip state ----
    pRender->EndPaintRects(nClipState);

    if (!bPaintOk) {
        // Paint not completed: persistent surface content is incomplete; next time must fully redraw
        m_bNeedFullRedraw = true;
        ::EndPaint(hWnd, &ps);
        return false;
    }

    // ---- Copy the whole content of the persistent surface to FBO 0 ----
    // On partial redraw, content outside dirty regions comes from the previous frame; on full redraw, ensure the window display matches the persistent surface,
    // so that subsequent window exposes can be submitted directly (no repaint needed)
    if (bUsePersistentCopy) {
        sk_sp<SkSurface> backbuffer = GetWindowSurface();
        if (backbuffer != nullptr) {
            SkCanvas* pCanvas = backbuffer->getCanvas();
            if ((pCanvas != nullptr) && (m_persistentSurface != nullptr)) {
                SkPaint paint;
                paint.setBlendMode(SkBlendMode::kSrc);
                // Use SkSurface::draw rather than makeImageSnapshot + drawImage:
                // the latter creates a copy-on-write SkImage, and drawing to the persistent surface in the next frame triggers a full internal copy
                // (in per-frame full redraw scenarios, that copy costs about the same as "submitting one full frame")
                m_persistentSurface->draw(pCanvas, 0, 0, SkSamplingOptions(SkFilterMode::kNearest), &paint);
            }
        }
    }

    ::EndPaint(hWnd, &ps);

    // Asynchronous submission (kNo): SwapBuffers itself synchronizes with the display; no need to wait for the CPU to finish drawing every frame
    if (auto dContext = this->directContext()) {
        dContext->flushAndSubmit(GrSyncCpu::kNo);
    }

    swapBuffers();
    return true;
}

bool SkGLWindowContext_Windows::IsBackBufferValid() const
{
    // Only submit directly when the persistent surface holds a complete client-area image and content has not been invalidated by size changes
    if (m_bNeedFullRedraw || (m_persistentSurface == nullptr)) {
        return false;
    }
    if ((fWidth <= 0) || (fHeight <= 0)) {
        return false;
    }
    // The persistent surface size must match the client area:
    // if MakeCurrent fails during resize it returns early, at which point fWidth/fHeight may lag behind the client-area size,
    // and submitting directly would copy a small surface onto a larger window, causing rendering garbage
    RECT rcClient = { 0, 0, 0, 0 };
    ::GetClientRect(m_hWnd, &rcClient);
    if (((rcClient.right - rcClient.left) != fWidth) || ((rcClient.bottom - rcClient.top) != fHeight)) {
        return false;
    }
    return (m_persistentSurface->width() == fWidth) && (m_persistentSurface->height() == fHeight);
}

} // namespace ui

#endif //DUI_BUILD_FOR_WIN && !_M_ARM64
