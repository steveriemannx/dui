#ifndef UI_UTILS_SYSTEM_NOTIFICATION_H_
#define UI_UTILS_SYSTEM_NOTIFICATION_H_

#include "dui/dui_defs.h"

namespace ui
{

/** System notification priority
*/
enum class SystemNotificationPriority
{
    kLow = -1,      //Low priority
    kNormal = 0,    //Normal priority
    kHigh = 1,      //High priority
    kCritical = 2,  //Highest priority (may override the system's "Do Not Disturb" mode)
};

/** Native system notifications
*
* Independent from ToastWnd: ToastWnd is an in-application custom-drawn notification window, while this class uses the operating system's notification channel.
*
* Platform implementation notes:
* 1. Cross-platform builds: implemented via the system notification API; supports Windows 10+, macOS 10.14+,
*    and Linux/FreeBSD (requires the org.freedesktop.Notifications notification daemon).
*    On macOS, the application must run inside a *.app bundle, otherwise display fails.
* 2. Windows native window builds: implemented via Shell_NotifyIcon (tray balloon notification); supports Windows 7 and later.
*    A temporary tray icon is created while the notification is displayed and is automatically cleaned up when the notification times out or is clicked/removed.
* 3. The final appearance and duration of a notification are determined by system policy; this class provides no notification click callback.
* 4. Notification lifecycle: the notification ID returned by Show can be passed to Remove for active removal; SDL builds
*    automatically remove notifications displayed by this process that have not yet been removed when the message loop exits
*    (to avoid leftover notifications causing exit errors);
*    Windows native implementations clean up notifications automatically after timeout.
*
* Note: the Windows native implementation relies on window messages and must be called on the UI thread (a thread with a message loop).
*       (Windows builds that do not use SDL)
*/
class DUI_API SystemNotification
{
public:
    /** Whether the current platform supports system notifications
    * @return Returns true if supported, otherwise false
    */
    static bool IsSupported();

    /** Requests system notification permission (required on some platforms before the first notification; repeated calls have no side effects)
    * @return Returns true if the request was issued successfully; returns false if the platform has no such mechanism or does not support it
    */
    static bool RequestPermission();

    /** Displays a system notification
    * @param [in] title Notification title (must not be empty)
    * @param [in] content Notification content
    * @param [in] priority Notification priority (only effective in the cross-platform notification channel implementation)
    * @param [in] timeoutMs Display duration in milliseconds (only effective in the Windows native notification channel; default 5000)
    * @return Notification ID (greater than 0), or 0 on failure; the ID can be passed to Remove for active removal,
    *         and if not removed actively, SDL builds remove it automatically when the process exits
    */
    static uint32_t Show(const std::string& title, const std::string& content,
                         SystemNotificationPriority priority = SystemNotificationPriority::kNormal,
                         uint32_t timeoutMs = 5000);

    /** Removes a displayed notification
    * @param [in] notificationId Notification ID returned by Show
    * @return Returns true if removal succeeded; returns false if the notification does not exist or the platform does not support removal
    * Note: after a notification is removed, the ID is no longer valid; in SDL builds, notifications not actively removed are removed automatically by the framework when the process exits.
    */
    static bool Remove(uint32_t notificationId);

    /** Removes all system notifications displayed by this process
    * Note: SDL builds call this function automatically before the message loop exits and the SDL environment is destroyed, to prevent leftover notifications;
    *       other builds may also call it proactively when needed. This interface may be called from any thread.
    */
    static void RemoveAll();
};

} //namespace ui

#endif // UI_UTILS_SYSTEM_NOTIFICATION_H_
