/////////////////////////////////////////////////////////////////////////////////////
// Color picker helper class, source:                                                   //
// codeproject.com/Articles/2577/Xguiplus-A-set-of-Photoshop-s-like-color-pickers  //
//                                                                                   //
/////////////////////////////////////////////////////////////////////////////////////
#ifndef UI_CONTROL_COLOR_CONVERT_H_
#define UI_CONTROL_COLOR_CONVERT_H_

#include <math.h>
#include <stdint.h>
#include "dui/Core/UiColor.h"

namespace ui
{

/** Color type (RGB/HSV/HSL) conversion class
*   Provides conversions between HSV/HSL and RGB, as well as gradient sample data generation for color pickers.
*/
class ColorConvert
{
public:
    /** Converts HSV to RGB (outputs normalized components)
    * @param [in] hue Hue (0~360)
    * @param [in] sat Saturation (0~1)
    * @param [in] value Value/brightness (0~1)
    * @param [out] red Returns the red component (0~1)
    * @param [out] green Returns the green component (0~1)
    * @param [out] blue Returns the blue component (0~1)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int HSV2RGB(double hue, double sat, double value, double* red, double* green, double* blue);

    /** Converts HSV to RGB (outputs components in 0~255)
    * @param [in] hue Hue (0~360)
    * @param [in] sat Saturation (0~1)
    * @param [in] value Value/brightness (0~1)
    * @param [out] red Returns the red component (0~255)
    * @param [out] green Returns the green component (0~255)
    * @param [out] blue Returns the blue component (0~255)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int HSV2RGB(double hue, double sat, double value, uint8_t& red, uint8_t& green, uint8_t& blue);

    /** Converts RGB to HSV
    * @param [in] red Red component (0~1)
    * @param [in] green Green component (0~1)
    * @param [in] blue Blue component (0~1)
    * @param [out] hue Returns the hue (0~360)
    * @param [out] sat Returns the saturation (0~1)
    * @param [out] value Returns the value/brightness (0~1)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int RGB2HSV(double red, double green, double blue, double* hue, double* sat, double* value);

    /** Converts HSL to RGB (outputs normalized components)
    * @param [in] hue Hue (0~360)
    * @param [in] sat Saturation (0~1)
    * @param [in] lightness Lightness (0~1)
    * @param [out] red Returns the red component (0~1)
    * @param [out] green Returns the green component (0~1)
    * @param [out] blue Returns the blue component (0~1)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int HSL2RGB(double hue, double sat, double lightness, double* red, double* green, double* blue);

    /** Converts HSL to RGB (outputs components in 0~255)
    * @param [in] hue Hue (0~360)
    * @param [in] sat Saturation (0~1)
    * @param [in] lightness Lightness (0~1)
    * @param [out] red Returns the red component (0~255)
    * @param [out] green Returns the green component (0~255)
    * @param [out] blue Returns the blue component (0~255)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int HSL2RGB(double hue, double sat, double lightness, uint8_t& red, uint8_t& green, uint8_t& blue);

    /** Converts RGB to HSL
    * @param [in] red Red component (0~1)
    * @param [in] green Green component (0~1)
    * @param [in] blue Blue component (0~1)
    * @param [out] hue Returns the hue (0~360)
    * @param [out] sat Returns the saturation (0~1)
    * @param [out] lightness Returns the lightness (0~1)
    * @return 0 on success, -1 if a parameter is invalid
    */
    static int RGB2HSL(double red, double green, double blue, double* hue, double* sat, double* lightness);

    /** Linearly interpolates between the start and end colors and fills color sample data
    * @param [out] buffer Output buffer (stores color values in BGR order)
    * @param [in] samples Number of samples
    * @param [in] start Start color
    * @param [in] end End color
    */
    static void GetRGB(uint32_t* buffer, int samples, UiColorRef start, UiColorRef end);

    /** Generates a hue gradient (fixed saturation and value)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] sat Fixed saturation
    * @param [in] val Fixed value/brightness
    */
    static void HSV_HUE(uint32_t* buffer, int samples, double sat, double val);

    /** Generates a saturation gradient (fixed hue and value)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] hue Fixed hue
    * @param [in] val Fixed value/brightness
    */
    static void HSV_SAT(uint32_t* buffer, int samples, double hue, double val);

    /** Generates a value gradient (fixed hue and saturation)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] hue Fixed hue
    * @param [in] sat Fixed saturation
    */
    static void HSV_VAL(uint32_t* buffer, int samples, double hue, double sat);

    /** Generates a hue gradient (fixed saturation and lightness, HSL space)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] sat Fixed saturation
    * @param [in] lightness Fixed lightness
    */
    static void HSL_HUE(uint32_t* buffer, int samples, double sat, double lightness);

    /** Generates a saturation gradient (fixed hue and lightness, HSL space)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] hue Fixed hue
    * @param [in] lightness Fixed lightness
    */
    static void HSL_SAT(uint32_t* buffer, int samples, double hue, double lightness);

    /** Generates a lightness gradient (fixed hue and saturation, HSL space)
    * @param [out] buffer Output buffer
    * @param [in] samples Number of samples
    * @param [in] hue Fixed hue
    * @param [in] sat Fixed saturation
    */
    static void HSL_LIG(uint32_t* buffer, int samples, double hue, double sat);
};

} //namespace ui

#endif //UI_CONTROL_COLOR_CONVERT_H_
