#include "dui/Utils/BitmapHelper_Windows.h"
#include "dui/Core/GlobalManager.h"
#include <algorithm>

#ifdef DUI_BUILD_FOR_WIN

namespace ui {

IRender* BitmapHelper::CreateRenderObject(int srcRenderWidth, int srcRenderHeight, HDC hSrcDc, int srcDcWidth, int srcDcHeight)
{
    ASSERT((srcRenderWidth > 0) && (srcRenderHeight > 0) && (hSrcDc != nullptr) && (srcDcWidth > 0) && (srcDcHeight > 0));
    if ((srcRenderWidth <= 0) || (srcRenderHeight <= 0) || (hSrcDc == nullptr) || (srcDcWidth <= 0) || (srcDcHeight <= 0)) {
        return nullptr;
    }
    std::unique_ptr<IBitmap> bitmap;
    IRender* pRender = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory != nullptr) {
        pRender = pRenderFactory->CreateOffscreenRender(0, 0).release();
        bitmap.reset(pRenderFactory->CreateBitmap());
    }
    if (pRender == nullptr) {
        return nullptr;
    }
    if (bitmap == nullptr) {
        delete pRender;
        return nullptr;
    }

    HDC hMemDC = ::CreateCompatibleDC(hSrcDc);
    void* pBits = nullptr;
    HBITMAP hBitmap = CreateGDIBitmap(srcDcWidth, srcDcHeight, true, &pBits);
    if ((hMemDC == nullptr) || (hBitmap == nullptr) || (pBits == nullptr)) {
        //创建GDI资源失败时，避免把空的像素指针传给Init，并释放已创建的资源
        if (hBitmap != nullptr) {
            ::DeleteObject(hBitmap);
        }
        if (hMemDC != nullptr) {
            ::DeleteDC(hMemDC);
        }
        delete pRender;
        return nullptr;
    }
    ::SelectObject(hMemDC, hBitmap);

    // Copy the bitmap to the memory DC
    ::BitBlt(hMemDC, 0, 0, srcDcWidth, srcDcHeight, hSrcDc, 0, 0, SRCCOPY);

    bitmap->Init(srcDcWidth, srcDcHeight, pBits);

    // Release resources
    ::DeleteDC(hMemDC);
    ::DeleteObject(hBitmap);

    if (pRender->Resize(srcRenderWidth, srcRenderHeight)) {
        int dest_width = 0;
        int dest_height = 0;
        float scale = (float)srcDcWidth / (float)srcDcHeight;
        if (scale >= 1.0)
        {
            dest_width = srcRenderWidth;
            dest_height = (int)(srcRenderWidth * (float)srcDcHeight / (float)srcDcWidth);
        }
        else
        {
            dest_height = srcRenderHeight;
            dest_width = (int)(srcRenderHeight * (float)srcDcWidth / (float)srcDcHeight);
        }

        ImageDrawParam drawParam;
        drawParam.rcPaint = UiRect(0, 0, srcDcWidth, srcDcHeight);
        pRender->DrawImage(bitmap.get(),
                           UiRect((srcRenderWidth - dest_width) / 2, 0, dest_width, dest_height),
                           UiRect(0, 0, srcDcWidth, srcDcHeight),
                           drawParam);
    }
    return pRender;
}

IRender* BitmapHelper::CreateRenderObject(IBitmap* pBitmap)
{
    if (pBitmap == nullptr) {
        return nullptr;
    }
    IRender* pRender = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory != nullptr) {
        pRender = pRenderFactory->CreateOffscreenRender(0, 0).release();
    }
    if (pRender == nullptr) {
        return nullptr;
    }
    if (pRender->Resize((int)pBitmap->GetWidth(), (int)pBitmap->GetHeight())) {
        UiRect rect = { 0, 0, (int)pBitmap->GetWidth(), (int)pBitmap->GetHeight() };
        ImageDrawParam drawParam;
        drawParam.rcPaint = rect;
        pRender->DrawImage(pBitmap, rect, rect, drawParam);
    }        
    return pRender;
}

IBitmap* BitmapHelper::CreateBitmapObject(int srcRenderWidth, int srcRenderHeight, HDC hSrcDc, int srcDcWidth, int srcDcHeight)
{
    IBitmap* pBitmap = nullptr;
    IRender* pRender = CreateRenderObject(srcRenderWidth, srcRenderHeight, hSrcDc, srcDcWidth, srcDcHeight);
    if (pRender != nullptr) {
        pBitmap = pRender->MakeImageSnapshot();
        delete pRender;
        pRender = nullptr;
    }
    return pBitmap;
}

HBITMAP BitmapHelper::CreateGDIBitmap(IBitmap* pBitmap)
{
    if (pBitmap == nullptr) {
        return nullptr;
    }
    const void* pLockBits = pBitmap->GetPixelBits();
    if (pLockBits == nullptr) {
        return nullptr;
    }
    LPVOID pBitmapBits = nullptr;
    HBITMAP hBitmap = CreateGDIBitmap(pBitmap->GetWidth(), pBitmap->GetHeight(), true, &pBitmapBits);
    if ((hBitmap != nullptr) && (pBitmapBits != nullptr)){
        memcpy(pBitmapBits, pLockBits, pBitmap->GetWidth() * pBitmap->GetHeight() * 4);
    }        
    return hBitmap;
}

HBITMAP BitmapHelper::CreateGDIBitmap(int32_t nWidth, int32_t nHeight, bool flipHeight, LPVOID* pBits)
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth <= 0) || (nHeight <= 0)) {
        //负数尺寸也是非法输入，直接返回失败
        return nullptr;
    }

    BITMAPINFO bmi;
    ::ZeroMemory(&bmi, sizeof(BITMAPINFO));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nWidth;
    if (flipHeight) {
        bmi.bmiHeader.biHeight = -nHeight;//A negative value means the bitmap orientation is top-to-bottom, with the origin at the top-left corner
    }
    else {
        bmi.bmiHeader.biHeight = nHeight; //A positive value means the bitmap orientation is bottom-to-top, with the origin at the bottom-left corner
    }
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biSizeImage = nWidth * nHeight * sizeof(DWORD);

    HDC hdc = ::GetDC(nullptr);
    if (hdc == nullptr) {
        return nullptr;
    }
    HBITMAP hBitmap = ::CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, pBits, nullptr, 0);
    ::ReleaseDC(nullptr, hdc);
    return hBitmap;
}

} //namespace ui 

#endif //DUI_BUILD_FOR_WIN
