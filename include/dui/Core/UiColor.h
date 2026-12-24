#ifndef UI_CORE_UICOLOR_H_
#define UI_CORE_UICOLOR_H_

#include "dui/Core/UiColors.h"

namespace ui 
{
/** COLORREF 风格的颜色值（32位，0x00BBGGRR，仅包含RGB值）
*   说明：Windows SDK 与第三方库（如 cximage）都定义了全局的 COLORREF、RGB 等名字，
*        为避免重名冲突，项目内部统一使用 UiColorRef 与 MakeColorRef
*/
typedef uint32_t UiColorRef;

/** 组合RGB分量生成颜色值（等价于Windows的RGB宏，格式为0x00BBGGRR）
*/
inline constexpr UiColorRef MakeColorRef(uint8_t r, uint8_t g, uint8_t b)
{
    return (UiColorRef)((uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16));
}

/** Wrapper for color values (ARGB format)
*/
class DUI_API UiColor
{
public:

    // Color value type
    typedef uint32_t ARGB;

    UiColor():
        Argb(0)
    {
    }

    UiColor(uint8_t r, uint8_t g, uint8_t b)
    {
        Argb = MakeARGB(255, r, g, b);
    }

    UiColor(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
    {
        Argb = MakeARGB(a, r, g, b);
    }

    explicit UiColor(ARGB argb)
    {
        Argb = argb;
    }

    explicit UiColor(int32_t argb)
    {
        Argb = (ARGB)argb;
    }

    /** Get the Alpha value of the color
    */
    uint8_t GetAlpha() const { return (uint8_t)(Argb >> AlphaShift); }

    /** Get the Alpha value of the color
    */
    uint8_t GetA() const { return (uint8_t)(Argb >> AlphaShift); }

    /** Get the Red value of the color
    */
    uint8_t GetRed() const { return (uint8_t)(Argb >> RedShift); }

    /** Get the Red value of the color
    */
    uint8_t GetR() const { return (uint8_t)(Argb >> RedShift); }

    /** Get the Green value of the color
    */
    uint8_t GetGreen() const { return (uint8_t)(Argb >> GreenShift); }

    /** Get the Green value of the color
    */
    uint8_t GetG() const { return (uint8_t)(Argb >> GreenShift); }

    /** Get the Blue value of the color
    */
    uint8_t GetBlue() const { return (uint8_t)(Argb >> BlueShift); }

    /** Get the Blue value of the color
    */
    uint8_t GetB() const { return (uint8_t)(Argb >> BlueShift); }

    /** Get the ARGB value of the color
    */
    ARGB GetARGB() const { return Argb; }

    /** Whether the color value is empty
    */
    bool IsEmpty() const { return Argb == 0; }

    /** Set the ARGB value of the color
    */
    void SetARGB(ARGB argb) { Argb = argb; }

    /** Set the color from a COLORREF color value (COLORREF only contains RGB values, without the A value)
    */
    void SetFromCOLORREF(UiColorRef rgb)
    {
        Argb = MakeARGB(255, (uint8_t)rgb, (uint8_t)(rgb >> 8), (uint8_t)(rgb >> 16));
    }

    /** Convert an ARGB color to a COLORREF color value (COLORREF only contains RGB values, without the A value)
    */
    UiColorRef ToCOLORREF(bool bDarkThemeStyle) const
    {
        if (GetA() == 255) {
            //无透明度
            return MakeColorRef(GetRed(), GetGreen(), GetBlue());
        }
        else {
            if (bDarkThemeStyle) {
                //深色主题
                uint32_t R = (uint32_t)GetA() * GetR() / 255;
                uint32_t G = (uint32_t)GetA() * GetG() / 255;
                uint32_t B = (uint32_t)GetA() * GetB() / 255;
                return MakeColorRef((uint8_t)R, (uint8_t)G, (uint8_t)B);
            }
            else {
                //浅色主题
                uint32_t R = (uint32_t)GetA() * GetR() / 255 + 255 - GetA();
                uint32_t G = (uint32_t)GetA() * GetG() / 255 + 255 - GetA();
                uint32_t B = (uint32_t)GetA() * GetB() / 255 + 255 - GetA();
                return MakeColorRef((uint8_t)R, (uint8_t)G, (uint8_t)B);
            }
        }
    }

    /** 判断是否与另外一个颜色值相同
    */
    bool Equals(const UiColor& dst) const
    {
        return Argb == dst.Argb;
    }

    /** Determine whether the two values are equal
    */
    friend bool operator == (const UiColor& a, const UiColor& b)
    {
        return a.Equals(b);
    }

    /** Determine whether the two values are not equal
    */
    friend bool operator != (const UiColor& a, const UiColor& b)
    {
        return !a.Equals(b);
    }

    // A、R、G、B 各分量的移位位数
    enum
    {
        AlphaShift = 24,
        RedShift   = 16,
        GreenShift = 8,
        BlueShift  = 0
    };

    enum
    {
        AlphaMask = 0xff000000,
        RedMask   = 0x00ff0000,
        GreenMask = 0x0000ff00,
        BlueMask  = 0x000000ff
    };

    // 将 A、R、G、B 各分量组合成一个 32 位整数
    static ARGB MakeARGB(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
    {
        return (((ARGB)(b) << BlueShift)  |
                ((ARGB)(g) << GreenShift) |
                ((ARGB)(r) << RedShift)   |
                ((ARGB)(a) << AlphaShift));
    }

private:
    // Color value
    ARGB Argb;
};

} // namespace ui

#endif // UI_CORE_UICOLOR_H_
