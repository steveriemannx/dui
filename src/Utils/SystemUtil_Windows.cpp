#include "dui/Utils/SystemUtil.h"

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)

#include "dui/Utils/StringConvert.h"
#include "dui/Utils/ApiWrapper_Windows.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"

#include <shellapi.h>

namespace ui
{

bool SystemUtil::OpenUrl(const std::string& url)
{
    if (url.empty()) {
        return false;
    }
    return ::ShellExecuteW(nullptr, L"open", StringConvert::TToWString(url).c_str(), nullptr, nullptr, SW_SHOWDEFAULT) > (HINSTANCE)32;
}

bool SystemUtil::ShowMessageBox(const Window* pWindow, const std::string& content, const std::string& title)
{
    HWND hWnd = (pWindow != nullptr) ? pWindow->NativeWnd()->GetHWND() : nullptr;
    ::MessageBox(hWnd, StringConvert::ToWindowText(content).c_str(), StringConvert::ToWindowText(title).c_str(), MB_OK);
    return true;
}

bool SystemUtil::IsSystemThemeDarkMode()
{
    return ui::IsSystemThemeDarkMode();
}

} //namespace ui

#endif //DUI_BUILD_FOR_WIN
