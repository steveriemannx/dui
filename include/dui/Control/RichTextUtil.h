#ifndef UI_CONTROL_RICHTEXT_UTIL_H_
#define UI_CONTROL_RICHTEXT_UTIL_H_

#include "dui/dui_defs.h"

#include <string>
#include <string_view>
#include <vector>

namespace ui
{
/** Trim policies for RichText text
*/
enum class RichTextTrimPolicy: int8_t
{
    kNone    = 0, //Do nothing
    kAll     = 1, //Remove redundant spaces, but keep word-separating spaces across text nodes
    kKeepOne = 2, //Remove redundant spaces and keep only one space
};

/** Parse result of the RichText text_align attribute
*/
struct RichTextTextAlign
{
    /** Horizontal alignment: -1 means unset, 0 left, 1 center, 2 right
    */
    int8_t m_nHAlign = -1;

    /** Vertical alignment: -1 means unset, 0 top, 1 center, 2 bottom
    */
    int8_t m_nVAlign = -1;

    /** Whether justified (justify)
    */
    bool m_bJustify = false;
};

/** Escape special characters in XML text content (& < >)
*/
DUI_API std::string EscapeRichTextXmlText(const std::string& text);

/** Escape special characters in XML attribute values (& < > ")
*/
DUI_API std::string EscapeRichTextXmlAttribute(const std::string& text);

/** Check whether a comma-separated attribute value contains the specified value (ignoring spaces around each value)
*/
DUI_API bool ContainsRichTextAlignValue(const std::string& text, const std::string::value_type* value);

/** Parse the text_align attribute
* @param [in] text Attribute value; multiple values may be separated by commas, e.g. "left,vcenter", "justify"
*            The horizontal direction supports left/hcenter/center/right, the vertical direction supports top/vcenter/bottom,
*            and justify (justified) is also supported; when multiple appear, priority is left > hcenter > right
*/
DUI_API RichTextTextAlign ParseRichTextTextAlign(const std::string& text);

/** Determine whether a tag name is supported by RichText (case-insensitive)
*/
DUI_API bool IsSupportedRichTextTagName(const std::string& tagName);

/** Check whether all tags appearing in the text are supported by RichText
* @param [in] text Formatted text after replacing curly braces
* @return Returns true if all tags are supported
*/
DUI_API bool IsSupportedRichTextTags(const std::string& text);

/** Determine whether a tag is a block-level tag (block-level tags need their own paragraph)
*/
DUI_API bool IsRichTextBlockTagName(const std::string& tagName);

/** Whether the text contains visible content (not purely whitespace)
*/
DUI_API bool HasRichTextVisibleText(const std::string& text);

/** Parse the align attribute of <p>/<h1>~<h6>
* @return Returns -1 if unset, 0 left, 1 center, 2 right, 3 justified
*/
DUI_API int8_t ParseRichTextHAlignValue(const std::string& alignValue);

/** Normalize a link URL: remove the protocol prefix (http://, https://, www.) and trailing slash, and convert to lowercase
* Note: only used to compare whether the link display text and URL are the same; not used for actual navigation
*/
DUI_API std::string NormalizeRichTextLinkUrl(const std::string& url);

/** Whether the link display text differs substantially from the URL
* When the display text equals the URL (e.g. www.baidu.com displayed as www.baidu.com), showing a URL tooltip is meaningless
* @param [in] linkText Display text of the link (UTF16 encoding)
* @param [in] linkUrl URL of the link
* @return Returns true if they differ and a tooltip should be shown
*/
DUI_API bool IsRichTextLinkUrlDifferentFromText(const std::wstring_view& linkText, const std::string& linkUrl);

/** Process whitespace of a single text fragment according to the trim policy
* @param [in] text Text to process
* @param [in] policy Trim policy
* @return Returns the processed text
*/
DUI_API std::string TrimRichText(const std::string& text, RichTextTrimPolicy policy);

/** Cross-text-node space handling: keep one space between words and remove spaces at the start and end of the whole text
* @param [in,out] textViews Text content of each text fragment (in text order); processing only adjusts the view range
*/
DUI_API void TrimRichTextSlices(std::vector<std::wstring_view>& textViews);

/** Normalize selected text: remove carriage returns and convert line breaks uniformly to "\r\n" (Windows clipboard format)
*/
DUI_API std::wstring NormalizeRichTextSelectedText(const std::wstring_view& text);

}//namespace ui

#endif //UI_CONTROL_RICHTEXT_UTIL_H_
