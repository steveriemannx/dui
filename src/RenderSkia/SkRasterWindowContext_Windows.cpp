#include "dui/RenderSkia/SkRasterWindowContext_Windows.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/PerformanceUtil.h"

#ifdef DUI_BUILD_FOR_WIN

namespace ui {

SkRasterWindowContext_Windows::SkRasterWindowContext_Windows(HWND hWnd, std::unique_ptr<const skwindow::DisplayParams> params):
    skwindow::internal::RasterWindowContext(std::move(params)),
    m_hWnd(hWnd),
    m_hBitmap(nullptr),
    m_bBackBufferValid(false)
{
    fWidth = 0;
    fHeight = 0;
    if (m_hWnd != nullptr) {
        ASSERT(::IsWindow(m_hWnd));
        if (!::IsWindow(m_hWnd)) {
            m_hWnd = nullptr;
        }
    }
    if (m_hWnd != nullptr) {
        RECT rect{ 0, };
        ::GetClientRect(m_hWnd, &rect);
        this->resize(rect.right - rect.left, rect.bottom - rect.top);
    }
}

SkRasterWindowContext_Windows::~SkRasterWindowContext_Windows()
{
    if (m_hBitmap != nullptr) {
        ::DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
}

void SkRasterWindowContext_Windows::setDisplayParams(std::unique_ptr<const skwindow::DisplayParams> params)
{
    fDisplayParams = std::move(params);
    RECT rect;
    ::GetClientRect(m_hWnd, &rect);
    this->resize(rect.right - rect.left, rect.bottom - rect.top);
}

void SkRasterWindowContext_Windows::resize(int nWidth, int nHeight)
{
    if (nWidth < 0) {
        nWidth = 0;
    }
    if (nHeight < 0) {
        nHeight = 0;
    }
    if ((fWidth == nWidth) && (fHeight == nHeight)) {
        if ((fWidth > 0) && (fHeight > 0)){
            ASSERT(m_fBackbufferSurface != nullptr);
            ASSERT(m_hBitmap != nullptr);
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

    // Buffer recreated; content invalidated
    m_bBackBufferValid = false;

    m_fBackbufferSurface.reset();
    if (m_hBitmap != nullptr) {
        ::DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }

    if ((nWidth == 0) || (nHeight == 0)) {
        return;
    }

    LPVOID pixels = nullptr;
    HBITMAP hBitmap = CreateHBitmap(nWidth, nHeight, true, &pixels);
    ASSERT(hBitmap != nullptr);
    if (hBitmap == nullptr) {
        fWidth = 0;
        fHeight = 0;
        return;
    }
    ASSERT(pixels != nullptr);
    if (pixels == nullptr) {
        ::DeleteObject(hBitmap);
        fWidth = 0;
        fHeight = 0;
        return;
    }
    m_hBitmap = hBitmap;
    SkImageInfo info = SkImageInfo::Make(nWidth, nHeight, pDisplayParams->colorType(), SkAlphaType::kPremul_SkAlphaType, pDisplayParams->colorSpace());
    m_fBackbufferSurface = SkSurfaces::WrapPixels(info, pixels, sizeof(uint32_t) * nWidth);
    ASSERT(m_fBackbufferSurface != nullptr);
    if (m_fBackbufferSurface == nullptr) {
        if (m_hBitmap != nullptr) {
            ::DeleteObject(m_hBitmap);
            m_hBitmap = nullptr;
        }
        fWidth = 0;
        fHeight = 0;
        return;
    }
}

sk_sp<SkSurface> SkRasterWindowContext_Windows::getBackbufferSurface()
{
    return m_fBackbufferSurface;
}

void SkRasterWindowContext_Windows::onSwapBuffers()
{
}

bool SkRasterWindowContext_Windows::PaintAndSwapBuffers(IRenderWindow* pRender, IRenderPaint* pRenderPaint)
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

    // Get the area to paint
    RECT rectUpdate = { 0, };
    if (!::GetUpdateRect(hWnd, &rectUpdate, FALSE)) {
        // Nothing to paint
        return false;
    }

    // Get the list of areas to paint (may be multiple non-contiguous dirty rects)
    std::vector<UiRect> rcPaintList;
    UiRect rcPaint; //Union boundary of all dirty rects
    UiRect rcClient;
    GetClientRect(rcClient);
    if (pRenderPaint->GetUpdateRects(rcPaintList)) {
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
        rcPaint.left = rectUpdate.left;
        rcPaint.top = rectUpdate.top;
        rcPaint.right = rectUpdate.right;
        rcPaint.bottom = rectUpdate.bottom;
        rcPaintList.clear();
        rcPaintList.push_back(rcPaint);
    }

    // Window transparency
    uint8_t nLayeredWindowAlpha = pRenderPaint->GetLayeredWindowAlpha();

    // Only resubmit the back buffer (window expose, occlusion recovery, restore from minimize, etc.):
    // the back buffer content is still valid; submit it directly to the window and skip repainting the whole control tree
    if (pRenderPaint->IsPresentOnly() && m_bBackBufferValid &&
        (rcClient.Width() == width()) && (rcClient.Height() == height())) {
        PAINTSTRUCT ps = { 0, };
        HDC hPaintDC = ::BeginPaint(hWnd, &ps);
        bool bPresented = false;
        if (hPaintDC != nullptr) {
            bPresented = SwapPaintBuffers(hPaintDC, rcPaintList, pRender, nLayeredWindowAlpha);
        }
        ::EndPaint(hWnd, &ps);
        if (bPresented) {
            return true;
        }
        // Back buffer submission failed: fall back to the normal paint flow
    }

    // Whether this is a full paint
    const bool bFullPaint = (rcPaint.Width() == rcClient.Width()) && (rcPaint.Height() == rcClient.Height());

    // Start painting
    bool bRet = false;
    bool bSwapped = false;
    PAINTSTRUCT ps = { 0, };
    HDC hPaintDC = ::BeginPaint(hWnd, &ps);
    if (!rcPaint.IsEmpty() && (hPaintDC != nullptr)) {
        // On full paint, use a single rectangle for the fast path
        if (bFullPaint) {
            rcPaintList.clear();
            rcPaintList.push_back(rcClient);
        }

        // Set the dirty-rect list and canvas clip region for this paint (union of multiple dirty rects; area outside dirty regions is not re-rasterized)
        int32_t nClipState = static_cast<IRender*>(pRender)->BeginPaintRects(rcPaintList);

        // Execute paint (use the union boundary as the paint bounds; control-level culling uses the dirty-rect list for precision)
        bRet = pRenderPaint->DoPaint(rcPaint);

        // Restore clip state
        static_cast<IRender*>(pRender)->EndPaintRects(nClipState);

        // Update the window after painting completes
        bSwapped = SwapPaintBuffers(hPaintDC, rcPaintList, pRender, nLayeredWindowAlpha);
        // After a successful full paint, the back buffer holds the complete client-area image; partial paints do not damage other regions
        if (bRet && bSwapped && bFullPaint) {
            m_bBackBufferValid = true;
        }

        // End this paint
        ::EndPaint(hWnd, &ps);
        hPaintDC = nullptr;
    }
    else {
        // BeginPaint return value invalid; end paint and use another paint method
        ::EndPaint(hWnd, &ps);
        hPaintDC = nullptr;

        // Set the update region
        UiRect rcUpdate;
        rcUpdate.left = rectUpdate.left;
        rcUpdate.top = rectUpdate.top;
        rcUpdate.right = rectUpdate.right;
        rcUpdate.bottom = rectUpdate.bottom;
        rcPaintList.clear();
        rcPaintList.push_back(rcUpdate);

        // Set the dirty-rect list and canvas clip region for this paint
        int32_t nClipState = static_cast<IRender*>(pRender)->BeginPaintRects(rcPaintList);

        // Execute paint
        bRet = pRenderPaint->DoPaint(rcUpdate);

        // Restore clip state
        static_cast<IRender*>(pRender)->EndPaintRects(nClipState);

        // Update the window after painting completes
        hPaintDC = ::GetDC(hWnd);
        bSwapped = SwapPaintBuffers(hPaintDC, rcPaintList, pRender, nLayeredWindowAlpha);
        // After a successful full paint, the back buffer holds the complete client-area image
        if (bRet && bSwapped && bFullPaint) {
            m_bBackBufferValid = true;
        }
        ::ReleaseDC(hWnd, hPaintDC);

        // After successful paint and submit, mark the painted region as valid (on submit failure the update region must be kept for the next repaint)
        if (bSwapped) {
            ::ValidateRect(hWnd, &rectUpdate);
        }
    }
    // Submit failure is equivalent to paint failure: cannot report success, otherwise the caller clears the content-changed flag and the UI stays on old content
    return bRet && bSwapped;
}

bool SkRasterWindowContext_Windows::SwapPaintBuffers(HDC hPaintDC, const std::vector<UiRect>& rcPaintList, IRenderWindow* pRender, uint8_t nLayeredWindowAlpha) const
{
#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "PaintWindow 9, SkRasterWindowContext_Windows::SwapPaintBuffers";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    ASSERT(hPaintDC != nullptr);
    if (hPaintDC == nullptr) {
        return false;
    }
    //ASSERT(!rcPaintList.empty()); //The list can be empty when part of the window is off-screen
    if (rcPaintList.empty()) {
        return false;
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return false;
    }
    // Renderer's DC
    HDC hRenderDC = pRender->GetRenderDC(m_hWnd);
    ASSERT(hRenderDC != nullptr);
    if (hRenderDC == nullptr) {
        return false;
    }

    // Render to the window
    bool bPainted = false;
    if (::GetWindowLong(m_hWnd, GWL_EXSTYLE) & WS_EX_LAYERED) {
        // Layered window
        COLORREF crKey = 0;
        BYTE bAlpha = 255;
        DWORD dwFlags = 0;
        // When this returns true, cannot paint as a layered window; must paint in normal window mode
        bool bLayeredWindowAttributes = ::GetLayeredWindowAttributes(m_hWnd, &crKey, &bAlpha, &dwFlags) != FALSE;
        if (bLayeredWindowAttributes) {
            if ((bAlpha == 255) || (crKey == 0)) {
                // In this case, need to paint as a layered window (this occurs after switching to a layered window)
                bLayeredWindowAttributes = false;
            }
        }
        if (!bLayeredWindowAttributes) {
            UiRect rcWindow;
            GetWindowRect(rcWindow);
            POINT pt = { rcWindow.left, rcWindow.top };
            // The psize parameter of UpdateLayeredWindow is the overall window size (not the client-area size),
            // if the client-area size is passed, the system resets the window to that size (the window shrinks frame by frame when using a system title bar or other non-client area)
            SIZE szWindow = { rcWindow.Width(), rcWindow.Height() };
            POINT ptSrc = { 0, 0 };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, nLayeredWindowAlpha, AC_SRC_ALPHA };
            // Paint in layered window mode
            bPainted = ::UpdateLayeredWindow(m_hWnd, nullptr, &pt, &szWindow, hRenderDC, &ptSrc, 0, &bf, ULW_ALPHA) != FALSE;
        }        
    }
    if (!bPainted) {
        // Paint in normal window mode
        bPainted = true;
        // Decide pixel copy method: when dirty rects are scattered, copy rectangle by rectangle (reducing copied pixels),
        // otherwise copy the union boundary at once (reducing BitBlt call count; each call has fixed driver overhead)
        UiRect rcUnion;
        int64_t nRectsArea = 0;
        for (const UiRect& rcPaint : rcPaintList) {
            if (rcPaint.IsEmpty()) {
                continue;
            }
            rcUnion.Union(rcPaint);
            nRectsArea += (int64_t)rcPaint.Width() * rcPaint.Height();
        }
        const int64_t nUnionArea = (int64_t)rcUnion.Width() * rcUnion.Height();
        const bool bCopyByRects = (rcPaintList.size() > 1) && (rcPaintList.size() <= 6) &&
                                  (nRectsArea * 2 <= nUnionArea);
        if (bCopyByRects) {
            for (const UiRect& rcPaint : rcPaintList) {
                if (rcPaint.IsEmpty()) {
                    continue;
                }
                if (!::BitBlt(hPaintDC, rcPaint.left, rcPaint.top, rcPaint.Width(), rcPaint.Height(),
                              hRenderDC, rcPaint.left, rcPaint.top, SRCCOPY)) {
                    bPainted = false;
                }
            }
        }
        else if (!rcUnion.IsEmpty()) {
            bPainted = ::BitBlt(hPaintDC, rcUnion.left, rcUnion.top, rcUnion.Width(), rcUnion.Height(),
                                hRenderDC, rcUnion.left, rcUnion.top, SRCCOPY) != FALSE;
        }
    }
    pRender->ReleaseRenderDC(hRenderDC);
    ASSERT(bPainted);
    return bPainted;
}

HBITMAP SkRasterWindowContext_Windows::GetHBitmap() const
{
    ASSERT(m_hBitmap != nullptr);
    return m_hBitmap;
}

void SkRasterWindowContext_Windows::GetWindowRect(UiRect& rcWindow) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetWindowRect(m_hWnd, &rc);
    rcWindow = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void SkRasterWindowContext_Windows::GetClientRect(UiRect& rcClient) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetClientRect(m_hWnd, &rc);
    rcClient = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

HBITMAP SkRasterWindowContext_Windows::CreateHBitmap(int32_t nWidth, int32_t nHeight, bool flipHeight, LPVOID* pBits) const
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if (nWidth <= 0 || nHeight <= 0) {
        return nullptr;
    }

    BITMAPINFO bmi;
    ::ZeroMemory(&bmi, sizeof(BITMAPINFO));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nWidth;
    if (flipHeight) {
        bmi.bmiHeader.biHeight = -nHeight;//Negative number indicates bitmap orientation: top-down, upper-left origin
    }
    else {
        bmi.bmiHeader.biHeight = nHeight; //Positive number indicates bitmap orientation: bottom-up, lower-left origin
    }
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biSizeImage = nWidth * nHeight * sizeof(DWORD);

    HBITMAP hBitmap = nullptr;
    HDC hdc = ::GetDC(m_hWnd);
    ASSERT(hdc != nullptr);
    if (hdc != nullptr) {
        hBitmap = ::CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, pBits, nullptr, 0);
    }
    ::ReleaseDC(m_hWnd, hdc);
    return hBitmap;
}

} // namespace ui

#endif //DUI_BUILD_FOR_WIN
