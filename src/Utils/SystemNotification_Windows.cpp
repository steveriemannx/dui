#include "dui/Utils/SystemNotification.h"

#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)

#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

#include <shellapi.h>
#include <map>
#include <vector>

namespace ui
{

/** Window class name for notification messages
*/
#define DUI_SYSTEM_NOTIFICATION_WINDOW_CLASS "SystemNotificationMessageWindow"

/** Custom message ID for the temporary tray icon
*/
#define WM_SYSTEM_NOTIFICATION_MESSAGE (WM_USER + 1100)

namespace
{
/** Notification message window handle (created when showing a notification for the first time)
*/
HWND g_notificationWnd = nullptr;

/** Notification ID -> temporary tray icon ID
*/
std::map<uint32_t, UINT> g_notificationTrayIds;

/** Next available notification ID
*/
uint32_t g_nextNotificationId = 1;

/** Clean up the temporary tray icon for the specified notification
* @param [in] notificationId Notification ID
* @return Returns true if found and cleaned up; otherwise returns false
*/
bool CleanupNotification(uint32_t notificationId)
{
    auto it = g_notificationTrayIds.find(notificationId);
    if (it == g_notificationTrayIds.end()) {
        return false;
    }
    if (g_notificationWnd != nullptr) {
        ::KillTimer(g_notificationWnd, notificationId);
    }

    NOTIFYICONDATA nid = { 0 };
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = g_notificationWnd;
    nid.uID = it->second;
    ::Shell_NotifyIcon(NIM_DELETE, &nid);
    g_notificationTrayIds.erase(it);
    return true;
}

/** Window procedure for the notification message window
*/
LRESULT CALLBACK NotificationWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_SYSTEM_NOTIFICATION_MESSAGE:
        {
            // Clean up the temporary tray icon when the notification is clicked, times out, or is hidden
            UINT uMouseMsg = LOWORD(lParam);
            if ((uMouseMsg == NIN_BALLOONUSERCLICK) ||
                (uMouseMsg == NIN_BALLOONTIMEOUT) ||
                (uMouseMsg == NIN_BALLOONHIDE)) {
                CleanupNotification(static_cast<uint32_t>(wParam));
            }
        }
        return 0;
    case WM_TIMER:
        // Clean up the temporary tray icon after the display duration is reached
        CleanupNotification(static_cast<uint32_t>(wParam));
        return 0;
    default:
        break;
    }
    return ::DefWindowProc(hWnd, uMsg, wParam, lParam);
}

/** Ensure the notification message window has been created
*/
bool EnsureNotificationWindow()
{
    if (g_notificationWnd != nullptr) {
        return true;
    }
    HINSTANCE hInstance = ::GetModuleHandle(nullptr);
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = NotificationWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = DUI_SYSTEM_NOTIFICATION_WINDOW_CLASS;
    ::RegisterClassEx(&wc);

    g_notificationWnd = ::CreateWindowEx(0, DUI_SYSTEM_NOTIFICATION_WINDOW_CLASS, "",
                                          WS_POPUP, 0, 0, 0, 0, HWND_MESSAGE,
                                          nullptr, hInstance, nullptr);
    return g_notificationWnd != nullptr;
}

} //namespace

bool SystemNotification::IsSupported()
{
    // Windows 7 and later support tray balloon notifications
    return true;
}

bool SystemNotification::RequestPermission()
{
    // The native Windows implementation does not need to request notification permission separately (controlled by system notification settings)
    return true;
}

uint32_t SystemNotification::Show(const std::string& title, const std::string& content,
                                  SystemNotificationPriority priority, uint32_t timeoutMs)
{
    UNUSED_VARIABLE(priority);
    if (title.empty()) {
        return 0;
    }
    if (!EnsureNotificationWindow()) {
        return 0;
    }

    uint32_t notificationId = g_nextNotificationId++;
    if (notificationId == 0) {
        notificationId = g_nextNotificationId++;
    }
    const UINT trayId = static_cast<UINT>(notificationId);
    // Note: use Win32 APIs without the A/W suffix; text is converted to the encoding expected by that API according to the compilation mode
    const StringConvert::DWindowText titleT = StringConvert::ToWindowText(title);
    const StringConvert::DWindowText contentT = StringConvert::ToWindowText(content);

    // 1. Create a temporary tray icon to host the balloon notification
    NOTIFYICONDATA nid = { 0 };
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = g_notificationWnd;
    nid.uID = trayId;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_SYSTEM_NOTIFICATION_MESSAGE;
    //#define IDI_APPLICATION     MAKEINTRESOURCE(32512)
    nid.hIcon = ::LoadIcon(nullptr, MAKEINTRESOURCE(32512));
    StringUtil::StringCopy(nid.szTip, _countof(nid.szTip), titleT.c_str());

    BOOL bRet = ::Shell_NotifyIcon(NIM_ADD, &nid);
    if (!bRet) {
        // Adding may fail after Explorer restarts, etc.; delete first and then retry
        ::Shell_NotifyIcon(NIM_DELETE, &nid);
        bRet = ::Shell_NotifyIcon(NIM_ADD, &nid);
    }
    if (!bRet) {
        return 0;
    }
    g_notificationTrayIds[notificationId] = trayId;

    // 2. Display content via balloon notification
    NOTIFYICONDATA balloon = { 0 };
    balloon.cbSize = sizeof(NOTIFYICONDATA);
    balloon.hWnd = g_notificationWnd;
    balloon.uID = trayId;
    balloon.uFlags = NIF_INFO;
    balloon.uTimeout = timeoutMs;
    balloon.dwInfoFlags = NIIF_INFO;
    StringUtil::StringCopy(balloon.szInfoTitle, _countof(balloon.szInfoTitle), titleT.c_str());
    StringUtil::StringCopy(balloon.szInfo, _countof(balloon.szInfo), contentT.c_str());

    if (::Shell_NotifyIcon(NIM_MODIFY, &balloon) != TRUE) {
        CleanupNotification(notificationId);
        return 0;
    }

    // 3. Automatically clean up the temporary tray icon after the display duration ends
    ::SetTimer(g_notificationWnd, notificationId, (timeoutMs == 0) ? 5000 : timeoutMs, nullptr);
    return notificationId;
}

bool SystemNotification::Remove(uint32_t notificationId)
{
    if (notificationId == 0) {
        return false;
    }
    return CleanupNotification(notificationId);
}

void SystemNotification::RemoveAll()
{
    // Copy the ID list first; CleanupNotification modifies g_notificationTrayIds, avoiding invalidation during iteration
    std::vector<uint32_t> notificationIds;
    notificationIds.reserve(g_notificationTrayIds.size());
    for (const auto& notification : g_notificationTrayIds) {
        notificationIds.push_back(notification.first);
    }
    for (uint32_t notificationId : notificationIds) {
        CleanupNotification(notificationId);
    }
}

} //namespace ui

#else

namespace ui
{
bool SystemNotification::IsSupported() { return false; }
bool SystemNotification::RequestPermission() { return false; }
uint32_t SystemNotification::Show(const std::string&, const std::string&,
                                  SystemNotificationPriority, uint32_t)
{
    return 0;
}
bool SystemNotification::Remove(uint32_t) { return false; }
void SystemNotification::RemoveAll() {}
} //namespace ui

#endif //DUI_BUILD_FOR_WIN && !DUI_BUILD_FOR_SDL
