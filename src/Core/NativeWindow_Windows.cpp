#include "dui/Core/NativeWindow_Windows.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Core/GlobalManager.h"

#if defined (DUI_BUILD_FOR_WIN)

#include "dui/Utils/ApiWrapper_Windows.h"
#include "dui/Utils/InlineHook_Windows.h"
#include "dui/Core/WindowDropTarget_Windows.h"
#include "dui/Core/ControlDropTargetImpl_Windows.h"

#include <CommCtrl.h>
#include <Olectl.h>
#include <VersionHelpers.h>
#include <set>
#include <dwmapi.h>

//Fallbacks for SDKs that predate the Win11 DWM attribute/values (e.g. the
//older Windows SDKs or MinGW-w64 headers do not define them)
#pragma comment(lib, "dwmapi.lib")
#ifndef DWMWCP_DEFAULT
#define DWMWCP_DEFAULT     0
#define DWMWCP_DONOTROUND  1
#define DWMWCP_ROUND       2
#define DWMWCP_SMALLROUND  3
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_TRANSITIONS_FORCEDISABLED
#define DWMWA_TRANSITIONS_FORCEDISABLED 3
#endif
#ifndef DWMWA_CLOAK
#define DWMWA_CLOAK 13
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif

namespace ui {

//Function to determine whether it is Windows 11
static bool UiIsWindows11OrGreater()
{
    OSVERSIONINFOEXW osvi = { sizeof(osvi), 0, 0, 0, 0, {0}, 0, 0 };
    DWORDLONG const dwlConditionMask = VerSetConditionMask(
        VerSetConditionMask(
            VerSetConditionMask(
                0, VER_MAJORVERSION, VER_GREATER_EQUAL),
            VER_MINORVERSION, VER_GREATER_EQUAL),
        VER_BUILDNUMBER, VER_GREATER_EQUAL);

    osvi.dwMajorVersion = 10;
    osvi.dwMinorVersion = 0;
    osvi.dwBuildNumber = 22000; //Need to distinguish by the Build version number

    return ::VerifyVersionInfoW(&osvi, VER_MAJORVERSION | VER_MINORVERSION | VER_BUILDNUMBER, dwlConditionMask) != FALSE;
}

//Timer ID for delayed display of the system menu
#define UI_SYS_MEMU_TIMER_ID 711

/** Side of the diagonal (corner) resize grip, DPI scaled.
* It is intentionally larger than the border thickness reported by the window's
* "size_box" attribute, which is what the corner zones used to be limited to.
*/
static constexpr int32_t kResizeCornerGrip = 10;

/** The set of modal window handles registered to pass the Enter key through
*   IsDialogMessageDui checks this set: VK_RETURN is passed through only for the
*   windows in the set, so the default behaviour of other modal dialogs ("close on Enter")
*   is not affected.
*/
static std::set<HWND> s_enterKeyPassthroughHwnds;

/** Determine whether the Enter key passthrough is registered for the window
*/
static bool HasEnterKeyPassthrough(HWND hWnd)
{
    try {
        if (!s_enterKeyPassthroughHwnds.empty()) {
            if (s_enterKeyPassthroughHwnds.find(hWnd) != s_enterKeyPassthroughHwnds.end()) {
                return true;
            }
        }
    }
    catch (...) {
    }
    return false;
}

void NativeWindow_Windows::SetEnterKeyPassthrough(HWND hWnd, bool bPassthrough)
{
    if (hWnd == nullptr) {
        return;
    }
    if (bPassthrough) {
        s_enterKeyPassthroughHwnds.insert(hWnd);
    }
    else {
        s_enterKeyPassthroughHwnds.erase(hWnd);
    }
}

NativeWindow_Windows::NativeWindow_Windows(INativeWindow* pOwner):
    m_pOwner(pOwner),
    m_hWnd(nullptr),
    m_hParentWnd(nullptr),
    m_hDcPaint(nullptr),
    m_bIsLayeredWindow(false),
    m_bLayeredWindowSetBeforeCreate(false),
    m_nLayeredWindowAlpha(255),
    m_nLayeredWindowOpacity(255),
    m_bUseSystemCaption(false),
    m_bCloseing(false),
    m_closeParam(kWindowCloseNormal),
    m_bFakeModal(false),
    m_bFullscreen(false),
    m_bFullscreenExiting(false),
    m_dwLastStyle(0),
    m_ptLastMousePos(-1, -1),
    m_pfnOldWndProc(nullptr),
    m_bEnableDragDrop(true),
    m_bDoModal(false),
    m_bCloseByEsc(false),
    m_bCloseByEnter(false),
    m_bSnapLayoutMenu(false),
    m_bEnableSysMenu(true),
    m_bNCLButtonDownOnMaxButton(false),
    m_nSysMenuTimerId(0),
    m_hImc(nullptr),
    m_pWindowDropTarget(nullptr),
    m_nWindowDpiScaleFactor(100),
    m_bChildWindow(false),
    m_bContentDirty(false),
    m_pDataObj(nullptr)
{
    ASSERT(m_pOwner != nullptr);
    m_rcLastWindowPlacement = { sizeof(WINDOWPLACEMENT), };

    //Windows 11 and newer versions support showing the snap layout menu (disabled by default; on the latest Win11, it triggers NC drawing, showing the content drawn by the system, which does not look good)
    /*if (UiIsWindows11OrGreater()) {
        m_bSnapLayoutMenu = true;
    }*/
}

void NativeWindow_Windows::RefreshSystemShadow()
{
    //Idempotent re-apply (e.g. after the frame style has been restored by the fullscreen flow)
    SetSystemShadowType(m_systemShadowType);
}

void NativeWindow_Windows::ClearWindowRgnForSystemShadow()
{
    if ((m_hWnd != nullptr) && ::IsWindow(m_hWnd)) {
        ::SetWindowRgn(m_hWnd, nullptr, TRUE);
    }
}

NativeWindow_Windows::~NativeWindow_Windows()
{
    ASSERT(m_pfnOldWndProc == nullptr);
    ASSERT(m_hWnd == nullptr);
    ClearNativeWindow();
}

bool NativeWindow_Windows::CreateWnd(NativeWindow_Windows* pParentWindow,
                                     const WindowCreateParam& createParam,
                                     const WindowCreateAttributes& createAttributes)
{
    if (m_hWnd != nullptr) {
        return false;
    }
    if (createParam.m_className.empty()) {
        return false;
    }

    //Register the window class
    HMODULE hModule = GetResModuleHandle();
    //Note: Use Win32 interfaces without the A/W suffix; strings are converted according to the build mode to the encoding expected by the interface
    //(In Unicode builds the interface is the W version and strings are UTF-16; in non-Unicode builds the interface is the A version and strings use local ANSI encoding)
    StringConvert::DWindowText className = StringConvert::ToWindowText(createParam.m_className);
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = createParam.m_dwClassStyle;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.lpfnWndProc = NativeWindow_Windows::__WndProc;
    wc.hInstance = hModule;
    wc.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    // Match the default Windows 11 theme while the first Skia frame is not
    // available yet. This prevents a white native surface from flashing.
    HBRUSH hBackgroundBrush = ::CreateSolidBrush(RGB(243, 243, 243));
    wc.hbrBackground = hBackgroundBrush;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = className.c_str();
    wc.hIcon = nullptr;
    wc.hIconSm = nullptr;

    ATOM ret = ::RegisterClassEx(&wc);
    bool bRet = (ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);
    ASSERT(bRet);
    if (ret == 0 && hBackgroundBrush != nullptr) {
        ::DeleteObject(hBackgroundBrush);
        hBackgroundBrush = nullptr;
    }
    if (!bRet) {
        return false;
    }

    //Unregister the ATOM when the module exits
    GlobalManager::Instance().AddAtExitFunction([className, hModule, hBackgroundBrush]() {
        ::UnregisterClassW(className.c_str(), hModule);
        if (hBackgroundBrush != nullptr) {
            ::DeleteObject(hBackgroundBrush);
        }
        });

    //Save the parameters
    m_createParam = createParam;

    //Set the default style
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_OVERLAPPEDWINDOW;
    }

    //Synchronize the Window attributes in the XML file and carry these attributes when creating the window
    SyncCreateWindowAttributes(createAttributes);

    if (m_createParam.m_bCenterWindow) {
        //When centering the window, calculate the starting position of the window to avoid the window position changing when the window pops up
        int32_t xPos = 0;
        int32_t yPos = 0;
        HWND hCenterWindow = nullptr;
        if (pParentWindow != nullptr) {
            hCenterWindow = pParentWindow->GetHWND();
        }
        if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
            m_createParam.m_nX = xPos;
            m_createParam.m_nY = yPos;
        }
    }

    //Parent window handle
    m_hParentWnd = pParentWindow != nullptr ? pParentWindow->GetHWND() : nullptr;

    //Window title
    StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
    HWND hWnd = ::CreateWindowEx(m_createParam.m_dwExStyle,
                                 className.c_str(),
                                 windowTitle.c_str(),
                                 m_createParam.m_dwStyle | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                 m_createParam.m_nX, m_createParam.m_nY, m_createParam.m_nWidth, m_createParam.m_nHeight,
                                 m_hParentWnd, nullptr, GetResModuleHandle(), this);
    ASSERT(::IsWindow(hWnd));
    if (hWnd != m_hWnd) {
        m_hWnd = hWnd;
    }
    if (m_hWnd == nullptr) {
        m_hParentWnd = nullptr;
        return false;
    }
    // Do not let the Windows 11 open transition expose the unpainted native
    // surface before the first Skia frame has been presented.
    BOOL bDisableDwmTransitions = TRUE;
    ::DwmSetWindowAttribute(m_hWnd, DWMWA_TRANSITIONS_FORCEDISABLED,
                            &bDisableDwmTransitions, sizeof(bDisableDwmTransitions));
    if (!IsChildWindow()) {
        BOOL bCloak = TRUE;
        if (SUCCEEDED(::DwmSetWindowAttribute(m_hWnd, DWMWA_CLOAK,
                                              &bCloak, sizeof(bCloak)))) {
            m_bDwmStartupCloaked = true;
        }
    }
    if (IsLayeredWindow() && IsWindowVisible()) {
        //For layered windows, drawing must be triggered manually; otherwise the window may not draw after creation
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return (m_hWnd != nullptr);
}

//Allow text input in the DoModal interface
#ifdef DUI_ENABLE_INLINE_HOOK

/** The singleton object of the Hook function
*/
class HookIsDialogMessage: public InlineHook
{
public:
    HookIsDialogMessage() = default;
    ~HookIsDialogMessage() = default;
    HookIsDialogMessage(const HookIsDialogMessage&) = delete;
    HookIsDialogMessage& operator = (const HookIsDialogMessage&) = delete;


    static HookIsDialogMessage& Instance()
    {
        static HookIsDialogMessage self;
        return self;
    }
};


/** The type of the target function
*/
typedef BOOL(WINAPI* PfnIsDialogMessage)(_In_ HWND hDlg, _In_ LPMSG lpMsg);

/** The replaced function
*/
static BOOL WINAPI IsDialogMessageDui(_In_ HWND hDlg, _In_ LPMSG lpMsg)
{
    // Call the original function (via the trampoline)
    BOOL bRet = FALSE;
    if ((lpMsg != nullptr) && (lpMsg->message == WM_CHAR)) {
        //Do not treat WM_CHAR as a dialog message
        return bRet;
    }
    if ((lpMsg != nullptr) && (lpMsg->message == WM_KEYDOWN) && (lpMsg->wParam == VK_TAB)) {
        //Do not treat the TAB key as a dialog message: the message loop of a modal window
        //(DialogBoxIndirectParam) calls IsDialogMessage first, which swallows the TAB key
        //(it is used to switch focus between native child controls), so the window procedure
        //never receives WM_KEYDOWN and TAB focus switching between owner-drawn controls stops
        //working. Returning false lets the message reach the window procedure, and dui performs
        //the focus switching between owner-drawn controls
        //(see Window::OnKeyDownMsg -> Window::SetNextTabControl).
        return bRet;
    }
    if ((lpMsg != nullptr) && (lpMsg->message == WM_KEYDOWN) && (lpMsg->wParam == VK_RETURN)) {
        //Do not treat the Enter key as a dialog message: IsDialogMessage converts Enter into
        //WM_COMMAND IDOK, so the window procedure never receives WM_KEYDOWN and the focused
        //button cannot respond to Enter.
        //The passthrough is limited to the windows that need the focused button to respond to
        //Enter (such as MessageBoxWnd), so the "close on Enter" behaviour of other modal
        //dialogs is not affected.
        if (HasEnterKeyPassthrough(hDlg)) {
            return bRet;
        }
    }
    auto original = HookIsDialogMessage::Instance().GetTrampoline<PfnIsDialogMessage>();
    if (original) {
#if defined (_MSC_VER)
        __try {
            bRet = original(hDlg, lpMsg);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            bRet = false;
        }
#else
        bRet = original(hDlg, lpMsg);
#endif
    }
    return bRet;
}

#endif //DUI_ENABLE_INLINE_HOOK

int32_t NativeWindow_Windows::DoModal(NativeWindow_Windows* pParentWindow,
                                      const WindowCreateParam& createParam,
                                      const WindowCreateAttributes& createAttributes,
                                      bool bCloseByEsc, bool bCloseByEnter)
{
    if (m_hWnd != nullptr) {
        return -1;
    }

    //Save the parameters
    m_createParam = createParam;
    m_bCloseByEsc = bCloseByEsc;
    m_bCloseByEnter = bCloseByEnter;

    //Set the default style
    if (m_createParam.m_dwStyle == 0) {
        m_createParam.m_dwStyle = kWS_POPUPWINDOW;
    }

    //Synchronize the Window attributes in the XML file and carry these attributes when creating the window
    SyncCreateWindowAttributes(createAttributes);

    if (m_createParam.m_bCenterWindow) {
        //When centering the window, calculate the starting position of the window to avoid the window position changing when the window pops up
        int32_t xPos = 0;
        int32_t yPos = 0;
        HWND hCenterWindow = nullptr;
        if (pParentWindow != nullptr) {
            hCenterWindow = pParentWindow->GetHWND();
        }
        if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
            m_createParam.m_nX = xPos;
            m_createParam.m_nY = yPos;
        }
    }

    //The position and size of the window
    short x = 0;
    short y = 0;
    short cx = 0;
    short cy = 0;

    if (m_createParam.m_nX != kCW_USEDEFAULT) {
        x = (short)m_createParam.m_nX;
    }
    if (m_createParam.m_nY != kCW_USEDEFAULT) {
        y = (short)m_createParam.m_nY;
    }

    // Create the dialog resource structure (the dialog initial state is visible)
    DLGTEMPLATE dlgTemplate = {
        WS_VISIBLE | m_createParam.m_dwStyle | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        m_createParam.m_dwExStyle,
        0,
        x, y, cx, cy
    };

    // Add the dialog buttons to the resource
    constexpr const size_t nDataSize = sizeof(DLGTEMPLATE) + 32;
    HGLOBAL hResource = ::GlobalAlloc(GMEM_MOVEABLE, nDataSize);
    if (hResource == nullptr) {
        return -1;
    }
    LPDLGTEMPLATE lpDialogTemplate = (LPDLGTEMPLATE)::GlobalLock(hResource);
    if (lpDialogTemplate == nullptr) {
        ::GlobalFree(hResource);
        return -1;
    }
    ::memset(lpDialogTemplate, 0, nDataSize);
    *lpDialogTemplate = dlgTemplate;

    // Show the dialog
    HWND hParentWnd = nullptr;
    if (pParentWindow != nullptr) {
        hParentWnd = pParentWindow->GetHWND();
    }
    else {
        hParentWnd = ::GetActiveWindow();
    }
    //Mark as the modal dialog state
    m_bDoModal = true;

#ifdef DUI_ENABLE_INLINE_HOOK
    //Handle IsDialogMessage to support text input in RichEdit controls
    {
        FARPROC targetFunc = nullptr;
        HMODULE hModule = ::GetModuleHandleW(L"User32.dll");
        if (hModule != nullptr) {
#if defined(UNICODE) || defined(_UNICODE)
            targetFunc = ::GetProcAddress(hModule, "IsDialogMessageW");
#else
            targetFunc = ::GetProcAddress(hModule, "IsDialogMessageA");
#endif
        }
        if (targetFunc != nullptr) {
            HookIsDialogMessage::Instance().Install((void*)targetFunc, (void*)IsDialogMessageDui);
        }
        HookIsDialogMessage::Instance().Install((void*)::IsDialogMessage, (void*)IsDialogMessageDui);
    }
#endif //DUI_ENABLE_INLINE_HOOK

    //Show the modal dialog
    INT_PTR nRet = ::DialogBoxIndirectParam(GetResModuleHandle(), (LPDLGTEMPLATE)lpDialogTemplate, hParentWnd, NativeWindow_Windows::__DialogProc, (LPARAM)this);
    // Clean up resources
    ::GlobalUnlock(hResource);
    ::GlobalFree(hResource);
    if (nRet != -1) {
        nRet = m_closeParam;
    }

#ifdef DUI_ENABLE_INLINE_HOOK
    HookIsDialogMessage::Instance().Uninstall();
#endif

    return (int32_t)nRet;
}

bool NativeWindow_Windows::CreateChildWnd(NativeWindow_Windows* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight)
{
    if (m_hWnd != nullptr) {
        return false;
    }
    if (pParentWindow == nullptr) {
        return false;
    }

    //Register the window class
    HMODULE hModule = GetResModuleHandle();
    //Note: Use Win32 interfaces without the A/W suffix; strings are converted according to the build mode to the encoding expected by the interface
    //(In Unicode builds the interface is the W version and strings are UTF-16; in non-Unicode builds the interface is the A version and strings use local ANSI encoding)
    StringConvert::DWindowText className = StringConvert::ToWindowText(pParentWindow->m_createParam.m_className);
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = pParentWindow->m_createParam.m_dwClassStyle;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.lpfnWndProc = NativeWindow_Windows::__WndProc;
    wc.hInstance = hModule;
    wc.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = className.c_str();
    wc.hIcon = nullptr;
    wc.hIconSm = nullptr;

    ATOM ret = ::RegisterClassEx(&wc);
    bool bRet = (ret != 0 || ::GetLastError() == ERROR_CLASS_ALREADY_EXISTS);
    if (!bRet) {
        return false;
    }

    //Unregister the ATOM when the module exits
    GlobalManager::Instance().AddAtExitFunction([className, hModule]() {
        ::UnregisterClassW(className.c_str(), hModule);
        });

    //Save the parameters
    m_createParam.m_className = pParentWindow->m_createParam.m_className;
    m_createParam.m_dwClassStyle = pParentWindow->m_createParam.m_dwClassStyle;

    m_createParam.m_nX = nX;
    m_createParam.m_nY = nY;
    m_createParam.m_nWidth = nWidth;
    m_createParam.m_nHeight = nHeight;
    m_createParam.m_dwExStyle = 0;
    m_createParam.m_dwStyle = WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    if (pParentWindow->IsLayeredWindow()) {
        //When the parent window is a layered window, the child window also needs the layered window attribute, otherwise the drawing flow will have problems
        if (::IsWindows8OrGreater()) {
            // Windows 8: top-level windows and child windows support the WS_EX_LAYERED style.
            // Previous Windows versions only support WS_EX_LAYERED for top-level windows.
            m_createParam.m_dwExStyle = WS_EX_LAYERED;
        }
    }
    if (m_bLayeredWindowSetBeforeCreate) {
        //If the user explicitly set layered window attributes before window creation, those take precedence over defaults derived from the parent window
        if (m_bIsLayeredWindow && ::IsWindows8OrGreater()) {
            m_createParam.m_dwExStyle |= WS_EX_LAYERED;
        }
        else {
            //Windows 7 and earlier do not support layered child windows; keep the window non-layered here
            m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
        }
    }

    //Parent window handle
    m_hParentWnd = pParentWindow->GetHWND();
    m_bChildWindow = true;

    //Window title
    StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
    HWND hWnd = ::CreateWindowEx(m_createParam.m_dwExStyle,
                                 className.c_str(),
                                 windowTitle.c_str(),
                                 m_createParam.m_dwStyle,
                                 m_createParam.m_nX, m_createParam.m_nY, m_createParam.m_nWidth, m_createParam.m_nHeight,
                                 m_hParentWnd, nullptr, GetResModuleHandle(), this);
    ASSERT(::IsWindow(hWnd));
    if (hWnd != m_hWnd) {
        m_hWnd = hWnd;
    }
    if (m_hWnd == nullptr) {
        m_hParentWnd = nullptr;
        return false;
    }    
    if (IsLayeredWindow() && IsWindowVisible()) {
        //For layered windows, drawing must be triggered manually; otherwise the window may not draw after creation
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }    
    return true;
}

bool NativeWindow_Windows::IsChildWindow() const
{
    return m_bChildWindow;
}

bool NativeWindow_Windows::SetParentWindow(NativeWindow_Windows* pParentWindow)
{
    if ((pParentWindow == nullptr) || !pParentWindow->IsWindow()) {
        return false;
    }
    if (!IsWindow()) {
        return false;
    }
    ::SetParent(GetHWND(), pParentWindow->GetHWND());
    return true;
}

void NativeWindow_Windows::SyncCreateWindowAttributes(const WindowCreateAttributes& createAttributes)
{
    m_bUseSystemCaption = false;
    if (createAttributes.m_bUseSystemCaptionDefined && !createAttributes.m_bUseSystemCaption) {
        // Create custom-caption windows without the native frame from the start.
        // Leaving WS_OVERLAPPEDWINDOW in place causes the legacy title bar to
        // flash before the XML-defined caption is rendered.
        m_createParam.m_dwStyle &= ~(WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX |
                                     WS_MAXIMIZEBOX | WS_THICKFRAME | WS_DLGFRAME);
        m_createParam.m_dwStyle |= WS_POPUP;
    }
    else if (createAttributes.m_bUseSystemCaptionDefined && createAttributes.m_bUseSystemCaption) {
        //Use the system title bar
        if (m_createParam.m_dwStyle & WS_POPUP) {
            //Popup window
            m_createParam.m_dwStyle |= (WS_CAPTION | WS_SYSMENU);
        }
        else {
            m_createParam.m_dwStyle |= (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
        }
        m_bUseSystemCaption = true;
    }

    //Initialize layered window attributes:
    //Priority from high to low: user explicit setting before creation > window XML configuration > opacity > default value
    //Note: WS_EX_LAYERED in m_createParam.m_dwExStyle does not participate in the decision; externally passed values are ignored
    m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
    bool bLayeredWindow = false;
    if (m_bLayeredWindowSetBeforeCreate) {
        //If the user explicitly called SetLayeredWindow before window creation, use that value
        bLayeredWindow = m_bIsLayeredWindow;
    }
    else if (createAttributes.m_bIsLayeredWindowDefined) {
        bLayeredWindow = createAttributes.m_bIsLayeredWindow;
    }
    else if (createAttributes.m_bLayeredWindowOpacityDefined && (createAttributes.m_nLayeredWindowOpacity != 255)) {
        //If XML did not explicitly set layered_window but opacity was set, a layered window is needed
        bLayeredWindow = true;
    }
    else if (createAttributes.m_bLayeredWindowAlphaDefined && (createAttributes.m_nLayeredWindowAlpha != 255)) {
        //If XML did not explicitly set layered_window but transparency was set, a layered window is needed
        bLayeredWindow = true;
    }

    //When using the system title bar, disable the layered window (except when explicitly set by the API before creation)
    if (!m_bLayeredWindowSetBeforeCreate &&
        createAttributes.m_bUseSystemCaptionDefined && createAttributes.m_bUseSystemCaption) {
        bLayeredWindow = false;
    }

    m_bIsLayeredWindow = bLayeredWindow;
    //The "set before creation" flag is cleared by InitNativeWindow after successful window creation, and the requested value is retained on creation failure
    if (bLayeredWindow) {
        m_createParam.m_dwExStyle |= WS_EX_LAYERED;
    }
    else {
        m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
    }

    if (createAttributes.m_bInitSizeDefined) {
        if (createAttributes.m_szInitSize.cx > 0) {
            m_createParam.m_nWidth = createAttributes.m_szInitSize.cx;
        }
        if (createAttributes.m_szInitSize.cy > 0) {
            m_createParam.m_nHeight = createAttributes.m_szInitSize.cy;
        }
    }
}

LRESULT NativeWindow_Windows::OnCreateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    bHandled = false;
    //Initialize
    InitNativeWindow();

    if (m_pOwner != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeCreateWndMsg(false, NativeMsg(uMsg, wParam, lParam), bHandled);
        if (windowFlag.expired()) {
            return 0;
        }
    }

    //Update the style of the maximize/minimize buttons
    UpdateMinMaxBoxStyle();

    if (m_createParam.m_bCenterWindow) {
        //Center the window after creation (the initial position set for the popup window does not take effect; it needs to be set after the window is created, without affecting the effect)
        CenterWindow();
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnInitDialogMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    //Initialize
    InitNativeWindow();

    if (m_pOwner != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeCreateWndMsg(true, NativeMsg(uMsg, wParam, lParam), bHandled);
        if (windowFlag.expired()) {
            return 0;
        }
    }

    //Update the style of the maximize/minimize buttons
    UpdateMinMaxBoxStyle();

    if (m_createParam.m_bCenterWindow) {
        //Center the window after creation (the initial position set for the popup window does not take effect; it needs to be set after the window is created, without affecting the effect)
        CenterWindow();
    }

    //Mark as already handled; no longer call the window default processing function
    bHandled = true;
    return TRUE;
}

void NativeWindow_Windows::InitNativeWindow()
{
    HWND hWnd = m_hWnd;
    if (!::IsWindow(hWnd)) {
        return;
    }

    //Check and update layered window attributes:
    //After window creation, use the window's actual style as the source of truth to keep internal state consistent with system state
    bool bChanged = false;
    SetLayeredWindowStyle(m_bIsLayeredWindow, bChanged);
    m_bIsLayeredWindow = (::GetWindowLong(m_hWnd, GWL_EXSTYLE) & WS_EX_LAYERED) != 0;
    m_bLayeredWindowSetBeforeCreate = false;

    //Initialize the window-related DC
    ASSERT(m_hDcPaint == nullptr);
    m_hDcPaint = ::GetDC(hWnd);

    //Register to accept Touch messages
    RegisterTouchWindowWrapper(hWnd, 0);

    if (!m_createParam.m_windowTitle.empty()) {
        StringConvert::DWindowText windowTitle = StringConvert::ToWindowText(m_createParam.m_windowTitle);
        ::SetWindowText(hWnd, windowTitle.c_str());
    }

    //Associate the drag-and-drop operation
    SetEnableDragDrop(IsEnableDragDrop());

    //Record the DPI scaling ratio of the window
    uint32_t uDPI = GetDpiForWnd(hWnd);
    if (uDPI != 0) {
        m_nWindowDpiScaleFactor = (uint32_t)::MulDiv((int32_t)uDPI, 100, 96);
    }
    else {
        m_nWindowDpiScaleFactor = 0;
    }
}

void NativeWindow_Windows::ClearNativeWindow()
{
    //After the window is destroyed, the drawing state is invalid
    m_bContentDirty = false;
    //Unregister the tablet message
    HWND hWnd = GetHWND();
    if (hWnd != nullptr) {
        UnregisterTouchWindowWrapper(hWnd);
    }
    //Unregister the hotkeys
    std::vector<int32_t> hotKeyIds = m_hotKeyIds;
    for (int32_t id : hotKeyIds) {
        UnregisterHotKey(id);
    }
    if (m_hDcPaint != nullptr) {
        ::ReleaseDC(m_hWnd, m_hDcPaint);
        m_hDcPaint = nullptr;
    }
    if (m_hImc != nullptr) {
        ::ImmAssociateContext(m_hWnd, m_hImc);
        m_hImc = nullptr;
    }
    if (m_pWindowDropTarget != nullptr) {
        m_pWindowDropTarget->UnregisterDragDrop();
        m_pWindowDropTarget->Release();
        m_pWindowDropTarget = nullptr;
    }
    m_hWnd = nullptr;

    //Window already destroyed: reset layered window state to avoid subsequent queries returning stale state
    m_bIsLayeredWindow = false;
    m_bLayeredWindowSetBeforeCreate = false;
}

HWND NativeWindow_Windows::GetHWND() const
{
    return m_hWnd;
}

void* NativeWindow_Windows::GetWindowHandle() const
{
    return m_hWnd;
}

bool NativeWindow_Windows::IsWindow() const
{
    return (m_hWnd != nullptr) && ::IsWindow(m_hWnd);
}

HMODULE NativeWindow_Windows::GetResModuleHandle() const
{
    HMODULE hResModule = (HMODULE)GlobalManager::Instance().GetPlatformData();
    if (hResModule == nullptr) {
        hResModule = ::GetModuleHandle(nullptr);
    }
    return hResModule;
}

HDC NativeWindow_Windows::GetPaintDC() const
{
    return m_hDcPaint;
}

void NativeWindow_Windows::CloseWnd(int32_t nRet)
{
    StopSysMenuTimer();
    m_bCloseing = true;
    if (!::IsWindow(m_hWnd)) {
        return;
    }
    ::PostMessage(m_hWnd, WM_CLOSE, (WPARAM)nRet, 0L);
}

void NativeWindow_Windows::Close()
{
    StopSysMenuTimer();
    m_bCloseing = true;
    if (!::IsWindow(m_hWnd)) {
        return;
    }
    ::SendMessage(m_hWnd, WM_CLOSE, 0L, 0L);
}

bool NativeWindow_Windows::IsClosingWnd() const
{
    return m_bCloseing;
}

int32_t NativeWindow_Windows::GetCloseParam() const
{
    return m_closeParam;
}

bool NativeWindow_Windows::SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw)
{
    if (bIsLayeredWindow && IsChildWindow() && !::IsWindows8OrGreater()) {
        //On Windows 7 and earlier, only top-level windows support WS_EX_LAYERED; setting this style on child windows has no effect.
        //If internal state is updated anyway, the system window style and internal state become inconsistent, causing the IsLayeredWindow() assertion to fail,
        //and the drawing flow would treat it as a layered window (unable to draw onto the window), so reject this request directly here.
        return false;
    }

    if (!IsWindow()) {
        //Window not yet created: record the requested value and sync it to window creation parameters, taking precedence over XML configuration at creation
        m_bLayeredWindowSetBeforeCreate = true;
        m_bIsLayeredWindow = bIsLayeredWindow;
        if (bIsLayeredWindow) {
            m_createParam.m_dwExStyle |= WS_EX_LAYERED;
        }
        else {
            m_createParam.m_dwExStyle &= ~WS_EX_LAYERED;
        }
        return true;
    }

    bool bChanged = false;
    if (!SetLayeredWindowStyle(bIsLayeredWindow, bChanged)) {
        //Style setting failed: do not update internal state, keeping it consistent with the system window style
        return false;
    }
    m_bIsLayeredWindow = bIsLayeredWindow;
    if (bIsLayeredWindow && bChanged && (m_nLayeredWindowOpacity != 255)) {
        //When re-enabling the layered window, the system has discarded previously set layered window attributes (opacity), so they must be restored
        ::SetLayeredWindowAttributes(m_hWnd, 0, m_nLayeredWindowOpacity, LWA_ALPHA);
    }
    if (bRedraw && bChanged) {
        // Force window redraw
        m_bContentDirty = true;        
        ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        ::RedrawWindow(m_hWnd, NULL, NULL, RDW_FRAME | RDW_INTERNALPAINT | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
    return true;
}

bool NativeWindow_Windows::SetLayeredWindowStyle(bool bIsLayeredWindow, bool& bChanged)
{
    bChanged = false;
    if (::IsWindow(m_hWnd)) {
        LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        LONG dwOldExStyle = dwExStyle;
        if (bIsLayeredWindow) {
            dwExStyle |= WS_EX_LAYERED;
        }
        else {
            dwExStyle &= ~WS_EX_LAYERED;
        }
        if (dwOldExStyle != dwExStyle) {
            bChanged = true;
            ::SetWindowLong(m_hWnd, GWL_EXSTYLE, dwExStyle);
            dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        }
        if (bIsLayeredWindow) {
            return (dwExStyle & WS_EX_LAYERED) ? true : false;
        }
        else {
            return (dwExStyle & WS_EX_LAYERED) ? false : true;
        }
    }
    return false;
}

bool NativeWindow_Windows::IsLayeredWindow() const
{
#if _DEBUG
    if (::IsWindow(m_hWnd)) {
        LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
        bool bIsLayeredWindow = (dwExStyle & WS_EX_LAYERED) ? true : false;
        ASSERT(bIsLayeredWindow == m_bIsLayeredWindow);
    }
#endif // _DEBUG
    return m_bIsLayeredWindow;
}

void NativeWindow_Windows::UpdateMinMaxBoxStyle() const
{
    //Update the style of the maximize/minimize buttons
    bool bMinimizeBox = false;
    bool bMaximizeBox = false;
    if (!IsUseSystemCaption() && (m_pOwner != nullptr) && m_pOwner->OnNativeHasMinMaxBox(bMinimizeBox, bMaximizeBox)) {
        UINT oldStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
        UINT newStyleValue = oldStyleValue;
        if (bMinimizeBox) {
            newStyleValue |= WS_MINIMIZEBOX;
        }
        else {
            newStyleValue &= ~WS_MINIMIZEBOX;
        }
        if (bMaximizeBox) {
            newStyleValue |= WS_MAXIMIZEBOX;
        }
        else {
            newStyleValue &= ~WS_MAXIMIZEBOX;
        }
        if (newStyleValue != oldStyleValue) {
            ::SetWindowLong(GetHWND(), GWL_STYLE, newStyleValue);
        }
    }
}

void NativeWindow_Windows::SetLayeredWindowAlpha(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return;
    }
    m_nLayeredWindowAlpha = static_cast<uint8_t>(nAlpha);
}

uint8_t NativeWindow_Windows::GetLayeredWindowAlpha() const
{
    return m_nLayeredWindowAlpha;
}

void NativeWindow_Windows::SetLayeredWindowOpacity(int32_t nAlpha)
{
    ASSERT(nAlpha >= 0 && nAlpha <= 255);
    if ((nAlpha < 0) || (nAlpha > 255)) {
        return;
    }
    const uint8_t nOpacity = static_cast<uint8_t>(nAlpha);
    bool bRet = false;
    if (nOpacity == 255) {
        //255 means opaque: this value is also meaningful for non-layered windows; update the cache directly
        m_nLayeredWindowOpacity = nOpacity;
        COLORREF crKey = 0;
        BYTE bAlpha = 0;
        DWORD dwFlags = LWA_ALPHA | LWA_COLORKEY;
        bool bAttributes = ::GetLayeredWindowAttributes(m_hWnd, &crKey, &bAlpha, &dwFlags) != FALSE;
        if (bAttributes) {
            bRet = ::SetLayeredWindowAttributes(m_hWnd, 0, nOpacity, LWA_ALPHA) != FALSE;
            ASSERT_UNUSED_VARIABLE(bRet);
        }
    }
    else {
        //Setting opacity requires the window to already be a layered window (the caller is responsible for setting the layered window)
        ASSERT(IsLayeredWindow());
        bRet = ::SetLayeredWindowAttributes(m_hWnd, 0, nOpacity, LWA_ALPHA) != FALSE;
        ASSERT_UNUSED_VARIABLE(bRet);
        if (bRet) {
            //Update the cache only when setting succeeds, avoiding queries returning values that did not actually take effect
            m_nLayeredWindowOpacity = nOpacity;
        }
    }
}

uint8_t NativeWindow_Windows::GetLayeredWindowOpacity() const
{
    return m_nLayeredWindowOpacity;
}

void NativeWindow_Windows::SetUseSystemCaption(bool bUseSystemCaption, bool bTrigerChangedCallback)
{
    ASSERT(!IsChildWindow());
    if (IsChildWindow() || (m_pOwner == nullptr)) {
        return;
    }
    //Record the state before setting: when the attribute value is unchanged, skip unnecessary actions such as redraw (style setting and callbacks still execute)
    const bool bOldUseSystemCaption = IsUseSystemCaption();
    m_bUseSystemCaption = bUseSystemCaption;
    const bool bCaptionChanged = (IsUseSystemCaption() != bOldUseSystemCaption);
    bool bChanged = false;

    //When using the system default title bar, the title bar style must be added
    if (IsWindow()) {
        UINT oldStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
        if (IsUseSystemCaption()) {
            //Enable system title bar
            UINT newStyleValue = oldStyleValue;
            if (oldStyleValue & WS_POPUP) {
                //Popup window
                newStyleValue |= (WS_CAPTION | WS_SYSMENU);
            }
            else {
                newStyleValue |= (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);                
            }
            if (newStyleValue != oldStyleValue) {
                ::SetWindowLong(GetHWND(), GWL_STYLE, newStyleValue);
                bChanged = true; 
            }
        }
        else {
            //Disable system title bar
            UpdateMinMaxBoxStyle();
        }
        
    }
    //Record layered window state: used only to determine whether a redraw is needed
    const bool bOldLayeredWindow = IsLayeredWindow();
    if (IsUseSystemCaption() && bOldLayeredWindow) {
        //System title bar and layered window are mutually exclusive: layered window attributes must be turned off here,
        //and must not be limited by the "explicitly set layered window attribute" flag, otherwise the mutual exclusion rule would fail
        SetLayeredWindow(false, false);
    }

    //Notify client callbacks first to modify the custom title bar state
    if (bTrigerChangedCallback) {
        std::weak_ptr<WeakFlag> ownerFlag = m_pOwner->GetWeakFlag();
        m_pOwner->OnNativeUseSystemCaptionBarChanged();
        if (ownerFlag.expired()) {
            return;
        }
    }

    //Force window redraw (needed when title bar state or layered window state changes)
    if ((bChanged || bCaptionChanged || (bOldLayeredWindow != IsLayeredWindow())) && ::IsWindow(m_hWnd)) {
        m_bContentDirty = true;
        ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);

        //Reactivate non-client area drawing for the window
        if (IsWindowForeground()) {
            KeepParentActive();
        }
        //Switching the title bar state changes the client area size, and callbacks may change control visibility (e.g. hiding a custom title bar);
        //force another redraw here to ensure the next draw re-lays out with the new client area size, avoiding the UI remaining in the old layout state
        m_bContentDirty = true;
        ::RedrawWindow(m_hWnd, NULL, NULL, RDW_FRAME | RDW_INTERNALPAINT | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
}

bool NativeWindow_Windows::IsUseSystemCaption() const
{
    return m_bUseSystemCaption;
}

bool NativeWindow_Windows::ShowWindow(ShowWindowCommands nCmdShow)
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    if (m_bFullscreen) {
        //Exit fullscreen first
        ExitFullscreen();
    }
    if (IsChildWindow()) {
        //Child window: only show and hide are supported
        if (nCmdShow != kSW_HIDE) {
            nCmdShow = kSW_SHOW;
        }
    }
    bool bRet = false;
    int nWindowCmdShow = SW_SHOWNORMAL;
    switch(nCmdShow)
    {
    case kSW_HIDE:
        nWindowCmdShow = SW_HIDE;
        break;
    case kSW_SHOW_NORMAL:
        nWindowCmdShow = SW_SHOWNORMAL;
        break;
    case kSW_SHOW_MINIMIZED:
        nWindowCmdShow = SW_SHOWMINIMIZED;
        break;
    case kSW_SHOW_MAXIMIZED:
        //On Windows, SW_MAXIMIZE does not depend on WS_MAXIMIZEBOX, and the maximized window state matches the actual state,
        //so there is no "request ignored by the window manager" issue as under SDL/X11; therefore no capability interception is done (unlike the SDL backend)
        nWindowCmdShow = SW_SHOWMAXIMIZED;
        break;
    case kSW_SHOW_NOACTIVATE:
        nWindowCmdShow = SW_SHOWNOACTIVATE;
        break;
    case kSW_SHOW:
        nWindowCmdShow = SW_SHOW;
        break;
    case kSW_MINIMIZE:
        nWindowCmdShow = SW_MINIMIZE;
        break;
    case kSW_SHOW_MIN_NOACTIVE:
        nWindowCmdShow = SW_SHOWMINNOACTIVE;
        break;
    case kSW_SHOW_NA:
        nWindowCmdShow = SW_SHOWNA;
        break;
    case kSW_RESTORE:
        nWindowCmdShow = SW_RESTORE;
        break;
    default:
        ASSERT(false);
        break;
    }
    bRet = ::ShowWindow(m_hWnd, nWindowCmdShow) != FALSE;
    if (IsWindowVisible()) {
        // Paint the first frame synchronously so the newly shown window does
        // not briefly expose the default white client surface.
        ::UpdateWindow(m_hWnd);
        if (m_bDwmStartupCloaked) {
            // Wait until DWM has accepted the first painted frame before
            // making the window visible to the compositor.
            ::DwmFlush();
            BOOL bCloak = FALSE;
            ::DwmSetWindowAttribute(m_hWnd, DWMWA_CLOAK, &bCloak, sizeof(bCloak));
            m_bDwmStartupCloaked = false;
        }
    }
    if (IsLayeredWindow() && IsWindowVisible()) {
        //For layered windows, drawing must be triggered manually; otherwise the window may not draw after creation
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return bRet;
}

void NativeWindow_Windows::ShowModalFake(NativeWindow_Windows* pParentWindow)
{
    ASSERT(::IsWindow(m_hWnd));
    if (IsChildWindow()) {
        return;
    }
    ASSERT((pParentWindow != nullptr) && (pParentWindow->GetHWND() != nullptr));
    if (pParentWindow != nullptr) {
        auto hOwnerWnd = GetWindowOwner();
        ASSERT(::IsWindow(hOwnerWnd));
        ASSERT_UNUSED_VARIABLE(hOwnerWnd == pParentWindow->GetHWND());
        if (pParentWindow != nullptr) {
            pParentWindow->EnableWindow(false);
        }
    }
    ShowWindow(kSW_SHOW_NORMAL);
    m_bFakeModal = true;
}

void NativeWindow_Windows::OnCloseModalFake(NativeWindow_Windows* pParentWindow)
{
    if (IsFakeModal()) {
        if (pParentWindow != nullptr) {
            pParentWindow->EnableWindow(true);
            pParentWindow->SetWindowFocus();
        }
        m_bFakeModal = false;
    }
    if (IsWindowFocused()) {
        SetOwnerWindowFocus();
    }
}

bool NativeWindow_Windows::IsFakeModal() const
{
    return m_bFakeModal;
}

bool NativeWindow_Windows::IsDoModal() const
{
    return m_bDoModal;
}

void NativeWindow_Windows::CenterWindow()
{
    if (!IsWindow()) {
        return;
    }
    ASSERT((::GetWindowLong(m_hWnd, GWL_STYLE) & WS_CHILD) == 0);
    HWND hCenterWindow = ::GetParent(m_hWnd);
    if (hCenterWindow == nullptr) {
        if ((m_hParentWnd != nullptr) && ::IsWindow(m_hParentWnd)) {
            hCenterWindow = m_hParentWnd;
        }
    }
    int32_t xPos = 0;
    int32_t yPos = 0;
    if (CalculateCenterWindowPos(hCenterWindow, xPos, yPos)) {
        ::SetWindowPos(m_hWnd, nullptr, xPos, yPos, -1, -1, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

bool NativeWindow_Windows::CalculateCenterWindowPos(HWND hCenterWindow, int32_t& xPos, int32_t& yPos) const
{
    if (!::IsWindow(hCenterWindow)) {
        hCenterWindow = nullptr;
    }
    //The width and height of the current window
    int32_t nWindowWidth = 0;
    int32_t nWindowHeight = 0;
    if (IsWindow()) {
        UiRect rcDlg;
        GetWindowRect(rcDlg);
        nWindowWidth = rcDlg.Width();
        nWindowHeight = rcDlg.Height();
    }
    else {
        if ((m_createParam.m_nWidth <= 0) || (m_createParam.m_nHeight <= 0)) {
            //The current window width is unknown, so it cannot be calculated
            return false;
        }
        nWindowWidth = m_createParam.m_nWidth;
        nWindowHeight = m_createParam.m_nHeight;
    }

    UiRect rcArea;
    UiRect rcCenter;
    UiRect rcMonitor;
    GetMonitorRect(hCenterWindow != nullptr ? hCenterWindow : GetHWND(), rcMonitor, rcArea);
    if (hCenterWindow == nullptr) {
        rcCenter = rcArea;
    }
    else if (::IsIconic(hCenterWindow)) {
        rcCenter = rcArea;
    }
    else {
        GetWindowRect(hCenterWindow, rcCenter);
    }

    //Leave a gap at the edge of the screen to avoid window snapping
    UINT dpi = 96;
    GetDpiForWindowWrapper(hCenterWindow != nullptr ? hCenterWindow : GetHWND(), dpi);
    const int32_t snapThreshold = MulDiv(3, dpi, 96);

    // Find dialog's upper left based on rcCenter
    int32_t xLeft = rcCenter.CenterX() - nWindowWidth / 2;
    int32_t yTop = rcCenter.CenterY() - nWindowHeight / 2;

    // The dialog is outside the screen, move it inside
    if (xLeft < rcArea.left) {
        xLeft = rcArea.left + snapThreshold;
    }
    else if (xLeft + nWindowWidth > rcArea.right) {
        xLeft = rcArea.right - nWindowWidth - snapThreshold;
    }
    if (yTop < rcArea.top) {
        yTop = rcArea.top + snapThreshold;
    }
    else if (yTop + nWindowHeight > rcArea.bottom) {
        yTop = rcArea.bottom - nWindowHeight - snapThreshold;
    }
    xPos = xLeft;
    yPos = yTop;
    return true;
}

void NativeWindow_Windows::SetWindowAlwaysOnTop(bool bOnTop)
{
    if (!IsWindow() || IsChildWindow()) {
        return;
    }
    if (bOnTop) {
        ::SetWindowPos(m_hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    else {
        ::SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

bool NativeWindow_Windows::IsWindowAlwaysOnTop() const
{
    if (!IsWindow()) {
        return false;
    }
    LONG dwExStyle = ::GetWindowLong(m_hWnd, GWL_EXSTYLE);
    return (dwExStyle & WS_EX_TOPMOST) ? true : false;
}

bool NativeWindow_Windows::SetWindowForeground()
{
    ASSERT(::IsWindow(m_hWnd));
    //Use a local handle: SetForegroundWindow dispatches activation messages synchronously, and the window may be destroyed during callbacks,
    //so the member variable m_hWnd must not be accessed afterward
    const HWND hWnd = m_hWnd;
    if (::GetForegroundWindow() != hWnd) {
        ::SetForegroundWindow(hWnd);
    }
    return ::GetForegroundWindow() == hWnd;
}

bool NativeWindow_Windows::IsWindowForeground() const
{
    return ::IsWindow(m_hWnd) && (m_hWnd == ::GetForegroundWindow());
}

bool NativeWindow_Windows::SetWindowFocus()
{
    ASSERT(::IsWindow(m_hWnd));
    //Use a local handle: SetFocus dispatches focus messages synchronously, and the window may be destroyed during callbacks,
    //so the member variable m_hWnd must not be accessed afterward
    const HWND hWnd = m_hWnd;
    if (::GetFocus() != hWnd) {
        ::SetFocus(hWnd);
    }
    return ::GetFocus() == hWnd;
}

bool NativeWindow_Windows::KillWindowFocus()
{
    ASSERT(::IsWindow(m_hWnd));
    //Use a local handle: SetFocus dispatches focus messages synchronously, and the window may be destroyed during callbacks,
    //so the member variable m_hWnd must not be accessed afterward
    const HWND hWnd = m_hWnd;
    if (::GetFocus() == hWnd) {
        ::SetFocus(nullptr);
    }
    return ::GetFocus() != hWnd;
}

bool NativeWindow_Windows::IsWindowFocused() const
{
    return ::IsWindow(m_hWnd) && (m_hWnd == ::GetFocus());
}

bool NativeWindow_Windows::IsWindowActive() const
{
    //GetActiveWindow() only queries the active window of the current thread, which fits the single-UI-thread scenario
    return ::IsWindow(m_hWnd) && (::GetActiveWindow() == m_hWnd);
}

bool NativeWindow_Windows::SetOwnerWindowFocus()
{
    HWND hwndParent = GetWindowOwner();
    if (hwndParent != nullptr) {
        ::SetFocus(hwndParent);
        return ::GetFocus() == hwndParent;
    }
    return false;
}

void NativeWindow_Windows::CheckSetWindowFocus()
{
    if (::GetFocus() != m_hWnd) {
        ::SetFocus(m_hWnd);
    }
}

bool NativeWindow_Windows::IsWindowNoActivate() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    return (::GetWindowLong(m_hWnd, GWL_EXSTYLE) & WS_EX_NOACTIVATE) != 0;
}

LRESULT NativeWindow_Windows::PostMsg(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    ASSERT(::IsWindow(m_hWnd));
    return ::PostMessage(m_hWnd, uMsg, wParam, lParam);
}

void NativeWindow_Windows::PostQuitMsg(int32_t nExitCode)
{
    ::PostQuitMessage(nExitCode);
}

bool NativeWindow_Windows::EnterFullscreen()
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    if (IsWindowMinimized() || IsChildWindow()) {
        //Minimized windows and child windows are not allowed to activate fullscreen
        return false;
    }
    if (m_bFullscreen) {
        return true;
    }
    m_bFullscreen = true;
    m_bFullscreenExiting = false;

    //Save the window style
    m_dwLastStyle = ::GetWindowLong(m_hWnd, GWL_STYLE);

    //Save the window size and position information
    m_rcLastWindowPlacement.length = sizeof(WINDOWPLACEMENT);
    ::GetWindowPlacement(m_hWnd, &m_rcLastWindowPlacement);

    UiRect rcMonitor;
    GetMonitorRect(rcMonitor);

    // Remove the title bar and border
    DWORD dwFullscreenStyle = (m_dwLastStyle | WS_VISIBLE | WS_POPUP | WS_MAXIMIZE) & ~WS_CAPTION & ~WS_BORDER & ~WS_THICKFRAME & ~WS_DLGFRAME;
    ::SetWindowLongPtr(m_hWnd, GWL_STYLE, dwFullscreenStyle);
    ::SetWindowPos(m_hWnd, nullptr, rcMonitor.left, rcMonitor.top, rcMonitor.Width(), rcMonitor.Height(), SWP_FRAMECHANGED); // Set the position and size
    
    m_pOwner->OnNativeWindowEnterFullscreen();
    return true;
}

bool NativeWindow_Windows::ExitFullscreen()
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    if (!m_bFullscreen) {
        return false;
    }
    if (m_bFullscreenExiting) {
        return false;
    }
    m_bFullscreenExiting = true; //Avoid repeatedly entering the exit process
    
    //Restore the window style
    if (m_dwLastStyle != 0) {
        ::SetWindowLong(m_hWnd, GWL_STYLE, m_dwLastStyle);
        m_dwLastStyle = 0;
    }

    //Restore the window position/size information
    ::SetWindowPlacement(m_hWnd, &m_rcLastWindowPlacement);

    m_bFullscreen = false;
    m_bFullscreenExiting = false;

    //Trigger the position and size change event
    ::SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOMOVE | SWP_FRAMECHANGED);

    m_pOwner->OnNativeWindowExitFullscreen();
    return true;
}

bool NativeWindow_Windows::IsWindowMaximized() const
{
    return ::IsWindow(m_hWnd) && ::IsZoomed(m_hWnd);
}

bool NativeWindow_Windows::IsWindowMaximizable() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    //Child windows (windows embedded in a parent window): cannot be maximized
    if (IsChildWindow()) {
        return false;
    }
    //Window style does not include WS_MAXIMIZEBOX: fixed-size window (not resizable), the system title bar's maximize button is disabled
    //(but ShowWindow(SW_MAXIMIZE) can still maximize the window normally, so the Windows backend does not intercept this request by capability)
    const LONG_PTR dwStyle = ::GetWindowLongPtr(m_hWnd, GWL_STYLE);
    return (dwStyle & WS_MAXIMIZEBOX) != 0;
}

bool NativeWindow_Windows::IsWindowFullscreenSupported() const
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }
    //Child windows (windows embedded in a parent window): cannot enter fullscreen
    if (IsChildWindow()) {
        return false;
    }
    //Fullscreen modifies window styles and fills the display; it does not depend on WS_MAXIMIZEBOX,
    //so fixed-size windows and popup windows (such as screen color pickers) can all enter fullscreen normally
    return true;
}

bool NativeWindow_Windows::IsWindowMinimized() const
{
    return ::IsWindow(m_hWnd) && ::IsIconic(m_hWnd);
}

bool NativeWindow_Windows::IsWindowFullscreen() const
{
    return m_bFullscreen;
}

void NativeWindow_Windows::SetNativeFullscreenEnabled(bool bEnabled)
{
    m_bNativeFullscreenEnabled = bEnabled;
}

bool NativeWindow_Windows::IsNativeFullscreenEnabled() const
{
    return m_bNativeFullscreenEnabled;
}

bool NativeWindow_Windows::EnableWindow(bool bEnable)
{
    return ::EnableWindow(m_hWnd, bEnable ? TRUE : false) != FALSE;
}

bool NativeWindow_Windows::IsWindowEnabled() const
{
    return ::IsWindow(m_hWnd) && ::IsWindowEnabled(m_hWnd) != FALSE;
}

bool NativeWindow_Windows::IsWindowVisible() const
{
    return ::IsWindow(m_hWnd) && ::IsWindowVisible(m_hWnd) != FALSE;
}

bool NativeWindow_Windows::SetWindowPos(const NativeWindow_Windows* pInsertAfterWindow,
                                        InsertAfterFlag insertAfterFlag,
                                        int32_t X, int32_t Y, int32_t cx, int32_t cy,
                                        uint32_t uFlags)
{
    ASSERT(::IsWindow(m_hWnd));
    HWND hWndInsertAfter = HWND_TOP;
    if (!(uFlags & kSWP_NOZORDER)) {
        if (pInsertAfterWindow != nullptr) {
            hWndInsertAfter = pInsertAfterWindow->GetHWND();
        }
        else {
            hWndInsertAfter = (HWND)insertAfterFlag;
        }
    }
    bool bOldVisible = ::IsWindowVisible(m_hWnd);
    bool bRet = ::SetWindowPos(m_hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags) != FALSE;
    if ((kSWP_SHOWWINDOW & uFlags) && !bOldVisible && IsLayeredWindow()) {
        //For layered windows, drawing must be triggered manually; otherwise the window may not draw after creation
        UiRect rcClient;
        GetClientRect(rcClient);
        Invalidate(rcClient);
    }
    return bRet;
}

bool NativeWindow_Windows::MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint)
{
    ASSERT(::IsWindow(m_hWnd));
    return ::MoveWindow(m_hWnd, X, Y, nWidth, nHeight, bRepaint ? TRUE : FALSE) != FALSE;
}

bool NativeWindow_Windows::SetWindowIcon(const FilePath& iconFilePath)
{
    if (SetWindowIconByIcoFile(iconFilePath)) {
        return true;
    }
    std::vector<uint8_t> fileData;
    bool bRet = FileUtil::ReadFileData(iconFilePath, fileData);
    ASSERT(bRet);
    if (bRet) {
        bRet = SetWindowIcon(fileData, iconFilePath.ToString());
    }
    return bRet;
}

bool NativeWindow_Windows::SetWindowIconByIcoFile(const FilePath& iconFilePath)
{
    if (!::IsWindow(m_hWnd)) {
        return false;
    }

    uint32_t uDpiScaleFactor = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    uint32_t uDpi = m_pOwner->OnNativeGetDpi().MulDiv(uDpiScaleFactor, 96u, 100u);

    //Large icon
    int32_t cxIcon = GetSystemMetricsForDpiWrapper(SM_CXICON, uDpi);
    int32_t cyIcon = GetSystemMetricsForDpiWrapper(SM_CYICON, uDpi);
    //Note: Use Win32 interfaces without the A/W suffix; paths are converted according to the build mode to the encoding expected by the interface
    StringConvert::DWindowText iconFilePathT = StringConvert::ToWindowText(iconFilePath.ToString());
    HICON hIcon = (HICON)::LoadImage(nullptr, iconFilePathT.c_str(), IMAGE_ICON, cxIcon, cyIcon, LR_DEFAULTCOLOR | LR_LOADFROMFILE | LR_SHARED);
    if (StringUtil::IsEqualNoCase(iconFilePath.GetFileExtension(), ".ico")) {
        ASSERT(hIcon != nullptr);
    }    
    if (hIcon != nullptr) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)hIcon);
    }
    else {
        return false;
    }

    //Small icon
    cxIcon = GetSystemMetricsForDpiWrapper(SM_CXSMICON, uDpi);
    cyIcon = GetSystemMetricsForDpiWrapper(SM_CYSMICON, uDpi);
    hIcon = (HICON)::LoadImage(nullptr, iconFilePathT.c_str(), IMAGE_ICON, cxIcon, cyIcon, LR_DEFAULTCOLOR | LR_LOADFROMFILE | LR_SHARED);
    if (StringUtil::IsEqualNoCase(iconFilePath.GetFileExtension(), ".ico")) {
        ASSERT(hIcon != nullptr);
    }
    if (hIcon != nullptr) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)hIcon);
    }
    else {
        return false;
    }
    return true;
}

bool NativeWindow_Windows::SetWindowIcon(const std::vector<uint8_t>& iconFileData, const std::string& iconFileName)
{
    uint32_t uDpiScaleFactor = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    HICON hSmallIcon = nullptr;
    HICON hBigIcon = nullptr;
    if (CreateIconsFromData(iconFileData, iconFileName, uDpiScaleFactor, &hSmallIcon, &hBigIcon)) {
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_BIG, (LPARAM)hBigIcon);
        ::PostMessage(m_hWnd, WM_SETICON, (WPARAM)ICON_SMALL, (LPARAM)hSmallIcon);
        return true;
    }
    return false;
}

void NativeWindow_Windows::SetText(const std::string& strText)
{
    ASSERT(::IsWindow(m_hWnd));
    //Note: Use Win32 interfaces without the A/W suffix; strings are converted according to the build mode to the encoding expected by the interface:
    //In Unicode builds the interface is the W version and strings are UTF-16; in non-Unicode builds the interface is the A version and strings use local ANSI encoding
    ::SetWindowText(m_hWnd, StringConvert::ToWindowText(strText).c_str());
}

std::string NativeWindow_Windows::GetText() const
{
    ASSERT(::IsWindow(m_hWnd));
    std::string text;
    int nLen = ::GetWindowTextLength(m_hWnd);
    if (nLen > 0) {
        std::vector<StringConvert::DWindowText::value_type> szText;
        szText.resize((size_t)nLen + 2);
        memset(szText.data(), 0, szText.size() * sizeof(StringConvert::DWindowText::value_type));
        ::GetWindowText(m_hWnd, szText.data(), (int)szText.size() - 1);
        text = StringConvert::FromWindowText(szText.data());
    }
    return text;
}

void NativeWindow_Windows::SetWindowMaximumSize(const UiSize& szMaxWindow)
{
    m_szMaxWindow = szMaxWindow;
    if (m_szMaxWindow.cx < 0) {
        m_szMaxWindow.cx = 0;
    }
    if (m_szMaxWindow.cy < 0) {
        m_szMaxWindow.cy = 0;
    }
}

const UiSize& NativeWindow_Windows::GetWindowMaximumSize() const
{
    return m_szMaxWindow;
}

void NativeWindow_Windows::SetWindowMinimumSize(const UiSize& szMinWindow)
{
    m_szMinWindow = szMinWindow;
    if (m_szMinWindow.cx < 0) {
        m_szMinWindow.cx = 0;
    }
    if (m_szMinWindow.cy < 0) {
        m_szMinWindow.cy = 0;
    }
}

const UiSize& NativeWindow_Windows::GetWindowMinimumSize() const
{
    return m_szMinWindow;
}

void NativeWindow_Windows::SetCapture()
{
    if (::GetCapture() != m_hWnd) {
        ::SetCapture(m_hWnd);
    }
}

void NativeWindow_Windows::ReleaseCapture()
{
    if (::GetCapture() == m_hWnd) {
        ::ReleaseCapture();
    }
}

bool NativeWindow_Windows::IsCaptured() const
{
    return ::GetCapture() == m_hWnd;
}

bool NativeWindow_Windows::SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRoundRectRgn(rcWnd, rx, ry, bRedraw);
    }
    return false;
}

bool NativeWindow_Windows::SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        return pRender->SetWindowRectRgn(rcWnd, bRedraw);
    }
    return false;
}

void NativeWindow_Windows::ClearWindowRgn(bool bRedraw)
{
    IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
    if (!IsChildWindow()) {
        ASSERT(pRender != nullptr);
    }
    if (pRender != nullptr) {
        pRender->ClearWindowRgn(bRedraw);
    }
}

void NativeWindow_Windows::Invalidate(const UiRect& rcItem)
{
    if (m_hWnd == nullptr) {
        return;
    }
    //The UI content has changed and needs to be redrawn (not merely re-submitting the back buffer)
    m_bContentDirty = true;
    RECT rc = { rcItem.left, rcItem.top, rcItem.right, rcItem.bottom };
    ::InvalidateRect(m_hWnd, &rc, FALSE);
    // Invalidating a layered window will not trigger a WM_PAINT message,
    // thus we have to post WM_PAINT by ourselves.
    if (IsLayeredWindow()) {
        ::PostMessage(m_hWnd, WM_PAINT, 0, 0);
    }
}

bool NativeWindow_Windows::UpdateWindow() const
{
    bool bRet = false;
    if ((m_hWnd != nullptr) && ::IsWindow(m_hWnd)) {
        bRet = ::UpdateWindow(m_hWnd) != FALSE;
    }
    return bRet;
}

/** The helper class for drawing
*/
class NativeWindowRenderPaint:
    public IRenderPaint
{
public:
    NativeWindow_Windows* m_pNativeWindow = nullptr;
    INativeWindow* m_pOwner = nullptr;
    NativeMsg m_nativeMsg;
    bool m_bHandled = false;
    bool m_bPresentOnly = false;

public:
    /** Complete the drawing through the callback interface
    * @param [in] rcPaint The area to be drawn (client area coordinates)
    */
    virtual bool DoPaint(const UiRect& rcPaint) override
    {
        if (m_pOwner != nullptr) {
            NativeMsg nativeMsg = NativeMsg(WM_PAINT, (WPARAM)m_pNativeWindow->GetHWND(), 0);
            m_pOwner->OnNativePaintMsg(rcPaint, nativeMsg, m_bHandled);
            return true;
        }
        return false;
    }

    /** Whether only the back buffer contents need to be re-submitted (without redrawing the UI)
    */
    virtual bool IsPresentOnly() const override
    {
        return m_bPresentOnly;
    }

    /** Callback interface to get the current window's transparency value
    */
    virtual uint8_t GetLayeredWindowAlpha() override
    {
        return m_pNativeWindow->GetLayeredWindowAlpha();
    }

    /** Get the area that the UI needs to draw, to achieve partial drawing
    * @param [out] rcUpdate Returns the rectangular range of the area to be drawn
    * @return Returns true if partial drawing is supported; returns false if partial drawing is not supported
    */
    virtual bool GetUpdateRect(UiRect& rcUpdate) const override
    {
        RECT rectUpdate = { 0, };
        if (::GetUpdateRect(m_pNativeWindow->GetHWND(), &rectUpdate, FALSE)) {
            rcUpdate.left = rectUpdate.left;
            rcUpdate.top = rectUpdate.top;
            rcUpdate.right = rectUpdate.right;
            rcUpdate.bottom = rectUpdate.bottom;
        }
        else {
            rcUpdate.Clear();
        }
        return !rcUpdate.IsEmpty();
    }

    /** Get the list of regions in the UI that need to be drawn (multiple disjoint dirty rectangles) for finer partial drawing
    * @param [out] rcUpdateList Returns the list of rectangles to draw (client area coordinates)
    * @return Returns true if partial drawing is supported, false if not
    */
    virtual bool GetUpdateRects(std::vector<UiRect>& rcUpdateList) const override
    {
        rcUpdateList.clear();
        HWND hWnd = m_pNativeWindow->GetHWND();
        if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
            return false;
        }
        HRGN hRgn = ::CreateRectRgn(0, 0, 0, 0);
        if (hRgn == nullptr) {
            return false;
        }
        bool bRet = false;
        if (::GetUpdateRgn(hWnd, hRgn, FALSE) != ERROR) {
            //Get the rectangle list of the region
            DWORD dwSize = ::GetRegionData(hRgn, 0, nullptr);
            if (dwSize > 0) {
                std::vector<uint8_t> regionData(dwSize);
                LPRGNDATA pRgnData = (LPRGNDATA)regionData.data();
                if (::GetRegionData(hRgn, dwSize, pRgnData) > 0) {
                    const RECT* pRects = (const RECT*)(pRgnData->Buffer);
                    const DWORD nRectCount = pRgnData->rdh.nCount;
                    //Upper limit on dirty rectangle count; degenerate to a single rectangle when exceeded (to avoid excessive per-control drawing check overhead)
                    const DWORD kMaxUpdateRects = 12;
                    if (nRectCount <= kMaxUpdateRects) {
                        rcUpdateList.reserve(nRectCount);
                        for (DWORD i = 0; i < nRectCount; ++i) {
                            UiRect rcUpdate(pRects[i].left, pRects[i].top, pRects[i].right, pRects[i].bottom);
                            if (!rcUpdate.IsEmpty()) {
                                rcUpdateList.push_back(rcUpdate);
                            }
                        }
                    }
                }
            }
            if (rcUpdateList.empty()) {
                //Degenerate handling: use the union bounding box of the update region
                UiRect rcUpdate;
                if (GetUpdateRect(rcUpdate)) {
                    rcUpdateList.push_back(rcUpdate);
                }
            }
            bRet = !rcUpdateList.empty();
        }
        ::DeleteObject(hRgn);
        return bRet;
    }
};

LRESULT NativeWindow_Windows::OnPaintMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    //Callback to prepare the drawing function
    LRESULT lResult = 0;
    bHandled = false;
    bool bPaint = m_pOwner->OnNativePreparePaint();
    RECT rectUpdate = { 0, };
    if (!::GetUpdateRect(m_hWnd, &rectUpdate, FALSE)) {
        bPaint = false;
    }
    if (bPaint) {
        if (IsChildWindow()) {
            //Child window mode: drawing is completely handled by the application layer
            if (m_pOwner != nullptr) {
                UiRect rcPaint(rectUpdate.left, rectUpdate.top, rectUpdate.right, rectUpdate.bottom);
                NativeMsg nativeMsg = NativeMsg(WM_PAINT, (WPARAM)m_hWnd, 0);
                //The application layer is responsible for drawing: clear the content-changed flag first; if new changes occur during drawing, the flag will be set again
                m_bContentDirty = false;
                m_pOwner->OnNativePaintMsg(rcPaint, nativeMsg, bHandled);
                bPaint = true;
            }
        }
        else {
            //Normal mode: the internal code manages the drawing flow
            IRenderWindow* pRender = m_pOwner->OnNativeGetRender();
            ASSERT(pRender != nullptr);
            if (pRender != nullptr) {
                NativeWindowRenderPaint renderPaint;
                renderPaint.m_pNativeWindow = this;
                renderPaint.m_pOwner = m_pOwner;
                renderPaint.m_nativeMsg = NativeMsg(uMsg, wParam, lParam);
                renderPaint.m_bHandled = bHandled;
                //Record the content-changed flag before this draw and clear it before drawing:
                //If content changes occur again during drawing (e.g. control position adjustments), the flag is set again and must not be cleared when a later draw succeeds
                const bool bContentDirty = m_bContentDirty;
                m_bContentDirty = false;
                //When there is no content change (e.g. window exposure, occlusion recovery) and the back buffer contents are complete and valid,
                //only re-submit the back buffer without redrawing the UI
                renderPaint.m_bPresentOnly = CanPresentBackBufferOnly(pRender->IsBackBufferValid(), bContentDirty, false);
                bPaint = pRender->PaintAndSwapBuffers(&renderPaint);
                bHandled = renderPaint.m_bHandled;
                if (!bPaint) {
                    //Draw failed: keep the content-changed flag so it will be drawn again next time
                    m_bContentDirty = m_bContentDirty || bContentDirty;
                }
            }
            else {
                //Unable to obtain a render object: end drawing to avoid spinning on WM_PAINT
                bPaint = false;
            }
        }
    }
    if (!bPaint) {
        PAINTSTRUCT ps = { 0, };
        ::BeginPaint(m_hWnd, &ps);
        ::EndPaint(m_hWnd, &ps);
    }
    return lResult;
}

void NativeWindow_Windows::KeepParentActive()
{
    HWND hWndParent = GetHWND();
    if (::IsWindow(hWndParent)) {
        while (::GetParent(hWndParent) != nullptr) {
            hWndParent = ::GetParent(hWndParent);
        }
    }
    if (::IsWindow(hWndParent)) {
        ::SendMessage(hWndParent, WM_NCACTIVATE, TRUE, 0L);
    }
}

void NativeWindow_Windows::GetClientRect(UiRect& rcClient) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetClientRect(m_hWnd, &rc);
    rcClient = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::GetWindowRect(UiRect& rcWindow) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetWindowRect(m_hWnd, &rc);
    rcWindow = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::GetWindowRect(HWND hWnd, UiRect& rcWindow) const
{
    RECT rc = { 0, 0, 0, 0 };
    ::GetWindowRect(hWnd, &rc);
    rcWindow = UiRect(rc.left, rc.top, rc.right, rc.bottom);
}

void NativeWindow_Windows::ScreenToClient(UiPoint& pt) const
{
    POINT ptClient = { pt.x, pt.y };
    ::ScreenToClient(m_hWnd, &ptClient);
    pt = UiPoint(ptClient.x, ptClient.y);
}

void NativeWindow_Windows::ClientToScreen(UiPoint& pt) const
{
    POINT ptClient = { pt.x, pt.y };
    ::ClientToScreen(m_hWnd, &ptClient);
    pt = UiPoint(ptClient.x, ptClient.y);
}

void NativeWindow_Windows::GetCursorPos(UiPoint& pt) const
{
    POINT ptPos;
    ::GetCursorPos(&ptPos);
    pt = { ptPos.x, ptPos.y };
}

bool NativeWindow_Windows::GetMonitorRect(UiRect& rcMonitor) const
{
    UiRect rcWork;
    return GetMonitorRect(m_hWnd, rcMonitor, rcWork);
}

bool NativeWindow_Windows::GetMonitorRect(HWND hWnd, UiRect& rcMonitor, UiRect& rcWork) const
{
    rcMonitor.Clear();
    rcWork.Clear();
    HMONITOR hMonitor = nullptr;
    if (::IsWindow(hWnd)) {
        hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    }
    else {
        hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTOPRIMARY);
    }
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        rcMonitor = UiRect(oMonitor.rcMonitor.left, oMonitor.rcMonitor.top,
                           oMonitor.rcMonitor.right, oMonitor.rcMonitor.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetMonitorWorkRect failed!");
        return false;
    }
}

bool NativeWindow_Windows::GetMonitorWorkRect(UiRect& rcWork) const
{
    UiRect rcMonitor;
    return GetMonitorRect(m_hWnd, rcMonitor, rcWork);
}

bool NativeWindow_Windows::GetPrimaryMonitorWorkRect(UiRect& rcWork)
{
    rcWork.Clear();
    HMONITOR hMonitor = ::MonitorFromPoint({ INT32_MIN, INT32_MIN }, MONITOR_DEFAULTTOPRIMARY);
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetPrimaryMonitorWorkRect failed!");
        return false;
    }
}

bool NativeWindow_Windows::GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const
{
    rcWork.Clear();
    HMONITOR hMonitor = ::MonitorFromPoint({ pt.x, pt.y }, MONITOR_DEFAULTTONEAREST);
    if (hMonitor == nullptr) {
        return false;
    }
    MONITORINFO oMonitor = { 0, };
    oMonitor.cbSize = sizeof(oMonitor);
    if (::GetMonitorInfo(hMonitor, &oMonitor)) {
        rcWork = UiRect(oMonitor.rcWork.left, oMonitor.rcWork.top,
                        oMonitor.rcWork.right, oMonitor.rcWork.bottom);
        return true;
    }
    else {
        ASSERT(!"NativeWindow_Windows::GetMonitorWorkRect failed!");
        return false;
    }
}

const UiPoint& NativeWindow_Windows::GetLastMousePos() const
{
    return m_ptLastMousePos;
}

void NativeWindow_Windows::SetLastMousePos(const UiPoint& pt)
{
    m_ptLastMousePos = pt;
}

bool NativeWindow_Windows::GetModifiers(UINT message, WPARAM wParam, LPARAM lParam, uint32_t& modifierKey) const
{
    //Logic changes need to be synchronized with the function: Window::IsKeyDown
    bool bRet = true;
    modifierKey = ModifierKey::kNone;
    switch (message) {
    case WM_SYSCHAR:
    case WM_CHAR:
        if (0 == (lParam & (1 << 30))) {
            modifierKey |= ModifierKey::kFirstPress;
        }
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        break;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (0 == (lParam & (1 << 30))) {
            modifierKey |= ModifierKey::kFirstPress;
        }
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        //Shift / Control are not reliably encoded in the lParam of WM_KEYDOWN,
        //so GetKeyState must be used to query the live key state; otherwise the modifier bits of
        //combinations such as Shift+Arrow or Ctrl+Arrow would always be 0.
        if (::GetKeyState(VK_SHIFT) & 0x8000) {
            modifierKey |= ModifierKey::kShift;
        }
        if (::GetKeyState(VK_CONTROL) & 0x8000) {
            modifierKey |= ModifierKey::kControl;
        }
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (lParam & (1 << 29)) {
            modifierKey |= ModifierKey::kAlt;
        }
        break;
    case WM_MOUSEWHEEL:
        {
            WORD fwKeys = GET_KEYSTATE_WPARAM(wParam);
            if (fwKeys & MK_CONTROL) {
                modifierKey |= ModifierKey::kControl;
            }
            if (fwKeys & MK_SHIFT) {
                modifierKey |= ModifierKey::kShift;
            }
        }
        break;
    case WM_MOUSEHOVER:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
    case WM_XBUTTONDBLCLK:
        if (wParam & MK_CONTROL) {
            modifierKey |= ModifierKey::kControl;
        }
        if (wParam & MK_SHIFT) {
            modifierKey |= ModifierKey::kShift;
        }
        break;
    case WM_HOTKEY:
        {
            uint16_t nMod = (uint16_t)LOWORD(lParam);
            if (nMod & MOD_ALT) {
                modifierKey |= ModifierKey::kAlt;
            }
            if (nMod & MOD_CONTROL) {
                modifierKey |= ModifierKey::kControl;
            }
            if (nMod & MOD_SHIFT) {
                modifierKey |= ModifierKey::kShift;
            }
            if (nMod & MOD_WIN) {
                modifierKey |= ModifierKey::kWin;
            }
        }
        break;
    default:
        bRet = false;
        break;
    }
    if ((message == WM_SYSCHAR) || (message == WM_SYSKEYDOWN) || (message == WM_SYSKEYUP)) {
        modifierKey |= ModifierKey::kIsSystemKey;
    }
    ASSERT(bRet);
    return bRet;
}


int32_t NativeWindow_Windows::SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    ASSERT(IsWindow());
    return (int32_t)::SendMessage(GetHWND(), WM_SETHOTKEY, MAKEWORD(wVirtualKeyCode, wModifiers), 0);
}

bool NativeWindow_Windows::GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const
{
    ASSERT(IsWindow());
    DWORD dw = (DWORD)::SendMessage(GetHWND(), HKM_GETHOTKEY, 0, 0L);
    wVirtualKeyCode = LOBYTE(LOWORD(dw));
    wModifiers = HIBYTE(LOWORD(dw));
    return dw != 0;
}

bool NativeWindow_Windows::RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id)
{
    ASSERT(IsWindow());
    if (wVirtualKeyCode != 0) {
        UINT fsModifiers = 0;
        if (wModifiers & HOTKEYF_ALT)     fsModifiers |= MOD_ALT;
        if (wModifiers & HOTKEYF_CONTROL) fsModifiers |= MOD_CONTROL;
        if (wModifiers & HOTKEYF_SHIFT)   fsModifiers |= MOD_SHIFT;
        if (wModifiers & HOTKEYF_EXT)     fsModifiers |= MOD_WIN;

#ifndef MOD_NOREPEAT
        if (::IsWindows7OrGreater()) {
            fsModifiers |= 0x4000;
        }
#else
        fsModifiers |= MOD_NOREPEAT;
#endif

        LRESULT lResult = ::RegisterHotKey(this->GetHWND(), id, fsModifiers, wVirtualKeyCode);
        ASSERT(lResult != 0);
        if (lResult != 0) {
            auto iter = std::find(m_hotKeyIds.begin(), m_hotKeyIds.end(), id);
            if (iter != m_hotKeyIds.end()) {
                m_hotKeyIds.erase(iter);
            }
            m_hotKeyIds.push_back(id);
            return true;
        }
    }
    return false;
}

bool NativeWindow_Windows::UnregisterHotKey(int32_t id)
{
    ASSERT(IsWindow());
    auto iter = std::find(m_hotKeyIds.begin(), m_hotKeyIds.end(), id);
    if (iter != m_hotKeyIds.end()) {
        m_hotKeyIds.erase(iter);
    }
    return ::UnregisterHotKey(GetHWND(), id);
}

/** The property name of the window handle
*/
static const TCHAR* sPropName  = TEXT("DuiLibWindow");     // Property name (pointer validation)
static const TCHAR* sPropName2 = TEXT("DuiLibWindow2");    // Property name (process ID)

LRESULT CALLBACK NativeWindow_Windows::__WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    NativeWindow_Windows* pThis = nullptr;
    if (uMsg == WM_NCCREATE) {
        LPCREATESTRUCT lpcs = reinterpret_cast<LPCREATESTRUCT>(lParam);
        pThis = static_cast<NativeWindow_Windows*>(lpcs->lpCreateParams);
        if (pThis != nullptr) {
            pThis->m_hWnd = hWnd;
        }
        ::SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LPARAM>(pThis));
        ::SetProp(hWnd, sPropName, (HANDLE)pThis);
        ::SetProp(hWnd, sPropName2, (HANDLE)(size_t)::GetCurrentProcessId());
    }
    else {
        pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
        //Check whether they match
        ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
        if (pThis != nullptr) {
            ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
        }        
#endif
        if (uMsg == WM_NCDESTROY && pThis != nullptr) {            
            LRESULT lRes = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
            ::SetWindowLongPtr(pThis->m_hWnd, GWLP_USERDATA, 0L);
            ::SetProp(hWnd, sPropName, nullptr);
            ::SetProp(hWnd, sPropName2, nullptr);
            ASSERT(hWnd == pThis->GetHWND());
            pThis->OnFinalMessage();
            return lRes;
        }
    }

    if (pThis != nullptr) {
        ASSERT(hWnd == pThis->GetHWND());
        return pThis->WindowMessageProc(uMsg, wParam, lParam);
    }
    else {
        return ::DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}


INT_PTR CALLBACK NativeWindow_Windows::__DialogProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_INITDIALOG) {
        //This is the first message of the dialog
        NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(lParam);
        ASSERT(pThis != nullptr);
        if (pThis != nullptr) {
            ASSERT(pThis->m_hWnd == nullptr);
            pThis->m_hWnd = hWnd;            
            ::SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LPARAM>(pThis));
            ::SetProp(hWnd, sPropName, (HANDLE)pThis);
            ::SetProp(hWnd, sPropName2, (HANDLE)(size_t)::GetCurrentProcessId());

            ASSERT(pThis->m_pfnOldWndProc == nullptr);

            //Replace the window processing function of the dialog
            pThis->m_pfnOldWndProc = (WNDPROC)::GetWindowLongPtr(hWnd, GWLP_WNDPROC);
            ::SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LPARAM)(WNDPROC)NativeWindow_Windows::__DialogWndProc);

            //Dispatch this message
            pThis->WindowMessageProc(uMsg, wParam, lParam);
            ::SetFocus(hWnd);
            return TRUE;
        }
    }
    else if (uMsg == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
            //Check whether they match
            ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
            if (pThis != nullptr) {
                ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
            }
#endif
            ASSERT(pThis != nullptr);
            if (pThis != nullptr) {
                if (pThis->m_bCloseByEsc && (LOWORD(wParam) == IDCANCEL)) {
                    pThis->CloseWnd(kWindowCloseCancel);
                }
                else if (pThis->m_bCloseByEnter && (LOWORD(wParam) == IDOK)) {
                    pThis->CloseWnd(kWindowCloseOK);
                }
            }
            return TRUE;
        }
    }    
    return FALSE;
}

LRESULT CALLBACK NativeWindow_Windows::__DialogWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
#ifdef _DEBUG
    //Check whether they match
    ASSERT((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis);
    if (pThis != nullptr) {
        ASSERT(::GetProp(hWnd, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId());
    }
#endif
    ASSERT(pThis != nullptr);
    if (uMsg == WM_NCDESTROY && pThis != nullptr) {
        if (pThis->m_pfnOldWndProc != nullptr) {
            ::SetWindowLongPtr((hWnd), GWLP_WNDPROC, (LPARAM)(WNDPROC)(pThis->m_pfnOldWndProc));
            pThis->m_pfnOldWndProc = nullptr;
        }
        LRESULT lRes = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
        ::SetWindowLongPtr(pThis->m_hWnd, GWLP_USERDATA, 0L);
        ::SetProp(hWnd, sPropName, nullptr);
        ::SetProp(hWnd, sPropName2, nullptr);
        ASSERT(hWnd == pThis->GetHWND());
        pThis->OnFinalMessage();
        return lRes;
    }
    else if (pThis != nullptr) {
        ASSERT(hWnd == pThis->GetHWND());
        return pThis->WindowMessageProc(uMsg, wParam, lParam);
    }
    return ::DefDlgProc(hWnd, uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::WindowMessageProc(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    LRESULT lResult = 0;
    HWND hWnd = m_hWnd;
    INativeWindow* pOwner = m_pOwner;
    if (pOwner == nullptr) {
        lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
        return lResult;
    }
    //The lifecycle flag of the interface
    std::weak_ptr<WeakFlag> ownerFlag = pOwner->GetWeakFlag();

    //The message is first passed to the filter (all messages)
    bool bHandled = false;
    if (!bHandled && !ownerFlag.expired()) {
        lResult = pOwner->OnNativeWindowMessage(uMsg, wParam, lParam, bHandled);
    }

    if (m_bDoModal && (uMsg == WM_KEYDOWN) && (wParam == VK_ESCAPE)) {
        //Modal dialog: close when the ESC key is pressed
        CloseWnd(kWindowCloseCancel);
        return 0;
    }

    //Third priority: messages handled internally; after handling, they are no longer dispatched
    if (!bHandled && !ownerFlag.expired()) {
        lResult = ProcessInternalMessage(uMsg, wParam, lParam, bHandled);
    }

    //Fourth priority: internal processing functions; prioritize ensuring their own functions work correctly
    if (!bHandled && !ownerFlag.expired()) {
        lResult = ProcessWindowMessage(uMsg, wParam, lParam, bHandled);
    }

    const bool bWindowCloseMsg = (uMsg == WM_CLOSE) || ((uMsg == WM_SYSCOMMAND) && (GET_SC_WPARAM(wParam) == SC_CLOSE));
    bool bWindowClosed = false;
    if (!bHandled && bWindowCloseMsg && !ownerFlag.expired()) {
        //The window is about to close (before closing)
        StopSysMenuTimer();

        //Preserve the exit parameter of the window close
        if (uMsg == WM_CLOSE) {
            m_closeParam = (int32_t)wParam;
        }

        bWindowClosed = true;
        pOwner->OnNativePreCloseWindow();
    }
    else if (bHandled && bWindowCloseMsg && !ownerFlag.expired()) {
        //Restore the state before closing
        m_bCloseing = false;
        m_closeParam = kWindowCloseNormal;
    }

    //Fifth priority: the system default window function
    if (!bHandled && !ownerFlag.expired() && ::IsWindow(hWnd)) {
        if (bWindowClosed && m_bDoModal) {
            //Modal dialog
            ::EndDialog(hWnd, wParam);
            lResult = 0;
            bHandled = true;
        }
        else {
            lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
        }        
    }

    if (!bHandled && !ownerFlag.expired() && (uMsg == WM_DESTROY)) {
        //The window has been closed (after closing)
        pOwner->OnNativePostCloseWindow();
    }
    return lResult;
}

LRESULT NativeWindow_Windows::CallDefaultWindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (m_pfnOldWndProc != nullptr) {
        return ::CallWindowProc(m_pfnOldWndProc, m_hWnd, uMsg, wParam, lParam);
    }
    return ::DefWindowProc(m_hWnd, uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::ProcessInternalMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    LRESULT lResult = 0;
    bHandled = false;
    bool bInternalMsg = true;
    //Window object lifetime flag: callbacks may destroy the window while handling activation/focus messages
    const bool bHasOwner = (m_pOwner != nullptr);
    const std::weak_ptr<WeakFlag> ownerFlag = bHasOwner ? m_pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();
    switch (uMsg)
    {
    case WM_ACTIVATE:           lResult = OnActivateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCACTIVATE:         lResult = OnNcActivateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCCALCSIZE:         lResult = OnNcCalcSizeMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_NCHITTEST:          lResult = OnNcHitTestMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_GETMINMAXINFO:      lResult = OnGetMinMaxInfoMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_ERASEBKGND:         lResult = OnEraseBkGndMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_DISPLAYCHANGE:      lResult = OnDisplayChangedMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_DPICHANGED:         lResult = OnDpiChangedMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_WINDOWPOSCHANGING:  lResult = OnWindowPosChangingMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_NOTIFY:             lResult = OnNotifyMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_COMMAND:            lResult = OnCommandMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_CTLCOLOREDIT:       lResult = OnCtlColorMsgs(uMsg, wParam, lParam, bHandled); break;
    case WM_CTLCOLORSTATIC:     lResult = OnCtlColorMsgs(uMsg, wParam, lParam, bHandled); break;
    case WM_TOUCH:              lResult = OnTouchMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_POINTERDOWN:
    case WM_POINTERUP:
    case WM_POINTERUPDATE:
    case WM_POINTERLEAVE:
    case WM_POINTERWHEEL:
    case WM_POINTERCAPTURECHANGED:
        lResult = OnPointerMsgs(uMsg, wParam, lParam, bHandled);
        break;

    case WM_CREATE:     lResult = OnCreateMsg(uMsg, wParam, lParam, bHandled); break;
    case WM_INITDIALOG: lResult = OnInitDialogMsg(uMsg, wParam, lParam, bHandled); break;

    case WM_TIMER:
        {
            if (wParam == m_nSysMenuTimerId) {
                //The timer for the delayed display of the system menu is triggered
                ::KillTimer(m_hWnd, m_nSysMenuTimerId);
                m_nSysMenuTimerId = 0;

                POINT pt;
                ::GetCursorPos(&pt);
                ShowWindowSysMenu(m_hWnd, pt);
                bHandled = true;
            }
        }
        break;
    default:
        bInternalMsg = false;
        break;
    }//end of switch

    if (bInternalMsg && !bHandled) {
        if (bHasOwner && ownerFlag.expired()) {
            //The window was destroyed while processing the callback; do not call the default window procedure to avoid accessing freed objects
            return lResult;
        }
        //Call the window procedure and do not pass this message on
        bHandled = true;
        lResult = CallDefaultWindowProc(uMsg, wParam, lParam);
    }
    return lResult;
}

INativeWindow* NativeWindow_Windows::WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow)
{
    NativeWindow_Windows* pWindow = nullptr;
    HWND hWndPt = ::WindowFromPoint({ pt.x, pt.y });
    std::vector<HWND> hwndList;
    if (::IsWindow(hWndPt)) {
        hwndList.push_back(hWndPt);
        if (bIgnoreChildWindow) {
            //Get the parent window list
            HWND hParent = ::GetParent(hWndPt);
            while ((hParent != nullptr) && ::IsWindow(hParent)) {
                hwndList.push_back(hParent);
                hParent = ::GetParent(hParent);
            }
        }
    }

    for (HWND hWnd : hwndList) {
        if (hWnd == m_hWnd) {
            pWindow = this;
        }
        else {
            pWindow = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            if (pWindow != nullptr) {
                if (::GetProp(hWnd, sPropName2) != (HANDLE)(size_t)::GetCurrentProcessId()) {
                    //Validation failed: not a dui window
                    pWindow = nullptr;
                }
                else if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) != pWindow) {
                    //Validation failed: not a dui window
                    pWindow = nullptr;
                }
                else if (pWindow->m_hWnd != hWnd) {
                    pWindow = nullptr;
                }
            }
        }
        if (pWindow != nullptr) {
            break;
        }
    }
    INativeWindow* pNativeWindow = nullptr;
    if (pWindow != nullptr) {
        pNativeWindow = pWindow->m_pOwner;
    }
    return pNativeWindow;
}

LRESULT NativeWindow_Windows::OnActivateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_ACTIVATE);
    const bool bActive = (LOWORD(wParam) != WA_INACTIVE);
    //Continue default handling (preserve the system's original activation behavior)
    bHandled = false;
    if (m_pOwner == nullptr) {
        return 0;
    }
    //Window object lifetime flag: callbacks may destroy the window, after which no members may be accessed
    const std::weak_ptr<WeakFlag> ownerFlag = m_pOwner->GetWeakFlag();
    if (!bActive) {
        //Menu, combo box, popup, Toast and other popup windows are windows owned by this window (contained in the Owner chain):
        //when they become the foreground window, this window has only yielded foreground to its own child window and has not really "lost activation";
        //ignore this notification to avoid the main window title bar, borders, etc. wrongly switching to an inactive appearance.
        //Note: check both WM_ACTIVATE's lParam and GetForegroundWindow(); if either matches, treat it as a child window,
        //      to avoid misjudgment during activation when the foreground window has not been updated yet
        const HWND hActiveFromMsg = reinterpret_cast<HWND>(lParam);
        if (IsOwnedWindow(hActiveFromMsg) || IsOwnedWindow(::GetForegroundWindow())) {
            return 0;
        }
        //Real deactivation: notify windows in the Owner chain to synchronize activation state
        NotifyOwnerChainDeactivated();
        if (ownerFlag.expired()) {
            //The window was destroyed during the deactivation callback; m_pOwner must not be accessed
            return 0;
        }
    }
    return m_pOwner->OnNativeActivateMsg(bActive, NativeMsg(uMsg, wParam, lParam), bHandled);
}

LRESULT NativeWindow_Windows::OnNcActivateMsg(UINT uMsg, WPARAM wParam, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCACTIVATE);
    if (IsUseSystemCaption()) {
        bHandled = false;
        return 0;
    }

    LRESULT lResult = 0;
    if (IsWindowMinimized()) {
        bHandled = false;
    }
    else {
        bHandled = true;
        HWND hWnd = GetHWND();
        if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
            //Update the internal non-client active-state tracking without any
            //NC painting (lParam = -1 suppresses the repaint). With the custom
            //title bar the whole window is client area (WM_NCCALCSIZE returns
            //0), so there is nothing visible to paint; but swallowing this
            //message entirely leaves the internal state stale and DWM then
            //keeps rendering the inactive frame/shadow even when the window
            //has focus (the shadow stays light, like an unfocused window).
            ::DefWindowProc(hWnd, uMsg, wParam, (LPARAM)-1);
        }
        lResult = TRUE;
    }
    return lResult;
}

LRESULT NativeWindow_Windows::OnNcCalcSizeMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCCALCSIZE);
    if (IsUseSystemCaption()) {
        bHandled = false;
        return 0;
    }

    //Intercept this message so that the system does not process it
    bHandled = true;
    return 0;
}

/** Calculate the title bar rectangle in client area coordinates
* @param [in] rcClient Client area rectangle (shadow area already excluded)
* @param [in] rcCaption Title bar bounds (relative to the client area's top-left corner; bottom represents the title bar height)
* @return Title bar rectangle
*/
static UiRect GetCaptionRect(const UiRect& rcClient, const UiRect& rcCaption)
{
    UiRect rcCaptionRect;
    rcCaptionRect.left = rcClient.left + rcCaption.left;
    rcCaptionRect.right = rcClient.right - rcCaption.right;
    rcCaptionRect.top = rcClient.top + rcCaption.top;
    rcCaptionRect.bottom = rcClient.top + rcCaption.bottom;
    return rcCaptionRect;
}

/** Calculate the hit test result for window resizing
* @param [in] pt Mouse position (client area coordinates)
* @param [in] rcClient Client area rectangle (shadow area already excluded)
* @param [in] rcSizeBox Resize border bounds
* @param [out] nHitTest Hit test result (HTTOP/HTBOTTOM/HTLEFT/HTRIGHT and combinations)
* @return true if the resize border is hit, false if not
*/
static bool GetResizeHitTestResult(const UiPoint& pt, const UiRect& rcClient, const UiRect& rcSizeBox, LRESULT& nHitTest)
{
    //The shadow area is not part of the client area and does not participate in hit testing
    if (!rcClient.ContainsPt(pt)) {
        return false;
    }
    //Border hit area: the range within rcSizeBox inset from the client area edges; horizontal/vertical sides combine pairwise into four corners
    const bool bTop = pt.y < (rcClient.top + rcSizeBox.top);
    const bool bBottom = pt.y > (rcClient.bottom - rcSizeBox.bottom);
    const bool bLeft = pt.x < (rcClient.left + rcSizeBox.left);
    const bool bRight = pt.x > (rcClient.right - rcSizeBox.right);
    if (bTop && bLeft) {
        nHitTest = HTTOPLEFT;//Top-left corner of the window border
    }
    else if (bTop && bRight) {
        nHitTest = HTTOPRIGHT;//Top-right corner of the window border
    }
    else if (bBottom && bLeft) {
        nHitTest = HTBOTTOMLEFT;//Bottom-left corner of the window border
    }
    else if (bBottom && bRight) {
        nHitTest = HTBOTTOMRIGHT;//Bottom-right corner of the window border
    }
    else if (bTop) {
        nHitTest = HTTOP;//In the top horizontal border of the window
    }
    else if (bBottom) {
        nHitTest = HTBOTTOM;//In the bottom horizontal border of the window
    }
    else if (bLeft) {
        nHitTest = HTLEFT;//In the left border of the window
    }
    else if (bRight) {
        nHitTest = HTRIGHT;//In the right border of the window
    }
    else {
        return false;
    }
    return true;
}

LRESULT NativeWindow_Windows::OnNcHitTestMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NCHITTEST);
    if (IsUseSystemCaption()) {
        //When using the system title bar, no handling is needed; let the system handle it by default
        bHandled = false;
        return 0;
    }

    bHandled = true;
    //In fullscreen state, the entire window is within the work area
    if (IsWindowFullscreen()) {
        return HTCLIENT;
    }

    //Convert the mouse position (screen coordinates) to client area coordinates
    UiPoint pt;
    pt.x = GET_X_LPARAM(lParam);
    pt.y = GET_Y_LPARAM(lParam);
    ScreenToClient(pt);

    //Client area: exclude the shadow area
    UiRect rcClient;
    GetClientRect(rcClient);
    UiPadding rcCorner;
    m_pOwner->OnNativeGetShadowCorner(rcCorner);
    rcClient.Deflate(rcCorner);

    //1. Window resize borders (not resizable when maximized)
    if (!IsWindowMaximized()) {
        LRESULT nHitTest = HTCLIENT;
        if (GetResizeHitTestResult(pt, rcClient, m_pOwner->OnNativeGetSizeBox(), nHitTest)) {
            return nHitTest;
        }
    }

    //2. The shadow area is not an interactive area of the window (cannot drag, cannot double-click); uniformly return HTCLIENT
    if (!rcClient.ContainsPt(pt)) {
        return HTCLIENT;
    }

    //3. Title bar area
    UiRect rcCaption;
    m_pOwner->OnNativeGetCaptionRect(rcCaption);
    const UiRect rcCaptionRect = GetCaptionRect(rcClient, rcCaption);
    if (!rcCaptionRect.ContainsPt(pt)) {
        //Otherwise, in the work area
        return HTCLIENT;
    }

    //3.1 System menu area (e.g. clicking the window icon on the left of the title bar)
    UiRect sysMenuRect;
    m_pOwner->OnNativeGetSysMenuRect(sysMenuRect);
    sysMenuRect.Offset(rcClient.left, rcClient.top);
    sysMenuRect.Intersect(rcCaptionRect);
    if (!sysMenuRect.IsEmpty() && sysMenuRect.ContainsPt(pt)) {
        return HTSYSMENU;
    }

    //3.2 Maximize/restore button: shows the snap layout menu (requires system support)
    if (IsEnableSnapLayoutMenu() && m_pOwner->OnNativeIsPtInMaximizeRestoreButton(pt)) {
        return HTMAXBUTTON;
    }

    //3.3 Controls placed on the title bar (e.g. buttons) are treated as the work area
    if (m_pOwner->OnNativeIsPtInCaptionBarControl(pt)) {
        return HTCLIENT;
    }

    //3.4 The rest is the title bar, where the system handles dragging and double-click maximize/restore
    return HTCAPTION;
}

LRESULT NativeWindow_Windows::OnGetMinMaxInfoMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_GETMINMAXINFO);
    bHandled = false;
    LPMINMAXINFO lpMMI = (LPMINMAXINFO)lParam;
    UiRect rcWork;
    UiRect rcMonitor;
    GetMonitorRect(m_hWnd, rcMonitor, rcWork);
    rcWork.Offset(-rcMonitor.left, -rcMonitor.top);

    //When maximized, the maximum area of the current screen is set by default
    lpMMI->ptMaxPosition.x = rcWork.left;
    lpMMI->ptMaxPosition.y = rcWork.top;
    lpMMI->ptMaxSize.x = rcWork.Width();
    lpMMI->ptMaxSize.y = rcWork.Height();

    if (GetWindowMaximumSize().cx != 0) {
        lpMMI->ptMaxTrackSize.x = GetWindowMaximumSize().cx;
    }
    if (GetWindowMaximumSize().cy != 0) {
        lpMMI->ptMaxTrackSize.y = GetWindowMaximumSize().cy;
    }

    UiPadding rcShadow;
    m_pOwner->OnNativeGetShadowCorner(rcShadow);
    UiSize minSize = GetWindowMinimumSize();
    minSize.cx = std::max(minSize.cx, rcShadow.left + rcShadow.right + m_pOwner->OnNativeGetDpi().GetScaleInt(16));
    minSize.cy = std::max(minSize.cy, rcShadow.top + rcShadow.bottom + m_pOwner->OnNativeGetDpi().GetScaleInt(16));

    if (minSize.cx > 0) {
        lpMMI->ptMinTrackSize.x = minSize.cx;
    }
    if (minSize.cy > 0) {
        lpMMI->ptMinTrackSize.y = minSize.cy;
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnEraseBkGndMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_ERASEBKGND);
    bHandled = true;
    return 1;
}

LRESULT NativeWindow_Windows::OnDisplayChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_DISPLAYCHANGE);
    bHandled = false;
    // Parse the WM_DISPLAYCHANGE message parameters
    int32_t nColorDepth = (int)wParam;                  // Color depth (bits per pixel)
    int32_t nScreenWidth = LOWORD(lParam);              // Screen horizontal resolution (width)
    int32_t nScreenHeight = HIWORD(lParam);             // Screen vertical resolution (height)
    m_pOwner->OnNativeDisplayResolutionChangedMsg(nColorDepth, nScreenWidth, nScreenHeight);
    return 0;
}

LRESULT NativeWindow_Windows::OnDpiChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_DPICHANGED);
    bHandled = false;
    //After a DPI change, the UI needs to be redrawn
    m_bContentDirty = true;
    std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();

    //The display DPI of the window changes; trigger the DPI change event
    uint32_t nNewDPI = HIWORD(wParam);
    uint32_t nOldWindowDpiScaleFactor = m_nWindowDpiScaleFactor;
    m_nWindowDpiScaleFactor = DpiManager::MulDiv(nNewDPI, 100u, 96u);
    float fNewDisplayScale = (float)DpiManager::MulDiv(nNewDPI, 100u, 96u) / 100.0f;
    float fNewPixelDensity = 1.0f;

    UiRect rcNewWindow;
    const RECT* prcNewWindow = (RECT*)lParam;
    if (prcNewWindow != nullptr) {
        rcNewWindow.left = prcNewWindow->left;
        rcNewWindow.top = prcNewWindow->top;
        rcNewWindow.right = prcNewWindow->right;
        rcNewWindow.bottom = prcNewWindow->bottom;
    }
    bool bDisplayScaleChanged = false;
    uint32_t nOldDisplayScale = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor();
    m_pOwner->OnNativeProcessDisplayScaleChangedMsg(fNewDisplayScale, fNewPixelDensity);
    if (windowFlag.expired()) {
        return 0;
    }
    if (nOldDisplayScale != m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor()) {
        bDisplayScaleChanged = true;
        m_ptLastMousePos = m_pOwner->OnNativeGetDpi().GetScalePoint(m_ptLastMousePos, nOldDisplayScale);
    }
    //Update the position and size of the window
    if (!rcNewWindow.IsEmpty()) {
        uint32_t nNewDisplayScale = DpiManager::MulDiv(nNewDPI, 100u, 96u);
        if (!bDisplayScaleChanged && (nNewDisplayScale != 0) && (nOldWindowDpiScaleFactor != 0) && (nNewDisplayScale != nOldWindowDpiScaleFactor)) {
            //If the DPI change message is not handled, keep the original size (needs to be done asynchronously)
            UiRect rcWindow = rcNewWindow;            
            rcWindow.right = rcWindow.left + DpiManager::MulDiv((uint32_t)rcNewWindow.Width(), nOldWindowDpiScaleFactor, nNewDisplayScale);
            rcWindow.bottom = rcWindow.top + DpiManager::MulDiv((uint32_t)rcNewWindow.Height(), nOldWindowDpiScaleFactor, nNewDisplayScale);
            HWND hWnd = GetHWND();
            GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, [hWnd, rcWindow]() {
                    ::SetWindowPos(hWnd, nullptr,
                                   rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(),
                                   SWP_NOZORDER | SWP_NOACTIVATE);
                    return true;
                });
            bHandled = true;
        }
        else {
            SetWindowPos(nullptr, InsertAfterFlag::kHWND_DEFAULT,
                         rcNewWindow.left, rcNewWindow.top, rcNewWindow.Width(), rcNewWindow.Height(),
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        if (!windowFlag.expired()) {
            float fRealDisplayScale = m_pOwner->OnNativeGetDpi().GetDisplayScaleFactor() / 100.0f;
            m_pOwner->OnNativeDisplayScaleChangedMsg(fRealDisplayScale, fNewPixelDensity);
        }
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnWindowPosChangingMsg(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_WINDOWPOSCHANGING);
    bHandled = false;
    if (IsWindowMaximized()) {
        //Maximized state
        LPWINDOWPOS lpPos = (LPWINDOWPOS)lParam;
        if (lpPos->flags & SWP_FRAMECHANGED) // The first maximize, not the WINDOWPOSCHANGE triggered after maximizing
        {
            POINT pt = { 0, 0 };
            HMONITOR hMontorPrimary = ::MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
            HMONITOR hMonitorTo = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY);

            // First maximize the window, then minimize it, then restore; at this time, the HMONITOR obtained by MonitorFromWindow is inaccurate
            // If the position from GetWindowRect is incorrect (the position info obtained when minimized is -38000), use the position in the normal state to get the HMONITOR
            UiRect rc;
            GetWindowRect(rc);
            if (rc.left < -10000 && rc.top < -10000 && rc.bottom < -10000 && rc.right < -10000) {
                WINDOWPLACEMENT wp = { sizeof(WINDOWPLACEMENT) };
                ::GetWindowPlacement(m_hWnd, &wp);
                hMonitorTo = ::MonitorFromRect(&wp.rcNormalPosition, MONITOR_DEFAULTTOPRIMARY);
            }
            if (hMonitorTo != hMontorPrimary) {
                // Solve the problem that borderless windows are not maximized correctly on dual monitors (when the secondary monitor resolution is larger than the primary monitor)
                MONITORINFO  miTo;
                ZeroMemory(&miTo, sizeof(miTo));
                miTo.cbSize = sizeof(MONITORINFO);
                ::GetMonitorInfo(hMonitorTo, &miTo);

                lpPos->x = miTo.rcWork.left;
                lpPos->y = miTo.rcWork.top;
                lpPos->cx = miTo.rcWork.right - miTo.rcWork.left;
                lpPos->cy = miTo.rcWork.bottom - miTo.rcWork.top;
            }
        }
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnNotifyMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_NOTIFY);
    bHandled = false;
    LPNMHDR lpNMHDR = (LPNMHDR)lParam;
    if (lpNMHDR != nullptr) {
        bHandled = true;
        return ::SendMessage(lpNMHDR->hwndFrom, OCM__BASE + uMsg, wParam, lParam);
    }
    return 0;
}

LRESULT NativeWindow_Windows::OnCommandMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_COMMAND);
    bHandled = false;
    if (lParam == 0) {
        return 0;
    }
    HWND hWndChild = (HWND)lParam;
    bHandled = true;
    return ::SendMessage(hWndChild, OCM__BASE + uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::OnCtlColorMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORSTATIC);
    bHandled = false;
    // Refer To: http://msdn.microsoft.com/en-us/library/bb761691(v=vs.85).aspx
    // Read-only or disabled edit controls do not send the WM_CTLCOLOREDIT message; instead, they send the WM_CTLCOLORSTATIC message.
    if (lParam == 0) {
        return 0;
    }
    HWND hWndChild = (HWND)lParam;
    bHandled = true;
    return ::SendMessage(hWndChild, OCM__BASE + uMsg, wParam, lParam);
}

LRESULT NativeWindow_Windows::OnTouchMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE(uMsg == WM_TOUCH);
    LRESULT lResult = 0;
    bHandled = false;
    unsigned int nNumInputs = LOWORD(wParam);
    if (nNumInputs < 1) {
        nNumInputs = 1;
    }
    TOUCHINPUT* pInputs = new TOUCHINPUT[nNumInputs];
    // Only care about the first touch position
    if (!GetTouchInputInfoWrapper((HTOUCHINPUT)lParam, nNumInputs, pInputs, sizeof(TOUCHINPUT))) {
        delete[] pInputs;
        return lResult;
    }
    else {
        CloseTouchInputHandleWrapper((HTOUCHINPUT)lParam);
        if (pInputs[0].dwID == 0) {
            delete[] pInputs;
            return lResult;
        }
    }
    //Get the coordinates of the touch point and convert them to client area coordinates in the window
    UiPoint pt = { TOUCH_COORD_TO_PIXEL(pInputs[0].x) , TOUCH_COORD_TO_PIXEL(pInputs[0].y) };
    ScreenToClient(pt);

    DWORD dwFlags = pInputs[0].dwFlags;
    delete[] pInputs;
    pInputs = nullptr;

    if (dwFlags & TOUCHEVENTF_DOWN) {        
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, 0, NativeMsg(WM_LBUTTONDOWN, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
    }
    else if (dwFlags & TOUCHEVENTF_MOVE) {
        std::weak_ptr<WeakFlag> windowFlag = m_pOwner->GetWeakFlag();
        UiPoint lastMousePos = m_ptLastMousePos;
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, 0, false, NativeMsg(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        int wheelDelta = pt.y - lastMousePos.y;
        if ((wheelDelta != 0) && !windowFlag.expired()) {
            //Trigger the wheel function
            lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, 0, NativeMsg(WM_MOUSEWHEEL, MAKEWPARAM(0, wheelDelta), MAKELPARAM(pt.x, pt.y)), bHandled);
        }
    }
    else if (dwFlags & TOUCHEVENTF_UP) {
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, 0, NativeMsg(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
    }
    return lResult;
}

LRESULT NativeWindow_Windows::OnPointerMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    ASSERT_UNUSED_VARIABLE( uMsg == WM_POINTERDOWN ||
                            uMsg == WM_POINTERUP ||
                            uMsg == WM_POINTERUPDATE ||
                            uMsg == WM_POINTERLEAVE ||
                            uMsg == WM_POINTERCAPTURECHANGED ||
                            uMsg == WM_POINTERWHEEL);

    LRESULT lResult = 0;
    bHandled = false;
    // Only care about the first touch point
    if (!IS_POINTER_PRIMARY_WPARAM(wParam)) {
        bHandled = true;
        return lResult;
    }
    //Get the pointer position and convert the screen coordinates to window client area coordinates
    UiPoint pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    ScreenToClient(pt);
    switch (uMsg)
    {
    case WM_POINTERDOWN:
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, 0, NativeMsg(WM_LBUTTONDOWN, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERUPDATE:
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, 0, false, NativeMsg(WM_MOUSEMOVE, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERUP:
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, 0, NativeMsg(WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
        break;
    case WM_POINTERWHEEL:
    {
        int32_t wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, 0, NativeMsg(WM_MOUSEWHEEL, MAKEWPARAM(0, wheelDelta), MAKELPARAM(pt.x, pt.y)), bHandled);
        bHandled = true;
    }
    break;
    case WM_POINTERLEAVE:
        lResult = m_pOwner->OnNativeMouseLeaveMsg(NativeMsg(WM_MOUSELEAVE, 0, 0), bHandled);
        break;
    case WM_POINTERCAPTURECHANGED:
        lResult = m_pOwner->OnNativeCaptureChangedMsg(NativeMsg(WM_CAPTURECHANGED, 0, 0), bHandled);
        //If bHandled is not set, the program will convert it to a WM_BUTTON class message
        bHandled = true;
        break;
    default:
        break;
    }
    return 0;
}

void NativeWindow_Windows::CheckWindowSnap(HWND hWnd)
{
    if (::IsZoomed(hWnd) || ::IsIconic(hWnd) || IsChildWindow()) {
        //When maximized/minimized/child window, do not process
        return;
    }
    // Get the monitor information where the window is located
    HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { 0, };
    mi.cbSize = sizeof(MONITORINFO);
    ::GetMonitorInfo(hMonitor, &mi);

    // DPI adaptation
    UINT dpi = 96;
    GetDpiForWindowWrapper(hWnd, dpi);
    const int32_t snapThreshold = MulDiv(3, dpi, 96);

    // Get the actual coordinates of the window
    RECT rcWindow = { 0 };
    ::GetWindowRect(hWnd, &rcWindow);

    // Snap detection logic
    bool bLeftSnap = (std::abs(rcWindow.left - mi.rcWork.left) < snapThreshold);
    bool bRightSnap = (std::abs(rcWindow.right - mi.rcWork.right) < snapThreshold);
    bool bTopSnap = (std::abs(rcWindow.top - mi.rcWork.top) < snapThreshold);
    bool bBottomSnap = (std::abs(rcWindow.bottom - mi.rcWork.bottom) < snapThreshold);

    m_pOwner->OnNativeWindowPosSnapped(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
}

LRESULT NativeWindow_Windows::ProcessWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled)
{
    LRESULT lResult = 0;
    bHandled = false;
    switch (uMsg)
    {
    case WM_WINDOWPOSCHANGED:
    {
        CheckWindowSnap(m_hWnd);
        static bool bDragWindowContentsEnabled = IsDragWindowContentsEnabled(); //Read only once to avoid affecting performance
        if (!bDragWindowContentsEnabled) {
            // If the "Show window contents while dragging" option is not enabled, the WM_MOVE message will not be sent during window movement,
            // the entire window needs to be redrawn to avoid the problem of the window not drawing when it moves from outside the screen into the screen
            UiRect rc;
            GetClientRect(rc);
            Invalidate(rc);
        }
        lResult = m_pOwner->OnNativeWindowPosChangedMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SIZE:
    {
        //After the window size changes, the UI needs to be redrawn
        m_bContentDirty = true;
        WindowSizeType sizeType = static_cast<WindowSizeType>(wParam);
        UiSize newWindowSize;
        newWindowSize.cx = (int)(short)LOWORD(lParam);
        newWindowSize.cy = (int)(short)HIWORD(lParam);
        lResult = m_pOwner->OnNativeSizeMsg(sizeType, newWindowSize, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOVE:
    {
        UiPoint ptTopLeft;
        ptTopLeft.x = (int)(short)LOWORD(lParam);   // horizontal position 
        ptTopLeft.y = (int)(short)HIWORD(lParam);   // vertical position 
        lResult = m_pOwner->OnNativeMoveMsg(ptTopLeft, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SHOWWINDOW:
    {
        bool bShow = wParam != FALSE;
        lResult = m_pOwner->OnNativeShowWindowMsg(bShow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_PAINT:
    {
        lResult = OnPaintMsg(uMsg, wParam, lParam, bHandled);
        break;
    }
    case WM_MOUSEACTIVATE:
    {
        //Windows that do not steal focus (popups, overlays, etc., WS_EX_NOACTIVATE) do not activate themselves when clicked:
        //otherwise they would take keyboard focus away from the parent window, preventing continued typing in edit boxes while the popup is open,
        //and may cause the parent window to mistakenly think "focus moved to another window" and close the popup early
        if (IsWindowNoActivate()) {
            bHandled = true;
            lResult = MA_NOACTIVATE;
        }
        break;
    }
    case WM_SETFOCUS:
    {
        INativeWindow* pLostFocusWindow = nullptr;
        HWND hWnd = (HWND)wParam;
        if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            //Verify whether they are consistent
            if (pThis != nullptr) {
                if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis) {
                    pLostFocusWindow = pThis->m_pOwner;
                }
            }
        }
        lResult = m_pOwner->OnNativeSetFocusMsg(pLostFocusWindow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KILLFOCUS:
    {
        INativeWindow* pSetFocusWindow = nullptr;
        HWND hWnd = (HWND)wParam;
        if ((hWnd != nullptr) && ::IsWindow(hWnd)) {
            NativeWindow_Windows* pThis = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
            //Verify whether they are consistent
            if (pThis != nullptr) {
                if ((NativeWindow_Windows*)::GetProp(hWnd, sPropName) == pThis) {
                    pSetFocusWindow = pThis->m_pOwner;
                }
            }
        }
        lResult = m_pOwner->OnNativeKillFocusMsg(pSetFocusWindow, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_SETCONTEXT:
    {
        lResult = m_pOwner->OnNativeImeSetContextMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_STARTCOMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeStartCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_COMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_IME_ENDCOMPOSITION:
    {
        lResult = m_pOwner->OnNativeImeEndCompositionMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_SETCURSOR:
    {
        if (LOWORD(lParam) == HTCLIENT) {
            //Only handle setting the cursor of the client area
            lResult = m_pOwner->OnNativeSetCursorMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_CONTEXTMENU:
    {
        UiPoint pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if ((pt.x != -1) && (pt.y != -1)) {
            ScreenToClient(pt);
        }
        lResult = m_pOwner->OnNativeContextMenuMsg(pt, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeKeyDownMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeKeyUpMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
    {
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>(wParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeCharMsg(vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_HOTKEY:
    {
        int32_t hotkeyId = (int32_t)wParam;
        VirtualKeyCode vkCode = static_cast<VirtualKeyCode>((int32_t)(int16_t)HIWORD(lParam));
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeHotKeyMsg(hotkeyId, vkCode, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEWHEEL:
    {
        int32_t wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        ScreenToClient(pt);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseWheelMsg(wheelDelta, pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEMOVE:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMoveMsg(pt, modifierKey, false, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSEHOVER:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseHoverMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MOUSELEAVE:
    {
        lResult = m_pOwner->OnNativeMouseLeaveMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONDOWN:
    {
        m_bNCLButtonDownOnMaxButton = false;
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_LBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseLButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONDOWN:
    {
        m_bNCLButtonDownOnMaxButton = false;
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_RBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseRButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONDOWN:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONUP:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_MBUTTONDBLCLK:
    {
        UiPoint pt;
        pt.x = GET_X_LPARAM(lParam);
        pt.y = GET_Y_LPARAM(lParam);
        uint32_t modifierKey = 0;
        GetModifiers(uMsg, wParam, lParam, modifierKey);
        lResult = m_pOwner->OnNativeMouseMButtonDbClickMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_CAPTURECHANGED:
    {
        HWND hWnd = m_hWnd;
        lResult = m_pOwner->OnNativeCaptureChangedMsg(NativeMsg(uMsg, wParam, lParam), bHandled);
        if (::IsWindow(hWnd) && m_bNCLButtonDownOnMaxButton && !IsUseSystemCaption()) {
            //The mouse capture needs to be released, otherwise clicking the maximize button will not respond properly
            if (::GetCapture() == m_hWnd) {
                m_bNCLButtonDownOnMaxButton = false;
                ::ReleaseCapture();
            }
        }
        break;
    }
    case WM_CLOSE:
    {
        lResult = m_pOwner->OnNativeWindowCloseMsg((uint32_t)wParam, NativeMsg(uMsg, wParam, lParam), bHandled);
        break;
    }
    case WM_NCMOUSEMOVE:
    {
        if (!IsUseSystemCaption()) {
            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseMoveMsg(pt, modifierKey, true, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_NCLBUTTONDOWN:
    {
        if (!IsUseSystemCaption() && (wParam == HTMAXBUTTON)) {
            //If the mouse is clicked on the maximize button, intercept this message to prevent Windows from also triggering the maximize/restore command
            m_bNCLButtonDownOnMaxButton = true;
            bHandled = true; 
            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseLButtonDownMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        else if (!IsUseSystemCaption() && (wParam == HTSYSMENU) && IsEnableSysMenu()) {
            //The mouse is clicked at the window menu position; start the timer to show the system window menu with a delay
            StopSysMenuTimer();            
            m_nSysMenuTimerId = ::SetTimer(m_hWnd, UI_SYS_MEMU_TIMER_ID, 300, nullptr);
        }
        break;
    }
    case WM_NCLBUTTONUP:
    {
        m_bNCLButtonDownOnMaxButton = false;
        if (!IsUseSystemCaption() && (wParam == HTMAXBUTTON)) {
            //If the mouse is clicked on the maximize button, intercept this message to prevent Windows from also triggering the maximize/restore command
            bHandled = true;

            UiPoint pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            ScreenToClient(pt);
            uint32_t modifierKey = 0;
            lResult = m_pOwner->OnNativeMouseLButtonUpMsg(pt, modifierKey, NativeMsg(uMsg, wParam, lParam), bHandled);
        }
        break;
    }
    case WM_NCRBUTTONUP:
    {
        m_bNCLButtonDownOnMaxButton = false;
        bool bEnable = (wParam == HTCAPTION) || (wParam == HTMAXBUTTON) || (wParam == HTSYSMENU);
        if (bEnable && IsEnableSysMenu() && !IsUseSystemCaption()) {
            // Show the system menu
            POINT pt;
            pt.x = GET_X_LPARAM(lParam);
            pt.y = GET_Y_LPARAM(lParam);
            if (ShowWindowSysMenu(m_hWnd, pt)) {
                bHandled = true;
            }
        }
        break;
    }
    default:
        break;
    }//end of switch
    return lResult;
}

void NativeWindow_Windows::StopSysMenuTimer()
{
    if (m_nSysMenuTimerId != 0) {
        ::KillTimer(m_hWnd, m_nSysMenuTimerId);
        m_nSysMenuTimerId = 0;
    }
}

bool NativeWindow_Windows::ShowWindowSysMenu(HWND hWnd, const POINT& pt) const
{
    HMENU hSysMenu = ::GetSystemMenu(hWnd, FALSE);
    if (hSysMenu == nullptr) {
        return false;
    }
    //Update the menu state
    MENUITEMINFO mii;
    mii.cbSize = sizeof(MENUITEMINFO);
    mii.fMask = MIIM_STATE;
    mii.fType = 0;

    // update the options
    mii.fState = MF_ENABLED;
    SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MOVE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
    SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);

    mii.fState = MF_GRAYED;

    WINDOWPLACEMENT wp = { 0, };
    ::GetWindowPlacement(hWnd, &wp);

    switch (wp.showCmd)
    {
    case SW_SHOWMAXIMIZED:
        SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_MOVE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_CLOSE, FALSE);
        break;
    case SW_SHOWMINIMIZED:
        SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_RESTORE, FALSE);
        break;
    case SW_SHOWNORMAL:
        SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
        SetMenuDefaultItem(hSysMenu, SC_CLOSE, FALSE);
        break;
    default:
        break;
    }

    UiRect rcSizeBox = m_pOwner->OnNativeGetSizeBox();
    if ((rcSizeBox.left <= 0) && (rcSizeBox.top <= 0) && (rcSizeBox.right <= 0) && (rcSizeBox.bottom <= 0)) {
        //Disable resizing
        SetMenuItemInfo(hSysMenu, SC_SIZE, FALSE, &mii);
    }

    UINT wndStyleValue = (UINT)::GetWindowLong(GetHWND(), GWL_STYLE);
    if (!(wndStyleValue & WS_MINIMIZEBOX)) {
        //Disable minimizing
        SetMenuItemInfo(hSysMenu, SC_MINIMIZE, FALSE, &mii);
    }
    if (!(wndStyleValue & WS_MAXIMIZEBOX)) {
        //Disable maximizing and restoring
        SetMenuItemInfo(hSysMenu, SC_MAXIMIZE, FALSE, &mii);
        SetMenuItemInfo(hSysMenu, SC_RESTORE, FALSE, &mii);
    }

    // Show the system menu at the click position
    int32_t nRet = ::TrackPopupMenu(hSysMenu, TPM_RIGHTBUTTON | TPM_NONOTIFY | TPM_RETURNCMD, pt.x, pt.y, 0, hWnd, nullptr);
    if (nRet != 0) {
        ::PostMessage(hWnd, WM_SYSCOMMAND, nRet, 0);
    }
    return true;
}

void NativeWindow_Windows::OnFinalMessage()
{
    if (m_pOwner) {
        m_pOwner->OnNativeFinalMessage();
    }
}

HWND NativeWindow_Windows::GetWindowOwner() const
{
    return ::GetWindow(m_hWnd, GW_OWNER);
}

bool NativeWindow_Windows::IsOwnedWindow(HWND hWnd) const
{
    if (!::IsWindow(hWnd) || !::IsWindow(m_hWnd)) {
        return false;
    }
    //Search upward along the Owner chain; the maximum Owner chain depth serves as protection against infinite loops from abnormal data
    const int32_t kMaxOwnerDepth = 64;
    HWND hOwner = hWnd;
    for (int32_t nDepth = 0; (nDepth < kMaxOwnerDepth) && ::IsWindow(hOwner); ++nDepth) {
        hOwner = ::GetWindow(hOwner, GW_OWNER);
        if (hOwner == nullptr) {
            return false;
        }
        if (hOwner == m_hWnd) {
            return true;
        }
    }
    return false;
}

void NativeWindow_Windows::NotifyOwnerChainDeactivated()
{
    if (m_pOwner == nullptr) {
        return;
    }
    //Lifetime flag of the current window: notification callbacks may destroy the current window as well
    const std::weak_ptr<WeakFlag> selfFlag = m_pOwner->GetWeakFlag();
    const HWND hForeground = ::GetForegroundWindow();
    HWND hOwner = ::GetWindow(m_hWnd, GW_OWNER);
    //Search upward along the Owner chain; the maximum Owner chain depth serves as protection against infinite loops from abnormal data
    const int32_t kMaxOwnerDepth = 64;
    for (int32_t nDepth = 0; (nDepth < kMaxOwnerDepth) && ::IsWindow(hOwner); ++nDepth) {
        NativeWindow_Windows* pOwnerWindow = reinterpret_cast<NativeWindow_Windows*>(::GetWindowLongPtr(hOwner, GWLP_USERDATA));
        if ((pOwnerWindow != nullptr) &&
            (::GetProp(hOwner, sPropName2) == (HANDLE)(size_t)::GetCurrentProcessId()) &&
            ((NativeWindow_Windows*)::GetProp(hOwner, sPropName) == pOwnerWindow) &&
            (pOwnerWindow->m_hWnd == hOwner) &&
            (pOwnerWindow->m_pOwner != nullptr)) {
            //When the foreground window belongs to this Owner (is itself or a window it owns), the Owner remains active;
            //otherwise this Owner is truly no longer in the foreground and must switch synchronously to the inactive state
            if ((hForeground != hOwner) && !pOwnerWindow->IsOwnedWindow(hForeground)) {
                //Lifetime flag of the ancestor window: callbacks may destroy that ancestor window
                const std::weak_ptr<WeakFlag> ownerFlag = pOwnerWindow->m_pOwner->GetWeakFlag();
                bool bHandled = false;
                pOwnerWindow->m_pOwner->OnNativeActivateMsg(false, NativeMsg(WM_ACTIVATE, WA_INACTIVE, 0), bHandled);
                if (selfFlag.expired() || ownerFlag.expired()) {
                    //The window was destroyed during the callback; the Owner chain is no longer reliable, so stop accessing further
                    return;
                }
            }
        }
        hOwner = ::GetWindow(hOwner, GW_OWNER);
    }
}

void NativeWindow_Windows::SetEnableSnapLayoutMenu(bool bEnable)
{
    //Only supported on Windows 11
    if (UiIsWindows11OrGreater()) {
        m_bSnapLayoutMenu = bEnable;
    }
}

bool NativeWindow_Windows::IsEnableSnapLayoutMenu() const
{
    return m_bSnapLayoutMenu;
}

void NativeWindow_Windows::SetEnableSysMenu(bool bEnable)
{
    m_bEnableSysMenu = bEnable;
}

bool NativeWindow_Windows::IsEnableSysMenu() const
{
    return m_bEnableSysMenu;
}

void NativeWindow_Windows::SetImeOpenStatus(bool bOpen)
{
    if (!bOpen) {
        //Disable the input method
        EnableIME(m_hWnd, false);
    }
    else {
        //Enable the input method
        EnableIME(m_hWnd, true);
    }
}

void NativeWindow_Windows::EnableIME(HWND hwnd, bool bEnable)
{
    if (!::IsWindow(hwnd)) {
        return;
    }
    if (!bEnable) {
        //Disable
        if (m_hImc == nullptr) {
            m_hImc = ::ImmAssociateContext(hwnd, nullptr);
            ASSERT(m_hImc != nullptr);
        }
    }
    else {
        //Enable
        if (m_hImc != nullptr) {
            HIMC hImc = ::ImmAssociateContext(hwnd, m_hImc);
            m_hImc = nullptr;
            ASSERT_UNUSED_VARIABLE(hImc == nullptr);
        }
        else {
            //Check whether the input method is open and provide an assertion
            HIMC hImc = ::ImmGetContext(hwnd);
            ASSERT(hImc != nullptr);
            if (hImc != nullptr) {                
                if (!::ImmGetOpenStatus(hImc)) {
                    ::ImmSetOpenStatus(hImc, TRUE);
                }
                ASSERT(::ImmGetOpenStatus(hImc));
                ::ImmReleaseContext(hwnd, hImc);
            }
        }
    }
}

void NativeWindow_Windows::SetTextInputArea(const UiRect* /*rect*/, int32_t /*nCursor*/)
{
}

void NativeWindow_Windows::SetEnableDragDrop(bool bEnable)
{
    m_bEnableDragDrop = bEnable;
    if (bEnable && IsWindow()) {
        if (m_pWindowDropTarget == nullptr) {
            m_pWindowDropTarget = new WindowDropTarget(this);
            m_pWindowDropTarget->AddRef();
            m_pWindowDropTarget->RegisterDragDrop();
        }
    }
    else {
        if (m_pWindowDropTarget != nullptr) {
            m_pWindowDropTarget->UnregisterDragDrop();
            m_pWindowDropTarget->Release();
            m_pWindowDropTarget = nullptr;
        }
    }
}

bool NativeWindow_Windows::IsEnableDragDrop() const
{
    return m_bEnableDragDrop;
}

Control* NativeWindow_Windows::FindControl(const UiPoint& pt) const
{
    return m_pOwner->OnNativeFindControl(pt);
}


bool NativeWindow_Windows::NeedCenterWindowAfterCreated() const
{
    return m_createParam.m_bCenterWindow;
}

HRESULT NativeWindow_Windows::OnDragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if (pDataObj == nullptr) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;

    m_textList.clear();
    m_fileList.clear();
    m_pDataObj = pDataObj;

    ControlDropTargetImpl_Windows::ParseWindowsDataObject(pDataObj, m_textList, m_fileList);
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropEnterMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }
    return data.m_hResult;
}

HRESULT NativeWindow_Windows::OnDragOver(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if ((pDataObj == nullptr) || (m_pDataObj != pDataObj)) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropOverMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }
    return data.m_hResult;
}

HRESULT NativeWindow_Windows::OnDragLeave()
{
    m_pDataObj = nullptr;
    m_textList.clear();
    m_fileList.clear();
    m_pOwner->OnNativeDropLeaveMsg();
    return S_OK;
}

HRESULT NativeWindow_Windows::OnDrop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled)
{
    if ((pDataObj == nullptr) || (m_pDataObj != pDataObj)) {
        return S_FALSE;
    }
    ControlDropData_Windows data;
    data.m_pDataObj = pDataObj;
    data.m_grfKeyState = grfKeyState;
    UiPoint ptClient;
    ptClient.x = pt.x;
    ptClient.y = pt.y;
    ScreenToClient(ptClient);
    data.m_ptClientX = ptClient.x;
    data.m_ptClientY = ptClient.y;
    data.m_dwEffect = (pdwEffect != nullptr) ? *pdwEffect : 0;
    data.m_hResult = S_OK;
    data.m_bHandled = false;
    data.m_textList = m_textList;
    data.m_fileList = m_fileList;

    m_pOwner->OnNativeDropMsg(kControlDropTypeWindows, &data);
    bHandled = data.m_bHandled;
    if (pdwEffect != nullptr) {
        *pdwEffect = data.m_dwEffect;
    }
    return data.m_hResult;
}

bool NativeWindow_Windows::IsSystemShadowSupportedBySystem()
{
    return IsDwmCompositionEnabled();
}

bool NativeWindow_Windows::IsSystemShadowSupported() const
{
    if (!IsSystemShadowSupportedBySystem()) {
        return false;
    }
    if (!IsWindow()) {
        //Window not yet created: window style cannot be determined; judge by system capability, and after creation the window attribute application flow re-derives based on actual style
        return true;
    }
    if (IsChildWindow()) {
        //Child windows cannot use system shadows
        return false;
    }
    //DWM draws shadows only for windows with a non-client border:
    //shadows exist only when WS_THICKFRAME (resizable border) is present, or both WS_BORDER and WS_DLGFRAME (a complete WS_CAPTION) are present
    const LONG_PTR nStyle = ::GetWindowLongPtr(m_hWnd, GWL_STYLE);
    return (((nStyle & WS_THICKFRAME) != 0) || ((nStyle & WS_CAPTION) == WS_CAPTION));
}

bool NativeWindow_Windows::IsSystemShadowEnabled() const
{
    return IsSystemShadowSupported() && (GetSystemShadowType() != NativeWindowShadowType::kShadowSystemDisabled);
}

bool NativeWindow_Windows::SetSystemShadowType(NativeWindowShadowType nativeShadowType)
{
    if (m_systemShadowType == nativeShadowType) {
        return true;
    }
    if (IsChildWindow()) {
        return false;
    }
    if ((nativeShadowType == NativeWindowShadowType::kShadowSystemDefault) ||
        (nativeShadowType == NativeWindowShadowType::kShadowSystemDoNotRound)) {
        //With these two values, the window must not be layered, otherwise it becomes shadowless
        ASSERT(!IsLayeredWindow());
    }
    if (ModifyDwmStyle(m_hWnd, nativeShadowType)) {
        m_systemShadowType = nativeShadowType;
        //When enabling system shadows, the RGN must be cleared, otherwise display is incorrect (the caller is responsible for handling this)
        return true;
    }
    return false;
}

NativeWindowShadowType NativeWindow_Windows::GetSystemShadowType() const
{
    return m_systemShadowType;
}

int32_t NativeWindow_Windows::GetSystemShadowFrameBorderSize() const
{
    if (IsChildWindow() || !IsSystemShadowEnabled() || IsUseSystemCaption()) {
        return 0;
    }
    UINT outThickness = 0;
    GetDwmVisibleFrameBorderThickness(m_hWnd, outThickness);
    return (int32_t)outThickness;
}

} // namespace ui

#endif //DUI_BUILD_FOR_WIN
