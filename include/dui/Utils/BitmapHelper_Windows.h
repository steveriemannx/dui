#ifndef UI_UTILS_BITMAP_HELPER_WINDOWS_H_
#define UI_UTILS_BITMAP_HELPER_WINDOWS_H_

#include "dui/Render/IRender.h"

#ifdef DUI_BUILD_FOR_WIN
#include "dui/dui_config_windows.h"

namespace ui 
{
    /** Helper class for bitmaps and render objects (Windows platform implementation)
    *   Provides conversions among Render objects, Bitmap objects, and GDI bitmaps (HBITMAP).
    */
    class DUI_API BitmapHelper
    {
    public:
        /** Create a Render object, copy and scale the content of the HDC onto the Render
        * @param [in] srcRenderWidth Width of the target Render (pixels)
        * @param [in] srcRenderHeight Height of the target Render (pixels)
        * @param [in] hSrcDc Source HDC, must not be nullptr
        * @param [in] srcDcWidth Content width of the source HDC (pixels), must be greater than 0
        * @param [in] srcDcHeight Content height of the source HDC (pixels), must be greater than 0
        * @return The returned Render object; the caller is responsible for releasing resources; returns nullptr if arguments are invalid or creation fails
        */
        static IRender* CreateRenderObject(int srcRenderWidth, int srcRenderHeight, HDC hSrcDc, int srcDcWidth, int srcDcHeight);

        /** Create a Render object and copy the content of the Bitmap onto the Render
        * @param [in] pBitmap Source Bitmap, must not be nullptr
        * @return The returned Render object; the caller is responsible for releasing resources; returns nullptr if pBitmap is nullptr or creation fails
        */
        static IRender* CreateRenderObject(IBitmap* pBitmap);

        /** Create a Bitmap object and copy the content of the HDC onto the bitmap
        * @param [in] srcRenderWidth Width of the target Bitmap (pixels)
        * @param [in] srcRenderHeight Height of the target Bitmap (pixels)
        * @param [in] hSrcDc Source HDC, must not be nullptr
        * @param [in] srcDcWidth Content width of the source HDC (pixels), must be greater than 0
        * @param [in] srcDcHeight Content height of the source HDC (pixels), must be greater than 0
        * @return The returned IBitmap object; the caller is responsible for releasing resources; returns nullptr if arguments are invalid or creation fails
        */
        static IBitmap* CreateBitmapObject(int srcRenderWidth, int srcRenderHeight, HDC hSrcDc, int srcDcWidth, int srcDcHeight);

        /** Get an HBITMAP handle from a GDI Bitmap object
        * @param [in] pBitmap Source Bitmap, must not be nullptr
        * @return Returns an HBITMAP handle; external callers must release the resource to avoid leaks; returns nullptr if pBitmap is nullptr or creation fails
        */
        static HBITMAP CreateGDIBitmap(IBitmap* pBitmap);

        /** Create a device-independent bitmap (32-bit pixel format)
        * @param [in] nWidth Bitmap width (pixels), must be greater than 0
        * @param [in] nHeight Bitmap height (pixels), must be greater than 0
        * @param [in] flipHeight true means the bitmap is stored top-to-bottom (top-left origin); false means bottom-to-top (bottom-left origin)
        * @param [out] pBits Returns a pointer to the bitmap pixel data; may be nullptr (in which case no pixel address is returned)
        * @return Returns the bitmap handle; the caller is responsible for releasing the bitmap resource; returns nullptr if arguments are invalid or creation fails
        */
        static HBITMAP CreateGDIBitmap(int32_t nWidth, int32_t nHeight, bool flipHeight, LPVOID* pBits);
    };
}

#endif //DUI_BUILD_FOR_WIN

#endif //UI_UTILS_BITMAP_HELPER_WINDOWS_H_

