#ifndef UI_CONTROL_SWITCH_H_
#define UI_CONTROL_SWITCH_H_

#include "dui/Control/CheckBox.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Image/Image.h"

namespace ui {

/** Switch toggle control (inherits CheckBox)
 *  Rounded track + circular thumb, with thumb sliding and color/image cross-fade transition animations when toggled.
 *  Both the track and thumb support SVG image skins: once images are configured, the off/on images cross-fade according to animation progress,
 *  and the thumb image also translates along the track; when no images are configured, semantic colors are used for self-drawing (FillRoundRect + color interpolation).
 *  Default skin classes: switch (iOS style), switch_fluent (Windows 11 Fluent style),
 *  switch_material (Material Design 3 style).
 *  Selection state and events match CheckBox (kEventSelect / kEventUnSelect).
 */
class DUI_API Switch : public CheckBox
{
    typedef CheckBox BaseClass;
public:
    explicit Switch(Window* pWindow);
    Switch(const Switch& r) = delete;
    Switch& operator=(const Switch& r) = delete;
    ~Switch() override;

    /// Override parent class methods to provide customized behavior; refer to the parent class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void PaintStateColors(IRender* pRender) override;
    virtual void PaintStateImages(IRender* pRender) override;
    virtual void PaintText(IRender* pRender) override;
    virtual void Activate(const EventArgs* pMsg) override;
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

public:
    /** Set the toggle animation duration (milliseconds); 0 means no animation
    */
    void SetAnimationDuration(int32_t nMs);

    /** Get the toggle animation duration (milliseconds)
    */
    int32_t GetAnimationDuration() const { return m_nAnimationMs; }

    /** Set/get the track color (unselected state)
    */
    void SetTrackOffColor(const std::string& strColor);
    std::string GetTrackOffColor() const { return m_strTrackOffColor; }

    /** Set/get the track color (selected state)
    */
    void SetTrackOnColor(const std::string& strColor);
    std::string GetTrackOnColor() const { return m_strTrackOnColor; }

    /** Set/get the thumb color (unselected state)
    */
    void SetThumbOffColor(const std::string& strColor);
    std::string GetThumbOffColor() const { return m_strThumbOffColor; }

    /** Set/get the thumb color (selected state)
    */
    void SetThumbOnColor(const std::string& strColor);
    std::string GetThumbOnColor() const { return m_strThumbOnColor; }

    /** Set the track image (unselected state); an empty strImage clears it and falls back to color self-drawing
    */
    void SetTrackOffImage(const std::string& strImage);
    std::string GetTrackOffImage() const { return m_strTrackOffImage; }

    /** Set the track image (selected state); an empty strImage clears it and falls back to color self-drawing
    */
    void SetTrackOnImage(const std::string& strImage);
    std::string GetTrackOnImage() const { return m_strTrackOnImage; }

    /** Set the thumb image (unselected state); an empty strImage clears it and falls back to color self-drawing
    */
    void SetThumbOffImage(const std::string& strImage);
    std::string GetThumbOffImage() const { return m_strThumbOffImage; }

    /** Set the thumb image (selected state); an empty strImage clears it and falls back to color self-drawing
    */
    void SetThumbOnImage(const std::string& strImage);
    std::string GetThumbOnImage() const { return m_strThumbOnImage; }

    /** Set the distance between the thumb image square box and the track edge (DPI-aware), default 0
    *   Note: the side length of the thumb image square box equals the track height; draw shadows and other padding inside the image
    */
    void SetThumbPadding(int32_t nPadding, bool bNeedDpiScale = true);
    int32_t GetThumbPadding() const { return m_nThumbPadding; }

    /** Set/get the text inside the track (selected state)
    */
    void SetTextOn(const std::string& strText);
    std::string GetTextOn() const { return m_strTextOn; }

    /** Set/get the text inside the track (unselected state)
    */
    void SetTextOff(const std::string& strText);
    std::string GetTextOff() const { return m_strTextOff; }

    /** Set/get the text color inside the track (selected state)
    */
    void SetTextOnColor(const std::string& strColor);
    std::string GetTextOnColor() const { return m_strTextOnColor; }

    /** Set/get the text color inside the track (unselected state)
    */
    void SetTextOffColor(const std::string& strColor);
    std::string GetTextOffColor() const { return m_strTextOffColor; }

    /** Set the icon inside the track (selected state); an empty strImage clears it
    */
    void SetImageOn(const std::string& strImage);
    std::string GetImageOn() const { return m_strImageOn; }

    /** Set the icon inside the track (unselected state); an empty strImage clears it
    */
    void SetImageOff(const std::string& strImage);
    std::string GetImageOff() const { return m_strImageOff; }

    /** Set/get the loading state (while loading, a spinning indicator is drawn inside the thumb and user clicks to toggle are disabled)
    */
    void SetLoading(bool bLoading);
    bool IsLoading() const { return m_bLoading; }

    /** Set/get the loading indicator color
    */
    void SetLoadingColor(const std::string& strColor);
    std::string GetLoadingColor() const { return m_strLoadingColor; }

    /** Set/get the track color in the disabled state
    */
    void SetTrackDisabledColor(const std::string& strColor);
    std::string GetTrackDisabledColor() const { return m_strTrackDisabledColor; }

    /** Set/get the thumb color in the disabled state
    */
    void SetThumbDisabledColor(const std::string& strColor);
    std::string GetThumbDisabledColor() const { return m_strThumbDisabledColor; }

protected:
    /** Triggered when the selection state changes (from CheckBox), used to start the toggle animation
    */
    virtual void OnPrivateSetSelected() override;

private:
    /** Calculate the thumb image square box (translated along the track according to current animation progress, vertically centered)
    */
    UiRect GetThumbRect() const;

    /** Get the effective animation progress: returns the target value directly (0 or 100) when disabled
    */
    int32_t GetEffectiveAnimValue() const;

    /** Draw the text/icon inside the track (centered in the available area; icon and text can be combined)
    * @param [in] rcContent Available area
    * @param [in] strText   Text content
    * @param [in] pImage    Icon (may be null)
    * @param [in] textColor Text color
    * @param [in] nAlpha    Opacity [0, 255]
    */
    void PaintSwitchContent(IRender* pRender, const UiRect& rcContent, const std::string& strText,
                            Image* pImage, UiColor textColor, uint8_t nAlpha) const;

    /** Draw the loading spinner indicator
    */
    void PaintLoadingIndicator(IRender* pRender, const UiRect& rcThumb) const;

    /** Loading animation timer callback
    */
    void OnLoadingTimer();

    /** Interpolate two colors by progress
    * @param [in] t Progress value, range [0, 1]
    */
    static UiColor LerpColor(UiColor colorFrom, UiColor colorTo, double t);

    /** Set/update an image (released when strImage is empty)
    */
    void UpdateSwitchImage(std::unique_ptr<Image>& pImage, const std::string& strImage);

    /** Draw an image to the destination rectangle with the specified opacity
    * @param [in] nAlpha Image opacity, range [0, 255]
    */
    void DrawSwitchImage(IRender* pRender, Image* pImage, const UiRect& rcDest, uint8_t nAlpha) const;

    /** Whether the track has a pair of usable images configured (off/on must be configured in pairs)
    */
    bool HasTrackImages() const;

    /** Whether the thumb has a pair of usable images configured (off/on must be configured in pairs)
    */
    bool HasThumbImages() const;

private:
    /** Animation duration (milliseconds)
    */
    int32_t m_nAnimationMs;

    /** Current animation progress (0: unselected, 100: selected)
    */
    int32_t m_nAnimValue;

    std::string m_strTrackOffColor;     //Track color (unselected)
    std::string m_strTrackOnColor;      //Track color (selected)
    std::string m_strThumbOffColor;     //Thumb color (unselected)
    std::string m_strThumbOnColor;      //Thumb color (selected)

    std::string m_strTrackOffImage;     //Track image property (unselected)
    std::string m_strTrackOnImage;      //Track image property (selected)
    std::string m_strThumbOffImage;     //Thumb image property (unselected)
    std::string m_strThumbOnImage;      //Thumb image property (selected)

    std::string m_strTextOn;            //Text inside track (selected)
    std::string m_strTextOff;           //Text inside track (unselected)
    std::string m_strTextOnColor;       //Text color inside track (selected)
    std::string m_strTextOffColor;      //Text color inside track (unselected)
    std::string m_strImageOn;           //Icon property inside track (selected)
    std::string m_strImageOff;          //Icon property inside track (unselected)
    std::string m_strTrackDisabledColor; //Track color in disabled state
    std::string m_strThumbDisabledColor; //Thumb color in disabled state
    std::string m_strLoadingColor;       //Loading indicator color

    /** Distance between the thumb image square box and the track edge (physical pixels after DPI scaling)
    */
    int32_t m_nThumbPadding;

    std::unique_ptr<Image> m_pTrackOffImage;
    std::unique_ptr<Image> m_pTrackOnImage;
    std::unique_ptr<Image> m_pThumbOffImage;
    std::unique_ptr<Image> m_pThumbOnImage;
    std::unique_ptr<Image> m_pImageOn;
    std::unique_ptr<Image> m_pImageOff;

    /** Loading state
    */
    bool m_bLoading;

    /** Rotation angle of the loading indicator (degrees)
    */
    int32_t m_nLoadingAngle;

    /** Loading indicator timer
    */
    WeakCallbackFlag m_loadingTimer;

    /** Toggle animation player
    */
    std::unique_ptr<AnimationPlayer> m_pAnimationPlayer;
};

} // namespace ui

#endif // UI_CONTROL_SWITCH_H_
