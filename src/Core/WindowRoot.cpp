#include "dui/Core/WindowRoot.h"
#include "dui/Core/Window.h"
#include "dui/Core/FullscreenBox.h"
#include "dui/Core/Shadow.h"
#include "dui/Core/Control.h"
#include "dui/Core/ControlFinder.h"
#include "dui/Core/DpiManager.h"
#include <memory>

#ifdef DUI_BUILD_FOR_WIN
    #include "dui/Utils/ApiWrapper_Windows.h"
#endif

namespace ui
{

WindowRoot::WindowRoot(Window* pWindow):
    m_pWindow(pWindow),
    m_bControlFullscreen(false),
    m_pControlFinder(nullptr)
{
}

WindowRoot::~WindowRoot()
{
    Clear();
}

void WindowRoot::Clear()
{
    // Destroy the root hierarchy before the Shadow it may point back to.
    ClearRoot();
    ClearShadow();
}

void WindowRoot::ClearRoot()
{
    m_pRoot.reset();
    m_pSuspendedRoot.reset();
    m_bControlFullscreen = false;
}

void WindowRoot::ClearShadow()
{
    m_shadow.reset();
}

Box* WindowRoot::GetRoot() const
{
    return m_pRoot.get();
}

Box* WindowRoot::GetXmlRoot() const
{
    Box* pXmlRoot = nullptr;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pXmlRoot = pShadow->GetAttachedXmlRoot();
    }
    if (pXmlRoot == nullptr) {
        pXmlRoot = m_pRoot.get();
    }
    return pXmlRoot;
}

void WindowRoot::CreateShadow(bool bLayeredWindow)
{
    if (m_shadow != nullptr) {
        return;
    }
    m_shadow = std::make_unique<Shadow>(m_pWindow, bLayeredWindow);
}

Shadow* WindowRoot::GetShadow() const
{
    // May be null before the window is created (before CreateShadow is called in CreateWnd);
    // treat it as "no shadow" in that case; WindowBuilder supports parsing attributes before window creation.
    if (m_bControlFullscreen) {
        FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
        if (pFullscreenBox != nullptr) {
            return nullptr;
        }
    }
    return m_shadow.get();
}

bool WindowRoot::IsControlFullscreen() const
{
    return m_bControlFullscreen;
}

void WindowRoot::SetControlFinder(ControlFinder* pControlFinder)
{
    m_pControlFinder = pControlFinder;
}

bool WindowRoot::AttachBoxOwned(std::unique_ptr<Box> pRoot)
{
    if ((pRoot != nullptr) && (pRoot.get() == m_pRoot.get())) {
        // The active root is already owned here; keep the single owner and
        // release the duplicate raw handle supplied by the caller.
        pRoot.release();
        if (m_pControlFinder != nullptr) {
            m_pControlFinder->SetRoot(m_pRoot.get());
        }
        return true;
    }
    ClearRoot();
    m_pRoot = std::move(pRoot);
    if (m_pControlFinder != nullptr) {
        m_pControlFinder->SetRoot(m_pRoot.get());
    }
    return true;
}

bool WindowRoot::AttachBox(Box* pRoot)
{
    if ((pRoot != nullptr) && (pRoot == m_pRoot.get())) {
        if (m_pControlFinder != nullptr) {
            m_pControlFinder->SetRoot(m_pRoot.get());
        }
        return true;
    }
    return AttachBoxOwned(std::unique_ptr<Box>(pRoot));
}

std::unique_ptr<Box> WindowRoot::AttachShadowOwned(std::unique_ptr<Box> pRoot)
{
    if (pRoot != nullptr) {
        // Save its Margin value
        m_rcXmlRootMargin = pRoot->GetMargin();
    }
    else {
        m_rcXmlRootMargin.Clear();
    }
    m_rcXmlRootMargin.Validate();

    Shadow* pShadow = GetShadow();
    ASSERT(pShadow != nullptr);
    if (pShadow != nullptr) {
        return pShadow->AttachShadowOwned(std::move(pRoot));
    }
    return pRoot;
}

Box* WindowRoot::AttachShadow(Box* pRoot)
{
    return AttachShadowOwned(std::unique_ptr<Box>(pRoot)).release();
}

void WindowRoot::ProcessWindowShadowTypeChanged()
{
    Shadow* pShadow = GetShadow();
    if (pShadow == nullptr) {
        return;
    }
    if (m_pRoot == nullptr) {
        return;// Not bound yet
    }
    // While a control is fullscreen, disallow shadow-related operations
    if (m_bControlFullscreen) {
        return;
    }
    FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
    if (pFullscreenBox != nullptr) {
        return;
    }

    if (pShadow->IsShadowAttached() && !pShadow->IsSystemShadowEnabled()) {
        // Binding is needed
        if (!pShadow->HasShadowBox()) {
            std::unique_ptr<Box> pNewRoot = pShadow->AttachShadowOwned(std::move(m_pRoot));
            m_pRoot = std::move(pNewRoot);
            if (m_pControlFinder != nullptr) {
                m_pControlFinder->SetRoot(m_pRoot.get());
            }
        }
    }
    else {
        // Binding is not needed
        if ( pShadow->HasShadowBox() &&
             (pShadow->GetShadowBox() == m_pRoot.get()) &&
             (pShadow->GetAttachedXmlRoot() != nullptr)) {
            std::unique_ptr<Box> pNewRoot = pShadow->DetachShadowOwned();
            if (pNewRoot != nullptr) {
                // Destroy the now-empty shadow container owned by this root slot.
                m_pRoot.reset();
                m_pRoot = std::move(pNewRoot);
                if (m_pControlFinder != nullptr) {
                    m_pControlFinder->SetRoot(m_pRoot.get());
                }
            }
        }
    }

    // Check the system shadow border settings
    UpdateXmlRootMargin();

    // Redraw the window; otherwise drawing anomalies occur
    m_pWindow->InvalidateAll();
}

void WindowRoot::SetShadowAttached(bool bShadowAttached)
{
    ASSERT(!IsControlFullscreen());    
    if (IsControlFullscreen()) {
        return;
    }
    if (bShadowAttached) {
        ASSERT(!m_pWindow->IsUseSystemCaption());
        if (m_pWindow->IsUseSystemCaption()) {
            return;
        }
    }
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowAttached(bShadowAttached);
        ProcessWindowShadowTypeChanged();
    }
}

bool WindowRoot::IsShadowAttached() const
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        return pShadow->IsShadowAttached();
    }
    else {
        return false;
    }
}

void WindowRoot::SetShadowType(ShadowType nShadowType)
{
    ASSERT(!IsControlFullscreen());
    if (IsControlFullscreen()) {
        return;
    }
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowType(nShadowType);
        ProcessWindowShadowTypeChanged();
    }
}

ShadowType WindowRoot::GetShadowType() const
{
    ShadowType nShadowType = ShadowType::kShadowDefault;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        nShadowType = pShadow->GetShadowType();
    }
    return nShadowType;
}

std::string WindowRoot::GetShadowImage() const
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        return pShadow->GetShadowImage();
    }
    else {
        return std::string();
    }
}

void WindowRoot::SetShadowImage(const std::string& shadowImage)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowImage(shadowImage);
    }
}

void WindowRoot::SetShadowBorderSize(int32_t nShadowBorderSize)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowBorderSize(nShadowBorderSize);
    }
}

int32_t WindowRoot::GetShadowBorderSize() const
{
    int32_t nShadowBorderSize = 0;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        nShadowBorderSize = pShadow->GetShadowBorderSize();
    }
    return nShadowBorderSize;
}

void WindowRoot::SetShadowBorderColor(const std::string& shadowBorderColor)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowBorderColor(shadowBorderColor);
    }
}

std::string WindowRoot::GetShadowBorderColor() const
{
    std::string shadowBorderColor;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        shadowBorderColor = pShadow->GetShadowBorderColor();
    }
    return shadowBorderColor;
}

UiPadding WindowRoot::GetCurrentShadowCorner() const
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        return pShadow->GetCurrentShadowCorner();
    }
    else {
        return UiPadding();
    }
}

UiPadding WindowRoot::GetShadowCorner() const
{
    UiPadding rcShadowCorner;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        rcShadowCorner = pShadow->GetShadowCorner();
    }
    return rcShadowCorner;
}

void WindowRoot::SetShadowCorner(const UiPadding& rcShadowCorner)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowCorner(rcShadowCorner);
    }
}

void WindowRoot::SetShadowBorderRound(UiSize szBorderRound)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetShadowBorderRound(szBorderRound);
    }
}

UiSize WindowRoot::GetShadowBorderRound() const
{
    UiSize szBorderRound;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        szBorderRound = pShadow->GetShadowBorderRound();
    }
    return szBorderRound;
}

void WindowRoot::SetEnableShadowSnap(bool bEnable)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetEnableShadowSnap(bEnable);
    }
}

bool WindowRoot::IsEnableShadowSnap() const
{
    bool bRet = false;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        bRet = pShadow->IsEnableShadowSnap();
    }
    return bRet;
}

void WindowRoot::SetWindowPosSnap(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetWindowPosSnap(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
    }
}

void WindowRoot::ClearImageCache()
{
    Control* pRoot = nullptr;
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pRoot = pShadow->GetShadowBox();
    }
    if (pRoot == nullptr) {
        pRoot = m_pRoot.get();
    }
    if (pRoot != nullptr) {
        pRoot->ClearImageCache();
    }
}

void WindowRoot::ChangeDpiScale(const DpiManager& dpi, uint32_t nOldScaleFactor, uint32_t nNewScaleFactor)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->ChangeDpiScale(dpi, nOldScaleFactor, nNewScaleFactor);
    }
}

UiMargin WindowRoot::GetWindowMaximizedMargin() const
{
    if (m_pWindow->IsUseSystemCaption() || !m_pWindow->IsWindowMaximized() || m_pWindow->IsWindowFullscreen()) {
        // With the system title bar, no adjustment is needed in fullscreen or non-maximized mode
        return UiMargin();
    }
    UiRect rcWindow;
    m_pWindow->GetWindowRect(rcWindow);
    UiRect rcClientRect;
    m_pWindow->GetClientRect(rcClientRect);
    int32_t cxClient = rcClientRect.Width();
    int32_t cyClient = rcClientRect.Height();
    const DpiManager& dpi = m_pWindow->Dpi();
    if (dpi.HasPixelDensity()) {
        dpi.UnscaleInt(cxClient);
        dpi.UnscaleInt(cyClient);
        dpi.ScaleWindowSize(cxClient);
        dpi.ScaleWindowSize(cyClient);
    }
    UiMargin rcFullscreenMargin;
    if ((cxClient == rcWindow.Width()) && (cyClient == rcWindow.Height())) { // Only needs handling when the client area size matches the window size
        // When maximized, set the outer margin so client content does not overflow the screen
        UiRect rcWork;
        m_pWindow->GetMonitorWorkRect(rcWork);
        if (rcWindow.left < rcWork.left) {
            rcFullscreenMargin.left = rcWork.left - rcWindow.left;
        }
        if (rcWindow.top < rcWork.top) {
            rcFullscreenMargin.top = rcWork.top - rcWindow.top;
        }
        if (rcWindow.right > rcWork.right) {
            rcFullscreenMargin.right = rcWindow.right - rcWork.right;
        }
        if (rcWindow.bottom > rcWork.bottom) {
            rcFullscreenMargin.bottom = rcWindow.bottom - rcWork.bottom;
        }
        if (dpi.HasPixelDensity()) {
            rcFullscreenMargin.left = (int32_t)std::round(rcFullscreenMargin.left * dpi.GetPixelDensity());
            rcFullscreenMargin.top = (int32_t)std::round(rcFullscreenMargin.top * dpi.GetPixelDensity());
            rcFullscreenMargin.right = (int32_t)std::round(rcFullscreenMargin.right * dpi.GetPixelDensity());
            rcFullscreenMargin.bottom = (int32_t)std::round(rcFullscreenMargin.bottom * dpi.GetPixelDensity());
        }        
    }
    rcFullscreenMargin.Validate();
    return rcFullscreenMargin;
}

void WindowRoot::UpdateXmlRootMargin()
{
    FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
    if (pFullscreenBox != nullptr) {
        return;
    }
    if (m_pWindow->IsWindowMinimized()) {
        // Window is minimized; no update needed
        return;
    }
    Box* pXmlRoot = GetXmlRoot();
    if (pXmlRoot == nullptr) {
        return;
    }
    Shadow* pShadow = GetShadow();
    if (pShadow == nullptr) {
        return;
    }
    UiMargin rcWindowBorderMargin; // Outer margin of the root container
    if (pShadow->IsShadowAttached()      &&
        m_pWindow->IsUseSystemShadow()   &&
        !m_pWindow->IsChildWindow()      &&
        !m_pWindow->IsUseSystemCaption() &&
        !m_pWindow->IsWindowMaximized()  &&
        !m_pWindow->IsWindowFullscreen()) {
        // When not maximized, a visual border on the window edge occupies the client area and covers client content (for example, a border set on the root container is covered)
        const int32_t nShadowFrameBorderSize = m_pWindow->NativeWnd()->GetSystemShadowFrameBorderSize();
        rcWindowBorderMargin.left = nShadowFrameBorderSize;
        rcWindowBorderMargin.top = nShadowFrameBorderSize;
        rcWindowBorderMargin.right = nShadowFrameBorderSize;
        rcWindowBorderMargin.bottom = nShadowFrameBorderSize;
    }
    rcWindowBorderMargin.Validate(); // Margin needed for the window border occupation
    UiMargin originXmlRootMargin = m_rcXmlRootMargin;       // Original Margin of the XML Root Box
    UiMargin maximizedMargin = GetWindowMaximizedMargin();  // Margin needed when the window is maximized or fullscreen (the window edge overflows the visible area)
    UiMargin rcRootBoxMargin;
    rcRootBoxMargin.left = originXmlRootMargin.left + maximizedMargin.left + rcWindowBorderMargin.left;
    rcRootBoxMargin.right = originXmlRootMargin.right + maximizedMargin.right + rcWindowBorderMargin.right;
    rcRootBoxMargin.top = originXmlRootMargin.top + maximizedMargin.top + rcWindowBorderMargin.top;
    rcRootBoxMargin.bottom = originXmlRootMargin.bottom + maximizedMargin.bottom + rcWindowBorderMargin.bottom;

    UiMargin rcMargin = pXmlRoot->GetMargin();
    if (rcRootBoxMargin != rcMargin) {
        pXmlRoot->SetMargin(rcRootBoxMargin, false);
    }
}

void WindowRoot::ProcessWindowMaximized()
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->MaximizedOrRestored(true);
    }
    ProcessWindowResized();
}

void WindowRoot::ProcessWindowRestored()
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->MaximizedOrRestored(false);
    }
    ProcessWindowResized();
}

void WindowRoot::ProcessWindowResized()
{
    UpdateXmlRootMargin();
}

void WindowRoot::ProcessWindowEnterFullscreen()
{
    ProcessWindowResized();
}

void WindowRoot::ProcessWindowExitFullscreen()
{
    FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
    if (pFullscreenBox != nullptr) {
        // Restore the fullscreen control into the suspended root while both
        // containers are still alive, then destroy FullscreenBox and resume
        // ownership of the original root.
        pFullscreenBox->ExitControlFullscreen();
        m_pRoot.reset();
        m_pRoot = std::move(m_pSuspendedRoot);
        ASSERT(m_pRoot != nullptr);
        if (m_pRoot != nullptr) {
            m_pRoot->SetVisible(true);
        }
        if (m_pControlFinder != nullptr) {
            m_pControlFinder->SetRoot(m_pRoot.get());
        }
    }
    m_bControlFullscreen = false;
    ProcessWindowResized();
}

void WindowRoot::ProcessFullscreenButtonMouseMove(const UiPoint& pt)
{
    FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
    if (pFullscreenBox != nullptr) {
        pFullscreenBox->ProcessFullscreenButtonMouseMove(pt);
    }
}

bool WindowRoot::EnterControlFullscreen(Control* pFullscreenControl, const std::string& exitButtonClass)
{
    ASSERT(m_pSuspendedRoot == nullptr);
    std::unique_ptr<FullscreenBox> pFullscreenBox = std::make_unique<FullscreenBox>(m_pWindow);
    if (pFullscreenBox->EnterControlFullscreen(m_pRoot.get(), pFullscreenControl, exitButtonClass)) {
        // Successfully entered control fullscreen state; keep the original root
        // alive and owned while FullscreenBox borrows it.
        m_pSuspendedRoot = std::move(m_pRoot);
        m_pRoot = std::move(pFullscreenBox);
        if (m_pControlFinder != nullptr) {
            m_pControlFinder->SetRoot(m_pRoot.get());
        }
        m_bControlFullscreen = true;
        return true;
    }
    else {
        m_bControlFullscreen = false;
        return false;
    }
}

bool WindowRoot::SetFullscreenControl(Control* pFullscreenControl, const std::string& exitButtonClass)
{
    ASSERT(pFullscreenControl != nullptr);
    if (pFullscreenControl == nullptr) {
        return false;
    }
    ASSERT(m_pRoot != nullptr);
    if (m_pRoot == nullptr) {
        return false;
    }
    ASSERT(m_pRoot.get() != pFullscreenControl);
    if (m_pRoot.get() == pFullscreenControl) {
        return false;
    }

    bool bRet = false;
    FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
    if (pFullscreenBox != nullptr) {
        // Already in control fullscreen state
        if (pFullscreenBox->GetFullscreenControl() == pFullscreenControl) {
            return true;
        }
        ASSERT(m_bControlFullscreen);
        ASSERT(m_pWindow->IsWindowFullscreen());
        ASSERT(m_pRoot.get() == pFullscreenBox);
        ASSERT((m_pControlFinder != nullptr) && (m_pControlFinder->GetRoot() == pFullscreenBox));
        if (m_bControlFullscreen && m_pWindow->IsWindowFullscreen() &&
            (m_pRoot.get() == pFullscreenBox) &&
            (m_pControlFinder != nullptr) && (m_pControlFinder->GetRoot() == pFullscreenBox)) {
            // Only switch the fullscreen control without changing the fullscreen state
            if (pFullscreenBox->UpdateControlFullscreen(pFullscreenControl, exitButtonClass)) {
                // Reset control state
                m_pWindow->ClearInputStatus();
                // Set focus
                pFullscreenControl->SetFocus();
                bRet = true;
            }
        }
    }
    else {
        // Previously not in control fullscreen state
        if (EnterControlFullscreen(pFullscreenControl, exitButtonClass)) {
            // Window enters fullscreen state
            if (m_pWindow->EnterFullscreen()) {
                // Reset control state
                m_pWindow->ClearInputStatus();
                // Set focus
                pFullscreenControl->SetFocus();
                bRet = true;
            }
            else {
                // The window cannot enter fullscreen (popup window, fixed-size tool window, etc.): roll back the control fullscreen state,
                // to avoid an inconsistent state where the control is fullscreen but the window is not
                ProcessWindowExitFullscreen();
                // Reset control state (consistent with the handling on successful entry into fullscreen)
                m_pWindow->ClearInputStatus();
                bRet = false;
            }
        }
    }
    return bRet;
}

Control* WindowRoot::GetFullscreenControl() const
{
    if (m_bControlFullscreen) {
        FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
        if (pFullscreenBox != nullptr) {
            return pFullscreenBox->GetFullscreenControl();
        }
    }
    return nullptr;
}

void WindowRoot::ExitControlFullscreen()
{
    if (m_bControlFullscreen) {
        FullscreenBox* pFullscreenBox = dynamic_cast<FullscreenBox*>(m_pRoot.get());
        if (pFullscreenBox != nullptr) {
            // Exit control fullscreen
            bool bWindowOldFullscreen = pFullscreenBox->IsWindowOldFullscreen();
            ProcessWindowExitFullscreen();
            if (bWindowOldFullscreen) {
                // The window was already fullscreen; no need to exit window fullscreen state
                return;
            }
        }
    }
    // Exit window fullscreen
    m_pWindow->ExitFullscreen();
}

} // namespace ui
