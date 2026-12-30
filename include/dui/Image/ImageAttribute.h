#ifndef UI_IMAGE_IMAGE_ATTRIBUTE_H_
#define UI_IMAGE_IMAGE_ATTRIBUTE_H_

#include "dui/Core/UiTypes.h"

namespace ui 
{
class DpiManager;

/** Image attributes
*/
class DUI_API ImageAttribute
{
public:
    ImageAttribute();
    ~ImageAttribute();
    ImageAttribute(const ImageAttribute&);
    ImageAttribute& operator=(const ImageAttribute&);

    /** Initialize the data members
    */
    void Init();

    /** Initialize according to image parameters (first call Init to initialize member variables, then update some attributes according to the passed parameters)
    * @param [in] strImageString Image parameter string
    * @param [in] dpi DPI scaling interface
    */
    void InitByImageString(const std::string& strImageString, const DpiManager& dpi);

    /** Modify attribute values according to image parameters (only updates newly specified image attributes; attributes not included are not updated)
    * @param [in] strImageString Image parameter string
    * @param [in] dpi DPI scaling interface
    */
    void ModifyAttribute(const std::string& strImageString, const DpiManager& dpi);

public:
    /** Determine whether the rcDest region contains valid values
    * @param [in] rcDest The region to check
    */
    static bool HasValidImageRect(const UiRect& rcDest);

    /** Calculate an aspect-ratio-preserving fitted drawing region
     * @param nImageWidth Original image width
     * @param nImageHeight Original image height
     * @param targetRect Target rectangle region (left, top, right, bottom)
     * @param hAlign Horizontal alignment (left, center, right)
     * @param vAlign Vertical alignment (top, center, bottom)
     * @return The fitted drawing region (left, top, right, bottom)
     */
    static UiRect CalculateAdaptiveRect(int32_t nImageWidth, int32_t nImageHeight,
                                        const UiRect& targetRect,
                                        const std::string& hAlign,
                                        const std::string& vAlign);

public:
    /** Get rcSource (not DPI-scaled)
    */
    UiRect GetImageSourceRect() const;

    /** Get rcCorner (not DPI-scaled)
    */
    UiRect GetImageCorner() const;

    /** Whether the rcCorner attribute is present
    */
    bool HasImageCorner() const;

    /** Get rcDest (whether DPI scaling is applied depends on the configuration)
    * @param [in] imageWidth Image width
    * @param [in] imageHeight Image height
    * @param [in] dpi DPI scaling interface
    */
    UiRect GetImageDestRect(int32_t imageWidth, int32_t imageHeight, const DpiManager& dpi) const;

    /** Whether the rcDest attribute is present
    */
    bool HasDestRect() const;

    /** Get the margin of the image attributes
    * @param [in] dpi DPI scaling manager
    * @return Returns the padding data adapted to the passed DPI scaling manager
    */
    UiMargin GetImageMargin(const DpiManager& dpi) const;

    /** Set the margin of the image attributes
    * @param [in] newMargin The padding to set
    * @param [in] bNeedDpiScale Whether newMargin needs DPI scaling
    * @param [in] dpi The DPI manager associated with the newPadding data
    */
    void SetImageMargin(const UiMargin& neMargin, bool bNeedDpiScale, const DpiManager& dpi);

    /** Determine whether the image is tiled when drawn
    */
    bool IsTiledDraw() const;

    /** Get the image tiling attributes
    */
    TiledDrawParam GetTiledDrawParam(const DpiManager& dpi) const;

    /** Whether to enable assertion failure when image loading fails
    */
    bool IsAssertEnabled() const;

    /** Get the image name (can serve as the unique ID of the image)
    */
    std::string GetImageName() const;

public:
    //Image file attribute string
    UiString m_sImageString;

    //Image file name, including relative path, excluding attributes
    UiString m_sImagePath;

    //Image name (unique string within the control, used to identify the image resource)
    UiString m_sImageName;

    //Set image width; the image can be enlarged or shrunk: pixels or percentage, e.g. 300 or 30%
    UiString m_srcWidth;

    //Set image height; the image can be enlarged or shrunk: pixels or percentage, e.g. 200 or 30%
    UiString m_srcHeight;

    //Horizontal alignment within the drawing target region (ignored if rcDest is specified)
    UiString m_hAlign;

    //Vertical alignment within the drawing target region (ignored if rcDest is specified)
    UiString m_vAlign;

    //Color replacement parameters for SVG format (supports replacing color A with color B, avoiding the need to configure a separate svg file for each color theme; now a single svg is enough)
    UiString m_svgReplaceColors;

    //Parameters related to tiled drawing
    std::unique_ptr<TiledDrawParam> m_pTiledDrawParam;

    //Opacity (0 - 255)
    uint8_t m_nAlpha;

    //Whether DPI adaptation is supported when loading the image, i.e. scaling the image size according to DPI ("dpi_scale")
    bool m_bImageDpiScaleEnabled;

    //Whether the rcDest attribute supports DPI adaptation, i.e. scaling according to DPI ("dest_scale")
    bool m_bDestDpiScaleEnabled;

    //When drawing in nine-slice mode, do not draw the center part (e.g. for window shadows only the borders are needed, not the center, to avoid unnecessary drawing)
    bool m_bWindowShadowMode;

    //Whether to automatically fit the target region (scale the image proportionally)
    bool m_bAdaptiveDestRect;

    //Whether to auto-play if it is an animated image
    bool m_bAutoPlay;

    //Whether the image supports asynchronous loading (i.e. loading image data on a worker thread to avoid main UI stuttering)
    bool m_bAsyncLoad;

    //If it is an animated image, the number of plays can be specified
    //    - 1: play indefinitely
    //    0  : no valid play count, use the image's default value (or preset value)
    //    > 0: specific play count; playback stops after reaching the count
    int32_t m_nPlayCount;

    //If it is a PAG file, specifies the animation frame rate; default is 30.0f
    float m_fPagMaxFrameRate;

    //If it is an ICO file, specifies the size of the ICO image to load
    uint32_t m_nIconSize;

    //If it is an ICO file, the playback interval per frame when displayed as a multi-frame image, in milliseconds
    //Only effective when m_bIconAsAnimation is true
    int32_t m_nIconFrameDelayMs;

    //If it is an ICO file, specifies whether to load as a multi-frame image (displayed as an animated image)
    bool m_bIconAsAnimation;

    //Drawable flag: true allows drawing, false forbids drawing
    bool m_bPaintEnabled;

private:
    //Setting for code assertions when image loading fails (enabled in debug builds, used to troubleshoot errors during image loading, especially failures caused by incorrect image data)
    bool m_bAssertEnabled;

    //DPI scale percentage corresponding to rcMargin
    uint16_t m_rcMarginScale;

    //Position and size of the drawing target region (relative to the control region, not DPI-scaled)
    std::unique_ptr<UiRect> m_rcDest;

    //Margin within the drawing target region (ignored if rcDest is specified)
    std::unique_ptr<UiMargin16> m_rcMargin;

    //Position and size of the image source region (not DPI-scaled)
    std::unique_ptr<UiRect> m_rcSource;

    //Corner radius attributes (not DPI-scaled)
    std::unique_ptr<UiRect> m_rcCorner;
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_ATTRIBUTE_H_
