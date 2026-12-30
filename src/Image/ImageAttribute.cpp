#include "dui/Image/ImageAttribute.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/LogUtil.h"

namespace ui 
{
ImageAttribute::ImageAttribute()
{
    Init();
}

ImageAttribute::ImageAttribute(const ImageAttribute& r)
{
    Init();
    *this = r;
}

ImageAttribute& ImageAttribute::operator=(const ImageAttribute& r)
{
    if (&r == this) {
        return *this;
    }

    m_sImageString = r.m_sImageString;
    m_sImagePath = r.m_sImagePath;
    m_sImageName = r.m_sImageName;
    m_srcWidth = r.m_srcWidth;
    m_srcHeight = r.m_srcHeight;

    m_bImageDpiScaleEnabled = r.m_bImageDpiScaleEnabled;
    m_bDestDpiScaleEnabled = r.m_bDestDpiScaleEnabled;
    m_rcMarginScale = r.m_rcMarginScale;

    m_hAlign = r.m_hAlign;
    m_vAlign = r.m_vAlign;
    m_svgReplaceColors = r.m_svgReplaceColors;

    m_nAlpha = r.m_nAlpha;
    m_bWindowShadowMode = r.m_bWindowShadowMode;
    m_bAutoPlay = r.m_bAutoPlay;
    m_bAsyncLoad = r.m_bAsyncLoad;
    m_nPlayCount = r.m_nPlayCount;
    m_nIconSize = r.m_nIconSize;
    m_bIconAsAnimation = r.m_bIconAsAnimation;
    m_nIconFrameDelayMs = r.m_nIconFrameDelayMs;
    m_fPagMaxFrameRate = r.m_fPagMaxFrameRate;
    m_bPaintEnabled = r.m_bPaintEnabled;
    m_bAssertEnabled = r.m_bAssertEnabled;
    m_bAdaptiveDestRect = r.m_bAdaptiveDestRect;

    if (r.m_pTiledDrawParam != nullptr) {
        if (m_pTiledDrawParam == nullptr) {
            m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
        }
        *m_pTiledDrawParam = *r.m_pTiledDrawParam;
    }
    else {
        m_pTiledDrawParam.reset();
    }

    m_rcDest = r.m_rcDest ? std::make_unique<UiRect>(*r.m_rcDest) : nullptr;
    m_rcMargin = r.m_rcMargin ? std::make_unique<UiMargin16>(*r.m_rcMargin) : nullptr;
    m_rcSource = r.m_rcSource ? std::make_unique<UiRect>(*r.m_rcSource) : nullptr;
    m_rcCorner = r.m_rcCorner ? std::make_unique<UiRect>(*r.m_rcCorner) : nullptr;

    return *this;
}

void ImageAttribute::Init()
{
    m_sImageString.clear();
    m_sImagePath.clear();
    m_sImageName.clear();
    m_srcWidth.clear();
    m_srcHeight.clear();

    m_bImageDpiScaleEnabled = true;
    m_bDestDpiScaleEnabled = true;
    m_rcMarginScale = 0;

    m_hAlign.clear();
    m_vAlign.clear();
    m_svgReplaceColors.clear();

    m_nAlpha = 0xFF;
    m_bWindowShadowMode = false;
    m_bAutoPlay = true;
    m_bAsyncLoad = GlobalManager::Instance().Image().IsImageAsyncLoad();
    m_nPlayCount = -1;    
    m_nIconSize = 0;
    m_bIconAsAnimation = false;
    m_nIconFrameDelayMs = 1000;
    m_fPagMaxFrameRate = 30.0f;
    m_bPaintEnabled = true;
    m_bAssertEnabled = true;
    m_bAdaptiveDestRect = false;
    m_pTiledDrawParam.reset();

    m_rcDest.reset();
    m_rcSource.reset();
    m_rcMargin.reset();
    m_rcCorner.reset();
    m_rcMarginScale = 0;
}

ImageAttribute::~ImageAttribute()
{
    m_pTiledDrawParam.reset();
}

void ImageAttribute::InitByImageString(const std::string& strImageString, const DpiManager& dpi)
{
    Init();
    m_sImageString = strImageString;
    m_sImagePath = strImageString;
    ModifyAttribute(strImageString, dpi);
}

void ImageAttribute::ModifyAttribute(const std::string& strImageString, const DpiManager& dpi)
{
    // Note: The image attribute documentation (docs/Global.md) describes each attribute in detail
    if (strImageString.find('=') == std::string::npos) {
        // No equals sign means there are no attributes; return directly
        return;
    }
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(strImageString, attributeList);

    ImageAttribute& imageAttribute = *this;
    // Note: DPI-related switches are reset to defaults only in Init(); do not reset them here, otherwise some property updates would overwrite previously set dpi_scale/dest_scale
    for (const auto& attribute : attributeList) {
        const std::string& name = attribute.first;
        const std::string& value = attribute.second;
        if (name.empty() || value.empty()) {
            continue;
        }
        if (name == "file" || name == "res") {
            // Image resource file name; loads the image resource according to this setting
            imageAttribute.m_sImagePath = value;
        }
        else if (name == "name") {
            // Image resource name
            imageAttribute.m_sImageName = value;
        }
        else if (name == "width") {
            // Set the image width; can enlarge or shrink the image: pixels or percentage %, e.g., 300 or 30%
            imageAttribute.m_srcWidth = value;
        }
        else if (name == "height") {
            // Set the image height; can enlarge or shrink the image: pixels or percentage %, e.g., 200 or 30%
            imageAttribute.m_srcHeight = value;
        }
        else if ((name == "src") || (name == "source")) {
            // Image source region setting: can be used to include only part of the source image (for example, combining all button state images into one large image for easier resource management)
            if (imageAttribute.m_rcSource == nullptr) {
                imageAttribute.m_rcSource = std::make_unique<UiRect>();
            }
            AttributeUtil::ParseRectValue(value.c_str(), *imageAttribute.m_rcSource);
            imageAttribute.m_rcSource->left = std::max(imageAttribute.m_rcSource->left, 0);
            imageAttribute.m_rcSource->top = std::max(imageAttribute.m_rcSource->top, 0);
        }
        else if (name == "corner") {
            // Image corner attributes; if set, the image is drawn using nine-slice drawing:
            //    The four corners do not stretch the image, the four edges stretch partially, and the center either stretches or tiles according to xtiled/ytiled
            if (imageAttribute.m_rcCorner == nullptr) {
                imageAttribute.m_rcCorner = std::make_unique<UiRect>();
            }
            // The 4 corner values are independent insets for each edge (e.g., corner='28,20,22,22' means left 28, top 20,
            // right 22, bottom 22). Do not validate as a normal rectangle with "right - left >= 0",
            // otherwise asymmetric nine-slice images (such as a window shadow with 8 extra pixels on the arrow side) would trigger an assertion
            AttributeUtil::ParseRectValue(value.c_str(), *imageAttribute.m_rcCorner, false);
            imageAttribute.m_rcCorner->left = std::max(imageAttribute.m_rcCorner->left, 0);
            imageAttribute.m_rcCorner->top = std::max(imageAttribute.m_rcCorner->top, 0);
            imageAttribute.m_rcCorner->right = std::max(imageAttribute.m_rcCorner->right, 0);
            imageAttribute.m_rcCorner->bottom = std::max(imageAttribute.m_rcCorner->bottom, 0);
        }
        else if (name == "window_shadow_mode") {
            // When using nine-slice drawing, do not draw the center part (e.g., a window shadow only needs the border, not the center)
            imageAttribute.m_bWindowShadowMode = (value == "true");
        }
        else if ((name == "dpi_scale") || (name == "dpiscale")) {
            // Scale the image size according to DPI when loading the image
            imageAttribute.m_bImageDpiScaleEnabled = (value == "true");
        }
        else if ((name == "dest_scale") || (name == "destscale")) {
            // When loading, scale the image for the dest attribute according to DPI; only effective when dest is set (affects the dest attribute)
            // When painting (internal use), controls whether the dest attribute is DPI-scaled
            imageAttribute.m_bDestDpiScaleEnabled = (value == "true");
        }
        else if (name == "dest") {
            // Set the destination region, which is relative to the owning control's Rect area
            if (!value.empty()) {
                if (imageAttribute.m_rcDest == nullptr) {
                    imageAttribute.m_rcDest = std::make_unique<UiRect>();
                }
                UiRect& rect = *imageAttribute.m_rcDest;
                std::string::value_type* pstr = nullptr;
                rect.left = StringUtil::StringToInt32(value.c_str(), &pstr, 10); ASSERT(pstr);
                AttributeUtil::SkipSepChar(pstr);
                if (*pstr != '\0') {
                    rect.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
                    AttributeUtil::SkipSepChar(pstr);
                }
                if (*pstr != '\0') {
                    rect.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
                    AttributeUtil::SkipSepChar(pstr);
                }
                if (*pstr != '\0') {
                    rect.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
                }
            }
        }
        else if ((name == "margin" || (name == "padding"))) {
            // Set the image margin within the destination region (old name "padding", kept for compatibility)
            UiMargin margin;
            AttributeUtil::ParseMarginValue(value.c_str(), margin);
            imageAttribute.SetImageMargin(margin, true, dpi);
        }
        else if (name == "halign") {
            // Set the horizontal alignment within the destination region
            ASSERT((value == "left") || (value == "center") || (value == "right"));
            if ((value == "left") || (value == "center") || (value == "right")) {
                imageAttribute.m_hAlign = value;
            }
        }
        else if (name == "valign") {
            // Set the vertical alignment within the destination region
            ASSERT((value == "top") || (value == "center") || (value == "bottom"));
            if ((value == "top") || (value == "center") || (value == "bottom")) {
                imageAttribute.m_vAlign = value;
            }
        }
        else if ((name == "fade") || (name == "alpha")) {
            // Image opacity (range: 0-255; clamped when out of range to avoid uint8_t overflow)
            int32_t nFade = StringUtil::StringToInt32(value);
            if (nFade < 0) {
                nFade = 0;
            }
            else if (nFade > 0xFF) {
                nFade = 0xFF;
            }
            imageAttribute.m_nAlpha = (uint8_t)nFade;
        }
        else if (name == "xtiled") {
            // Tile horizontally
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_bTiledX = (value == "true");
        }
        else if ((name == "full_xtiled") || (name == "fullxtiled")) {
            // When tiling horizontally, ensure the entire image is drawn
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_bFullTiledX = (value == "true");
        }
        else if (name == "ytiled") {
            // Tile vertically
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_bTiledY = (value == "true");
        }
        else if ((name == "full_ytiled") || (name == "fullytiled")) {
            // When tiling vertically, ensure the entire image is drawn
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_bFullTiledY = (value == "true");
        }
        else if ((name == "tiled_margin") || (name == "tiledmargin")) {
            // Spacing between tiled images when tiling, for both horizontal and vertical tiling
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_nTiledMarginX = StringUtil::StringToInt32(value);
            imageAttribute.m_pTiledDrawParam->m_nTiledMarginY = imageAttribute.m_pTiledDrawParam->m_nTiledMarginX;
        }
        else if (name == "tiled_margin_x") {
            // Spacing between tiled images when tiling horizontally
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_nTiledMarginX = StringUtil::StringToInt32(value);
        }
        else if (name == "tiled_margin_y") {
            // Spacing between tiled images when tiling vertically
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            imageAttribute.m_pTiledDrawParam->m_nTiledMarginY = StringUtil::StringToInt32(value);
        }
        else if (name == "tiled_padding") {
            if (m_pTiledDrawParam == nullptr) {
                m_pTiledDrawParam = std::make_unique<TiledDrawParam>();
            }
            UiPadding rcPadding;
            AttributeUtil::ParsePaddingValue(value.c_str(), rcPadding);
            m_pTiledDrawParam->m_rcTiledPadding = rcPadding;
        }
        else if ((name == "icon_size") || (name == "iconsize")) {
            // Specify the image size when loading an ICO file (only effective for ICO files)
            const int32_t nIconSize = StringUtil::StringToInt32(value);
            imageAttribute.m_nIconSize = nIconSize > 0 ? (uint32_t)nIconSize : 0;
        }
        else if (name == "icon_as_animation") {
            // For ICO files, specifies whether to load as a multi-frame image (displayed as an animation)
            imageAttribute.m_bIconAsAnimation = (value == "true");
        }
        else if (name == "icon_frame_delay") {
            // For ICO files loaded as multi-frame images, the time interval per frame in milliseconds
            imageAttribute.m_nIconFrameDelayMs = StringUtil::StringToInt32(value);
            if (imageAttribute.m_nIconFrameDelayMs <= 0) {
                imageAttribute.m_nIconFrameDelayMs = 1000;
            }
        }
        else if (name == "pag_max_frame_rate") {
            // For PAG files, specifies the animation frame rate; defaults to 30.0f
            // Note: decimals are allowed here (e.g., 12.5); only invalid values (negative or non-numeric) are ignored to avoid decoding errors
            const double fFrameRate = StringUtil::StringToDouble(value);
            if (fFrameRate >= 0.0) {
                imageAttribute.m_fPagMaxFrameRate = (float)fFrameRate;
            }
        }
        else if ((name == "play_count") || (name == "playcount")) {
            // For animated images, the value meanings are:
            //  -1: Play continuously
            //  0 : No valid play count; use the image's default value
            // > 0: Specific play count; stops playing after reaching it
            imageAttribute.m_nPlayCount = StringUtil::StringToInt32(value);
            if (imageAttribute.m_nPlayCount < 0) {
                imageAttribute.m_nPlayCount = -1;
            }
        }
        else if (name == "auto_play") {
            // For animated images, whether to play automatically
            imageAttribute.m_bAutoPlay = (value == "true");
        }
        else if (name == "async_load") {
            // Whether the image supports asynchronous loading (loading image data on a worker thread to avoid stalling the UI)
            imageAttribute.m_bAsyncLoad = (value == "true");
        }
        else if (name == "adaptive_dest_rect") {
            // Automatically fit the destination region (scale the image proportionally)
            imageAttribute.m_bAdaptiveDestRect = (value == "true");
        }
        else if (name == "svg_replace_colors") {
            // Color replacement parameters for SVG format: replaces color A with color B, avoiding the need for a separate SVG file per color theme; one SVG is enough with this feature.
            // Usage example: "#B5B5B5|color_gray_light" replaces "#B5B5B5" with "color_gray_light", which is defined in global.xml.
            // If multiple color replacements are needed, separate them with semicolons, e.g.: "#B5B5B5|color_gray_light;#B2B2B2|color_gray_dark".
            // When the target is not a color value, this feature performs string replacement.
            imageAttribute.m_svgReplaceColors = value;
        }
        else if (name == "assert") {
            // Assertion setting for image load failures (enabled in debug builds to diagnose image loading errors, especially failures caused by invalid image data)
            imageAttribute.m_bAssertEnabled = (value == "true");
        }
        else {
            // Unknown attribute: log output (also active in Release builds) to help spot attribute name typos in configuration files
            std::string log("ImageAttribute::ModifyAttribute: unknown attribute, image name: ");
            log += imageAttribute.m_sImageName.c_str();
            log += ", attribute: ";
            log += name;
            log += "=";
            log += value;
            LogUtil::OutputLine(log);
            ASSERT(!"ImageAttribute::ModifyAttribute: fount unknown attribute!");
        }
    }
}

bool ImageAttribute::IsAssertEnabled() const
{
    return m_bAssertEnabled;
}

std::string ImageAttribute::GetImageName() const
{
    return m_sImageName.c_str();
}

bool ImageAttribute::HasValidImageRect(const UiRect& rcDest)
{
    if (rcDest.IsZero() || rcDest.IsEmpty()) {
        return false;
    }
    if ((rcDest.Width() > 0) && (rcDest.Height() > 0)) {
        return true;
    }
    return false;
}

UiRect ImageAttribute::GetImageSourceRect() const
{
    UiRect rc;
    if (m_rcSource != nullptr) {
        rc = *m_rcSource;
    }
    return rc;
}

UiRect ImageAttribute::GetImageDestRect(int32_t imageWidth, int32_t imageHeight, const DpiManager& dpi) const
{
    UiRect rc;
    if (m_rcDest != nullptr) {
        rc = *m_rcDest;
        if (m_bDestDpiScaleEnabled) {
            // rcDest should be DPI-scaled
            dpi.ScaleRect(rc);
        }
        // If the region is not fully specified, calculate it automatically (left/top may be set without right/bottom)
        if (rc.right <= rc.left) {
            if (imageWidth > 0) {
                rc.right = rc.left + imageWidth;
            }
        }
        if (rc.bottom <= rc.top) {
            if (imageHeight > 0) {
                rc.bottom = rc.top + imageHeight;
            }
        }
    }
    return rc;
}

bool ImageAttribute::HasDestRect() const
{
    return m_rcDest != nullptr;
}

UiMargin ImageAttribute::GetImageMargin(const DpiManager& dpi) const
{
    UiMargin rc;
    if (m_rcMargin != nullptr) {
        rc = UiMargin(m_rcMargin->left, m_rcMargin->top, m_rcMargin->right, m_rcMargin->bottom);
        if (m_rcMarginScale != dpi.GetDisplayScaleFactor()) {
            rc = dpi.GetScaleMargin(rc, m_rcMarginScale);
        }
    }
    return rc;
}

void ImageAttribute::SetImageMargin(const UiMargin& newMargin, bool bNeedDpiScale, const DpiManager& dpi)
{
    UiMargin rcMarginDpi = newMargin;
    if (bNeedDpiScale) {
        dpi.ScaleMargin(rcMarginDpi);
    }
    if (m_rcMargin == nullptr) {
        m_rcMargin = std::make_unique<UiMargin16>();
    }
    m_rcMargin->left = TruncateToUInt16(rcMarginDpi.left);
    m_rcMargin->top = TruncateToUInt16(rcMarginDpi.top);
    m_rcMargin->right = TruncateToUInt16(rcMarginDpi.right);
    m_rcMargin->bottom = TruncateToUInt16(rcMarginDpi.bottom);
    m_rcMarginScale = TruncateToUInt16(dpi.GetDisplayScaleFactor());
}

bool ImageAttribute::IsTiledDraw() const
{
    if (m_pTiledDrawParam != nullptr) {
        return m_pTiledDrawParam->m_bTiledX || m_pTiledDrawParam->m_bTiledY;
    }
    return false;
}

TiledDrawParam ImageAttribute::GetTiledDrawParam(const DpiManager& dpi) const
{
    TiledDrawParam tiledDrawParam;
    if (m_pTiledDrawParam != nullptr) {
        tiledDrawParam = *m_pTiledDrawParam;
        // Apply DPI scaling to some values
        dpi.ScaleInt(tiledDrawParam.m_nTiledMarginX);
        dpi.ScaleInt(tiledDrawParam.m_nTiledMarginY);
        dpi.ScalePadding(tiledDrawParam.m_rcTiledPadding);
    }
    return tiledDrawParam;
}

UiRect ImageAttribute::GetImageCorner() const
{
    UiRect rc;
    if (m_rcCorner != nullptr) {
        rc = *m_rcCorner;
    }
    return rc;
}

bool ImageAttribute::HasImageCorner() const
{
    UiRect rcCorner = GetImageCorner();
    return (rcCorner.left > 0) || (rcCorner.top > 0) || (rcCorner.right > 0) || (rcCorner.bottom > 0);
}

/** Calculate an aspect-ratio-preserving adaptive target size
 * @param nImageWidth Original image width
 * @param nImageHeight Original image height
 * @param targetSize Target area size (width, height)
 * @return New size after adaptation (width, height)
 */
static UiSize CalculateAdaptiveSize(int32_t nImageWidth, int32_t nImageHeight, const UiSize& targetSize)
{
    if ((nImageWidth <= 0) || (nImageHeight <= 0) ||
        (targetSize.cx <= 0) || (targetSize.cy <= 0)) {
        return UiSize();
    }

    float imageRatio = static_cast<float>(nImageWidth) / nImageHeight;
    float targetRatio = static_cast<float>(targetSize.cx) / targetSize.cy;

    int32_t newWidth = targetSize.cx;
    int32_t newHeight = targetSize.cy;

    if (imageRatio > targetRatio) {
        // Fit to width; scale height proportionally
        newHeight = static_cast<int32_t>(targetSize.cx / imageRatio);
    }
    else {
        // Fit to height; scale width proportionally
        newWidth = static_cast<int32_t>(targetSize.cy * imageRatio);
    }

    return UiSize(newWidth, newHeight);
}

UiRect ImageAttribute::CalculateAdaptiveRect(int32_t nImageWidth, int32_t nImageHeight,
                                             const UiRect& targetRect,
                                             const std::string& hAlign,
                                             const std::string& vAlign)
{
    int32_t targetWidth = targetRect.Width();
    int32_t targetHeight = targetRect.Height();

    UiSize newSize = CalculateAdaptiveSize(nImageWidth, nImageHeight, UiSize(targetWidth, targetHeight));

    // Calculate horizontal position
    int32_t newLeft = targetRect.left;
    if (hAlign == "center") {
        newLeft = targetRect.left + (targetWidth - newSize.cx) / 2;
    }
    else if (hAlign == "right") {
        newLeft = targetRect.left + targetWidth - newSize.cx;
    }
    // LEFT alignment needs no adjustment

    // Calculate vertical position
    int32_t newTop = targetRect.top;
    if (vAlign == "center") {
        newTop = targetRect.top + (targetHeight - newSize.cy) / 2;
    }
    else if (vAlign == "bottom") {
        newTop = targetRect.top + targetHeight - newSize.cy;
    }
    // TOP alignment needs no adjustment

    int32_t newRight = newLeft + newSize.cx;
    int32_t newBottom = newTop + newSize.cy;
    return UiRect(newLeft, newTop, newRight, newBottom);
}

}
