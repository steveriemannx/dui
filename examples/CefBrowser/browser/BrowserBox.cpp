#include "BrowserBox.h"
#include "browser/BrowserForm.h"
#include "browser/BrowserManager.h"

BrowserBox::BrowserBox(ui::Window* pWindow, std::string browserId):
    ui::VBox(pWindow)
{
    m_pBrowserForm = nullptr;
    m_pCefControl = nullptr;
    m_browserId = browserId;
}

BrowserForm* BrowserBox::GetBrowserForm() const
{
    ASSERT(nullptr != m_pBrowserForm);
    ASSERT(m_pBrowserForm->IsWindow());
    return m_pBrowserForm;
}

ui::CefControl* BrowserBox::GetCefControl()
{
    return m_pCefControl;
}

const std::string& BrowserBox::GetTitle() const
{
    return m_title;
}

void BrowserBox::InitBrowserBox(const std::string& url)
{
    m_pCefControl = static_cast<ui::CefControl*>(FindSubControl("cef_control"));
    ASSERT(m_pCefControl != nullptr);
    if (m_pCefControl == nullptr) {
        return;
    }

    m_pCefControl->AttachAfterCreated(ui::UiBind(&BrowserBox::OnAfterCreated, this, std::placeholders::_1));
    m_pCefControl->AttachBeforeClose(ui::UiBind(&BrowserBox::OnBeforeClose, this, std::placeholders::_1));

    m_pCefControl->AttachBeforeContextMenu(ui::UiBind(&BrowserBox::OnBeforeContextMenu, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    m_pCefControl->AttachContextMenuCommand(ui::UiBind(&BrowserBox::OnContextMenuCommand, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));
    m_pCefControl->AttachContextMenuDismissed(ui::UiBind(&BrowserBox::OnContextMenuDismissed, this, std::placeholders::_1, std::placeholders::_2));

    m_pCefControl->AttachTitleChange(ui::UiBind(&BrowserBox::OnTitleChange, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachUrlChange(ui::UiBind(&BrowserBox::OnUrlChange, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pCefControl->AttachMainUrlChange(ui::UiBind(&BrowserBox::OnMainUrlChange, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachFaviconURLChange(ui::UiBind(&BrowserBox::OnFaviconURLChange, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachFullscreenModeChange(ui::UiBind(&BrowserBox::OnFullscreenModeChange, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachStatusMessage(ui::UiBind(&BrowserBox::OnStatusMessage, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachLoadingProgressChange(ui::UiBind(&BrowserBox::OnLoadingProgressChange, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachMediaAccessChange(ui::UiBind(&BrowserBox::OnMediaAccessChange, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pCefControl->AttachDragEnter(ui::UiBind(&BrowserBox::OnDragEnter, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pCefControl->AttachDraggableRegionsChanged(ui::UiBind(&BrowserBox::OnDraggableRegionsChanged, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pCefControl->AttachBeforePopup(ui::UiBind(&BrowserBox::OnBeforePopup, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6, std::placeholders::_7, std::placeholders::_8, std::placeholders::_9, std::placeholders::_10));
    m_pCefControl->AttachBeforePopupAborted(ui::UiBind(&BrowserBox::OnBeforePopupAborted, this, std::placeholders::_1, std::placeholders::_2));
    m_pCefControl->AttachBeforeBrowse(ui::UiBind(&BrowserBox::OnBeforeBrowse, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));

    m_pCefControl->AttachBeforeResourceLoad(ui::UiBind(&BrowserBox::OnBeforeResourceLoad, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    m_pCefControl->AttachResourceRedirect(ui::UiBind(&BrowserBox::OnResourceRedirect, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));
    m_pCefControl->AttachResourceResponse(ui::UiBind(&BrowserBox::OnResourceResponse, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    m_pCefControl->AttachResourceLoadComplete(ui::UiBind(&BrowserBox::OnResourceLoadComplete, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
    m_pCefControl->AttachProtocolExecution(ui::UiBind(&BrowserBox::OnProtocolExecution, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));

    m_pCefControl->AttachLoadingStateChange(ui::UiBind(&BrowserBox::OnLoadingStateChange, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    m_pCefControl->AttachLoadStart(ui::UiBind(&BrowserBox::OnLoadStart, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pCefControl->AttachLoadEnd(ui::UiBind(&BrowserBox::OnLoadEnd, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pCefControl->AttachLoadError(ui::UiBind(&BrowserBox::OnLoadError, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5));

    m_pCefControl->AttachDevToolAttachedStateChange(ui::UiBind(&BrowserBox::OnDevToolAttachedStateChange, this, std::placeholders::_1));

    m_pCefControl->AttachCanDownload(ui::UiBind(&BrowserBox::OnCanDownload, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pCefControl->AttachBeforeDownload(ui::UiBind(&BrowserBox::OnBeforeDownload, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    m_pCefControl->AttachDownloadUpdated(ui::UiBind(&BrowserBox::OnDownloadUpdated, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pCefControl->AttachFileDialog(ui::UiBind(&BrowserBox::OnFileDialog, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6, std::placeholders::_7, std::placeholders::_8));

    m_pCefControl->AttachDocumentAvailableInMainFrame(ui::UiBind(&BrowserBox::OnDocumentAvailableInMainFrame, this, std::placeholders::_1));
    m_pCefControl->AttachDownloadFavIconFinished(ui::UiBind(&BrowserBox::OnDownloadFavIconFinished, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));

    // Load the default web page
    std::string html_path = url;
    if (html_path.empty()) {
        // The resource root already includes the active theme. Overlay themes (for
        // example PolluxOS) may not carry the CEF demo page themselves; the rest of
        // the resources fall back to themes/default, so do the same here instead of
        // pointing CEF at a file that does not exist.
        auto resolvePage = [](const ui::FilePath& themeRoot) {
            ui::FilePath resourcePath = themeRoot;
            resourcePath.NormalizeDirectoryPath();
            resourcePath += "cef_browser/cef.html";
            return resourcePath;
        };
        ui::FilePath resourcePath =
            resolvePage(ui::GlobalManager::Instance().GetResourcePath());
        if (!resourcePath.IsExistsFile()) {
            const ui::FilePath& defaultTheme = ui::GlobalManager::Instance().GetThemeDefaultPath();
            if (!defaultTheme.IsEmpty()) {
                const ui::FilePath fallback = resolvePage(defaultTheme);
                if (fallback.IsExistsFile()) {
                    resourcePath = fallback;
                }
            }
        }
        html_path = resourcePath.ToString();
        html_path = "file:///" + html_path;
    }
    m_pCefControl->LoadURL(html_path);
}

void BrowserBox::UninitBrowserBox()
{
    BrowserManager::GetInstance()->RemoveBorwserBox(m_browserId, this);
}

void BrowserBox::SetWindow(ui::Window* pWindow)
{
    m_pBrowserForm = dynamic_cast<BrowserForm*>(pWindow);
    ASSERT(nullptr != m_pBrowserForm);

    BaseClass::SetWindow(pWindow);
}

bool BrowserBox::OnSetFocus(const ui::EventArgs& msg)
{
    // When the Box gets focus, transfer the focus to the Cef control
    if (m_pCefControl) {
        m_pCefControl->SetFocus();
    }

    //Do not call the base class method, to avoid overriding the input method management logic (the base class closes the input method)
    if (GetState() == ui::kControlStateNormal) {
        SetState(ui::kControlStateHot);
        Invalidate();
    }
    return true;
}

void BrowserBox::OnAfterCreated(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnBeforeClose(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

// Define custom menu item IDs (to avoid conflicts with default IDs)
static const int MENU_ID_OPEN_LINK_IN_NEW_TAB       = MENU_ID_USER_FIRST + 1;
static const int MENU_ID_OPEN_LINK_IN_NEW_WINDOW    = MENU_ID_USER_FIRST + 2;
static const int MENU_ID_COPY_LINK                  = MENU_ID_USER_FIRST + 3;

void BrowserBox::OnBeforeContextMenu(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefContextMenuParams> params,
                                     CefRefPtr<CefMenuModel> model)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if ((params != nullptr) && (model != nullptr)  && !params->GetLinkUrl().empty()) {
        // Add custom items at the top of the menu
        if (model->GetCount() > 0) {
            model->InsertSeparatorAt(0);
        }
        model->InsertItemAt(0, MENU_ID_COPY_LINK, "Copy Link");
        model->InsertItemAt(0, MENU_ID_OPEN_LINK_IN_NEW_WINDOW, "Open Link in New Window");
        model->InsertItemAt(0, MENU_ID_OPEN_LINK_IN_NEW_TAB, "Open Link in New Tab");
    }
}

bool BrowserBox::OnContextMenuCommand(CefRefPtr<CefBrowser> browser,
                                      CefRefPtr<CefFrame> frame,
                                      CefRefPtr<CefContextMenuParams> params,
                                      int command_id,
                                      cef_event_flags_t event_flags)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (params != nullptr) {
        if (command_id == MENU_ID_OPEN_LINK_IN_NEW_TAB) {
            CefString url = params->GetLinkUrl();
            if (!url.empty() && (m_pBrowserForm != nullptr)) {
                //Open the link in a new tab
                m_pBrowserForm->OpenLinkUrl(url, false);
            }
            return true;
        }
        else if (command_id == MENU_ID_OPEN_LINK_IN_NEW_WINDOW) {
            CefString url = params->GetLinkUrl();
            if (!url.empty() && (m_pBrowserForm != nullptr)) {
                //Open the link in a new window
                m_pBrowserForm->OpenLinkUrl(url, true);
            }
            return true;
        }
        else if (command_id == MENU_ID_COPY_LINK) {
            CefString url = params->GetLinkUrl();
            if (!url.empty()) {
                //Copy the link
                std::wstring urlW = url;
                ui::Clipboard::SetClipboardText(urlW);
            }
            return true;
        }
    }
    return false;
}

void BrowserBox::OnContextMenuDismissed(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

void BrowserBox::OnTitleChange(CefRefPtr<CefBrowser> browser, const std::string& title)
{
    ui::GlobalManager::Instance().AssertUIThread();
    m_title = title;
    m_pBrowserForm->SetTabItemName(ui::StringConvert::UTF8ToT(m_browserId), title);
}

void BrowserBox::OnUrlChange(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::string& url)
{
    ui::GlobalManager::Instance().AssertUIThread();
    m_url = url;
    m_pBrowserForm->SetURL(m_browserId, url);
}

void BrowserBox::OnMainUrlChange(const std::string& oldUrl, const std::string& newUrl)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnFaviconURLChange(CefRefPtr<CefBrowser> browser, const std::vector<CefString>& icon_urls)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnFullscreenModeChange(CefRefPtr<CefBrowser> browser, bool bFullscreen)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnStatusMessage(CefRefPtr<CefBrowser> browser, const std::string& value)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnLoadingProgressChange(CefRefPtr<CefBrowser> browser, double progress)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnMediaAccessChange(CefRefPtr<CefBrowser> browser, bool has_video_access, bool has_audio_access)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool BrowserBox::OnDragEnter(CefRefPtr<CefBrowser> browser, CefRefPtr<CefDragData> dragData, CefDragHandler::DragOperationsMask mask)
{
    return false;
}

void BrowserBox::OnDraggableRegionsChanged(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, const std::vector<CefDraggableRegion>& regions)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool BrowserBox::OnBeforePopup(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               int popup_id,
                               const CefString& target_url,
                               const ui::BeforePopupEventParam& param,
                               CefWindowInfo& windowInfo,
                               CefRefPtr<CefClient>& client,
                               CefBrowserSettings& settings,
                               CefRefPtr<CefDictionaryValue>& extra_info,
                               bool* no_javascript_access)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    if (!param.user_gesture) {
        //Automatic popup, block it directly
        return true;
    }
    ui::Window* pWindow = GetWindow();
#if CEF_VERSION_MAJOR > 109
    if (param.target_disposition == CEF_WOD_NEW_POPUP) {
#else
    if (param.target_disposition == WOD_NEW_POPUP) {
#endif
        //Open a new popup window (this will make browser->IsPopup() return true)
        if (pWindow != nullptr) {
            pWindow->Dpi().ScaleInt(windowInfo.bounds.height);
            pWindow->Dpi().ScaleInt(windowInfo.bounds.width);
        }
        //Do not block it
        return false;
    }
    else if (!target_url.empty()) {
        bool bCreateNewTab = false;
#if CEF_VERSION_MAJOR > 109
        if ((param.target_disposition == CEF_WOD_NEW_FOREGROUND_TAB) || (param.target_disposition == CEF_WOD_NEW_BACKGROUND_TAB)) {
#else
        if ((param.target_disposition == WOD_NEW_FOREGROUND_TAB) || (param.target_disposition == WOD_NEW_BACKGROUND_TAB)) {
#endif
            bCreateNewTab = true;
        }
        
        if (pWindow != nullptr) {
            if (pWindow->IsWindowFullscreen() &&
                (pWindow->GetFullscreenControl() != nullptr) &&
                (dynamic_cast<ui::CefControl*>(pWindow->GetFullscreenControl()) != nullptr)) {
                //In fullscreen mode, do not open a new tab, open directly in the current page
                bCreateNewTab = false;
            }
        }
        if (bCreateNewTab) {
            //Open in a new tab (needs to be done on the UI thread)
            std::string url = ui::StringConvert::WStringToT(target_url);
            ui::GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, this->ToWeakCallback([this, url]() {
                BrowserManager::GetInstance()->CreateBorwserBox(GetBrowserForm(), "", url);
                return true;
                }
            ));
        }
        else if ((browser != nullptr) && (browser->GetMainFrame() != nullptr)) {
            //Navigate to the popup URL
            browser->GetMainFrame()->LoadURL(target_url);
        }
        else {
            ASSERT(0);
        }
    }
    //Block it
    return true;
}

void BrowserBox::OnBeforePopupAborted(CefRefPtr<CefBrowser> browser, int popup_id)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

bool BrowserBox::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                                CefRefPtr<CefFrame> frame,
                                CefRefPtr<CefRequest> request,
                                bool user_gesture,
                                bool is_redirect)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}

cef_return_value_t BrowserBox::OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                                    CefRefPtr<CefFrame> frame,
                                                    CefRefPtr<CefRequest> request,
                                                    CefRefPtr<CefCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_IO));
    // Return RV_CANCEL to abort the navigation
    return RV_CONTINUE;
}

void BrowserBox::OnResourceRedirect(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response,
                                    CefString& new_url)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}

bool BrowserBox::OnResourceResponse(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    CefRefPtr<CefRequest> request,
                                    CefRefPtr<CefResponse> response)
{
    ASSERT(CefCurrentlyOn(TID_IO));
    return false;
}

void BrowserBox::OnResourceLoadComplete(CefRefPtr<CefBrowser> browser,
                                        CefRefPtr<CefFrame> frame,
                                        CefRefPtr<CefRequest> request,
                                        CefRefPtr<CefResponse> response,
                                        cef_urlrequest_status_t status,
                                        int64_t received_content_length)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}

void BrowserBox::OnProtocolExecution(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefRequest> request,
                                     bool& allow_os_execution)
{
    ASSERT(CefCurrentlyOn(TID_IO));
}

void BrowserBox::OnLoadingStateChange(CefRefPtr<CefBrowser> browser, bool isLoading, bool canGoBack, bool canGoForward)
{
    ui::GlobalManager::Instance().AssertUIThread();
    if (m_pBrowserForm != nullptr) {
        m_pBrowserForm->OnLoadingStateChange(this);
    }
}

void BrowserBox::OnLoadStart(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, cef_transition_type_t transition_type)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnLoadEnd(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, int httpStatusCode)
{
    ui::GlobalManager::Instance().AssertUIThread();
    // Register a method for the frontend to call
    m_pCefControl->RegisterCppFunc("ShowMessageBox", ToWeakCallback([this](const std::string& params, ui::ReportResultFunction callback) {
        std::string value = ui::StringConvert::UTF8ToT(params);
        ui::SystemUtil::ShowMessageBox(GetWindow(), value.c_str(), "C++ received a message from JavaScript");
        callback(false, R"({ "message": "Success." })");
    }));
}

void BrowserBox::OnLoadError(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, cef_errorcode_t errorCode, const std::string& errorText, const std::string& failedUrl)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnDevToolAttachedStateChange(bool bVisible)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

bool BrowserBox::OnCanDownload(CefRefPtr<CefBrowser> browser,
                               const CefString& url,
                               const CefString& request_method)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return true;
}

bool BrowserBox::OnBeforeDownload(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefDownloadItem> download_item,
                                  const CefString& suggested_name,
                                  CefRefPtr<CefBeforeDownloadCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}

void BrowserBox::OnDownloadUpdated(CefRefPtr<CefBrowser> browser,
                                   CefRefPtr<CefDownloadItem> download_item,
                                   CefRefPtr<CefDownloadItemCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
}

bool BrowserBox::OnFileDialog(CefRefPtr<CefBrowser> browser,
                              cef_file_dialog_mode_t mode,
                              const CefString& title,
                              const CefString& default_file_path,
                              const std::vector<CefString>& accept_filters,
                              const std::vector<CefString>& accept_extensions,
                              const std::vector<CefString>& accept_descriptions,
                              CefRefPtr<CefFileDialogCallback> callback)
{
    ASSERT(CefCurrentlyOn(TID_UI));
    return false;
}

void BrowserBox::OnDocumentAvailableInMainFrame(CefRefPtr<CefBrowser> browser)
{
    ui::GlobalManager::Instance().AssertUIThread();
}

void BrowserBox::OnDownloadFavIconFinished(CefRefPtr<CefBrowser> browser,
                                           const CefString& image_url,
                                           int http_status_code,
                                           CefRefPtr<CefImage> image)
{
    ui::GlobalManager::Instance().AssertUIThread();
    if ((m_pBrowserForm != nullptr) && (image != nullptr)) {
        m_pBrowserForm->NotifyFavicon(this, image);
    }
}
