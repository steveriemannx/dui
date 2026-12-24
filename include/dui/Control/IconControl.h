#ifndef UI_CONTROL_ICON_CONTROL_H_
#define UI_CONTROL_ICON_CONTROL_H_

#include "dui/Core/Control.h"

namespace ui
{
class IBitmap;

/** 用于显示图标的控件，适合小图标类的图片资源显示，功能较简单
 *  位图的数据格式为32位的位图(外部处理)：
 *    Windows平台为BGRA: struct BGRA { uint8_t b, g, r, a; };
 *    非Windows平台RGBA: struct RGBA { uint8_t r, g, b, a; };
 *  位图的Alpha类型为预乘（AlphaType::kPremul，外部预乘）
 *  线程模型：单线程，只能在UI线程中使用
 */
class DUI_API IconControl : public Control
{
    typedef Control BaseClass;
public:
    explicit IconControl(Window* pWindow);
    virtual ~IconControl() override;
    IconControl(const IconControl&) = delete;
    IconControl& operator=(const IconControl&) = delete;

    /** Get the control type
    */
    virtual std::string GetType() const override;

public:
    /** Set the icon bitmap data
    * @param [in] nWidth The width
    * @param [in] nHeight The height
    * @param [in] pPixelBits The bitmap data
    * @param [in] nPixelBitsSize The length of the bitmap data (in bytes)
    */
    bool SetIconData(int32_t nWidth, int32_t nHeight, const uint8_t* pPixelBits, int32_t nPixelBitsSize);

    /** Clear the icon data
    */
    void ClearIconData();

    /** Get whether icon data is currently available
    */
    bool HasIconData() const;

protected:
    /** Override the parent control's draw function
    */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;

private:
    /** The bitmap data used for drawing
    */
    std::unique_ptr<IBitmap> m_pBitmap;
};

}//namespace ui

#endif //UI_CONTROL_ICON_CONTROL_H_
