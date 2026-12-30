#include "dui/Image/Image_DelayBitmap.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/ImageUtil.h"
#include "dui/Render/IRender.h"

namespace ui
{

Image_DelayBitmap::Image_DelayBitmap():
    m_nWidth(0),
    m_nHeight(0),
    m_fImageSizeScale(IMAGE_SIZE_SCALE_NONE),
    m_bAsyncDecode(false),
    m_bDecodeError(false),
    m_bAsyncDecoding(false),
    m_bDelayDecoded(false)
{
}

Image_DelayBitmap::~Image_DelayBitmap() = default;

bool Image_DelayBitmap::InitImage(uint32_t nWidth, uint32_t nHeight, float fImageSizeScale,
                                  bool bAsyncDecode, DecodeFunction decodeFunction)
{
    if ((nWidth == 0) || (nHeight == 0) || !decodeFunction) {
        return false;
    }
    // Keep behavior consistent with IBitmap::Init: GetWidth()/GetHeight() return the drawing size scaled by the scale factor,
    // while the passed nWidth/nHeight are the original image size (the data returned by the decode function is also the original image size)
    m_nWidth = ImageUtil::GetScaledImageSize(nWidth, fImageSizeScale);
    m_nHeight = ImageUtil::GetScaledImageSize(nHeight, fImageSizeScale);
    if ((m_nWidth == 0) || (m_nHeight == 0)) {
        return false;
    }
    m_fImageSizeScale = fImageSizeScale;
    m_bAsyncDecode = bAsyncDecode;
    m_decodeFunction = std::move(decodeFunction);
    return true;
}

uint32_t Image_DelayBitmap::GetWidth() const
{
    return m_nWidth;
}

uint32_t Image_DelayBitmap::GetHeight() const
{
    return m_nHeight;
}

float Image_DelayBitmap::GetImageSizeScale() const
{
    return m_fImageSizeScale;
}

std::shared_ptr<IBitmap> Image_DelayBitmap::GetBitmap(bool* bDecodeError)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_pBitmap != nullptr) {
        if (bDecodeError != nullptr) {
            *bDecodeError = false;
        }
        return m_pBitmap;
    }
    if (!m_bAsyncDecode) {
        // When async decoding is not supported, decode synchronously on the UI thread (deferred until first paint)
        m_pBitmap = DecodeToBitmap();
        if (m_pBitmap == nullptr) {
            m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
        }
    }
    else if (m_bDecodeError && (bDecodeError != nullptr)) {
        *bDecodeError = true;
    }
    if ((m_pBitmap != nullptr) && (bDecodeError != nullptr)) {
        *bDecodeError = false;
    }
    return m_pBitmap;
}

bool Image_DelayBitmap::IsDelayDecodeEnabled() const
{
    return m_bAsyncDecode && !m_bDelayDecoded && !m_bDecodeError && (m_decodeFunction != nullptr);
}

bool Image_DelayBitmap::IsDelayDecodeFinished() const
{
    if (m_bAsyncDecoding) {
        return false;
    }
    return (m_pBitmap != nullptr) || m_bDelayDecoded || m_bDecodeError;
}

uint32_t Image_DelayBitmap::GetDecodedFrameIndex() const
{
    // Single-frame image: a frame is considered decoded only when the bitmap has been produced
    // (m_pBitmap is read/written only on the UI thread; m_bDelayDecoded/m_bDecodeError are atomic variables)
    if ((m_pBitmap != nullptr) || (m_bDelayDecoded && !m_bDecodeError)) {
        return 0;
    }
    // No decoded frame
    return (uint32_t)-1;
}

void Image_DelayBitmap::SetAsyncDecoding(bool bDecoding)
{
    m_bAsyncDecoding = bDecoding;
}

bool Image_DelayBitmap::DelayDecode(uint32_t /*nMinFrameIndex*/, std::function<bool(void)> IsAborted, bool* bDecodeError)
{
    if (!m_bAsyncDecode || m_bDecodeError || (m_decodeFunction == nullptr)) {
        return false;
    }
    if ((IsAborted != nullptr) && IsAborted()) {
        return false;
    }
    // Under normal scheduling this flag is set by the UI thread before submitting the task; setting it here supports direct DelayDecode calls
    m_bAsyncDecoding = true;
    ASSERT(m_pDelayBitmap == nullptr);
    if (m_pDelayBitmap == nullptr) {
        m_pDelayBitmap = DecodeToBitmap();
        if (m_pDelayBitmap == nullptr) {
            m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
        }
        // After this flag is set, the UI thread can safely read m_pDelayBitmap
        m_bDelayDecoded = true;
    }
    m_bAsyncDecoding = false;
    return m_pDelayBitmap != nullptr;
}

bool Image_DelayBitmap::MergeDelayDecodeData()
{
    GlobalManager::Instance().AssertUIThread();
    bool bRet = false;
    bool bDecodeFinished = m_bDecodeError || (m_pBitmap != nullptr);
    if ((m_pDelayBitmap != nullptr) && (m_pBitmap == nullptr)) {
        m_pBitmap = m_pDelayBitmap;
        m_pDelayBitmap.reset();

        bDecodeFinished = true;
        bRet = true;
    }
    if (bDecodeFinished) {
        // Decoding finished; release the decode source data
        m_decodeFunction = nullptr;
    }
    return bRet;
}

std::shared_ptr<IBitmap> Image_DelayBitmap::DecodeToBitmap()
{
    if (!m_decodeFunction) {
        return nullptr;
    }
    UiImageData imageData;
    if (!m_decodeFunction(imageData)) {
        return nullptr;
    }
    if (imageData.m_imageData.empty() || (imageData.m_imageWidth == 0) || (imageData.m_imageHeight == 0)) {
        return nullptr;
    }
    if (imageData.m_imageData.size() != (size_t)imageData.m_imageWidth * imageData.m_imageHeight * 4) {
        ASSERT(0);
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }
    std::shared_ptr<IBitmap> pBitmap;
    IBitmap* pNewBitmap = pRenderFactory->CreateBitmap();
    ASSERT(pNewBitmap != nullptr);
    if (pNewBitmap == nullptr) {
        return nullptr;
    }
    if (!pNewBitmap->Init(imageData.m_imageWidth, imageData.m_imageHeight,
                          imageData.m_imageData.data(), m_fImageSizeScale)) {
        delete pNewBitmap;
        return nullptr;
    }
    pBitmap.reset(pNewBitmap);
    return pBitmap;
}

} //namespace ui
