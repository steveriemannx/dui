#ifndef UI_UTILS_CLIPBOARD_H_
#define UI_UTILS_CLIPBOARD_H_

#include "dui/Core/UiTypes.h"

namespace ui
{
/** Clipboard operations (supports UTF-16 and UTF-8 text formats)
*   Reads and writes plain text in the system clipboard.
*/
class DUI_API Clipboard
{
public:
    /** Gets the clipboard string (UTF-16)
    * @param [out] text Returns the text read; cleared on failure
    * @return Returns true on success; returns false when the clipboard cannot be opened or contains no text
    */
    static bool GetClipboardText(std::wstring& text);

    /** Gets the clipboard string (UTF-8)
    * @param [out] text Returns the text read; cleared on failure
    * @return Returns true on success; returns false when the clipboard cannot be opened or contains no text
    */
    static bool GetClipboardText(std::string& text);

    /** Sets the clipboard data (UTF-16)
    * @param [in] text The text to write
    * @return Returns true on success; returns false when the clipboard cannot be opened or writing fails
    */
    static bool SetClipboardText(const std::wstring& text);

    /** Sets the clipboard data (UTF-8)
    * @param [in] text The text to write (UTF-8 encoded)
    * @return Returns true on success; returns false when conversion to UTF-16 fails or writing fails
    */
    static bool SetClipboardText(const std::string& text);
};

} //namespace ui

#endif // UI_UTILS_CLIPBOARD_H_
