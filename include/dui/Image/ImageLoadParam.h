#ifndef UI_IMAGE_IMAGE_LOAD_PARAM_H_
#define UI_IMAGE_IMAGE_LOAD_PARAM_H_

#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"

namespace ui 
{
class Control;

/** Image load path information
*/
enum class DUI_API ImageLoadPathType
{
    kUnknownPath,   //Unknown path type
    kLocalPath,     //Local absolute path (not a resource path)
    kLocalResPath,  //Local absolute path (inside the resource path)
    kZipResPath,    //Relative path inside a zip archive
    kVirtualPath    //Virtual path, such as "icon:1"
};

/** Image load path information
*/
struct DUI_API ImageLoadPath
{
    //Image path (local absolute path or relative path inside a zip archive)
    FilePath m_imageFullPath;

    //Image path type
    ImageLoadPathType m_pathType = ImageLoadPathType::kUnknownPath;
};

/** Image load parameters, used to load an image
*/
class DUI_API ImageLoadParam
{   
public:
    /** Default constructor
    */
    ImageLoadParam();

    /** Constructor
    * @param [in] srcWidth Specified image width, as pixels or a percentage value, such as "300" or "30%"; may also be empty
    * @param [in] srcHeight Specified image height, as pixels or a percentage value, such as "300" or "30%"; may also be empty
    * @param [in] bImageDpiScaleEnabled Whether this image supports screen DPI adaptation
    * @param [in] nLoadDpiScale DPI scale percentage of the drawing target (for example, 100 means 100% scale, no scaling)
    * @param [in] bAsyncDecode Whether to support decoding image data on asynchronous threads
    * @param [in] bIconAsAnimation For ICO files, specifies whether to load as a multi-frame image (display as an animated image)
    * @param [in] nIconFrameDelayMs For ICO files, the playback interval per frame in milliseconds when displayed as a multi-frame image (effective only when m_bIconAsAnimation is true)
    * @param [in] nIconSize For ICO files, specifies the size of the ICO image to load
    * @param [in] fPagMaxFrameRate Default maximum playback frame rate for the PAG format (PAG format only)
    * @param [in] bAssertEnabled Whether to allow assertions when image loading fails
    */
    ImageLoadParam(std::string srcWidth,
                   std::string srcHeight,
                   bool bImageDpiScaleEnabled,
                   uint32_t nLoadDpiScale /*= 100*/,
                   bool bAsyncDecode /*= false*/,
                   bool bIconAsAnimation /*= false*/,
                   int32_t nIconFrameDelayMs /*= 1000*/,
                   uint32_t nIconSize /*= 0*/,
                   float fPagMaxFrameRate /*= 30.0f*/,
                   bool bAssertEnabled /*= true*/,
                   const std::string& svgReplaceColors /*= ""*/);

    /** Copy constructor and copy assignment
    */
    ImageLoadParam(const ImageLoadParam& r) = default;
    ImageLoadParam& operator= (const ImageLoadParam& r) = default;

public:
    /** Sets the image path (local absolute path or relative path inside a zip archive)
    */
    void SetImageLoadPath(const ImageLoadPath& imageLoadPath);

    /** Gets the image path (UTF8 or UTF16 encoded, local absolute path or relative path inside a zip archive)
    */
    const ImageLoadPath& GetImageLoadPath() const;

    /** Determines whether this is an SVG image (SVG supports vector scaling and requires special handling)
    */
    bool IsSvgImageFile() const;

public:
    /** Sets whether to support DPI adaptation when loading the image, i.e. scale the image size according to DPI
    */
    void SetImageDpiScaleEnabled(bool bImageDpiScaleEnabled);

    /** Sets whether to support DPI adaptation when loading the image, i.e. scale the image size according to DPI
    */
    bool IsImageDpiScaleEnabled() const;

    /** Sets the DPI scale percentage of the drawing target (for example, 100 means 100% scale, no scaling)
    */
    void SetLoadDpiScale(uint32_t nLoadDpiScale);

    /** Gets the DPI scale percentage of the drawing target (for example, 100 means 100% scale, no scaling)
    */
    uint32_t GetLoadDpiScale() const;

public:
    /** For ICO files, specifies whether to load as a multi-frame image (display as an animated image)
    */
    bool IsIconAsAnimation() const;

    /** For ICO files, specifies the size of the ICO image to load
    */
    uint32_t GetIconSize() const;

    /** For ICO files, the playback interval per frame in milliseconds when displayed as a multi-frame image
    *   Effective only when IsIconAsAnimation() is true
    */
    int32_t GetIconFrameDelayMs() const;

    /** Default maximum playback frame rate for the PAG format (PAG format only)
    */
    float GetPagMaxFrameRate() const;

    /** Whether to support decoding image data on asynchronous threads
    */
    bool IsAsyncDecodeEnabled() const;

    /** Whether to allow assertions when image loading fails
    */
    bool IsAssertEnabled() const;

    /** Gets the color replacement parameters for the SVG format
    */
    std::string GetSvgReplaceColors() const;

public:
    /** Gets the cache key for loading the image
    *   The complete format is: <full image path>@<UI scale percentage>#<whether DPI adaptation is supported>$<width>:<height>
    * @param [in] nLoadDpiScale DPI scale percentage corresponding to the requested image
    */
    std::string GetLoadKey(uint32_t nLoadDpiScale) const;

    /** Checks whether image loading includes a fixed-size option
    */
    bool HasImageFixedSize(void) const;

    /** Gets the fixed size specified for image loading
    * @param [out] nImageWidth Specified image width; 0 means no data, for example: width='300'
    * @param [out] nImageHeight Specified image height; 0 means no data, for example: height='300'
    */
    bool GetImageFixedSize(uint32_t& nImageWidth, uint32_t& nImageHeight) const;

    /** Checks whether image loading includes a fixed-percentage sizing option
    */
    bool HasImageFixedPercent() const;

    /** Gets the fixed percentage size specified for image loading
    * @param [out] fImageWidthPercent Specified image width; 1.0f means no data, for example: width='300%'
    * @param [out] fImageHeightPercent Specified image height; 1.0f means no data, for example: height='300%'
    */
    bool GetImageFixedPercent(float& fImageWidthPercent, float& fImageHeightPercent) const;

    /** Sets the destination area size for drawing the image (already DPI-scaled), used to optimize loading performance
    * @param [in] rcMaxDestRectSize Width and height of the area
    */
    void SetMaxDestRectSize(const UiSize& rcMaxDestRectSize);

    /** Gets the destination area size for drawing the image (already DPI-scaled), used to optimize loading performance
    */
    UiSize GetMaxDestRectSize() const;

private:
    /** Gets the fixed size specified for image loading
    */
    bool GetScaledFixedSize(const std::string& srcSize, uint32_t& nScaledSize) const;

    /** Gets the percentage size specified for image loading
    */
    bool GetScaledFixedPercent(const std::string& srcSize, float& fScaledPercent) const;

private:
    //(Attribute name: "file") Local absolute path or relative path inside a zip archive; does not include the attribute name
    ImageLoadPath m_srcImageLoadPath;

    //Sets the image width (attribute name: "width"); can enlarge or shrink the image: pixels or percentage %, such as 300 or 30%
    UiString m_srcWidth;

    //Sets the image height (attribute name: "height"); can enlarge or shrink the image: pixels or percentage %, such as 200 or 30%
    UiString m_srcHeight;

    //Destination area size used to optimize loading performance (images loaded during the drawing stage do not need width/height to determine the destination area, enabling load optimization; for large images, a smaller image can be loaded to improve drawing speed and reduce memory usage while maintaining drawing quality)
    UiSize m_rcMaxDestRectSize;

    //Color replacement parameters for the SVG format (supports replacing color A with color B, avoiding the need to configure a separate SVG file for each color theme; only one SVG is needed now)
    UiString m_svgReplaceColors;

    //DPI scale percentage of the drawing target (for example, 100 means 100% scale, no scaling)
    uint32_t m_nLoadDpiScale;

    //Default maximum playback frame rate for the PAG format (PAG format only)
    float m_fPagMaxFrameRate;

    //For ICO files, specifies the size of the ICO image to load
    uint32_t m_nIconSize;

    //For ICO files, the playback interval per frame in milliseconds when displayed as a multi-frame image
    //Effective only when m_bIconAsAnimation is true
    int32_t m_nIconFrameDelayMs;

    //For ICO files, specifies whether to load as a multi-frame image (display as an animated image)
    bool m_bIconAsAnimation;

    //Whether to support decoding image data on asynchronous threads
    bool m_bAsyncDecode;

    //Whether to support DPI adaptation when loading the image, i.e. scale the image size according to DPI ("dpi_scale")
    bool m_bImageDpiScaleEnabled;

    //Whether to assert when image loading fails (in debug builds)
    bool m_bAssertEnabled;
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_LOAD_PARAM_H_
