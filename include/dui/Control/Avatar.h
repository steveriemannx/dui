#ifndef UI_CONTROL_AVATAR_H_
#define UI_CONTROL_AVATAR_H_

#include "dui/Core/Control.h"

namespace ui
{
class Image;

/** Avatar shape
*/
enum class AvatarShape : uint8_t
{
    kCircle = 0,    //Circle (default; an ellipse when the area is not square)
    kSquare = 1     //Rounded square
};

/** Avatar control
 *  Displays three kinds of avatar content — "image / icon / text" — in a circle or rounded square, semantically aligned with Ant Design's Avatar.
 *  Content priority: image (aspect-preserving cover, clipped to shape) -> icon (aspect-preserving contain, centered) -> text/text_id (text) -> empty (background only).
 *  Background color priority: color (explicit) > bkcolor (common attribute) > automatic palette (text avatars only, bg_avatar_1..6 selected by text hash) > bg_avatar.
 *  Text font size is computed automatically as a percentage of the control's shorter side (text_scale); if the text exceeds the width, shrink the font size first, then end with an ellipsis.
 *  This is a leaf self-drawn control with no child controls; it dispatches no dedicated events (attach kEventClick externally if click handling is needed).
 */
class DUI_API Avatar : public Control
{
    typedef Control BaseClass;
public:
    explicit Avatar(Window* pWindow);
    Avatar(const Avatar& r) = delete;
    Avatar& operator=(const Avatar& r) = delete;
    ~Avatar() override;

    /** Get the control type
    */
    virtual std::string GetType() const override;

    /** Set XML attributes
    */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Get the image interface used to estimate the control size (width and height)
    */
    virtual Image* GetEstimateImage() override;

    /** Clear the image cache (reload avatar images and icons after a theme switch)
    */
    virtual void ClearImageCache() override;

    /** The language has changed; refresh content related to interface text display
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

public:
    /** Set the avatar size (also sets fixed width and height), default 32
     * @param[in] nSize Size value (raw pixels before DPI scaling); ignored if <= 0
     */
    void SetSize(int32_t nSize);

    /** Get the avatar size (raw pixels before DPI scaling)
     */
    int32_t GetSize() const { return m_nSize; }

    /** Set the avatar shape
     */
    void SetShape(AvatarShape shape);

    /** Get the avatar shape
     */
    AvatarShape GetShape() const { return m_shape; }

    /** Set the corner radius of a square avatar (raw pixels before DPI scaling), default 8
     */
    void SetCorner(int32_t nCorner);

    /** Get the corner radius of a square avatar
     */
    int32_t GetCorner() const { return m_nCorner; }

    /** Set the avatar image (supports a full image attribute string, e.g. "file='xxx.png' svg_replace_colors='...'")
     */
    void SetImage(const std::string& strImage);

    /** Get the image attribute string of the avatar image
     */
    std::string GetImage() const { return m_strImageString; }

    /** Set the avatar icon (supports a full image attribute string)
     */
    void SetIcon(const std::string& strIcon);

    /** Get the image attribute string of the avatar icon
     */
    std::string GetIcon() const { return m_strIconString; }

    /** Set the icon side length as a percentage of the control's shorter side, default 50
     */
    void SetIconScale(int32_t nIconScale);

    /** Get the icon side length as a percentage of the control's shorter side
     */
    int32_t GetIconScale() const { return m_nIconScale; }

    /** Set the text content (takes precedence over text_id)
     */
    void SetText(const std::string& strText);

    /** Get the resolved text content (text first, then text_id)
     */
    std::string GetText() const;

    /** Set the multilingual ID for the text content
     */
    void SetTextId(const std::string& strTextId);

    /** Get the multilingual ID for the text content
     */
    std::string GetTextId() const { return m_strTextId; }

    /** Set the text font ID (determines font family and bold/italic), default system_regular_14
     */
    void SetFontId(const std::string& strFontId);

    /** Get the text font ID
     */
    std::string GetFontId() const { return m_strFontId; }

    /** Set the text color (semantic color name), default text_avatar
     */
    void SetTextColor(const std::string& strTextColor);

    /** Get the text color
     */
    std::string GetTextColor() const { return m_strTextColor; }

    /** Set the font size as a percentage of the control's shorter side, default 50
     */
    void SetTextScale(int32_t nTextScale);

    /** Get the font size as a percentage of the control's shorter side
     */
    int32_t GetTextScale() const { return m_nTextScale; }

    /** Set the avatar background color (semantic color name), highest priority
     */
    void SetColor(const std::string& strColor);

    /** Get the avatar background color
     */
    std::string GetColor() const { return m_strColor; }

    /** Set whether text avatars are colored automatically by text (using the bg_avatar_1..6 palette), default true
     */
    void SetAutoPalette(bool bAutoPalette);

    /** Whether text avatars are colored automatically
     */
    bool IsAutoPalette() const { return m_bAutoPalette; }

protected:
    /** Paint the background color (filled according to the avatar shape)
     */
    virtual void PaintBkColor(IRender* pRender) override;

    /** Paint the state color (filled according to the avatar shape when a state color is configured)
     */
    virtual void PaintStateColors(IRender* pRender) override;

    /** Paint the avatar content (image / icon / text)
     */
    virtual void PaintText(IRender* pRender) override;

    /** Paint the border
     */
    virtual void PaintBorder(IRender* pRender) override;

private:
    /** Compute the corner radius of the avatar shape (half width/height for circle, corner for square)
     */
    void GetShapeRound(const UiRect& rc, float& fRoundWidth, float& fRoundHeight) const;

    /** Get the background color to paint (color > bkcolor > palette > bg_avatar)
     */
    UiColor GetAvatarBkColor() const;

    /** Get the semantic color name from the automatic palette (empty if the palette is disabled or there is no text)
     */
    std::string GetPaletteColorName() const;

    /** Get the effective color name for the current state according to state color fallback rules
     */
    std::string GetStateColorName(ControlStateType stateType) const;

    /** Paint image content (cover: scale proportionally to fill the rect and center-crop)
     */
    void PaintCoverImage(IRender* pRender, Image* pImage, const UiRect& rcContent);

    /** Paint icon content (contain: scale proportionally to fit inside the icon box, centered)
     */
    void PaintContainImage(IRender* pRender, Image* pImage, const UiRect& rcContent);

    /** Paint text content (font size computed from text_scale; shrink or ellipsize if too wide)
     */
    void PaintAvatarText(IRender* pRender, const UiRect& rcContent);

    /** Apply the avatar size to fixed width/height (with DPI scaling)
     * @param [in] bArrange Whether to immediately trigger parent re-layout (must be true when modifying size at runtime,
     *                      otherwise the fixed width/height changes but the control rect does not update, so no visible change occurs)
     */
    void UpdateFixedSize(bool bArrange);

private:
    /** Avatar size (raw pixels before DPI scaling)
     */
    int32_t m_nSize;

    /** Avatar shape
     */
    AvatarShape m_shape;

    /** Corner radius of a square avatar (raw pixels before DPI scaling)
     */
    int32_t m_nCorner;

    /** Image attribute string of the avatar image
     */
    std::string m_strImageString;

    /** Avatar image
     */
    std::unique_ptr<Image> m_pImage;

    /** Image attribute string of the avatar icon
     */
    std::string m_strIconString;

    /** Avatar icon
     */
    std::unique_ptr<Image> m_pIcon;

    /** Icon side length as a percentage of the control's shorter side
     */
    int32_t m_nIconScale;

    /** Text content
     */
    std::string m_strText;

    /** Multilingual ID of the text content
     */
    std::string m_strTextId;

    /** Text font ID
     */
    std::string m_strFontId;

    /** Text color (semantic color name)
     */
    std::string m_strTextColor;

    /** Font size as a percentage of the control's shorter side
     */
    int32_t m_nTextScale;

    /** Avatar background color (semantic color name)
     */
    std::string m_strColor;

    /** Whether text avatars are colored automatically by text
     */
    bool m_bAutoPalette;
};

} // namespace ui

#endif // UI_CONTROL_AVATAR_H_
