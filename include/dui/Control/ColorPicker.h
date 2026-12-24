#ifndef UI_CONTROL_COLORPICKER_H_
#define UI_CONTROL_COLORPICKER_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Control/Label.h"

namespace ui
{

/** Color picker, an independent window
*/
class Control;
class ColorPickerRegular;
class ColorPickerStatard;
class ColorPickerStatardGray;
class ColorPickerCustom;
class DUI_API ColorPicker : public WindowImplBase
{
    typedef WindowImplBase BaseClass;
public:
    ColorPicker();
    virtual ~ColorPicker() override;

    /** The following three interfaces must be overridden; the parent class calls these interfaces to build the window
     * GetSkinFolder        The interface sets the window skin resource path to be drawn
     * GetSkinFile            The interface sets the xml description file of the window to be drawn
     */
    virtual std::string GetSkinFolder() override;
    virtual std::string GetSkinFile() override;

public:
    /** 设置所选颜色
    * @param[in] color 需要显示的颜色
    * 说明：该接口既可以在窗口创建之前调用，也可以在窗口创建之后调用；
    *       在窗口创建之前调用时，颜色值会暂存，在窗口创建完成(OnInitWindow)后再应用。
    */
    void SetSelectedColor(const UiColor& color);

    /** Get the finally selected color when the window is closed
    */
    UiColor GetSelectedColor() const;

    /** Listen to the color selection event
    * @param[in] callback The callback function triggered when the selected color changes
    *            Parameter description:
                        wParam: The currently newly selected color value; a color can be generated with UiColor((uint32_t)wParam)
                        lParam: The previously selected old color value; a color can be generated with UiColor((uint32_t)lParam)
    */
    void AttachSelectColor(const EventCallback& callback);

    /** Listen to the window close event
     * @param[in] callback Specifies the callback function after closing; in this callback, the GetSelectedColor() function can be called to get the selected color value
                           The wParam of the parameter indicates how the window close was triggered:
     *                      0 - means closing this window via "OK"
                           1 - means closing this window by clicking the "Close" button of the window (default)
                           2 - means closing this window via "Cancel"
     */
    void AttachWindowClose(const EventCallback& callback);

    /** 设置是否在窗口创建时自动调整位置，避免完全遮挡父窗口
    * @param[in] bAdjust 是否启用"不遮挡父窗口"的贴边定位：
    *             true  - 窗口创建后会自动贴到父窗口的右侧或左侧显示，避免遮挡父窗口内容；
    *             false - 默认值，沿用原有逻辑（按创建参数决定是否居中显示），不改变窗口定位。
    *   说明：默认关闭，避免影响 ColorPicker 的其他调用方（如 PropertyGrid 颜色属性）；
    *        仅示例程序 ColorPickerDemo 显式开启本开关。
    */
    void SetAdjustWindowPos(bool bAdjust);

protected:
    /** Called when the control to be created is not a standard control name
    * @param [in] strClass The control name
    * @return Returns a custom control pointer; in general, create a custom control according to the strClass parameter
    */
    virtual Control* CreateControl(const std::string& strClass) override;

private:
    /** Called after the window is created, for subclasses to do some initialization work
    */
    virtual void OnInitWindow() override;

    /** Window close message (WM_CLOSE)
    * @param [in] wParam The wParam parameter of the message
    * @param [in] nativeMsg The original message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true means the message has been handled successfully and no longer needs to be passed to the window procedure; returning false means the message continues to be passed to the window procedure for processing
    * @return Returns the processing result of the message; if the application handles this message, it should return zero
    */
    virtual LRESULT OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** 键盘按下消息（WM_KEYDOWN）
    *   用于支持对话框的常用键盘操作：Esc 取消、Enter 确认
    * @param [in] vkCode 虚拟键盘代码
    * @param [in] modifierKey 按键状态键(Shift, Ctrl, Alt等，不包括左右键)
    * @param [in] nativeMsg 从系统接收到的原始消息内容
    * @param [out] bHandled 消息是否已经处理
    * @return 返回消息的处理结果，如果应用程序处理此消息，应返回零
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** 内部选择了新颜色
    */
    void OnSelectColor(const UiColor& newColor);

    /** 调整窗口位置，避免完全遮挡父窗口
    *   窗口创建时默认在父窗口上居中显示，会盖住父窗口的内容；
    *   这里改为优先贴在父窗口的右侧或左侧显示，两侧都放不下时贴到工作区边缘，
    *   父窗口不存在时保持原有位置不变。
    */
    void AdjustWindowPos();

    /** 把颜色应用到"新颜色"和"原颜色"两个预览控件，以及各个选色控件
    * @param[in] color 需要显示的颜色
    */
    void ApplyColor(const UiColor& color);

    /** 设置颜色预览控件(Label)的背景色与文字颜色
    * @param[in] pLabel 需要设置的控件
    * @param[in] color 需要显示的颜色
    */
    static void SetColorLabel(Label* pLabel, const UiColor& color);

    /** 根据背景色计算对比度最佳的前景文本颜色（黑或白）
    *   使用 YIQ 公式: Y = 0.299R + 0.587G + 0.114B
    *   Y >= 128 时选择黑色文本，否则选择白色文本
    */
    void OnPickColorFromScreen();

    /** 复制颜色值到剪贴板，并弹出 Toast 提示作为反馈
    * @param[in] colorValue 需要复制的颜色文本（如 "#AARRGGBB"）；为空时不做任何操作
    *   说明：Toast 为非模态提示，不抢占父窗口焦点，约 1.5 秒后自动消失；
    *        文本由"已复制"多语言文案与颜色值拼接而成。
    */
    void CopyColorToClipboard(const std::string& colorValue);

    /** 复制颜色值到剪贴板，并弹出 Toast 提示作为反馈
    * @param[in] colorValue 需要复制的颜色文本（如 "#AARRGGBB"）；为空时不做任何操作
    *   说明：Toast 为非模态提示，不抢占父窗口焦点，约 1.5 秒后自动消失；
    *        文本由"已复制"多语言文案与颜色值拼接而成。
    */

private:
    /** The interface of the newly selected color control
    */
    Label* m_pNewColor;

    /** The interface of the original color control
    */
    Label* m_pOldColor;

    /** The interface of the regular color control
    */
    ColorPickerRegular* m_pRegularPicker;

    /** The interface of the standard color control
    */
    ColorPickerStatard* m_pStatardPicker;

    /** The interface of the standard color control (gray)
    */
    ColorPickerStatardGray* m_pStatardGrayPicker;

    /** The interface of the custom color control
    */
    ColorPickerCustom* m_pCustomPicker;

    /** The selected color
    */
    UiColor m_selectedColor;

    /** 窗口创建之前，通过SetSelectedColor接口设置的颜色值(暂存，OnInitWindow时应用)
    */
    UiColor m_initColor;

    /** m_initColor是否有效
    */
    bool m_bInitColorValid;

    /** 选择颜色的监听事件
    */
    EventCallback m_colorCallback;

    /** 是否启用"不遮挡父窗口"的贴边定位（默认false，沿用原有逻辑）
    */
    bool m_bAdjustWindowPos;
};

} // namespace ui

#endif //UI_CONTROL_COLORPICKER_H_
