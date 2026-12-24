#include "dui/Core/ToolTip.h"
#include "dui/Core/WindowBase.h"
#include "dui/Utils/StringConvert.h"

#if defined (DUI_BUILD_FOR_WIN)

#include <CommCtrl.h>

namespace ui
{

// Maximum length of the ToolTip
#define TOOLTIP_MAX_LEN 511

class ToolTip::TImpl
{
public:
    TImpl();
    ~TImpl();

public:
    /** Set the mouse tracking state
    * @param [in] pParentWnd Parent window
    * @param [in] bTracking Whether to track the mouse state
    */
    void SetMouseTracking(const WindowBase* pParentWnd, bool bTracking);

    /**@brief Display ToolTip information
    * @param [in] pParentWnd Parent window
    * @param [in] rect ToolTip display area
    * @param [in] maxWidth Maximum ToolTip display width
    * @param [in] trackPos Tracked position
    * @param [in] text ToolTip display content
    */
    void ShowToolTip(const WindowBase* pParentWnd,
                     const UiRect& rect, 
                     uint32_t maxWidth,
                     const UiPoint& trackPos,
                     const std::string& text);

    /**@brief Hide ToolTip information
    */
    void HideToolTip();

    /**@brief Clear the mouse tracking state
    */
    void ClearMouseTracking();

public:
    // Mouse tracking state
    bool m_bMouseTracking;

    // ToolTip information
    TOOLINFOW m_ToolTip;

    // ToolTip window
    HWND m_hwndTooltip;

    // Main window
    HWND m_hParentWnd;
};

ToolTip::TImpl::TImpl():
    m_bMouseTracking(false),
    m_hwndTooltip(nullptr),
    m_hParentWnd(nullptr)
{
    ::ZeroMemory(&m_ToolTip, sizeof(TOOLINFO));
    m_ToolTip.cbSize = sizeof(TOOLINFO);
}

ToolTip::TImpl::~TImpl()
{
    if (m_hwndTooltip != nullptr) {
        ::DestroyWindow(m_hwndTooltip);
        m_hwndTooltip = nullptr;
    }
}

void ToolTip::TImpl::SetMouseTracking(const WindowBase* pParentWnd, bool bTracking)
{
    if (pParentWnd == nullptr) {
        return;
    }
    //Tracking is armed on every mouse move, not only the first one after the last
    //WM_MOUSELEAVE: the OS registration is one-shot, while m_bMouseTracking only mirrors
    //what the last caller asked for. Skipping the re-arm while that flag was still set
    //meant the window stopped getting WM_MOUSELEAVE at all, so a hovered control kept
    //its highlight after the pointer had left the window.
    if (bTracking) {
        TRACKMOUSEEVENT tme = { 0 };
        tme.cbSize = sizeof(TRACKMOUSEEVENT);
        tme.dwFlags = TME_HOVER | TME_LEAVE;
        tme.hwndTrack = pParentWnd->NativeWnd()->GetHWND();
        tme.dwHoverTime = (m_hwndTooltip == nullptr) ? 400UL : (DWORD) ::SendMessage(m_hwndTooltip, TTM_GETDELAYTIME, TTDT_INITIAL, 0L);
        _TrackMouseEvent(&tme);
    }
    m_hParentWnd = pParentWnd->NativeWnd()->GetHWND();
    m_bMouseTracking = bTracking;
}

void ToolTip::TImpl::ShowToolTip(const WindowBase* pParentWnd,
                                 const UiRect& rect, 
                                 uint32_t maxWidth,
                                 const UiPoint& trackPos,
                                 const std::string& text)
{
    if (pParentWnd == nullptr) {
        return;
    }
    if (text.empty()) {
        return;
    }
    // If the length is exceeded, truncate it
    std::wstring newText;
    // text is in UTF8 encoding
    newText = StringConvert::UTF8ToWString(text);
    if (newText.size() > TOOLTIP_MAX_LEN) {
        newText.resize(TOOLTIP_MAX_LEN);
#ifndef DUI_UNICODE
        //非Unicode编译时文本为本地Ansi编码：截断可能落在多字节字符中间，
        //逐字节回退，直到剩余内容是当前代码页下的合法字符串。
        //注意：不能只判断最后一个字节是否为前导字节，因为DBCS的尾字节范围与前导字节范围重叠
        //（如GBK的尾字节0x40~0xFE），那样会把末尾完整的字符也逐个删掉
        while (!newText.empty() &&
               (::MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, newText.c_str(), (int)newText.size(), nullptr, 0) == 0)) {
            newText.pop_back();
        }
#endif
    }

    HWND hParentWnd = pParentWnd->NativeWnd()->GetHWND();
    bool bVisible = (m_hwndTooltip != nullptr) && (::IsWindowVisible(m_hwndTooltip) != FALSE);
    bool bTextChanged = true;
    if (bVisible) {
        TOOLINFO toolTip = { 0 };
        toolTip.cbSize = sizeof(TOOLINFO);
        toolTip.hwnd = hParentWnd;
        toolTip.uId = (UINT_PTR)hParentWnd;
        StringConvert::DWindowText oldText;
        oldText.resize(TOOLTIP_MAX_LEN + 1);
        toolTip.lpszText = const_cast<LPWSTR>((LPCWSTR)oldText.c_str());
        ::SendMessage(m_hwndTooltip, TTM_GETTOOLINFOW, 0, (LPARAM)&toolTip);
        oldText = std::wstring(oldText.c_str());
        if (newText == oldText) {
            // The text content is unchanged; do not set it again
            return;
        }
    }

    // The module handle where the resource resides
    HMODULE hModule = pParentWnd->NativeWnd()->GetResModuleHandle();

    ::ZeroMemory(&m_ToolTip, sizeof(TOOLINFO));
    m_ToolTip.cbSize = sizeof(TOOLINFO);
    m_ToolTip.uFlags = TTF_IDISHWND;
    m_ToolTip.hwnd = hParentWnd;
    m_ToolTip.uId = (UINT_PTR)hParentWnd;
    m_ToolTip.hinst = hModule;
    //文本内容由成员变量保存，避免m_ToolTip.lpszText指向局部变量的内存
    m_toolTipText = newText;
    m_ToolTip.lpszText = const_cast<LPTSTR>(m_toolTipText.c_str());
    m_ToolTip.rect.left = rect.left;
    m_ToolTip.rect.top = rect.top;
    m_ToolTip.rect.right = rect.right;
    m_ToolTip.rect.bottom = rect.bottom;
    if (m_hwndTooltip == nullptr) {
        m_hwndTooltip = ::CreateWindowEx(0, TOOLTIPS_CLASS, nullptr,
                                          WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, CW_USEDEFAULT,
                                          CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, 
                                          hParentWnd, nullptr, hModule, nullptr);
        ::SendMessage(m_hwndTooltip, TTM_ADDTOOL, 0, (LPARAM)&m_ToolTip);
        ::SetWindowPos(m_hwndTooltip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        bVisible = false;
    }
    if (!bVisible) {
        ::SendMessage(m_hwndTooltip, TTM_SETMAXTIPWIDTH, 0, maxWidth);
        ::SendMessage(m_hwndTooltip, TTM_SETTOOLINFO, 0, (LPARAM)&m_ToolTip);
        ::SendMessage(m_hwndTooltip, TTM_TRACKACTIVATE, TRUE, (LPARAM)&m_ToolTip);
    }
    //TTM_TRACKPOSITION expects screen coordinates, while trackPos is in the parent
    //window's client coordinates (same contract as the macOS implementation, which
    //converts it the same way): without the conversion the tooltip lands as many
    //pixels away from the pointer as the window's origin.
    UiPoint ptTrack = trackPos;
    if (pParentWnd->NativeWnd() != nullptr) {
        pParentWnd->NativeWnd()->ClientToScreen(ptTrack);
    }
    ::SendMessage(m_hwndTooltip, TTM_TRACKPOSITION, 0, (LPARAM)(DWORD)MAKELONG(ptTrack.x, ptTrack.y));
    m_hParentWnd = hParentWnd;
}

void ToolTip::TImpl::HideToolTip()
{
    if (m_hwndTooltip != nullptr) {
        ::SendMessage(m_hwndTooltip, TTM_TRACKACTIVATE, FALSE, (LPARAM)&m_ToolTip);
    }
}

void ToolTip::TImpl::ClearMouseTracking()
{
    if (m_bMouseTracking) {
        ::SendMessage(m_hParentWnd, WM_MOUSEMOVE, 0, (LPARAM)-1);
    }
    m_bMouseTracking = false;
}

ToolTip::ToolTip()
{
    m_impl = new TImpl;
}

ToolTip::~ToolTip()
{
    if (m_impl != nullptr) {
        delete m_impl;
        m_impl = nullptr;
    }
}

void ToolTip::SetMouseTracking(WindowBase* pParentWnd, bool bTracking)
{
    m_impl->SetMouseTracking(pParentWnd, bTracking);
}

void ToolTip::ShowToolTip(WindowBase* pParentWnd,
                          const UiRect& rect, 
                          uint32_t maxWidth,
                          const UiPoint& trackPos,
                          const std::string& text)
{
    m_impl->ShowToolTip(pParentWnd, rect, maxWidth, trackPos, text);
}

void ToolTip::HideToolTip()
{
    m_impl->HideToolTip();
}

void ToolTip::ClearMouseTracking()
{
    m_impl->ClearMouseTracking();
}

void ToolTip::DestroyToolTip()
{
    if (m_impl->m_hwndTooltip != nullptr) {
        ::SendMessage(m_impl->m_hwndTooltip, TTM_TRACKACTIVATE, FALSE, (LPARAM)&m_impl->m_ToolTip);
        ::DestroyWindow(m_impl->m_hwndTooltip);
        m_impl->m_hwndTooltip = nullptr;
    }
    m_impl->m_ToolTip.lpszText = nullptr;
    m_impl->m_toolTipText.clear();
}

} // namespace ui

#endif //DUI_BUILD_FOR_WIN
