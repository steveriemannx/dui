#include "dui/Core/Shadow.h"
#include "dui/Core/Box.h"
#include "dui/Core/Window.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/ClickThrough.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include <memory>

#if defined(DUI_BUILD_FOR_WIN)
    #include <VersionHelpers.h>
#endif

namespace ui 
{

class ShadowBox : public Box
{
    typedef Box BaseClass;
public:
    ShadowBox(Window* pWindow, Shadow* pShadow):
        Box(pWindow),
        m_pShadow(pShadow)
    {
        // Disable the control's own padding; otherwise the shadow cannot be drawn
        SetEnableControlPadding(false);
    }
    virtual std::string GetType() const override { return "ShadowBox"; }

    // Draw child controls inside the container
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override
    {
        UiRect rcTemp;
        if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
            return;
        }
        UiPadding rcPadding;
        if (m_pShadow != nullptr) {
            rcPadding = m_pShadow->GetCurrentShadowCorner();
        }
        UiRect rcRect = GetRect();
        rcRect.Deflate(rcPadding);
        // Set the client area clip region to avoid covering the shadow
        AutoClip rectClip(pRender, rcRect, true);

        UiSize borderRound;
        if (m_pShadow != nullptr) {
            borderRound = m_pShadow->GetShadowBorderRound();
        }
        if (GetWindow() != nullptr) {
            GetWindow()->Dpi().ScaleSize(borderRound);
        }
        float fRoundWidth = (float)borderRound.cx;
        float fRoundHeight = (float)borderRound.cy;
        bool bRoundClip = (borderRound.cx > 0) && (borderRound.cy > 0);
        if (rcPadding.IsEmpty()) {
            bRoundClip = false;
        }
        // Set the rounded client area clip region to avoid covering the shadow
        AutoClip roundClip(pRender, rcRect, fRoundWidth, fRoundHeight, bRoundClip);

        // Draw child controls
        BaseClass::PaintChild(pRender, rcPaint);
    }

    /** Calculate the control size (width and height)
        If an image is set and either width or height is set to auto, the final size is calculated from the image size and text size
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated control size, including padding (Box) but excluding margin
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable) override
    {
        UiFixedSize fixedSize;
        UiEstSize returnEstSize;
        if (!PreEstimateSize(szAvailable, fixedSize, returnEstSize)) {
            return returnEstSize;
        }

        // Size of child controls, including padding but not margin; includes the shadow size itself (i.e. Box padding)
        UiSize64 layoutSize = GetLayout()->EstimateLayoutSize(m_items, szAvailable);
        UiSize sizeByChild(ui::TruncateToInt32(layoutSize.cx), ui::TruncateToInt32(layoutSize.cy));

        SetReEstimateSize(false);
        for (auto pControl : m_items) {
            ASSERT(pControl != nullptr);
            if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
                continue;
            }
            if ((pControl->GetFixedWidth().IsAuto()) ||
                (pControl->GetFixedHeight().IsAuto())) {
                if (pControl->IsReEstimateSize(szAvailable)) {
                    SetReEstimateSize(true);
                    break;
                }
            }
        }
        if (fixedSize.cx.IsAuto()) {
            fixedSize.cx.SetInt32(sizeByChild.cx);
        }
        if (fixedSize.cy.IsAuto()) {
            fixedSize.cy.SetInt32(sizeByChild.cy);
        }

        UiEstSize estSize = MakeEstSize(fixedSize);
        SetEstimateSize(estSize, szAvailable);
        return estSize;
    }

    virtual void PaintBkImage(IRender* pRender) override
    {
        if (pRender == nullptr) {
            return;
        }
        if ((m_pShadow == nullptr) || !m_pShadow->IsShadowAttached()) {
            BaseClass::PaintBkImage(pRender);
        }
        else {
            Image* pBkImage = GetBkImagePtr();
            Window* pWindow = GetWindow();
            if ((pBkImage != nullptr) && (pWindow != nullptr)) {
                UiRect destRect = GetRect();
                if (m_pShadow->IsEnableShadowSnap()) {
                    UiPadding rcShadowCorner = pWindow->GetCurrentShadowCorner();
                    UiPadding rcRealCorner = m_pShadow->GetShadowCorner();
                    pWindow->Dpi().ScalePadding(rcRealCorner);

                    // When the window is snapped to an edge, the shadow needs to stretch to the window edge
                    if (rcShadowCorner.top == 0) {
                        destRect.top -= rcRealCorner.top;
                    }
                    if (rcShadowCorner.left == 0) {
                        destRect.left -= rcRealCorner.left;
                    }
                    if (rcShadowCorner.right == 0) {
                        destRect.right += rcRealCorner.right;
                    }
                    if (rcShadowCorner.bottom == 0) {
                        destRect.bottom += rcRealCorner.bottom;
                    }
                }
                PaintImage(pRender, pBkImage, "", DUI_NOSET_VALUE, nullptr, &destRect);
            }

            // Draw border
            if (m_pShadow != nullptr) {
                Box* pXmlRoot = m_pShadow->GetAttachedXmlRoot();
                int32_t nShadowBorderSize = m_pShadow->GetShadowBorderSize();  // Border size (centered on the XmlRoot Box rectangle, one pixel on each side of the centerline)
                std::string shadowBorderColor = m_pShadow->GetShadowBorderColor(); // Border color (close to the default Win11 window border color)
                UiColor dwBorderColor;
                if (!shadowBorderColor.empty() && (nShadowBorderSize > 0)) {
                    dwBorderColor = GetUiColor(shadowBorderColor);
                }
                if ((pXmlRoot != nullptr) && (nShadowBorderSize > 0) && !dwBorderColor.IsEmpty()) {                 
                    float fBorderSize = Dpi().GetScaleFloat(nShadowBorderSize);
                    const UiSize borderRound = m_pShadow->GetShadowBorderRound();   // Corner radius

                    float rx = Dpi().GetScaleFloat(borderRound.cx);
                    float ry = Dpi().GetScaleFloat(borderRound.cy);
                    
                    UiRect rcPos = pXmlRoot->GetPos();
                    if (!rcPos.IsEmpty()) {
                        UiRectF rcRoot((float)rcPos.left, (float)rcPos.top, (float)rcPos.right, (float)rcPos.bottom);

                        if ((borderRound.cx > 0) && (borderRound.cy > 0)) {
                            pRender->DrawRoundRect(rcRoot, rx, ry, dwBorderColor, fBorderSize);
                        }
                        else {
                            pRender->DrawRect(rcRoot, dwBorderColor, fBorderSize, false);
                        }
                    }
                }
            }
        }
    }

    /** Mouse down event; implements mouse click-through
    */
    void OnMouseDown(UiPoint ptMouse)
    {
        UiPoint pt = ptMouse;
        // Check whether the point is on the shadow
        if ((m_pShadow == nullptr) || !m_pShadow->IsShadowAttached()) {
            return;
        }
        Box* pXmlRoot = m_pShadow->GetAttachedXmlRoot();
        if (pXmlRoot == nullptr) {
            return;
        }
        UiRect rcRoot = pXmlRoot->GetPos();
        if (rcRoot.ContainsPt(pt)) {
            // Mouse is not on the shadow
            return;
        }

        ClientToScreen(pt);
        OnMouseClickShadow(pt);
    }

    /** Mouse clicked on the shadow
    * @param [in] ptMouse Clicked point in screen coordinates
    */
    void OnMouseClickShadow(UiPoint ptMouse) const
    {
        if (!m_pShadow->IsEnableClickThroughWindow()) {
            return;
        }
        ClickThrough shadowClick;
        shadowClick.ClickThroughWindow(GetWindow(), ptMouse);
    }

private:
    // Non-owning back-pointer: the Window owns this Shadow for the lifetime of the ShadowBox
    Shadow* m_pShadow;
};

Shadow::Shadow(Window* pWindow) : Shadow(pWindow, true)
{
}

Shadow::Shadow(Window* pWindow, bool bShadowAttached):
    m_bShadowAttached(bShadowAttached),
    m_bWindowMaximized(false),
    m_pShadowBox(nullptr),
    m_pWindow(pWindow),
    m_bEnableClickThroughWindow(true),
    m_bEnableShadowSnap(true),
    m_bLeftSnap(false),
    m_bTopSnap(false),
    m_bRightSnap(false),
    m_bBottomSnap(false),
    m_nShadowBorderSize(2),
    m_shadowBorderColor(""),
    m_bShadowInited(false)
{
    // Default shadow border color
    ASSERT(m_pWindow != nullptr);
    const std::string borderWindow = "border_window";
    if (!GlobalManager::Instance().Color().GetColor(borderWindow).IsEmpty()) {
        m_shadowBorderColor = borderWindow;
    }
    if (m_shadowBorderColor.empty()) {
        // If not configured, set the default value
        if ((m_pWindow != nullptr) && m_pWindow->IsColorThemeDarkMode()) {
            // Dark theme
            m_shadowBorderColor = "#FF444444";
        }
        else {
            // Light theme
            m_shadowBorderColor = "#FFB5B5B5";
        }
    }

    // Set the default shadow type
    m_nShadowType = ShadowType::kShadowDefault;
}

void Shadow::SetShadowAttached(bool bShadowAttached)
{
    ASSERT(m_pWindow->GetFullscreenControl() == nullptr);
    if (m_pWindow->GetFullscreenControl() != nullptr) {
        return;
    }
    if (m_nShadowType == ShadowType::kShadowDefault) {
        m_nShadowType = GetDefaultShadowType(m_pWindow);
    }
    if (m_bShadowInited && (m_bShadowAttached == bShadowAttached)) {
        // Shadow state unchanged: return immediately to avoid repeating shadow initialization (reduces overhead)
        return;
    }
    m_bShadowAttached = bShadowAttached;
    OnShadowAttached(GetShadowType());
}

bool Shadow::IsShadowAttached() const
{
    return m_bShadowAttached;
}

bool Shadow::InitializeShadow()
{
    if (m_bShadowInited) {
        // Already initialized; no need to repeat
        return false;
    }
    if (m_nShadowType == ShadowType::kShadowDefault) {
        m_nShadowType = GetDefaultShadowType(m_pWindow);
    }
    OnShadowAttached(GetShadowType());
    return true;
}

void Shadow::SetShadowType(ShadowType nShadowType)
{
    ASSERT(m_pWindow->GetFullscreenControl() == nullptr);
    if (m_pWindow->GetFullscreenControl() != nullptr) {
        return;
    }
    nShadowType = GetSupportedShadowType(m_pWindow, nShadowType);

    bool bShadowAttached = m_bShadowAttached;
    if (!m_pWindow->IsUseSystemCaption()) {
        // If the system title bar is not enabled, enable the shadow automatically
        bShadowAttached = true;
    }
    if (m_bShadowInited && (m_nShadowType == nShadowType) && (m_bShadowAttached == bShadowAttached)) {
        // Neither shadow type nor shadow state changed: return immediately to avoid repeating shadow initialization (reduces overhead)
        return;
    }
    m_nShadowType = nShadowType;
    m_bShadowAttached = bShadowAttached;
    OnShadowAttached(GetShadowType());
}

ShadowType Shadow::GetShadowType() const
{
    return m_nShadowType;
}

bool Shadow::IsSystemShadowEnabled() const
{
    return IsSystemShadowEnabled(m_nShadowType);
}

bool Shadow::IsSystemShadowEnabled(ShadowType nShadowType) const
{
    return (nShadowType == ShadowType::kShadowSystemDefault) ||
           (nShadowType == ShadowType::kShadowSystemDoNotRound) ||
           (nShadowType == ShadowType::kShadowSystemRound) ||
           (nShadowType == ShadowType::kShadowSystemSmallRound);
}

void Shadow::OnShadowAttached(ShadowType nShadowType)
{
    UiSize szBorderRound;
    UiPadding rcShadowCorner;
    std::string shadowImage;
    if (GetShadowParam(m_pWindow, nShadowType, szBorderRound, rcShadowCorner, shadowImage, this)) {
        // User-defined type: do not overwrite the original value; use the user's setting
        if (nShadowType != ShadowType::kShadowCustom) {
            SetShadowCorner(rcShadowCorner);
            SetShadowBorderRound(szBorderRound);
            SetShadowImage(shadowImage);
        }
    }
    UpdateShadow();

    if (m_pWindow->NativeWnd()->IsSystemShadowSupported() &&
        IsShadowAttached() && IsSystemShadowEnabled(nShadowType)) {
        // Use system shadow
        NativeWindowShadowType nativeShadowType = NativeWindowShadowType::kShadowSystemDefault;
        if (nShadowType == ShadowType::kShadowSystemDefault) {
            nativeShadowType = NativeWindowShadowType::kShadowSystemDefault;
        }
        else if (nShadowType == ShadowType::kShadowSystemDoNotRound) {
            nativeShadowType = NativeWindowShadowType::kShadowSystemDoNotRound;
        }
        else if (nShadowType == ShadowType::kShadowSystemRound) {
            nativeShadowType = NativeWindowShadowType::kShadowSystemRound;
        }
        else if (nShadowType == ShadowType::kShadowSystemSmallRound) {
            nativeShadowType = NativeWindowShadowType::kShadowSystemSmallRound;
        }
        if (m_pWindow->NativeWnd()->SetSystemShadowType(nativeShadowType)) {
            // When enabling system shadow, the RGN must be cleared or display is incorrect (handled by the caller)
            m_pWindow->NativeWnd()->ClearWindowRgn(true);
        }
    }
    else {
#if defined(DUI_BUILD_FOR_MACOS)
        // On macOS, if the system title bar is used, the system shadow must be enabled (it must be square-cornered shadow, otherwise the client area is surrounded by rounded corners); otherwise no shadow is shown
        if (m_pWindow->IsUseSystemCaption()) {
            m_pWindow->NativeWnd()->SetSystemShadowType(NativeWindowShadowType::kShadowSystemDoNotRound);
            // When enabling system shadow, the RGN must be cleared or display is incorrect (handled by the caller)
            m_pWindow->NativeWnd()->ClearWindowRgn(true);
        }
        else {
            m_pWindow->NativeWnd()->SetSystemShadowType(NativeWindowShadowType::kShadowSystemDisabled);
        }
#else
        // When not using system shadow, the system shadow setting must be cleared (previous settings may remain after window style changes)
        m_pWindow->NativeWnd()->SetSystemShadowType(NativeWindowShadowType::kShadowSystemDisabled);
#endif
    }
    // Mark the shadow state as initialized (subsequent repeated settings of the same state skip this function)
    m_bShadowInited = true;
}

void Shadow::UpdateShadow()
{
    // If AttachShadow has already been called, some handling is needed
    if (m_pShadowBox != nullptr) {
        Box* pXmlRoot = nullptr;
        if (m_pShadowBox->GetItemCount() > 0) {
            pXmlRoot = dynamic_cast<Box*>(m_pShadowBox->GetItemAt(0));
        }
        DoAttachShadow(m_pShadowBox.get(), pXmlRoot, m_bShadowAttached, m_bWindowMaximized);

        // Refresh and repaint
        UiRect rcShadow = m_pShadowBox->GetPos();
        if (!rcShadow.IsEmpty()) {
            m_pShadowBox->SetPos(rcShadow);
        }
        m_pShadowBox->ArrangeAncestor();
        m_pWindow->InvalidateAll();
    }
    UpdateShadowInputRegion();
}

void Shadow::DoAttachShadow(Box* pShadowBox, Box* pXmlRoot, bool bShadowAttached, bool bWindowMaximized) const
{
    // Implementation: update on demand
    ASSERT((pShadowBox != nullptr) && (pXmlRoot != nullptr));
    if ((pShadowBox == nullptr) || (pXmlRoot == nullptr)) {
        return;
    }
    const UiPadding rcShadowCorner = GetCurrentShadowCorner();
    if (bShadowAttached && !bWindowMaximized) {
        // Attached and the window is not maximized
        pShadowBox->SetPadding(rcShadowCorner, false);
    }
    else {
        // Detached or the window is maximized
        pShadowBox->SetPadding(UiPadding(0, 0, 0, 0), false);
    }
    if (pXmlRoot->GetFixedWidth().IsInt32()) {
        int32_t rootWidth = pXmlRoot->GetFixedWidth().GetInt32();
        if (bShadowAttached) {
            rootWidth += (rcShadowCorner.left + rcShadowCorner.right);
        }
        pShadowBox->SetFixedWidth(UiFixedInt(rootWidth), true, false);
    }
    else {
        pShadowBox->SetFixedWidth(pXmlRoot->GetFixedWidth(), true, false);
    }
    if (pXmlRoot->GetFixedHeight().IsInt32()) {
        int32_t rootHeight = pXmlRoot->GetFixedHeight().GetInt32();
        if (bShadowAttached) {
            rootHeight += (rcShadowCorner.top + rcShadowCorner.bottom);
        }
        pShadowBox->SetFixedHeight(UiFixedInt(rootHeight), true, false);
    }
    else {
        pShadowBox->SetFixedHeight(pXmlRoot->GetFixedHeight(), true, false);
    }
    pShadowBox->SetBkImage(bShadowAttached ? m_shadowImage : std::string());
}

std::unique_ptr<Box> Shadow::AttachShadowOwned(std::unique_ptr<Box> pXmlRootOwned)
{
    ASSERT(m_pShadowBox == nullptr);
    if (m_pShadowBox != nullptr) {
        return pXmlRootOwned;
    }
    m_pXmlRootBox = pXmlRootOwned.get();
    if (!m_bShadowAttached) {
        return pXmlRootOwned;
    }
    if (!pXmlRootOwned) {
        return nullptr;
    }

    Box* pXmlRoot = pXmlRootOwned.get();
    std::unique_ptr<ShadowBox> pShadowBox = std::make_unique<ShadowBox>(pXmlRoot->GetWindow(), this);
    pShadowBox->SetMouseEnabled(false);    // Shadow container does not receive mouse messages
    pShadowBox->SetNoFocus();              // Shadow container does not take focus
    pShadowBox->SetKeyboardEnabled(false); // Shadow container does not receive keyboard messages
    if (!pShadowBox->AddOwnedItem(std::move(pXmlRootOwned))) {
        // Explicit ownership insertion rejects by destroying the supplied owner.
        m_pXmlRootBox.reset();
        return nullptr;
    }
    DoAttachShadow(pShadowBox.get(), pXmlRoot, true, m_bWindowMaximized);
    m_pShadowBox = pShadowBox.get();
    return pShadowBox;
}

Box* Shadow::AttachShadow(Box* pXmlRoot)
{
    return AttachShadowOwned(std::unique_ptr<Box>(pXmlRoot)).release();
}

std::unique_ptr<Box> Shadow::DetachShadowOwned()
{
    ASSERT(m_pShadowBox != nullptr);
    if (m_pShadowBox == nullptr) {
        return nullptr;
    }
    Box* pXmlRoot = nullptr;
    if (m_pShadowBox->GetItemCount() > 0) {
        pXmlRoot = dynamic_cast<Box*>(m_pShadowBox->GetItemAt(0));
    }
    ASSERT(pXmlRoot != nullptr);
    if (pXmlRoot == nullptr) {
        return nullptr;
    }
    ASSERT(m_pXmlRootBox == pXmlRoot);
    if (m_pXmlRootBox != pXmlRoot) {
        return nullptr;
    }
    std::unique_ptr<Control> pDetached = m_pShadowBox->DetachOwnedItem(pXmlRoot);
    if ((pDetached == nullptr) || (static_cast<Box*>(pDetached.get()) != pXmlRoot)) {
        return nullptr;
    }
    // Type-safe downcast transfer of the detached owner from Control to Box.
    std::unique_ptr<Box> pXmlRootOwned(static_cast<Box*>(pDetached.release()));
    m_pXmlRootBox.reset();
    m_pShadowBox.reset();
    return pXmlRootOwned;
}

Box* Shadow::DettachShadow()
{
    Box* pShadowBox = m_pShadowBox.get();
    std::unique_ptr<Box> pXmlRootOwned = DetachShadowOwned();
    if (!pXmlRootOwned) {
        return nullptr;
    }
    // The legacy adapter destroys the detached shadow container it previously owned.
    std::unique_ptr<Box> pShadowBoxOwned(pShadowBox);
    return pXmlRootOwned.release();
}

Box* Shadow::GetShadowBox() const
{
    return m_pShadowBox.get();
}

Box* Shadow::GetAttachedXmlRoot() const
{
#if defined(_DEBUG)
    Box* pShadowRoot = GetShadowBox();
    if (pShadowRoot == nullptr) {
        return nullptr;
    }
    Box* pXmlRoot = nullptr;
    if (pShadowRoot->GetItemCount() > 0) {
        pXmlRoot = dynamic_cast<Box*>(pShadowRoot->GetItemAt(0));
    }
    ASSERT(pXmlRoot == m_pXmlRootBox.get());
#endif
    return m_pXmlRootBox.get();
}

bool Shadow::HasShadowBox() const
{
    return m_pShadowBox != nullptr;
}

std::string Shadow::GetShadowTypeName(ShadowType nShadowType)
{
    switch (nShadowType) {
    case ui::ShadowType::kShadowDefault:            return "default";
    case ui::ShadowType::kShadowBig:                return "big";
    case ui::ShadowType::kShadowBigRound:           return "big_round";
    case ui::ShadowType::kShadowSmall:              return "small";
    case ui::ShadowType::kShadowSmallRound:         return "small_round";
    case ui::ShadowType::kShadowMenu:               return "menu";
    case ui::ShadowType::kShadowMenuRound:          return "menu_round";
    case ui::ShadowType::kShadowNone:               return "none";
    case ui::ShadowType::kShadowNoneRound:          return "none_round";
    case ui::ShadowType::kShadowSystemDefault:      return "system_default";
    case ui::ShadowType::kShadowSystemDoNotRound:   return "system_not_round";
    case ui::ShadowType::kShadowSystemRound:        return "system_round";
    case ui::ShadowType::kShadowSystemSmallRound:   return "system_small_round";
    default:
        break;
    }
    return std::string();
}

bool Shadow::GetShadowType(const std::string& typeString, ShadowType& nShadowType)
{
    if (typeString == "big") {
        nShadowType = ShadowType::kShadowBig;
    }
    else if (typeString == "big_round") {
        nShadowType = ShadowType::kShadowBigRound;
    }
    else if (typeString == "small") {
        nShadowType = ShadowType::kShadowSmall;
    }
    else if (typeString == "small_round") {
        nShadowType = ShadowType::kShadowSmallRound;
    }
    else if (typeString == "menu") {
        nShadowType = ShadowType::kShadowMenu;
    }
    else if (typeString == "menu_round") {
        nShadowType = ShadowType::kShadowMenuRound;
    }
    else if (typeString == "none") {
        nShadowType = ShadowType::kShadowNone;
    }
    else if (typeString == "none_round") {
        nShadowType = ShadowType::kShadowNoneRound;
    }
    else if (typeString == "custom") {
        nShadowType = ShadowType::kShadowCustom;
    }
    else if (typeString == "default") {
        nShadowType = ShadowType::kShadowDefault;
    }
    else if (typeString == "system_default") {
        nShadowType = ShadowType::kShadowSystemDefault;
    }
    else if (typeString == "system_not_round") {
        nShadowType = ShadowType::kShadowSystemDoNotRound;
    }
    else if (typeString == "system_round") {
        nShadowType = ShadowType::kShadowSystemRound;
    }
    else if (typeString == "system_small_round") {
        nShadowType = ShadowType::kShadowSystemSmallRound;
    }
    else {
        ASSERT(0);
        return false;
    }
    return true;
}

ShadowType Shadow::GetDefaultShadowType(bool bSystemShadowSupported)
{
    if (bSystemShadowSupported) {
        // This window supports system shadow
        return ShadowType::kShadowSystemDefault;
    }
    // System shadow is not supported: use the default self-drawn shadow (rounded)
    return ShadowType::kShadowBigRound;
}

ShadowType Shadow::GetDefaultShadowType(const Window* pWindow)
{
    if (pWindow != nullptr) {
        // Default shadow type related to the window is derived uniformly by an implementation that does not depend on the window object
        return GetDefaultShadowType(pWindow->NativeWnd()->IsSystemShadowSupported());
    }
    // No window associated
#if defined(DUI_BUILD_FOR_WIN)
    // Windows: use system shadow by default when DWM composition is enabled
    const bool bSystemShadowSupported = NativeWindow_Windows::IsSystemShadowSupportedBySystem();
    return bSystemShadowSupported ? ShadowType::kShadowSystemDefault : ShadowType::kShadowBigRound;
#elif defined(DUI_BUILD_FOR_MACOS)
    // macOS: supports system shadow
    return ShadowType::kShadowSystemDefault;
#else
    // Other platforms: default to self-drawn rounded shadow
    return ShadowType::kShadowBigRound;
#endif
}

ShadowType Shadow::GetSupportedShadowType(const Window* pWindow, ShadowType nShadowType)
{
    if (nShadowType == ShadowType::kShadowDefault) {
        nShadowType = GetDefaultShadowType(pWindow);
    }
    if (pWindow == nullptr) {
        // Without an associated window, system shadow support cannot be determined; return the derived shadow type directly
        return nShadowType;
    }
    return GetSupportedShadowType(nShadowType, pWindow->NativeWnd()->IsSystemShadowSupported());
}

ShadowType Shadow::GetSupportedShadowType(ShadowType nShadowType, bool bSystemShadowSupported)
{
    if (!bSystemShadowSupported) {
        // When system shadow is not supported, automatically choose the self-drawn shadow
#if defined(DUI_BUILD_FOR_WIN)
        // Only Windows 7 reaches this path; starting from Windows 8, DWM is enabled by default and cannot be turned off
        if (Shadow::IsSystemShadowType(nShadowType)) {
            nShadowType = ShadowType::kShadowNone;
        }
#else
        if (nShadowType == ShadowType::kShadowSystemDefault) {
            nShadowType = ShadowType::kShadowBigRound;
        }
        else if (nShadowType == ShadowType::kShadowSystemDoNotRound) {
            nShadowType = ShadowType::kShadowNone;
        }
        else if (nShadowType == ShadowType::kShadowSystemRound) {
            nShadowType = ShadowType::kShadowBigRound;
        }
        else if (nShadowType == ShadowType::kShadowSystemSmallRound) {
            nShadowType = ShadowType::kShadowSmallRound;
        }
#endif
    }
//    else {
//        if ((nShadowType == ShadowType::kShadowSystemDefault) ||
//            (nShadowType == ShadowType::kShadowSystemDoNotRound)) {
//            // With these two values, the window cannot be a layered window, otherwise it becomes shadowless
//#if 1
//            ASSERT(!pWindow->IsLayeredWindow());
//            if (pWindow->IsLayeredWindow()) {
//                nShadowType = ShadowType::kShadowSystemRound;
//            }
//#endif
//        }
//    }
    return nShadowType;
}

bool Shadow::IsSystemShadowType(ShadowType nShadowType)
{
    bool bRet = false;
    if ((nShadowType == ShadowType::kShadowSystemDefault) ||
        (nShadowType == ShadowType::kShadowSystemDoNotRound) ||
        (nShadowType == ShadowType::kShadowSystemRound) ||
        (nShadowType == ShadowType::kShadowSystemSmallRound)) {
        bRet = true;
    }
    return bRet;
}

bool Shadow::IsShadowTypeNeedLayeredWindow(ShadowType nShadowType)
{
    if (IsSystemShadowType(nShadowType)) {
        return false;
    }
    if (nShadowType == ShadowType::kShadowNone) {
        return false;
    }
    return true;
}

bool Shadow::IsShadowTypeNeedWindowRGN(ShadowType nShadowType)
{
    if (nShadowType == ShadowType::kShadowNone) {
        return true;
    }
    return false;
}

bool Shadow::GetShadowParam(const Window* pWindow,
                            ShadowType& nShadowType,
                            UiSize& szBorderRound,
                            UiPadding& rcShadowCorner,
                            std::string& shadowImage,
                            Shadow* pShadowObj)
{
    nShadowType = GetSupportedShadowType(pWindow, nShadowType);
    if (nShadowType == ShadowType::kShadowDefault) {
        nShadowType = GetDefaultShadowType(pWindow);
    }
    bool bRet = false;
    // Shadow edge color, consistent with the window border color
    std::string svgReplaceColors;
    if ((pShadowObj != nullptr) && !pShadowObj->GetShadowBorderColor().empty()) {
        svgReplaceColors = StringUtil::Printf("svg_replace_colors='#B5B5B5|%s'", pShadowObj->GetShadowBorderColor().c_str());
    }
    if (nShadowType == ShadowType::kShadowBig) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(30, 30, 34, 36);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_big.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                             DUI_PUBLIC_RES_DIR,
                                             rcShadowCorner.left + szBorderRound.cx,
                                             rcShadowCorner.top + szBorderRound.cx,
                                             rcShadowCorner.right + szBorderRound.cx,
                                             rcShadowCorner.bottom + szBorderRound.cx,
                                             svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowBigRound) {
        bRet = true;
        szBorderRound = UiSize(6, 6);
        rcShadowCorner = UiPadding(30, 30, 34, 36);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_big_round.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                         DUI_PUBLIC_RES_DIR,
                                         rcShadowCorner.left + szBorderRound.cx,
                                         rcShadowCorner.top + szBorderRound.cx,
                                         rcShadowCorner.right + szBorderRound.cx,
                                         rcShadowCorner.bottom + szBorderRound.cx,
                                         svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowSmall) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(24, 24, 28, 30);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_small.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                             DUI_PUBLIC_RES_DIR,
                                             rcShadowCorner.left + szBorderRound.cx,
                                             rcShadowCorner.top + szBorderRound.cx,
                                             rcShadowCorner.right + szBorderRound.cx,
                                             rcShadowCorner.bottom + szBorderRound.cx,
                                             svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowSmallRound) {
        bRet = true;
        szBorderRound = UiSize(6, 6);
        rcShadowCorner = UiPadding(24, 24, 28, 30);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_small_round.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                         DUI_PUBLIC_RES_DIR,
                                         rcShadowCorner.left + szBorderRound.cx,
                                         rcShadowCorner.top + szBorderRound.cx,
                                         rcShadowCorner.right + szBorderRound.cx,
                                         rcShadowCorner.bottom + szBorderRound.cx,
                                         svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowMenu) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(24, 24, 28, 30);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_menu.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                             DUI_PUBLIC_RES_DIR,
                                             rcShadowCorner.left + szBorderRound.cx,
                                             rcShadowCorner.top + szBorderRound.cx,
                                             rcShadowCorner.right + szBorderRound.cx,
                                             rcShadowCorner.bottom + szBorderRound.cx,
                                             svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowMenuRound) {
        bRet = true;
        szBorderRound = UiSize(6, 6);
        rcShadowCorner = UiPadding(24, 24, 28, 30);
        shadowImage = StringUtil::Printf("file='%s/shadow/shadow_menu_round.svg' window_shadow_mode='true' corner='%d,%d,%d,%d' %s",
                                         DUI_PUBLIC_RES_DIR,
                                         rcShadowCorner.left + szBorderRound.cx,
                                         rcShadowCorner.top + szBorderRound.cx,
                                         rcShadowCorner.right + szBorderRound.cx,
                                         rcShadowCorner.bottom + szBorderRound.cx,
                                         svgReplaceColors.c_str());
    }
    else if (nShadowType == ShadowType::kShadowNone) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(0, 0, 0, 0);// Reserve one pixel to accommodate the border line (see subsequent code)
        shadowImage.clear();
    }
    else if (nShadowType == ShadowType::kShadowNoneRound) {
        bRet = true;
        szBorderRound = UiSize(6, 6);
        rcShadowCorner = UiPadding(0, 0, 0, 0);// Reserve one pixel to accommodate the border line (see subsequent code)
        shadowImage.clear();
    }
    else if (nShadowType == ShadowType::kShadowCustom) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(0, 0, 0, 0);
        shadowImage.clear();
    }
    else if ((nShadowType == ShadowType::kShadowSystemDefault)    ||
             (nShadowType == ShadowType::kShadowSystemDoNotRound) ||
             (nShadowType == ShadowType::kShadowSystemRound)      ||
             (nShadowType == ShadowType::kShadowSystemSmallRound) ) {
        bRet = true;
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(0, 0, 0, 0);
        shadowImage.clear();
    }
    else {
        szBorderRound = UiSize(0, 0);
        rcShadowCorner = UiPadding(0, 0, 0, 0);
        shadowImage.clear();
    }

    if ((pShadowObj != nullptr) && ((nShadowType == ShadowType::kShadowNone) ||
                                    (nShadowType == ShadowType::kShadowNoneRound))) {
        int32_t nShadowBorderSize = pShadowObj->GetShadowBorderSize();
        if (pShadowObj->GetShadowBorderColor().empty()) {
            nShadowBorderSize = 0;
        }
        if (nShadowBorderSize > 0) {
            nShadowBorderSize /= 2; // Half of the border line
            if (nShadowBorderSize < 1) {
                nShadowBorderSize = 1;
            }
            rcShadowCorner = UiPadding(nShadowBorderSize, nShadowBorderSize, nShadowBorderSize, nShadowBorderSize);// Border line width
        }
        else {
            rcShadowCorner = UiPadding(0, 0, 0, 0);// Disable border line
        }
    }
    return bRet;
}

void Shadow::SetShadowImage(const std::string& shadowImage)
{
    if (shadowImage != m_shadowImage) {
        // Shadow image changed
        m_shadowImage = shadowImage;
        UpdateShadow();
    }
}

const std::string& Shadow::GetShadowImage() const
{
    return m_shadowImage;
}

void Shadow::SetShadowBorderSize(int32_t nShadowBorderSize)
{
    ASSERT(nShadowBorderSize >= 0);
    if (nShadowBorderSize >= 0) {
        m_nShadowBorderSize = nShadowBorderSize;
    }    
}

int32_t Shadow::GetShadowBorderSize() const
{
    return m_nShadowBorderSize;
}

void Shadow::SetShadowBorderColor(const std::string& shadowBorderColor)
{
    m_shadowBorderColor = shadowBorderColor;
}

const std::string& Shadow::GetShadowBorderColor() const
{
    return m_shadowBorderColor;
}

void Shadow::SetShadowCorner(const UiPadding& rcShadowCorner)
{
    ASSERT((rcShadowCorner.left >= 0) && (rcShadowCorner.top >= 0) && (rcShadowCorner.right >= 0) && (rcShadowCorner.bottom >= 0));
    if ((rcShadowCorner.left >= 0) && (rcShadowCorner.top >= 0) && (rcShadowCorner.right >= 0) && (rcShadowCorner.bottom >= 0)) {
        m_rcShadowCorner = rcShadowCorner;
        UpdateShadow();
    }    
}

UiPadding Shadow::GetShadowCorner() const
{
    return m_rcShadowCorner;
}

UiPadding Shadow::GetCurrentShadowCorner() const
{
    if (m_bShadowAttached && !m_bWindowMaximized) {
        UiPadding rcShadowCorner = m_rcShadowCorner;
        m_pWindow->Dpi().ScalePadding(rcShadowCorner);
        if (m_bLeftSnap) {
            rcShadowCorner.left = 0;
        }
        if (m_bTopSnap) {
            rcShadowCorner.top = 0;
        }
        if (m_bRightSnap) {
            rcShadowCorner.right = 0;
        }
        if (m_bBottomSnap) {
            rcShadowCorner.bottom = 0;
        }
        return rcShadowCorner;
    }
    else {
        return UiPadding(0, 0, 0, 0);
    }
}

void Shadow::SetShadowBorderRound(UiSize szBorderRound)
{
    m_szBorderRound = szBorderRound;
    if (m_pShadowBox != nullptr) {
        m_pShadowBox->Invalidate();
    }
}

UiSize Shadow::GetShadowBorderRound() const
{
    return m_szBorderRound;
}

void Shadow::MaximizedOrRestored(bool bWindowMaximized)
{
    m_bWindowMaximized = bWindowMaximized;
    if (!m_bShadowAttached) {
        return;
    }
    if (m_pShadowBox != nullptr) {
        UiPadding rcShadowCorner = GetCurrentShadowCorner();
        m_pShadowBox->SetPadding(rcShadowCorner, false);
    }
    UpdateShadowInputRegion();
}

void Shadow::ClearImageCache()
{
    if (m_pShadowBox != nullptr) {
        m_pShadowBox->ClearImageCache();
    }    
}

void Shadow::ChangeDpiScale(const DpiManager& dpi, uint32_t /*nOldDpiScale*/, uint32_t nNewDpiScale)
{
    if (!dpi.CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    // Update the shadow image (triggers image reload, adapting to the DPI value)
    std::string shadowImage = GetShadowImage();
    if (!shadowImage.empty()) {
        SetShadowImage("");
        SetShadowImage(shadowImage);
    }
    UpdateShadowInputRegion();
}

void Shadow::SetWindowPosSnap(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap)
{
    if (IsEnableShadowSnap() && IsShadowAttached() && !GetShadowImage().empty()) {
        if ((m_bLeftSnap != bLeftSnap) || (m_bTopSnap != bTopSnap) ||
            (m_bRightSnap != bRightSnap) || (m_bBottomSnap != bBottomSnap)) {
            m_bLeftSnap = bLeftSnap;
            m_bTopSnap = bTopSnap;
            m_bRightSnap = bRightSnap;
            m_bBottomSnap = bBottomSnap;

            // Update attributes
            UpdateWindowPosSnap();
        }
    }
    else {
        if ((m_bLeftSnap != 0) || (m_bTopSnap != 0) ||
            (m_bRightSnap != 0) || (m_bBottomSnap != 0)) {
            m_bLeftSnap = 0;
            m_bTopSnap = 0;
            m_bRightSnap = 0;
            m_bBottomSnap = 0;

            // Update attributes
            UpdateWindowPosSnap();
        }
    }
}

void Shadow::SetEnableShadowSnap(bool bEnable)
{
    m_bEnableShadowSnap = bEnable;
}

bool Shadow::IsEnableShadowSnap() const
{
    return m_bEnableShadowSnap;
}

void Shadow::UpdateWindowPosSnap()
{
    if (m_pShadowBox != nullptr) {
        UiPadding rcShadowCorner = GetCurrentShadowCorner();
        if(!rcShadowCorner.Equals(m_pShadowBox->GetPadding())) {
            m_pShadowBox->SetPadding(rcShadowCorner, false);
            m_pWindow->InvalidateAll();
        }        
    }
}

void Shadow::CheckMouseClickOnShadow(EventType eventType, const UiPoint& pt)
{
    if ((eventType != kEventMouseButtonDown) && (eventType != kEventMouseRButtonDown)) {
        // Only handle left and right mouse button down events
        return;
    }
    if (!IsEnableClickThroughWindow()) {
        return;
    }
    if (m_pWindow->IsWindowMaximized() || m_pWindow->IsWindowFullscreen()) {
        // Window is fullscreen or maximized
        return;
    }

    ShadowType shadowType = GetShadowType();
    if ((shadowType == ShadowType::kShadowNone) || (shadowType == ShadowType::kShadowNoneRound)) {
        // No-shadow mode
        return;
    }
    if (IsSystemShadowType(shadowType)) {
        // System shadow mode
        return;
    }

    ShadowBox* pShadowBox = nullptr;
    Box* pBox = GetShadowBox();
    if (pBox != nullptr) {
        pShadowBox = dynamic_cast<ShadowBox*>(pBox);
    }
    if (pShadowBox == nullptr) {
        return;
    }
    UiRect rcShadowBox = pShadowBox->GetRect();
    if (!rcShadowBox.ContainsPt(pt)) {
        return;
    }

    // Use the current shadow margin (already includes DPI scaling and snapped state) to stay consistent with the actual window layout:
    // otherwise after the window snaps, the layout has changed but the check still uses the original margin and misjudges window content as the shadow area
    UiPadding rcShadowCorner = GetCurrentShadowCorner();
    if ((rcShadowCorner.left <= 1) && (rcShadowCorner.top <= 1) && (rcShadowCorner.right <= 1) && (rcShadowCorner.bottom <= 1)) {
        // Currently no shadow
        return;
    }
    rcShadowBox.Deflate(rcShadowCorner);
    if (rcShadowBox.ContainsPt(pt)) {
        // Mouse is not within the shadow range
        return;
    }

    // Mouse click confirmed on the shadow; handle shadow click-through logic
    pShadowBox->OnMouseDown(pt);
}

void Shadow::SetEnableClickThroughWindow(bool bEnable)
{
    if (m_bEnableClickThroughWindow == bEnable) {
        return;
    }
    m_bEnableClickThroughWindow = bEnable;
    UpdateShadowInputRegion();
}

bool Shadow::IsEnableClickThroughWindow() const
{
    return m_bEnableClickThroughWindow;
}

void Shadow::UpdateShadowInputRegion()
{
    if (m_pWindow == nullptr) {
        return;
    }
    // Only when a self-drawn shadow is attached and click-through is enabled should the shadow area be excluded from the input region
    INativeWindow* pNativeWindow = m_pWindow;
    pNativeWindow->OnNativeUpdateShadowInputRegion(m_bShadowAttached && m_bEnableClickThroughWindow);

    // Changes to the input region take effect on the next surface commit,
    // so actively trigger a repaint here to make the input region change take effect promptly
    m_pWindow->InvalidateAll();
}

} //namespace ui
