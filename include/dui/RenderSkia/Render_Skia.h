#ifndef UI_RENDER_SKIA_RENDER_H_
#define UI_RENDER_SKIA_RENDER_H_

#include "dui/Render/IRender.h"
#include "dui/Core/Callback.h"
#include <memory>

//Forward declarations of Skia-related classes
class SkSurface;
class SkCanvas;
struct SkPoint;
class SkPaint;
class SkFont;
enum class SkTextEncoding;

namespace ui 
{

/** Render_Skia is the Skia implementation of IRender, responsible for canvas management and rendering with Skia. Key features:
 *  1. Implements rendering capabilities such as clearing, clipping, layers, bit blitting, and image/graphics/text drawing
 *  2. Maintains Skia drawing state, including Paint, viewport origin, transformation matrix and blend mode
 *  3. Serves as the common base class for window rendering and offscreen rendering; derived classes provide the concrete Skia canvas
 */
class Render_Skia : public virtual IRender
{
public:
    Render_Skia();
    Render_Skia(const Render_Skia& r) = delete;
    Render_Skia& operator = (const Render_Skia& r) = delete;
    virtual ~Render_Skia() override;

    /// Overrides base class methods; refer to the base class declarations: canvas clearing, bitmap snapshot and Alpha handling
    virtual void Clear(const UiColor& uiColor) override;
    virtual void ClearRect(const UiRect& rcDirty, const UiColor& uiColor) override;

    /** Detach bitmap
    * @return Returns the bitmap interface; after return, the caller manages the resource (including releasing it)
    */
    virtual IBitmap* MakeImageSnapshot() override;
    virtual IBitmap* MakeImageSnapshot(const UiRect& rc) override;

    virtual void ClearAlpha(const UiRect& rcDirty, uint8_t alpha = 0) override;
    virtual void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding, uint8_t alpha) override;
    virtual void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding = UiPadding()) override;

    /// Overrides base class methods; refer to the base class declarations: viewport origin, transformation matrix and blend mode
    virtual UiPoint OffsetWindowOrg(UiPoint ptOffset) override;
    virtual UiPoint SetWindowOrg(UiPoint ptOffset) override;
    virtual UiPoint GetWindowOrg() const override;
    virtual void SetTransform(const IMatrix* pMatrix) override;
    virtual void ConcatMatrix(const IMatrix* pMatrix) override;
    virtual void SetBlendMode(BlendMode blendMode) override;
    virtual BlendMode GetBlendMode() const override;

    /// Overrides base class methods; refer to the base class declarations: clip region and offscreen layers
    virtual void SaveClip(int32_t& nState) override;
    virtual void RestoreClip(int32_t nState) override;
    virtual int32_t ClipRect(const UiRect& rc, bool bIntersect = true) override;
    virtual int32_t ClipRoundRect(const UiRect& rc, float rx, float ry, bool bIntersect = true) override;
    virtual int32_t ClipPath(const IPath* path, bool bIntersect = true) override;
    virtual void SaveLayer(const UiRect& rc, uint8_t alpha = 255) override;
    virtual void RestoreLayer() override;

    /// Overrides base class methods; refer to the base class declarations: bit blit
    virtual bool BitBlt(int32_t x, int32_t y, int32_t cx, int32_t cy, const IRender* pSrcRender, int32_t xSrc, int32_t ySrc, RopMode rop) override;
    virtual bool StretchBlt(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest, const IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc, RopMode rop) override;
    virtual bool AlphaBlend(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest, IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc, uint8_t alpha = 255) override;

    /// Overrides base class methods; refer to the base class declarations: image drawing
    virtual void DrawImage(const IBitmap* pBitmap, const UiRect& rcDest) override;
    virtual void DrawImage(const IBitmap* pBitmap,
                           const UiRect& rcDest, const UiRect& rcSource,
                           const ImageDrawParam& drawParam = ImageDrawParam()) override;

    /// Overrides base class methods; refer to the base class declarations: shape drawing (lines, rectangles, rounded rectangles, circles, arcs, ellipses, polygons, paths)
    virtual void DrawLine(const UiPointF& pt1, const UiPointF& pt2, UiColor penColor, float fWidth) override;
    virtual void DrawLine(const UiPointF& pt1, const UiPointF& pt2, IPen* pen) override;

    virtual void DrawRect(const UiRectF& rc, UiColor penColor, float fWidth, bool bLineInRect) override;
    virtual void DrawRect(const UiRectF& rc, IPen* pen, bool bLineInRect) override;

    virtual void FillRect(const UiRectF& rc, UiColor dwColor, uint8_t uFade = 255) override;
    virtual void FillRect(const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade = 255) override;

    virtual void DrawRoundRect(const UiRectF& rc, float rx, float ry, UiColor penColor, float fWidth) override;
    virtual void DrawRoundRect(const UiRectF& rc, float rx, float ry, IPen* pen) override;

    virtual void FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, uint8_t uFade = 255) override;
    virtual void FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade = 255) override;

    virtual void DrawCircle(const UiPointF& centerPt, float radius, UiColor penColor, float fWidth) override;
    virtual void DrawCircle(const UiPointF& centerPt, float radius, IPen* pen) override;
    virtual void FillCircle(const UiPointF& centerPt, float radius, UiColor dwColor, uint8_t uFade = 255) override;

    virtual void DrawArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter,
                         const IPen* pen,
                         const UiColor* gradientColor = nullptr, const UiRectF* gradientRect = nullptr) override;
    virtual void FillArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter,
                         UiColor dwColor, uint8_t uFade = 255) override;
    virtual void DrawEllipse(const UiRectF& rc, UiColor penColor, float fWidth) override;
    virtual void DrawEllipse(const UiRectF& rc, const IPen* pen) override;
    virtual void FillEllipse(const UiRectF& rc, UiColor dwColor, uint8_t uFade = 255) override;
    virtual void DrawPolygon(const UiPointF* points, int32_t count, UiColor penColor, float fWidth) override;
    virtual void DrawPolygon(const UiPointF* points, int32_t count, const IPen* pen) override;
    virtual void FillPolygon(const UiPointF* points, int32_t count, UiColor dwColor, uint8_t uFade = 255) override;

    virtual void DrawPath(const IPath* path, const IPen* pen) override;
    virtual void FillPath(const IPath* path, const IBrush* brush) override;
    virtual void FillPath(const IPath* path, const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction) override;

    /// Overrides base class methods; refer to the base class declarations: text measurement and drawing
    virtual UiRect MeasureString(const std::string& strText, const MeasureStringParam& measureParam) override;
    virtual UiRect MeasureString(const std::string& strText, IFont* pFont, uint32_t uFormat = 0) override;
    virtual void DrawString(const std::string& strText, const DrawStringParam& drawParam) override;

    virtual UiRect MeasureRichText(const UiRect& textRect,
                                   const UiSize& szScrollOffset,
                                   const RichTextDataList& richTextData,
                                   RichTextLineInfoParam* pLineInfoParam = nullptr,
                                   std::shared_ptr<DrawRichTextCache>* spDrawRichTextCache = nullptr,
                                   std::vector<std::vector<UiRect>>* pRichTextRects = nullptr) override;

    virtual void DrawRichText(const UiRect& textRect,
                              const UiSize& szScrollOffset,
                              const RichTextDataList& richTextData,
                              uint8_t uFade = 255,
                              std::vector<std::vector<UiRect>>* pRichTextRects = nullptr) override;

    /// Overrides base class methods; refer to the base class declarations: formatted text drawing cache
    virtual bool CreateDrawRichTextCache(const UiRect& textRect,
                                         const UiSize& szScrollOffset,
                                         const RichTextDataList& richTextData,
                                         std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache) override;

    virtual bool CreateDrawRichTextCacheInRange(const UiRect& textRect,
                                                const UiSize& szScrollOffset,
                                                const RichTextDataList& richTextData,
                                                const RichTextDrawWindow& drawWindow,
                                                std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache) override;

    virtual bool IsValidDrawRichTextCache(const UiRect& textRect,
                                          const RichTextDataList& richTextData,
                                          const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                          bool bCompareTextColor = true) override;

    virtual bool UpdateDrawRichTextCache(std::shared_ptr<DrawRichTextCache>& spOldDrawRichTextCache,
                                         const std::shared_ptr<DrawRichTextCache>& spUpdateDrawRichTextCache,
                                         RichTextDataList& richTextDataNew,
                                         size_t nStartLine,
                                         const std::vector<size_t>& modifiedLines,
                                         size_t nModifiedRows,
                                         const std::vector<size_t>& deletedLines,
                                         size_t nDeletedRows,
                                         const std::vector<int32_t>& rowRectTopList) override;

    virtual bool IsDrawRichTextCacheEqual(const DrawRichTextCache& first, const DrawRichTextCache& second) const override;

    virtual void DrawRichTextCacheData(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,                                       
                                       const UiRect& rcNewTextRect,
                                       const UiSize& szNewScrollOffset,
                                       const std::vector<int32_t>& rowXOffset,
                                       uint8_t uFade,
                                       std::vector<std::vector<UiRect>>* pRichTextRects = nullptr,
                                       const std::vector<UiColor>* pTextColors = nullptr) override;

    /// Overrides base class methods; refer to the base class declarations: shadows, pixel read/write, clip information, dirty regions and DPI settings
    virtual void DrawBoxShadow(const UiRect& rc, const UiSize& roundSize, const UiPoint& cpOffset, int32_t nBlurRadius, int32_t nSpreadRadius, UiColor dwColor, uint8_t uAlpha) override;

    virtual bool ReadPixels(const UiRect& rc, void* dstPixels, size_t dstPixelsLen) override;
    virtual bool WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc) override;
    virtual bool WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc, const UiRect& rcPaint) override;
    virtual RenderClipType GetClipInfo(std::vector<UiRect>& clipRects) const override;
    virtual bool IsClipEmpty() const override;
    virtual int32_t BeginPaintRects(const std::vector<UiRect>& rcPaintList) override;
    virtual void EndPaintRects(int32_t nClipState) override;
    virtual bool IntersectPaintRect(const UiRect& rcItem, const UiRect& rcPaint, UiRect& rcResult) const override;
    virtual bool IsEmpty() const override;
    virtual void SetRenderDpi(const IRenderDpiPtr& spRenderDpi) override;
    virtual void SetRenderFactory(IRenderFactory* pRenderFactory) override;
    virtual void SetImageSamplingQuality(ImageSamplingQuality quality) override;
    virtual ImageSamplingQuality GetImageSamplingQuality() const override;

public:
    /** Get the SkSurface interface
    */
    virtual SkSurface* GetSkSurface() const = 0;

    /** Get the SkCanvas interface
    */
    virtual SkCanvas* GetSkCanvas() const = 0;

protected:
    /** Origin coordinates of the view
    */
     SkPoint& GetPointOrg() const;

    /** Get the DPI conversion interface used by this Render
    */
    IRenderDpiPtr GetRenderDpi() const;

    /** Get the render factory interface that created this Render
    */
    IRenderFactory* GetRenderFactory() const;

private:
    /** Compute the area actually used for paint determination
    * @param [in] rcPaint Paintable area passed in by the caller; an empty rectangle means no restriction
    * @return Returns rcPaint as-is when non-empty; when empty, uses the current clip region (already converted to the caller's coordinate space)
    */
    UiRect GetEffectivePaintRect(const UiRect& rcPaint) const;

    /** Set raster operation mode (mapped to Skia blend modes; some modes are approximated)
    */
    void SetRopMode(SkPaint& skPaint, RopMode rop) const;

    /** Initialize the Paint object from a Pen interface
    */
    void SetPaintByPen(SkPaint& skPaint, const IPen* pen);

    /** Set drawing attributes for color gradients
    */
    void InitGradientColor(SkPaint& skPaint, const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction) const;

    /** Get text encoding
    */
    SkTextEncoding GetTextEncoding() const;

    /** Get bitmap data
    * @return Returns the address of the bitmap data; data length is: height * width * sizeof(uint32_t)
    */
    void* GetPixelBits() const;

    /** DPI conversion for floating-point values
    */
    float GetScaleFloat(float fValue) const;

private:
    /** Saved Canvas state
    */
    int32_t m_saveCount;

    /** Drawing attributes
    */
    std::unique_ptr<SkPaint> m_pSkPaint;

    /** Origin coordinates of the view
    */
    std::unique_ptr<SkPoint> m_pSkPointOrg;

    /** DPI conversion helper interface
    */
    IRenderDpiPtr m_spRenderDpi;

    /** Render factory interface that created this Render (used to create internal resources such as fonts)
    */
    IRenderFactory* m_pRenderFactory;

    /** Sampling quality used when scaling images
    */
    ImageSamplingQuality m_imageSamplingQuality;

    /** Current blend mode
    */
    BlendMode m_blendMode;

    /** Dirty region list for this paint (client coordinates); empty means no dirty regions are set (paint according to rcPaint)
    */
    std::vector<UiRect> m_paintRects;

    /** Drawing origin offset when the dirty region list was set (device coordinates = client coordinates + this offset)
    *   During drawing, the origin may be shifted (such as scroll offsets of scroll containers or control animation offsets);
    *   control-level culling needs this to convert dirty region rectangles into the current drawing coordinate system
    */
    UiPoint m_ptPaintRectsOrg;

private:
    /** Get the list of regions for Alpha processing (intersected with the current paint dirty regions, returning non-overlapping rectangles)
    *   Used by ClearAlpha/RestoreAlpha: these two interfaces operate directly on the pixel buffer and are not restricted by the canvas clip region;
    *   without intersecting with the dirty region list, content between dirty regions that was not redrawn would be cleared as well
    * @param [in] rcDirty Rectangle to process (current drawing coordinate system)
    * @param [out] rcDirtyList Returns the list of rectangles to process (current drawing coordinate system, non-overlapping)
    */
    void GetAlphaDirtyRects(const UiRect& rcDirty, std::vector<UiRect>& rcDirtyList) const;
};

} // namespace ui

#endif // UI_RENDER_SKIA_RENDER_H_
