#ifndef UI_WEBVIEW2_WEBVIEW2_MANAGER_H_
#define UI_WEBVIEW2_WEBVIEW2_MANAGER_H_

#include "dui/Core/UiTypes.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

namespace ui {

/** Shared configuration management for the WebView2 control
 */
class DUI_API WebView2Manager
{
public:
    WebView2Manager();
    ~WebView2Manager();
    WebView2Manager(const WebView2Manager&) = delete;
    WebView2Manager& operator=(const WebView2Manager&) = delete;

public:
    /** Singleton object
    */
    static WebView2Manager& GetInstance();

    /** Initialize
    * @param [in] userDataFolder Web cache directory
    * @param [in] language Language: such as "zh-CN", "en-US", etc.
    * @param [in] userAgent UserAgent string
    * @param [in] additionalBrowserArguments Additional browser arguments
    * @param [in] browserExecutableFolder Directory containing the WebView2 module
    */
    bool Initialize(const std::string& userDataFolder = "",
                    const std::string& language = "",
                    const std::string& userAgent = "",
                    const std::string& additionalBrowserArguments = "",
                    const std::string& browserExecutableFolder = "");

    /** Clean up
    */
    void UnInitialize();

    /** Get the default web cache directory
    * @param [in] appName Application name
    */
    std::string GetDefaultUserDataFolder(const std::string& appName) const;

public:
    /** Directory containing the WebView2 module
    */
    void SetBrowserExecutableFolder(const std::string& browserExecutableFolder);
    const std::string& GetBrowserExecutableFolder() const;

    /** Web cache directory
    */
    void SetUserDataFolder(const std::string& userDataFolder);
    const std::string& GetUserDataFolder() const;

    /** Language
    */
    void SetLanguage(const std::string& language);
    std::string GetLanguage() const;

    /** UserAgent
    */
    void SetUserAgent(const std::string& userAgent);
    const std::string& GetUserAgent() const;

    /** Additional arguments
    */
    void SetAdditionalBrowserArguments(const std::string& additionalBrowserArguments);
    const std::string& GetAdditionalBrowserArguments() const;

    /** Whether JavaScript is enabled
    */
    void SetScriptEnabled(bool bScriptEnabled);
    bool IsScriptEnabled() const;

    /** Whether Web messages are enabled
    */
    void SetWebMessageEnabled(bool bWebMessageEnabled);
    bool IsWebMessageEnabled() const;

    /** Whether default script dialogs are enabled
    */
    void SetAreDefaultScriptDialogsEnabled(bool bAreDefaultScriptDialogsEnabled);
    bool AreDefaultScriptDialogsEnabled() const;

    /** Whether the default context menu is allowed
    */
    void SetAreDefaultContextMenusEnabled(bool bAreDefaultContextMenusEnabled);
    bool AreDefaultContextMenusEnabled() const;

    /** Whether zoom control is enabled
    */
    void SetZoomControlEnabled(bool bZoomControlEnabled);
    bool IsZoomControlEnabled() const;

    /** Whether developer tools are enabled
    */
    void SetAreDevToolsEnabled(bool bAreDevToolsEnabled);
    bool AreDevToolsEnabled() const;

public:
    /** Set whether the F12 shortcut (developer tools) is allowed
    */
    void SetEnableF12(bool bEnableF12);

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool IsEnableF12() const;

    /** Set whether the F11 shortcut (fullscreen/exit fullscreen) is allowed
    */
    void SetEnableF11(bool bEnableF11);

    /** Whether the F11 shortcut (page fullscreen/exit page fullscreen) is allowed
    */
    bool IsEnableF11() const;

private:
    /** Directory containing the WebView2 module
    */
    std::string m_browserExecutableFolder;

    /** Web cache directory
    */
    std::string m_userDataFolder;

    /** Language
    */
    std::string m_language;

    /** UserAgent
    */
    std::string m_userAgent;

    /** Additional arguments
    */
    std::string m_additionalBrowserArguments;

    /** Whether JavaScript is enabled
    */
    bool m_bScriptEnabled;

    /** Whether Web messages are enabled
    */
    bool m_bWebMessageEnabled;
    
    /** Whether default script dialogs are enabled
    */
    bool m_bAreDefaultScriptDialogsEnabled;

    /** Whether the default context menu is allowed
    */
    bool m_bAreDefaultContextMenusEnabled;

    /** Whether zoom control is disabled
    */
    bool m_bZoomControlEnabled;

    /** Whether developer tools are enabled
    */
    bool m_bAreDevToolsEnabled;

    /** Whether the F12 shortcut (developer tools) is allowed
    */
    bool m_bEnableF12;

    /** Whether the F11 shortcut (page fullscreen / exit page fullscreen) is allowed
    */
    bool m_bEnableF11;
};

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2

#endif //UI_WEBVIEW2_WEBVIEW2_MANAGER_H_
