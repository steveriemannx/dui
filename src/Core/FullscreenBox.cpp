#include "dui/Core/FullscreenBox.h"
#include "dui/Core/Window.h"
#include "dui/Control/Button.h"
#include <memory>

namespace ui 
{
FullscreenBox::FullscreenBox(Window* pWindow) :
    Box(pWindow),
    m_nOldItemIndex(0),
    m_bWindowMaximized(false),
    m_bWindowFullscreen(false)
{
    //Disable the control's own padding
    SetEnableControlPadding(false);

    //The background color defaults to white (if no background color is set, the window may appear transparent in some cases, e.g. when the WebView2 control's web page is fullscreen)
    SetBkColor("white");

    //Save the original state of the window
    if (pWindow != nullptr) {
        m_bWindowMaximized = pWindow->IsWindowMaximized();
        m_bWindowFullscreen = pWindow->IsWindowFullscreen();
    }
}

FullscreenBox::~FullscreenBox()
{
    // WindowRoot (or the direct caller) owns the original root; this container
    // only borrows it while control fullscreen is active.
    m_pOldRoot.reset();
}

std::string FullscreenBox::GetType() const { return "FullscreenBox"; }

bool FullscreenBox::EnterControlFullscreen(Box* pOldRoot, Control* pFullscreenControl, const std::string& exitButtonClass)
{
    if ((pOldRoot == nullptr) || (pFullscreenControl == nullptr)) {
        return false;
    }

    if (m_pFullscreenControl != nullptr) {
        return false;
    }
    if (m_pOldParent != nullptr) {
        return false;
    }
    if (m_pOldRoot != nullptr) {
        return false;
    }

    //Extract the control and its owner from the original container
    std::unique_ptr<Control> ownedControl = RemoveControlFromBox(pFullscreenControl);
    if (!ownedControl) {
        return false;
    }

    //Add it to the fullscreen container before hiding the old root
    if (!AddOwnedItem(std::move(ownedControl))) {
        m_pOldParent.reset();
        m_nOldItemIndex = 0;
        m_rcOldMargin.Clear();
        return false;
    }

    //Hide the original control; pOldRoot remains owned by the caller
    pOldRoot->SetVisible(false);
    m_pOldRoot = pOldRoot;
    m_pFullscreenControl = pFullscreenControl;
    pFullscreenControl->SetVisible(true);

    //Set the "exit fullscreen" button
    UpdateExitFullscreenBtn(exitButtonClass);
    return true;
}

bool FullscreenBox::UpdateControlFullscreen(Control* pFullscreenControl, const std::string& exitButtonClass)
{
    if (pFullscreenControl == nullptr) {
        return false;
    }
    //Restore the old fullscreen control
    RestoreControlToBox();

    //Extract the control and its owner from its original container
    std::unique_ptr<Control> ownedControl = RemoveControlFromBox(pFullscreenControl);
    if (!ownedControl) {
        return false;
    }
    if (!AddOwnedItem(std::move(ownedControl))) {
        m_pOldParent.reset();
        m_nOldItemIndex = 0;
        m_rcOldMargin.Clear();
        return false;
    }
    m_pFullscreenControl = pFullscreenControl;
    pFullscreenControl->SetVisible(true);

    //Set the "exit fullscreen" button
    UpdateExitFullscreenBtn(exitButtonClass);
    return true;
}

void FullscreenBox::ExitControlFullscreen()
{
    //Restore the old fullscreen control
    RestoreControlToBox();

    m_pOldRoot.reset();
    m_pExitFullscreenBtn.reset();
    m_exitButtonClass.clear();
}

std::unique_ptr<Control> FullscreenBox::RemoveControlFromBox(Control* pFullscreenControl)
{
    if (pFullscreenControl == nullptr) {
        return nullptr;
    }
    Box* pOldParent = pFullscreenControl->GetParent();
    if (pOldParent == nullptr) {
        return nullptr;
    }
    //Record the index in the parent container before detaching
    const size_t nOldItemIndex = pOldParent->GetItemIndex(pFullscreenControl);
    if (!Box::IsValidItemIndex(nOldItemIndex)) {
        return nullptr;
    }
    //Detach the owned control from the original parent container
    std::unique_ptr<Control> ownedControl = pOldParent->DetachOwnedItem(pFullscreenControl);
    if (!ownedControl) {
        return nullptr;
    }
    m_pOldParent = pOldParent;
    m_nOldItemIndex = nOldItemIndex;
    //Save the outer margin
    m_rcOldMargin = pFullscreenControl->GetMargin();
    return ownedControl;
}

void FullscreenBox::RestoreControlToBox()
{
    if ((m_pOldParent != nullptr) && (m_pFullscreenControl != nullptr)) {
        //Detach it from the fullscreen container and return ownership to this scope
        std::unique_ptr<Control> ownedControl = DetachOwnedItem(m_pFullscreenControl.get());
        if (ownedControl) {
            //Restore the original outer margin
            ownedControl->SetMargin(m_rcOldMargin, false);

            //Restore it to the original container; clamp the remembered index if
            //the original container changed while the control was fullscreen.
            const size_t nItemCount = m_pOldParent->GetItemCount();
            const size_t nRestoreIndex = (m_nOldItemIndex <= nItemCount) ? m_nOldItemIndex : nItemCount;
            m_pOldParent->AddOwnedItemAt(std::move(ownedControl), nRestoreIndex);
        }
    }
    m_pFullscreenControl.reset();
    m_pOldParent.reset();
    m_nOldItemIndex = 0;
    m_rcOldMargin.Clear();
}

void FullscreenBox::UpdateExitFullscreenBtn(const std::string& exitButtonClass)
{
    if (m_exitButtonClass == exitButtonClass) {
        if (m_exitButtonClass.empty()) {
            if (m_pExitFullscreenBtn != nullptr) {
                RemoveItem(m_pExitFullscreenBtn.get());
                m_pExitFullscreenBtn.reset();
            }
            return;
        }
        else {
            if (m_pExitFullscreenBtn != nullptr) {
                return;
            }
        }
    }
    if (m_pExitFullscreenBtn != nullptr) {
        RemoveItem(m_pExitFullscreenBtn.get());
        m_pExitFullscreenBtn.reset();
    }

    m_exitButtonClass = exitButtonClass;
    if (!exitButtonClass.empty()) {
        std::unique_ptr<Button> pButton = std::make_unique<Button>(GetWindow());
        Button* pButtonRaw = pButton.get();
        if (!AddOwnedItem(std::move(pButton))) {
            return;
        }
        m_pExitFullscreenBtn = pButtonRaw;
        pButtonRaw->SetClass(exitButtonClass);

        pButtonRaw->AttachClick([this](const EventArgs&) {
            //Exit fullscreen
            if (GetWindow()) {
                GetWindow()->ExitControlFullscreen();
            }
            return true;
            });
    }
}

void FullscreenBox::ProcessFullscreenButtonMouseMove(const UiPoint& pt)
{
    if (m_pExitFullscreenBtn != nullptr) {
        Control* pExitFullscreenBtn = m_pExitFullscreenBtn.get();
        if (pExitFullscreenBtn->GetRect().ContainsPt(pt)) {
            pExitFullscreenBtn->SetFadeVisible(true);
        }
        else if (pExitFullscreenBtn->GetAlpha() > 0) {
            pExitFullscreenBtn->SetFadeVisible(false);
        }
    }
}

Control* FullscreenBox::GetFullscreenControl() const
{
    return m_pFullscreenControl.get();
}

Box* FullscreenBox::GetOldRoot() const
{
    return m_pOldRoot.get();
}

bool FullscreenBox::IsWindowOldMaximized() const
{
    return m_bWindowMaximized;
}

bool FullscreenBox::IsWindowOldFullscreen() const
{
    return m_bWindowFullscreen;
}

} // namespace ui
