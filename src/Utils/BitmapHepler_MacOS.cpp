#include "dui/Utils/BitmapHelper_Native.h"
#include "dui/Core/GlobalManager.h"
#include <memory>

#if defined(DUI_BUILD_FOR_MACOS)

namespace ui {
namespace BitmapHelper {

IRender* CreateRenderObject(IBitmap* pBitmap)
{
    if (pBitmap == nullptr) {
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory == nullptr) {
        return nullptr;
    }
    std::unique_ptr<IRender> pRender(pRenderFactory->CreateRender(nullptr));
    if (pRender == nullptr) {
        return nullptr;
    }
    const int32_t nWidth = (int32_t)pBitmap->GetWidth();
    const int32_t nHeight = (int32_t)pBitmap->GetHeight();
    if (!pRender->Resize(nWidth, nHeight)) {
        return nullptr;
    }
    UiRect rect(0, 0, nWidth, nHeight);
    ImageDrawParam drawParam;
    drawParam.rcPaint = rect;
    pRender->DrawImage(pBitmap, rect, rect, drawParam);
    return pRender.release();
}

} // namespace BitmapHelper
} // namespace ui

#endif //DUI_BUILD_FOR_MACOS
