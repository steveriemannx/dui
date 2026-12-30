#include "dui/RenderSkia/DrawSkiaImage.h"

//#include "dui/Utils/PerformanceUtil.h"

#pragma warning (push)
#pragma warning (disable: 4505)
    #define STBIR_DEFAULT_FILTER_UPSAMPLE STBIR_FILTER_TRIANGLE
    #include "third_party/stb_image/stb_image_resize2.h"
#pragma warning (pop)

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkData.h"
#include "include/core/SkMatrix.h"
#include "include/core/SkSurface.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include <cstdint>
#include <cstring>
#include <list>
#include <mutex>
#include <unordered_map>

// Defining the DUI_HAVE_OPENCV macro enables OpenCV; scaling images with OpenCV is the fastest
// If enabled, the following is required:
// 1. In the dui project, add the OpenCV installation root directory to the VC project's include directories
// 2. In the executable project, add the following libs when linking: opencv_core4110.lib;opencv_imgproc4110.lib (the above are from OpenCV 4.11; lib names differ in other versions)

//#define DUI_HAVE_OPENCV 1

#ifdef DUI_HAVE_OPENCV
    #pragma warning (push)
    #pragma warning (disable: 4127)
        #include "opencv2/opencv.hpp"
    #pragma warning (pop)
#endif

//#ifdef DUI_HAVE_OPENCV
//    #ifdef _DEBUG
//        #pragma comment (lib, "opencv_core4110d.lib")
//        #pragma comment (lib, "opencv_imgproc4110d.lib")
//    #else
//        #pragma comment (lib, "opencv_core4110.lib")
//        #pragma comment (lib, "opencv_imgproc4110.lib")
//    #endif
//#endif

namespace ui 
{

/** Image scaling result cache implementation
*
* Background: Skia's drawImageRect resamples on every draw, which is expensive when a large image is scaled down to its display size
*       (a large home page image scaled to 100~200 px measured about 0.05 ms/image/frame). Since the display size of the same image usually
*       stays constant across frames, we can cache the SkImage "already scaled to the target size" and copy it 1:1 when drawing.
*       This optimization works for the Raster/GL/SDL backends (the GL backend also avoids repeated rasterization sampling before upload).
*
* Invalidation strategy: the cache key includes the source SkImage's uniqueID (content changes create a new SkImage with a new uniqueID),
*           the target width/height (changes with control size/DPI), and sampling parameters, so no explicit invalidation logic is needed;
*           the cache uses LRU eviction by bytes + entry count, with a bounded memory footprint.
*/
namespace
{
/** Upper bound on total bytes used by the cache (evicted by LRU when exceeded) */
constexpr size_t kImageScaleCacheMaxBytes = 64 * 1024 * 1024;

/** Upper bound on cache entries */
constexpr size_t kImageScaleCacheMaxEntries = 512;

/** Upper bound on admission tracking entries (records keys seen "for the first time", preventing one-off drawn content from entering the cache) */
constexpr size_t kImageScaleCacheMaxPendingKeys = 256;

/** Maximum bytes allowed for a single cache entry (not cached if exceeded, preventing a large image from flushing the cache) */
constexpr size_t kImageScaleCacheMaxEntryBytes = kImageScaleCacheMaxBytes / 4u;

/** When the source image has fewer pixels than this value, scaling itself is fast and is not cached (avoiding icon-like small images polluting the cache) */
constexpr int64_t kImageScaleCacheMinSrcPixels = 64 * 64;

/** Cache key: source image + target width/height + sampling parameters */
struct ImageScaleCacheKey
{
    uint32_t nImageID = 0;
    int32_t nWidth = 0;
    int32_t nHeight = 0;
    uint32_t nSamplingKey = 0;

    bool operator == (const ImageScaleCacheKey& r) const
    {
        return (nImageID == r.nImageID) && (nWidth == r.nWidth) &&
               (nHeight == r.nHeight) && (nSamplingKey == r.nSamplingKey);
    }
};

struct ImageScaleCacheKeyHash
{
    size_t operator()(const ImageScaleCacheKey& key) const
    {
        size_t nHash = std::hash<uint32_t>()(key.nImageID);
        nHash = nHash * 31 + std::hash<int32_t>()(key.nWidth);
        nHash = nHash * 31 + std::hash<int32_t>()(key.nHeight);
        nHash = nHash * 31 + std::hash<uint32_t>()(key.nSamplingKey);
        return nHash;
    }
};

/** Encode sampling parameters into an integer for the cache key */
uint32_t MakeSamplingKey(const SkSamplingOptions& sampling)
{
    uint32_t nKey = ((uint32_t)sampling.filter) & 0x03u;
    nKey |= (((uint32_t)sampling.mipmap) & 0x03u) << 2;
    if (sampling.useCubic) {
        nKey |= 0x10u;
        uint32_t nB = 0;
        uint32_t nC = 0;
        static_assert(sizeof(float) == sizeof(uint32_t), "float must be 32-bit");
        ::memcpy(&nB, &sampling.cubic.B, sizeof(uint32_t));
        ::memcpy(&nC, &sampling.cubic.C, sizeof(uint32_t));
        nKey ^= (nB * 0x9E3779B9u) ^ (nC * 0x85EBCA6Bu);
    }
    return nKey;
}

struct ImageScaleCacheEntry
{
    sk_sp<SkImage> pImage;
    size_t nBytes = 0;
    std::list<ImageScaleCacheKey>::iterator lruIt;
};

/** LRU cache of image scaling results (supports concurrent access from multiple threads; drawing may occur on multiple UI threads) */
class ImageScaleCache
{
public:
    /** Get the process-wide singleton instance (intentionally never destroyed to avoid static destruction order issues) */
    static ImageScaleCache& Instance();

    bool IsEnabled() const;
    void Enable(bool bEnable);

    /** Look up the cache (updates LRU order on hit); returns nullptr on miss */
    sk_sp<SkImage> Find(const ImageScaleCacheKey& key);

    /** Admission check: the first occurrence of a key is only recorded, not cached (one-off drawn content incurs no extra cost);
    *   creating a cache entry is allowed on the second occurrence. Returns true if cache creation is allowed.
    */
    bool Admit(const ImageScaleCacheKey& key);

    /** Insert into the cache (does not insert duplicates if the same key exists) */
    void Insert(const ImageScaleCacheKey& key, const sk_sp<SkImage>& pImage);

    void Clear();

    size_t GetEntryCount() const;
    size_t GetHitCount() const;

private:
    ImageScaleCache() = default;
    ImageScaleCache(const ImageScaleCache&) = delete;
    ImageScaleCache& operator = (const ImageScaleCache&) = delete;

    /** Evict cache entries exceeding the budget (caller must hold the lock) */
    void EvictIfNeeded();

private:
    mutable std::mutex m_mutex;
    std::unordered_map<ImageScaleCacheKey, ImageScaleCacheEntry, ImageScaleCacheKeyHash> m_entries;
    std::list<ImageScaleCacheKey> m_lruList;    // Head is most recently used
    std::unordered_map<ImageScaleCacheKey, std::list<ImageScaleCacheKey>::iterator, ImageScaleCacheKeyHash> m_pendingKeys;
    std::list<ImageScaleCacheKey> m_pendingOrder; // FIFO order of admission records (head is most recently seen)
    size_t m_nTotalBytes = 0;
    size_t m_nHitCount = 0;
    bool m_bEnabled = true;
};

ImageScaleCache& ImageScaleCache::Instance()
{
    static ImageScaleCache* pCache = new ImageScaleCache();
    return *pCache;
}

bool ImageScaleCache::IsEnabled() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bEnabled;
}

void ImageScaleCache::Enable(bool bEnable)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_bEnabled = bEnable;
    if (!bEnable) {
        m_entries.clear();
        m_lruList.clear();
        m_pendingKeys.clear();
        m_pendingOrder.clear();
        m_nTotalBytes = 0;
    }
}

sk_sp<SkImage> ImageScaleCache::Find(const ImageScaleCacheKey& key)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_bEnabled) {
        return nullptr;
    }
    auto it = m_entries.find(key);
    if (it == m_entries.end()) {
        return nullptr;
    }
    ++m_nHitCount;
    m_lruList.splice(m_lruList.begin(), m_lruList, it->second.lruIt);
    return it->second.pImage;
}

bool ImageScaleCache::Admit(const ImageScaleCacheKey& key)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_bEnabled) {
        return false;
    }
    auto it = m_pendingKeys.find(key);
    if (it != m_pendingKeys.end()) {
        // Second occurrence: allow cache creation and remove the admission record
        m_pendingOrder.erase(it->second);
        m_pendingKeys.erase(it);
        return true;
    }
    m_pendingOrder.push_front(key);
    m_pendingKeys.emplace(key, m_pendingOrder.begin());
    while (m_pendingOrder.size() > kImageScaleCacheMaxPendingKeys) {
        const ImageScaleCacheKey& oldestKey = m_pendingOrder.back();
        m_pendingKeys.erase(oldestKey);
        m_pendingOrder.pop_back();
    }
    return false;
}

void ImageScaleCache::Insert(const ImageScaleCacheKey& key, const sk_sp<SkImage>& pImage)
{
    if ((pImage == nullptr) || (pImage->width() <= 0) || (pImage->height() <= 0)) {
        return;
    }
    const size_t nBytes = (size_t)pImage->width() * (size_t)pImage->height() * 4u;
    // Do not cache if a single image exceeds 1/4 of the budget, preventing one large image from flushing the cache
    if (nBytes > kImageScaleCacheMaxEntryBytes) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_bEnabled) {
        return;
    }
    if (m_entries.find(key) != m_entries.end()) {
        return;
    }
    m_lruList.push_front(key);
    ImageScaleCacheEntry entry;
    entry.pImage = pImage;
    entry.nBytes = nBytes;
    entry.lruIt = m_lruList.begin();
    m_entries.emplace(key, std::move(entry));
    m_nTotalBytes += nBytes;
    EvictIfNeeded();
}

void ImageScaleCache::Clear()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_entries.clear();
    m_lruList.clear();
    m_nTotalBytes = 0;
    m_nHitCount = 0;
    m_pendingKeys.clear();
    m_pendingOrder.clear();
}

size_t ImageScaleCache::GetEntryCount() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_entries.size();
}

size_t ImageScaleCache::GetHitCount() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_nHitCount;
}

void ImageScaleCache::EvictIfNeeded()
{
    while ((!m_entries.empty()) &&
           ((m_entries.size() > kImageScaleCacheMaxEntries) || (m_nTotalBytes > kImageScaleCacheMaxBytes))) {
        const ImageScaleCacheKey& key = m_lruList.back();
        auto it = m_entries.find(key);
        if (it != m_entries.end()) {
            m_nTotalBytes -= it->second.nBytes;
            m_entries.erase(it);
        }
        m_lruList.pop_back();
    }
}

/** Determine whether the canvas's current transform is "no scaling and integer translation":
*   when scaling/rotation is present, the pre-scaled result would be resampled again, producing different quality from direct drawing, so the cache is not used.
*/
bool IsCanvasUnscaled(const SkCanvas* pSkCanvas)
{
    const SkMatrix matrix = pSkCanvas->getLocalToDeviceAs3x3();
    return matrix.isScaleTranslate() &&
           (matrix.getScaleX() == 1.0f) && (matrix.getScaleY() == 1.0f) &&
           SkScalarIsInt(matrix.getTranslateX()) && SkScalarIsInt(matrix.getTranslateY());
}

/** Scale the entire source image to the target size, producing a new SkImage (returns nullptr on failure)
*   Note: scaling uses kSrc blend mode; paint properties such as Alpha/blend are applied at draw time,
*         so the same cache entry can be reused by different uFade values.
*/
sk_sp<SkImage> CreateScaledSkImage(const sk_sp<SkImage>& skSrcImage,
                                   int32_t nDestWidth, int32_t nDestHeight,
                                   const SkSamplingOptions& sampling)
{
    sk_sp<SkSurface> pSurface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(nDestWidth, nDestHeight));
    if (pSurface == nullptr) {
        return nullptr;
    }
    SkCanvas* pCanvas = pSurface->getCanvas();
    if (pCanvas == nullptr) {
        return nullptr;
    }
    SkPaint paint;
    paint.setBlendMode(SkBlendMode::kSrc);
    const SkRect rcSrc = SkRect::MakeIWH(skSrcImage->width(), skSrcImage->height());
    const SkRect rcDst = SkRect::MakeIWH(nDestWidth, nDestHeight);
    pCanvas->drawImageRect(skSrcImage, rcSrc, rcDst, sampling, &paint, SkCanvas::kStrict_SrcRectConstraint);
    return pSurface->makeImageSnapshot();
}

} //namespace

#ifdef DUI_HAVE_OPENCV
//OpenCV

// Get a pixel view of the source image (copies and converts channels if needed; does not modify the source image)
static cv::Mat SkImageToCvMat_Opt(const sk_sp<SkImage>& skImage)
{
    // Get pixel information
    SkPixmap pixmap;
    if (!skImage->peekPixels(&pixmap)) {
        return cv::Mat();
    }

    if (skImage->colorType() != SkColorType::kRGBA_8888_SkColorType) {
        // No channel conversion needed: use the shared-memory Mat directly (the Mat must not outlive the SkImage)
        return cv::Mat(pixmap.height(), pixmap.width(), CV_8UC4,
                       const_cast<void*>(pixmap.addr()), pixmap.rowBytes());
    }

    // Channel reorder (RGBA -> BGRA): write into a new buffer to avoid modifying shared source image pixels
    // (the source image may be drawn or cached multiple times; swapping in place would invert colors on each call)
    cv::Mat viewMat(pixmap.height(), pixmap.width(), CV_8UC4,
                    const_cast<void*>(pixmap.addr()), pixmap.rowBytes());
    cv::Mat srcMat;
    srcMat.create(pixmap.height(), pixmap.width(), CV_8UC4);
    cv::mixChannels(viewMat, srcMat, { 2,0, 1,1, 0,2, 3,3 }); // Swap R and B channels (OpenCV works with BGRA by default)
    return srcMat;
}

// Optimized scaling function
static sk_sp<SkImage> SkiaResizeWithOpenCV_Opt(const sk_sp<SkImage>& srcImage, int newWidth, int newHeight)
{
    // Get a memory view of the source image
    cv::Mat srcMat = SkImageToCvMat_Opt(srcImage);
    if (srcMat.empty()) {
        return nullptr;
    }

    // Scale using preallocated memory
    SkImageInfo dstInfo = SkImageInfo::MakeN32Premul(newWidth, newHeight);
    sk_sp<SkData> dstData = SkData::MakeUninitialized(dstInfo.computeMinByteSize());
    cv::Mat dstMat(newHeight, newWidth, CV_8UC4, dstData->writable_data(), dstInfo.minRowBytes());

    // Scale and convert the color space
    cv::resize(srcMat, dstMat, dstMat.size(), 0, 0, cv::INTER_LINEAR);

    // Channel reorder (BGRA->RGBA)
    if (dstInfo.colorType() == SkColorType::kRGBA_8888_SkColorType) {
        cv::mixChannels(dstMat, dstMat, { 2,0, 1,1, 0,2, 3,3 });
    }

    // Create a shared-memory SkImage
    return SkImages::RasterFromData(dstInfo, dstData, dstInfo.minRowBytes());
}

/** Resize a Skia image to fit the drawing target size, avoiding slowdown from scaling at draw time (OpenCV implementation)
*/
static bool ResizeSkiaImageByOpenCV(const sk_sp<SkImage>& skImage, const UiRect& rcSrc, const UiRect& rcDest, sk_sp<SkImage>& skNewImage)
{
    if ((skImage == nullptr) || (rcSrc.left != 0) || (rcSrc.top != 0) || (rcSrc.Width() < 10) || (rcSrc.Height() < 10) || (rcDest.Width() < 10) || (rcDest.Height() < 10)) {
        return false;
    }
    if ((rcSrc.Width() == rcDest.Width()) && (rcSrc.Height() == rcDest.Height())) {
        // Same region; no scaling
        return false;
    }
    if ((skImage->width() != rcSrc.Width()) || (skImage->height() != rcSrc.Height())) {
        // Not drawing the entire image
        return false;
    }
    SkPixmap srcPixmap;
    if (!skImage->peekPixels(&srcPixmap)) {
        return false;
    }
    if ((srcPixmap.width() != rcSrc.Width()) || (srcPixmap.height() != rcSrc.Height())) {
        // Error
        return false;
    }

    //PerformanceUtil statPerformance("Render_Skia::DrawSkiaImage::ResizeSkiaImageByOpenCV");
    skNewImage = SkiaResizeWithOpenCV_Opt(skImage, rcDest.Width(), rcDest.Height());
    return skNewImage != nullptr;
}
#else
/** Resize a Skia image to fit the drawing target size, avoiding slowdown from scaling at draw time (stb_image implementation)
*/
static bool ResizeSkiaImageByStbImage(const sk_sp<SkImage>& /*skImage*/, const UiRect& /*rcSrc*/, const UiRect& /*rcDest*/, sk_sp<SkImage>& /*skNewImage*/)
{
    // Disabled: testing showed that with the current code, enabling this noticeably degrades drawing performance, mainly because this function's scaling takes much longer than Skia's own scaling (newer Skia versions may have improved scaling performance).
    return false;
    //if ((skImage == nullptr) || (rcSrc.left != 0) || (rcSrc.top != 0) || (rcSrc.Width() < 10) || (rcSrc.Height() < 10) || (rcDest.Width() < 10) || (rcDest.Height() < 10)) {
    //    return false;
    //}
    //if ((rcSrc.Width() == rcDest.Width()) && (rcSrc.Height() == rcDest.Height())) {
    //    // Same region; no scaling
    //    return false;
    //}
    //if ((skImage->width() != rcSrc.Width()) || (skImage->height() != rcSrc.Height())) {
    //    // Not drawing the entire image
    //    return false;
    //}
    //SkPixmap srcPixmap;
    //if (!skImage->peekPixels(&srcPixmap)) {
    //    return false;
    //}
    //if ((srcPixmap.width() != rcSrc.Width()) || (srcPixmap.height() != rcSrc.Height())) {
    //    // Error
    //    return false;
    //}
    //PerformanceUtil statPerformance("Render_Skia::DrawSkiaImage::ResizeSkiaImageByStbImage");

    //sk_sp<SkData> skData = SkData::MakeUninitialized(rcDest.Height() * rcDest.Width() * sizeof(uint32_t));
    //const unsigned char* input_pixels = (const unsigned char*)srcPixmap.addr();
    //int input_w = srcPixmap.width();
    //int input_h = srcPixmap.height();
    //int input_stride_in_bytes = 0;
    //unsigned char* output_pixels = (unsigned char*)skData->writable_data();
    //int output_w = rcDest.Width();
    //int output_h = rcDest.Height();
    //int output_stride_in_bytes = 0;
    //stbir_pixel_layout num_channels = STBIR_RGBA;
    //unsigned char* result = stbir_resize_uint8_linear(input_pixels, input_w, input_h, input_stride_in_bytes,
    //                                                  output_pixels, output_w, output_h, output_stride_in_bytes,
    //                                                  num_channels);
    //if (result != nullptr) {
    //    skNewImage = SkImages::RasterFromData(SkImageInfo::Make(SkISize::Make(output_w, output_h), skImage->imageInfo().colorInfo()), skData, rcDest.Width() * sizeof(uint32_t));
    //    if ((skNewImage->height() == rcDest.Height()) && (skNewImage->width() == rcDest.Width())) {
    //        return (skNewImage != nullptr);
    //    }
    //}
    //return false;
}
#endif //end of OpenCV


void DrawSkiaImage::DrawImage(SkCanvas* pSkCanvas,
                              const UiRect& rcDest,
                              const SkPoint& skPointOrg,
                              const sk_sp<SkImage>& skSrcImage,
                              const UiRect& rcSrc,
                              const SkPaint& skPaint,
                              const SkSamplingOptions& skSampling)
{
    if ((pSkCanvas == nullptr) || (skSrcImage == nullptr)) {
        return;
    }
    SkIRect rcSkDestI = { rcDest.left, rcDest.top, rcDest.right, rcDest.bottom };
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(skPointOrg);

    SkIRect rcSkSrcI = { rcSrc.left, rcSrc.top, rcSrc.right, rcSrc.bottom };
    SkRect rcSkSrc = SkRect::Make(rcSkSrcI);

    // Fast path: when drawing the entire source image, scaling is needed, and the canvas has no scale transform, use the "scaling result cache";
    // on cache hit, draw 1:1 to avoid repeated sampling in Skia every frame.
    // (Nine-patch/tiling use sub-regions and still take the original path; when the canvas is scaled, pre-scaling would be resampled again, so it is not used either)
    const int32_t nDestWidth = rcDest.Width();
    const int32_t nDestHeight = rcDest.Height();
    if ((nDestWidth > 0) && (nDestHeight > 0) &&
        (rcSrc.left == 0) && (rcSrc.top == 0) &&
        (rcSrc.right == skSrcImage->width()) && (rcSrc.bottom == skSrcImage->height()) &&
        ((nDestWidth != skSrcImage->width()) || (nDestHeight != skSrcImage->height())) &&
        ((int64_t)skSrcImage->width() * skSrcImage->height() >= kImageScaleCacheMinSrcPixels) &&
        ((int64_t)nDestWidth * nDestHeight * 4 <= (int64_t)kImageScaleCacheMaxEntryBytes) &&
        SkScalarIsInt(rcSkDest.fLeft) && SkScalarIsInt(rcSkDest.fTop) &&
        IsCanvasUnscaled(pSkCanvas) &&
        ImageScaleCache::Instance().IsEnabled()) {

        ImageScaleCacheKey cacheKey;
        cacheKey.nImageID = skSrcImage->uniqueID();
        cacheKey.nWidth = nDestWidth;
        cacheKey.nHeight = nDestHeight;
        cacheKey.nSamplingKey = MakeSamplingKey(skSampling);

        sk_sp<SkImage> skScaledImage = ImageScaleCache::Instance().Find(cacheKey);
        // Note: the first occurrence of a key is only recorded, not cached (one-off drawn content incurs no extra cost),
        //       and the cache is created only on the second occurrence; images drawn only once or on an animation's first pass still take the original path.
        if ((skScaledImage == nullptr) && ImageScaleCache::Instance().Admit(cacheKey)) {
            skScaledImage = CreateScaledSkImage(skSrcImage, nDestWidth, nDestHeight, skSampling);
            if (skScaledImage != nullptr) {
                ImageScaleCache::Instance().Insert(cacheKey, skScaledImage);
            }
        }
        if (skScaledImage != nullptr) {
            // Already scaled to the target size; draw 1:1 (paint Alpha/blend properties remain unchanged)
            const SkSamplingOptions blitSampling(SkFilterMode::kNearest, SkMipmapMode::kNone);
            pSkCanvas->drawImageRect(skScaledImage, rcSkDest, blitSampling, &skPaint);
            return;
        }
    }

    // Optionally pre-scale to the target size (OpenCV / stb_image implementations); on failure, leave scaling to Skia
    sk_sp<SkImage> skNewImage;
#ifdef DUI_HAVE_OPENCV
    const bool bResized = ResizeSkiaImageByOpenCV(skSrcImage, rcSrc, rcDest, skNewImage);
#else
    const bool bResized = ResizeSkiaImageByStbImage(skSrcImage, rcSrc, rcDest, skNewImage);
#endif
    if (bResized) {
        rcSkSrc.fRight = rcSkSrc.fLeft + skNewImage->width();
        rcSkSrc.fBottom = rcSkSrc.fTop + skNewImage->height();
        pSkCanvas->drawImageRect(skNewImage, rcSkSrc, rcSkDest, skSampling, &skPaint, SkCanvas::kStrict_SrcRectConstraint);
    }
    else {
        //PerformanceUtil statPerformance("Render_Skia::DrawSkiaImage::DrawImage drawImageRect(Skia Only)");
        pSkCanvas->drawImageRect(skSrcImage, rcSkSrc, rcSkDest, skSampling, &skPaint, SkCanvas::kStrict_SrcRectConstraint);
    }
}

void DrawSkiaImage::ClearImageScaleCache()
{
    ImageScaleCache::Instance().Clear();
}

size_t DrawSkiaImage::GetImageScaleCacheCount()
{
    return ImageScaleCache::Instance().GetEntryCount();
}

size_t DrawSkiaImage::GetImageScaleCacheHitCount()
{
    return ImageScaleCache::Instance().GetHitCount();
}

void DrawSkiaImage::EnableImageScaleCache(bool bEnable)
{
    ImageScaleCache::Instance().Enable(bEnable);
}

} // namespace ui

