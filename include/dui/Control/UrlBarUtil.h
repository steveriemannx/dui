#ifndef UI_CONTROL_URL_BAR_UTIL_H_
#define UI_CONTROL_URL_BAR_UTIL_H_

#include "dui/dui_defs.h"

namespace ui
{
/** Gets the URL scheme in the text (without the colon, always lowercase)
*   The scheme must start with a letter, be at least 2 characters long, and the following characters must be letters, digits, '+', '-' or '.';
*   therefore Windows drive letters (such as "C:") are not recognized as a scheme.
* @param [in] text Text to parse
* @return Returns the scheme name; returns an empty string if there is no scheme
*/
DUI_API std::string UrlGetScheme(const std::string& text);

/** Determines whether the text contains a URL scheme prefix (such as http://, https://, file://, about:)
*/
DUI_API bool UrlHasScheme(const std::string& text);

/** Gets the URL host name (without scheme, user info, port or path, always lowercase)
* @param [in] text Text to parse
* @return Returns the host name; returns an empty string if it cannot be parsed
*/
DUI_API std::string UrlGetHost(const std::string& text);

/** Determines whether the input text looks like a URL (used to decide whether to auto-complete "https://")
*   Rule: contains no whitespace, and the host part contains '.', is "localhost", is an IPv4/IPv6 address, or has a port.
*/
DUI_API bool UrlIsLikelyUrl(const std::string& text);

/** Converts a local file path to a file:// URL
*   Backslashes in the path are converted to slashes; drive-letter paths become "file:///C:/...",
*   and UNC paths become "file://server/share/...".
*/
DUI_API std::string UrlMakeFileUrl(const std::string& filePath);

/** Percent-encodes the text as UTF-8 (preserving A-Z, a-z, 0-9, '-', '_', '.', '~')
*/
DUI_API std::string UrlPercentEncode(const std::string& text);

/** Normalizes user-entered URL input
*   Processing order:
*   1. Trim leading and trailing whitespace; return an empty string for empty text;
*   2. If it already has an explicit scheme (contains "://", or a known scheme such as about:, mailto:, data:), return it unchanged;
*      "host:port" forms such as "localhost:8080" are not treated as a scheme and continue as a URL;
*   3. If it starts with "//", prepend "https://";
*   4. Convert local absolute paths to file:// URLs;
*   5. If it looks like a URL, prepend "https://";
*   6. If a search template containing "%s" is configured, percent-encode the input and substitute it into the template;
*   7. Otherwise (including whitespace), return it unchanged, or prepend "https://" if appropriate.
* @param [in] input User-entered text
* @param [in] searchUrlTemplate Search URL template; must contain the "%s" placeholder and may be empty
* @return Returns the normalized URL or search URL
*/
DUI_API std::string UrlNormalizeInput(const std::string& input, const std::string& searchUrlTemplate);

}//namespace ui

#endif //UI_CONTROL_URL_BAR_UTIL_H_
