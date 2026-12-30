#ifndef UI_CONTROL_COLORPICKER_REGULAR_H_
#define UI_CONTROL_COLORPICKER_REGULAR_H_

#include "dui/Box/VirtualListBox.h"

namespace ui
{
/** Color picker: common colors
*/
class ColorPickerRegularProvider;
class DUI_API ColorPickerRegular : public VirtualVTileListBox
{
    typedef VirtualVTileListBox BaseClass;
public:
    explicit ColorPickerRegular(Window* pWindow);
    virtual ~ColorPickerRegular() override;

    /** Get the control type
    */
    virtual std::string GetType() const override;

    /** Select a color
    */
    void SelectColor(const UiColor& color);

    /** Get the currently selected color
    */
    UiColor GetSelectedColor() const;

    /** Listen for color selection events
    * @param [in] callback Callback invoked when the selected color changes
    * @param [in] callbackID ID corresponding to the callback (used to remove the callback)
    * Parameter description:
    *    wParam: Newly selected color value; use UiColor((uint32_t)wParam) to create the color
    *    lParam: Previously selected color value; use UiColor((uint32_t)lParam) to create the color
    */
    void AttachSelectColor(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelectColor, callback, callbackID); }

    /** Set control position
    */
    virtual void SetPos(UiRect rc) override;

    /** Set the number of displayed columns
    */
    void SetColumns(int32_t nColumns);

    /** Set attributes
    */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

private:
    /** Common color data provider
    */
    std::unique_ptr<ColorPickerRegularProvider> m_regularColors;

    /** Size of the originally configured element control
    */
    UiSize m_szItem;
};

}//namespace ui

#endif //UI_CONTROL_COLORPICKER_REGULAR_H_
