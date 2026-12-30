#include "dui/Utils/Clipboard.h"
#include "dui/Utils/StringConvert.h"

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)

namespace ui
{
bool Clipboard::GetClipboardText(std::wstring& text)
{
    text.clear();
    BOOL ret = ::OpenClipboard(nullptr);
    if (ret) {
        if (::IsClipboardFormatAvailable(CF_UNICODETEXT)) {
            HANDLE h = ::GetClipboardData(CF_UNICODETEXT);
            // Note: GetClipboardData returns NULL on failure, not INVALID_HANDLE_VALUE
            if (h != nullptr) {
                wchar_t* buf = (wchar_t*)::GlobalLock(h);
                if (buf != nullptr) {
                    // Assign directly as a C string (truncates at the first '\0'); no need to construct from GlobalSize and copy again
                    text = buf;
                    ::GlobalUnlock(h);
                }
            }
        }
        else if (::IsClipboardFormatAvailable(CF_TEXT)) {
            HANDLE h = ::GetClipboardData(CF_TEXT);
            // Note: GetClipboardData returns NULL on failure, not INVALID_HANDLE_VALUE
            if (h != nullptr) {
                char* buf = (char*)::GlobalLock(h);
                if (buf != nullptr) {
                    // Convert directly as a C string (truncates at the first '\0'), avoiding trailing padding zeros being converted into the result string
                    text = StringConvert::MBCSToUnicode2(buf, ::strlen(buf));
                    ::GlobalUnlock(h);
                }
            }
        }
        ::CloseClipboard();
    }
    return ret != FALSE;
}

bool Clipboard::GetClipboardText(std::string& text)
{
    std::wstring textW;
    bool bRet = GetClipboardText(textW);
    text = StringConvert::WStringToUTF8(textW);
    return bRet;
}

bool Clipboard::SetClipboardText(const std::wstring& text)
{
    if (!::OpenClipboard(nullptr)) {
        return false;
    }

    if (!::EmptyClipboard()) {
        ::CloseClipboard();
        return false;
    }

    size_t len = text.size();
    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, (len + 1) * sizeof(wchar_t));
    if (hMem == nullptr) {
        ::CloseClipboard();
        return false;
    }

    wchar_t* lpStr = (wchar_t*)::GlobalLock(hMem);
    if (lpStr == nullptr) {
        // Memory cannot be accessed when GlobalLock fails; free it and return failure
        ::GlobalFree(hMem);
        ::CloseClipboard();
        return false;
    }
    ::memcpy(lpStr, text.c_str(), len * sizeof(wchar_t));
    lpStr[len] = wchar_t(0);
    ::GlobalUnlock(hMem);
    if (::SetClipboardData(CF_UNICODETEXT, hMem) == nullptr) {
        // When setting clipboard data fails, memory ownership has not transferred, so the memory must be freed
        ::GlobalFree(hMem);
        ::CloseClipboard();
        return false;
    }
    ::CloseClipboard();
    return true;
}

bool Clipboard::SetClipboardText(const std::string& text)
{
    return SetClipboardText(StringConvert::UTF8ToWString(text));
}

} //namespace ui

#endif //DUI_BUILD_FOR_WIN
