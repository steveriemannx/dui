#ifndef UI_CONTROL_RICHEDIT_DEFS_H_
#define UI_CONTROL_RICHEDIT_DEFS_H_

/** Common definitions for the RichEdit and RichEdit2 classes
*/
#include "dui/Box/ScrollBox.h"
#include "dui/Image/Image.h"

namespace ui
{
/** Character index range
*/
struct TextCharRange
{
    int32_t cpMin = -1; // Starting character index
    int32_t cpMax = -1; // Ending character index
};

/** Character search parameters
*/
struct FindTextParam
{
    bool bMatchCase = true;      // Whether the search is case-sensitive
    bool bMatchWholeWord = true; // Whether the search matches whole words
    bool bFindDown = true;       // Whether to search forward; true means forward search, false means reverse search
    TextCharRange chrg;          // Search range of characters
    std::string findText;            // Text to find
};

} // namespace ui

#endif // UI_CONTROL_RICHEDIT_DEFS_H_
