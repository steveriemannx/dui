#ifndef UI_CONTROL_SCREENCOLORPICKER_H_
#define UI_CONTROL_SCREENCOLORPICKER_H_

#include "dui/Core/Control.h"
#include "dui/Utils/WinImplBase.h"
#include "dui/Render/IRender.h"
#include <memory>
#include <string>

namespace ui
{
class ScreenColorPicker;

/** Fullscreen screen color picking window used by ColorPicker.
 * The controls it creates are owned by the window tree; m_pScreenColorPicker is
 * a non-owning borrow that becomes invalid when the window tree is destroyed.
 */
class ScreenColorPickerWnd : public WindowImplBase
{
    typedef WindowImplBase BaseClass;
public:
    ScreenColorPickerWnd();
    std::string GetSkinFolder() override;
    std::string GetSkinFile() override;
    Control* CreateControl(const std::string& strClass) override;
    void OnWindowExitFullscreen() override;
    bool ScreenCapture(const Window* pWindow);
    UiColor GetSelColor() const;

private:
    /** Bitmap display control borrowed from the window tree. */
    ScreenColorPicker* m_pScreenColorPicker;

    /** Screen bitmap captured for the picker controls. */
    std::shared_ptr<IBitmap> m_spBitmap;
};

} // namespace ui

#endif // UI_CONTROL_SCREENCOLORPICKER_H_
