#include "dui/WebView2/WebView2Manager.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

#include "dui/WebView2/WebView2Control.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/FilePathUtil.h"
#include <memory>
#include <objbase.h>

namespace ui {

// Callback function for creating the WebView control
static std::unique_ptr<Control> DuilibCreateWebView2Control(const std::string& className)
{
    if (className == "WebView2Control") {
        return std::make_unique<WebView2Control>(nullptr);
    }
    return nullptr;
}

WebView2Manager::WebView2Manager():
    m_bScriptEnabled(true),
    m_bWebMessageEnabled(true),
    m_bAreDefaultScriptDialogsEnabled(true),
    m_bAreDefaultContextMenusEnabled(true),
    m_bZoomControlEnabled(true),
    m_bAreDevToolsEnabled(true),
    m_bEnableF12(true),
    m_bEnableF11(true)
{
}

WebView2Manager::~WebView2Manager()
{
}

WebView2Manager& WebView2Manager::GetInstance()
{
    static WebView2Manager self;
    return self;
}

bool WebView2Manager::Initialize(const std::string& userDataFolder,
                                 const std::string& language,
                                 const std::string& userAgent,
                                 const std::string& additionalBrowserArguments,
                                 const std::string& browserExecutableFolder)
{
    m_userDataFolder = userDataFolder;
    m_language = language;
    m_userAgent = userAgent;
    m_additionalBrowserArguments = additionalBrowserArguments;
    m_browserExecutableFolder = browserExecutableFolder;

    // Add the callback function for creating the window's WebView2 control
    GlobalManager::Instance().AddOwnedCreateControlCallback(DuilibCreateWebView2Control);
    return true;
}

void WebView2Manager::UnInitialize()
{
}

std::string WebView2Manager::GetDefaultUserDataFolder(const std::string& appName) const
{
    std::string defaultCachePath = "webview2_cache";
    defaultCachePath += ui::FilePath::GetPathSeparatorStr();
    defaultCachePath += appName;
    defaultCachePath += ui::FilePath::GetPathSeparatorStr();

    FilePath runPath = FilePathUtil::GetCurrentModuleDirectory();
    runPath /= FilePath(defaultCachePath);
    runPath.FormatPathAsDirectory();
    return runPath.ToString();
}

void WebView2Manager::SetBrowserExecutableFolder(const std::string& browserExecutableFolder)
{
    m_browserExecutableFolder = browserExecutableFolder;
}

const std::string& WebView2Manager::GetBrowserExecutableFolder() const
{
    return m_browserExecutableFolder;
}

void WebView2Manager::SetUserDataFolder(const std::string& userDataFolder)
{
    m_userDataFolder = userDataFolder;
}

const std::string& WebView2Manager::GetUserDataFolder() const
{
    return m_userDataFolder;
}

void WebView2Manager::SetLanguage(const std::string& language)
{
    m_language = language;
}

std::string WebView2Manager::GetLanguage() const
{
    // The WebView2 control does not support pages in mixed languages within one process; if the page language does not match, the page cannot load
    static std::string language = m_language; // Must be a static variable here; otherwise newly opened tab pages cannot display after switching language
    if (language.empty()) {
        // Get the current default language, such as "zh-CN", "en-US", etc.
        language = GlobalManager::GetTextById(DUI_LANGUAGE_NAME);
        if (!language.empty()) {
            StringUtil::ReplaceAll("_", "-", language);
        }
    }
    return language;
}

void WebView2Manager::SetUserAgent(const std::string& userAgent)
{
    m_userAgent = userAgent;
}

const std::string& WebView2Manager::GetUserAgent() const
{
    return m_userAgent;
}

void WebView2Manager::SetAdditionalBrowserArguments(const std::string& additionalBrowserArguments)
{
    m_additionalBrowserArguments = additionalBrowserArguments;
}

const std::string& WebView2Manager::GetAdditionalBrowserArguments() const
{
    return m_additionalBrowserArguments;
}

void WebView2Manager::SetScriptEnabled(bool bScriptEnabled)
{
    m_bScriptEnabled = bScriptEnabled;
}

bool WebView2Manager::IsScriptEnabled() const
{
    return m_bScriptEnabled;
}

void WebView2Manager::SetWebMessageEnabled(bool bWebMessageEnabled)
{
    m_bWebMessageEnabled = bWebMessageEnabled;
}

bool WebView2Manager::IsWebMessageEnabled() const
{
    return m_bWebMessageEnabled;
}

void WebView2Manager::SetAreDefaultScriptDialogsEnabled(bool bAreDefaultScriptDialogsEnabled)
{
    m_bAreDefaultScriptDialogsEnabled = bAreDefaultScriptDialogsEnabled;
}

bool WebView2Manager::AreDefaultScriptDialogsEnabled() const
{
    return m_bAreDefaultScriptDialogsEnabled;
}

void WebView2Manager::SetAreDefaultContextMenusEnabled(bool bAreDefaultContextMenusEnabled)
{
    m_bAreDefaultContextMenusEnabled = bAreDefaultContextMenusEnabled;
}

bool WebView2Manager::AreDefaultContextMenusEnabled() const
{
    return m_bAreDefaultContextMenusEnabled;
}

void WebView2Manager::SetZoomControlEnabled(bool bZoomControlEnabled)
{
    m_bZoomControlEnabled = bZoomControlEnabled;
}

bool WebView2Manager::IsZoomControlEnabled() const
{
    return m_bZoomControlEnabled;
}

void WebView2Manager::SetAreDevToolsEnabled(bool bAreDevToolsEnabled)
{
    m_bAreDevToolsEnabled = bAreDevToolsEnabled;
}

bool WebView2Manager::AreDevToolsEnabled() const
{
    return m_bAreDevToolsEnabled;
}

void WebView2Manager::SetEnableF12(bool bEnableF12)
{
    m_bEnableF12 = bEnableF12;
}

bool WebView2Manager::IsEnableF12() const
{
    return m_bEnableF12;
}

void WebView2Manager::SetEnableF11(bool bEnableF11)
{
    m_bEnableF11 = bEnableF11;
}

bool WebView2Manager::IsEnableF11() const
{
    return m_bEnableF11;
}

} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2
