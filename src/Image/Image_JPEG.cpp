#include "dui/Image/Image_JPEG.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/FileUtil.h"

#include <atomic>

#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO

#include "turbojpeg.h"

namespace ui
{
struct Image_JPEG::TImpl
{
    // Image file path
    FilePath m_imageFilePath;

    // File data
    std::vector<uint8_t> m_fileData;

    // Handle for decompressing JPEG
    tjhandle m_tjInstance = nullptr;

    // Whether asynchronous-thread image data decoding is supported
    bool m_bAsyncDecode = false;

    // Whether a decoding error occurred
    bool m_bDecodeError = false;

    // Whether assertions are allowed when image data is invalid
    bool m_bAssertEnabled = true;

    // Image width
    uint32_t m_nWidth = 0;

    // Image height
    uint32_t m_nHeight = 0;

    // Scaling ratio
    float m_fImageSizeScale = IMAGE_SIZE_SCALE_NONE;

    /** Bitmap data
    */
    std::shared_ptr<IBitmap> m_pBitmap;

    /** Bitmap data (deferred decoding)
    */
    std::shared_ptr<IBitmap> m_pDelayBitmap;

    /** Whether asynchronous decoding is in progress (set by the UI thread before submitting the task and cleared when the worker thread finishes, isolating access to decode data between the two threads)
    */
    std::atomic<bool> m_bAsyncDecoding = false;

    /** Whether deferred decoding has completed (set by the worker thread after writing m_pDelayBitmap, allowing the UI thread to safely check decoding state)
    */
    std::atomic<bool> m_bDelayDecoded = false;
};

Image_JPEG::Image_JPEG()
{
    m_impl = std::make_unique<TImpl>();
}

Image_JPEG::~Image_JPEG()
{
    if (m_impl->m_tjInstance != nullptr) {
        tjDestroy(m_impl->m_tjInstance);
        m_impl->m_tjInstance = nullptr;
    }
}

// Find the value closest to fImageSizeScale (but ensure the returned value is not less than fImageSizeScale)
static bool FindClosestScale1(const std::vector<tjscalingfactor>& scalingFactorList,
                              float fImageSizeScale,
                              tjscalingfactor& selectedScalingfactor)
{
    if (scalingFactorList.empty()) {
        return false;
    }
    // Store all possible scaling values
    struct TScalingfactor {
        size_t index;
        tjscalingfactor factor;
        float value;
        bool operator == (const TScalingfactor& r) const
        {
            return ImageUtil::IsSameImageScale(this->value, r.value);
        }
        bool operator < (const TScalingfactor& r) const
        {
            return this->value < r.value;
        }
    };
    std::vector<TScalingfactor> scales;
    for (size_t index = 0; index < scalingFactorList.size(); ++index) {
        const tjscalingfactor& factor = scalingFactorList[index];
        if ((factor.num < 1) || (factor.denom < 1)) {
            continue;
        }
        TScalingfactor scalingFactor;
        scalingFactor.index = index;
        scalingFactor.factor = factor;        
        scalingFactor.value = factor.num * 1.0f / factor.denom;
        scales.push_back(scalingFactor);
    }
    ASSERT(!scales.empty());

    // First check for an exact match
    if (!scales.empty()) {
        TScalingfactor dstFactor;
        dstFactor.value = fImageSizeScale;
        auto iter = std::find(scales.begin(), scales.end(), dstFactor);
        if (iter != scales.end()) {
            selectedScalingfactor = iter->factor;
            return true;
        }
    }

    // Find all elements greater than or equal to the target value
    std::vector<TScalingfactor> candidates;
    for (const TScalingfactor& scale : scales) {
        if (scale.value >= fImageSizeScale) {
            candidates.push_back(scale);
        }
    }

    // If there are qualifying candidates, return the smallest one (closest to the target value)
    if (!candidates.empty()) {
        auto iter = std::min_element(candidates.begin(), candidates.end());
        if (iter != candidates.end()) {
            selectedScalingfactor = iter->factor;
            return true;
        }
    }

    // If all values are less than the target value, return the largest element
    if (!scales.empty()) {
        auto iter = std::max_element(scales.begin(), scales.end());
        if (iter != scales.end()) {
            selectedScalingfactor = iter->factor;
            return true;
        }
    }
    return false;
}

// Find the value closest to fImageSizeScale
static bool FindClosestScale2(const std::vector<tjscalingfactor>& scalingFactorList,
                              float fImageSizeScale,
                              tjscalingfactor& selectedScalingfactor)
{
    if (scalingFactorList.empty()) {
        return false;
    }
    // Store all possible scaling values
    struct TScalingfactor {
        size_t index;
        tjscalingfactor factor;
        float value;
    };
    std::vector<TScalingfactor> scales;
    for (size_t index = 0; index < scalingFactorList.size(); ++index) {
        const tjscalingfactor& factor = scalingFactorList[index];
        if ((factor.num < 1) || (factor.denom < 1)) {
            continue;
        }

        TScalingfactor scalingFactor;
        scalingFactor.index = index;
        scalingFactor.factor = factor;
        scalingFactor.value = factor.num * 1.0f / factor.denom;
        scales.push_back(scalingFactor);
    }
    ASSERT(!scales.empty());
    if (scales.empty()) {
        return false;
    }

    // Initialize the closest value and minimum difference
    size_t closestIndex = 0;
    float closest = scales[0].value;
    float minDiff = std::abs(fImageSizeScale - closest);

    // Iterate through the vector to find the closest value
    for (size_t i = 1; i < scales.size(); ++i) {
        float currentDiff = std::abs(fImageSizeScale - scales[i].value);
        if (currentDiff < minDiff) {
            minDiff = currentDiff;
            closest = scales[i].value;
            closestIndex = i;
        }
    }
    if (closestIndex < scales.size()) {
        selectedScalingfactor = scales[closestIndex].factor;
        return true;
    }
    return false;
}

bool Image_JPEG::LoadImageFile(std::vector<uint8_t>& fileData,
                               const FilePath& imageFilePath,
                               float fImageSizeScale,
                               bool bAsyncDecode,
                               const UiSize& rcMaxDestRectSize,
                               bool bAssertEnabled,
                               const ImageLoadLimits& loadLimits,
                               bool* bLimitExceeded)
{
    if (bLimitExceeded != nullptr) {
        *bLimitExceeded = false;
    }
    ASSERT(!fileData.empty() || !imageFilePath.IsEmpty());
    if (fileData.empty() && imageFilePath.IsEmpty()) {
        return false;
    }

    // Automatically release resources
    struct TAutoReleaseJpeg
    {
        std::vector<uint8_t>* pFileData = nullptr;
        tjhandle tjInstance = nullptr;
        ~TAutoReleaseJpeg()
        {
            if (pFileData != nullptr) {
                pFileData->clear();
            }
            if (tjInstance != nullptr) {
                tjDestroy(tjInstance);
                tjInstance = nullptr;
            }
        }
    };
    m_impl->m_bAssertEnabled = bAssertEnabled;
    TAutoReleaseJpeg jpegData;

    if (fileData.empty()) {
        if (bAsyncDecode) {
            // Large file (full file data was not read during the load stage): read only the file header data to parse the image width and height,
            // full file data and the decode handle are prepared lazily on the decode thread to avoid disk reads on the UI thread
            std::vector<uint8_t> headerData;
            FileUtil::ReadFileHeaderData(imageFilePath, 4 * 1024, headerData);
            uint32_t nHeaderWidth = 0;
            uint32_t nHeaderHeight = 0;
            if (!headerData.empty() &&
                GetImageSizeFromHeader(headerData, nHeaderWidth, nHeaderHeight) &&
                (nHeaderWidth > 0) && (nHeaderHeight > 0)) {
                // Check whether the image dimensions exceed the limit (must be done before allocating pixel memory)
                if (!CheckImageSizeLimit(loadLimits, nHeaderWidth, nHeaderHeight, 1,
                                         imageFilePath, "JPEG")) {
                    m_impl->m_bDecodeError = true;
                    if (bLimitExceeded != nullptr) {
                        *bLimitExceeded = true;
                    }
                    return false;
                }
                if (!ImageUtil::IsValidImageScale(fImageSizeScale)) {
                    fImageSizeScale = 1.0f;
                }
                m_impl->m_nWidth = 0;
                m_impl->m_nHeight = 0;
                m_impl->m_tjInstance = nullptr;
                m_impl->m_bAsyncDecode = true;
                m_impl->m_imageFilePath = imageFilePath;
                m_impl->m_bDecodeError = false;
                CalcImageSize((int32_t)nHeaderWidth, (int32_t)nHeaderHeight, fImageSizeScale, rcMaxDestRectSize);
                if ((m_impl->m_nWidth > 0) && (m_impl->m_nHeight > 0)) {
                    return true;
                }
                m_impl->m_bDecodeError = true;
                return false;
            }
        }
        // There is no function that directly accepts a file path, so read the data into memory first and then process it
        FileUtil::ReadFileData(imageFilePath, fileData);
        if (bAssertEnabled) {
            ASSERT(!fileData.empty());
        }
        if (fileData.empty()) {
            m_impl->m_bDecodeError = true;
            return false;
        }
        jpegData.pFileData = &fileData; // This data must be cleared on failure
    }

    // Initialize the turbojpeg decoder
    tjhandle tjInstance = tjInitDecompress();
    ASSERT(tjInstance != nullptr);
    if (tjInstance == nullptr) {
        return false;
    }
    jpegData.tjInstance = tjInstance;

    int width = 0;
    int height = 0;
    int jpegSubsamp = 0;
    int jpegColorspace = 0;
    // Decode the JPEG header information to get basic image information
    int ret = tjDecompressHeader3(tjInstance,
                                  fileData.data(),
                                  (unsigned long)fileData.size(),
                                  &width,
                                  &height,
                                  &jpegSubsamp,
                                  &jpegColorspace);
    if (ret != 0) {
        m_impl->m_bDecodeError = true;
        return false;
    }
    // Header parsed successfully
    if (bAssertEnabled) {
        ASSERT((width > 0) && (height > 0));
    }
    if ((width <= 0) || (height <= 0)) {
        m_impl->m_bDecodeError = true;
        return false;
    }
    // Check whether the image dimensions exceed the limit (must be done before allocating pixel memory)
    if (!CheckImageSizeLimit(loadLimits, (uint32_t)width, (uint32_t)height, 1,
                             imageFilePath, "JPEG")) {
        m_impl->m_bDecodeError = true;
        if (bLimitExceeded != nullptr) {
            *bLimitExceeded = true;
        }
        return false;
    }
    if (!ImageUtil::IsValidImageScale(fImageSizeScale)) {
        fImageSizeScale = 1.0f;
    }
    CalcImageSize(width, height, fImageSizeScale, rcMaxDestRectSize);
    ASSERT((m_impl->m_nWidth > 0) && (m_impl->m_nHeight > 0));
    if ((m_impl->m_nWidth <= 0) || (m_impl->m_nHeight <= 0)) {
        m_impl->m_bDecodeError = true;
        return false;
    }

    // Loaded successfully
    jpegData.tjInstance = nullptr;
    jpegData.pFileData = nullptr;
    m_impl->m_fileData.clear();

    m_impl->m_tjInstance = tjInstance;
    m_impl->m_fileData.swap(fileData);
    m_impl->m_bAsyncDecode = bAsyncDecode;
    m_impl->m_imageFilePath = imageFilePath;
    m_impl->m_bDecodeError = false;
    return true;
}

void Image_JPEG::CalcImageSize(int32_t nWidth, int32_t nHeight, float fImageSizeScale, const UiSize& rcMaxDestRectSize)
{
    // When loading with scaling, only fixed preset ratios are supported; a ratio that does not meet the requirement causes decoding to fail. The ratio list can be queried via the API
    int numscalingfactors = 0;
    tjscalingfactor* pScalingFactors = tjGetScalingFactors(&numscalingfactors);
    std::vector<tjscalingfactor> scalingFactorList;
    if ((pScalingFactors != nullptr) && (numscalingfactors > 0)) {
        for (int i = 0; i < numscalingfactors; ++i) {
            const tjscalingfactor& factor = pScalingFactors[i];
            if ((factor.num > 0) && factor.denom > 0) {
                scalingFactorList.push_back(factor);
            }
        }
    }
    tjscalingfactor selectedScalingfactor = TJUNSCALED;// Defaults to the original image size, no scaling
    ASSERT(selectedScalingfactor.num == 1);
    ASSERT(selectedScalingfactor.denom == 1);
    if (!scalingFactorList.empty()) {
        // Query the selected scaling ratio
        bool bFoundImageScale = false;
        float fScale = fImageSizeScale;
        if (ImageUtil::GetBestImageScale(rcMaxDestRectSize, nWidth, nHeight, fImageSizeScale, fScale)) {
            if (FindClosestScale1(scalingFactorList, fScale, selectedScalingfactor)) {
                bFoundImageScale = true;
            }
        }
        if (!bFoundImageScale) {
            FindClosestScale2(scalingFactorList, fImageSizeScale, selectedScalingfactor);
        }
    }

    // Final validation to ensure the value is valid
    if ((selectedScalingfactor.num < 1) || (selectedScalingfactor.denom < 1)) {
        selectedScalingfactor.num = 1;
        selectedScalingfactor.denom = 1;
    }
    m_impl->m_nWidth = TJSCALED(nWidth, selectedScalingfactor);
    m_impl->m_nHeight = TJSCALED(nHeight, selectedScalingfactor);
    m_impl->m_fImageSizeScale = selectedScalingfactor.num * 1.0f / selectedScalingfactor.denom;
}

bool Image_JPEG::GetImageSizeFromHeader(const std::vector<uint8_t>& headerData, uint32_t& nWidth, uint32_t& nHeight)
{
    nWidth = 0;
    nHeight = 0;
    const size_t nDataSize = headerData.size();
    // A JPEG file must start with the SOI (0xFFD8) marker
    if ((nDataSize < 4) || (headerData[0] != 0xFF) || (headerData[1] != 0xD8)) {
        return false;
    }
    size_t nIndex = 2;
    while (nIndex + 1 < nDataSize) {
        // Find the marker start byte (0xFF)
        if (headerData[nIndex] != 0xFF) {
            ++nIndex;
            continue;
        }
        const uint8_t nMarker = headerData[nIndex + 1];
        if (nMarker == 0xFF) {
            // Padding byte, continue searching
            ++nIndex;
            continue;
        }
        nIndex += 2;
        if ((nMarker == 0xD8) || (nMarker == 0xD9) || (nMarker == 0x01) ||
            ((nMarker >= 0xD0) && (nMarker <= 0xD7))) {
            // Standalone marker with no length field
            continue;
        }
        if (nIndex + 1 >= nDataSize) {
            return false;
        }
        // Segment length (including the 2 bytes of the length field itself)
        const size_t nSegmentLength = ((size_t)headerData[nIndex] << 8) | (size_t)headerData[nIndex + 1];
        if (nSegmentLength < 2) {
            return false;
        }
        // Of SOF0~SOF15, all except DHT(0xC4), JPG(0xC8), DAC(0xCC) are frame headers, which contain the image width and height
        const bool bIsSOF = (nMarker >= 0xC0) && (nMarker <= 0xCF) &&
                            (nMarker != 0xC4) && (nMarker != 0xC8) && (nMarker != 0xCC);
        if (bIsSOF) {
            // Frame header structure: length(2) + precision(1) + height(2) + width(2)
            if ((nSegmentLength < 7) || (nIndex + 7 > nDataSize)) {
                return false;
            }
            const uint32_t nImageHeight = ((uint32_t)headerData[nIndex + 3] << 8) | (uint32_t)headerData[nIndex + 4];
            const uint32_t nImageWidth = ((uint32_t)headerData[nIndex + 5] << 8) | (uint32_t)headerData[nIndex + 6];
            if ((nImageWidth == 0) || (nImageHeight == 0)) {
                return false;
            }
            nWidth = nImageWidth;
            nHeight = nImageHeight;
            return true;
        }
        if (nIndex + nSegmentLength > nDataSize) {
            // Insufficient data length, cannot continue parsing
            return false;
        }
        nIndex += nSegmentLength;
    }
    return false;
}

uint32_t Image_JPEG::GetWidth() const
{
    return m_impl->m_nWidth;
}

uint32_t Image_JPEG::GetHeight() const
{
    return m_impl->m_nHeight;
}

float Image_JPEG::GetImageSizeScale() const
{
    return m_impl->m_fImageSizeScale;
}

std::shared_ptr<IBitmap> Image_JPEG::GetBitmap(bool* bDecodeError)
{
    GlobalManager::Instance().AssertUIThread();
    std::shared_ptr<IBitmap> pBitmap;
    if (m_impl->m_bAsyncDecode || (m_impl->m_pBitmap != nullptr)) {
        // Asynchronous decoding, or decoding already completed
        pBitmap = m_impl->m_pBitmap;
    }
    else {
        // Deferred decoding
        m_impl->m_pBitmap = DecodeBitmap();
        pBitmap = m_impl->m_pBitmap;        
        if (pBitmap == nullptr) {
            m_impl->m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
        }
    }    
    return pBitmap;
}

bool Image_JPEG::PrepareDecodeData()
{
    if (m_impl->m_fileData.empty() && !m_impl->m_imageFilePath.IsEmpty()) {
        // The load stage only recorded the file path (large file); read the full file data here
        std::vector<uint8_t> fileData;
        FileUtil::ReadFileData(m_impl->m_imageFilePath, fileData);
        if (m_impl->m_bAssertEnabled) {
            ASSERT(!fileData.empty());
        }
        if (fileData.empty()) {
            return false;
        }
        m_impl->m_fileData.swap(fileData);
    }
    if ((m_impl->m_tjInstance == nullptr) && !m_impl->m_fileData.empty()) {
        tjhandle tjInstance = tjInitDecompress();
        ASSERT(tjInstance != nullptr);
        if (tjInstance == nullptr) {
            return false;
        }
        m_impl->m_tjInstance = tjInstance;
    }
    return (m_impl->m_tjInstance != nullptr) && !m_impl->m_fileData.empty();
}

std::shared_ptr<IBitmap> Image_JPEG::DecodeBitmap()
{
    std::shared_ptr<IBitmap> pJpegBitmap;
    if (!PrepareDecodeData()) {
        return nullptr;
    }
    TImpl& impl = *m_impl;
    if ((impl.m_tjInstance != nullptr) &&
        !impl.m_fileData.empty() &&
        (impl.m_nWidth > 0) &&
        (impl.m_nHeight > 0)) {
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory == nullptr) {
            return nullptr;
        }
        IBitmap* pBitmap = pRenderFactory->CreateBitmap();
        ASSERT(pBitmap != nullptr);
        if (pBitmap == nullptr) {
            return nullptr;
        }
        pJpegBitmap.reset(pBitmap);
        if (!pBitmap->Init(impl.m_nWidth, impl.m_nHeight, nullptr)) {
            return nullptr;
        }
        void* pBitmapBits = pBitmap->LockPixelBits();
        if (pBitmapBits == nullptr) {
            return nullptr;
        }
        // RAII style: ensure pixel bits are unlocked whether subsequent decoding succeeds or fails,
        //       avoiding the bitmap remaining locked before IBitmap is destroyed
        bool bUnlockNeeded = true;
        struct TAutoUnlock {
            IBitmap* pBitmap;
            bool& bUnlockNeeded;
            ~TAutoUnlock() {
                if (bUnlockNeeded && (pBitmap != nullptr)) {
                    pBitmap->UnLockPixelBits();
                }
            }
        };
        TAutoUnlock autoUnlock{ pBitmap, bUnlockNeeded };

#ifdef DUI_BUILD_FOR_WIN
        int pixelFormat = TJPF_BGRA;
#else
        int pixelFormat = TJPF_RGBA;
#endif

        // Perform decoding: decode the in-memory JPG data to RGBA format
        int ret = tjDecompress2(impl.m_tjInstance,
                                impl.m_fileData.data(),
                                (unsigned long)impl.m_fileData.size(),
                                (unsigned char*)pBitmapBits,
                                (int)impl.m_nWidth,
                                0, // Line stride; 0 means use the default (width * bytesPerPixel)
                                (int)impl.m_nHeight,
                                pixelFormat, // Output format is RGBA/BGRA
                                TJFLAG_FASTDCT); // Use the fast DCT algorithm for speed
        if (impl.m_bAssertEnabled) {
            ASSERT(ret == 0);
        }
        if (ret == 0) {
            // Decoding succeeded: mark that the RAII unlock is no longer needed (keep the original explicit Unlock call)
            bUnlockNeeded = false;
            pBitmap->UnLockPixelBits();
        }
        else {
            // Decoding failed: unlock first, then discard the bitmap
            // (must unlock and clear the flag first, otherwise the RAII destructor would call UnLockPixelBits on a released bitmap)
            bUnlockNeeded = false;
            pBitmap->UnLockPixelBits();
            pJpegBitmap.reset();
        }
    }
    return pJpegBitmap;
}

bool Image_JPEG::IsDelayDecodeEnabled() const
{
    // Note: m_bAsyncDecoding cannot be checked here because the worker thread also calls this function for a pre-check;
    //      cross-thread access to m_pDelayBitmap is jointly protected by m_bDelayDecoded and m_bAsyncDecoding
    if (m_impl->m_bAsyncDecode &&
        (!m_impl->m_fileData.empty() || !m_impl->m_imageFilePath.IsEmpty()) &&
        (m_impl->m_nWidth > 0) &&
        (m_impl->m_nHeight > 0) &&
        !m_impl->m_bDelayDecoded &&
        !m_impl->m_bDecodeError) {
        return true;
    }
    return false;
}

bool Image_JPEG::IsDelayDecodeFinished() const
{
    if (m_impl->m_bAsyncDecoding) {
        return false;
    }
    return (m_impl->m_pBitmap != nullptr) || m_impl->m_bDelayDecoded || m_impl->m_bDecodeError;
}

uint32_t Image_JPEG::GetDecodedFrameIndex() const
{
    // Single-frame image: a frame is considered decoded only when bitmap creation completes
    // (m_pBitmap is read/written only on the UI thread; m_bDelayDecoded/m_bDecodeError are atomic variables)
    if ((m_impl->m_pBitmap != nullptr) || (m_impl->m_bDelayDecoded && !m_impl->m_bDecodeError)) {
        return 0;
    }
    // No decoded frame
    return (uint32_t)-1;
}

void Image_JPEG::SetAsyncDecoding(bool bDecoding)
{
    m_impl->m_bAsyncDecoding = bDecoding;
}

bool Image_JPEG::DelayDecode(uint32_t /*nMinFrameIndex*/, std::function<bool(void)> /*IsAborted*/, bool* bDecodeError)
{
    bool bRet = false;
    // Note: IsDelayDecodeEnabled() cannot be called here because m_bAsyncDecoding has already been set by the UI thread
    const bool bCanDecode = m_impl->m_bAsyncDecode &&
                            (!m_impl->m_fileData.empty() || !m_impl->m_imageFilePath.IsEmpty()) &&
                            (m_impl->m_nWidth > 0) &&
                            (m_impl->m_nHeight > 0) &&
                            !m_impl->m_bDecodeError;
    if (bCanDecode) {
        // In normal dispatch, this state is already set by the UI thread before submitting the task; setting it here supports scenarios that call DelayDecode directly
        m_impl->m_bAsyncDecoding = true;
        ASSERT(m_impl->m_pDelayBitmap == nullptr);
        if (m_impl->m_pDelayBitmap == nullptr) {
            m_impl->m_pDelayBitmap = DecodeBitmap();
            bRet = m_impl->m_pDelayBitmap != nullptr;
            if (!bRet) {
                m_impl->m_bDecodeError = true;
                if (bDecodeError != nullptr) {
                    *bDecodeError = true;
                }
            }
            // Once set, the UI thread can safely read m_pDelayBitmap
            m_impl->m_bDelayDecoded = true;
        }
        m_impl->m_bAsyncDecoding = false;
    }
    return bRet;
}

bool Image_JPEG::MergeDelayDecodeData()
{
    GlobalManager::Instance().AssertUIThread();
    bool bRet = false;
    bool bDecodeFinished = m_impl->m_bDecodeError || (m_impl->m_pBitmap != nullptr);
    if ((m_impl->m_pDelayBitmap != nullptr) && (m_impl->m_pBitmap == nullptr)) {
        m_impl->m_pBitmap = m_impl->m_pDelayBitmap;
        m_impl->m_pDelayBitmap.reset();

        bDecodeFinished = true;
        bRet = true;
    }
    if (bDecodeFinished) {
        // Decoding complete; release the original image resources
        if (m_impl->m_tjInstance != nullptr) {
            tjDestroy(m_impl->m_tjInstance);
            m_impl->m_tjInstance = nullptr;
        }
        std::vector<uint8_t> fileData;
        m_impl->m_fileData.swap(fileData);
    }
    return bRet;
}

} //namespace ui

#endif //DUI_IMAGE_SUPPORT_JPEG_TURBO
