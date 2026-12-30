#include "dui/RenderSkia/SkRasterWindowContext_SDL.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/PerformanceUtil.h"
#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS
#include "dui/Utils/LogUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#endif

#ifdef DUI_BUILD_FOR_SDL

#include <SDL3/SDL.h>

/** Macro for fast-path diagnostic logging: produces no code when DUI_SDL_SWAP_BUFFER_DIAGNOSTICS is not defined
*/
#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS
#define SDL_SWAP_STATS_LOG(nReasonCode, pSdlSurface) LogSwapBufferDiagnostics(nReasonCode, pSdlSurface)
#else
#define SDL_SWAP_STATS_LOG(nReasonCode, pSdlSurface) ((void)0)
#endif

namespace ui {

#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS

/** Convert a string returned by SDL to std::string (strings returned by SDL are all UTF-8 encoded)
*/
static std::string SdlTextTostd::string(const char* sdlText)
{
    if (sdlText == nullptr) {
        return std::string();
    }
    return StringConvert::WStringToT(StringConvert::UTF8ToWString(std::string(sdlText)));
}

/** Convert window flags to a readable string (for diagnostics, to confirm whether the window was created as an OpenGL/Vulkan/Metal window)
*/
static std::string SdlWindowFlagsTostd::string(SDL_WindowFlags nFlags)
{
    std::string sFlags;
    if ((nFlags & SDL_WINDOW_OPENGL) != 0) {
        sFlags += "OPENGL ";
    }
    if ((nFlags & SDL_WINDOW_VULKAN) != 0) {
        sFlags += "VULKAN ";
    }
    if ((nFlags & SDL_WINDOW_METAL) != 0) {
        sFlags += "METAL ";
    }
    if ((nFlags & SDL_WINDOW_HIGH_PIXEL_DENSITY) != 0) {
        sFlags += "HIGH_DPI ";
    }
    if ((nFlags & SDL_WINDOW_BORDERLESS) != 0) {
        sFlags += "BORDERLESS ";
    }
    if ((nFlags & SDL_WINDOW_HIDDEN) != 0) {
        sFlags += "HIDDEN ";
    }
    if (sFlags.empty()) {
        sFlags = "<none>";
    }
    return sFlags;
}

#endif //DUI_SDL_SWAP_BUFFER_DIAGNOSTICS

SkRasterWindowContext_SDL::SkRasterWindowContext_SDL(SDL_Window* sdlWindow, std::unique_ptr<const skwindow::DisplayParams> params):
    skwindow::internal::RasterWindowContext(std::move(params)),
    m_sdlWindow(sdlWindow),
    m_sdlTextrue(nullptr),
    m_pSDLWindowSurface(nullptr),
    m_bDirectSurface(false),
    m_nDirectSurfacePitch(0),
    m_pDirectSurfacePixels(nullptr),
    m_bBackBufferValid(false)
{
    fWidth = 0;
    fHeight = 0;
}

SkRasterWindowContext_SDL::~SkRasterWindowContext_SDL()
{
    Clear();
}

void SkRasterWindowContext_SDL::Clear()
{
    //Buffer contents are invalid and cannot be submitted directly to the window
    m_bBackBufferValid = false;
    m_bDirectSurface = false;
    m_pSDLWindowSurface = nullptr;
    m_nDirectSurfacePitch = 0;
    m_pDirectSurfacePixels = nullptr;
    if (m_sdlTextrue != nullptr) {
        SDL_DestroyTexture(m_sdlTextrue);
        m_sdlTextrue = nullptr;
    }
    m_fBackbufferSurface.reset();
    m_fSurfaceMemory.reset();
}

void SkRasterWindowContext_SDL::setDisplayParams(std::unique_ptr<const skwindow::DisplayParams> params)
{
    int32_t nWidth = width();
    int32_t nHeight = height();
    fDisplayParams = std::move(params);
    Clear();
    //Clear has already released the buffer; sizes must be reset, otherwise resize returns early due to "size unchanged" and the buffer is never rebuilt
    fWidth = 0;
    fHeight = 0;
    if ((nWidth > 0) && (nHeight > 0)) {
        this->resize(nWidth, nHeight);
    }   
}

void SkRasterWindowContext_SDL::resize(int nWidth, int nHeight)
{
    if (nWidth < 0) {
        nWidth = 0;
    }
    if (nHeight < 0) {
        nHeight = 0;
    }
    if ((fWidth == nWidth) && (fHeight == nHeight)) {
        if ((fWidth > 0) && (fHeight > 0)) {
            ASSERT(m_fSurfaceMemory.get() != nullptr);
            ASSERT(m_fBackbufferSurface != nullptr);
        }
        return;
    }
    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    ASSERT(pDisplayParams != nullptr);
    if (pDisplayParams == nullptr) {
        return;
    }

    fWidth = nWidth;
    fHeight = nHeight;

    //Buffer rebuilt; contents invalid
    m_bBackBufferValid = false;

    Clear();
    if ((nWidth == 0) || (nHeight == 0)) {
        return;
    }

    //Note: nWidth * nHeight * sizeof(uint32_t) may overflow int32 (e.g., 32768*32768*4 > INT32_MAX); cast to size_t first
    m_fSurfaceMemory.reset((size_t)nWidth * nHeight * sizeof(uint32_t));
    void* pixels = m_fSurfaceMemory.get();
    ASSERT(pixels != nullptr);
    if (pixels == nullptr) {
        m_fSurfaceMemory.reset();
        fWidth = 0;
        fHeight = 0;
        return;
    }

    SkImageInfo info = SkImageInfo::Make(nWidth, nHeight, pDisplayParams->colorType(), SkAlphaType::kPremul_SkAlphaType, pDisplayParams->colorSpace());
    m_fBackbufferSurface = SkSurfaces::WrapPixels(info, pixels, (size_t)sizeof(uint32_t) * nWidth);
    if (m_fBackbufferSurface == nullptr) {
        m_fSurfaceMemory.reset();
        fWidth = 0;
        fHeight = 0;
        return;
    }
}

sk_sp<SkSurface> SkRasterWindowContext_SDL::getBackbufferSurface()
{
    return m_fBackbufferSurface;
}

void SkRasterWindowContext_SDL::onSwapBuffers()
{
}

bool SkRasterWindowContext_SDL::PaintAndSwapBuffers(IRender* pRender, IRenderPaint* pRenderPaint)
{
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }
    ASSERT(m_fBackbufferSurface != nullptr);
    if (m_fBackbufferSurface == nullptr) {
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

    //Window transparency
    uint8_t nLayeredWindowAlpha = pRenderPaint->GetLayeredWindowAlpha();

    //Prepare the back buffer: wrap the SDL window surface pixels directly where possible (avoiding memcpy of drawing results to the window surface)
    //Note: must execute before checking "resent back buffer only", because the SDL window surface may become invalid on window expose,
    //occlusion recovery, restore from minimize, etc.; in these cases the back buffer must be invalidated and fully redrawn
    EnsureBackbufferSurface(nLayeredWindowAlpha);
    ASSERT(m_fBackbufferSurface != nullptr);
    if (m_fBackbufferSurface == nullptr) {
        return false;
    }

    //Resent only the back buffer (window expose, occlusion recovery, restore from minimize, etc.):
    //The back buffer contents are still valid; submit them directly to the window and skip redrawing the entire control tree
    if (pRenderPaint->IsPresentOnly() && m_bBackBufferValid) {
        UiRect rcClient;
        GetClientRect(rcClient);
        if (!rcClient.IsEmpty() && (rcClient.Width() == width()) && (rcClient.Height() == height())) {
            std::vector<UiRect> rcPresentList;
            rcPresentList.push_back(rcClient);
            if (SwapPaintBuffers(rcPresentList, nLayeredWindowAlpha)) {
                //Mark as a valid region to avoid repeated expose events from the system
                ValidateRect(rcPresentList);
                return true;
            }
        }
        //Back buffer unavailable: fall back to the normal drawing flow
    }

    //Get the list of regions to draw (may be multiple disjoint dirty rects)
    std::vector<UiRect> rcPaintList;
    bool bUpdateRect = pRenderPaint->GetUpdateRects(rcPaintList); //Returns true if partial drawing is supported, drawing only updated regions to improve efficiency
    UiRect rcClient;
    GetClientRect(rcClient);
    UiRect rcPaint; //Bounding union of all dirty rects
    if (bUpdateRect) {
        //Ensure region validity
        std::vector<UiRect> rcValidList;
        for (UiRect& rcItem : rcPaintList) {
            rcItem.Intersect(rcClient);
            if (!rcItem.IsEmpty()) {
                rcValidList.push_back(rcItem);
                rcPaint.Union(rcItem);
            }
        }
        rcPaintList.swap(rcValidList);
    }
    if (rcPaint.IsEmpty()) {
        //Partial drawing not supported; the entire window client area must be redrawn each time
        rcPaintList.clear();
        rcPaintList.push_back(rcClient);
        rcPaint = rcClient;
    }
    if (rcPaint.IsEmpty()) {
        //Nothing to draw
        return false;
    }

    //When the back buffer contents are invalid (just created, resized, or rebuilt), the whole window must be fully drawn once:
    //content outside the current dirty region is undefined (possibly stale images from other windows),
    //so doing only partial drawing and presenting would display stale content on the window
    if (!m_bBackBufferValid && !rcClient.IsEmpty()) {
        rcPaintList.clear();
        rcPaintList.push_back(rcClient);
        rcPaint = rcClient;
    }

    //Whether this is a full draw
    const bool bFullPaint = (rcPaint.Width() == width()) && (rcPaint.Height() == height());
    if (bFullPaint) {
        //For a full draw, use a single rect and take the fast path
        rcPaintList.clear();
        rcPaintList.push_back(rcClient);
    }

    //Set the dirty region list for this draw and the canvas clip region (union of multiple dirty rects; outside the dirty region is not re-rasterized)
    int32_t nClipState = pRender->BeginPaintRects(rcPaintList);

    //Execute drawing (using the union bounds as the draw range; controls use the dirty region list for precise culling)
    bool bRet = pRenderPaint->DoPaint(rcPaint);

    //Restore clip state
    pRender->EndPaintRects(nClipState);

    bool bSwapped = false;
    if (bRet) {
        //Update to the window after drawing completes
        bSwapped = SwapPaintBuffers(rcPaintList, nLayeredWindowAlpha);
        //After a successful full draw, the back buffer holds the complete client area image; partial draws do not damage other regions
        if (bSwapped && bFullPaint) {
            m_bBackBufferValid = true;
        }
    }

    //After drawing and presenting succeeds, mark the drawn regions as valid:
    //Do not mark as valid if presenting fails, otherwise the region will not be redrawn and the UI will show stale content
    if (bSwapped && bUpdateRect) {
        ValidateRect(rcPaintList);
    }
    return bRet && bSwapped;
}

#ifdef DUI_SDL_SWAP_BUFFER_DIAGNOSTICS
void SkRasterWindowContext_SDL::LogSwapBufferDiagnostics(int32_t nReasonCode, const SDL_Surface* pSdlSurface)
{
    if ((nReasonCode < 1) || (nReasonCode > 31)) {
        return;
    }
    const int32_t nReasonFlag = (int32_t)(1u << (nReasonCode - 1));
    if ((m_nLoggedDiagnosticFlags & nReasonFlag) != 0) {
        //Log each reason only once to avoid flooding logs every frame
        return;
    }
    m_nLoggedDiagnosticFlags |= nReasonFlag;

    std::string sReason;
    switch (nReasonCode) {
    case 1:  sReason = "Window transparency is not 255; per-pixel alpha processing is required"; break;
    case 2:  sReason = "SDL_GetWindowSurface returned null"; break;
    case 3:  sReason = "SDL window surface size or pixel buffer is invalid"; break;
    case 4:  sReason = "SDL window surface pitch does not meet requirements"; break;
    case 5:  sReason = "Unknown Skia color byte order"; break;
    case 6:  sReason = "Unknown SDL window surface color byte order"; break;
    case 7:  sReason = "Skia and SDL color byte orders do not match"; break;
    case 8:  sReason = "Window has no associated SDL_Renderer"; break;
    case 9:  sReason = "In direct-draw mode, the SDL window surface is invalid or was rebuilt"; break;
    case 10: sReason = "Fast-path present succeeded (memory buffer copied to window surface)"; break;
    case 11: sReason = "Direct-draw path present succeeded (Skia drew directly to window surface)"; break;
    case 12: sReason = "Failed to create SDL texture (slow path unavailable)"; break;
    case 13: sReason = "SDL_UpdateWindowSurface present failed"; break;
    default: sReason = "Unknown reason"; break;
    }

    int32_t nWindowWidth = 0;
    int32_t nWindowHeight = 0;
    int32_t nPixelWidth = 0;
    int32_t nPixelHeight = 0;
    SDL_WindowFlags nWindowFlags = 0;
    if (m_sdlWindow != nullptr) {
        SDL_GetWindowSize(m_sdlWindow, &nWindowWidth, &nWindowHeight);
        SDL_GetWindowSizeInPixels(m_sdlWindow, &nPixelWidth, &nPixelHeight);
        nWindowFlags = SDL_GetWindowFlags(m_sdlWindow);
    }

    std::string sRendererName = "<none>";
    SDL_Renderer* sdlRenderer = (m_sdlWindow != nullptr) ? SDL_GetRenderer(m_sdlWindow) : nullptr;
    if (sdlRenderer != nullptr) {
        sRendererName = SdlTextTostd::string(SDL_GetRendererName(sdlRenderer));
        if (sRendererName.empty()) {
            sRendererName = "<unknown>";
        }
    }

    if ((pSdlSurface == nullptr) && (m_sdlWindow != nullptr)) {
        pSdlSurface = SDL_GetWindowSurface(m_sdlWindow);
    }
    std::string sSurface;
    if (pSdlSurface == nullptr) {
        sSurface = "<empty>";
    }
    else {
        sSurface = StringUtil::Printf("w=%d, h=%d, pitch=%d, format=%s, pixels=%s",
                                      pSdlSurface->w, pSdlSurface->h, pSdlSurface->pitch,
                                      SdlTextTostd::string(SDL_GetPixelFormatName(pSdlSurface->format)).c_str(),
                                      (pSdlSurface->pixels != nullptr) ? "valid" : "empty");
    }

    const int32_t nSdlVersion = SDL_GetVersion();
    std::string sLog = StringUtil::Printf(
        "[SwapPaintBuffers diagnostics] Reason (%d): %s\n"
        "    Draw buffer size: %dx%d, direct-draw mode: %s, direct-draw pitch: %d\n"
        "    Window size: logical %dx%d, pixels %dx%d, window flags: 0x%llX(%s)\n"
        "    SDL_Renderer: %s, video driver: %s, SDL version: %d.%d.%d, window surface acceleration: %s\n"
        "    SDL window surface: %s\n"
        "    SDL error: %s",
        nReasonCode, sReason.c_str(),
        width(), height(), m_bDirectSurface ? "true" : "false", m_nDirectSurfacePitch,
        nWindowWidth, nWindowHeight, nPixelWidth, nPixelHeight,
        (unsigned long long)nWindowFlags, SdlWindowFlagsTostd::string(nWindowFlags).c_str(),
        sRendererName.c_str(), SdlTextTostd::string(SDL_GetCurrentVideoDriver()).c_str(),
        SDL_VERSIONNUM_MAJOR(nSdlVersion), SDL_VERSIONNUM_MINOR(nSdlVersion), SDL_VERSIONNUM_MICRO(nSdlVersion),
        SdlTextTostd::string(SDL_GetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION)).c_str(),
        sSurface.c_str(),
        SdlTextTostd::string(SDL_GetError()).c_str());

    LogUtil::OutputLine(sLog);
}
#endif //DUI_SDL_SWAP_BUFFER_DIAGNOSTICS

bool SkRasterWindowContext_SDL::SwapPaintBuffers(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha)
{
    PerformanceUtil statPerformance("PaintWindow 9, SkRasterWindowContext_SDL::SwapPaintBuffers");
    ASSERT(!rcPaintList.empty());
    if (rcPaintList.empty()) {
        return false;
    }
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }

    if (m_bDirectSurface) {
        //Direct-draw mode: drawing data has already been written directly into the SDL window surface pixel buffer; only present to the window device
        return SwapPaintBuffersDirect(rcPaintList, nLayeredWindowAlpha);
    }

    ASSERT(m_fSurfaceMemory.get() != nullptr);
    if (m_fSurfaceMemory.get() == nullptr) {
        return false;
    }
    ASSERT(m_fBackbufferSurface.get() != nullptr);
    if (m_fBackbufferSurface.get() == nullptr) {
        return false;
    }

    if (SwapPaintBuffersFast(rcPaintList, nLayeredWindowAlpha)) {
        //Update drawing data directly to the window device via the window Surface (no GPU, faster)
        return true;
    }

    SDL_Renderer* sdlRenderer = SDL_GetRenderer(m_sdlWindow);
    ASSERT(sdlRenderer != nullptr);
    if (sdlRenderer == nullptr) {
        SDL_SWAP_STATS_LOG(8, nullptr);
        return false;
    }

    //Texture size must match the back buffer; otherwise recreate the texture (texture contents are undefined when created by SDL)
    if (m_sdlTextrue != nullptr) {
        float fTextureWidth = 0;
        float fTextureHeight = 0;
        if (SDL_GetTextureSize(m_sdlTextrue, &fTextureWidth, &fTextureHeight)) {
            if ((fTextureWidth != (float)width()) || (fTextureHeight != (float)height())) {
                SDL_DestroyTexture(m_sdlTextrue);
                m_sdlTextrue = nullptr;
            }
        }
    }
    bool bTextureCreated = false;
    if (m_sdlTextrue == nullptr) {
        // Render to window (IRender -> draw to SDL Render -> update to SDL window)
#ifdef DUI_BUILD_FOR_WIN
        SDL_PixelFormat format = SDL_PIXELFORMAT_BGRA32;
#else
        SDL_PixelFormat format = SDL_PIXELFORMAT_RGBA32;
#endif
        m_sdlTextrue = SDL_CreateTexture(sdlRenderer, format, SDL_TextureAccess::SDL_TEXTUREACCESS_STREAMING, width(), height());
        ASSERT(m_sdlTextrue != nullptr);
        //Newly created texture contents are undefined (may contain stale images from other windows); full contents must be uploaded once
        bTextureCreated = (m_sdlTextrue != nullptr);
    }
    
    if (m_sdlTextrue == nullptr) {
        SDL_SWAP_STATS_LOG(12, nullptr);
        return false;
    }

    //Copy UI data to texture
    bool bDrawOk = false;
    if (!((rcPaintList.size() == 1) && (rcPaintList[0].Width() == width()) && (rcPaintList[0].Height() == height()))) {
        //Partial draw: draw only updated regions (update rect by rect)
        bDrawOk = true;
        for (const UiRect& rcPaint : rcPaintList) {
            if (rcPaint.IsEmpty()) {
                continue;
            }
            SDL_Rect rect;
            rect.x = rcPaint.left;
            rect.y = rcPaint.top;
            rect.w = rcPaint.Width();
            rect.h = rcPaint.Height();
            SkIRect bounds = SkIRect::MakeLTRB(rcPaint.left, rcPaint.top, rcPaint.right, rcPaint.bottom);
            sk_sp<SkImage> snapshotImage = m_fBackbufferSurface->makeImageSnapshot(bounds);
            bool bRectOk = false;
            if (snapshotImage != nullptr) {
                SkPixmap pixmap;
                if (snapshotImage->peekPixels(&pixmap) && (pixmap.addr() != nullptr) && (pixmap.width() == rcPaint.Width()) && (pixmap.height() == rcPaint.Height())) {
                    SDL_UpdateTexture(m_sdlTextrue, &rect, pixmap.addr(), (int)pixmap.rowBytes());
                    bRectOk = true;
                }
            }
            bDrawOk = bDrawOk && bRectOk;
        }
        ASSERT(bDrawOk);
    }
    if (!bDrawOk || bTextureCreated) {
        //Full draw (must also upload fully for a new texture, otherwise unuploaded regions show stale content)
        SDL_UpdateTexture(m_sdlTextrue, nullptr, m_fSurfaceMemory.get(), m_fBackbufferSurface->width() * sizeof(uint32_t));
    }

    //Clear the render target: transparent windows must be cleared to transparent, otherwise transparent areas remain opaque black
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 0);
    SDL_RenderClear(sdlRenderer);

    //Set texture transparency (must be set every time: when window transparency returns to 255, the previously set transparency must be cleared
    //otherwise the window stays translucent in environments where the window surface cannot be used)
    SDL_SetTextureAlphaMod(m_sdlTextrue, nLayeredWindowAlpha);
    if (nLayeredWindowAlpha == 255) {
        //The texture is premultiplied-alpha data output by Skia and covers the whole window: copy directly to preserve per-pixel alpha
        //(blend mode would treat premultiplied alpha as straight alpha and multiply again, darkening shadows)
        SDL_SetTextureBlendMode(m_sdlTextrue, SDL_BLENDMODE_NONE);
    }
    else {
        //When overall window transparency is not 255, blending is required for alphaMod to take effect
        SDL_SetTextureBlendMode(m_sdlTextrue, SDL_BLENDMODE_BLEND);
    }

    //Draw texture
    SDL_RenderTexture(sdlRenderer, m_sdlTextrue, nullptr, nullptr);

    //Present drawing data (this is the slowest step: very fast on Windows and negligible, but each call takes about 9 ms on Linux X11 in a virtual machine)
    SDL_RenderPresent(sdlRenderer);
    return true;
}

bool SkRasterWindowContext_SDL::SwapPaintBuffersFast(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha)
{
    ASSERT(!rcPaintList.empty());
    if (rcPaintList.empty()) {
        return false;
    }
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }
    ASSERT(m_fSurfaceMemory.get() != nullptr);
    if (m_fSurfaceMemory.get() == nullptr) {
        return false;
    }
    ASSERT(m_fBackbufferSurface.get() != nullptr);
    if (m_fBackbufferSurface.get() == nullptr) {
        return false;
    }

    SDL_Surface* sdlSurface = SDL_GetWindowSurface(m_sdlWindow);
    if (sdlSurface == nullptr) {
        SDL_SWAP_STATS_LOG(2, nullptr);
        return false;
    }

    if ((sdlSurface->pixels == nullptr) || (sdlSurface->w != width()) || (sdlSurface->h != height())) {
        //Size mismatch
        SDL_SWAP_STATS_LOG(3, sdlSurface);
        return false;
    }
    if (sdlSurface->pitch != width() * (int32_t)sizeof(uint32_t)) {
        //Pitch mismatch (this path requires exact row alignment; pitch must strictly equal width*4)
        SDL_SWAP_STATS_LOG(4, sdlSurface);
        return false;
    }
    
    SkColorType backSurfaceColorType = m_fBackbufferSurface->imageInfo().colorInfo().colorType();
    int32_t backR = -1;
    int32_t backG = -1;
    int32_t backB = -1;
    int32_t backA = -1;
    if (!GetSkiaColorByteOrder(backSurfaceColorType, backR, backG, backB, backA)) {
        SDL_SWAP_STATS_LOG(5, sdlSurface);
        return false;
    }

    SDL_PixelFormat sdlFormat = sdlSurface->format;
    int32_t sdlR = -1;
    int32_t sdlG = -1;
    int32_t sdlB = -1;
    int32_t sdlA = -1;
    if (!GetSDLColorByteOrder(sdlFormat, sdlR, sdlG, sdlB, sdlA)) {
        SDL_SWAP_STATS_LOG(6, sdlSurface);
        return false;
    }

    //Performance statistics
    PerformanceUtil statPerformance("PaintWindow 9, SkRasterWindowContext_SDL::SwapPaintBuffersFast");

    bool bDrawOk = false;
    const bool bFullPaint = (rcPaintList.size() == 1) && (rcPaintList[0].Width() == width()) && (rcPaintList[0].Height() == height());
    if (!bFullPaint) {
        //Partial draw: draw only updated regions (copy rect by rect)
        std::vector<SDL_Rect> sdlRects;
        sdlRects.reserve(rcPaintList.size());
        for (const UiRect& rcPaint : rcPaintList) {
            if (rcPaint.IsEmpty()) {
                continue;
            }
            SDL_Rect rect;
            rect.x = rcPaint.left;
            rect.y = rcPaint.top;
            rect.w = rcPaint.Width();
            rect.h = rcPaint.Height();
            sdlRects.push_back(rect);

            //Copy data row by row (1 row per copy)
            const int32_t nMaxRow = rcPaint.top + rcPaint.Height();
            const int32_t nWidth = rcPaint.Width();
            for (int32_t nRow = rcPaint.top; nRow < nMaxRow; ++nRow) {
                //Note: nRow * sdlSurface->w is int * int; converting to size_t after overflow is wrong; cast to size_t first
                const size_t nRowOffset = (size_t)nRow * sdlSurface->w;
                ::memcpy((uint32_t*)sdlSurface->pixels + nRowOffset + rcPaint.left,
                         (uint32_t*)m_fSurfaceMemory.get() + nRowOffset + rcPaint.left,
                         (size_t)nWidth * sizeof(uint32_t));
            }

            //Handle color order
            UpdateColorByteOrder(sdlSurface->pixels, sdlSurface->w, rcPaint, backR, backG, backB, backA, sdlR, sdlG, sdlB, sdlA);
            UpdateColorAlpha(sdlSurface->pixels, sdlSurface->w, rcPaint, nLayeredWindowAlpha, sdlR, sdlG, sdlB, sdlA);
        }
        if (!sdlRects.empty()) {
            SDL_UpdateWindowSurfaceRects(m_sdlWindow, sdlRects.data(), (int)sdlRects.size());
            bDrawOk = true;
            ASSERT(bDrawOk);
        }
    }
    if (!bDrawOk) {
        //Full draw
        ::memcpy(sdlSurface->pixels, m_fSurfaceMemory.get(), sdlSurface->h * sdlSurface->pitch);
        UiRect rcClient;
        GetClientRect(rcClient);
        UpdateColorByteOrder(sdlSurface->pixels, sdlSurface->w, rcClient, backR, backG, backB, backA, sdlR, sdlG, sdlB, sdlA);
        UpdateColorAlpha(sdlSurface->pixels, sdlSurface->w, rcClient, nLayeredWindowAlpha, sdlR, sdlG, sdlB, sdlA);
        SDL_UpdateWindowSurface(m_sdlWindow);
    }
    SDL_SWAP_STATS_LOG(10, sdlSurface);
    return true;
}

void SkRasterWindowContext_SDL::EnsureBackbufferSurface(uint8_t nLayeredWindowAlpha)
{
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return;
    }
    if (nLayeredWindowAlpha != 255) {
        //When window transparency is not 255, per-pixel alpha processing is required; direct drawing is not allowed
        SDL_SWAP_STATS_LOG(1, nullptr);
        SwitchToMemoryBackbuffer();
        return;
    }
    SDL_Surface* sdlSurface = SDL_GetWindowSurface(m_sdlWindow);
    if (m_bDirectSurface && (sdlSurface != nullptr) && (sdlSurface == m_pSDLWindowSurface) &&
        (sdlSurface->w == width()) && (sdlSurface->h == height()) &&
        (sdlSurface->pitch == m_nDirectSurfacePitch) && (sdlSurface->pixels == m_pDirectSurfacePixels) &&
        (sdlSurface->pixels != nullptr)) {
        //Already in direct-draw mode and the SDL window surface size, pitch, and pixel buffer are unchanged; can reuse directly
        return;
    }
    if (!CanUseDirectSurface(sdlSurface, nLayeredWindowAlpha)) {
        //SDL window surface unavailable or color format incompatible: fall back to the memory-buffer double-buffering path
        SwitchToMemoryBackbuffer();
        return;
    }
    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    ASSERT(pDisplayParams != nullptr);
    if (pDisplayParams == nullptr) {
        SwitchToMemoryBackbuffer();
        return;
    }
    //Skia surface directly wraps the SDL window surface pixels: drawing results are written directly to the window surface without memcpy
    SkImageInfo info = SkImageInfo::Make(width(), height(), pDisplayParams->colorType(),
                                         SkAlphaType::kPremul_SkAlphaType, pDisplayParams->colorSpace());
    sk_sp<SkSurface> surface = SkSurfaces::WrapPixels(info, sdlSurface->pixels, (size_t)sdlSurface->pitch);
    ASSERT(surface != nullptr);
    if (surface == nullptr) {
        SwitchToMemoryBackbuffer();
        return;
    }
    m_fBackbufferSurface = std::move(surface);
    m_pSDLWindowSurface = sdlSurface;
    m_nDirectSurfacePitch = sdlSurface->pitch;
    m_pDirectSurfacePixels = sdlSurface->pixels;
    m_bDirectSurface = true;
    //SDL window surface pixel contents are unknown (newly created or rebuilt); back buffer must be fully drawn once
    m_bBackBufferValid = false;
}

bool SkRasterWindowContext_SDL::CanUseDirectSurface(SDL_Surface* sdlSurface, uint8_t nLayeredWindowAlpha)
{
    if ((sdlSurface == nullptr) || (sdlSurface->pixels == nullptr)) {
        SDL_SWAP_STATS_LOG(2, sdlSurface);
        return false;
    }
    if (nLayeredWindowAlpha != 255) {
        //When window transparency is not 255, per-pixel alpha processing is required; direct drawing is not allowed
        SDL_SWAP_STATS_LOG(1, sdlSurface);
        return false;
    }
    if ((sdlSurface->w != width()) || (sdlSurface->h != height())) {
        //Window surface size differs from the drawing surface (e.g., SDL has not yet rebuilt the surface after a window resize)
        SDL_SWAP_STATS_LOG(3, sdlSurface);
        return false;
    }
    if (sdlSurface->pitch < (width() * (int32_t)sizeof(uint32_t))) {
        SDL_SWAP_STATS_LOG(4, sdlSurface);
        return false;
    }
    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    ASSERT(pDisplayParams != nullptr);
    if (pDisplayParams == nullptr) {
        return false;
    }

    int32_t backR = -1;
    int32_t backG = -1;
    int32_t backB = -1;
    int32_t backA = -1;
    if (!GetSkiaColorByteOrder(pDisplayParams->colorType(), backR, backG, backB, backA)) {
        SDL_SWAP_STATS_LOG(5, sdlSurface);
        return false;
    }

    int32_t sdlR = -1;
    int32_t sdlG = -1;
    int32_t sdlB = -1;
    int32_t sdlA = -1;
    if (!GetSDLColorByteOrder(sdlSurface->format, sdlR, sdlG, sdlB, sdlA)) {
        SDL_SWAP_STATS_LOG(6, sdlSurface);
        return false;
    }

    //Direct drawing is allowed only when color byte orders match exactly (otherwise color byte order conversion is needed)
    const bool bSameColorOrder = (sdlR == backR) && (sdlG == backG) && (sdlB == backB) && (sdlA == backA);
    if (!bSameColorOrder) {
        SDL_SWAP_STATS_LOG(7, sdlSurface);
    }
    return bSameColorOrder;
}

void SkRasterWindowContext_SDL::SwitchToMemoryBackbuffer()
{
    if (!m_bDirectSurface) {
        return;
    }
    m_bDirectSurface = false;
    m_pSDLWindowSurface = nullptr;
    m_nDirectSurfacePitch = 0;
    m_pDirectSurfacePixels = nullptr;
    //In direct-draw mode, window surface contents differ from the memory buffer; a full redraw is needed
    m_bBackBufferValid = false;

    const skwindow::DisplayParams* pDisplayParams = getDisplayParams();
    ASSERT(pDisplayParams != nullptr);
    if ((pDisplayParams == nullptr) || (m_fSurfaceMemory.get() == nullptr) || (width() <= 0) || (height() <= 0)) {
        m_fBackbufferSurface.reset();
        return;
    }
    SkImageInfo info = SkImageInfo::Make(width(), height(), pDisplayParams->colorType(),
                                         SkAlphaType::kPremul_SkAlphaType, pDisplayParams->colorSpace());
    m_fBackbufferSurface = SkSurfaces::WrapPixels(info, m_fSurfaceMemory.get(), (size_t)sizeof(uint32_t) * width());
}

bool SkRasterWindowContext_SDL::SwapPaintBuffersDirect(const std::vector<UiRect>& rcPaintList, uint8_t nLayeredWindowAlpha)
{
    PerformanceUtil statPerformance("PaintWindow 9, SkRasterWindowContext_SDL::SwapPaintBuffersDirect");
    ASSERT(!rcPaintList.empty());
    if (rcPaintList.empty()) {
        return false;
    }
    ASSERT(m_sdlWindow != nullptr);
    if (m_sdlWindow == nullptr) {
        return false;
    }
    ASSERT(m_pSDLWindowSurface != nullptr);
    if (m_pSDLWindowSurface == nullptr) {
        return false;
    }
    ASSERT(nLayeredWindowAlpha == 255);
    if (nLayeredWindowAlpha != 255) {
        return false;
    }
    //Confirm the SDL window surface is still valid (SDL recreates the surface after a window resize)
    SDL_Surface* sdlSurface = SDL_GetWindowSurface(m_sdlWindow);
    if ((sdlSurface == nullptr) || (sdlSurface != m_pSDLWindowSurface)) {
        m_bBackBufferValid = false;
        SDL_SWAP_STATS_LOG(9, sdlSurface);
        return false;
    }

    //Note: this function only presents and does not re-validate color byte order; correctness is guaranteed by the direct-draw entry conditions:
    //1. Before entering direct-draw mode, EnsureBackbufferSurface()->CanUseDirectSurface() validates item by item
    //   the color type of the Skia back buffer and the pixel format of the SDL window surface; direct drawing is used only when color byte orders match exactly;
    //2. The Skia back buffer always uses getDisplayParams()->colorType() (the platform's default N32 color type),
    //   the same color type used by CanUseDirectSurface(); setDisplayParams() exits direct-draw mode first;
    //3. The SDL window surface pixel format is fixed after window creation; the pointer changes when the surface is rebuilt, and the check below exits direct-draw mode,
    //   so the next draw re-runs the entry-condition checks.

    //In direct-draw mode, drawing data is already in the SDL window surface pixel buffer; present directly to the window device
    const bool bFullPaint = (rcPaintList.size() == 1) && (rcPaintList[0].Width() == width()) && (rcPaintList[0].Height() == height());
    if (bFullPaint) {
        const bool bOk = SDL_UpdateWindowSurface(m_sdlWindow);
        SDL_SWAP_STATS_LOG(bOk ? 11 : 13, sdlSurface);
        return bOk;
    }

    std::vector<SDL_Rect> sdlRects;
    sdlRects.reserve(rcPaintList.size());
    for (const UiRect& rcPaint : rcPaintList) {
        if (rcPaint.IsEmpty()) {
            continue;
        }
        SDL_Rect rect;
        rect.x = rcPaint.left;
        rect.y = rcPaint.top;
        rect.w = rcPaint.Width();
        rect.h = rcPaint.Height();
        sdlRects.push_back(rect);
    }
    if (sdlRects.empty()) {
        return true;
    }
    const bool bOk = SDL_UpdateWindowSurfaceRects(m_sdlWindow, sdlRects.data(), (int)sdlRects.size());
    SDL_SWAP_STATS_LOG(bOk ? 11 : 13, sdlSurface);
    return bOk;
}

bool SkRasterWindowContext_SDL::GetSkiaColorByteOrder(SkColorType backSurfaceColorType, int32_t& backR, int32_t& backG, int32_t& backB, int32_t& backA) const
{
    if (backSurfaceColorType == kBGRA_8888_SkColorType) {
        backB = 0;
        backG = 1;
        backR = 2;
        backA = 3;
        return true;
    }
    else if (backSurfaceColorType == kRGBA_8888_SkColorType) {
        backR = 0;
        backG = 1;
        backB = 2;
        backA = 3;
        return true;
    }
    return false;
}

bool SkRasterWindowContext_SDL::GetSDLColorByteOrder(int32_t sdlFormat, int32_t& sdlR, int32_t& sdlG, int32_t& sdlB, int32_t& sdlA) const
{
    int bpp = 0;
    Uint32 sdlRmask = 0;
    Uint32 sdlGmask = 0;
    Uint32 sdlBmask = 0;
    Uint32 sdlAmask = 0;
    SDL_GetMasksForPixelFormat((SDL_PixelFormat)sdlFormat, &bpp, &sdlRmask, &sdlGmask, &sdlBmask, &sdlAmask);
    if (bpp != 32) {
        return false;
    }
    sdlR = GetColorByteOrder(sdlRmask);
    sdlG = GetColorByteOrder(sdlGmask);
    sdlB = GetColorByteOrder(sdlBmask);
    if (sdlAmask != 0) {
        sdlA = GetColorByteOrder(sdlAmask);
    }
    else {
        sdlA = 3;
        if ((sdlR == 3) || (sdlG == 3) || (sdlB == 3)) {
            return false;
        }
    }
    return (sdlR >= 0) && (sdlG >= 0) && (sdlB >= 0) && (sdlA >= 0);
}

int32_t SkRasterWindowContext_SDL::GetColorByteOrder(uint32_t mask) const
{
    //Endian Order: LE
    int32_t colorOrder = -1;
    if (mask == 0x000000FF) {
        colorOrder = 0;
    }
    else if (mask == 0x0000FF00) {
        colorOrder = 1;
    }
    else if (mask == 0x00FF0000) {
        colorOrder = 2;
    }
    else if (mask == 0xFF000000) {
        colorOrder = 3;
    }
    return colorOrder;
}

void SkRasterWindowContext_SDL::UpdateColorByteOrder(void* surfacePixels, int32_t nSurfaceWidth, const UiRect& rcPaint,
                                                     int32_t backR, int32_t backG, int32_t backB, int32_t backA,
                                                     int32_t sdlR, int32_t sdlG, int32_t sdlB, int32_t sdlA) const
{
    if ((surfacePixels == nullptr) || (nSurfaceWidth < 1) || rcPaint.IsEmpty()) {
        return;
    }
    bool bDiffR = sdlR != backR;
    bool bDiffG = sdlG != backG;
    bool bDiffB = sdlB != backB;
    bool bDiffA = sdlA != backA;
    if (!bDiffR && !bDiffG && !bDiffB && !bDiffA) {
        //Color formats match; no need to update color data
        return;
    }
    uint32_t colorValue = 0;
    const int32_t nMaxRow = rcPaint.top + rcPaint.Height();
    const int32_t nWidth = rcPaint.Width();
    for (int32_t nRow = rcPaint.top; nRow < nMaxRow; ++nRow) {
        for (int32_t nCol = 0; nCol < nWidth; ++nCol) {
            //Note: nRow * nSurfaceWidth is int * int; converting to size_t after overflow is wrong; cast to size_t first
            uint32_t* pColorValue = (uint32_t*)surfacePixels + (size_t)nRow * nSurfaceWidth + rcPaint.left + nCol;
            colorValue = *pColorValue;
            if (bDiffR) {
                ((uint8_t*)pColorValue)[sdlR] = ((uint8_t*)&colorValue)[backR];
            }
            if (bDiffG) {
                ((uint8_t*)pColorValue)[sdlG] = ((uint8_t*)&colorValue)[backG];
            }
            if (bDiffB) {
                ((uint8_t*)pColorValue)[sdlB] = ((uint8_t*)&colorValue)[backB];
            }
            if (bDiffA) {
                ((uint8_t*)pColorValue)[sdlA] = ((uint8_t*)&colorValue)[backA];
            }
        }
    }
}

void SkRasterWindowContext_SDL::UpdateColorAlpha(void* surfacePixels, int32_t nSurfaceWidth, const UiRect& rcPaint, uint8_t nLayeredWindowAlpha,
                                                 int32_t sdlR, int32_t sdlG, int32_t sdlB, int32_t sdlA)
{
    if ((surfacePixels == nullptr) || (nSurfaceWidth < 1) || rcPaint.IsEmpty() || (nLayeredWindowAlpha == 255)) {
        return;
    }
    const int32_t nMaxRow = rcPaint.top + rcPaint.Height();
    const int32_t nWidth = rcPaint.Width();
    for (int32_t nRow = rcPaint.top; nRow < nMaxRow; ++nRow) {
        for (int32_t nCol = 0; nCol < nWidth; ++nCol) {
            //Note: nRow * nSurfaceWidth is int * int; converting to size_t after overflow is wrong; cast to size_t first
            uint32_t* pColorValue = (uint32_t*)surfacePixels + (size_t)nRow * nSurfaceWidth + rcPaint.left + nCol;
            uint8_t& r = ((uint8_t*)pColorValue)[sdlR];
            uint8_t& g = ((uint8_t*)pColorValue)[sdlG];
            uint8_t& b = ((uint8_t*)pColorValue)[sdlB];
            uint8_t& a = ((uint8_t*)pColorValue)[sdlA];
            r = r * nLayeredWindowAlpha / 255;
            g = g * nLayeredWindowAlpha / 255;
            b = b * nLayeredWindowAlpha / 255;
            a = a * nLayeredWindowAlpha / 255;
        }
    }
}

void SkRasterWindowContext_SDL::GetClientRect(UiRect& rcClient) const
{
    ASSERT(m_sdlWindow != nullptr);
    ASSERT((width() > 0) && (height() > 0));
    rcClient.left = 0;
    rcClient.top = 0;
    rcClient.right = rcClient.left + width();
    rcClient.bottom = rcClient.top + height();
}

void SkRasterWindowContext_SDL::ValidateRect(const std::vector<UiRect>& rcPaintList) const
{
    if ((m_sdlWindow == nullptr) || rcPaintList.empty()) {
        return;
    }
#ifdef DUI_BUILD_FOR_WIN
    SDL_PropertiesID propID = SDL_GetWindowProperties(m_sdlWindow);
    HWND hWnd = (HWND)SDL_GetPointerProperty(propID, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
        for (const UiRect& rcPaint : rcPaintList) {
            if (rcPaint.IsEmpty()) {
                continue;
            }
            RECT rectPaint = { 0, };
            rectPaint.left = rcPaint.left;
            rectPaint.top = rcPaint.top;
            rectPaint.right = rcPaint.right;
            rectPaint.bottom = rcPaint.bottom;
            ::ValidateRect(hWnd, &rectPaint);
        }
    }
#endif
}

} // namespace ui

#endif //DUI_BUILD_FOR_SDL
