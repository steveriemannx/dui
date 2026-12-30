#ifndef DUI_CORE_COLORCONVERTER_H_
#define DUI_CORE_COLORCONVERTER_H_

#include "dui/Core/UiTypes.h"

/**
 * @file ColorConverter.h
 * @brief Color space conversion utility class
 *
 * ============================================================================
 * Parameter value range description
 * ============================================================================
 *
 * [OKLCH color space]
 * - L (Lightness): 0.0 - 1.0
 *   * 0.0 represents black, 1.0 represents white
 *   * 0.5 is neutral gray
 *
 * - C (Chroma): 0.0 - ~0.4+
 *   * 0.0 means achromatic (grayscale)
 *   * Larger values mean more vivid colors
 *   * The maximum depends on L and H; in practice it can reach 0.3-0.4 or more
 *
 * - H (Hue): 0 - 360
 *   * 0/360 = Red
 *   * 60 = Yellow
 *   * 120 = Green
 *   * 180 = Cyan
 *   * 240 = Blue
 *   * 300 = Magenta
 *
 * [RGB color space]
 * - Components: 0 - 255 (bytes) or 0.0 - 1.0 (double)
 *
 * [HSL color space]
 * - H (Hue): 0 - 360
 *   * 0/360 = Red
 *   * 60 = Yellow
 *   * 120 = Green
 *   * 180 = Cyan
 *   * 240 = Blue
 *   * 300 = Magenta
 *
 * - S (Saturation): 0.0 - 1.0
 *   * 0.0 = grayscale (achromatic)
 *   * 1.0 = maximum saturation
 *
 * - L (Lightness): 0.0 - 1.0
 *   * 0.0 = black
 *   * 1.0 = white
 *   * 0.5 = most vivid color
 *
 * [Hex format]
 * - Format: "#AARRGGBB" or "#RRGGBB"
 *   * AA = Alpha (00-FF, transparent-opaque)
 *   * RR = Red (00-FF)
 *   * GG = Green (00-FF)
 *   * BB = Blue (00-FF)
 *
 * [Relative luminance]
 * - Range: 0.0 - 1.0
 *   * 0.0 represents darkest (pure black)
 *   * 1.0 represents brightest (pure white)
 *
 * [Contrast ratio]
 * - Range: 1.0 - 21.0
 *   * 1.0 = no contrast (same color)
 *   * 4.5 = WCAG AA standard (normal text)
 *   * 7.0 = WCAG AAA standard (normal text)
 *   * 3.0 = WCAG AA standard (large text)
 *   * 21.0 = maximum contrast (black and white)
 *
 * ============================================================================
 * Conversion formulas
 * ============================================================================
 *
 * [sRGB to Linear RGB]
 * - If x <= 0.04045: linear = x / 12.92
 * - Otherwise: linear = ((x + 0.055) / 1.055) ^ 2.4
 *
 * [Linear RGB to sRGB]
 * - If x <= 0.0031308: srgb = 12.92 * x
 * - Otherwise: srgb = 1.055 * (x ^ (1/2.4)) - 0.055
 *
 * [RGB to relative luminance]
 * - Y = 0.2126 * R_linear + 0.7152 * G_linear + 0.0722 * B_linear
 *
 * [Contrast ratio calculation]
 * - contrast = (L1 + 0.05) / (L2 + 0.05)
 * - Where L1 is the relative luminance of the lighter color and L2 is that of the darker color
 */

namespace ui {

/** @class ColorConverter
 *  @brief Color space conversion utility class
 *  @details Provides conversions among OKLCH, RGB, Hex and other color formats (all functions are static)
 */
class DUI_API ColorConverter
{
public:
    // ==================== Hex <-> RGB ====================

    /** @brief Parse a Hex color string
     *  @param colorStr Hex color string, e.g. "#FFAABBCC"
     *  @param alpha Output alpha value (0-255)
     *  @param r Output red value (0-255)
     *  @param g Output green value (0-255)
     *  @param b Output blue value (0-255)
     *  @return Returns true on successful parsing; otherwise false
     */
    static bool ParseHexColor(const std::string& colorStr, uint8_t& alpha, uint8_t& r, uint8_t& g, uint8_t& b);

    /** @brief Convert RGB to a Hex string
     *  @param alpha Alpha value (0-255)
     *  @param r Red value (0-255)
     *  @param g Green value (0-255)
     *  @param b Blue value (0-255)
     *  @return Hex color string, e.g. "#FFAABBCC"
     */
    static std::string RGBToHex(uint8_t alpha, uint8_t r, uint8_t g, uint8_t b);

    /** @brief Convert RGB to the HSL color space
     *  @param r Red value (0-255)
     *  @param g Green value (0-255)
     *  @param b Blue value (0-255)
     *  @param h Output hue (0-360)
     *  @param s Output saturation (0.0-1.0)
     *  @param l Output lightness (0.0-1.0)
     *  @note HSL is a more intuitive color representation and is convenient for proportional adjustment
     */
    static void RGBToHSL(uint8_t r, uint8_t g, uint8_t b, double& h, double& s, double& l);

    /** @brief Convert the HSL color space to RGB
     *  @param h Hue (0-360)
     *  @param s Saturation (0.0-1.0)
     *  @param l Lightness (0.0-1.0)
     *  @param r Output red value (0-255)
     *  @param g Output green value (0-255)
     *  @param b Output blue value (0-255)
     */
    static void HSLToRGB(double h, double s, double l, uint8_t& r, uint8_t& g, uint8_t& b);

    // ==================== Relative luminance ====================

    /** @brief Calculate the relative luminance of an RGB color
     *  @param r Red value (0-255)
     *  @param g Green value (0-255)
     *  @param b Blue value (0-255)
     *  @return Relative luminance value (0-1)
     */
    static double GetRelativeLuminance(uint8_t r, uint8_t g, uint8_t b);

    /** @brief Calculate the contrast ratio between two colors
     *  @param color1 Hex string of color 1
     *  @param color2 Hex string of color 2
     *  @return Contrast ratio value; returns 0.0 on failure
     */
    static double CalculateContrastRatio(const std::string& color1, const std::string& color2);

    // ==================== RGB <-> OKLCH ====================

    /** @brief Convert RGB to OKLCH
     *  @param r Red value (0-255)
     *  @param g Green value (0-255)
     *  @param b Blue value (0-255)
     *  @param L Output lightness value (0-1)
     *  @param C Output chroma value (0~)
     *  @param H Output hue value (0-360)
     *  @return Returns true on successful conversion; otherwise false
     */
    static bool RGBToOKLCH(uint8_t r, uint8_t g, uint8_t b, double& L, double& C, double& H);

    /** @brief Convert RGB (double) to OKLCH
     *  @param red Red value (0.0-1.0)
     *  @param green Green value (0.0-1.0)
     *  @param blue Blue value (0.0-1.0)
     *  @param L Output lightness value (0-1)
     *  @param C Output chroma value (0~)
     *  @param H Output hue value (0-360)
     *  @return Returns 0 on success, -1 on failure
     */
    static int RGBToOKLCH(double red, double green, double blue, double* L, double* C, double* H);

    /** @brief Convert OKLCH to an ARGB hexadecimal string
     *  @param L Lightness value (0-1; values outside range are automatically clamped)
     *  @param C Chroma value (negative values are automatically clamped to 0)
     *  @param H Hue value (0-360; values outside range are automatically normalized)
     *  @param alpha Alpha value (0-255)
     *  @return ARGB hexadecimal string, e.g. "#FFAABBCC"
     */
    static std::string OKLCHToARGB(double L, double C, double H, uint8_t alpha);

    /** @brief Convert OKLCH to RGB
     *  @param L Lightness value (0-1; values outside range are automatically clamped)
     *  @param C Chroma value (negative values are automatically clamped to 0)
     *  @param H Hue value (0-360; values outside range are automatically normalized)
     *  @param red Output red value (0.0-1.0)
     *  @param green Output green value (0.0-1.0)
     *  @param blue Output blue value (0.0-1.0)
     *  @return Returns 0 on success, -1 on failure
     */
    static int OKLCHToRGB(double L, double C, double H, double* red, double* green, double* blue);

    /** @brief Convert OKLCH to RGB (bytes)
     *  @param L Lightness value (0-1)
     *  @param C Chroma value
     *  @param H Hue value (0-360)
     *  @param red Output red value (0-255)
     *  @param green Output green value (0-255)
     *  @param blue Output blue value (0-255)
     *  @return Returns 0 on success, -1 on failure
     */
    static int OKLCHToRGB(double L, double C, double H, uint8_t& red, uint8_t& green, uint8_t& blue);

private:
    /** @brief sRGB transfer function (gamma correction) */
    static double sRGBTransferFunction(double x);

    /** @brief Inverse sRGB transfer function */
    static double InverseSRGBTransferFunction(double x);

    /** @brief Cube root function */
    static double Cbrt(double x);

    static constexpr double PI = 3.14159265358979323846;  ///< Pi constant
};

}  // namespace ui

#endif  // DUI_CORE_COLORCONVERTER_H_
