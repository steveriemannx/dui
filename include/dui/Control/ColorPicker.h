#ifndef UI_CONTROL_COLORPICKER_H_
#define UI_CONTROL_COLORPICKER_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Control/Label.h"
#include "dui/Core/ControlPtrT.h"

namespace ui
{

/** Color picker, standalone window
*/
class Control;
class ColorPickerRegular;
class ColorPickerStandard;
class ColorPickerStandardGray;
class ColorPickerCustom;
class DUI_API ColorPicker : public WindowImplBase
{
    typedef WindowImplBase BaseClass;
public:
    ColorPicker();
    virtual ~ColorPicker() override;

    /** The following three interfaces must be overridden; the base class calls them to build the window
     * GetSkinFolder        Sets the skin resource path of the window to draw
     * GetSkinFile         Sets the XML description file of the window to draw
     */
    virtual std::string GetSkinFolder() override;
    virtual std::string GetSkinFile() override;

public:
    /** Sets the selected color
    * @param[in] color Color to display
    * Note: This interface can be called either before or after the window is created;
    *       when called before window creation, the color value is cached and applied after window creation completes (OnInitWindow).
    */
    void SetSelectedColor(const UiColor& color);

    /** Gets the final selected color when the window closes
    */
    UiColor GetSelectedColor() const;

    /** Listens for color selection events
    * @param[in] callback Callback invoked when the selected color changes
    *            Parameter description:
                        wParam: Current newly selected color value; use UiColor((uint32_t)wParam) to construct the color
                        lParam: Previous selected color value; use UiColor((uint32_t)lParam) to construct the color
    */
    void AttachSelectColor(const EventCallback& callback);

    /** Listens for window close events
     * @param[in] callback Callback invoked after closing; inside it you can call GetSelectedColor() to get the selected color
                           Parameter wParam indicates how the window close was triggered:
     *                     0 - "OK" closed this window
                           1 - Clicked the window's "Close" button to close this window (default)
                           2 - "Cancel" closed this window
     */
    void AttachWindowClose(const EventCallback& callback);

    /** Sets whether to automatically adjust the position on window creation to avoid completely covering the parent window
    * @param[in] bAdjust Whether to enable "do not cover the parent window" edge docking:
    *             true  - After creation, the window is automatically docked to the right or left side of the parent window to avoid covering its content;
    *             false - Default; keeps the original logic (centering based on creation parameters), no change to window positioning.
    *   Note: Disabled by default to avoid affecting other ColorPicker callers (such as PropertyGrid color properties);
    *        only the example program ColorPickerDemo explicitly enables this switch.
    */
    void SetAdjustWindowPos(bool bAdjust);

protected:
    /** Called when the control to create is not a standard control name
    * @param [in] strClass Control class name
    * @return Returns a custom control pointer; typically creates a custom control based on the strClass parameter
    */
    virtual Control* CreateControl(const std::string& strClass) override;

private:
    /** Called after the window is created, for initialisation work in subclasses
    */
    virtual void OnInitWindow() override;

    /** Window close message (WM_CLOSE)
    * @param [in] wParam Message wParam parameter
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means it was handled successfully and need not be passed to the window procedure; false means continue passing it to the window procedure
    * @return Message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Key down message (WM_KEYDOWN)
    *   Used to support common dialog keyboard operations: Esc cancels, Enter confirms
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Modifier keys (Shift, Ctrl, Alt, etc., excluding left/right keys)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled
    * @return Message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** A new color was selected internally
    */
    void OnSelectColor(const UiColor& newColor);

    /** Adjusts the window position to avoid completely covering the parent window
    *   By default, the window is centered on the parent window at creation, covering its content;
    *   here it is changed to prefer docking to the right or left side of the parent window, and when neither side fits, dock to the work area edge;
    *   if the parent window does not exist, keep the original position unchanged.
    */
    void AdjustWindowPos();

    /** Applies the color to the "new color" and "original color" preview controls and to each color selector control
    * @param[in] color Color to display
    */
    void ApplyColor(const UiColor& color);

    /** Sets the background color and text color of the color preview control (Label)
    * @param[in] pLabel Control to configure
    * @param[in] color Color to display
    */
    static void SetColorLabel(Label* pLabel, const UiColor& color);

    /** Computes the best-contrast foreground text color (black or white) for the background color
    *   Uses the YIQ formula: Y = 0.299R + 0.587G + 0.114B
    *   Chooses black text when Y >= 128, otherwise white text
    */
    static UiColor GetContrastTextColor(const UiColor& bkColor);

    /** Picks a color from the screen
    */
    void OnPickColorFromScreen();

    /** Copies the color value to the clipboard and shows a Toast prompt as feedback
    * @param[in] colorValue Color text to copy (e.g. "#AARRGGBB"); does nothing when empty
    *   Note: Toast is a non-modal prompt that does not steal focus from the parent window and disappears automatically after about 1.5 seconds;
    *        the text is composed of the localized "Copied" string and the color value.
    */
    void CopyColorToClipboard(const std::string& colorValue);

private:
    /** Newly selected color control interface
    */
    ControlPtrT<Label> m_pNewColor;

    /** Original color control interface
    */
    ControlPtrT<Label> m_pOldColor;

    /** Common color control interface
    */
    ColorPickerRegular* m_pRegularPicker;

    /** Standard color control interface
    */
    ColorPickerStandard* m_pStandardPicker;

    /** Standard color control interface (gray)
    */
    ColorPickerStandardGray* m_pStandardGrayPicker;

    /** Custom color control interface
    */
    ColorPickerCustom* m_pCustomPicker;

    /** Selected color
    */
    UiColor m_selectedColor;

    /** Color value set through SetSelectedColor before window creation (cached, applied in OnInitWindow)
    */
    UiColor m_initColor;

    /** Whether m_initColor is valid
    */
    bool m_bInitColorValid;

    /** Color selection listener event
    */
    EventCallback m_colorCallback;

    /** Whether "do not cover parent window" edge docking is enabled (default false, original logic preserved)
    */
    bool m_bAdjustWindowPos;
};

} // namespace ui

#endif //UI_CONTROL_COLORPICKER_H_
