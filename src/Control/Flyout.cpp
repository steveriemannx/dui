#include "dui/Control/Flyout.h"
#include "dui/Core/Box.h"
#include "dui/Core/Control.h"
#include "dui/Box/ScrollBox.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/Callback.h"
#include "dui/Animation/PopupAnimation.h"
#include "dui/Animation/AnimationPlayer.h"

#if defined (DUI_BUILD_FOR_SDL)
    #include <SDL3/SDL.h>
#endif

namespace ui
{

namespace
{

/** Check whether any mouse button is pressed (used for polling, cross-platform)
*   In SDL mode, global mouse state is needed: the flyout window does not take focus, so clicks may land on windows outside the flyout
*   (such as the native child window of CEF), in which case SDL_GetMouseState cannot reflect the button state
*/
bool IsMouseButtonDownAny()
{
    return Keyboard::IsKeyDown(kVK_LBUTTON) ||
           Keyboard::IsKeyDown(kVK_RBUTTON) ||
           Keyboard::IsKeyDown(kVK_MBUTTON);
}

/** Check whether the Esc key is pressed (used for polling, cross-platform)
*/
bool IsEscapeKeyDown()
{
    return Keyboard::IsKeyDown(kVK_ESCAPE);
}

#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
/** Hit-test filter for the shadow area (Windows platform only)
*   The shadow area of the flyout window displays no content but intercepts mouse messages, preventing controls below from being hovered or clicked;
*   this filter returns HTTRANSPARENT for WM_NCHITTEST hits on the shadow (outside the visible area),
*   causing the system to dispatch mouse messages to the window below the flyout (the parent window is in the same thread and can receive them normally).
*/
class ShadowHitTestFilter : public IUIMessageFilter
{
public:
    explicit ShadowHitTestFilter(Flyout* pFlyout) : m_pFlyout(pFlyout) {}

    virtual LRESULT FilterMessage(UINT uMsg, WPARAM /*wParam*/, LPARAM lParam, bool& bHandled) override
    {
        if ((uMsg == WM_NCHITTEST) && (m_pFlyout != nullptr) && m_pFlyout->IsShadowClickThrough()) {
            const int32_t xPos = (int32_t)GET_X_LPARAM(lParam);
            const int32_t yPos = (int32_t)GET_Y_LPARAM(lParam);
            if (!m_pFlyout->IsPointInVisualArea(UiPoint(xPos, yPos))) {
                bHandled = true;
                return HTTRANSPARENT;
            }
        }
        return 0;
    }

private:
    //Owning flyout (this filter is held by the flyout and shares its lifetime)
    Flyout* m_pFlyout;
};
#endif // DUI_BUILD_FOR_WIN && !DUI_BUILD_FOR_SDL

#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
/** Message filter for the parent window (installed on the parent while the flyout is open)
*   In no-focus mode, used to detect "click outside the flyout": evaluated synchronously when the message arrives, unaffected by the following:
*   1. Mouse-down messages being handled by another process/child window (such as WebView2 or CEF child windows);
*   2. Clicking the non-client area (title bar/border) causing the system to enter a modal move loop, so timers cannot fire on time;
*   3. The polling interval not matching the click duration, causing the entire press to be missed.
*   It also detects "focus moved to another window" via parent focus/activation changes (including child windows and windows of other processes).
*/
class ParentWindowFilter : public IUIMessageFilter
{
public:
    explicit ParentWindowFilter(Flyout* pFlyout) : m_pFlyout(pFlyout) {}

    virtual LRESULT FilterMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& /*bHandled*/) override
    {
        if (m_pFlyout != nullptr) {
            m_pFlyout->OnParentWindowMessage(uMsg, wParam, lParam);
        }
        return 0;
    }

private:
    //Owning flyout (this filter is held by the flyout and shares its lifetime)
    Flyout* m_pFlyout;
};
#endif // DUI_BUILD_FOR_WIN && !DUI_BUILD_FOR_SDL

/** Get the direction opposite to the given primary direction (used to flip when space is insufficient, preserving alignment)
*/
Flyout::Placement FlipPlacement(Flyout::Placement placement)
{
    switch (placement) {
    case Flyout::Placement::Bottom:       return Flyout::Placement::Top;
    case Flyout::Placement::BottomCenter: return Flyout::Placement::TopCenter;
    case Flyout::Placement::BottomEnd:    return Flyout::Placement::TopEnd;
    case Flyout::Placement::Top:          return Flyout::Placement::Bottom;
    case Flyout::Placement::TopCenter:    return Flyout::Placement::BottomCenter;
    case Flyout::Placement::TopEnd:       return Flyout::Placement::BottomEnd;
    case Flyout::Placement::Right:        return Flyout::Placement::Left;
    case Flyout::Placement::RightCenter:  return Flyout::Placement::LeftCenter;
    case Flyout::Placement::RightEnd:     return Flyout::Placement::LeftEnd;
    case Flyout::Placement::Left:         return Flyout::Placement::Right;
    case Flyout::Placement::LeftCenter:   return Flyout::Placement::RightCenter;
    case Flyout::Placement::LeftEnd:      return Flyout::Placement::RightEnd;
    default:                              return placement;
    }
}
} // namespace

//Static member initialization
ControlPtrT<Flyout> Flyout::s_pActiveFlyout;
const int32_t Flyout::kDetectIntervalMs = 50;

Flyout::Flyout(Window* pParentWindow) :
    m_pParentWindow(pParentWindow),
    m_placement(Placement::Bottom),
    m_actualPlacement(Placement::Bottom),
    m_bAutoDismiss(true),
    m_bClickOutsideDismiss(true),
    m_bShadowClickThrough(true),
    m_bFollowAnchor(true),
    m_bAnchorSuspended(false),
    m_bNoFocus(true),
    m_nGap(6),
    m_bAllowFlip(true),
    m_bOpen(false),
    m_bClosing(false),
    m_nDetectTaskId(0),
    m_bPointerDownLast(false),
    m_bEscapeDownLast(false)
{
    if (m_pParentWindow != nullptr) {
        m_skinFolder = m_pParentWindow->GetResourcePath().ToString();
    }
}

Flyout::~Flyout()
{
    StopDetectTimer();
    RemoveParentWindowFilter();
    if (m_pFadeInPlayer != nullptr) {
        m_pFadeInPlayer->Stop();
        m_pFadeInPlayer.reset();
    }
    //Fallback: ensure the active flyout pointer is not left dangling after destruction (normal close paths already clear it in DoClose/OnFinalMessage)
    if (s_pActiveFlyout == this) {
        s_pActiveFlyout = nullptr;
    }
}

void Flyout::SetSkinFolder(const std::string& skinFolder)
{
    m_skinFolder = skinFolder;
}

bool Flyout::ShowAt(Control* pAnchor, const std::string& xmlFile, Placement placement)
{
    ASSERT(pAnchor != nullptr);
    ASSERT(!xmlFile.empty());
    if ((pAnchor == nullptr) || xmlFile.empty()) {
        return false;
    }
    Window* pAnchorWindow = pAnchor->GetWindow();
    ASSERT(pAnchorWindow != nullptr);
    if (pAnchorWindow == nullptr) {
        return false;
    }

    //Keep only one active flyout at a time: close any existing flyout first
    if ((s_pActiveFlyout != nullptr) && (s_pActiveFlyout != this)) {
        s_pActiveFlyout->DoClose(CloseReason::kManual);
    }

    m_pAnchor = pAnchor;
    m_xml = xmlFile;
    m_placement = placement;
    m_actualPlacement = placement;
    m_bClosing = false;
    m_bOpen = false;
    m_bAnchorSuspended = false;

    //In no-focus mode, record whether the parent window was in the foreground before creating the flyout:
    //Creating the flyout window may accidentally make it the foreground window, causing the parent window to lose activation and keyboard focus
    const bool bParentWasForeground = (m_pParentWindow != nullptr) && m_pParentWindow->IsWindowForeground();

    //Set the initial window position to the anchor's top-left (screen coordinates) to avoid flashing at the default position on first show
    UiRect rcAnchorInit;
    GetAnchorScreenRect(rcAnchorInit);
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    if (m_bNoFocus) {
        //No focus stealing: the parent window remains active after showing
        createWndParam.m_dwExStyle |= kWS_EX_NOACTIVATE;
    }
    if (m_pParentWindow == nullptr) {
        //Use a tool window when there is no parent, avoiding appearance in the taskbar and Alt+Tab list
        createWndParam.m_dwExStyle |= kWS_EX_TOOLWINDOW;
    }
    //Calculate the initial position at creation: estimate the target position by direction (screen coordinates) and create the window directly at the target position.
    //macOS/Cocoa may first place the window at the "creation position" when showing it and then apply subsequent positioning;
    //if the creation position is not the target position, the window appears for one frame at the wrong position and then jumps to the correct one.
    UiPoint ptInitPos(rcAnchorInit.left, rcAnchorInit.top);
    UiSize szInitWindow;
    UiPadding rcInitShadow;
    if (GetPrefetchWindowSize(szInitWindow, rcInitShadow)) {
        Placement actualInit = m_placement;
        ptInitPos = CalcWindowPos(rcAnchorInit, szInitWindow, rcInitShadow, m_placement, m_bAllowFlip, actualInit);
    }
    createWndParam.m_nX = ptInitPos.x;
    createWndParam.m_nY = ptInitPos.y;

    if (!CreateWnd(m_pParentWindow.get(), createWndParam)) {
        //Creation failed (usually an incorrect XML resource path): destroy the object and return to avoid leaks.
        //Note: if this object was already the active flyout (ShowAt called repeatedly after a previous success),
        //delete this directly would leave a dangling static pointer to freed memory, so clear it first.
        if (s_pActiveFlyout == this) {
            s_pActiveFlyout = nullptr;
        }
        delete this;
        return false;
    }

    //Calculate anchor position
    PositionAroundAnchor();
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    if (m_bNoFocus && bParentWasForeground && (m_pParentWindow != nullptr)) {
        //Creating the flyout window may make the flyout the foreground window and steal keyboard focus:
        //The flyout should not hold keyboard focus; immediately restore foreground state and input focus to the parent window
        //(Windows platform only: the SDL implementation does not steal foreground or input focus when creating windows)
        const HWND hFlyout = (HWND)GetWindowHandle();
        if ((::GetForegroundWindow() == hFlyout) || (::GetFocus() == hFlyout)) {
            m_pParentWindow->SetWindowForeground();
            m_pParentWindow->SetWindowFocus();
        }
    }
#endif
    //Record the anchor's initial screen rectangle for detecting displacement when following the anchor
    GetAnchorScreenRect(m_rcAnchorScreenLast);

    //Calculate anchor position
    PositionAroundAnchor();
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    if (m_bNoFocus && bParentWasForeground && (m_pParentWindow != nullptr)) {
        //Creating the flyout window may make the flyout the foreground window and steal keyboard focus:
        //The flyout should not hold keyboard focus; immediately restore foreground state and input focus to the parent window
        //(Windows platform only: the SDL implementation does not steal foreground or input focus when creating windows)
        const HWND hFlyout = (HWND)GetWindowHandle();
        if ((::GetForegroundWindow() == hFlyout) || (::GetFocus() == hFlyout)) {
            m_pParentWindow->SetWindowForeground();
            m_pParentWindow->SetWindowFocus();
        }
    }
#endif
    //Record the anchor's initial screen rectangle for detecting displacement when following the anchor
    GetAnchorScreenRect(m_rcAnchorScreenLast);

    //Popup fade-in animation: set Alpha to 0 before showing the window to avoid a frame of fully opaque flicker
    PopupAnimation::PlayFadeIn(this, m_pFadeInPlayer);

    if (!m_bNoFocus) {
        //Show the window and set focus
        ShowWindow(ui::kSW_SHOW_NORMAL);

        //Set as topmost window
        SetWindowAlwaysOnTop(true);

        SetWindowForeground();
        KeepParentActive();
    }
    else {
        //Show the window without setting focus
        ShowWindow(ui::kSW_SHOW_NA);

        //Set as topmost window
        SetWindowAlwaysOnTop(true);

        if (bParentWasForeground && (m_pParentWindow != nullptr) && !m_pParentWindow->IsWindowForeground()) {
            //No-focus mode: after creation the flyout window may become the foreground window, causing the parent window to lose activation and keyboard focus
            //(e.g. unable to keep typing after an autocomplete flyout pops up); explicitly restore the parent's foreground state and input focus here
            m_pParentWindow->SetWindowForeground();
            m_pParentWindow->SetWindowFocus();
        }
    }

    m_bOpen = true;
    s_pActiveFlyout = this;

    //Install the parent window message filter to detect outside clicks/focus transfer synchronously (installed after ShowAt completes,
    //to avoid transient focus changes during flyout creation being misjudged as "clicking outside")
    InstallParentWindowFilter();

    if (m_bNoFocus || m_bFollowAnchor) {
        //No-focus mode requires outside-click detection; following the anchor requires polling the anchor position
        StartDetectTimer();
    }

    //Trigger the open callback
    std::vector<FlyoutEvent> callbacks = m_openedCallbacks;
    for (const FlyoutEvent& callback : callbacks) {
        callback(CloseReason::kManual);
    }
    return true;
}

void Flyout::Dismiss()
{
    DoClose(CloseReason::kManual);
}

void Flyout::SetAutoDismiss(bool bAutoDismiss)
{
    m_bAutoDismiss = bAutoDismiss;
}

bool Flyout::IsAutoDismiss() const
{
    return m_bAutoDismiss;
}

void Flyout::SetClickOutsideDismiss(bool bDismiss)
{
    m_bClickOutsideDismiss = bDismiss;
}

bool Flyout::IsClickOutsideDismiss() const
{
    return m_bClickOutsideDismiss;
}

void Flyout::SetShadowClickThrough(bool bClickThrough)
{
    m_bShadowClickThrough = bClickThrough;
}

bool Flyout::IsShadowClickThrough() const
{
    return m_bShadowClickThrough;
}

void Flyout::GetVisualRect(UiRect& rcVisual) const
{
    rcVisual.Clear();
    UiRect rcWindow;
    GetWindowRect(rcWindow);
    if (rcWindow.IsEmpty()) {
        return;
    }

    //The edge area occupied by the window shadow shows no content and does not participate in hit testing
    //(GetWindowRect returns screen coordinates; shadow padding is in layout coordinates, converted by pixel density before subtracting)
    UiPadding rcShadow = GetCurrentShadowCorner();
    Dpi().ClientSizeToWindowSize(rcShadow);
    UiRect rcTemp = rcWindow;
    rcTemp.Deflate(rcShadow);
    rcVisual = rcTemp.IsEmpty() ? rcWindow : rcTemp;
}

bool Flyout::IsPointInVisualArea(const UiPoint& ptScreen) const
{
    UiRect rcVisual;
    GetVisualRect(rcVisual);
    return !rcVisual.IsEmpty() && rcVisual.ContainsPt(ptScreen);
}

bool Flyout::IsHitTestTransparent(const UiPoint& pt) const
{
    if (!m_bShadowClickThrough) {
        return false;
    }
    UiRect rcClient;
    GetClientRect(rcClient);
    if (rcClient.IsEmpty()) {
        return false;
    }
    //The edge area occupied by the window shadow shows no content and does not receive mouse messages
    UiRect rcVisual = rcClient;
    rcVisual.Deflate(GetCurrentShadowCorner());
    if (rcVisual.IsEmpty()) {
        return false;
    }
    return rcClient.ContainsPt(pt) && !rcVisual.ContainsPt(pt);
}

void Flyout::SetFollowAnchor(bool bFollow)
{
    if (m_bFollowAnchor == bFollow) {
        return;
    }
    m_bFollowAnchor = bFollow;
    if (m_bFollowAnchor && m_bOpen && (m_nDetectTaskId == 0)) {
        //Enable following at runtime: start the polling task
        StartDetectTimer();
    }
}

bool Flyout::IsFollowAnchor() const
{
    return m_bFollowAnchor;
}

bool Flyout::IsAnchorVisible() const
{
    Control* pAnchor = m_pAnchor.get();
    if (pAnchor == nullptr) {
        return false;
    }
    Window* pAnchorWindow = pAnchor->GetWindow();
    if (pAnchorWindow == nullptr) {
        return false;
    }
    if (!pAnchor->IsVisible()) {
        return false;
    }

    //Anchor rectangle in the window client area visual coordinates (layout coordinates, physical pixels): layout coordinates minus cumulative scroll offsets of all scroll containers
    UiRect rcAnchor = pAnchor->GetPos();
    const UiPoint ptScrollOffset = pAnchor->GetScrollOffsetInScrollBox();
    rcAnchor.Offset(-ptScrollOffset.x, -ptScrollOffset.y);
    if (rcAnchor.IsEmpty()) {
        return false;
    }

    //Clipped by the window client area (e.g. scrolled outside it): GetClientRect and GetPos are both layout coordinates, so no further conversion is needed
    UiRect rcClient;
    pAnchorWindow->GetClientRect(rcClient);
    UiRect rcVisible = rcAnchor;
    if (!rcVisible.Intersect(rcClient)) {
        return false;
    }

    //Clipped by a scroll container: the anchor should be treated as invisible once scrolled out of the scroll area
    Control* pParent = pAnchor->GetParent();
    while (pParent != nullptr) {
        if (dynamic_cast<ScrollBox*>(pParent) != nullptr) {
            //The scroll container's own rectangle in client area visual coordinates (also needs to subtract offsets of upper scroll containers)
            UiRect rcParent = pParent->GetPos();
            const UiPoint ptParentScrollOffset = pParent->GetScrollOffsetInScrollBox();
            rcParent.Offset(-ptParentScrollOffset.x, -ptParentScrollOffset.y);
            if (!rcVisible.Intersect(rcParent)) {
                return false;
            }
        }
        pParent = pParent->GetParent();
    }
    return true;
}

bool Flyout::UpdateAnchorPosition()
{
    if (!m_bOpen || m_bClosing || (m_pAnchor == nullptr) || (GetRoot() == nullptr)) {
        return false;
    }
    const Placement oldPlacement = m_actualPlacement;
    //PositionAroundAnchor() notifies the layout callback after positioning the window
    PositionAroundAnchor();
    GetAnchorScreenRect(m_rcAnchorScreenLast);
    return m_actualPlacement != oldPlacement;
}

void Flyout::InvokeLayoutCallbacks()
{
    std::vector<FlyoutLayoutEvent> callbacks = m_layoutedCallbacks;
    for (const FlyoutLayoutEvent& callback : callbacks) {
        callback();
    }
}

void Flyout::SetNoFocus(bool bNoFocus)
{
    m_bNoFocus = bNoFocus;
}

bool Flyout::IsNoFocus() const
{
    return m_bNoFocus;
}

void Flyout::SetGap(int32_t nGap)
{
    m_nGap = nGap;
}

int32_t Flyout::GetGap() const
{
    return m_nGap;
}

void Flyout::SetAllowFlip(bool bAllowFlip)
{
    m_bAllowFlip = bAllowFlip;
}

bool Flyout::IsAllowFlip() const
{
    return m_bAllowFlip;
}

Control* Flyout::GetAnchor() const
{
    return m_pAnchor.get();
}

Flyout::Placement Flyout::GetPlacement() const
{
    return m_placement;
}

Flyout::Placement Flyout::GetActualPlacement() const
{
    return m_actualPlacement;
}

bool Flyout::IsOpen() const
{
    return m_bOpen;
}

void Flyout::AttachOpened(const FlyoutEvent& callback)
{
    if (callback) {
        m_openedCallbacks.push_back(callback);
    }
}

void Flyout::AttachClosed(const FlyoutEvent& callback)
{
    if (callback) {
        m_closedCallbacks.push_back(callback);
    }
}

void Flyout::AttachLayouted(const FlyoutLayoutEvent& callback)
{
    if (callback) {
        m_layoutedCallbacks.push_back(callback);
    }
}

Flyout* Flyout::GetActiveFlyout()
{
    return s_pActiveFlyout.get();
}

void Flyout::DismissActive()
{
    if (s_pActiveFlyout != nullptr) {
        s_pActiveFlyout->Dismiss();
    }
}

std::string Flyout::GetSkinFolder()
{
    return m_skinFolder.c_str();
}

std::string Flyout::GetSkinFile()
{
    return m_xml.c_str();
}

void Flyout::OnInitWindow()
{
    BaseClass::OnInitWindow();
#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
    //Window shadow area does not intercept the mouse: install a hit-test filter to pass mouse messages on the shadow to the window below the flyout
    if (m_pShadowHitTestFilter == nullptr) {
        m_pShadowHitTestFilter = std::make_unique<ShadowHitTestFilter>(this);
        AddMessageFilter(m_pShadowHitTestFilter.get());
    }
#endif
    //Notify the layout callback again after the actual window position changes: on SDL platforms (X11/Wayland), window moves are performed asynchronously by the window manager,
    //and the position requested by SetWindowPos may differ from the final position, so content depending on screen coordinates must be repositioned using the actual window position
    AttachWindowMoveMsg([this](const EventArgs& /*msg*/) {
        InvokeLayoutCallbacks();
        return true;
        });
}

void Flyout::OnInitLayout()
{
    BaseClass::OnInitLayout();
    //Layout complete (before first paint): notify the callback to adjust content position according to the control's actual layout rectangle
    InvokeLayoutCallbacks();
}

LRESULT Flyout::OnSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnSizeMsg(sizeType, newWindowSize, nativeMsg, bHandled);
    //Layout has been rearranged after a window resize: notify the callback again so content depending on actual window layout and position is repositioned.
    //When macOS creates a flyout window on a Retina screen, the window first displays at the "creation position" and completes its first layout,
    //before the window has moved to the final position based on the anchor, so positions calculated in the first layout callback become stale;
    //the window subsequently resizes and repositions around the anchor, triggering another callback after the size change so it uses the final window position.
    InvokeLayoutCallbacks();
    return lResult;
}

void Flyout::OnFinalMessage()
{
    if (m_pShadowHitTestFilter != nullptr) {
        RemoveMessageFilter(m_pShadowHitTestFilter.get());
        m_pShadowHitTestFilter.reset();
    }
    StopDetectTimer();
    RemoveParentWindowFilter();
    m_bOpen = false;
    if (s_pActiveFlyout == this) {
        s_pActiveFlyout = nullptr;
    }

    //The non-modal window base class automatically deletes this after OnFinalMessage returns
    BaseClass::OnFinalMessage();
}

LRESULT Flyout::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(pSetFocusWindow, nativeMsg, bHandled);
    //In focus-stealing mode: close when focus falls outside this window
    //In no-focus mode (m_bNoFocus), the flyout does not hold keyboard focus, so receiving a focus-lost message is normal
    //(e.g. when the parent window becomes foreground again), and the flyout should not close at that time;
    //outside-click closing in this mode is handled by the periodic OnDetectTick check
    if (!m_bNoFocus && m_bAutoDismiss && m_bClickOutsideDismiss && (pSetFocusWindow != this)) {
        DoClose(CloseReason::kClickOutside);
    }
    return lResult;
}

LRESULT Flyout::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    if (m_bAutoDismiss && (vkCode == kVK_ESCAPE)) {
        bHandled = true;
        DoClose(CloseReason::kEscape);
        return 0;
    }
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

void Flyout::OnWindowDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor)
{
    BaseClass::OnWindowDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);
    if ((nNewScaleFactor == 0) || (nOldScaleFactor == nNewScaleFactor)) {
        //The framework also sends this notification when only the window pixel density changes (UI display scale unchanged):
        //for example, when macOS displays a window on a Retina screen, the window pixel density syncs from its initial value to the screen's actual value,
        //but the UI display scale has not changed. The flyout should not close then (otherwise it would close immediately after opening).
        return;
    }
    //After a DPI change both anchor position and window size need recalculation, so closing the flyout is safer
    DoClose(CloseReason::kAnchorLost);
}

bool Flyout::GetAnchorScreenRect(UiRect& rcAnchor) const
{
    rcAnchor.Clear();
    Control* pAnchor = m_pAnchor.get();
    if (pAnchor == nullptr) {
        return false;
    }
    Window* pAnchorWindow = pAnchor->GetWindow();
    if (pAnchorWindow == nullptr) {
        return false;
    }

    //Layout rectangle of the anchor control in the window client area (physical pixels)
    rcAnchor = pAnchor->GetPos();
    //Subtract cumulative scroll offsets of all scroll containers to convert to window client area visual coordinates
    //(GetPos is scrolled content coordinates; visual coordinates = content coordinates - scroll offset, consistent with the Menu/MenuBar convention)
    UiPoint ptScrollOffset = pAnchor->GetScrollOffsetInScrollBox();
    rcAnchor.Offset(-ptScrollOffset.x, -ptScrollOffset.y);

    //Client-area layout coordinates -> screen coordinates: ClientToScreen already converts by window pixel density,
    //so do not convert by density again here (otherwise the anchor rectangle would be scaled repeatedly at high DPI)
    pAnchorWindow->ClientToScreen(rcAnchor);
    return true;
}

bool Flyout::IsPointInAnchor(const UiPoint& ptScreen) const
{
    UiRect rcAnchor;
    if (!GetAnchorScreenRect(rcAnchor)) {
        return false;
    }
    return rcAnchor.ContainsPt(ptScreen);
}

bool Flyout::IsPointOnAnchorScrollBar(const UiPoint& ptScreen) const
{
    if ((m_pParentWindow == nullptr) || (m_pAnchor == nullptr)) {
        return false;
    }
    Control* pAnchor = m_pAnchor.get();
    if (pAnchor == nullptr) {
        return false;
    }

    //Screen physical coordinates -> parent window client-area layout coordinates (consistent with FindControl input coordinates)
    //ScreenToClient already converts by window pixel density to layout coordinates, so do not convert by density again here
    UiPoint ptClient = ptScreen;
    m_pParentWindow->ScreenToClient(ptClient);
    Control* pControl = m_pParentWindow->FindControl(ptClient);
    if (pControl == nullptr) {
        return false;
    }

    //The mouse hit point must be on a scrollbar; the scrollbar's parent control is its scroll container
    Control* pScrollBox = pControl->GetParent();
    if ((dynamic_cast<ScrollBar*>(pControl) == nullptr) || (pScrollBox == nullptr)) {
        return false;
    }

    //That scroll container must be an ancestor of the anchor to be considered a scrollbar of "the anchor's scroll container"
    Control* pParent = pAnchor->GetParent();
    while (pParent != nullptr) {
        if (pParent == pScrollBox) {
            return true;
        }
        pParent = pParent->GetParent();
    }
    return false;
}

UiPoint Flyout::CalcWindowPos(const UiRect& rcAnchor, const UiSize& szWindow, const UiPadding& rcShadow,
                              Placement placement, bool bAllowFlip, Placement& actualPlacement) const
{
    actualPlacement = placement;

    //Default: position the window at the anchor's top-left corner (corrected later by direction)
    UiPoint ptWindowPos(rcAnchor.left - rcShadow.left, rcAnchor.top - rcShadow.top);

    Control* pAnchor = m_pAnchor.get();
    Window* pAnchorWindow = (pAnchor != nullptr) ? pAnchor->GetWindow() : nullptr;
    if (pAnchorWindow == nullptr) {
        return ptWindowPos;
    }
    //All coordinate conversions use the anchor window's DPI: the flyout and anchor are necessarily on the same monitor,
    //using the anchor window as the reference avoids coordinate bias from inconsistent DPI state between the two windows
    const DpiManager& anchorDpi = pAnchorWindow->Dpi();

    //m_nGap is in logical pixels: first convert to physical pixels by scale, then to screen coordinates
    const int32_t nGap = anchorDpi.GetScaleWindowSize(m_nGap);

    //Use the work area of the monitor containing the anchor center as bounds (screen coordinates)
    const UiPoint ptAnchorCenter((rcAnchor.left + rcAnchor.right) / 2, (rcAnchor.top + rcAnchor.bottom) / 2);
    UiRect rcWork;
    if (!pAnchorWindow->GetMonitorWorkRect(ptAnchorCenter, rcWork) || rcWork.IsEmpty()) {
        return ptWindowPos;
    }

    //Width and height of the visible area (excluding shadow, screen coordinates)
    const int32_t nClientWidth = szWindow.cx - rcShadow.left - rcShadow.right;
    const int32_t nClientHeight = szWindow.cy - rcShadow.top - rcShadow.bottom;

    //Calculate the top-left corner of the visible area according to the desired direction (screen coordinates)
    int32_t nClientX = rcAnchor.left;
    int32_t nClientY = rcAnchor.top;
    switch (placement)
    {
    case Placement::Bottom:
        nClientX = rcAnchor.left;
        nClientY = rcAnchor.bottom + nGap;
        break;
    case Placement::BottomCenter:
        nClientX = (rcAnchor.left + rcAnchor.right - nClientWidth) / 2;
        nClientY = rcAnchor.bottom + nGap;
        break;
    case Placement::BottomEnd:
        nClientX = rcAnchor.right - nClientWidth;
        nClientY = rcAnchor.bottom + nGap;
        break;
    case Placement::Top:
        nClientX = rcAnchor.left;
        nClientY = rcAnchor.top - nGap - nClientHeight;
        break;
    case Placement::TopCenter:
        nClientX = (rcAnchor.left + rcAnchor.right - nClientWidth) / 2;
        nClientY = rcAnchor.top - nGap - nClientHeight;
        break;
    case Placement::TopEnd:
        nClientX = rcAnchor.right - nClientWidth;
        nClientY = rcAnchor.top - nGap - nClientHeight;
        break;
    case Placement::Right:
        nClientX = rcAnchor.right + nGap;
        nClientY = rcAnchor.top;
        break;
    case Placement::RightCenter:
        nClientX = rcAnchor.right + nGap;
        nClientY = (rcAnchor.top + rcAnchor.bottom - nClientHeight) / 2;
        break;
    case Placement::RightEnd:
        nClientX = rcAnchor.right + nGap;
        nClientY = rcAnchor.bottom - nClientHeight;
        break;
    case Placement::Left:
        nClientX = rcAnchor.left - nGap - nClientWidth;
        nClientY = rcAnchor.top;
        break;
    case Placement::LeftCenter:
        nClientX = rcAnchor.left - nGap - nClientWidth;
        nClientY = (rcAnchor.top + rcAnchor.bottom - nClientHeight) / 2;
        break;
    case Placement::LeftEnd:
        nClientX = rcAnchor.left - nGap - nClientWidth;
        nClientY = rcAnchor.bottom - nClientHeight;
        break;
    default:
        break;
    }

    //Flip to the opposite side when space is insufficient
    if (bAllowFlip) {
        const bool bBottomSide = (placement == Placement::Bottom) ||
                                 (placement == Placement::BottomCenter) ||
                                 (placement == Placement::BottomEnd);
        const bool bTopSide = (placement == Placement::Top) ||
                              (placement == Placement::TopCenter) ||
                              (placement == Placement::TopEnd);
        const bool bRightSide = (placement == Placement::Right) ||
                                (placement == Placement::RightCenter) ||
                                (placement == Placement::RightEnd);
        const bool bLeftSide = (placement == Placement::Left) ||
                               (placement == Placement::LeftCenter) ||
                               (placement == Placement::LeftEnd);

        if (bBottomSide && (nClientY + nClientHeight > rcWork.bottom)) {
            //Not enough space below: try flipping above
            int32_t nFlippedY = rcAnchor.top - nGap - nClientHeight;
            if (nFlippedY >= rcWork.top) {
                nClientY = nFlippedY;
                actualPlacement = FlipPlacement(placement);
            }
        }
        else if (bTopSide && (nClientY < rcWork.top)) {
            //Not enough space above: try flipping below
            int32_t nFlippedY = rcAnchor.bottom + nGap;
            if (nFlippedY + nClientHeight <= rcWork.bottom) {
                nClientY = nFlippedY;
                actualPlacement = FlipPlacement(placement);
            }
        }
        else if (bRightSide && (nClientX + nClientWidth > rcWork.right)) {
            //Not enough space on the right: try flipping to the left
            int32_t nFlippedX = rcAnchor.left - nGap - nClientWidth;
            if (nFlippedX >= rcWork.left) {
                nClientX = nFlippedX;
                actualPlacement = FlipPlacement(placement);
            }
        }
        else if (bLeftSide && (nClientX < rcWork.left)) {
            //Not enough space on the left: try flipping to the right
            int32_t nFlippedX = rcAnchor.right + nGap;
            if (nFlippedX + nClientWidth <= rcWork.right) {
                nClientX = nFlippedX;
                actualPlacement = FlipPlacement(placement);
            }
        }
    }

    //If still overflowing the work area after flipping, clamp it inside the work area
    if (nClientX < rcWork.left) {
        nClientX = rcWork.left;
    }
    else if (nClientX + nClientWidth > rcWork.right) {
        nClientX = rcWork.right - nClientWidth;
    }
    if (nClientY < rcWork.top) {
        nClientY = rcWork.top;
    }
    else if (nClientY + nClientHeight > rcWork.bottom) {
        nClientY = rcWork.bottom - nClientHeight;
    }

    //Window position must include shadow padding (all in screen coordinates)
    ptWindowPos.x = nClientX - rcShadow.left;
    ptWindowPos.y = nClientY - rcShadow.top;
    return ptWindowPos;
}

bool Flyout::GetPrefetchWindowSize(UiSize& szWindow, UiPadding& rcShadow)
{
    Control* pAnchor = m_pAnchor.get();
    Window* pAnchorWindow = (pAnchor != nullptr) ? pAnchor->GetWindow() : nullptr;
    if (pAnchorWindow == nullptr) {
        return false;
    }

    //Parse window XML attributes (results are cached inside the window and reused by CreateWnd without re-parsing)
    WindowCreateAttributes createAttributes;
    GetCreateWindowAttributes(createAttributes);
    if ((createAttributes.m_szInitSize.cx <= 0) || (createAttributes.m_szInitSize.cy <= 0)) {
        return false;
    }

    //Window size (including shadow area) is in window coordinates
    szWindow = createAttributes.m_szInitSize;

    //Shadow margin is in DIP; convert it to window coordinates (screen coordinates)
    const DpiManager& anchorDpi = pAnchorWindow->Dpi();
    rcShadow.left = anchorDpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.left);
    rcShadow.top = anchorDpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.top);
    rcShadow.right = anchorDpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.right);
    rcShadow.bottom = anchorDpi.GetScaleWindowSize(createAttributes.m_rcShadowCorner.bottom);
    return true;
}

void Flyout::PositionAroundAnchor()
{
    Box* pRoot = GetRoot();
    ASSERT(pRoot != nullptr);
    if (pRoot == nullptr) {
        return;
    }
    Control* pAnchor = m_pAnchor.get();
    if (pAnchor == nullptr) {
        return;
    }

    //Anchor screen rectangle (screen coordinates)
    UiRect rcAnchor;
    if (!GetAnchorScreenRect(rcAnchor)) {
        return;
    }
    Window* pAnchorWindow = pAnchor->GetWindow();
    if (pAnchorWindow == nullptr) {
        return;
    }
    //All coordinate conversions use the anchor window's DPI: the flyout and anchor are necessarily on the same monitor,
    //using the anchor window as the reference avoids coordinate bias from inconsistent DPI state between the two windows
    const DpiManager& anchorDpi = pAnchorWindow->Dpi();

    //Use the work area of the monitor containing the anchor center as bounds (screen coordinates)
    UiPoint ptAnchorCenter((rcAnchor.left + rcAnchor.right) / 2, (rcAnchor.top + rcAnchor.bottom) / 2);
    UiRect rcWork;
    if (!GetMonitorWorkRect(ptAnchorCenter, rcWork) || rcWork.IsEmpty()) {
        return;
    }

    //Estimate window size: EstimateSize and control layout use the same coordinate system (physical pixels),
    //so first convert the work area screen coordinates into available space in that coordinate system
    UiRect rcWorkLayout = rcWork;
    anchorDpi.WindowSizeToClientSize(rcWorkLayout);
    UiSize szAvailable(rcWorkLayout.Width(), rcWorkLayout.Height());
    UiEstSize estSize = pRoot->EstimateSize(szAvailable);
    UiSize szWindowLayout = szAvailable;
    if (estSize.cx.IsInt32()) {
        szWindowLayout.cx = estSize.cx.GetInt32();
    }
    if (estSize.cy.IsInt32()) {
        szWindowLayout.cy = estSize.cy.GetInt32();
    }
    if (szWindowLayout.cx > rcWorkLayout.Width()) {
        szWindowLayout.cx = rcWorkLayout.Width();
    }
    if (szWindowLayout.cy > rcWorkLayout.Height()) {
        szWindowLayout.cy = rcWorkLayout.Height();
    }

    //Convert window size (including shadow area) and shadow padding to screen coordinates for the positioning and clamping calculations below
    UiSize szWindow = szWindowLayout;
    anchorDpi.ClientSizeToWindowSize(szWindow);
    UiPadding rcShadow = pRoot->GetPadding();
    anchorDpi.ClientSizeToWindowSize(rcShadow);

    Placement actual = m_placement;
    const UiPoint ptWindowPos = CalcWindowPos(rcAnchor, szWindow, rcShadow, m_placement, m_bAllowFlip, actual);
    m_actualPlacement = actual;

    //Adjust window position and size: under Wayland, popup windows (xdg_popup) cannot change size after being shown,
    //and when the size must change (e.g. the number of AutoComplete candidates changes), this function rebuilds the popup internally by hiding and re-showing it
    SetPopupWindowPos(UiRect(ptWindowPos.x, ptWindowPos.y, ptWindowPos.x + szWindow.cx, ptWindowPos.y + szWindow.cy),
                      m_bNoFocus ? ui::kSW_SHOW_NA : ui::kSW_SHOW_NORMAL);

    //After window positioning (which may change both position and size), notify the layout callback again:
    //content depending on window screen position (such as the Popover arrow) needs to be recalculated using the final position;
    //On SDL platforms (X11/Wayland/macOS), window moves may be completed asynchronously by the window manager,
    //and a window move message will notify again once the actual move occurs
    InvokeLayoutCallbacks();
}

void Flyout::StartDetectTimer()
{
    StopDetectTimer();

#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
    //Use the current button state as the initial value so the click that triggered the flyout is not misjudged as a new outside press before release
    m_bPointerDownLast = (::GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    m_bEscapeDownLast = (::GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
#else
    //SDL mode: likewise use the current button state as the initial value (to avoid misjudging the triggering click)
    m_bPointerDownLast = IsMouseButtonDownAny();
    m_bEscapeDownLast = IsEscapeKeyDown();
#endif

    //This polling task serves both outside-click detection in no-focus mode and position detection when following the anchor
    m_nDetectTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        UiBind(this, [this]() {
            m_nDetectTaskId = 0;
            OnDetectTick();
        }),
        kDetectIntervalMs);
}

void Flyout::StopDetectTimer()
{
    if (m_nDetectTaskId != 0) {
        GlobalManager::Instance().Thread().CancelTask(m_nDetectTaskId);
        m_nDetectTaskId = 0;
    }
}

void Flyout::InstallParentWindowFilter()
{
#if defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_SDL)
    if ((m_pParentWindow != nullptr) && (m_pParentWindowFilter == nullptr)) {
        m_pParentWindowFilter = std::make_unique<ParentWindowFilter>(this);
        m_pParentWindow->AddMessageFilter(m_pParentWindowFilter.get());
    }
#endif
}

void Flyout::RemoveParentWindowFilter()
{
    if (m_pParentWindowFilter != nullptr) {
        if (m_pParentWindow != nullptr) {
            m_pParentWindow->RemoveMessageFilter(m_pParentWindowFilter.get());
        }
        m_pParentWindowFilter.reset();
    }
}

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
void Flyout::OnParentWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (!m_bOpen || m_bClosing) {
        return;
    }
    switch (uMsg)
    {
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:
    {
        //Client-area mouse down: lParam is in client coordinates; convert to screen physical coordinates before evaluating
        if (!m_bAutoDismiss || !m_bClickOutsideDismiss || (m_pParentWindow == nullptr)) {
            return;
        }
        UiPoint ptScreen((int32_t)GET_X_LPARAM(lParam), (int32_t)GET_Y_LPARAM(lParam));
        m_pParentWindow->ClientToScreen(ptScreen);
        CheckCloseOnOutsidePoint(ptScreen);
        return;
    }
    case WM_NCLBUTTONDOWN:
    case WM_NCRBUTTONDOWN:
    case WM_NCMBUTTONDOWN:
    case WM_NCXBUTTONDOWN:
    {
        //Non-client (title bar/border, etc.) mouse down: lParam is already in screen physical coordinates
        if (!m_bAutoDismiss || !m_bClickOutsideDismiss) {
            return;
        }
        CheckCloseOnOutsidePoint(UiPoint((int32_t)GET_X_LPARAM(lParam), (int32_t)GET_Y_LPARAM(lParam)));
        return;
    }
    case WM_KILLFOCUS:
    {
        //Parent window lost keyboard focus: focus moving to this flyout is not an outside click (e.g. clicking a candidate,
        //after which the flyout closes normally through the candidate selection flow); focus moving to other windows/child windows (CEF child windows,
        //WebView2 child windows, windows of other processes) closes the flyout
        if (!m_bAutoDismiss || !m_bClickOutsideDismiss) {
            return;
        }
        HWND hFocus = (HWND)wParam;
        if (hFocus != nullptr) {
            HWND hFocusRoot = ::GetAncestor(hFocus, GA_ROOT);
            if ((hFocusRoot != nullptr) && (hFocusRoot == (HWND)GetWindowHandle())) {
                return;
            }
        }
        DoClose(CloseReason::kClickOutside);
        return;
    }
    case WM_ACTIVATE:
    {
        //Parent window deactivated by another window: close the flyout
        if (!m_bAutoDismiss || !m_bClickOutsideDismiss) {
            return;
        }
        if (LOWORD(wParam) == WA_INACTIVE) {
            //If the activation target is this flyout (clicking flyout content), it is not an "outside click"
            HWND hNewActive = (HWND)lParam;
            if ((hNewActive != nullptr) && (::GetAncestor(hNewActive, GA_ROOT) == (HWND)GetWindowHandle())) {
                return;
            }
            //Transient activation may occur during flyout creation/showing; this notification is processed only after the flyout is shown and the parent has restored foreground status,
            //at which point the parent is still the foreground window and has not been "deactivated by another window", so it must be ignored,
            //otherwise the flyout would be misjudged as an "outside click" and close right after opening
            HWND hForeground = ::GetForegroundWindow();
            if (m_pParentWindow != nullptr) {
                HWND hParent = (HWND)m_pParentWindow->GetWindowHandle();
                if ((hForeground != nullptr) && (hForeground == hParent)) {
                    return;
                }
            }
            if ((hForeground != nullptr) && (::GetAncestor(hForeground, GA_ROOT) == (HWND)GetWindowHandle())) {
                return;
            }
            DoClose(CloseReason::kClickOutside);
        }
        return;
    }
    case WM_KEYDOWN:
    {
        //Parent received Esc: close the flyout (do not intercept the key; the parent continues processing it)
        if (m_bAutoDismiss && (wParam == VK_ESCAPE)) {
            DoClose(CloseReason::kEscape);
        }
        return;
    }
    default:
        return;
    }
}
#endif // DUI_BUILD_FOR_WIN && !DUI_BUILD_FOR_SDL

bool Flyout::CheckCloseOnOutsidePoint(const UiPoint& ptScreen)
{
    //Hit testing uses the visible area (excluding window shadow); the shadow area is treated as "outside"
    if (IsPointInVisualArea(ptScreen)) {
        return false;
    }
    if (IsPointInAnchor(ptScreen)) {
        return false;
    }
    //When following the anchor, a press on "the scrollbar of the anchor's scroll container" is a scroll action (the flyout follows the anchor while scrolling),
    //so do not close it as an "outside click" then, or dragging the scrollbar would close the card being followed
    if (m_bFollowAnchor && IsPointOnAnchorScrollBar(ptScreen)) {
        return false;
    }
    DoClose(CloseReason::kClickOutside);
    return true;
}

void Flyout::OnDetectTick()
{
    if (!m_bOpen || m_bClosing) {
        return;
    }

    //Close when the window or parent window becomes invalid (destroyed/hidden/minimized)
    //(While suspended because the anchor is invisible, the window is intentionally hidden by this module and must not be closed as an "invalid window")
    if (!IsWindow() || (!m_bAnchorSuspended && !IsWindowVisible())) {
        DoClose(CloseReason::kAnchorLost);
        return;
    }
    if (m_pParentWindow != nullptr) {
        if (!m_pParentWindow->IsWindow() || !m_pParentWindow->IsWindowVisible() ||
            m_pParentWindow->IsWindowMinimized()) {
            DoClose(CloseReason::kAnchorLost);
            return;
        }
    }
    if (m_pAnchor == nullptr) {
        DoClose(CloseReason::kAnchorLost);
        return;
    }

    //Follow anchor: reposition the flyout when the anchor moves due to scrolling/layout changes; suspend the flyout when the anchor is clipped (scrolled out of view)
    if (m_bFollowAnchor) {
        if (!IsAnchorVisible()) {
            //Anchor is no longer visible (e.g. scrolled out of the scroll container's visible area): temporarily hide the flyout window but keep the flyout object and open state;
            //automatically restore display when the anchor becomes visible again (closing here would prevent the card from reappearing after scrolling back, contradicting user expectations)
            if (!m_bAnchorSuspended) {
                m_bAnchorSuspended = true;
                ShowWindow(kSW_HIDE);
            }
        }
        else if (m_bAnchorSuspended) {
            //Anchor visible again: reposition at the new location first, then show the window, avoiding "show then jump"
            m_bAnchorSuspended = false;
            UpdateAnchorPosition();
            ShowWindow(m_bNoFocus ? kSW_SHOW_NA : kSW_SHOW_NORMAL);
        }
        else {
            UiRect rcAnchorNow;
            if (GetAnchorScreenRect(rcAnchorNow) && (rcAnchorNow != m_rcAnchorScreenLast)) {
                //When repositioning, keep the direction from when it was opened without flipping: flyout content (e.g. the arrow and shadow) is generated for that direction,
                //flipping to the other side would mismatch the content; if space on that side is insufficient, PositionAroundAnchor clamps it into the work area
                const bool bAllowFlipOld = m_bAllowFlip;
                m_bAllowFlip = false;
                UpdateAnchorPosition();
                m_bAllowFlip = bAllowFlipOld;
            }
        }
    }

    if (m_bAutoDismiss) {
        //Close on a press edge of any mouse button when the hit point is neither inside the flyout nor on the anchor
        //(do not swallow this click: the message continues to the clicked target window, e.g. another trigger button)
        const bool bPointerDown = IsMouseButtonDownAny();
        const bool bPointerPressed = bPointerDown && !m_bPointerDownLast;
        m_bPointerDownLast = bPointerDown;
        if (bPointerPressed && m_bClickOutsideDismiss) {
            UiPoint ptCursor;
            GetCursorPos(ptCursor);
            //Fallback path: normally already closed synchronously by the parent window message filter; the periodic check is kept here
            //for scenarios where the parent window cannot receive messages (e.g. the click is consumed directly by a window of another process or a native child window)
            if (CheckCloseOnOutsidePoint(ptCursor)) {
                return;
            }
        }

        //Press edge of the Esc key
        const bool bEscapeDown = IsEscapeKeyDown();
        const bool bEscapePressed = bEscapeDown && !m_bEscapeDownLast;
        m_bEscapeDownLast = bEscapeDown;
        if (bEscapePressed) {
            DoClose(CloseReason::kEscape);
            return;
        }
    }

    if (m_bOpen && !m_bClosing) {
        m_nDetectTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
            kThreadUI,
            UiBind(this, [this]() {
                m_nDetectTaskId = 0;
                OnDetectTick();
            }),
            kDetectIntervalMs);
    }
}

void Flyout::DoClose(CloseReason reason)
{
    if (m_bClosing) {
        return;
    }
    m_bClosing = true;
    m_bOpen = false;

    StopDetectTimer();
    RemoveParentWindowFilter();

    if (s_pActiveFlyout == this) {
        s_pActiveFlyout = nullptr;
    }

    //Trigger the callback before the window actually closes
    std::vector<FlyoutEvent> callbacks = m_closedCallbacks;
    for (const FlyoutEvent& callback : callbacks) {
        callback(reason);
    }

    //In no-focus mode, clicking flyout content causes the framework to move native keyboard focus to the flyout window
    //(the "ensure the clicked window has input focus" logic in Window::OnButtonDown), while window closing is
    //asynchronous (CloseWnd internally posts WM_CLOSE): if focus is not returned to the parent before closing,
    //native focus is lost after the flyout is destroyed, and edit boxes in the parent cannot receive keyboard messages even though they hold framework virtual focus
    //(manifesting as "cannot continue typing after clicking a candidate").
    //Only restore when "the flyout itself holds focus, the parent is still foreground and does not yet hold focus", to avoid stealing focus from other windows
    //or from child windows inside the parent (such as a CEF native child window).
    if (m_bNoFocus && IsWindowForeground() &&
        (m_pParentWindow != nullptr) && !m_pParentWindow->IsWindowFocused()) {
        if (!m_pParentWindow->IsWindowForeground()) {
            m_pParentWindow->SetWindowForeground();
        }
        m_pParentWindow->SetWindowFocus();
    }

    if (IsWindow()) {
        CloseWnd();
    }
}

} // namespace ui
