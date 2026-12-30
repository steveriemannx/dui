#ifndef UI_CONTROL_RATING_H_
#define UI_CONTROL_RATING_H_

#include "dui/Core/Control.h"
#include "dui/Image/StateImage.h"
#include <array>

namespace ui {

/** Star image type (star content image)
*/
enum class StarImageType
{
    kFilled = 0,    //Filled star
    kHalf = 1,      //Half star
    kEmpty = 2      //Empty star
};

/** Rating value change data (used by the kEventValueChanged event; pEventData points to this structure)
*/
struct RatingValue
{
    double value = 0;       //New rating value
    double oldValue = 0;    //Rating value before the change
};

/** Rating star control (inherits Control)
 *
 *  For ratings, scoring, satisfaction surveys and similar scenarios; supports read-only display, half stars, mouse hover preview and click/drag rating.
 *
 *  Appearance is driven entirely by SVG images (no custom star drawing):
 *  - Star content images (filled / half / empty) map placeholder colors to theme semantic colors via `svg_replace_colors`;
 *  - Hover/pressed state icons are optional state-feedback images drawn beneath the star (creating an outer glow / outline effect),
 *    and are shown on mouse hover/press only for "interactive stars" (control enabled, not read-only, and mouse enabled).
 *
 *  XML properties:
 *  - value: Current rating value (double), clamped to [0, max] and snapped to the step determined by allow_half
 *  - max (alias star_count): Number of stars, default 5
 *  - allow_half: Whether half stars are allowed (step 0.5, otherwise 1), default false
 *  - read_only (alias readonly): Read-only display mode; disables mouse interaction, default false
 *  - star_size: Draw diameter of a single star (pixels, DPI scaled), default 20
 *  - star_gap: Gap between stars (pixels, DPI scaled), default 4
 *  - star_filled_image (alias star_full_image): Filled star image
 *  - star_half_image: Half star image (optional; if not configured, the filled star is drawn clipped to its left half)
 *  - star_empty_image: Empty star image
 *  - star_hovered_image (alias star_hover_image): Star hover state icon, optional
 *  - star_pressed_image (alias star_pushed_image): Star pressed state icon, optional; if not configured, falls back to the hover state icon
 */
class DUI_API Rating : public Control
{
    typedef Control BaseClass;

public:
    explicit Rating(Window* pWindow);
    Rating(const Rating& r) = delete;
    Rating& operator=(const Rating& r) = delete;
    ~Rating() override;

    /** Gets the control type
    */
    std::string GetType() const override;

    /** Sets an XML property
    */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Paints the rating stars
    */
    void PaintStateImages(IRender* pRender) override;

    /** Left mouse button down: hit a star and begin drag rating
    */
    bool ButtonDown(const EventArgs& msg) override;

    /** Left mouse button up: end dragging
    */
    bool ButtonUp(const EventArgs& msg) override;

    /** Mouse move: continuous drag rating / update hover preview
    */
    bool MouseMove(const EventArgs& msg) override;

    /** Mouse leaves control: clear hover preview
    */
    bool MouseLeave(const EventArgs& msg) override;

    /** Clears the image cache
    */
    void ClearImageCache() override;

public:
    /** Gets the current rating value
    */
    double GetValue() const { return m_fValue; }

    /** Sets the current rating value (clamps and snaps to step; dispatches kEventValueChanged when it changes)
    */
    void SetValue(double fValue);

    /** Sets the current rating value without firing an event
    */
    void SetValueNoEvent(double fValue);

    /** Gets the number of stars
    */
    int32_t GetMax() const { return m_nMax; }

    /** Gets the number of stars (alias)
    */
    int32_t GetStarCount() const { return m_nMax; }

    /** Sets the number of stars (clamps value when max is reduced)
    */
    void SetMax(int32_t nMax);

    /** Whether half stars are allowed
    */
    bool IsAllowHalf() const { return m_bAllowHalf; }

    /** Sets whether half stars are allowed
    */
    void SetAllowHalf(bool bAllow);

    /** Whether read-only mode is enabled
    */
    bool IsReadOnly() const { return m_bReadOnly; }

    /** Sets read-only mode
    */
    void SetReadOnly(bool bReadOnly);

    /** Gets the draw diameter of a single star (unscaled value)
    */
    int32_t GetStarSize() const { return m_nStarSize; }

    /** Sets the draw diameter of a single star (pixels, automatically DPI scaled)
    */
    void SetStarSize(int32_t nSize);

    /** Gets the gap between stars (unscaled value)
    */
    int32_t GetStarGap() const { return m_nStarGap; }

    /** Sets the gap between stars (pixels, automatically DPI scaled)
    */
    void SetStarGap(int32_t nGap);

    /** Sets the image property string for a star content image type
    * @param [in] type Star image type (kFilled / kHalf / kEmpty)
    * @param [in] strImage Image property string, for example "file='public/rating/star_filled.svg'"
    */
    void SetStarImage(StarImageType type, const std::string& strImage);

    /** Gets the image property string for a star content image type
    */
    std::string GetStarImage(StarImageType type) const;

    /** Sets the filled star image
    */
    void SetFilledImage(const std::string& strImage) { SetStarImage(StarImageType::kFilled, strImage); }

    /** Sets the half star image
    */
    void SetHalfImage(const std::string& strImage) { SetStarImage(StarImageType::kHalf, strImage); }

    /** Sets the empty star image
    */
    void SetEmptyImage(const std::string& strImage) { SetStarImage(StarImageType::kEmpty, strImage); }

    /** Sets the star hover state icon
    */
    void SetHoveredImage(const std::string& strImage) { SetStarStateImage(kControlStateHovered, strImage); }

    /** Sets the star pressed state icon
    */
    void SetPressedImage(const std::string& strImage) { SetStarStateImage(kControlStatePressed, strImage); }

    /** Gets the star hover state icon property string
    */
    std::string GetHoveredImage() const { return GetStarStateImage(kControlStateHovered); }

    /** Gets the star pressed state icon property string
    */
    std::string GetPressedImage() const { return GetStarStateImage(kControlStatePressed); }

    /** Sets a star interaction state icon
    * @param [in] stateType State type (valid values: kControlStateHovered / kControlStatePressed)
    * @param [in] strImage Image property string, for example "file='public/rating/star_hovered.svg'"
    */
    void SetStarStateImage(ControlStateType stateType, const std::string& strImage);

    /** Gets a star interaction state icon property string
    * @param [in] stateType State type (kControlStateHovered / kControlStatePressed)
    */
    std::string GetStarStateImage(ControlStateType stateType) const;

    /** Listens for rating value change events
    * @param [in] callback Callback invoked after the rating value changes
    * @param [in] callbackID ID associated with this callback (used to remove it)
    * Parameter notes:
    *   wParam: 0
    *   lParam: 0
    *   pEventData: Points to RatingValue (containing value / oldValue),
    *               valid only while this callback dispatch is in progress; do not retain the pointer
    */
    void AttachRatingChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

private:
    /** Dispatches the rating value change event
    * @param [in] fOldValue Value before the change
    */
    void EmitValueChanged(double fOldValue);

    /** Clamps to [0, max] and snaps to the step (0.5 or 1)
    */
    double NormalizeValue(double fValue) const;

    /** Gets the star content image interface for the specified type
    */
    Image* GetStarImagePtr(StarImageType type) const;

    /** Gets the star interaction state icon interface
    */
    Image* GetStarStateImagePtr(ControlStateType stateType) const;

    /** Paints a single image
    */
    void PaintStarImage(IRender* pRender, Image* pImage, const std::string& strModify, int32_t nFade) const;

    /** Paints the hover/pressed state icon for a star (drawn beneath the star; not drawn if not configured or the star is not interactive)
    * @param [in] nIndex Star index
    * @param [in] nLeft Left boundary of the star (window coordinates)
    * @param [in] nTop Top boundary of the star (window coordinates)
    * @param [in] nSize Star draw size (DPI scaled)
    */
    void PaintStarStateIcon(IRender* pRender, int32_t nIndex, int32_t nLeft, int32_t nTop, int32_t nSize);

    /** Hit testing: derives the star index and left/right half from the mouse position
    * @param [in] rc Usable control area (padding already removed)
    * @param [in] ptMouse Mouse position
    * @param [out] pHalf Whether the point falls on the right half of a star (may be nullptr)
    * @return The hit star index, or -1 if no star was hit
    */
    int32_t HitTestStar(const UiRect& rc, const UiPoint& ptMouse, bool* pHalf) const;

    /** Computes the rating value from a hit result
    * @param [in] nIndex Star index (zero-based)
    * @param [in] bHalf Whether the point falls on the right half (the right half counts as a full star; in half-star mode the left half counts as 0.5)
    */
    double ValueFromHit(int32_t nIndex, bool bHalf) const;

private:
    double m_fValue;        //Current rating value
    int32_t m_nMax;         //Number of stars
    bool m_bAllowHalf;      //Whether half stars are allowed
    bool m_bReadOnly;       //Whether read-only
    int32_t m_nStarSize;    //Draw diameter of a single star (pixels)
    int32_t m_nStarGap;     //Gap between stars (pixels)

    //Star content images (index corresponds to StarImageType; images stored in kControlStateNormal)
    std::array<StateImage, 3> m_starImages;

    //Star interaction state icons (hover / pressed states, stored in kControlStateHovered / kControlStatePressed)
    StateImage m_starStateImage;

    bool m_bDrag;           //Whether drag rating is in progress
    double m_fHoverValue;   //Hover preview value; -1 means no hover
    int32_t m_nHoverStar;   //Star index hovered by the mouse; -1 means none
    int32_t m_nPressedStar; //Star index pressed by the mouse; -1 means none
    bool m_bMuteEvent;      //Events are not dispatched when true
};

} // namespace ui

#endif // UI_CONTROL_RATING_H_
