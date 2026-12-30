#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/ImageUtil.h"
#include "dui/Image/Image_Svg.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Core/GlobalManager.h"
#include <cmath>
#include <cstring>
#include <list>

#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#if defined(__GNUC__) && !defined(__clang__)
    // This warning group is only supported by GCC; Clang reports an unknown group
    #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif

#pragma warning (push)
#pragma warning (disable: 4456 4244 4702)
    #define NANOSVG_IMPLEMENTATION
    #define NANOSVG_ALL_COLOR_KEYWORDS
    #include "third_party/svg/nanosvg.h"
    #define NANOSVGRAST_IMPLEMENTATION
    #include "third_party/svg/nanosvgrast.h"
#pragma warning (pop)

#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "modules/svg/include/SkSVGDOM.h"
#include "modules/svg/include/SkSVGRenderContext.h"
#include "include/core/SkStream.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui
{
/** Loads SVG images (NanoSvg)
*/
namespace NanoSvgDecoder
{
    class SvgDeleter
    {
    public:
        inline void operator()(NSVGimage* x) const { nsvgDelete(x); }
    };

    class RasterizerDeleter
    {
    public:
        inline void operator()(NSVGrasterizer* x) const { nsvgDeleteRasterizer(x); }
    };

    /** Gets the SVG image width and height (XML parsing only, no rendering, fast)
    */
    bool ImageSizeFromMemory(std::vector<uint8_t>& fileData, int32_t& nSvgImageWidth, int32_t& nSvgImageHeight)
    {
        ASSERT(!fileData.empty());
        if (fileData.empty()) {
            return false;
        }
        bool hasAppended = false;
        if (fileData.back() != '\0') {
            // Ensure the string is NUL-terminated to avoid out-of-bounds memory access
            fileData.push_back('\0');
            hasAppended = true;
        }
        char* pData = (char*)fileData.data();
        NSVGimage* svgData = nsvgParse(pData, "px", 96.0f);// When "px" is passed, the third parameter dpi has no effect.
        if (hasAppended) {
            fileData.pop_back();
        }

        std::unique_ptr<NSVGimage, SvgDeleter> svg((NSVGimage*)svgData);
        if (svg == nullptr) {
            // Parse failed (returns nullptr for invalid XML); avoid dereferencing a null pointer
            return false;
        }
        int width = (int)std::ceil(svg->width);
        int height = (int)std::ceil(svg->height);
        if (width <= 0 || height <= 0) {
            return false;
        }
        nSvgImageWidth = width;
        nSvgImageHeight = height;
        return true;
    }
}

/** Implementation of the SVG vector image interface
*/
class SvgImageImpl : public ISvgImage
{
public:
    virtual ~SvgImageImpl() override = default;

    /** Gets image width
    */
    virtual uint32_t GetWidth() const override { return m_nImageWidth; }

    /** Gets image height
    */
    virtual uint32_t GetHeight() const override { return m_nImageHeight; }

    /** Scale factor of the originally loaded image width and height (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override { return m_fImageSizeScale; }

    /** Gets a bitmap of the specified size with vector scaling
    * @param [in] szImageSize Width (cx) and height (cy) of the requested image
    * @param [in] svgReplaceColorCallback Callback for replacing colors in SVG format
    */
    virtual std::shared_ptr<IBitmap> GetBitmap(const UiSize& szImageSize, SvgReplaceColorCallbackFunction svgReplaceColorCallback) override
    {
        uint32_t nImageWidth = szImageSize.cx > 0 ? (uint32_t)szImageSize.cx : m_nImageWidth;
        uint32_t nImageHeight = szImageSize.cy > 0 ? (uint32_t)szImageSize.cy : m_nImageHeight;
        ASSERT((nImageWidth > 0) && (nImageHeight > 0));
        if ((nImageWidth == 0) || (nImageHeight == 0)) {
            return nullptr;
        }
        // Clamp the rasterization size to the load limits (scale down proportionally when over the limit rather than rejecting)
        ScaleImageSizeToLimit(m_loadLimits, nImageWidth, nImageHeight);

        // Check whether color values changed; if so, the image must be regenerated
        if (!m_svgReplaceTextList.empty() && !m_svgText.empty()) {
            SvgReplaceColorCallbackFunction replaceColorCallback = svgReplaceColorCallback;
            if (replaceColorCallback == nullptr) {
                replaceColorCallback = m_svgReplaceColorCallback;
            }
            if (CheckReplacedSvgColorChanged(replaceColorCallback, m_svgReplaceTextList)) {
                std::string svgText = SvgImageImpl::GetReplacedSvgText(m_svgText, m_svgReplaceTextList, nullptr);
                std::unique_ptr<SkMemoryStream> spMemStream = SkMemoryStream::MakeCopy(svgText.data(), svgText.size());
                uint32_t nLoadedImageWidth = 0;
                uint32_t nLoadedImageHeight = 0;
                float fImageSizeScale = m_fImageSizeScale;
                sk_sp<SkSVGDOM> svgDom = SvgImageImpl::LoadSvgImage(spMemStream.get(), fImageSizeScale, false,
                                                                    nLoadedImageWidth, nLoadedImageHeight);
                // Clamp the size to the load limits, consistent with the comparison rule for m_nImageWidth/m_nImageHeight
                ScaleImageSizeToLimit(m_loadLimits, nLoadedImageWidth, nLoadedImageHeight);
                ASSERT(svgDom != nullptr);
                ASSERT(nLoadedImageWidth == m_nImageWidth);
                ASSERT(nLoadedImageHeight == m_nImageHeight);
                if ((svgDom != nullptr) && (nLoadedImageWidth == m_nImageWidth) && (nLoadedImageHeight == m_nImageHeight)) {
                    // Reload succeeded
                    m_svgDom = svgDom;
                    m_cachedBitmaps.clear();
                }
            }
        }

        // Look up the cached bitmap: support a few caches of different sizes to avoid repeatedly re-rasterizing the same SVG when drawing at alternating sizes
        for (std::list<CachedBitmap>::iterator it = m_cachedBitmaps.begin(); it != m_cachedBitmaps.end(); ++it) {
            if ((it->nWidth == nImageWidth) && (it->nHeight == nImageHeight) && (it->pBitmap != nullptr)) {
                std::shared_ptr<IBitmap> pCachedBitmap = it->pBitmap;
                if (it != m_cachedBitmaps.begin()) {
                    // LRU: move the most recently used cache entry to the front of the list
                    m_cachedBitmaps.splice(m_cachedBitmaps.begin(), m_cachedBitmaps, it);
                }
                return pCachedBitmap;
            }
        }

        ASSERT(m_svgDom != nullptr);
        if (m_svgDom == nullptr) {
            return nullptr;
        }

        // Generate the bitmap with vector scaling
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory == nullptr) {
            return nullptr;
        }
        std::shared_ptr<IBitmap> pBitmap(pRenderFactory->CreateBitmap());
        ASSERT(pBitmap != nullptr);
        if (pBitmap == nullptr) {
            return nullptr;
        }

        SkBitmap skBitmap;
#ifdef DUI_BUILD_FOR_WIN
        SkImageInfo info = SkImageInfo::Make((int32_t)nImageWidth, (int32_t)nImageHeight, SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType);
#else
        SkImageInfo info = SkImageInfo::Make((int32_t)nImageWidth, (int32_t)nImageHeight, SkColorType::kRGBA_8888_SkColorType, SkAlphaType::kPremul_SkAlphaType);
#endif
        skBitmap.allocPixels(info);
        SkCanvas canvas(skBitmap);

        // Set the container size to match the image size (the image size is after DPI scaling)
        m_svgDom->getRoot()->setWidth(SkSVGLength((SkScalar)nImageWidth, SkSVGLength::Unit::kPX));
        m_svgDom->getRoot()->setHeight(SkSVGLength((SkScalar)nImageHeight, SkSVGLength::Unit::kPX));
        m_svgDom->setContainerSize(SkSize::Make(SkISize::Make((int32_t)nImageWidth, (int32_t)nImageHeight)));

        // Render to the bitmap
        m_svgDom->render(&canvas);
        if (!pBitmap->Init(nImageWidth, nImageHeight, skBitmap.getPixels())) {
            pBitmap.reset();
        }
        if (pBitmap != nullptr) {
            // Record the cached bitmap to avoid regenerating it on every draw
            CachedBitmap cachedBitmap;
            cachedBitmap.nWidth = nImageWidth;
            cachedBitmap.nHeight = nImageHeight;
            cachedBitmap.pBitmap = pBitmap;
            m_cachedBitmaps.push_front(cachedBitmap);
            while (m_cachedBitmaps.size() > kMaxCachedBitmapCount) {
                m_cachedBitmaps.pop_back();
            }
        }
        return pBitmap;
    }

public:
    // Content to replace in the SVG source (colors, etc.)
    struct SvgReplaceText
    {
        std::string srcText;   // Source string
        std::string destText;  // Destination string
        bool bColor;        // Whether this is a color value
        std::string colorName;  // Color name (used when bColor is true)
        UiColor colorValue; // Color value (used when bColor is true)
    };

    // Builds the list of replacement texts
    static void CreateSvgReplaceTextList(SvgReplaceColorCallbackFunction svgReplaceColorCallback,
                                         const std::string& strSvgReplaceColor,
                                         std::vector<SvgImageImpl::SvgReplaceText>& svgReplaceTextList)
    {
        svgReplaceTextList.clear();
        if (strSvgReplaceColor.empty() || (svgReplaceColorCallback == nullptr)) {
            return;
        }
        std::string svgReplaceColor = StringConvert::TToUTF8(strSvgReplaceColor);
        std::vector<std::string> colorsList = StringUtil::Split(svgReplaceColor, ";");
        for (std::string colorPair : colorsList) {
            StringUtil::Trim(colorPair);
            std::vector<std::string> colors = StringUtil::Split(colorPair, "|");
            if (colors.size() == 2) {
                std::string srcColor = *colors.begin();
                std::string destColor = *colors.rbegin();

                StringUtil::Trim(srcColor);
                StringUtil::Trim(destColor);

                ASSERT(!srcColor.empty() && !destColor.empty());
                if (!srcColor.empty() && !destColor.empty()) {
                    std::string colorName = StringConvert::UTF8ToT(destColor);
                    UiColor colorValue = svgReplaceColorCallback(colorName);
                    if (!colorValue.IsEmpty()) {
                        // Color value
                        SvgImageImpl::SvgReplaceText replaceText;
                        replaceText.srcText = srcColor;
                        replaceText.destText = destColor;
                        replaceText.bColor = true;
                        replaceText.colorName = colorName;
                        replaceText.colorValue = colorValue;
                        svgReplaceTextList.emplace_back(std::move(replaceText));
                    }
                    else {
                        // Non-color value
                        SvgImageImpl::SvgReplaceText replaceText;
                        replaceText.srcText = srcColor;
                        replaceText.destText = destColor;
                        replaceText.bColor = false;
                        svgReplaceTextList.emplace_back(std::move(replaceText));
                    }
                }
            }
        }
    }

    // Generates the SVG source text after replacing text (colors)
    static std::string GetReplacedSvgText(std::string svgText, std::vector<SvgReplaceText>& svgReplaceTextList, bool* pExecReplaced)
    {
        for (const SvgReplaceText& replaceText : svgReplaceTextList) {
            if (replaceText.bColor) {
                // Color value: replace with the target color value in rgba(r,g,b,a) format, e.g. fill="rgba(181,181,181,0.5)"
                std::string rgbaColor = StringUtil::Printf("rgba(%d,%d,%d,%.02f)",
                                                        (int32_t)replaceText.colorValue.GetR(),
                                                        (int32_t)replaceText.colorValue.GetG(),
                                                        (int32_t)replaceText.colorValue.GetB(),
                                                        (float)replaceText.colorValue.GetA() / 255.0f);
                if (replaceText.srcText != rgbaColor) {
                    StringUtil::ReplaceAll(replaceText.srcText, rgbaColor, svgText);
                    if (pExecReplaced) {
                        *pExecReplaced = true;
                    }
                }                
            }
            else {
                // Non-color value: replace directly
                if (replaceText.srcText != replaceText.destText) {
                    StringUtil::ReplaceAll(replaceText.srcText, replaceText.destText, svgText);
                    if (pExecReplaced) {
                        *pExecReplaced = true;
                    }
                }                
            }
        }
        return svgText;
    }

    /** Checks whether replaced color values changed; if so, the SVG image must be reloaded
    * @return Returns true if changed, false if unchanged
    */
    static bool CheckReplacedSvgColorChanged(SvgReplaceColorCallbackFunction svgReplaceColorCallback,
                                             std::vector<SvgReplaceText>& svgReplaceTextList)
    {
        if (svgReplaceColorCallback == nullptr) {
            return false;
        }
        bool bColorChanged = false;
        for (SvgReplaceText& replaceText : svgReplaceTextList) {
            if (replaceText.bColor) {
                std::string colorName = StringConvert::UTF8ToT(replaceText.destText);
                UiColor colorValue = svgReplaceColorCallback(colorName);
                if (!colorValue.IsEmpty() && colorValue != replaceText.colorValue) {
                    // Update the color value (usually changes only when the theme changes)
                    replaceText.colorValue = colorValue;
                    bColorChanged = true;
                    break;
                }
            }
        }
        return bColorChanged;
    }

    /** Loads an SVG image
    */
    static sk_sp<SkSVGDOM> LoadSvgImage(SkMemoryStream* spMemStream, float fImageSizeScale, bool bAssertEnabled,
                                        uint32_t& nImageWidth, uint32_t& nImageHeight)
    {
        ASSERT(spMemStream != nullptr);
        if (spMemStream == nullptr) {
            return nullptr;
        }
        sk_sp<SkSVGDOM> svgDom = SkSVGDOM::MakeFromStream(*spMemStream);
        if (bAssertEnabled) {
            ASSERT(svgDom != nullptr);
        }
        if (svgDom == nullptr) {
            return nullptr;
        }
        if (bAssertEnabled) {
            ASSERT(svgDom->getRoot() != nullptr);
        }
        if (svgDom->getRoot() == nullptr) {
            return nullptr;
        }
        SkSize svgSize = svgDom->getRoot()->intrinsicSize(SkSVGLengthContext(SkSize::Make(0, 0)));
        int32_t nSvgImageWidth = int32_t(std::ceil(svgSize.width()));
        int32_t nSvgImageHeight = int32_t(std::ceil(svgSize.height()));
        if ((nSvgImageWidth < 1) || (nSvgImageHeight < 1)) {
            auto viewBox = svgDom->getRoot()->getViewBox();
            if (viewBox.has_value()) {
                nSvgImageWidth = int32_t(std::ceil(viewBox->width()));
                nSvgImageHeight = int32_t(std::ceil(viewBox->height()));
            }
        }
        else {
            // If viewBox does not exist, set one; otherwise scaling the image misbehaves (keep this logic consistent with NanoSvg)
            auto viewBox = svgDom->getRoot()->getViewBox();
            if (!viewBox.has_value()) {
                svgDom->getRoot()->setViewBox(SkRect::MakeIWH(nSvgImageWidth, nSvgImageHeight));
            }
        }
        if ((nSvgImageWidth < 1) || (nSvgImageHeight < 1)) {
            // If the image does not directly define width and height, use NanoSvg to compute the image width and height (Skia's SVG wrapper does not provide this)
            const void* pData = spMemStream->getMemoryBase();
            const size_t nDataLen = spMemStream->getLength();
            if ((pData != nullptr) && (nDataLen > 0)) {
                std::vector<uint8_t> fileData;
                fileData.resize(nDataLen);
                memcpy(fileData.data(), pData, nDataLen);
                if (!NanoSvgDecoder::ImageSizeFromMemory(fileData, nSvgImageWidth, nSvgImageHeight)) {
                    if (bAssertEnabled) {
                        ASSERT(0);
                    }
                }
            }            
        }
        ASSERT((nSvgImageWidth > 0) && (nSvgImageHeight > 0));
        if ((nSvgImageWidth < 1) || (nSvgImageHeight < 1)) {
            return nullptr;
        }

        // Calculate the scaled size
        nImageWidth = ImageUtil::GetScaledImageSize((uint32_t)nSvgImageWidth, fImageSizeScale);
        nImageHeight = ImageUtil::GetScaledImageSize((uint32_t)nSvgImageHeight, fImageSizeScale);
        ASSERT((nImageWidth > 0) && (nImageHeight > 0));
        if ((nImageWidth < 1) || (nImageHeight < 1)) {
            return nullptr;
        }
        return svgDom;
    }

public:
    // Width
    uint32_t m_nImageWidth = 0;

    // Height
    uint32_t m_nImageHeight = 0;

    // Scale factor
    float m_fImageSizeScale = IMAGE_SIZE_SCALE_NONE;

    // Image load limits (used to clamp rasterization size and prevent decompression bombs)
    ImageLoadLimits m_loadLimits;

public:
    // SVG source text
    std::string m_svgText;

    // Content to replace in the SVG source (colors, etc.)
    std::vector<SvgReplaceText> m_svgReplaceTextList;

    // Callback for replacing SVG format color value arguments
    SvgReplaceColorCallbackFunction m_svgReplaceColorCallback;

    //SVG DOM
    sk_sp<SkSVGDOM> m_svgDom;

private:
    // Cache bitmap capacity: allows the same SVG to be reused at a few different sizes, avoiding repeated rasterization when a single cache entry is alternately overwritten by different sizes
    static constexpr size_t kMaxCachedBitmapCount = 3;

    // Cached bitmap information
    struct CachedBitmap
    {
        // Bitmap width
        uint32_t nWidth = 0;

        // Bitmap height
        uint32_t nHeight = 0;

        // Cached bitmap
        std::shared_ptr<IBitmap> pBitmap;
    };

    // Cached bitmap list: head is the most recently used bitmap, tail is the least recently used
    std::list<CachedBitmap> m_cachedBitmaps;
};

ImageDecoder_SVG::ImageDecoder_SVG()
{
}

ImageDecoder_SVG::~ImageDecoder_SVG()
{
}

std::string ImageDecoder_SVG::GetFormatName() const
{
    return "SVG";
}

bool ImageDecoder_SVG::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "SVG") {
        return true;
    }
    return false;
}

bool ImageDecoder_SVG::CanDecode(const uint8_t* data, size_t dataLen) const
{
    // SVG is an XML format; check whether it starts with <?xml or <svg
    if ((data == nullptr) || (dataLen < 8)) {
        return false;
    }
    // Only compare the first few characters to avoid copying the whole file into a string
    return (memcmp(data, "<?xml", 5) == 0) || (memcmp(data, "<svg", 4) == 0);
}

std::unique_ptr<IImage> ImageDecoder_SVG::LoadImageData(const ImageDecodeParam& decodeParam)
{
    std::vector<uint8_t> fileData;
    if ((decodeParam.m_pFileData != nullptr) && !decodeParam.m_pFileData->empty()) {
        fileData = *decodeParam.m_pFileData;
    }
    else if (!decodeParam.m_imageFilePath.IsEmpty()){
        FileUtil::ReadFileData(decodeParam.m_imageFilePath, fileData);
        if (decodeParam.m_bAssertEnabled) {
            ASSERT(!fileData.empty());
        }        
        if (fileData.empty()) {
            return nullptr;
        }
    }
    else {
        ASSERT(0);
        return nullptr;
    }

    // When there is text to replace in the SVG, record the SVG source and replacement rules
    std::vector<SvgImageImpl::SvgReplaceText> svgReplaceTextList;
    SvgImageImpl::CreateSvgReplaceTextList(decodeParam.m_svgReplaceColorCallback,
                                           decodeParam.m_svgReplaceColors,
                                           svgReplaceTextList);

    std::unique_ptr<SkMemoryStream> spMemStream;
    if (svgReplaceTextList.empty()) {
        spMemStream = SkMemoryStream::MakeCopy(fileData.data(), fileData.size());
    }
    else {
        // Replace text
        bool bExecReplaced = false;
        std::string svgText((const std::string::value_type*)fileData.data(), fileData.size());
        std::string newSvgText = SvgImageImpl::GetReplacedSvgText(svgText, svgReplaceTextList, &bExecReplaced);
        if (decodeParam.m_bAssertEnabled && bExecReplaced) {
            ASSERT(newSvgText != svgText);
        }
        if (newSvgText == svgText) {
            // No replacement happened (configuration error)
            svgReplaceTextList.clear();
        }
        spMemStream = SkMemoryStream::MakeCopy(newSvgText.data(), newSvgText.size());
    }

    uint32_t nImageWidth = 0;
    uint32_t nImageHeight = 0;
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    sk_sp<SkSVGDOM> svgDom = SvgImageImpl::LoadSvgImage(spMemStream.get(), fImageSizeScale, decodeParam.m_bAssertEnabled,
                                                        nImageWidth, nImageHeight);
    if (svgDom == nullptr) {
        return nullptr;
    }
    // Clamp the SVG intrinsic size to the load limits (scale down proportionally when over the limit rather than rejecting)
    ScaleImageSizeToLimit(decodeParam.m_loadLimits, nImageWidth, nImageHeight);

    SvgImageImpl* pSvgImageImpl = new SvgImageImpl;
    std::shared_ptr<ISvgImage> pSvgImage(pSvgImageImpl);
    pSvgImageImpl->m_nImageWidth = nImageWidth;
    pSvgImageImpl->m_nImageHeight = nImageHeight;
    pSvgImageImpl->m_fImageSizeScale = fImageSizeScale;
    pSvgImageImpl->m_loadLimits = decodeParam.m_loadLimits;
    pSvgImageImpl->m_svgDom = svgDom;

    // Save the source data that needs replacement
    pSvgImageImpl->m_svgReplaceTextList.swap(svgReplaceTextList);
    pSvgImageImpl->m_svgReplaceColorCallback = decodeParam.m_svgReplaceColorCallback;
    if (!pSvgImageImpl->m_svgReplaceTextList.empty()) {
        std::string svgText((const std::string::value_type*)fileData.data(), fileData.size());
        pSvgImageImpl->m_svgText.swap(svgText);
    }

    std::unique_ptr<IImage> pImage = Image_Svg::MakeImage(pSvgImage);
    return pImage;
}

} //namespace ui
