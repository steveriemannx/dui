#ifndef UI_RENDER_IRENDER_H_
#define UI_RENDER_IRENDER_H_

#include "dui/Core/Callback.h"
#include "dui/Core/UiTypes.h"
#include "dui/Core/SharePtr.h"
#include <map>
#include <algorithm>

namespace ui 
{
class IFontMgr;

/** Font metrics (in pixels, in the same coordinate system as the font size)
*/
struct DUI_API FontMetrics
{
    /** Height above the baseline (negative, upward is negative)
    */
    float fAscent = 0;

    /** Height below the baseline (positive, downward is positive)
    */
    float fDescent = 0;

    /** Line spacing (recommended spacing between adjacent lines)
    */
    float fLeading = 0;

    /** Line height (= fDescent - fAscent + fLeading)
    */
    float fLineHeight = 0;
};

/** Font interface
*/
class DUI_API IFont: public SupportWeakCallback
{
public:
    virtual ~IFont() = default;

    /** Initialize the font (font size is not DPI-adapted internally)
     */
    virtual bool InitFont(const UiFont& fontInfo) = 0;

    /** Get the font name
    */
    virtual std::string FontName() const = 0;

    /** Get the font size (font height)
    */
    virtual int32_t FontSize() const = 0;

    /** Whether the font is bold
    */
    virtual bool IsBold() const = 0;

    /** Underline state of the font
    */
    virtual bool IsUnderline() const = 0;

    /** Italic state of the font
    */
    virtual bool IsItalic() const = 0;

    /** Strikeout state of the font
    */
    virtual bool IsStrikeOut() const = 0;

    /** Whether the current font supports the specified Unicode character
    * @param [in] unicodeChar UTF32 character
    * @return true if the character is supported, otherwise false
    */
    virtual bool IsUnicodeCharSupported(uint32_t unicodeChar) const = 0;

    /** Get the font manager that owns this font
    * @return Font manager interface; returns nullptr if the operation is not supported
    */
    virtual IFontMgr* GetFontMgr() const { return nullptr; }

    /** Get the font key (computed from font name, size, and font style, used for font-related caching)
    * @return Font key; returns 0 if the operation is not supported
    */
    virtual uint64_t GetFontKey() const { return 0; }

    /** Get font metrics (independent of Render/Canvas)
    * @param [out] metrics Receives the font metrics
    * @return true on success; returns false if the operation is not supported (metrics remains unchanged)
    */
    virtual bool GetFontMetrics(FontMetrics& /*metrics*/) const { return false; }

    /** Measure the drawing width of text (independent of Render/Canvas; supports font fallback)
    * @param [in] text Text content
    * @return Drawing width of the text; returns 0 if the operation is not supported
    */
    virtual float MeasureTextWidth(const std::string& /*text*/) const { return 0.0f; }

    /** Get the font information used when this font was created
    * @param [out] fontInfo Receives the font information
    * @return true on success; returns false if the operation is not supported (fontInfo remains unchanged)
    */
    virtual bool GetFontInfo(UiFont& /*fontInfo*/) const { return false; }
};

/** Font fallback manager (queried when the current font cannot display a character, so text renders correctly)
*/
class DUI_API IFallbackFontMgr : public SupportWeakCallback
{
public:
    virtual ~IFallbackFontMgr() = default;

    /** Create a fallback font interface for the specified font
    * @param [in] pFont Current font interface
    * @param [in] unicodeChar UTF32 character; 0 means the character support is not checked
    * @return The corresponding fallback font interface
    */
    virtual IFont* CreateFallbackFont(const IFont* pFont, uint32_t unicodeChar) = 0;
};

/** Font manager interface
*/
class DUI_API IFontMgr : public SupportWeakCallback
{
public:
    virtual ~IFontMgr() = default;

    /** Get the number of fonts
    * @return Number of fonts
    */
    virtual uint32_t GetFontCount() const = 0;

    /** Get the font name
    * @param [in] nIndex Font index in [0, GetFontCount())
    * @return Font name; returns an empty string if the index is out of range
    */
    virtual std::string GetFontName(uint32_t nIndex) const = 0;

    /** Check whether the specified font exists
    * @param [in] fontName Font name
    * @return true if a font with this name exists, otherwise false
    */
    virtual bool HasFontName(const std::string& fontName) const = 0;

    /** Set the default font name (used when the font to load does not exist)
    * @param [in] fontName Default font name
    */
    virtual void SetDefaultFontName(const std::string& fontName) = 0;

    /** Load the specified font file
    * @param [in] fontFilePath Path to the font file (local absolute path)
    * @return true on success, false on failure
    */
    virtual bool LoadFontFile(const std::string& fontFilePath) = 0;

    /** Load the specified font data
    * @param [in] data In-memory font file data
    * @param [in] length Length of the in-memory font file data
    * @return true on success, false on failure
    */
    virtual bool LoadFontFileData(const void* data, size_t length) = 0;
  
    /** Clear loaded font files
    */
    virtual void ClearFontFiles() = 0;

    /** Clear the font cache
    */
    virtual void ClearFontCache() = 0;

    /** Set the font fallback manager
    * @param [in] pFallbackFontMgr Font fallback manager (its lifetime is managed by the setter)
    */
    virtual void SetFallbackFontMgr(IFallbackFontMgr* pFallbackFontMgr) = 0;

    /** Get the font fallback manager
    * @return Font fallback manager; callers should not retain this pointer
    */
    virtual IFallbackFontMgr* GetFallbackFontMgr() const = 0;
};

/** Alpha type of a bitmap (describes how the Alpha channel is stored in pixels)
*/
enum class DUI_API AlphaType: int
{
    kUnknown,   //Unknown (uninitialized)
    kOpaque,    //Opaque (pixels contain no Alpha channel information)
    kPremul,    //Premultiplied: pixel color components are already multiplied by Alpha
    kUnpremul   //Unpremultiplied: pixel color components are independent of Alpha
};

/** Bitmap interface
*/
class DUI_API IBitmap : public SupportWeakCallback
{
public:
    virtual ~IBitmap() = default;

    /** Initialize from data (ARGB format)
    @param [in] nWidth Width (pixels)
    @param [in] nHeight Height (pixels)
    @param [in] pPixelBits Bitmap data; nullptr means an empty window bitmap; if non-null its length is nHeight * nWidth * 4
    @param [in] fImageSizeScale Image scale factor; 1.0f means original size;
               when not equal to 1.0f, the bitmap's actual size is scaled to (nWidth, nHeight) * fImageSizeScale
    @param [in] alphaType Bitmap Alpha type
    @return true if initialization succeeds, false on failure
    */
    virtual bool Init(uint32_t nWidth, uint32_t nHeight,
                      const void* pPixelBits, float fImageSizeScale = 1.0f,
                      AlphaType alphaType = AlphaType::kPremul) = 0;

    /** Get the image width
    */
    virtual uint32_t GetWidth() const = 0;

    /** Get the image height
    */
    virtual uint32_t GetHeight() const = 0;

    /** Get the image size
    @return Image size
    */
    virtual UiSize GetSize() const = 0;

    /** Check whether the bitmap is valid (successfully initialized)
    */
    virtual bool IsValid() const = 0;

    /** Get the number of bytes per row of pixel data (usually GetWidth() * 4)
    */
    virtual uint32_t GetRowBytes() const = 0;

    /** Get the bitmap Alpha type
    */
    virtual AlphaType GetAlphaType() const = 0;

    /** Get the image scale factor used when initializing the bitmap (1.0f means original size)
    */
    virtual float GetImageSizeScale() const = 0;

    /** Lock bitmap data for read/write; data length = GetWidth() * GetHeight() * 4
    * @note After writing pixel data, you must call UnLockPixelBits() to synchronize the bitmap's internal state
    */
    virtual void* LockPixelBits() = 0;

    /** Release bitmap data
    */
    virtual void UnLockPixelBits() = 0;

    /** Get a read-only pointer to bitmap data; data length = GetWidth() * GetHeight() * 4
    * @return Read-only bitmap data; returns nullptr if the bitmap is invalid
    * @note This function does not lock; no need to call UnLockPixelBits() afterward
    */
    virtual const void* GetPixelBits() const = 0;

    /** Clone and create a new bitmap
    *@return Newly created bitmap interface (ownership passes to the caller)
    */
    virtual std::unique_ptr<IBitmap> Clone() const = 0;
};

/** Pen interface
*/
class DUI_API IPen : public SupportWeakCallback
{
public:
    virtual ~IPen() = default;

    /** Set the pen width
    */
    virtual void SetWidth(float fWidth) = 0;

    /** Get the pen width
    */
    virtual float GetWidth() const = 0;

    /** Set the pen color
    */
    virtual void SetColor(UiColor color) = 0;

    /** Get the pen color
    */
    virtual UiColor GetColor() const = 0;

    /** Line cap style
    */
    enum LineCap
    {
        kButt_Cap   = 0,    //Butt cap (default)
        kRound_Cap  = 1,    //Round cap
        kSquare_Cap = 2     //Square cap
    };

    /** Set the line cap style at the start of a line segment
    * @note The Skia backend supports only one line cap style (applied to both ends of a segment); drawing uses the start cap style;
    *       the end cap and dash cap styles are saved but do not affect drawing
    */
    virtual void SetStartCap(LineCap cap) = 0;

    /** Get the line cap style at the start of a line segment
    */
    virtual LineCap GetStartCap() const = 0;

    /** Set the line cap style at the end of a line segment
    */
    virtual void SetEndCap(LineCap cap) = 0;

    /** Get the line cap style at the end of a line segment
    */
    virtual LineCap GetEndCap() const = 0;

    /** Set the line cap style for dashes
    */
    virtual void SetDashCap(LineCap cap) = 0;

    /** Get the line cap style for dashes
    */
    virtual LineCap GetDashCap() const = 0;

    /** Line join style at segment joins (used when two line segments intersect)
    */
    enum LineJoin
    {
        kMiter_Join = 0,    //Miter join (default)
        kBevel_Join = 1,    //Bevel join
        kRound_Join = 2     //Round join
    };

    /** Set the line join style used at segment ends
    */
    virtual void SetLineJoin(LineJoin join) = 0;

    /** Get the line join style used at segment ends
    */
    virtual LineJoin GetLineJoin() const = 0;

    /** Line style (dash type)
    *   Note: kDashStyleDash is dashed, kDashStyleDot is dotted,
    *        kDashStyleDashDot is dash-dot, kDashStyleDashDotDot is dash-dot-dot
    */
    enum DashStyle
    {
        kDashStyleSolid         = 0,    //Solid line (default)
        kDashStyleDash          = 1,    //Dashed line
        kDashStyleDot           = 2,    //Dotted line
        kDashStyleDashDot       = 3,    //Dash-dot line
        kDashStyleDashDotDot    = 4     //Dash-dot-dot line
    };

    /** Set the line style used for drawing
    */
    virtual void SetDashStyle(DashStyle style) = 0;

    /** Get the line style used for drawing
    */
    virtual DashStyle GetDashStyle() const = 0;

    /** Set a custom dash pattern (pairs of "dash length, gap length" in pixels; used after DPI scaling)
    *   Overrides the effect of SetDashStyle; the passed array is copied, so the caller need not keep the data alive
    * @param [in] intervals Array of dash/gap lengths; element count must be even
    * @param [in] count Number of array elements; 0 clears the custom style (restoring the GetDashStyle effect)
    */
    virtual void SetDashPattern(const float* intervals, int32_t count) = 0;

    /** Whether a custom dash pattern is set
    */
    virtual bool HasDashPattern() const = 0;

    /** Enable or disable anti-aliasing (enabled by default)
    */
    virtual void SetAntiAlias(bool bAntiAlias) = 0;

    /** Whether anti-aliasing is enabled
    */
    virtual bool IsAntiAlias() const = 0;

    /** Set the miter limit at joins (applies only to kMiter_Join; must be >= 1, default 4)
    */
    virtual void SetMiterLimit(float fMiterLimit) = 0;

    /** Get the miter limit at joins
    */
    virtual float GetMiterLimit() const = 0;

    /** Clone the Pen object
    */
    virtual std::unique_ptr<IPen> Clone() const = 0;
};

/** Brush interface
*/
class DUI_API IBrush : public SupportWeakCallback
{
public:
    virtual ~IBrush() = default;

    /** Brush type
    */
    enum class BrushType
    {
        kSolid = 0,         //Solid color brush (default)
        kLinearGradient,    //Linear gradient brush
        kRadialGradient     //Radial gradient brush
    };

    /** Clone the brush object
    * @return Newly created brush interface (ownership passes to the caller)
    */
    virtual std::unique_ptr<IBrush> Clone() const = 0;

    /** Get the brush type
    */
    virtual BrushType GetBrushType() const = 0;

    /** Get the brush color (for gradient brushes, the start color)
    */
    virtual UiColor GetColor() const = 0;

    /** Set the brush to a solid color brush
    */
    virtual void SetSolid(UiColor color) = 0;

    /** Set the brush to a linear gradient: from the start color (GetColor) to the end color
    * @param [in] endColor End color
    * @param [in] startPt Gradient start point (canvas coordinates)
    * @param [in] endPt Gradient end point (canvas coordinates)
    */
    virtual void SetLinearGradient(UiColor endColor, const UiPointF& startPt, const UiPointF& endPt) = 0;

    /** Set the brush to a radial gradient: from the start color (GetColor) to the end color
    * @param [in] endColor End color
    * @param [in] center Gradient center point (canvas coordinates)
    * @param [in] radius Gradient radius
    */
    virtual void SetRadialGradient(UiColor endColor, const UiPointF& center, float radius) = 0;
};

/** Path interface
*/
class IMatrix;
class DUI_API IPath : public SupportWeakCallback
{
public:    
    virtual ~IPath() = default;

    /** Fill type: how regions formed by intersecting paths or curves are filled
    */
    enum class FillType 
    {
        /** Interior is determined by the parity of edge crossings (even-odd fill rule)
        */
        kEvenOdd        = 0, //FillModeAlternate

        /** Interior is determined by the non-zero sum of signed edge crossings (non-zero fill rule)
        */
        kWinding        = 1, //FillModeWinding

        /** Same as kEvenOdd, but paints the outside of the path instead of the inside
        */
        kInverseEvenOdd    = 2,

        /** Same as kWinding, but paints the outside of the path instead of the inside
        */
        kInverseWinding    = 3
    };

    /** Set the fill type
    */
    virtual void SetFillType(FillType mode) = 0;

    /** Get the fill type
    */
    virtual FillType GetFillType() const = 0;

    /** Add a line to the current figure of this path
    * @param [in] x1 X coordinate of the line start
    * @param [in] y1 Y coordinate of the line start
    * @param [in] x2 X coordinate of the line end
    * @param [in] y2 Y coordinate of the line end
    */
    virtual void AddLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2) = 0;
    virtual void AddLine(float x1, float y1, float x2, float y2) = 0;

    /** Add a series of connected lines to the current figure of this path
    * @param [in] points Array of line start/end points; the first point is the start of the first line,
                         the last point in the array is the end of the last line.
                         Every other point is used as the end of one line and the start of the next.
    * @param [in] count Number of elements in the point array
    */
    virtual void AddLines(const UiPoint* points, int32_t count) = 0;
    virtual void AddLines(const UiPointF* points, int32_t count) = 0;

    /** Add a Bézier curve spline to the current figure of this path
    *    A freeform Bézier curve is specified by four points:
    *    Two endpoints (p1[x1,y1] and p2[x4,y4]) and two control points (c1[x2,y2] and c2[x3,y3]).
    *     The curve starts at p1 and ends at p2.
    *     The curve does not pass through the control points, but the control points act like magnets, pulling the curve in a direction and shaping its bend.
    * @param [in] x1 X coordinate of the start point
    * @param [in] y1 Y coordinate of the start point
    * @param [in] x2 X coordinate of the first control point
    * @param [in] y2 Y coordinate of the first control point
    * @param [in] x3 X coordinate of the second control point
    * @param [in] y3 Y coordinate of the second control point
    * @param [in] x4 X coordinate of the end point
    * @param [in] y4 Y coordinate of the end point
    */
    virtual void AddBezier(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, int32_t x4, int32_t y4) = 0;
    virtual void AddBezier(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4) = 0;

    /** Add a sequence of connected Bézier splines to the current figure of this path
    * @param [in] points Pointer to an array of start, end, and control points for connected splines.
    *                   The first spline is built from the first point to the fourth point in the array, using the second and third points as control points.
    *                     Each subsequent spline in the sequence needs only three more points:
    *                    the end point of the previous spline serves as the start, the next two points are control points, and the third is the end point.
    * @param [in] count Number of elements in the array; must satisfy count == 1 + 3 * n (n is the number of splines, n >= 1)
    */
    virtual void AddBeziers(const UiPoint* points, int32_t count) = 0;
    virtual void AddBeziers(const UiPointF* points, int32_t count) = 0;

    /** Add a rectangle to this path
    * @param [in] rect Rectangle region
    */
    virtual void AddRect(const UiRect& rect) = 0;
    virtual void AddRect(const UiRectF& rect) = 0;

    /** Add an ellipse to this path
    * @param [in] rect Bounding rectangle of the ellipse
    *             left   X coordinate of the ellipse bounding box's top-left corner
    *             top    Y coordinate of the ellipse bounding box's top-left corner
    *             right  left + width of the ellipse bounding rectangle
    *             bottom top + height of the ellipse bounding rectangle
    */
    virtual void AddEllipse(const UiRect& rect) = 0;
    virtual void AddEllipse(const UiRectF& rect) = 0;

    /** Add an elliptical arc to this path
    * @param [in] rect Bounding rectangle of the ellipse
    * @param [in] startAngle Clockwise angle from the ellipse's horizontal axis to the arc start (in degrees)
    * @param [in] sweepAngle Clockwise angle from the start (startAngle) to the arc end (in degrees)
    */
    virtual void AddArc(const UiRect& rect, float startAngle, float sweepAngle) = 0;
    virtual void AddArc(const UiRectF& rect, float startAngle, float sweepAngle) = 0;

    /** Add a polygon to this path
    * @param [in] points Array of points defining the polygon vertices
    * @param [in] count Number of elements in the array
    */
    virtual void AddPolygon(const UiPoint* points, int32_t count) = 0;
    virtual void AddPolygon(const UiPointF* points, int32_t count) = 0;

    /** Apply a matrix transform to the path (rotation, etc.)
    * @param [in] pMatrix Matrix interface
    */
    virtual void Transform(const IMatrix* pMatrix) = 0;

    /** Get the bounding rectangle of this path
    * @param [in] pen Associated Pen object; may be nullptr. If non-null, the bounds expand outward by half the line width
    * @return Bounding rectangle of the path (rounded outward to include all pixels of the path)
    */
    virtual UiRect GetBounds(const IPen* pen) const = 0;

    /** Close the current figure
    */
    virtual void Close() = 0;

    /** Reset Path data
    */
    virtual void Reset() = 0;

    /** Clone the Path object
    */
    virtual std::unique_ptr<IPath> Clone() const = 0;
};

/** 3x3 matrix interface
*/
class DUI_API IMatrix : public SupportWeakCallback
{
public:
    virtual ~IMatrix() = default;

    /** Translate (sets the current matrix to a pure translation, overwriting previous transforms)
    * Note: This method and Scale/Rotate/Skew below "set" the matrix; they do not compose transforms.
    *       To combine multiple transforms, create separate matrices and compose them in order with Concat.
    * @param [in] offsetX Translation offset along the X axis
    * @param [in] offsetY Translation offset along the Y axis
    */
    virtual void Translate(float offsetX, float offsetY) = 0;

    /** Scale (centered at the origin; sets the current matrix, overwriting previous transforms)
    * @param [in] scaleX Scale factor along the X axis
    * @param [in] scaleY Scale factor along the Y axis
    */
    virtual void Scale(float scaleX, float scaleY) = 0;

    /** Scale (centered at (px, py); sets the current matrix, overwriting previous transforms)
    * @param [in] scaleX Scale factor along the X axis
    * @param [in] scaleY Scale factor along the Y axis
    * @param [in] px Center point on the X axis
    * @param [in] py Center point on the Y axis
    */
    virtual void Scale(float scaleX, float scaleY, float px, float py) = 0;

    /** Rotate (centered at the origin; sets the current matrix, overwriting previous transforms)
    * @param [in] angle Rotation angle in degrees; positive is clockwise, negative is counterclockwise
    */
    virtual void Rotate(float angle) = 0;

    /** Rotate around (px, py) (sets the current matrix, overwriting previous transforms)
    * @param [in] angle Rotation angle in degrees; positive is clockwise, negative is counterclockwise
    * @param [in] px X coordinate of the rotation center
    * @param [in] py Y coordinate of the rotation center
    */
    virtual void RotateAt(float angle, float px, float py) = 0;

    /** Skew (centered at the origin; sets the current matrix, overwriting previous transforms)
    * @param [in] kx X-axis skew factor
    * @param [in] ky Y-axis skew factor
    */
    virtual void Skew(float kx, float ky) = 0;

    /** Skew (centered at (px, py); sets the current matrix, overwriting previous transforms)
    * @param [in] kx X-axis skew factor
    * @param [in] ky Y-axis skew factor
    * @param [in] px Center point on the X axis
    * @param [in] py Center point on the Y axis
    */
    virtual void Skew(float kx, float ky, float px, float py) = 0;

    /** Reset to the identity matrix (cancels all transforms)
    */
    virtual void Reset() = 0;

    /** Compose another matrix's transform onto the current transform (current transform first, then pMatrix)
    * @param [in] pMatrix Matrix to compose; must not be nullptr
    */
    virtual void Concat(const IMatrix* pMatrix) = 0;

    /** Invert the matrix in place
    * @return true on success; returns false if the matrix is not invertible (contents unchanged)
    */
    virtual bool Invert() = 0;

    /** Check whether the matrix is the identity matrix
    */
    virtual bool IsIdentity() const = 0;

    /** Apply the current transform to a point
    * @param [in] pt Original point coordinates
    * @return Transformed point coordinates
    */
    virtual UiPointF MapPoint(const UiPointF& pt) const = 0;
};

/** DPI conversion helper interface used by the render interface
*/
class DUI_API IRenderDpi : public SupportWeakCallback
{
public:
    virtual ~IRenderDpi() = default;

    /** Scale an integer according to the UI scale factor
    * @param [in] iValue Integer value
    * @return Scaled value
    */
    virtual int32_t GetScaleInt(int32_t iValue) const = 0;

    /** Scale an integer according to the UI scale factor
    * @param [in] fValue Floating-point value
    * @return Scaled value
    */
    virtual float GetScaleFloat(float fValue) const = 0;
};

typedef std::shared_ptr<IRenderDpi> IRenderDpiPtr;

/** Paint callback interface
*/
class DUI_API IRenderPaint
{
public:
    /** Virtual destructor: this class is a polymorphic base (derived objects are passed via IRenderPaint*)
    *   A virtual destructor is required so deleting a derived object through a base pointer destroys it completely
    */
    virtual ~IRenderPaint() = default;

    /** Perform painting through the callback interface
    * @param [in] rcPaint Region to paint (client-area coordinates)
    */
    virtual bool DoPaint(const UiRect& rcPaint) = 0;

    /** Callback to get the current window opacity value
    */
    virtual uint8_t GetLayeredWindowAlpha() = 0;

    /** Get the UI region that needs painting, to enable partial painting
    * @param [out] rcUpdate Receives the rectangle of the region to paint
    * @return true if partial painting is supported, false otherwise
    */
    virtual bool GetUpdateRect(UiRect& rcUpdate) const = 0;

    /** Get the list of UI regions that need painting, enabling finer-grained partial painting (multiple disjoint dirty rectangles)
    *   Default implementation: falls back to the single rectangle returned by GetUpdateRect for compatibility
    * @param [out] rcUpdateList Receives the list of rectangles to paint (client-area coordinates); rectangles may overlap
    * @return true if partial painting is supported; false if not (the entire client area must be painted)
    */
    virtual bool GetUpdateRects(std::vector<UiRect>& rcUpdateList) const
    {
        rcUpdateList.clear();
        UiRect rcUpdate;
        if (!GetUpdateRect(rcUpdate) || rcUpdate.IsEmpty()) {
            return false;
        }
        rcUpdateList.push_back(rcUpdate);
        return true;
    }

    /** Whether only the window back buffer needs to be re-presented (without repainting the UI)
    *   Used for window exposure, occlusion recovery, restore from minimized, etc., when the back buffer content is still valid:
    *   the buffer only needs to be presented to the window again, without re-rasterizing the whole control tree.
    *   Defaults to false for compatibility with existing implementations.
    */
    virtual bool IsPresentOnly() const
    {
        return false;
    }
};

/** Determine whether only the window back buffer needs to be re-presented (without repainting the UI)
* @param [in] bBackBufferValid Whether the back buffer content is complete and valid
* @param [in] bContentDirty Whether the UI content changed (needs repainting)
* @param [in] bHasUpdateRect Whether there is any dirty region waiting to be painted
* @return true if the back buffer can be presented directly, skipping the UI repaint
*/
inline bool CanPresentBackBufferOnly(bool bBackBufferValid, bool bContentDirty, bool bHasUpdateRect)
{
    return bBackBufferValid && !bContentDirty && !bHasUpdateRect;
}

/** Raster operation code
 *
 *  Behavior and limitations of each mode (details may differ between render backends, but semantics stay consistent):
 *   kSrcCopy   Overwrite the destination region with the source image (fully supported; the source Alpha channel participates in blending)
 *   kDstInvert Invert destination region colors (255 - dst); the source image only determines the drawing region,
 *              its pixel colors are not involved (fully supported)
 *   kSrcInvert XOR the source image with the destination region (approximate: the Skia backend uses the kXor blend mode,
 *              which performs XOR composition by Alpha coverage and is not equivalent to per-channel bitwise XOR,
 *              so pixel-exact results are not guaranteed to match GDI)
 *   kSrcAnd    Keep only the source image within the destination region (approximate: not fully equivalent to bitwise AND,
 *              pixel-exact results are not guaranteed)
 */
enum class DUI_API RopMode
{
    kSrcCopy,    //Overwrite the destination region with the source image
    kDstInvert,  //Invert destination region colors (source image only defines the drawing region)
    kSrcInvert,  //XOR the source image with the destination region (approximate; see notes above)
    kSrcAnd      //Keep only the source image within the destination region (approximate; see notes above)
};

/** Text drawing format flags
*/
enum DUI_API DrawStringFormat
{
    TEXT_LEFT           = 0x0001,   //Horizontal alignment: left
    TEXT_HCENTER        = 0x0002,   //Horizontal alignment: center
    TEXT_RIGHT          = 0x0004,   //Horizontal alignment: right
    TEXT_HJUSTIFY       = 0x0008,   //Horizontal alignment: justified
    TEXT_HALIGN_ALL     = TEXT_LEFT | TEXT_HCENTER | TEXT_RIGHT | TEXT_HJUSTIFY,

    TEXT_TOP            = 0x0010,   //Vertical alignment: top
    TEXT_VCENTER        = 0x0020,   //Vertical alignment: middle
    TEXT_BOTTOM         = 0x0040,   //Vertical alignment: bottom
    TEXT_VJUSTIFY       = 0x0080,   //Vertical alignment: justified
    TEXT_VALIGN_ALL     = TEXT_TOP | TEXT_VCENTER | TEXT_BOTTOM | TEXT_VJUSTIFY,

    TEXT_SINGLELINE     = 0x0100,   //Single-line text
    TEXT_NOCLIP         = 0x0200,   //Do not set a clipping region when drawing
    TEXT_WORD_WRAP      = 0x0400,   //Word wrap (only supported by IRender::DrawRichText; other text drawing functions do not support it)

    TEXT_VERTICAL       = 0x0800,   //Draw text vertically, top to bottom and right to left

    TEXT_PATH_ELLIPSIS  = 0x4000,   //If the drawing area is too small, elide text in the middle with "...", like a file path
    TEXT_END_ELLIPSIS   = 0x8000    //If the drawing area is too small, elide text at the end with "..."
};

/** Inline image information (for the <img> tag)
*/
struct DUI_API RichTextImageInfo
{
    /** Image bitmap
    */
    std::shared_ptr<IBitmap> m_pImage;

    /** Display width in pixels; 0 means use the bitmap's original width
    */
    int32_t m_nWidth = 0;

    /** Display height in pixels; 0 means use the bitmap's original height
    */
    int32_t m_nHeight = 0;
};

/** Attribute index table for rich text: stores fonts, colors, and inline images referenced by text runs
 *
 *  RichTextData stores only indices (uint16_t); the actual font objects, color values, and images are stored in this table,
 *  shared between the data provider (RichEdit2 / RichText) and the drawing cache.
 *  This way each text run no longer duplicates SharePtr<UiFontEx> (16B) and two UiColor values (8B),
 *  avoiding duplicate storage of the same font/color in every text run.
 */
class DUI_API RichTextAttrTable
{
public:
    RichTextAttrTable() = default;

    /** Add a font (deduplicated by font attributes)
     * @param [in] pFont Font attributes; may be nullptr
     * @return Font index, starting at 1; 0 means no font is set
     */
    uint16_t AddFont(const UiFontEx* pFont)
    {
        if (pFont == nullptr) {
            return 0;
        }
        for (size_t nIndex = 0; nIndex < m_fontList.size(); ++nIndex) {
            const UiFontEx* pExistFont = m_fontList[nIndex].get();
            if ((pExistFont != nullptr) && (*pExistFont == *pFont)) {
                return (uint16_t)(nIndex + 1);
            }
        }
        SharePtr<UiFontEx> spFontInfo(new UiFontEx);
        spFontInfo->CopyFrom(*pFont);
        m_fontList.push_back(spFontInfo);
        return (uint16_t)m_fontList.size();
    }

    /** Add a color (deduplicated by color value)
     * @param [in] color Color value
     * @return Color index, starting at 1; 0 means no color is set (empty color)
     */
    uint16_t AddColor(const UiColor& color)
    {
        if (color.IsEmpty()) {
            return 0;
        }
        for (size_t nIndex = 0; nIndex < m_colorList.size(); ++nIndex) {
            if (m_colorList[nIndex] == color) {
                return (uint16_t)(nIndex + 1);
            }
        }
        m_colorList.push_back(color);
        return (uint16_t)m_colorList.size();
    }

    /** Add an inline image (deduplicated by image pointer and display size)
     * @param [in] pImage Image bitmap
     * @param [in] nWidth Display width; 0 means use the original width
     * @param [in] nHeight Display height; 0 means use the original height
     * @return Image index, starting at 1; 0 means no image
     */
    uint16_t AddImage(const std::shared_ptr<IBitmap>& pImage, int32_t nWidth, int32_t nHeight)
    {
        if (pImage == nullptr) {
            return 0;
        }
        for (size_t nIndex = 0; nIndex < m_imageList.size(); ++nIndex) {
            const RichTextImageInfo& existImage = m_imageList[nIndex];
            if ((existImage.m_pImage == pImage) &&
                (existImage.m_nWidth == nWidth) &&
                (existImage.m_nHeight == nHeight)) {
                return (uint16_t)(nIndex + 1);
            }
        }
        RichTextImageInfo imageInfo;
        imageInfo.m_pImage = pImage;
        imageInfo.m_nWidth = nWidth;
        imageInfo.m_nHeight = nHeight;
        m_imageList.push_back(imageInfo);
        return (uint16_t)m_imageList.size();
    }

    /** Get a font
     * @param [in] nIndex Font index
     * @return Font attributes; returns nullptr if the index is invalid
     */
    const UiFontEx* GetFont(uint16_t nIndex) const
    {
        if ((nIndex == 0) || ((size_t)nIndex > m_fontList.size())) {
            return nullptr;
        }
        return m_fontList[nIndex - 1].get();
    }

    /** Get a color
     * @param [in] nIndex Color index
     * @return Color value; returns an empty color if the index is invalid
     */
    UiColor GetColor(uint16_t nIndex) const
    {
        if ((nIndex == 0) || ((size_t)nIndex > m_colorList.size())) {
            return UiColor();
        }
        return m_colorList[nIndex - 1];
    }

    /** Get information about an inline image
     * @param [in] nIndex Image index
     * @return Image information; returns empty info (m_pImage is nullptr) if the index is invalid
     */
    const RichTextImageInfo& GetImage(uint16_t nIndex) const
    {
        static const RichTextImageInfo g_emptyImageInfo;
        if ((nIndex == 0) || ((size_t)nIndex > m_imageList.size())) {
            return g_emptyImageInfo;
        }
        return m_imageList[nIndex - 1];
    }

    /** Check whether the fonts in two tables are identical (used to compare drawing cache data)
     */
    static bool IsFontEqual(const RichTextAttrTable& first, uint16_t nFirstIndex,
                            const RichTextAttrTable& second, uint16_t nSecondIndex)
    {
        const UiFontEx* pFirstFont = first.GetFont(nFirstIndex);
        const UiFontEx* pSecondFont = second.GetFont(nSecondIndex);
        if (pFirstFont == pSecondFont) {
            return true;
        }
        if ((pFirstFont == nullptr) || (pSecondFont == nullptr)) {
            return false;
        }
        return *pFirstFont == *pSecondFont;
    }

    /** Check whether the colors in two tables are identical
     */
    static bool IsColorEqual(const RichTextAttrTable& first, uint16_t nFirstIndex,
                             const RichTextAttrTable& second, uint16_t nSecondIndex)
    {
        return first.GetColor(nFirstIndex) == second.GetColor(nSecondIndex);
    }

    /** Check whether the images in two tables are identical
     */
    static bool IsImageEqual(const RichTextAttrTable& first, uint16_t nFirstIndex,
                             const RichTextAttrTable& second, uint16_t nSecondIndex)
    {
        const RichTextImageInfo& firstImage = first.GetImage(nFirstIndex);
        const RichTextImageInfo& secondImage = second.GetImage(nSecondIndex);
        return (firstImage.m_pImage == secondImage.m_pImage) &&
               (firstImage.m_nWidth == secondImage.m_nWidth) &&
               (firstImage.m_nHeight == secondImage.m_nHeight);
    }

    /** Clear all data
     */
    void Clear()
    {
        m_fontList.clear();
        m_colorList.clear();
        m_imageList.clear();
    }

    /** Clear and release capacity (for cases where memory should be returned, such as clearing text or hiding a control)
    */
    void Release()
    {
        std::vector<SharePtr<UiFontEx>>().swap(m_fontList);
        std::vector<UiColor>().swap(m_colorList);
        std::vector<RichTextImageInfo>().swap(m_imageList);
    }

    /** Swap the data of two tables
     */
    void Swap(RichTextAttrTable& other)
    {
        m_fontList.swap(other.m_fontList);
        m_colorList.swap(other.m_colorList);
        m_imageList.swap(other.m_imageList);
    }

    /** Number of fonts (excluding index 0)
     */
    size_t GetFontCount() const { return m_fontList.size(); }

private:
    /** Font list (index 0 is unused)
    */
    std::vector<SharePtr<UiFontEx>> m_fontList;

    /** Color list (index 0 is unused)
    */
    std::vector<UiColor> m_colorList;

    /** Inline image list (index 0 is unused)
    */
    std::vector<RichTextImageInfo> m_imageList;
};

/** Rich text data
*/
class RichTextData
{
public:
    /** Text content (the caller guarantees the lifetime of the memory pointed to by the string)
    */
    std::wstring_view m_textView;

    /** Font index (return value of RichTextAttrTable::AddFont; 0 means no font is set)
    */
    uint16_t m_nFontIndex = 0;

    /** Text color index (0 means no color is set; use the default color)
    */
    uint16_t m_nTextColorIndex = 0;

    /** Background color index (0 means no background color)
    */
    uint16_t m_nBgColorIndex = 0;

    /** Inline image index (0 means no image)
    */
    uint16_t m_nImageIndex = 0;

    /** Line spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of font size), used to scale line spacing
    */
    float m_fRowSpacingMul = 1.0f;

    /** Line spacing addition: a fixed extra pixel value (default is usually 0), added as a fixed offset on top of the proportional adjustment
    */
    float m_fRowSpacingAdd = 0.0f;

    /** Letter spacing in pixels; 0 means use the font's default spacing
    */
    float m_fLetterSpacing = 0.0f;

    /** Baseline offset in pixels: negative goes up (superscript), positive goes down (subscript); used for <sup>/<sub>
    */
    int32_t m_nBaselineOffset = 0;

    /** First-line indent in pixels; applies only to the first line of a paragraph
    */
    int32_t m_nFirstLineIndent = 0;

    /** Maximum number of lines to display (0 means unlimited)
    */
    int32_t m_nMaxLines = 0;

    /** Text drawing properties (including text alignment; see enum DrawStringFormat)
    */
    uint16_t m_textStyle = 0;

    /** Whether to show an ellipsis when exceeding the maximum line count: true shows an ellipsis, false clips directly
    */
    bool m_bTextOverflowEllipsis = true;

    /** Whether the drawing cache is built for the full text width (not cropped to the visible width)
        Defaults to false, so the cache only contains content within the visible width;
        controls that support horizontal scrolling (such as RichEdit2) must set this to true; otherwise the cache excludes text beyond the first screen,
        and newly exposed areas after horizontal scrolling will appear blank
    */
    bool m_bCacheFullTextWidth = false;

    /** Whether to draw a horizontal divider line (for the <hr> tag)
    */
    bool m_bHorizontalRule = false;
};

/** Drawing data for rich text: text run list + index table of fonts/colors/images
*/
class DUI_API RichTextDataList
{
public:
    /** Text run list
    */
    std::vector<RichTextData> m_data;

    /** Fonts/colors/images referenced by text runs
    */
    RichTextAttrTable m_attrs;

public:
    /** Clear
    */
    void Clear()
    {
        m_data.clear();
        m_attrs.Clear();
    }

    /** Clear and release capacity (for cases where memory should be returned, such as clearing text or hiding a control)
    */
    void Release()
    {
        std::vector<RichTextData>().swap(m_data);
        m_attrs.Release();
    }

    /** Whether it is empty
    */
    bool IsEmpty() const { return m_data.empty(); }

    /** Number of text runs
    */
    size_t Size() const { return m_data.size(); }

    /** Reserve capacity
    */
    void Reserve(size_t nCount) { m_data.reserve(nCount); }

    /** Add a text run
    */
    void PushBack(const RichTextData& data) { m_data.push_back(data); }

    /** Swap two data objects (text runs and attribute index table are swapped together)
    */
    void Swap(RichTextDataList& other)
    {
        m_data.swap(other.m_data);
        m_attrs.Swap(other.m_attrs);
    }

    /** Get a text run
    */
    RichTextData& operator[](size_t nIndex) { return m_data[nIndex]; }
    const RichTextData& operator[](size_t nIndex) const { return m_data[nIndex]; }
};

/** Flags for a drawn character
*/
enum RichTextCharFlag: uint8_t
{
    kIsIgnoredChar  = 0x01,     //Current character is not drawn
    kIsLowSurrogate = 0x02,     //Character is a low surrogate (a glyph represented by two Unicode code units in UTF16, each glyph occupying 1 or 2 Unicode characters)
    kIsReturn       = 0x04,     //Whether the current character is carriage return '\r'
    kIsNewLine      = 0x08,     //Whether the current character is newline '\n'
};

/** Layout info for characters in a line: each character stores its "x offset from the line's left edge" and 4 attribute flag bits
*   Storage layout:
*   (1) Regular line: x offset is stored as uint16 (unit 1/8 pixel, maximum representable line width 8191 pixels), about 2B per character;
*   (2) Ultra-wide line: if the range above is exceeded during construction, the line automatically switches to 32-bit offsets (stored as two uint16 values),
*        representing line widths up to about 536 million pixels with **no single-line width limit**, about 4B per character (same as before compression, no regression);
*   Attribute flags use sparse storage: only characters with non-zero attributes are recorded (4B each); ordinary text usually only has the trailing newline per line.
*   Note: Offsets are rounded values of absolute positions; error does not accumulate with character count (per-character error <= 1/16 pixel).
*/
class DUI_API RichTextCharLayout
{
public:
    /** Storage unit of x offset: 1/8 pixel */
    static constexpr uint32_t kOffsetUnit = 8;

    /** Maximum raw x offset for a regular line (range representable by uint16) */
    static constexpr uint32_t kOffsetMaxValue = 0xFFFF;

public:
    /** Character count
    */
    size_t CharCount() const
    {
        return m_bWide ? (m_xOffsets.size() / 2) : m_xOffsets.size();
    }

    /** Whether it is empty
    */
    bool Empty() const { return m_xOffsets.empty(); }

    /** Whether ultra-wide line storage is active
    */
    bool IsWideRow() const { return m_bWide; }

    /** Clear
    */
    void Clear()
    {
        m_xOffsets.clear();
        m_charFlags.clear();
        m_fLastCharWidth = 0.0f;
        m_bWide = false;
    }

    /** Reserve capacity
    * @param [in] nCharCount Number of characters in this line
    */
    void Reserve(size_t nCharCount)
    {
        //x offsets must be reserved: almost every character writes one
        m_xOffsets.reserve(nCharCount * (m_bWide ? 2 : 1));
        //Attribute flags are sparse (ordinary text usually only has the trailing newline per line), so do not reserve:
        //reserving would cause one fixed-size heap allocation per line, offsetting the compression benefit
    }

    /** Add a character
    * @param [in] xOffset X offset of this character from the line's left edge (pixels)
    * @param [in] charWidth Width of this character (pixels)
    * @param [in] charFlag Attribute flags for this character (RichTextCharFlag)
    */
    void PushBack(float xOffset, float charWidth, uint8_t charFlag)
    {
        const uint32_t nRawOffset = ToRawOffset(xOffset);
        if (!m_bWide && (nRawOffset > kOffsetMaxValue)) {
            ConvertToWideRow();
        }
        if (m_bWide) {
            m_xOffsets.push_back((uint16_t)(nRawOffset & 0xFFFF));
            m_xOffsets.push_back((uint16_t)((nRawOffset >> 16) & 0xFFFF));
        }
        else {
            m_xOffsets.push_back((uint16_t)nRawOffset);
        }
        m_fLastCharWidth = charWidth;
        if (charFlag != 0) {
            const uint32_t nIndex = (uint32_t)(CharCount() - 1);
            m_charFlags.push_back((nIndex << 8) | (uint32_t)charFlag);
        }
    }

    /** Get the character's x offset from the line's left edge (pixels)
    * @param [in] nIndex Character index; CharCount() returns the line width (right edge of the last character)
    */
    float CharX(size_t nIndex) const
    {
        const size_t nCount = CharCount();
        if (nCount == 0) {
            return 0.0f;
        }
        if (nIndex >= nCount) {
            return ((float)GetRawOffset(nCount - 1) / (float)kOffsetUnit) + m_fLastCharWidth;
        }
        return (float)GetRawOffset(nIndex) / (float)kOffsetUnit;
    }

    /** Get the character width (pixels)
    */
    float CharWidth(size_t nIndex) const
    {
        const size_t nCount = CharCount();
        if (nIndex >= nCount) {
            return 0.0f;
        }
        if (nIndex + 1 >= nCount) {
            return m_fLastCharWidth;
        }
        return (float)(GetRawOffset(nIndex + 1) - GetRawOffset(nIndex)) / (float)kOffsetUnit;
    }

    /** Get the character's attribute flags
    */
    uint8_t CharFlag(size_t nIndex) const
    {
        if (m_charFlags.empty()) {
            return 0;
        }
        const uint32_t nKey = (uint32_t)nIndex;
        auto iter = std::lower_bound(m_charFlags.begin(), m_charFlags.end(), nKey,
                                     [](uint32_t nValue, uint32_t nFind) {
                                         return (nValue >> 8) < nFind;
                                     });
        if ((iter != m_charFlags.end()) && (((*iter) >> 8) == nKey)) {
            return (uint8_t)((*iter) & 0xFF);
        }
        return 0;
    }

    /** Whether the character is a carriage return
    */
    bool IsReturn(size_t nIndex) const { return (CharFlag(nIndex) & RichTextCharFlag::kIsReturn) != 0; }

    /** Whether the character is a newline
    */
    bool IsNewLine(size_t nIndex) const { return (CharFlag(nIndex) & RichTextCharFlag::kIsNewLine) != 0; }

    /** Whether the character is a non-drawn character
    */
    bool IsIgnoredChar(size_t nIndex) const { return (CharFlag(nIndex) & RichTextCharFlag::kIsIgnoredChar) != 0; }

    /** Whether the character is a low surrogate
    */
    bool IsLowSurrogate(size_t nIndex) const { return (CharFlag(nIndex) & RichTextCharFlag::kIsLowSurrogate) != 0; }

    /** Check whether the contents of two character tables are identical
    */
    bool operator==(const RichTextCharLayout& r) const
    {
        return (m_bWide == r.m_bWide) &&
               (m_xOffsets == r.m_xOffsets) &&
               (m_charFlags == r.m_charFlags) &&
               (m_fLastCharWidth == r.m_fLastCharWidth);
    }
    bool operator!=(const RichTextCharLayout& r) const { return !((*this) == r); }

private:
    /** Convert a pixel value to the raw offset value stored internally
    */
    uint32_t ToRawOffset(float xOffset) const
    {
        //Guard against invalid input: converting a negative float to an unsigned integer is undefined behavior, so treat it as 0
        if (!(xOffset > 0.0f)) { //Also handles NaN
            return 0;
        }
        const float fValue = (xOffset * (float)kOffsetUnit) + 0.5f;
        if (fValue >= 4294967040.0f) { //Prevent exceeding the uint32 range (float cannot represent values above this precisely)
            return 0xFFFFFFFF;
        }
        return (uint32_t)fValue;
    }

    /** Get the raw offset value stored internally
    */
    uint32_t GetRawOffset(size_t nIndex) const
    {
        if (m_bWide) {
            return (uint32_t)m_xOffsets[nIndex * 2] | ((uint32_t)m_xOffsets[nIndex * 2 + 1] << 16);
        }
        return m_xOffsets[nIndex];
    }

    /** Switch to ultra-wide line storage (32-bit offset per character; triggers at most once per line)
    */
    void ConvertToWideRow()
    {
        const size_t nCount = CharCount();
        std::vector<uint16_t> xOffsets;
        xOffsets.resize(nCount * 2);
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            const uint32_t nRawOffset = m_xOffsets[nIndex];
            xOffsets[nIndex * 2] = (uint16_t)(nRawOffset & 0xFFFF);
            xOffsets[nIndex * 2 + 1] = (uint16_t)((nRawOffset >> 16) & 0xFFFF);
        }
        m_xOffsets.swap(xOffsets);
        m_bWide = true;
    }

private:
    /** Character x offsets (regular line: one uint16 per character; ultra-wide line: two uint16 per character)
    */
    std::vector<uint16_t> m_xOffsets;

    /** Character attribute flags, sorted by character index ascending; each element is (charIndex << 8) | flags
    */
    std::vector<uint32_t> m_charFlags;

    /** Width of the last character in pixels, used to compute the last character's width and the line width
    */
    float m_fLastCharWidth = 0.0f;

    /** Whether ultra-wide line storage is active
    */
    bool m_bWide = false;
};

/** Basic information for a logical line (a line displayed within the rectangle; a physical line may map to multiple logical lines when word wrap is enabled)
*/
struct RichTextRowInfo
{
    /** Number of characters in this line and character attributes (compact storage: each character stores only its inline x offset and sparse attribute bits)
    */
    RichTextCharLayout m_charInfo;

    /** Rectangle occupied by this line's text
    */
    UiRectF m_rowRect;

    /** Left-coordinate offset of this line (supports center and right alignment)
    */
    int32_t m_xOffset = 0;
};

using RichTextRowInfoPtr = SharePtr<RichTextRowInfo>;

/** Text data of a physical line: shares the storage of the whole text and records only this line's offset within it
*   Note: To avoid allocating a string per line, line text shares the storage of the whole text;
*        line text is not guaranteed to be '\0'-terminated (length is recorded in RichTextLineInfo::m_nLineTextLen),
*        so no c_str() interface is provided; callers must access via data() + length to avoid misuse.
*/
class DUI_API RichTextLineText
{
public:
    RichTextLineText() = default;
    ~RichTextLineText() = default;
    RichTextLineText(const RichTextLineText&) = default;
    RichTextLineText& operator=(const RichTextLineText&) = default;

    /** Share the whole text storage and specify the start offset of this line's text
    * @param [in] spText Storage of the whole text (lifetime guaranteed by the shared pointer)
    * @param [in] nOffset Start offset of this line's text within the whole text
    */
    void SetShareText(const std::shared_ptr<const UiStringW>& spText, uint32_t nOffset)
    {
        m_spText = spText;
        m_nOffset = nOffset;
    }

    /** Set the content of this line's text (the text is copied into independent storage)
    */
    RichTextLineText& operator=(const std::wstring_view& textView)
    {
        m_spText = std::make_shared<UiStringW>(std::wstring(textView));
        m_nOffset = 0;
        return *this;
    }

    /** Start address of this line's text data (not guaranteed to be '\0'-terminated; length is recorded by the caller)
    */
    const std::wstring::value_type* data() const
    {
        if (m_spText == nullptr) {
            return L"";
        }
        return m_spText->data() + m_nOffset;
    }

private:
    /** Storage of the whole text (shared by all lines)
    */
    std::shared_ptr<const UiStringW> m_spText;

    /** Start offset of this line's text within the whole text
    */
    uint32_t m_nOffset = 0;
};

/** Text data of a physical line
*/
struct RichTextLineInfo: public NVRefCount<RichTextLineInfo>
{
    /** Length of the text data
    */
    uint32_t m_nLineTextLen = 0;

    /** Text data (shares the whole text storage and records only the offset)
    */
    RichTextLineText m_lineText;

    /** Basic information for a logical line (stored by value to avoid a heap allocation and pointer overhead per logical line)
    */
    std::vector<RichTextRowInfo> m_rowInfo;

    /** Get a view of this line's text
    */
    std::wstring_view GetLineTextView() const
    {
        return std::wstring_view(m_lineText.data(), m_nLineTextLen);
    }
};
typedef SharePtr<RichTextLineInfo> RichTextLineInfoPtr;

/** Physical line data structure
*/
typedef std::vector<RichTextLineInfoPtr> RichTextLineInfoList;

/** Input parameters for physical line data
*/
struct RichTextLineInfoParam
{
    /** Start index of the associated physical line data in this paint operation
    */
    uint32_t m_nStartLineIndex = 0;

    /** Starting line number (logical line number)
    */
    uint32_t m_nStartRowIndex = 0;

    /** Physical line data
    */
    RichTextLineInfoList* m_pLineInfoList = nullptr;
};

/** Drawing cache for DrawRichText
*/
class DrawRichTextCache;

/** Build window for the drawing cache: build only lines near the visible area to avoid creating drawing data for the whole text
*/
struct RichTextDrawWindow
{
    /** First logical line number corresponding to the window (global line number) */
    uint32_t m_nFirstRowIndex = 0;

    /** First physical line number corresponding to the window */
    uint32_t m_nFirstLineNumber = 0;

    /** Top Y coordinate of the first line in the window (content coordinates, origin at the top-left of the text drawing area) */
    int32_t m_nFirstRowTop = 0;

    /** Bottom content Y coordinate of the window: stop building when reaching this value (content coordinates)
        (limits the build range when a single line of text wraps into many logical lines) */
    int32_t m_nBottom = 0;

    /** Total number of logical lines in the whole text (used to detect the last line) */
    uint32_t m_nTotalRowCount = 0;
};

/** Clip region type
*/
enum class RenderClipType
{
    kEmpty, //Empty, no clipping information
    kRect,  //Clip region is a rectangle
    kRegion //Clip region is a Region
};

/** Backend drawing mode
*/
enum class RenderBackendType
{
    /** Draw with CPU
    */
    kRaster_BackendType = 0,

    /** Draw with OpenGL (GPU)
    *   Platform support:
    *   (1) Supported only on Windows and in non-SDL builds; not supported on Windows ARM64 (Skia provides no WGL implementation);
    *       SDL builds (including SDL builds on Windows) do not support this backend and fall back to CPU drawing;
    *   (2) Falls back to CPU drawing automatically when the environment cannot create a GL context (e.g. remote desktop, virtual machines, missing OpenGL driver);
    *       Use the return value of IRender::GetRenderBackendType() for the backend actually in use.
    *   Limitations:
    *   (1) A window drawn with OpenGL cannot be a layered window (a window with the WS_EX_LAYERED style);
    *       the layered style is disabled internally; if it cannot be disabled, drawing falls back to CPU;
    *   (2) Custom shadows are not supported; the system shadow is used instead, or shadows are disabled if system shadows are unsupported;
    *   (3) MSAA sample count and vertical sync (vsync) only take effect in GL drawing mode.
    *   Performance notes:
    *   Multiple windows may use OpenGL drawing on the same thread (the current context is switched internally);
    *   Partial painting is supported (only dirty regions are redrawn), so small animations in large windows can reduce CPU/GPU usage;
    *   However, GPU drawing involves context switching and texture uploads and is not always faster than CPU drawing; evaluate based on your scenario.
    */
    kNativeGL_BackendType = 1,

    /** Metal (macOS native GPU backend; retained from the DUI fork). */
    kMetal_BackendType = 2
};

/** Whether vertical sync is disabled by default in GL drawing mode (true means disabled, false means enabled)
*   Note: This is the single global definition of the default value; all places that use the vsync default must reference this constant,
*   so future changes to the default vsync behavior only need to be made here
*/
constexpr bool kDefaultDisableVsync = true;

/** Parameters used to measure the width and height of a text string
*/
struct MeasureStringParam
{
    int32_t limitWidth = -1;            //Width limit for horizontal text in pixels; -1 means unlimited
                                        //Multi-line text: set a reasonable value; if not set, text will not wrap. Single-line text: ignored
    int32_t limitHeight = -1;           //Height limit for vertical text in pixels; -1 means unlimited
                                        //Multi-line text: set a reasonable value; if not set, text will not wrap. Single-line text: ignored

    IFont* pFont = nullptr;             //Font data interface for the text; must not be nullptr
    uint32_t uFormat = 0;               //Text format; see enum DrawStringFormat
    float fSpacingMul = 1.0f;           //Line spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of font size), used to scale line spacing
    float fSpacingAdd = 0;              //Line spacing addition: a fixed extra pixel value (default is usually 0), added as a fixed offset on top of the proportional adjustment
    float fLetterSpacing = 0;           //Spacing between adjacent characters in pixels; same semantics as RichTextData::m_fLetterSpacing

    bool bUseFontHeight = true;         //When drawing vertically, use the font's default height instead of each glyph's height (all fonts have equal height when displayed)
    bool bRotate90ForAscii = true;      //When drawing vertically, rotate letters, digits, etc. by 90 degrees
};

/** Parameters used when drawing text
*/
struct DrawStringParam
{
    UiRect textRect;        //Rectangle for drawing the text
    UiColor dwTextColor;    //Text color value
    uint8_t uFade = 255;    //Text opacity [0 - 255], multiplied with the Alpha of the text color

    IFont* pFont = nullptr;             //Font of the text
    uint32_t uFormat = 0;               //Text format; see enum DrawStringFormat
    float fSpacingMul = 1.0f;           //Line spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of font size), used to scale line spacing
    float fSpacingAdd = 0;              //Line spacing addition: a fixed extra pixel value (default is usually 0), added as a fixed offset on top of the proportional adjustment
    float fLetterSpacing = 0;           //Spacing between adjacent characters in pixels; same semantics as RichTextData::m_fLetterSpacing

    bool bUseFontHeight = true;         //When drawing vertically, use the font's default height instead of each glyph's height (all fonts have equal height when displayed)
    bool bRotate90ForAscii = true;      //When drawing vertically, rotate letters, digits, etc. by 90 degrees
};

/** Sampling quality when scaling images
*/
enum class ImageSamplingQuality
{
    /** Nearest-neighbor sampling: fastest, with visible aliasing when scaling (default, preserves existing rendering)
    */
    kNearest = 0,

    /** Bilinear sampling: balanced quality and speed, suitable for most scaling scenarios
    */
    kLinear = 1,

    /** Bicubic sampling: best quality, slowest, suitable for high-quality thumbnails
    */
    kCubic = 2,
};

/** Parameters for drawing images (optional parameters besides bitmap, destination rectangle, and source rectangle)
*/
struct ImageDrawParam
{
    /** Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    uint8_t uFade = 255;

    /** Nine-slice drawing padding (the same set of padding is shared by the destination rectangle and source image)
    *   The four values are the inset amounts for the four edges, not a rectangle;
    *   when all four values are 0, the image is stretched normally
    */
    UiMargin rcImageBorder;

    /** Tiling parameters; may be nullptr if not tiling (only applies to the center region of nine-slice drawing)
    */
    const TiledDrawParam* pTiledDrawParam = nullptr;

    /** When nine-slice drawing is used, do not draw the center part (e.g. window shadows only need the border, not the center)
    *   Only effective when rcImageBorder is not all zeros
    */
    bool bWindowShadowMode = false;

    /** Transform matrix for drawing; nullptr means no matrix (mutually exclusive with nine-slice, tiling, and window shadow modes)
    */
    const IMatrix* pMatrix = nullptr;

    /** Current full drawable region (optional; only used to skip painting non-drawable regions for better performance).
    *   Passing UiRect() means unlimited; the render interface then falls back to the current clip region;
    *   when a value is passed, it must cover all regions where this image may be drawn, otherwise parts will be missed
    */
    UiRect rcPaint;
};

/** Blend mode (composition effect when drawing a group)
*/
enum class BlendMode
{
    kSrcOver = 0,   //Source over destination (default)
    kClear,         //Clear the destination region
    kMultiply,      //Multiply
    kScreen,        //Screen
    kXor,           //XOR
    kPlus           //Add (brighten)
};

/** Render interface
*/
class IRenderFactory;
class DUI_API IRender : public SupportWeakCallback
{
public:
    virtual ~IRender() = default;

    /** Get the backend rendering type
    */
    virtual RenderBackendType GetRenderBackendType() const = 0;

    /** Get the canvas width
    */
    virtual int32_t GetWidth() const = 0;

    /** Get the canvas height
    */
    virtual int32_t GetHeight() const = 0;

    /** Resize the canvas
    */
    virtual bool Resize(int32_t width, int32_t height) = 0;

    /** Set the viewport origin offset,
     *  adds ptOffset.x to the current viewport origin x to form the new origin x;
     *  adds ptOffset.y to the current viewport origin y to form the new origin y;
     * @param [in] ptOffset Viewport origin offset
     * @return Previous viewport origin coordinates (x,y)
     * @note The viewport origin is used for scrolling etc.: once set, client coordinates passed to all drawing interfaces are translated,
     *       so client coordinate pt is displayed at device coordinate (pt - viewportOrigin)
     */
    virtual UiPoint OffsetWindowOrg(UiPoint ptOffset) = 0;

    /** Map point (pt.x, pt.y) to viewport origin (0, 0)
     * @return Previous viewport origin coordinates (x,y)
     */
    virtual UiPoint SetWindowOrg(UiPoint pt) = 0;

    /** Get the viewport origin coordinates (x,y)
     * @return Current viewport origin coordinates (x,y)
     */
    virtual UiPoint GetWindowOrg() const = 0;

    /** Set the canvas transform matrix (replaces the current transform)
    * @param [in] pMatrix Transform matrix; nullptr resets to the identity matrix
    */
    virtual void SetTransform(const IMatrix* pMatrix) = 0;

    /** Compose a transform matrix onto the current canvas transform (current transform first, then pMatrix)
    * @param [in] pMatrix Transform matrix; nullptr does nothing
    */
    virtual void ConcatMatrix(const IMatrix* pMatrix) = 0;

    /** Set the blend mode for subsequent drawing (default kSrcOver)
    * @param [in] blendMode Blend mode
    */
    virtual void SetBlendMode(BlendMode blendMode) = 0;

    /** Get the blend mode used for current drawing
    */
    virtual BlendMode GetBlendMode() const = 0;
    
    /** Save the current device context state (including clip region, transform matrix, etc.)
    * @param [out] nState Returns the saved state token, passed to RestoreClip
    */
    virtual void SaveClip(int32_t& nState) = 0;

    /** Restore the device context to the state corresponding to the given token (clearing clip regions set after that state)
    * @param [in] nState State token (returned by SaveClip / ClipRect / ClipRoundRect / ClipPath)
    * @note Supports nesting: any previously saved token may be passed, discarding all saved states after it;
    *       invalid tokens (<= 0) do nothing
    */
    virtual void RestoreClip(int32_t nState) = 0;

    /** Set a rectangular clip region and save the current device context state
    * @param [in] rc Clip region (client coordinates; converted to device coordinates via the viewport origin)
    * @param [in] bIntersect ClipOp flag; true intersects with the current clip (kIntersect), false subtracts the region from the current clip (kDifference)
    * @return Current device context token; pass it back to RestoreClip; returns -1 if the canvas is unavailable
    * @note When an empty rectangle is passed, the intersect operation yields an empty clip (nothing is drawn), but a valid state token is still returned
    */
    virtual int32_t ClipRect(const UiRect& rc, bool bIntersect = true) = 0;

    /** Set a rounded-rectangle clip region and save the current device context state
    * @param [in] rcItem Clip region (client coordinates; converted to device coordinates via the viewport origin)
    * @param [in] rx Corner width
    * @param [in] ry Corner height
    * @param [in] bIntersect ClipOp flag; true intersects with the current clip (kIntersect), false subtracts the region from the current clip (kDifference)
    * @return Current device context token; pass it back to RestoreClip; returns -1 if the canvas is unavailable
    */
    virtual int32_t ClipRoundRect(const UiRect& rcItem, float rx, float ry, bool bIntersect = true) = 0;

    /** Set a path clip region and save the current device context state (for non-rectangular clipping such as circular avatars or irregular cards)
    * @param [in] path Clip path (client coordinates; converted to device coordinates via the viewport origin); must not be nullptr
    * @param [in] bIntersect ClipOp flag; true intersects with the current clip (kIntersect), false subtracts the region from the current clip (kDifference)
    * @return Current device context token; pass it back to RestoreClip; returns -1 if arguments are invalid (path is nullptr or type mismatch) or the canvas is unavailable
    */
    virtual int32_t ClipPath(const IPath* path, bool bIntersect = true) = 0;

    /** Save the current device context state and enable an offscreen layer (for group fade-out / offscreen compositing)
    *   After drawing layer content, call RestoreLayer to composite the layer onto the canvas (faded by alpha as a whole)
    * @param [in] rc Layer rectangle; UiRect() means the whole canvas
    * @param [in] alpha Overall opacity when compositing the layer (0 - 255)
    */
    virtual void SaveLayer(const UiRect& rc, uint8_t alpha = 255) = 0;

    /** End the offscreen layer and composite its content onto the canvas (pairs with SaveLayer)
    */
    virtual void RestoreLayer() = 0;

    /** Performs a bit-block transfer of color data corresponding to a pixel rectangle from the specified source device context to the target device context
    * @param [in] x X coordinate of the destination rectangle's top-left corner
    * @param [in] y Y coordinate of the destination rectangle's top-left corner
    * @param [in] cx Width of the source and destination rectangles
    * @param [in] cy Height of the source and destination rectangles
    * @param [in] pSrcRender Source Render object
    * @param [in] xSrc X coordinate of the source rectangle's top-left corner
    * @param [in] ySrc Y coordinate of the source rectangle's top-left corner
    * @param [in] rop Raster operation code
    */
    virtual bool BitBlt(int32_t x, int32_t y, int32_t cx, int32_t cy,
                        const IRender* pSrcRender, int32_t xSrc, int32_t ySrc,
                        RopMode rop) = 0;

    /** Copies a bitmap from the source rectangle to the destination rectangle, stretching or compressing it to fit the destination size if needed.
        The system stretches or compresses the bitmap according to the stretch mode currently set in the destination device context.
    * @param [in] xDest X coordinate of the destination rectangle's top-left corner
    * @param [in] yDest Y coordinate of the destination rectangle's top-left corner
    * @param [in] widthDest Width of the destination rectangle
    * @param [in] heightDest Height of the destination rectangle
    * @param [in] pSrcRender Source Render object
    * @param [in] xSrc X coordinate of the source rectangle's top-left corner
    * @param [in] ySrc Y coordinate of the source rectangle's top-left corner
    * @param [in] widthSrc Width of the source rectangle
    * @param [in] heightSrc Height of the source rectangle
    * @param [in] rop Raster operation code
    */
    virtual bool StretchBlt(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest,
                            const IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc,
                            RopMode rop) = 0;


    /** Displays a bitmap with transparent or semi-transparent pixels; if the source and destination rectangles differ in size, the source bitmap is stretched to match the destination rectangle.
    * @param [in] xDest X coordinate of the destination rectangle's top-left corner
    * @param [in] yDest Y coordinate of the destination rectangle's top-left corner
    * @param [in] widthDest Width of the destination rectangle
    * @param [in] heightDest Height of the destination rectangle
    * @param [in] pSrcRender Source Render object
    * @param [in] xSrc X coordinate of the source rectangle's top-left corner
    * @param [in] ySrc Y coordinate of the source rectangle's top-left corner
    * @param [in] widthSrc Width of the source rectangle
    * @param [in] heightSrc Height of the source rectangle
    * @param [in] alpha Opacity alpha value (0 - 255)
    */
    virtual bool AlphaBlend(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest,
                            IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc,
                            uint8_t alpha = 255) = 0;

    /** Draw an image (draws the entire source image into the destination region)
    * @param [in] pBitmap Bitmap interface used for drawing
    * @param [in] rcDest Destination region for drawing
    */
    virtual void DrawImage(const IBitmap* pBitmap, const UiRect& rcDest) = 0;
    /** Compatibility overload for the pre-d93c1a97 DUI 4-argument DrawImage form. */
    void DrawImage(const UiRect& rcPaint, const IBitmap* pBitmap,
                   const UiRect& rcDest, const UiRect& rcSource) {
        ImageDrawParam drawParam;
        drawParam.rcPaint = rcPaint;
        DrawImage(pBitmap, rcDest, rcSource, drawParam);
    }

    /** Compatibility overload with the old fade argument. */
    void DrawImage(const UiRect& rcPaint, const IBitmap* pBitmap,
                   const UiRect& rcDest, const UiRect& rcSource, uint8_t uFade) {
        ImageDrawParam drawParam;
        drawParam.rcPaint = rcPaint;
        drawParam.uFade = uFade;
        DrawImage(pBitmap, rcDest, rcSource, drawParam);
    }

    /** Compatibility wrapper for the pre-d93c1a97 DUI DrawImageRect API. */
    void DrawImageRect(const UiRect& rcPaint, const IBitmap* pBitmap,
                       const UiRect& rcDest, const UiRect& rcSource,
                       uint8_t uFade, const IMatrix* pMatrix) {
        ImageDrawParam drawParam;
        drawParam.uFade = uFade;
        drawParam.pMatrix = pMatrix;
        drawParam.rcPaint = rcPaint;
        DrawImage(pBitmap, rcDest, rcSource, drawParam);
    }


    /** Draw an image
    * @param [in] pBitmap Bitmap interface used for drawing
    * @param [in] rcDest Destination region for drawing
    * @param [in] rcSource Source image region to draw
    * @param [in] drawParam Drawing parameters (nine-slice, tiling, transform matrix, opacity, dirty region, etc.), set as needed
    */
    virtual void DrawImage(const IBitmap* pBitmap,
                           const UiRect& rcDest, const UiRect& rcSource,
                           const ImageDrawParam& drawParam = ImageDrawParam()) = 0;

    /** Draw a line
    * @param [in] pt1 Start point coordinates
    * @param [in] pt2 End point coordinates
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    */
    virtual void DrawLine(const UiPointF& pt1, const UiPointF& pt2, UiColor penColor, float fWidth) = 0;

    /** Draw a line with various line styles
    * @param [in] pt1 Start point coordinates
    * @param [in] pt2 End point coordinates
    * @param [in] pen Pen interface
    */
    virtual void DrawLine(const UiPointF& pt1, const UiPointF& pt2, IPen* pen) = 0;

    /** Draw a rectangle
    * @param [in] rc Rectangle region
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    * @param [in] bLineInRect If true, ensures the drawn line stays strictly inside the rc rectangle; otherwise the line's center aligns with the rc edge and part of the line extends outside rc
    */
    virtual void DrawRect(const UiRectF& rc, UiColor penColor, float fWidth, bool bLineInRect = false) = 0;

    /** Draw a rectangle with various line styles
    * @param [in] rc Rectangle region
    * @param [in] pen Pen interface
    * @param [in] bLineInRect If true, ensures the drawn line stays strictly inside the rc rectangle; otherwise the line's center aligns with the rc edge and part of the line extends outside rc
    */
    virtual void DrawRect(const UiRectF& rc, IPen* pen, bool bLineInRect = false) = 0;

    /** Fill a rectangle with a color
    * @param [in] rc Destination rectangle region
    * @param [in] dwColor Color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillRect(const UiRectF& rc, UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Fill a rectangle with a gradient color (gradient colors supported)
    * @param [in] rc Destination rectangle region
    * @param [in] dwColor First color value
    * @param [in] dwColor2 Second color value
    * @param [in] nColor2Direction Gradient direction: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillRect(const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade = 255) = 0;

    /** Draw a rounded rectangle
    * @param [in] rc Rectangle region
    * @param [in] rx Corner width
    * @param [in] ry Corner height
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    */
    virtual void DrawRoundRect(const UiRectF& rc, float rx, float ry, UiColor penColor, float fWidth) = 0;

    /** Draw a rounded rectangle with various line styles
    * @param [in] rc Rectangle region
    * @param [in] rx Corner width
    * @param [in] ry Corner height
    * @param [in] pen Pen interface
    */
    virtual void DrawRoundRect(const UiRectF& rc, float rx, float ry, IPen* pen) = 0;

    /** Fill a rounded rectangle with a color
    * @param [in] rc Rectangle region
    * @param [in] rx Corner width
    * @param [in] ry Corner height
    * @param [in] dwColor Color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Fill a rounded rectangle with a color (gradient colors supported)
    * @param [in] rc Rectangle region
    * @param [in] rx Corner width
    * @param [in] ry Corner height
    * @param [in] dwColor Color value
    * @param [in] dwColor2 Second color value
    * @param [in] nColor2Direction Gradient direction: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade = 255) = 0;

    /** Draw a curve (part of an ellipse)
    * @param [in] rc Bounding rectangle region of the ellipse containing the arc
    * @param [in] startAngle  Angle from the x-axis to the arc start
    * @param [in] sweepAngle  Angle from the arc start to the arc end; positive is clockwise, negative is counterclockwise
    * @param [in] useCenter If true, draw a pie sector (including the ellipse center); otherwise draw only the arc line
    * @param [in] pen Pen interface that sets pen color and pen width
    * @param [in] gradientColor Optional gradient color
    * @param [in] gradientRect Optional rectangle for the gradient color; only effective when gradientColor is not nullptr
    */
    virtual void DrawArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter, 
                         const IPen* pen, 
                         const UiColor* gradientColor = nullptr, const UiRectF* gradientRect = nullptr) = 0;

    /** Fill an arc (part of an ellipse)
    * @param [in] rc Bounding rectangle region of the ellipse containing the arc
    * @param [in] startAngle Angle from the x-axis to the arc start
    * @param [in] sweepAngle Angle from the arc start to the arc end; positive is clockwise, negative is counterclockwise
    * @param [in] useCenter If true, fill a pie sector (including the ellipse center); otherwise fill the region between the chord and the arc
    * @param [in] dwColor Fill color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter,
                         UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Draw a circle
    * @param [in] centerPt Center point of the circle
    * @param [in] radius Radius of the circle
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    */
    virtual void DrawCircle(const UiPointF& centerPt, float radius, UiColor penColor, float fWidth) = 0;

    /** Draw a circle with various line styles
    * @param [in] centerPt Center point of the circle
    * @param [in] radius Radius of the circle
    * @param [in] pen Pen interface
    */
    virtual void DrawCircle(const UiPointF& centerPt, float radius, IPen* pen) = 0;

    /** Fill a circle
    * @param [in] centerPt Center point of the circle
    * @param [in] radius Radius of the circle
    * @param [in] dwColor Color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillCircle(const UiPointF& centerPt, float radius, UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Draw an ellipse
    * @param [in] rc Bounding rectangle region of the ellipse
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    */
    virtual void DrawEllipse(const UiRectF& rc, UiColor penColor, float fWidth) = 0;

    /** Draw an ellipse with various line styles
    * @param [in] rc Bounding rectangle region of the ellipse
    * @param [in] pen Pen interface
    */
    virtual void DrawEllipse(const UiRectF& rc, const IPen* pen) = 0;

    /** Fill an ellipse
    * @param [in] rc Bounding rectangle region of the ellipse
    * @param [in] dwColor Color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillEllipse(const UiRectF& rc, UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Draw a polygon (vertices connected in order and closed)
    * @param [in] points Array of vertex coordinates
    * @param [in] count Number of vertices; must be >= 3
    * @param [in] penColor Pen color value
    * @param [in] fWidth Pen width
    */
    virtual void DrawPolygon(const UiPointF* points, int32_t count, UiColor penColor, float fWidth) = 0;

    /** Draw a polygon (vertices connected in order and closed) with various line styles
    * @param [in] points Array of vertex coordinates
    * @param [in] count Number of vertices; must be >= 3
    * @param [in] pen Pen interface
    */
    virtual void DrawPolygon(const UiPointF* points, int32_t count, const IPen* pen) = 0;

    /** Fill a polygon
    * @param [in] points Array of vertex coordinates
    * @param [in] count Number of vertices; must be >= 3
    * @param [in] dwColor Color value
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    */
    virtual void FillPolygon(const UiPointF* points, int32_t count, UiColor dwColor, uint8_t uFade = 255) = 0;

    /** Draw a path
    * @param [in] path Path interface
    * @param [in] pen Pen used to draw the path
    */
    virtual void DrawPath(const IPath* path, const IPen* pen) = 0;

    /** Fill a path
    * @param [in] path Path interface
    * @param [in] brush Brush used to fill the path
    */
    virtual void FillPath(const IPath* path, const IBrush* brush) = 0;

    /** Fill a path (background gradient supported)
    * @param [in] path Path interface
    * @param [in] rc Rectangle region
    * @param [in] dwColor First color used to fill the path
    * @param [in] dwColor2 Second color used to fill the path
    * @param [in] nColor2Direction Gradient direction: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
    */
    virtual void FillPath(const IPath* path, const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction) = 0;

    /** Measure the width and height of a text string
    * @param [in] strText Text content
    * @param [in] measureParam Measurement parameters
    * @return Width and height of the text string, returned as a rectangle
    */
    virtual UiRect MeasureString(const std::string& strText, const MeasureStringParam& measureParam) = 0;

    /** Measure the width and height of single-line text (default format: single line, no wrapping, unlimited width and height)
    * @param [in] strText Text content
    * @param [in] pFont Font data interface for the text; must not be nullptr
    * @param [in] uFormat Text format; see enum DrawStringFormat
    * @return Width and height of the text string, returned as a rectangle
    */
    virtual UiRect MeasureString(const std::string& strText, IFont* pFont, uint32_t uFormat = 0) = 0;

    /** Draw text
    * @param [in] strText Text content
    * @param [in] drawParam Text drawing parameters
    */
    virtual void DrawString(const std::string& strText, const DrawStringParam& drawParam) = 0;

    /** Measure the width and height of rich text; optionally outputs per-character positions and the drawing cache
    * @param [in] textRect Rectangle region for drawing the text
    * @param [in] szScrollOffset Scrollbar position of the text drawing rectangle
    * @param [in] richTextData Rich text content
    * @param [in,out] pLineInfoParam If not nullptr, compute the region of each character
    * @param [out] spDrawRichTextCache If not nullptr, receives the drawing cache
    * @param [out] pRichTextRects If not nullptr, receives the list of drawing rectangles for each item in richTextData
    * @return Width and height of the text (width is the maximum line width of the content; height is the total content height)
    */
    virtual UiRect MeasureRichText(const UiRect& textRect,
                                   const UiSize& szScrollOffset,
                                   const RichTextDataList& richTextData,
                                   RichTextLineInfoParam* pLineInfoParam = nullptr,
                                   std::shared_ptr<DrawRichTextCache>* spDrawRichTextCache = nullptr,
                                   std::vector<std::vector<UiRect>>* pRichTextRects = nullptr) = 0;

    /** Draw rich text
    * @param [in] textRect Rectangle region for drawing the text
    * @param [in] szScrollOffset Scrollbar position of the text drawing rectangle
    * @param [in] richTextData Rich text content
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    * @param [out] pRichTextRects If not nullptr, receives the list of drawing rectangles for each item in richTextData
    */
    virtual void DrawRichText(const UiRect& textRect,
                              const UiSize& szScrollOffset,
                              const RichTextDataList& richTextData,
                              uint8_t uFade = 255,
                              std::vector<std::vector<UiRect>>* pRichTextRects = nullptr) = 0;

    /** Create a drawing cache for RichText
    * @param [in] textRect Rectangle region for drawing the text
    * @param [in] szScrollOffset Scrollbar position of the text drawing rectangle
    * @param [in] richTextData Rich text content
    * @param [out] spDrawRichTextCache Receives the drawing cache
    */
    virtual bool CreateDrawRichTextCache(const UiRect& textRect,
                                         const UiSize& szScrollOffset,
                                         const RichTextDataList& richTextData,
                                         std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache) = 0;

    /** Create a drawing cache for RichText (builds only lines within the specified physical line window, for lazy cache building based on the visible area)
    * @param [in] textRect Rectangle region for drawing the text
    * @param [in] szScrollOffset Scrollbar position of the text drawing rectangle
    * @param [in] richTextData Rich text content within the window (corresponds to the physical line range specified by drawWindow)
    * @param [in] drawWindow Window build parameters
    * @param [out] spDrawRichTextCache Receives the drawing cache
    * @return true if creation succeeded
    */
    virtual bool CreateDrawRichTextCacheInRange(const UiRect& textRect,
                                                const UiSize& szScrollOffset,
                                                const RichTextDataList& richTextData,
                                                const RichTextDrawWindow& drawWindow,
                                                std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache)
    {
        //Default implementation: ignore window parameters and build all lines (for interface compatibility)
        UNUSED_VARIABLE(drawWindow);
        return CreateDrawRichTextCache(textRect, szScrollOffset, richTextData, spDrawRichTextCache);
    }

    /** Check whether the RichText drawing cache is valid
    * @param [in] textRect Rectangle region for drawing the text
    * @param [in] richTextData Rich text content; returns the text drawing region
    * @param [out] spDrawRichTextCache Receives the drawing cache
    * @param [in] bCompareTextColor Whether to compare text color; when false, color differences are ignored (colors are overridden at draw time,
    *             used for hover/pressed scenarios that only change color, avoiding re-layout)
    */
    virtual bool IsValidDrawRichTextCache(const UiRect& textRect,
                                          const RichTextDataList& richTextData,
                                          const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                          bool bCompareTextColor = true) = 0;

    /** Update the RichText drawing cache (incremental computation)
    * @param [in] spOldDrawRichTextCache Cache to update
    * @param [in] spUpdateDrawRichTextCache Incremental drawing cache
    * @param [in,out] richTextDataNew Latest complete data; swapped into the internal container
    * @param [in] nStartLine Starting line number for recalculation
    * @param [in] modifiedLines Line numbers that were modified
    * @param [in] nModifiedRows Number of logical lines the modified text is divided into after layout
    * @param [in] deletedLines Deleted lines
    * @param [in] nDeletedRows Number of logical lines deleted
    * @param [in] rowRectTopList Top coordinate of each logical line, used to update line coordinates (indexed by 0-based logical line)
    */
    virtual bool UpdateDrawRichTextCache(std::shared_ptr<DrawRichTextCache>& spOldDrawRichTextCache,
                                         const std::shared_ptr<DrawRichTextCache>& spUpdateDrawRichTextCache,
                                         RichTextDataList& richTextDataNew,
                                         size_t nStartLine,
                                         const std::vector<size_t>& modifiedLines,
                                         size_t nModifiedRows,
                                         const std::vector<size_t>& deletedLines,
                                         size_t nDeletedRows,
                                         const std::vector<int32_t>& rowRectTopList) = 0;

    /** Check whether the data of two drawing caches is identical
    */
    virtual bool IsDrawRichTextCacheEqual(const DrawRichTextCache& first, const DrawRichTextCache& second) const = 0;

    /** Draw the content of the RichText drawing cache (before drawing, use IsValidDrawRichTextCache to check whether the cache is stale)
    * @param [in] spDrawRichTextCache Cached data
    * @param [in] rcNewTextRect Rectangle region for drawing the text
    * @param [in] szNewScrollOffset New scrollbar position
    * @param [in] rowXOffset List of horizontal offsets for each line (logical lines)
    * @param [in] uFade Opacity (0 - 255), multiplied with the Alpha of the color value (or image)
    * @param [out] pRichTextRects If not nullptr, receives the list of drawing rectangles for each item in richTextData
    * @param [in] pTextColors Text color used when drawing each item (indices correspond to richTextData);
    *             when not nullptr, overrides cached colors for hover/pressed scenarios that only change color
    */
    virtual void DrawRichTextCacheData(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                       const UiRect& textRect,
                                       const UiSize& szNewScrollOffset,
                                       const std::vector<int32_t>& rowXOffset,
                                       uint8_t uFade,
                                       std::vector<std::vector<UiRect>>* pRichTextRects = nullptr,
                                       const std::vector<UiColor>* pTextColors = nullptr) = 0;

    /** Draw a shadow around the specified rectangle (Gaussian blur; outer shadows only, no inner shadows)
    * @param [in] rc Rectangle region
    * @param [in] roundSize Corner width and height of the shadow
    * @param [in] cpOffset Shadow offset (offset-x and offset-y)
    *                      <offset-x> sets the horizontal offset; if negative, the shadow is on the left side of the rectangle.
    *                      <offset-y> sets the vertical offset; if negative, the shadow is above the rectangle.
    * @param [in] nBlurRadius Blur radius; larger values increase the blur area and make the shadow larger and fainter. If 0, the shadow edge is sharp with no blur. Must not be negative.
    * @param [in] nSpreadRadius Spread radius: how many pixels the blur area extends from the rc rectangle edge.
    *                           Positive values expand the shadow; negative values shrink it.
    * @param [in] dwColor Shadow color value
    * @param [in] uAlpha Opacity (0 - 255), multiplied with the Alpha of the shadow color
    */
    virtual void DrawBoxShadow(const UiRect& rc, 
                               const UiSize& roundSize, 
                               const UiPoint& cpOffset, 
                               int32_t nBlurRadius, 
                               int32_t nSpreadRadius,
                               UiColor dwColor,
                               uint8_t uAlpha) = 0;


    /** Detach the bitmap
    * @return Bitmap interface; the caller manages the resource afterward (including releasing it)
    */
    virtual IBitmap* MakeImageSnapshot() = 0;

    /** Detach a bitmap of the specified region (for partial caching)
    * @param [in] rc Rectangle region to detach (canvas coordinates); parts outside the canvas are clipped
    * @return Bitmap interface; the caller manages the resource; returns nullptr if the region is invalid
    */
    virtual IBitmap* MakeImageSnapshot(const UiRect& rc) = 0;

    /** Set the image Alpha in a rectangle to the specified value alpha (0 - 255) and also clear the image data by setting it to alpha
    * @param [in] rcDirty Rectangle region (parts outside the image bounds are clipped)
    * @param [in] alpha Alpha value to set (0 - 255); image data (RGB channels) are also cleared to this value
    */
    virtual void ClearAlpha(const UiRect& rcDirty, uint8_t alpha = 0) = 0;

    /** Restore the image Alpha values in a rectangle to alpha (0 - 255)
    * @param [in] rcDirty Rectangle region
    * @param [in] rcShadowPadding Shadow padding (Padding values for the rectangle's left/right/top/bottom edges respectively)
    * @param [in] alpha Alpha value to restore (must match the alpha passed to ClearAlpha)
    */
    virtual void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding, uint8_t alpha) = 0;

    /** Restore the image Alpha values in a rectangle to 255
    * @param [in] rcDirty Rectangle region
    * @param [in] rcShadowPadding Shadow padding (Padding values for the rectangle's left/right/top/bottom edges respectively)
    */
    virtual void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding = UiPadding()) = 0;

public:
    /** Clear bitmap data and fill with the specified color (pass UiColor() to zero out all bitmap data)
    * @param [in] uiColor Fill color value (unpremultiplied; premultiplied internally according to the canvas Alpha type)
    */
    virtual void Clear(const UiColor& uiColor) = 0;

    /** Clear bitmap data in the specified region and fill with the specified color (pass UiColor() to zero out all bitmap data)
    * @param [in] rcDirty Region to clear (client-area coordinates)
    * @param [in] uiColor Fill color value (unpremultiplied; premultiplied internally according to the canvas Alpha type)
    */
    virtual void ClearRect(const UiRect& rcDirty, const UiColor& uiColor) = 0;

    /** Clone a new object
    */
    virtual std::unique_ptr<IRender> Clone() const = 0;

    /** Read bitmap data within the specified rectangle (data is copied from the target)
    * @param [in] rc Rectangle range in the Render (client coordinates; converted to device coordinates via the viewport origin);
    *                must lie entirely within the canvas, otherwise returns false
    * @param [in] dstPixels Start address of the destination buffer
    * @param [in] dstPixelsLen Length of the dstPixels buffer; must satisfy dstPixelsLen >= (rc.Width() * rc.Height() * sizeof(uint32_t))
    * @return true on success; false if the region extends beyond the canvas, the canvas is unavailable, or the buffer is too small
    */
    virtual bool ReadPixels(const UiRect& rc, void* dstPixels, size_t dstPixelsLen) = 0;

    /** Write data into the bitmap (the data is copied to the target)
    * @param [in] srcPixels Start address of the source buffer
    * @param [in] srcPixelsLen Length of the srcPixels buffer; must satisfy srcPixelsLen == (rc.Width() * rc.Height() * sizeof(uint32_t))
    * @param [in] rc Rectangle range in the Render (client coordinates); bitmap data is written to this rectangle, where rc.Width() is the image data width and rc.Height() is the image data height;
    *                must lie entirely within the canvas, otherwise returns false
    * @return true on success; false if the region extends beyond the canvas, the canvas is unavailable, or the buffer length does not match
    */
    virtual bool WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc) = 0;

    /** Write data into the bitmap (the data is copied to the target, only the painted portion)
    * @param [in] srcPixels Start address of the source buffer
    * @param [in] srcPixelsLen Length of the srcPixels buffer; must satisfy srcPixelsLen == (rc.Width() * rc.Height() * sizeof(uint32_t))
    * @param [in] rc Rectangle range in the Render (client coordinates), where rc.Width() is the image data width and rc.Height() is the image data height;
    *                may lie partially outside the canvas (e.g. when a container scrolls by translating the viewport origin, a control may be only partially visible),
    *                parts outside the canvas are clipped and do not cause the write to fail
    * @param [in] rcPaint Painted rectangle range (same coordinate system as rc), representing the dirty region; only the intersection of rcPaint and rc is written;
    *                     parts of this region outside the canvas are likewise clipped
    * @return true on success (also true when the dirty region lies entirely outside the canvas, since there is nothing to write);
    *         false if the canvas is unavailable or the buffer length does not match
    */
    virtual bool WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc, const UiRect& rcPaint) = 0;

    /** Get the current clip region
    * @param [out] clipRects Receives clip region rectangles in client coordinates (directly usable in drawing code)
                             For RenderClipType::kRect, the container has only one element;
                             for RenderClipType::kRegion, the container has multiple elements used to build a Region
    * @return Clip region type; returns RenderClipType::kEmpty if no clip is set
    */
    virtual RenderClipType GetClipInfo(std::vector<UiRect>& clipRects) const = 0;

    /** Check whether the clip region is empty (nothing needs to be drawn if empty)
    */
    virtual bool IsClipEmpty() const = 0;

    /** Begin partial painting: set the dirty region list for this paint and set the canvas clip region to the union of those dirty rectangles
    *   Note: The dirty region list enables precise culling of controls during painting (see IntersectPaintRect), while the clip region provides pixel-level limiting.
    *         With both set to the dirty region, content outside it is not re-rasterized and existing correct content is not overwritten
    * @param [in] rcPaintList List of dirty rectangles to paint this time (client coordinates)
    * @return Saved clip state token; pass to EndPaintRects to restore the clip state (< 0 means no restoration needed)
    */
    virtual int32_t BeginPaintRects(const std::vector<UiRect>& rcPaintList) = 0;

    /** End partial painting: clear the dirty region list and restore the clip state saved by BeginPaintRects
    * @param [in] nClipState State token returned by BeginPaintRects
    */
    virtual void EndPaintRects(int32_t nClipState) = 0;

    /** Compute the intersection of a control rectangle with this paint's dirty region to precisely cull controls that do not need painting
    * @param [in] rcItem Control rectangle (current drawing coordinate system)
    * @param [in] rcPaint Painter area (current drawing coordinate system); used as the dirty region when no dirty list is set
    * @param [out] rcResult Receives the bounds of the intersection (union bounds of the intersections of dirty rectangles with rcItem, in rcItem's coordinate system)
    * @return false means no intersection; the control does not need to be painted
    * @note The drawing origin may be offset (e.g. scroll container scroll offset, control animation offset); the dirty list is in the client coordinates
    *       from when it was set; the implementation converts it to the current drawing coordinate system automatically, so callers only need rcItem and rcPaint to be consistent
    */
    virtual bool IntersectPaintRect(const UiRect& rcItem, const UiRect& rcPaint, UiRect& rcResult) const = 0;

    /** Whether it is empty (width or height is 0)
    */
    virtual bool IsEmpty() const = 0;

    /** Set the DPI conversion interface used by the Render
    */
    virtual void SetRenderDpi(const IRenderDpiPtr& spRenderDpi) = 0;

    /** Set the render factory interface that created this Render (injected by IRenderFactory::CreateWindowRender / CreateOffscreenRender at creation)
    * @param [in] pRenderFactory Render factory interface used to create internal resources such as fonts; the caller guarantees it outlives this Render
    */
    virtual void SetRenderFactory(IRenderFactory* pRenderFactory) = 0;

    /** Set sampling quality when scaling images (applies to subsequent image drawing)
    * @param [in] quality Sampling quality
    */
    virtual void SetImageSamplingQuality(ImageSamplingQuality quality) = 0;

    /** Get sampling quality when scaling images
    */
    virtual ImageSamplingQuality GetImageSamplingQuality() const = 0;
};

/** Window render interface: adds window presentation, platform DC, and window shape capabilities to the general render interface
*   Note: IRender keeps only window-independent drawing capabilities; offscreen render implementations do not implement this interface.
*/
class DUI_API IRenderWindow : public virtual IRender
{
public:
    /** Paint and present to the screen (the Render implementation is already associated with the window); completes synchronously
    * @param [in] pRenderPaint Callback interface required for UI painting
    */
    virtual bool PaintAndSwapBuffers(IRenderPaint* pRenderPaint) = 0;

    /** Whether the window back buffer content is complete and valid
    *   Valid means the back buffer holds the complete image of the current client area and can be presented directly without repainting.
    *   Must return false on window resize, DPI change, buffer rebuild, etc.
    *   Defaults to false for compatibility with existing implementations.
    */
    virtual bool IsBackBufferValid() const
    {
        return false;
    }

#ifdef DUI_BUILD_FOR_WIN
    /** Get a DC handle; call ReleaseDC when done to release the resource (Windows only)
    * @param [in] hWnd Window handle
    * @return DC handle associated with the window handle
    */
    virtual HDC GetRenderDC(HWND hWnd) = 0;

    /** Release DC resources (Windows only)
    * @param [in] hdc DC handle to release
    */
    virtual void ReleaseRenderDC(HDC hdc) = 0;

    /** Set the window shape to a rounded rectangle (Windows only)
    * @param [in] rcWnd Region for which to set the RGN, in screen coordinates
    * @param [in] rx Corner width; must not be 0
    * @param [in] ry Corner height; must not be 0
    * @param [in] bRedraw Whether to redraw
    * @return true on success; false if the platform is unsupported or arguments are invalid
    */
    virtual bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw) = 0;

    /** Set the window shape to a square-cornered rectangle (Windows only)
    * @param [in] rcWnd Region for which to set the RGN, in screen coordinates
    * @param [in] bRedraw Whether to redraw
    * @return true on success; false if the platform is unsupported or arguments are invalid
    */
    virtual bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw) = 0;

    /** Clear the window shape setting and restore the system default shape (Windows only)
    * @param [in] bRedraw Whether to redraw
    */
    virtual void ClearWindowRgn(bool bRedraw) = 0;
#endif
};

/** Render interface manager, used to create render implementation objects such as Font, Pen, Brush, Path, Matrix, Bitmap, and Render
*/
class DUI_API IRenderFactory
{
public:
    virtual ~IRenderFactory() = default;

    /** Create a Font object
    */
    virtual IFont* CreateIFont() = 0;

    /** Create a Pen object
    */
    virtual IPen* CreatePen(UiColor color, float fWidth = 1) = 0;

    /** Create a Brush object
    */
    virtual IBrush* CreateBrush(UiColor color) = 0;

    /** Create a Path object
    */
    virtual IPath* CreatePath() = 0;

    /** Create a Matrix object
    */
    virtual IMatrix* CreateMatrix() = 0;

    /** Create a Bitmap object
    */
    virtual IBitmap* CreateBitmap() = 0;

    /** Create a bitmap object with the specified size and Alpha type (pixel data uninitialized)
    * @param [in] nWidth Bitmap width (pixels)
    * @param [in] nHeight Bitmap height (pixels)
    * @param [in] alphaType Bitmap Alpha type
    * @return Bitmap interface; the caller manages the resource; returns nullptr if creation or initialization fails
    */
    virtual IBitmap* CreateBitmap(uint32_t nWidth, uint32_t nHeight, AlphaType alphaType = AlphaType::kPremul) = 0;

    /** Create a Render object that draws directly onto the specified bitmap (zero-copy)
    * @param [in] pBitmap Target bitmap (must be created by this render backend and successfully initialized)
    * @param [in] spRenderDpi Associated DPI conversion interface (for scaling line widths, fonts, etc.)
    * @return Render object on success; nullptr if the bitmap is invalid or the backend does not support it
    * @note Drawn content is written directly to the bitmap pixel data with no copy;
    *       the Render object does not own the bitmap; the bitmap must outlive the Render object
    */
    virtual std::unique_ptr<IRender> CreateBitmapRender(IBitmap* pBitmap,
                                                        const IRenderDpiPtr& spRenderDpi = nullptr) = 0;

    /** Query whether the specified backend supports offscreen rendering
    * @param [in] backendType Backend type to query
    * @return true if supported, otherwise false
    * @note kRaster_BackendType is always true; GPU backends depend on the current platform and environment
    *       (returns true only on Windows, in non-SDL builds, non-ARM64, and when the GL context is created successfully)
    */
    virtual bool IsOffscreenBackendSupported(RenderBackendType backendType) const = 0;

    /** Create an offscreen render object (not associated with any window)
    * @param [in] nWidth Canvas width (physical pixels); may be 0 (resize later after creation)
    * @param [in] nHeight Canvas height (physical pixels); may be 0 (resize later after creation)
    * @param [in] spRenderDpi Associated DPI conversion interface (for scaling line widths, fonts, etc.)
    * @param [in] backendType Offscreen render backend; returns nullptr if unsupported, with no silent fallback
    * @param [in] alphaType Canvas Alpha type
    * @return Offscreen render object on success; nullptr if the backend is unavailable, dimensions are invalid, or memory is insufficient
    */
    virtual std::unique_ptr<IRender> CreateOffscreenRender(uint32_t nWidth, uint32_t nHeight,
                                                           const IRenderDpiPtr& spRenderDpi = nullptr,
                                                           RenderBackendType backendType = RenderBackendType::kRaster_BackendType,
                                                           AlphaType alphaType = AlphaType::kPremul) = 0;

    /** Create a window Render object
    * @param [in] spRenderDpi Associated DPI conversion interface
    * @param [in] platformData Platform-specific data; on Windows this value is the window handle
    * @param [in] backendType Backend drawing mode
    *       (kNativeGL_BackendType is supported only on Windows in non-SDL builds; if unsupported it falls back to CPU drawing)
    * @param [in] nMsaaSampleCount MSAA sample count (0 means default; minimum 1; invalid values are treated as 1)
    * @param [in] bDisableVsync Whether to disable vertical sync (true means disabled, false means enabled)
    * @return Window render interface; the caller manages the resource; returns nullptr if creation fails
    */
    virtual IRenderWindow* CreateWindowRender(const IRenderDpiPtr& spRenderDpi,
                                              void* platformData,
                                              RenderBackendType backendType = RenderBackendType::kRaster_BackendType,
                                              int32_t nMsaaSampleCount = 0,
                                              bool bDisableVsync = kDefaultDisableVsync) = 0;


    /** Compatibility wrapper for the pre-d93c1a97 DUI API: an offscreen raster render. */
    IRender* CreateRender(const IRenderDpiPtr& spRenderDpi) {
        return CreateOffscreenRender(0, 0, spRenderDpi).release();
    }

    /** Compatibility wrapper for the pre-d93c1a97 DUI API: a window render. */
    IRender* CreateRender(const IRenderDpiPtr& spRenderDpi, void* platformData,
                          RenderBackendType backendType = RenderBackendType::kRaster_BackendType) {
        return CreateWindowRender(spRenderDpi, platformData, backendType);
    }
    /** Get the font manager interface (one object shared by each factory)
    */
    virtual IFontMgr* GetFontMgr() const = 0;
};

} // namespace ui

#endif // UI_RENDER_IRENDER_H_
