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
    kCritical = 2,  //Highest priority
};

/** Native system notifications
*
* Independent from ToastWnd: ToastWnd is an in-application custom-drawn notification window, while this class uses the operating system's notification channel.
*
* Platform implementation notes:
* Native Windows uses Shell_NotifyIcon on the UI thread. The temporary tray
* icon is removed on timeout, click or explicit removal. System policy controls
* presentation. Other backends return false or zero; RemoveAll is a no-op.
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
    * @param [in] priority Reserved for backends supporting priority
    * @param [in] timeoutMs Display duration in milliseconds (only effective in the Windows native notification channel; default 5000)
    * @return Notification ID for Remove, or zero on failure
    */
    static uint32_t Show(const std::string& title, const std::string& content,
                         SystemNotificationPriority priority = SystemNotificationPriority::kNormal,
                         uint32_t timeoutMs = 5000);

    /** Removes a displayed notification
    * @param [in] notificationId Notification ID returned by Show
    * @return Returns true if removal succeeded; returns false if the notification does not exist or the platform does not support removal
    * After removal, the ID is no longer valid.
    */
    static bool Remove(uint32_t notificationId);

    /** Removes all system notifications displayed by this process
    */
    static void RemoveAll();
};

} //namespace ui

#endif // UI_UTILS_SYSTEM_NOTIFICATION_H_
