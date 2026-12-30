#ifndef UI_RENDER_SKIA_DRAW_SKIA_IMAGE_H_
#define UI_RENDER_SKIA_DRAW_SKIA_IMAGE_H_

#include "dui/Core/UiRect.h"

#include <cstddef>

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkImage.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkSamplingOptions.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui 
{

/** Draw a Skia image through Canvas
*/
class DrawSkiaImage
{
public:

    /** Draw a Skia image through Canvas; optimized when the image is scaled (since Skia's own image scaling is slow)
    * @param [in] pSkCanvas Canvas interface
    * @param [in] rcDest Target rectangle for drawing the image
    * @param [in] skPointOrg View offset coordinate of the target area in the canvas (top-left corner)
    * @param [in] skSrcImage Image interface to draw
    * @param [in] rcSrc Rectangle of the image content to draw within the source image
    * @param [in] skPaint Paint properties
    * @param [in] skSampling Sampling parameters when scaling the image
    */
    static void DrawImage(SkCanvas* pSkCanvas,
                          const UiRect& rcDest,
                          const SkPoint& skPointOrg,
                          const sk_sp<SkImage>& skSrcImage,
                          const UiRect& rcSrc,
                          const SkPaint& skPaint,
                          const SkSamplingOptions& skSampling);

public:
    /** Clear the image scaling result cache (also zeroes hit counts, for testing and memory reclamation)
    */
    static void ClearImageScaleCache();

    /** Get the number of entries in the image scaling result cache
    */
    static size_t GetImageScaleCacheCount();

    /** Get the hit count of the image scaling result cache (cumulative)
    */
    static size_t GetImageScaleCacheHitCount();

    /** Enable/disable the image scaling result cache (disabling clears existing cache, for A/B performance comparison and issue diagnosis)
    */
    static void EnableImageScaleCache(bool bEnable);

};

} // namespace ui

#endif // UI_RENDER_SKIA_DRAW_SKIA_IMAGE_H_
