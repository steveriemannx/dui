#ifndef UI_UTILS_ATTRIBUTUTIL_H_
#define UI_UTILS_ATTRIBUTUTIL_H_

#include "dui/Core/UiTypes.h"
#include <string>
#include <vector>
#include <tuple>

namespace ui
{
class Window;

/** UI attribute parsing utility class, mainly providing the following features:
 *  1. Parse basic geometry attributes such as Size, Point, Rect, Padding, Margin;
 *  2. Parse composite attribute lists with quotes or braces;
 *  3. Parse and validate window sizes (supports pixel values and screen percentages).
 */
class DUI_API AttributeUtil
{
public:
    /** Configuration string parsing: skip one separator character (does not skip the terminating '\0' of the string, avoiding out-of-bounds access)
     * @param [in,out] pPtr Pointer to the current parse position; after the function returns it points to the next character; does nothing when nullptr
     */
    static void SkipSepChar(wchar_t*& pPtr);
    static void SkipSepChar(char*& pPtr);

    /** Parse a Size structure from the configuration, input format such as: "800,500"
     * @param [in] strValue String to parse; may be nullptr (size is cleared in that case)
     * @param [out] size Parsed size (cx corresponds to width, cy corresponds to height)
     */
    static void ParseSizeValue(const wchar_t* strValue, UiSize& size);
    static void ParseSizeValue(const char* strValue, UiSize& size);

    /** Parse a Point structure from the configuration, input format such as: "800,500"
     * @param [in] strValue String to parse; may be nullptr (the point becomes (0,0) in that case)
     * @param [out] size Parsed point (x and y correspond to the two input values in order)
     */
    static void ParsePointValue(const wchar_t* strValue, UiPoint& size);
    static void ParsePointValue(const char* strValue, UiPoint& size);

    /** Parse a Rect structure from the configuration (wide-character version), input format such as: "80,50,60,70"
     * @param [in] strValue String to parse; may be nullptr (rect is cleared in that case)
     * @param [out] rect Parsed rectangle (left, top, right, bottom)
     * @param [in] bCheckSize Whether to check that width and height are non-negative (debug-build assertion only, default true)
     */
    static void ParseRectValue(const wchar_t* strValue, UiRect& rect, bool bCheckSize = true);

    /** Parse a Padding structure from the configuration (wide-character version), input format such as: "4,4,4,4"
     * @param [in] strValue String to parse; may be nullptr (padding is cleared in that case)
     * @param [out] padding Parsed inner padding (left, top, right, bottom); negative values are corrected to 0
     */
    static void ParsePaddingValue(const wchar_t* strValue, UiPadding& padding);

    /** Parse a Margin structure from the configuration (wide-character version), input format such as: "4,4,4,4"
     * @param [in] strValue String to parse; may be nullptr (margin is cleared in that case)
     * @param [out] margin Parsed outer margin (left, top, right, bottom); negative values are corrected to 0
     */
    static void ParseMarginValue(const wchar_t* strValue, UiMargin& margin);

    /** Parse a Rect structure from the configuration (narrow-character version), input format such as: "80,50,60,70"
     * @param [in] strValue String to parse; may be nullptr (rect is cleared in that case)
     * @param [out] rect Parsed rectangle (left, top, right, bottom)
     * @param [in] bCheckSize Whether to check that width and height are non-negative (debug-build assertion only, default true)
     */
    static void ParseRectValue(const char* strValue, UiRect& rect, bool bCheckSize = true);

    /** Parse a Padding structure from the configuration (narrow-character version), input format such as: "4,4,4,4"
     * @param [in] strValue String to parse; may be nullptr (padding is cleared in that case)
     * @param [out] padding Parsed inner padding (left, top, right, bottom); negative values are corrected to 0
     */
    static void ParsePaddingValue(const char* strValue, UiPadding& padding);

    /** Parse a Margin structure from the configuration (narrow-character version), input format such as: "4,4,4,4"
     * @param [in] strValue String to parse; may be nullptr (margin is cleared in that case)
     * @param [out] margin Parsed outer margin (left, top, right, bottom); negative values are corrected to 0
     */
    static void ParseMarginValue(const char* strValue, UiMargin& margin);

    /** Parse an attribute list; valid format examples:
     * (1) Using double quotes: font="system_bold_14" normal_text_color="white" bkcolor="red"
     * (2) Using single quotes: color='black' offset='1,1' blur_radius='2' spread_radius='2'
     * (3) Mixing single and double quotes: color="black" offset='1,1' blur_radius="2" spread_radius='2'
     * (4) Using braces (use braces when single and double quotes cannot be used):
     *     combo_button_class="height='stretch' hovered_image={file='test/arrow_hot.svg' valign='center'}"
     * @param [in] strList Attribute list to parse, formatted as described above
     * @param [out] attributeList Returns the parsed name and value list (cleared first inside the function)
     * @param [in] seperateStartChars Start separator character set; defaults to double quote, single quote, left brace, and left bracket
     * @param [in] seperateEndChars End separator character set, which must pair with the start separator set; defaults to double quote, single quote, right brace, and right bracket
     * @return Returns true when at least one attribute-value pair is parsed, otherwise returns false
     */
    static bool ParseAttributeList(const std::string& strList, std::vector<std::pair<std::string, std::string>>& attributeList,
                                   const std::string& seperateStartChars = "\"'{[",
                                   const std::string& seperateEndChars = "\"'}]");

    /** Compatibility overload: parse attributes whose values are wrapped in one
    * quote character (the pre-d93c1a97 DUI call style).
    */
    static void ParseAttributeList(const std::string& strList,
                                   std::string::value_type seperateChar,
                                   std::vector<std::pair<std::string, std::string>>& attributeList);
    /** Parse a string (format such as "500," or "50%,", the comma is optional and may also be another character) to get an integer value or percentage
     * @param [in] strValue Address of the string to parse; may be nullptr (returns (0, 0.0f) in that case)
     * @param [out] pEndPtr After parsing, end address in the string, used to continue parsing the remaining content; may be nullptr (the address is not output in that case)
     * @return Returns (integer value, percentage value): when configured as an integer value, the percentage value is 0.0f;
     *         when configured as a percentage, the integer value is 0 and the percentage value is in % units (for example 50.0f means 50%); returns (0, 0.0f) on parse failure
     */
    static std::tuple<int32_t, float> ParseString(const wchar_t* strValue, wchar_t** pEndPtr);
    static std::tuple<int32_t, float> ParseString(const char* strValue, char** pEndPtr);

    /** Get the window size from the configuration, supporting formats such as "1200,800", "50%,50%", "1200,50%" (percentages refer to the screen work area)
     * @param [in] pWindow Associated window; may be nullptr (calculated using the primary monitor's work area without DPI scaling in that case)
     * @param [in] strValue Window size string to parse
     * @param [out] size Parsed window size value (pixels); the result will not exceed the screen work area width and height
     * @param [out] pScaledCX Returns whether the window width size.cx value was DPI-scaled; may be nullptr
     * @param [out] pScaledCY Returns whether the window height size.cy value was DPI-scaled; may be nullptr
     * @param [out] pPercentCX Returns whether the window width size.cx value was configured as a screen percentage; may be nullptr
     * @param [out] pPercentCY Returns whether the window height size.cy value was configured as a screen percentage; may be nullptr
     */
    static void ParseWindowSize(const Window* pWindow, const std::string::value_type* strValue,
                                UiSize& size,
                                bool* pScaledCX, bool* pScaledCY,
                                bool* pPercentCX, bool* pPercentCY);

    /** Validate the window size to avoid exceeding the screen area containing the window
     * @param [in] pWindow Associated window; may be nullptr (calculated using the primary monitor's work area in that case)
     * @param [in,out] nWindowWidth Window width; corrected to 95% of the work area width when it exceeds the screen work area width
     * @param [in,out] nWindowHeight Window height; corrected to 95% of the work area height when it exceeds the screen work area height
     * @note No correction is made when monitor information retrieval fails (the work area is empty)
     */
    static void ValidateWindowSize(const Window* pWindow, int32_t& nWindowWidth, int32_t& nWindowHeight);
};

} //namespace ui

#endif // UI_UTILS_ATTRIBUTUTIL_H_
