#ifndef UI_CONTROL_ADDRESS_BAR_PATH_UTIL_H_
#define UI_CONTROL_ADDRESS_BAR_PATH_UTIL_H_

#include "dui/dui_defs.h"
#include <vector>

namespace ui
{
/** Address bar path segment information
*/
struct DUI_API AddressBarPathSegment
{
    std::string m_displayName;  // Display name
    std::string m_fullPath;     // Full local path
    bool m_bRoot;           // Whether it is a root node (drive root, UNC root, Unix root)
    bool m_bDrive;          // Whether it is a Windows drive root
    bool m_bComputer;       // Whether it is "This PC" (placeholder display when the path is empty)
};

/** Expands a user home directory path starting with "~"
*/
DUI_API std::string ExpandAddressBarUserPath(const std::string& path);

/** Normalizes a path history entry: trims leading/trailing whitespace, expands "~", and removes redundant trailing path separators
*   (preserves the Windows drive root "C:\" and the Unix root "/")
*/
DUI_API std::string NormalizeAddressBarHistoryPath(const std::string& path);

/** Builds the address bar path segment list from a path
*   Supports UNC paths (\\\\server\\share), extended-length paths (\\\\?\\), user home directory paths starting with "~", and relative paths
* @param [in] addressPath The path to parse
* @param [in] emptyDisplayText Placeholder display text when the path is empty (such as "This PC"); if empty, no placeholder segment is generated
* @param [out] segments The parsed path segment list
*/
DUI_API void BuildAddressBarPathSegments(const std::string& addressPath,
                                            const std::string& emptyDisplayText,
                                            std::vector<AddressBarPathSegment>& segments);

}//namespace ui

#endif //UI_CONTROL_ADDRESS_BAR_PATH_UTIL_H_
