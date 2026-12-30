#include "dui/WebView2/WebView2Control.h"

#if defined (DUI_BUILD_FOR_WIN) && defined (DUI_BUILD_FOR_WEBVIEW2)

#include "dui/WebView2/WebView2ControlImpl.h"
#include "dui/WebView2/WebView2Manager.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Render/IRender.h"

namespace ui {

WebView2Control::WebView2Control(Window* pWindow):
    Control(pWindow),
    m_pImpl(std::make_unique<Impl>(this)),
    m_bUrlIsLocalFile(false)
{
}

WebView2Control::~WebView2Control()
{
}

std::string WebView2Control::GetType() const { return DUI_CTR_WEBVIEW2; }

void WebView2Control::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "url") {
        // Initial URL to load
        SetInitURL(strValue);
    }
    else if (strName == "url_is_local_file") {
        // Whether the initial URL is a local file
        SetInitUrlIsLocalFile(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "devtools_enabled") {
        // Whether to allow opening developer tools
        SetAreDevToolsEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "F12") {
        // Whether to allow opening developer tools with F12
        SetEnableF12(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "F11") {
        // Whether to allow the F11 shortcut (page fullscreen/exit fullscreen)
        SetEnableF11(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void WebView2Control::SetEnableF12(bool bEnableF12)
{
    m_pImpl->SetEnableF12(bEnableF12);
}

bool WebView2Control::IsEnableF12() const
{
    return m_pImpl->IsEnableF12();
}

void WebView2Control::SetEnableF11(bool bEnableF11)
{
    m_pImpl->SetEnableF11(bEnableF11);
}

bool WebView2Control::IsEnableF11() const
{
    return m_pImpl->IsEnableF11();
}

void WebView2Control::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    std::string initUrl = GetInitURL();
    if (!initUrl.empty()) {
        Navigate(initUrl);
    }
}

void WebView2Control::SetInitURL(const std::string& url)
{
    m_initUrl = url;
}

std::string WebView2Control::GetInitURL() const
{
    std::string initUrl = m_initUrl.c_str();
    if (IsInitUrlIsLocalFile() && !initUrl.empty()) {
        // The URL is a local path
        std::string url = StringUtil::MakeLowerString(initUrl);
        if ((url.find("http://") != 0) && (url.find("https://") != 0) && (url.find("file:///") != 0)) {
            // If there is an explicit protocol prefix, do not transform it; otherwise load as a resource file relative to the local executable path
            FilePath cefHtml(initUrl);
            if (cefHtml.IsAbsolutePath() && cefHtml.IsExistsFile()) {
                // Absolute path and the file exists
                cefHtml.NormalizeFilePath();
            }
            else {
                // Relative path: concatenate directly
                cefHtml = GlobalManager::GetResourceRootPath(true);
                cefHtml.NormalizeDirectoryPath();
                cefHtml += initUrl;
                if (!cefHtml.IsExistsFile()) {
                    // If the directly concatenated file does not exist, try looking it up in the resource directory according to the rules
                    FilePath windowResPath;
                    if (GetWindow() != nullptr) {
                        windowResPath = GetWindow()->GetResourcePath();
                    }
                    bool bFound = false;
                    std::vector<FilePath> resFileSearchPathList;
                    GlobalManager::Instance().Theme().GetResFileSearchPath(windowResPath, resFileSearchPathList);
                    for (const FilePath& searchPath : resFileSearchPathList) {
                        cefHtml = searchPath;
                        cefHtml /= FilePath(initUrl);
                        if (cefHtml.IsExistsFile()) {
                            bFound = true;
                            break;
                        }
                    }
                    if (!bFound) {
                        cefHtml = FilePath(initUrl);
                    }
                }
            }
            initUrl = "file:///";
            initUrl += cefHtml.ToString();
        }
    }
    if (!initUrl.empty()) {
        StringUtil::ReplaceAll("\\", "/", initUrl);
    }
    return initUrl;
}

void WebView2Control::SetInitUrlIsLocalFile(bool bUrlIsLocalFile)
{
    m_bUrlIsLocalFile = bUrlIsLocalFile;
}

bool WebView2Control::IsInitUrlIsLocalFile() const
{
    return m_bUrlIsLocalFile;
}

bool WebView2Control::DownloadFavIconImage()
{
    return m_pImpl->DownloadFavIconImage();
}

void WebView2Control::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    UiPadding rcPadding = GetPadding();
    rc.Deflate(rcPadding);
    RECT rect;
    rect.left = rc.left;
    rect.top = rc.top;
    rect.right = rc.right;
    rect.bottom = rc.bottom;
    m_pImpl->Resize(rect);
}

bool WebView2Control::OnSetFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnSetFocus(msg);
    return bRet;
}

bool WebView2Control::OnKillFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnKillFocus(msg);
    return bRet;
}

void WebView2Control::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    m_pImpl->SetVisible(IsVisible());
}

void WebView2Control::SetWindow(Window* pWindow)
{
    Window* pOldWindow = BaseClass::GetWindow();
    BaseClass::SetWindow(pWindow);
    if (pOldWindow != pWindow) {
        m_pImpl->SetWindow(pWindow);
    }
}

// Other member function implementations, forwarding to the Impl class
bool WebView2Control::InitializeAsync(const std::string& userDataFolder, InitializeCompletedCallback callback)
{
    HRESULT hr = m_pImpl->InitializeAsync(userDataFolder, callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::Navigate(const std::string& url)
{
    std::string navUrl = url;
    if (navUrl.find("://") == std::string::npos) {
        navUrl = "https://" + navUrl;
    }
    if (!IsInitializing() && !IsInitialized()) {
        // Automatic initialization (using default parameters)
        InitializeAsync();
    }

    HRESULT hr = m_pImpl->Navigate(navUrl);
    m_pImpl->SetLastErrorCode(hr);
    ASSERT(SUCCEEDED(hr));
    return SUCCEEDED(hr);
}

bool WebView2Control::NavigateBack()
{
    HRESULT hr = m_pImpl->NavigateBack();
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::NavigateForward()
{
    HRESULT hr = m_pImpl->NavigateForward();
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::Refresh()
{
    HRESULT hr = m_pImpl->Refresh();
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::Stop()
{
    HRESULT hr = m_pImpl->Stop();
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::ExecuteScript(const std::string& script, std::function<void(const std::string& result, HRESULT hr)> callback)
{
    HRESULT hr = m_pImpl->ExecuteScript(script, callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::PostWebMessageAsJson(const std::string& json)
{
    HRESULT hr = m_pImpl->PostWebMessageAsJson(json);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::PostWebMessageAsString(const std::string& message)
{
    HRESULT hr = m_pImpl->PostWebMessageAsString(message);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetUserAgent(const std::string& userAgent)
{
    HRESULT hr = m_pImpl->SetUserAgent(userAgent);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

std::string WebView2Control::GetUserAgent() const
{
    return m_pImpl->GetUserAgent();
}

bool WebView2Control::SetZoomFactor(double zoomFactor)
{
    HRESULT hr = m_pImpl->SetZoomFactor(zoomFactor);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

double WebView2Control::GetZoomFactor() const
{
    return m_pImpl->GetZoomFactor();
}

bool WebView2Control::SetScriptEnabled(bool enabled)
{
    HRESULT hr = m_pImpl->SetScriptEnabled(enabled);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::IsScriptEnabled() const
{
    return m_pImpl->IsScriptEnabled();
}

bool WebView2Control::SetWebMessageEnabled(bool enabled)
{
    HRESULT hr = m_pImpl->SetWebMessageEnabled(enabled);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::IsWebMessageEnabled() const
{
    return m_pImpl->IsWebMessageEnabled();
}

bool WebView2Control::SetAreDefaultScriptDialogsEnabled(bool enabled)
{
    HRESULT hr = m_pImpl->SetAreDefaultScriptDialogsEnabled(enabled);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::AreDefaultScriptDialogsEnabled() const
{
    return m_pImpl->AreDefaultScriptDialogsEnabled();
}

bool WebView2Control::SetAreDefaultContextMenusEnabled(bool enabled)
{
    HRESULT hr = m_pImpl->SetAreDefaultContextMenusEnabled(enabled);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::AreDefaultContextMenusEnabled() const
{
    return m_pImpl->AreDefaultContextMenusEnabled();
}

bool WebView2Control::SetZoomControlEnabled(bool enabled)
{
    HRESULT hr = m_pImpl->SetZoomControlEnabled(enabled);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::IsZoomControlEnabled() const
{
    return m_pImpl->IsZoomControlEnabled();
}

bool WebView2Control::SetWebMessageReceivedCallback(WebMessageReceivedCallback callback)
{
    HRESULT hr = m_pImpl->SetWebMessageReceivedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetNavigationStateChangedCallback(NavigationStateChangedCallback callback)
{
    HRESULT hr = m_pImpl->SetNavigationStateChangedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetDocumentTitleChangedCallback(DocumentTitleChangedCallback callback)
{
    HRESULT hr = m_pImpl->SetDocumentTitleChangedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetSourceChangedCallback(SourceChangedCallback callback)
{
    HRESULT hr = m_pImpl->SetSourceChangedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetNewWindowRequestedCallback(NewWindowRequestedCallback callback)
{
    HRESULT hr = m_pImpl->SetNewWindowRequestedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetHistoryChangedCallback(HistoryChangedCallback callback)
{
    HRESULT hr = m_pImpl->SetHistoryChangedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::SetZoomFactorChangedCallback(ZoomFactorChangedCallback callback)
{
    HRESULT hr = m_pImpl->SetZoomFactorChangedCallback(callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

void WebView2Control::SetFavIconChangedCallback(FavIconChangedCallback callback)
{
    m_pImpl->SetFavIconChangedCallback(callback);
}

void WebView2Control::SetAcceleratorKeyPressedCallback(AcceleratorKeyPressedCallback callback)
{
    m_pImpl->SetAcceleratorKeyPressedCallback(callback);
}

bool WebView2Control::CapturePreview(const std::string& filePath,
    std::function<void(const std::string& filePath, HRESULT hr)> callback)
{
    HRESULT hr = m_pImpl->CapturePreview(filePath, callback);
    m_pImpl->SetLastErrorCode(hr);
    return SUCCEEDED(hr);
}

bool WebView2Control::IsInitializing() const
{
    return m_pImpl->IsInitializing();
}

bool WebView2Control::IsInitialized() const
{
    return m_pImpl->IsInitialized();
}

std::string WebView2Control::GetUrl() const
{
    return m_pImpl->GetUrl();
}

std::string WebView2Control::GetTitle() const
{
    return m_pImpl->GetTitle();
}

bool WebView2Control::IsNavigating() const
{
    return m_pImpl->IsNavigating();
}

bool WebView2Control::CanGoBack() const
{
    return m_pImpl->CanGoBack();
}

bool WebView2Control::CanGoForward() const
{
    return m_pImpl->CanGoForward();
}

HRESULT WebView2Control::GetLastErrorCode() const
{
    return m_pImpl->GetLastErrorCode();
}

void WebView2Control::SetAreDevToolsEnabled(bool bAreDevToolsEnabled)
{
    return m_pImpl->SetAreDevToolsEnabled(bAreDevToolsEnabled);
}

bool WebView2Control::AreDevToolsEnabled() const
{
    return m_pImpl->AreDevToolsEnabled();
}

bool WebView2Control::OpenDevToolsWindow()
{
    return m_pImpl->OpenDevToolsWindow();
}

ui::ComPtr<ICoreWebView2Environment> WebView2Control::GetWebView2Environment() const
{
    return m_pImpl->GetWebView2Environment();
}

ui::ComPtr<ICoreWebView2Controller> WebView2Control::GetWebView2Controller() const
{
    return m_pImpl->GetWebView2Controller();
}

ui::ComPtr<ICoreWebView2> WebView2Control::GetWebView2() const
{
    return m_pImpl->GetWebView2();
}

static bool CaptureWindowBitmap_Win32(HWND hwnd, RECT rect, std::vector<uint8_t>& bitmap, int32_t& width, int32_t& height)
{
    if (!::IsWindow(hwnd)) {
        return false;
    }

    width = rect.right - rect.left;
    height = rect.bottom - rect.top;

    if (width <= 0 || height <= 0) {
        return false;
    }

    // Create the device context
    HDC hdcScreen = ::GetDC(nullptr);
    if (hdcScreen == nullptr) {
        return false;
    }
    HDC hdcWindow = ::GetDC(hwnd);
    if (hdcWindow == nullptr) {
        ::ReleaseDC(nullptr, hdcScreen);
        return false;
    }

    HDC hdcMemDC = ::CreateCompatibleDC(hdcWindow);
    if (hdcMemDC == nullptr) {
        ::ReleaseDC(nullptr, hdcScreen);
        ::ReleaseDC(hwnd, hdcWindow);
        return false;
    }

    // Create the bitmap
    HBITMAP hBitmap = ::CreateCompatibleBitmap(hdcWindow, width, height);
    if (hBitmap == nullptr) {
        ::DeleteDC(hdcMemDC);
        ::ReleaseDC(nullptr, hdcScreen);
        ::ReleaseDC(hwnd, hdcWindow);
        return false;
    }

    HGDIOBJ hOldObj = ::SelectObject(hdcMemDC, hBitmap);

    // Copy the screen content to the bitmap
    ::BitBlt(hdcMemDC, 0, 0, width, height, hdcWindow, rect.left, rect.top, SRCCOPY);
    
    // Get bitmap information
    BITMAPINFOHEADER bi;
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = width;
    bi.biHeight = -height;  // Positive values are bottom-up, negative values are top-down
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = 0;
    bi.biXPelsPerMeter = 0;
    bi.biYPelsPerMeter = 0;
    bi.biClrUsed = 0;
    bi.biClrImportant = 0;

    // Allocate memory and get bitmap data (cast to size_t first to avoid overflow when multiplying three ints)
    bitmap.resize((size_t)width * height * 4);
    int nLines = ::GetDIBits(hdcMemDC, hBitmap, 0, height, bitmap.data(), (BITMAPINFO*)&bi, DIB_RGB_COLORS);

    // Clean up resources
    ::SelectObject(hdcMemDC, hOldObj);
    ::DeleteObject(hBitmap);
    ::DeleteDC(hdcMemDC);
    ::ReleaseDC(nullptr, hdcScreen);
    ::ReleaseDC(hwnd, hdcWindow);

    // Return 0 when GetDIBits fails, to avoid treating unfilled image data as a valid result
    return nLines == height;
}

/** Capture a preview image of the web page (only the control display area, not the entire page)
*/
static bool CaptureWindowBitmap_Win32(WebView2Control* pWebView2Control, std::vector<uint8_t>& bitmap, int32_t& width, int32_t& height)
{
    if (pWebView2Control == nullptr) {
        return false;
    }
    ui::ComPtr<ICoreWebView2Controller> spWebView2Controller = pWebView2Control->GetWebView2Controller();
    if (spWebView2Controller == nullptr) {
        return false;
    }

    HWND hParentWnd = nullptr;
    if (FAILED(spWebView2Controller->get_ParentWindow(&hParentWnd)) || !::IsWindow(hParentWnd)) {
        return false;
    }
    
    UiRect rcControl = pWebView2Control->GetRect();
    if (rcControl.IsEmpty()) {
        return false;
    }

    UiPoint ptOffset = pWebView2Control->GetScrollOffsetInScrollBox();
    rcControl.Offset(-ptOffset.x, -ptOffset.y);

    UiPoint ptLeftTop = { rcControl.left, rcControl.top};
    pWebView2Control->ClientToScreen(ptLeftTop);
    RECT rcScreenWebView2Control;
    rcScreenWebView2Control.left = ptLeftTop.x;
    rcScreenWebView2Control.top = ptLeftTop.y;
    rcScreenWebView2Control.right = rcScreenWebView2Control.left + rcControl.Width();
    rcScreenWebView2Control.bottom = rcScreenWebView2Control.top + rcControl.Height();

    RECT rcWindow = { 0, 0, 0, 0 };
    ::GetWindowRect(hParentWnd, &rcWindow);

    RECT rcValidWebView2Control = { 0, 0, 0, 0 };
    if (!::IntersectRect(&rcValidWebView2Control, &rcScreenWebView2Control, &rcWindow)) {
        // The control is completely outside the parent window (for example, scrolled out of the visible area), so no capture is needed
        return false;
    }

    HWND hDesktopWnd = ::GetDesktopWindow();
    if (!::IsWindow(hDesktopWnd)) {
        return false;
    }
    RECT rcDesktop = { 0 ,0 ,0 ,0 };
    ::GetWindowRect(hDesktopWnd, &rcDesktop);

    RECT rcWebView2Control = { 0, 0, 0, 0 };
    if (!::IntersectRect(&rcWebView2Control, &rcValidWebView2Control, &rcDesktop)) {
        return false;
    }

    // Note: ScreenToClient converts only one point, so convert the top-left and bottom-right corners separately
    POINT ptTopLeft = { rcWebView2Control.left, rcWebView2Control.top };
    POINT ptBottomRight = { rcWebView2Control.right, rcWebView2Control.bottom };
    ::ScreenToClient(hDesktopWnd, &ptTopLeft);
    ::ScreenToClient(hDesktopWnd, &ptBottomRight);
    rcWebView2Control.left = ptTopLeft.x;
    rcWebView2Control.top = ptTopLeft.y;
    rcWebView2Control.right = ptBottomRight.x;
    rcWebView2Control.bottom = ptBottomRight.y;
    return CaptureWindowBitmap_Win32(hDesktopWnd, rcWebView2Control, bitmap, width, height);
}

std::shared_ptr<IBitmap> WebView2Control::MakeImageSnapshot()
{
    std::vector<uint8_t> bitmap;
    int32_t width = 0;
    int32_t height = 0;
    bool bRet = CaptureWindowBitmap_Win32(this, bitmap, width, height);
    if (bRet && (width > 0) && (height > 0) && (bitmap.size() == ((size_t)width * height * 4))) {
        std::shared_ptr<IBitmap> spBitmap;
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            spBitmap.reset(pRenderFactory->CreateBitmap());
            if (spBitmap != nullptr) {
                if (!spBitmap->Init(width, height, bitmap.data())) {
                    spBitmap.reset();
                }
            }
        }
        return spBitmap;
    }
    return nullptr;
}
} //namespace ui

#endif //DUI_BUILD_FOR_WEBVIEW2
