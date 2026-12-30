#ifndef UI_UTILS_SYSTEM_UTIL_H_
#define UI_UTILS_SYSTEM_UTIL_H_

#include "dui/Core/UiTypes.h"

namespace ui
{
class Window;

/** System-related helper operations (open URL, show message box)
*/
class DUI_API SystemUtil
{
public:
    /** Open a URL (using the system's default method)
    * @param [in] url URL to open; returns false immediately if empty
    * @return Returns true if opened successfully, otherwise false
    */
    static bool OpenUrl(const std::string& url);

    /** Show a simple MessageBox
    * @param [in] pWindow Parent window; may be nullptr (uses the system default parent window)
    * @param [in] content Content to display
    * @param [in] title Title
    * @return Returns true if shown successfully, otherwise false (the Windows implementation always returns true)
    * Note: On the SDL Linux/FreeBSD platforms this is implemented using dui's modal message box (MessageBoxWnd),
    *      and must be called on the UI thread
    */
    static bool ShowMessageBox(const Window* pWindow, const std::string& content, const std::string& title);

    /** Get whether the current system appearance is dark
    * @return Returns true when the operating system uses a dark appearance, otherwise false.
    *         Platforms without an appearance query return false; use
    *         ThemeManager::GetSystemColorThemePath to resolve the matching theme path.
    */
    static bool IsSystemThemeDarkMode();
};

} //namespace ui

#endif // UI_UTILS_SYSTEM_UTIL_H_
