#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Core/Box.h"
#include "dui/Core/FullscreenBox.h"
#include "dui/Core/Shadow.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/ToolTip.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/WindowRoot.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/LogUtil.h"

namespace ui
{
Window::Window() :
    m_pFocus(nullptr),
    m_pEventHover(nullptr),
    m_pEventToolTip(nullptr),
    m_pEventClick(nullptr),
    m_pEventKey(nullptr),
    m_bFirstLayout(false),
    m_bInitLayout(false),
    m_bIsArranged(false),
    m_bPostQuitMsgWhenClosed(false),
    m_renderBackendType(RenderBackendType::kRaster_BackendType),
    m_nMsaaSampleCount(0),
    m_bDisableVsync(kDefaultDisableVsync),
    m_bWindowAttributesApplied(false),
    m_bWindowInitFinished(false),
    m_bDeferShadowUpdate(false),
    m_bShadowUpdatePending(false),
    m_bCheckSetWindowFocus(false),
    m_savedShadowType(ShadowType::kShadowDefault),
    m_bShadowTypeSaved(false),
    m_bRequestedAttributesValid(false),
    m_bApplyingResolvedAttributes(false)
{
    m_toolTip = std::make_unique<ToolTip>();
    m_windowRoot = std::make_unique<WindowRoot>(this);
    m_windowRoot->SetControlFinder(&m_controlFinder);
}

Window::~Window()
{
    ASSERT(!IsWindow());
    ClearWindow();
    m_windowRoot.reset();
    m_windowBuilder.reset();
    m_pColorManager.reset();
}

void Window::SetAttribute(const std::string& strName, const std::string& strValue)
{
    //Attribute name matching is consistent with XML parsing: case-insensitive and supports historical aliases
    if (StringUtil::IsEqualNoCase(strName, "use_system_caption")) {
        //Whether to use the operating system's default title bar
        SetUseSystemCaption(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_attached") ||
             StringUtil::IsEqualNoCase(strName, "shadowattached")) {
        //Whether to enable shadow
        SetShadowAttached(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_type")) {
        //Set the window shadow type
        ShadowType nShadowType = ShadowType::kShadowDefault;
        if (Shadow::GetShadowType(strValue, nShadowType)) {
            SetShadowType(nShadowType);
        }
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_image")) {
        //Shadow image
        SetShadowImage(strValue);
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_corner")) {
        //Shadow nine-slice attributes
        UiPadding rcShadowCorner;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcShadowCorner);
        SetShadowCorner(rcShadowCorner);
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_border_round")) {
        //Shadow corner radius
        UiSize szShadowBorderRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szShadowBorderRound);
        SetShadowBorderRound(szShadowBorderRound);
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_border_size")) {
        //Shadow border size
        SetShadowBorderSize(StringUtil::StringToInt32(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_border_color")) {
        //Shadow border color
        SetShadowBorderColor(strValue);
    }
    else if (StringUtil::IsEqualNoCase(strName, "shadow_snap")) {
        //Whether the shadow supports window snapping
        SetEnableShadowSnap(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "size_box") ||
             StringUtil::IsEqualNoCase(strName, "sizebox")) {
        //Resizable area on the four edges of the window
        UiRect rcSizeBox;
        AttributeUtil::ParseRectValue(strValue.c_str(), rcSizeBox, false);
        SetSizeBox(rcSizeBox, true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "caption")) {
        //Title bar area
        UiRect rcCaption;
        AttributeUtil::ParseRectValue(strValue.c_str(), rcCaption);
        SetCaptionRect(rcCaption, true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "snap_layout_menu")) {
        //Whether to enable the snap layout menu
        SetEnableSnapLayoutMenu(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "sys_menu")) {
        //Whether to enable the system menu
        SetEnableSysMenu(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "sys_menu_rect")) {
        //System menu area
        UiRect rcSysMenuRect;
        AttributeUtil::ParseRectValue(strValue.c_str(), rcSysMenuRect);
        SetSysMenuRect(rcSysMenuRect, true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "round_corner") ||
             StringUtil::IsEqualNoCase(strName, "roundcorner")) {
        //Window corner radius
        UiSize szRoundCorner;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szRoundCorner);
        SetRoundCorner(szRoundCorner.cx, szRoundCorner.cy);
    }
    else if (StringUtil::IsEqualNoCase(strName, "icon")) {
        //Window icon
        SetWindowIcon(strValue);
    }
    else if (StringUtil::IsEqualNoCase(strName, "text")) {
        //Window title text
        SetText(strValue);
    }
    else if (StringUtil::IsEqualNoCase(strName, "text_id") ||
             StringUtil::IsEqualNoCase(strName, "textid")) {
        //Text ID of the window title (multilingual)
        SetTextId(strValue);
    }
    else if (StringUtil::IsEqualNoCase(strName, "min_size") ||
             StringUtil::IsEqualNoCase(strName, "mininfo")) {
        //Minimum window size
        UiSize szMinSize;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szMinSize);
        SetWindowMinimumSize(szMinSize, true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "max_size") ||
             StringUtil::IsEqualNoCase(strName, "maxinfo")) {
        //Maximum window size
        UiSize szMaxSize;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szMaxSize);
        SetWindowMaximumSize(szMaxSize, true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "layered_window") ||
             StringUtil::IsEqualNoCase(strName, "layeredwindow")) {
        //Whether this is a layered window
        SetLayeredWindow(StringUtil::IsValueTrue(strValue), true);
    }
    else if (StringUtil::IsEqualNoCase(strName, "alpha") ||
             StringUtil::IsEqualNoCase(strName, "layered_window_alpha")) {
        //Layered window opacity, used as a parameter in UpdateLayeredWindow
        SetLayeredWindowAlpha(StringUtil::StringToInt32(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "opacity") ||
             StringUtil::IsEqualNoCase(strName, "layered_window_opacity")) {
        //Layered window opacity, used as a parameter in SetLayeredWindowAttributes
        SetLayeredWindowOpacity(StringUtil::StringToInt32(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "drag_drop")) {
        //Whether drag-and-drop operations are allowed
        SetEnableDragDrop(StringUtil::IsValueTrue(strValue));
    }
    else if (StringUtil::IsEqualNoCase(strName, "render_backend_type")) {
        //Rendering engine drawing mode (can be switched in real time while the window is running)
        RenderBackendType backendType = RenderBackendType::kRaster_BackendType;
        if (StringUtil::IsEqualNoCase(strValue, "GL") || StringUtil::IsEqualNoCase(strValue, "GPU")) {
            backendType = RenderBackendType::kNativeGL_BackendType;
        }
        else if (StringUtil::IsEqualNoCase(strValue, "CPU")) {
            backendType = RenderBackendType::kRaster_BackendType;
        }
        else {
            ASSERT(0);
        }
        SetRenderBackendType(backendType, m_nMsaaSampleCount, m_bDisableVsync);
        if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
            m_requestedAttributes.m_renderBackendType = backendType;
            m_requestedAttributes.m_bRenderBackendTypeDefined = true;
        }
    }
    else if (StringUtil::IsEqualNoCase(strName, "vsync")) {
        //Whether to enable vertical sync (can be switched in real time while the window is running; only effective in GL mode)
        const bool bVsync = StringUtil::IsValueTrue(strValue);
        ApplyRenderBackendType(GetRenderBackendType(), m_nMsaaSampleCount, !bVsync);
        if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
            m_requestedAttributes.m_bVsync = bVsync;
            m_requestedAttributes.m_bVsyncDefined = true;
        }
    }
    else if (StringUtil::IsEqualNoCase(strName, "msaa")) {
        //MSAA sample count (can be switched in real time while the window is running; only effective in GL mode)
        int32_t nMsaaSampleCount = StringUtil::StringToInt32(strValue);
        if (nMsaaSampleCount < 0) {
            nMsaaSampleCount = 0;
        }
        ApplyRenderBackendType(GetRenderBackendType(), nMsaaSampleCount, m_bDisableVsync);
        if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
            m_requestedAttributes.m_nMsaaSampleCount = nMsaaSampleCount;
            m_requestedAttributes.m_bMsaaDefined = true;
        }
    }
}

void Window::SetRequestedWindowAttributes(const WindowAttributeValues& values)
{
    m_requestedAttributes = values;
    m_bRequestedAttributesValid = true;
}

const WindowAttributeValues& Window::GetRequestedWindowAttributes() const
{
    return m_requestedAttributes;
}

void Window::OnRequestedUseSystemCaptionChanged(bool bUseSystemCaption)
{
    if (!m_bRequestedAttributesValid || m_bApplyingResolvedAttributes) {
        return;
    }
    m_requestedAttributes.m_bUseSystemCaption = bUseSystemCaption;
    m_requestedAttributes.m_bUseSystemCaptionDefined = true;
}

void Window::OnRequestedLayeredWindowChanged(bool bIsLayeredWindow)
{
    if (!m_bRequestedAttributesValid || m_bApplyingResolvedAttributes) {
        return;
    }
    m_requestedAttributes.m_bLayeredWindow = bIsLayeredWindow;
    m_requestedAttributes.m_bLayeredWindowDefined = true;
}

void Window::OnRequestedLayeredWindowAlphaChanged(int32_t nAlpha)
{
    if (!m_bRequestedAttributesValid || m_bApplyingResolvedAttributes) {
        return;
    }
    m_requestedAttributes.m_nAlpha = nAlpha;
    m_requestedAttributes.m_bAlphaDefined = true;
}

void Window::OnRequestedLayeredWindowOpacityChanged(int32_t nOpacity)
{
    if (!m_bRequestedAttributesValid || m_bApplyingResolvedAttributes) {
        return;
    }
    m_requestedAttributes.m_nOpacity = nOpacity;
    m_requestedAttributes.m_bOpacityDefined = true;
}

void Window::RestoreRequestedWindowAttributes()
{
    if (!m_bRequestedAttributesValid) {
        return;
    }
    ShadowResolveParam param;
    param.m_bSystemShadowSupported = NativeWnd()->IsSystemShadowSupported();
    param.m_bGlBackendActive = (GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType);
    param.m_bLayeredWindow = IsLayeredWindow();

    m_bApplyingResolvedAttributes = true;

    //Restore layered window and opacity first: shadow Resolve depends on the effective layered window state,
    //otherwise restoring shadow first would use the stale layered state from before the switch, so self-drawn shadow could not be restored after the title bar is turned off
    const LayeredWindowAttributes layered = ResolveLayeredWindowAttributes(m_requestedAttributes, param, nullptr);
    if (layered.m_bIsLayeredWindowDefined &&
        (layered.m_bIsLayeredWindow != IsLayeredWindow())) {
        SetLayeredWindowForConfig(layered.m_bIsLayeredWindow, true);
    }
    if (layered.m_bAlphaDefined) {
        SetLayeredWindowAlpha(layered.m_nAlpha);
    }
    if (layered.m_bOpacityDefined) {
        //Under SDL, opacity does not depend on a transparent window; under Windows, Resolve guarantees Defined is set only when layered window is valid
        SetLayeredWindowOpacity(layered.m_nOpacity);
    }

    //Then restore the shadow switch according to the updated layered window state (shadow type is restored by GL switching logic)
    param.m_bLayeredWindow = IsLayeredWindow();
    const ShadowAttributes shadow = ResolveShadowAttributes(m_requestedAttributes, param, nullptr);
    if (IsShadowAttached() != shadow.m_bShadowAttached) {
        SetShadowAttached(shadow.m_bShadowAttached);
    }
    if (GetShadowType() != shadow.m_nShadowType) {
        //Restore shadow type: after switching from GL to CPU, the default shadow type must be re-resolved for the current layered window state
        ApplyShadowType(shadow.m_nShadowType);
    }

    m_bApplyingResolvedAttributes = false;
}

void Window::SetEnableDragDrop(bool bEnable)
{
    NativeWnd()->SetEnableDragDrop(bEnable);
}

bool Window::IsEnableDragDrop() const
{
    return NativeWnd()->IsEnableDragDrop();
}

void Window::SetClass(const std::string& strClass)
{
    if (strClass.empty()) {
        return;
    }
    std::vector<std::string> splitList = StringUtil::Split(strClass, " ");
    for (auto it = splitList.begin(); it != splitList.end(); it++) {
        std::string pDefaultAttributes = GlobalManager::Instance().GetClassAttributes((*it));
        if (pDefaultAttributes.empty()) {
            pDefaultAttributes = GetClassAttributes(*it);
        }

        ASSERT(!pDefaultAttributes.empty());
        if (!pDefaultAttributes.empty()) {
            ApplyAttributeList(pDefaultAttributes);
        }
    }
}

void Window::ApplyAttributeList(const std::string& strList)
{
    //Attribute list: parse first, then apply
    if (strList.empty()) {
        return;
    }
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(strList, attributeList);
    for (const auto& attribute : attributeList) {
        SetAttribute(attribute.first, attribute.second);
    }
}

Window* Window::GetParentWindow() const
{
    WindowBase* pWindowBase = WindowBase::GetParentWindow();
    if (pWindowBase != nullptr) {
        return dynamic_cast<Window*>(pWindowBase);
    }
    else {
        return nullptr;
    }
}

bool Window::SetRenderBackendType(RenderBackendType backendType, int32_t nMsaaSampleCount, bool bDisableVsync)
{
    const bool bRet = ApplyRenderBackendType(backendType, nMsaaSampleCount, bDisableVsync);
    if (bRet && m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
        //Explicit runtime switch: update requested values so later Resolve calls do not restore old values
        m_requestedAttributes.m_renderBackendType = backendType;
        m_requestedAttributes.m_bRenderBackendTypeDefined = true;
        m_requestedAttributes.m_nMsaaSampleCount = (nMsaaSampleCount >= 0) ? nMsaaSampleCount : 0;
        m_requestedAttributes.m_bMsaaDefined = true;
        m_requestedAttributes.m_bVsync = !bDisableVsync;
        m_requestedAttributes.m_bVsyncDefined = true;
    }
    return bRet;
}

bool Window::ApplyRenderBackendType(RenderBackendType backendType, int32_t nMsaaSampleCount, bool bDisableVsync)
{
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    //Windows platform and non-SDL build: GPU/GL drawing is supported
#else
    //SDL builds and non-Windows platforms do not support GL drawing: force CPU drawing
    backendType = RenderBackendType::kRaster_BackendType;
    nMsaaSampleCount = 0;
    bDisableVsync = false;
#endif
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    if ((backendType == RenderBackendType::kNativeGL_BackendType) && IsWindow() && IsLayeredWindow()) {
        //GL drawing does not support layered windows: first try to disable the layered window attribute (layered windows are no longer needed after shadow switches to system shadow)
        if (!OnRequestSetLayeredWindow(false, false)) {
            //The layered window attribute was explicitly set by the app and cannot be disabled: fall back to CPU drawing, otherwise window content cannot be displayed
            backendType = RenderBackendType::kRaster_BackendType;
            nMsaaSampleCount = 0;
            bDisableVsync = false;
            LogUtil::OutputLine("Window: OpenGL does not support layered windows, fall back to CPU rendering");
        }
    }
#endif
    if (nMsaaSampleCount < 0) {
        nMsaaSampleCount = 0;
    }
    //Determine whether to recreate the Render object (for real-time switching while the window is running)
    bool bRecreate = false;
    if (m_render != nullptr) {
        const RenderBackendType currentType = m_render->GetRenderBackendType();
        if (currentType != backendType) {
            bRecreate = true;
        }
        else if (currentType == RenderBackendType::kNativeGL_BackendType) {
            //MSAA sample count and vertical sync only take effect in GL drawing mode
            bRecreate = (m_nMsaaSampleCount != nMsaaSampleCount) || (m_bDisableVsync != bDisableVsync);
        }
    }
    m_renderBackendType = backendType;
    m_nMsaaSampleCount = nMsaaSampleCount;
    m_bDisableVsync = bDisableVsync;

    ASSERT(IsWindow());
    if (!IsWindow()) {
        //Window not yet created: only record the configuration to take effect when the Render object is created
        return true;
    }

    if (bRecreate) {
        //Destroy the old Render object (GPU drawing also destroys the OpenGL context), then recreate with the new configuration
        m_render.reset();
    }

    bool bRet = false;
    if (m_render == nullptr) {
        GlobalManager& globalManager = GlobalManager::Instance();
        IRenderFactory* pRenderFactory = globalManager.GetRenderFactory();
        ASSERT(pRenderFactory != nullptr);
        if (pRenderFactory != nullptr) {
            m_render.reset(pRenderFactory->CreateWindowRender(GetRenderDpi(), GetWindowHandle(), m_renderBackendType,
                                                              m_nMsaaSampleCount, m_bDisableVsync));
            bRet = (m_render != nullptr);
            if (!bRet && (m_renderBackendType != RenderBackendType::kRaster_BackendType)) {
                //When GPU drawing creation fails, fall back to CPU drawing
                m_renderBackendType = RenderBackendType::kRaster_BackendType;
                m_nMsaaSampleCount = 0;
                m_bDisableVsync = false;
                m_render.reset(pRenderFactory->CreateWindowRender(GetRenderDpi(), GetWindowHandle(), m_renderBackendType,
                                                                  m_nMsaaSampleCount, m_bDisableVsync));
                bRet = (m_render != nullptr);
            }
        }
    }
    else {
        //Configuration unchanged; no need to recreate
        bRet = true;
    }
    if (bRet) {
        //Use the backend actually used by the Render object: when GPU drawing creation fails, it may already have fallen back to CPU drawing internally,
        //otherwise subsequent settings of the same attribute will repeatedly trigger Render recreation if the recorded state is not updated
        const RenderBackendType actualType = m_render->GetRenderBackendType();
        if (actualType != m_renderBackendType) {
            m_renderBackendType = actualType;
            if (actualType != RenderBackendType::kNativeGL_BackendType) {
                m_nMsaaSampleCount = 0;
                m_bDisableVsync = false;
            }
        }
    }
    if (bRet && bRecreate) {
        //After switching the render backend at runtime: sync the Render size and redraw the window
        ResizeRenderToClientSize();

        //After recreation, window attributes must be updated
        OnWindowRenderCreated();

        //Redraw the window
        InvalidateAll();
    }
    else if (m_render != nullptr) {
        //After Render is created, window attributes must be updated
        OnWindowRenderCreated();
    }
    if (bRet && bRecreate && m_bWindowInitFinished) {
        //After a backend switch, restore layered window, opacity, and shadow attributes that were disabled due to conflicts, per requested values
        RestoreRequestedWindowAttributes();
    }
    ASSERT(bRet);
    return bRet;
}

void Window::OnWindowRenderCreated()
{
    if (m_render == nullptr) {
        return;
    }
    if (m_render->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType) {
        //The GL backend does not support layered windows: disable the layered window attribute (content cannot be submitted via UpdateLayeredWindow)
        if (IsLayeredWindow()) {
            OnRequestSetLayeredWindow(false, true);
        }
        //The GL backend does not support self-drawn shadows: switch to an available shadow type (system shadow, or no shadow)
        ApplyGLShadowType();
    }
    else {
        //CPU drawing mode: restore shadow attributes saved before switching to GL drawing, avoiding display anomalies when switching back and forth
        RestoreShadowType();
    }
}

ShadowType Window::GetGLShadowType(ShadowType nShadowType) const
{
    if (nShadowType == ShadowType::kShadowDefault) {
        nShadowType = Shadow::GetDefaultShadowType(this);
    }
    if (IsSystemShadowSupported()) {
        //Window supports system shadows: system shadow and no shadow can be used directly
        if (Shadow::IsSystemShadowType(nShadowType) || (nShadowType == ShadowType::kShadowNone)) {
            return nShadowType;
        }
#if defined (DUI_BUILD_FOR_WIN)
        //Windows can achieve rounded windows by setting RGN, so keep this shadow type
        if (nShadowType == ShadowType::kShadowNoneRound) {
            return nShadowType;
        }
#endif
        //Other shadow types: switch to the default system shadow
        return ShadowType::kShadowSystemDefault;
    }
    //Window does not support system shadows: GL cannot draw self-drawn shadows; disable shadow
    return ShadowType::kShadowNone;
}

void Window::ApplyGLShadowType()
{
    Shadow* pShadow = GetShadow();
    if ((pShadow == nullptr) || !pShadow->IsShadowAttached()) {
        //Shadow is not enabled; no processing needed
        return;
    }
    if (IsUseSystemCaption()) {
        //When using the system title bar, shadows are off by default; no processing needed
        return;
    }
    IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
    if ((pRender == nullptr) || (pRender->GetRenderBackendType() != RenderBackendType::kNativeGL_BackendType)) {
        return;
    }
    ShadowType nShadowType = GetShadowType();
    if (nShadowType == ShadowType::kShadowDefault) {
        nShadowType = Shadow::GetDefaultShadowType(this);
    }
    const ShadowType nNewShadowType = GetGLShadowType(nShadowType);
    if (nNewShadowType == nShadowType) {
        //The current shadow type can be used directly in GL drawing mode; no switch needed
        return;
    }
    if (!m_bShadowTypeSaved) {
        //Save the original shadow attributes to restore when switching back to CPU drawing
        m_savedShadowType = nShadowType;
        m_bShadowTypeSaved = true;
    }
    ApplyShadowType(nNewShadowType);
}

void Window::RestoreShadowType()
{
    if (!m_bShadowTypeSaved) {
        return;
    }
    Shadow* pShadow = GetShadow();
    if ((pShadow == nullptr) || !pShadow->IsShadowAttached()) {
        //Shadow is not enabled; no restore needed
        m_savedShadowType = ShadowType::kShadowDefault;
        m_bShadowTypeSaved = false;
        return;
    }
    const ShadowType nShadowType = m_savedShadowType;
    m_savedShadowType = ShadowType::kShadowDefault;
    m_bShadowTypeSaved = false;
    if (nShadowType != GetShadowType()) {
        ApplyShadowType(nShadowType);
    }
}

RenderBackendType Window::GetRenderBackendType() const
{
    RenderBackendType backendType = m_renderBackendType;
    if (m_render != nullptr) {
        backendType = m_render->GetRenderBackendType();
    }
    return backendType;
}

int32_t Window::GetRenderMsaaSampleCount() const
{
    return m_nMsaaSampleCount;
}

bool Window::IsRenderDisableVsync() const
{
    return m_bDisableVsync;
}

bool Window::SetWindowIcon(const std::string& iconFilePath)
{
    if (iconFilePath.empty()) {
        return false;
    }
    bool bRet = false;
    FilePath iconFullPath = GlobalManager::Instance().GetExistsResFullPath(GetResourcePath(), GetXmlPath(), FilePath(iconFilePath));
    ASSERT(!iconFullPath.IsEmpty());
    if (iconFullPath.IsEmpty()) {
        return false;
    }
    if (GlobalManager::Instance().Zip().IsUseZip() &&
        GlobalManager::Instance().Zip().IsZipResExist(iconFullPath)) {
        //Use an archive
        std::vector<uint8_t> fileData;
        GlobalManager::Instance().Zip().GetZipData(iconFullPath, fileData);
        ASSERT(!fileData.empty());
        if (!fileData.empty()) {
            bRet = WindowBase::SetWindowIcon(fileData, iconFilePath);
        }
    }
    else {
        //Use local files
        if (iconFullPath.IsExistsFile()) {
            bRet = WindowBase::SetWindowIcon(iconFullPath);
        }
        else {
            ASSERT(false);
        }
    }
    return bRet;
}

void Window::InitSkin(const std::string& skinFolder, const std::string& skinFile)
{
    m_skinFolder = skinFolder;
    m_skinFile = skinFile;
    m_windowBuilder.reset();
}

std::string Window::GetSkinFolder()
{
    return m_skinFolder;
}

std::string Window::GetSkinFile()
{
    return m_skinFile;
}

Control* Window::CreateControl(const std::string& /*strClass*/)
{
    return nullptr;
}

void Window::GetCreateWindowAttributes(WindowCreateAttributes& createAttributes)
{
    //Parse the XML file associated with the window
    if (m_windowBuilder == nullptr) {
        ParseWindowXml();
    }

    //Parse the window attributes
    if (m_windowBuilder != nullptr) {
        m_windowBuilder->ParseWindowCreateAttributes(this, createAttributes);
    }
}

void Window::ParseWindowXml()
{
    FilePath skinFolder(GetSkinFolder());
    std::string xmlFile = GetSkinFile();
    if (skinFolder.IsEmpty() && xmlFile.empty()) {
        return;
    }

    //Absolute paths are not supported for resource paths
    ASSERT(!skinFolder.IsAbsolutePath());
    if (skinFolder.IsAbsolutePath()) {
        return;
    }

    //Save the resource directory path
    SetResourcePath(skinFolder);
    SetXmlPath(FilePath());

    //Path of the XML file; should be a relative path
    std::string skinXmlFileData;
    FilePath skinXmlFilePath;
    if (!xmlFile.empty() && xmlFile.front() == '<') {
        //The returned content is XML file content, not a file path
        skinXmlFileData = std::move(xmlFile);
    }
    else {
        const FilePath xmlFilePath(xmlFile);
        ASSERT(!xmlFilePath.IsAbsolutePath());
        if (xmlFilePath.IsAbsolutePath()) {
            return;
        }

        //Save the XML file's directory path
        size_t nPos = xmlFile.find_last_of("/\\");
        if (nPos != std::string::npos) {
            std::string xmlPath = xmlFile.substr(0, nPos);
            if (!xmlPath.empty()) {
                SetXmlPath(FilePath(xmlPath));
            }
        }
        skinXmlFilePath = xmlFilePath;
    }
    //Parse the XML file
    bool bRet = false;
    m_windowBuilder = std::make_unique<WindowBuilder>();
    if (!skinXmlFileData.empty()) {
        bRet = m_windowBuilder->ParseXmlData(skinXmlFileData);
    }
    else {
        ASSERT(!skinXmlFilePath.IsEmpty());
        bRet = m_windowBuilder->ParseXmlFile(skinXmlFilePath, GetResourcePath());
    }
    if (!bRet) {
        m_windowBuilder.reset();
        SetResourcePath(FilePath());
        SetXmlPath(FilePath());
    }
}

void Window::PreInitWindow()
{
    if (!IsWindow()) {
        return;
    }
    //Add to the global manager
    ASSERT(!GlobalManager::Instance().Windows().HasWindow(this));
    GlobalManager::Instance().Windows().AddWindow(this);

    ASSERT(m_windowRoot != nullptr);
    if (m_windowRoot == nullptr) {
        return;
    }
    //Default shadow state: shadow is enabled by default when XML does not disable it and the system title bar is not used
    m_windowRoot->CreateShadow(IsInitShadowAttached() && !IsUseSystemCaption());
    //Parse the XML file associated with the window
    if (m_windowBuilder == nullptr) {
        ParseWindowXml();
    }

    Box* pRoot = nullptr;
    if (m_windowBuilder != nullptr) {
        auto callback = UiBind(&Window::CreateControl, this, std::placeholders::_1);
        //Delay shadow-related state refresh during initialization to avoid repeatedly processing RGN/layered window
        m_bDeferShadowUpdate = true;
        Control* pControl = m_windowBuilder->CreateControls(this, callback);
        m_bDeferShadowUpdate = false;
        if (pControl == nullptr) {
            // XML parsing or control creation failed; log it and abort initialization
            ASSERT(!"Window::PreInitWindow: failed to create controls from XML");
            return;
        }
        std::unique_ptr<Control> pOwnedControl(pControl);
        pRoot = m_windowBuilder->ToBox(pOwnedControl.get());
        ASSERT(pRoot != nullptr);
        if (pRoot == nullptr) {
            // The root control is not a Box type (the XML top level must be a Box)
            ASSERT(!"Window::PreInitWindow: root control is not a Box type");
            return;
        }
        pOwnedControl.release();
    }

    if (pRoot != nullptr) {
        //Attach shadow to the associated window
        pRoot = AttachShadow(pRoot);

        //Associate the Root object
        AttachBox(pRoot);

        //Update self-drawn title bar state (when using the system title bar, shadow is uniformly disabled in OnUseSystemCaptionBarChanged)
        OnUseSystemCaptionBarChanged();
    }

    //Delayed shadow state refresh during initialization: execute once uniformly
    if (m_bShadowUpdatePending) {
        m_bShadowUpdatePending = false;
        ProcessWindowShadowTypeChanged();
    }

    //Create the render interface
    if (m_render == nullptr) {
        //Always go through SetRenderBackendType to ensure fallback to CPU drawing on GL creation failure and sync the actual render backend state
        SetRenderBackendType(m_renderBackendType, m_nMsaaSampleCount, m_bDisableVsync);
    }
    ASSERT(m_render != nullptr);

    //Initialize the window size from the XML size attribute (already set by the same rule at window creation; skip when size is unchanged)
    if ((m_szInitSize.cx > 0) && (m_szInitSize.cy > 0)) {
        UiRect rcWindow;
        GetWindowRect(rcWindow);
        if ((rcWindow.Width() != m_szInitSize.cx) || (rcWindow.Height() != m_szInitSize.cy)) {
            Resize(m_szInitSize.cx, m_szInitSize.cy, true, false);
        }
    }

    //Ensure shadow state is initialized: Shadow::OnShadowAttached must run once before the window is first shown, otherwise shadow-related flows will fail
    Shadow* pShadow = GetShadow();
    if ((pShadow != nullptr) && pShadow->InitializeShadow()) {
        //Shadow state changed; window attributes such as RGN must be synced
        ProcessWindowShadowTypeChanged();
    }
}

void Window::PostInitWindow()
{
    //Check whether the window size needs to be set based on the root node's auto type (used by menus, etc.)
    if (AutoResizeWindow(false)) {
        //After resizing, center the window again
        if (NativeWnd()->NeedCenterWindowAfterCreated()) {
            CenterWindow();
        }
    }

    //After creation, sync Render size with the client area size
    ResizeRenderToClientSize();

    //Window initialization complete
    m_bWindowInitFinished = true;
}

void Window::PreCloseWindow()
{
    ClearInputStatus();
    OnPreCloseWindow();

    //Destroy the Tooltip window
    if (m_toolTip != nullptr) {
        m_toolTip->DestroyToolTip();
    }
}

void Window::PostCloseWindow()
{
    if (m_bPostQuitMsgWhenClosed) {
        this->PostQuitMsg(0);
    }
    OnCloseWindow();
}

void Window::FinalMessage()
{
    //Clean up resources in reverse order
    ClearWindow();
    ClearWindowBase();

    //Call the Final interface
    OnFinalMessage();
}

void Window::OnFinalMessage()
{
    if (!IsDoModal()) {
        delete this;
    }
}

void Window::ClearWindow()
{
    //Reclaim controls
    GlobalManager::Instance().Windows().RemoveWindow(this);
    ReapObjects(GetRoot());

    m_controlFinder.Clear();
    m_toolTip.reset();
    m_render.reset();
    m_windowRoot->Clear();

    RemoveAllClass();
    RemoveAllOptionGroups();

    //After the window is destroyed, requested values are invalidated (to avoid using stale config on re-initialization)
    m_requestedAttributes = WindowAttributeValues();
    m_bRequestedAttributesValid = false;
    m_bApplyingResolvedAttributes = false;
}

bool Window::AttachBox(Box* pRoot)
{
    ASSERT(IsWindow());
    SetFocusControl(nullptr); //Set m_pFocus-related state
    m_pEventKey = nullptr;
    m_pEventHover = nullptr;
    m_pEventToolTip = nullptr;
    m_pEventClick = nullptr;
    m_windowRoot->AttachBox(pRoot);
    m_controlFinder.SetRoot(m_windowRoot->GetRoot());
    m_bIsArranged = true;
    m_bFirstLayout = false;
    m_bInitLayout = false;
    return InitControls(m_windowRoot->GetRoot());
}

Box* Window::GetRoot() const
{
    return m_windowRoot->GetRoot();
}

Box* Window::GetXmlRoot() const
{
    return m_windowRoot->GetXmlRoot();
}

bool Window::InitControls(Control* pControl)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return false;
    }
    m_controlFinder.AddControl(pControl);
    pControl->SetWindow(this);
    return true;
}

void Window::ReapObjects(Control* pControl)
{
    if (pControl == nullptr) {
        return;
    }
    if (pControl == m_pEventKey) {
        m_pEventKey = nullptr;
    }
    if (pControl == m_pEventHover) {
        m_pEventHover = nullptr;
    }
    if (pControl == m_pEventToolTip) {
        m_pEventToolTip = nullptr;
    }
    if (pControl == m_pEventClick) {
        m_pEventClick = nullptr;
    }
    bool bFocusChanged = false;
    if (pControl == m_pFocus) {
        bFocusChanged = (m_pFocus != nullptr) ? true : false;
        m_pFocus = nullptr;
    }
    if (!IsClosingWnd()) {
        m_controlFinder.RemoveControl(pControl);
        if (bFocusChanged) {
            OnFocusControlChanged();
        }
    }
}

void Window::SetResourcePath(const FilePath& strPath)
{
    m_resourcePath = strPath;
    m_resourcePath.NormalizeDirectoryPath();
}

const FilePath& Window::GetResourcePath() const
{
    return m_resourcePath;
}

void Window::SetXmlPath(const FilePath& xmlPath)
{
    m_xmlPath = xmlPath;
    m_xmlPath.NormalizeDirectoryPath();
}

const FilePath& Window::GetXmlPath() const
{
    return m_xmlPath;
}

void Window::AddClass(const std::string& strClassName, const std::string& strControlAttrList)
{
    ASSERT(!strClassName.empty());
    ASSERT(!strControlAttrList.empty());
#ifdef _DEBUG
    //Check: prevent accidental modification
    auto iter = m_defaultAttrHash.find(strClassName);
    if (iter != m_defaultAttrHash.end()) {
        ASSERT(iter->second == strControlAttrList);
    }
#endif
    m_defaultAttrHash[strClassName] = strControlAttrList;
}

std::string Window::GetClassAttributes(const std::string& strClassName) const
{
    auto it = m_defaultAttrHash.find(strClassName);
    if (it != m_defaultAttrHash.end()) {
        return it->second;
    }
    return "";
}

bool Window::RemoveClass(const std::string& strClassName)
{
    auto it = m_defaultAttrHash.find(strClassName);
    if (it != m_defaultAttrHash.end()) {
        m_defaultAttrHash.erase(it);
        return true;
    }
    return false;
}

void Window::RemoveAllClass()
{
    m_defaultAttrHash.clear();
}

void Window::AddThemeColor(const std::string& strName, const std::string& strValue)
{
    m_colorMap.AddColor(strName, strValue);
}

void Window::AddThemeColor(const std::string& strName, UiColor argb)
{
    m_colorMap.AddColor(strName, argb);
}

void Window::RemoveThemeColor(const std::string& strName)
{
    m_colorMap.RemoveColor(strName);
}

UiColor Window::GetThemeColor(const std::string& strName) const
{
    UiColor color = m_colorMap.GetColor(strName);
    if (color.IsEmpty() && (m_pColorManager != nullptr)) {
        //Use the window's own theme color manager
        color = m_pColorManager->GetColor(strName);
    }
    return color;
}

bool Window::OpenColorTheme(const FilePath& themePath)
{
    ASSERT(!themePath.IsEmpty());
    if (themePath.IsEmpty()) {
        return false;
    }
    FilePath globalXmlFileName = FilePath(GlobalManager::Instance().Theme().GetGlobalXmlFileName());
    ASSERT(!globalXmlFileName.IsEmpty());
    if (globalXmlFileName.IsEmpty()) {
        return false;
    }

    FilePath themeFullPath = GlobalManager::Instance().Theme().GetThemeRootPath();
    themeFullPath /= themePath;
    themeFullPath /= globalXmlFileName;

    WindowBuilder windowBuilder;
    std::string xmlFileData = windowBuilder.ReadXmlFileData(themeFullPath);
    ASSERT(!xmlFileData.empty());
    if (xmlFileData.empty()) {
        return false;
    }
    return OpenColorThemeData(xmlFileData);
}

bool Window::OpenColorThemeData(const std::string& themeXmlFileData)
{
    ASSERT(!themeXmlFileData.empty());
    if (themeXmlFileData.empty()) {
        return false;
    }
    m_colorThemeXmlData.clear();
    std::vector<unsigned char> xmlFileData;
    xmlFileData.resize(themeXmlFileData.size());
    memcpy(xmlFileData.data(), themeXmlFileData.data(), xmlFileData.size());

    WindowBuilder globalbuilder;
    if (!globalbuilder.ParseXmlData(xmlFileData)) {
        ASSERT(!"ParseXmlFile failed!");
        return false;
    }

    //Initialize theme data
    std::string themeName;
    std::string themeType;
    std::string themeStyle;
    globalbuilder.ParseThemeInfo(themeName, themeType, themeStyle);
    ASSERT(!themeName.empty() && !themeType.empty() && !themeStyle.empty());
    if (themeName.empty() || themeType.empty() || themeStyle.empty()) {
        return false;
    }

    //Color theme
    ThemeType readThemeType = GlobalManager::Instance().Theme().GetThemeTypeValue(themeType);
    ASSERT((readThemeType == ThemeType::kColor) || (readThemeType == ThemeType::kCombined));
    if ((readThemeType != ThemeType::kColor) &&
        (readThemeType != ThemeType::kCombined)) {
        return false;
    }

    ThemeStyle readThemeStyle = GlobalManager::Instance().Theme().GetThemeStyleValue(themeStyle);
    m_pColorManager = std::make_unique<ColorManager>();
    globalbuilder.ParseThemeColor(*m_pColorManager);
    m_pColorManager->SetColorThemeDarkMode(readThemeStyle == ThemeStyle::kDark);

    //Private color theme set successfully: save raw XML data for child popup windows (such as Flyout) to inherit
    m_colorThemeXmlData = themeXmlFileData;

    //After theme change: broadcast theme-change event, notify the control tree to re-apply the theme and redraw
    NotifyThemeChanged();
    return true;
}

void Window::CloseColorTheme()
{
    m_pColorManager.reset();
    m_colorThemeXmlData.clear();
    //After theme change: broadcast theme-change event, notify the control tree to re-apply the theme and redraw
    NotifyThemeChanged();
}

const std::string& Window::GetColorThemeXmlData() const
{
    return m_colorThemeXmlData;
}

bool Window::IsColorThemeDarkMode() const
{
    if (m_pColorManager != nullptr) {
        return m_pColorManager->IsColorThemeDarkMode();
    }
    else {
        return GlobalManager::Instance().Theme().GetCurrentThemeStyle() == ThemeStyle::kDark;
    }
}

const std::string& Window::GetDefaultDisabledTextColor()
{
    ColorManager& colorManager = (m_pColorManager != nullptr) ? *m_pColorManager : GlobalManager::Instance().Color();
    return colorManager.GetDefaultDisabledTextColor();
}

const std::string& Window::GetDefaultTextColor()
{
    ColorManager& colorManager = (m_pColorManager != nullptr) ? *m_pColorManager : GlobalManager::Instance().Color();
    return colorManager.GetDefaultTextColor();
}

bool Window::AddOptionGroup(const std::string& strGroupName, Control* pControl)
{
    ASSERT(!strGroupName.empty());
    ASSERT(pControl != nullptr);
    if ((pControl == nullptr) || strGroupName.empty()) {
        return false;
    }
    auto it = m_mOptionGroup.find(strGroupName);
    if (it != m_mOptionGroup.end()) {
        auto it2 = std::find(it->second.begin(), it->second.end(), pControl);
        if (it2 != it->second.end()) {
            return false;
        }
        it->second.push_back(pControl);
    }
    else {
        m_mOptionGroup[strGroupName].push_back(pControl);
    }
    return true;
}

std::vector<Control*>* Window::GetOptionGroup(const std::string& strGroupName)
{
    auto it = m_mOptionGroup.find(strGroupName);
    if (it != m_mOptionGroup.end()) {
        return &(it->second);
    }
    return nullptr;
}

void Window::RemoveOptionGroup(const std::string& strGroupName, Control* pControl)
{
    ASSERT(!strGroupName.empty());
    ASSERT(pControl != nullptr);
    auto it = m_mOptionGroup.find(strGroupName);
    if (it != m_mOptionGroup.end()) {
        auto it2 = std::find(it->second.begin(), it->second.end(), pControl);
        if (it2 != it->second.end()) {
            it->second.erase(it2);
        }

        if (it->second.empty()) {
            m_mOptionGroup.erase(it);
        }
    }
}

void Window::RemoveAllOptionGroups()
{
    m_mOptionGroup.clear();
}

bool Window::IsKeyDown(const EventArgs& msg, ModifierKey modifierKey) const
{
    switch (msg.eventType) {
    case kEventChar:
        if (modifierKey == ModifierKey::kFirstPress) {
            return msg.modifierKey & ModifierKey::kFirstPress;
        }
        else if (modifierKey == ModifierKey::kAlt) {
            return msg.modifierKey & ModifierKey::kAlt;
        }
        else if (modifierKey == ModifierKey::kIsSystemKey) {
            return msg.modifierKey & ModifierKey::kIsSystemKey;
        }
        break;

    case kEventKeyDown:
        if (modifierKey == ModifierKey::kFirstPress) {
            return msg.modifierKey & ModifierKey::kFirstPress;
        }
        else if (modifierKey == ModifierKey::kAlt) {
            return msg.modifierKey & ModifierKey::kAlt;
        }
        else if (modifierKey == ModifierKey::kIsSystemKey) {
            return msg.modifierKey & ModifierKey::kIsSystemKey;
        }
        break;

    case kEventKeyUp:
        if (modifierKey == ModifierKey::kAlt) {
            return msg.modifierKey & ModifierKey::kAlt;
        }
        else if (modifierKey == ModifierKey::kIsSystemKey) {
            return msg.modifierKey & ModifierKey::kIsSystemKey;
        }
        break;

    case kEventMouseWheel:
    {
        if (modifierKey == ModifierKey::kControl) {
            return msg.modifierKey & ModifierKey::kControl;
        }
        else if (modifierKey == ModifierKey::kShift) {
            return msg.modifierKey & ModifierKey::kShift;
        }
        break;
    }
    break;
    case kEventMouseHover:
    case kEventMouseMove:
    case kEventMouseButtonDown:
    case kEventMouseButtonUp:
    case kEventMouseDoubleClick:
    case kEventMouseRButtonDown:
    case kEventMouseRButtonUp:
    case kEventMouseRDoubleClick:
    case kEventMouseMButtonDown:
    case kEventMouseMButtonUp:
    case kEventMouseMDoubleClick:
        if (modifierKey == ModifierKey::kControl) {
            return msg.modifierKey & ModifierKey::kControl;
        }
        else if (modifierKey == ModifierKey::kShift) {
            return msg.modifierKey & ModifierKey::kShift;
        }
        break;
    default:
        break;
    }
    //Get from keyboard state by default
    if (modifierKey == ModifierKey::kControl) {
        return Keyboard::IsKeyDown(kVK_CONTROL);
    }
    else if (modifierKey == ModifierKey::kShift) {
        return Keyboard::IsKeyDown(kVK_SHIFT);
    }
    else if (modifierKey == ModifierKey::kAlt) {
        return Keyboard::IsKeyDown(kVK_MENU);
    }
    else if (modifierKey == ModifierKey::kWin) {
        return Keyboard::IsKeyDown(kVK_LWIN) || Keyboard::IsKeyDown(kVK_RWIN);
    }
    return false;
}

void Window::ClearImageCache()
{
    m_windowRoot->ClearImageCache();
}

void Window::OnUseSystemCaptionBarChanged()
{
    //Switch system title bar at runtime: re-Resolve per requested values, disabling or restoring shadow, layered window, and opacity
    if (m_bWindowInitFinished && m_bRequestedAttributesValid) {
        RestoreRequestedWindowAttributes();
        return;
    }
    if (IsUseSystemCaption()) {
        //When using the system title bar, shadow must be disabled
        if (IsShadowAttached()) {
            SetShadowAttached(false);
        }
    }
    else {
        //During window creation, shadow state follows the XML configuration to avoid duplicate shadow setup (reducing overhead)
        if (!IsShadowAttached() && m_bWindowInitFinished) {
            SetShadowAttached(true);
        }
    }
}

void Window::OnLayeredWindowChanged()
{
    //When layered window attributes are set explicitly from outside, do not modify shadow attributes in tandem: only layered window state changes; shadow requested and effective values stay unchanged
    //When layered window state changes internally, re-evaluate self-drawn shadow availability per requested values (only adjust effective values; keep requested values)
    if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes && IsWindow() && !IsLayeredWindowSetByUser()) {
        ShadowResolveParam param;
        param.m_bSystemShadowSupported = NativeWnd()->IsSystemShadowSupported();
        param.m_bGlBackendActive = (GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType);
        param.m_bLayeredWindow = IsLayeredWindow();
        m_bApplyingResolvedAttributes = true;
        const ShadowAttributes shadow = ResolveShadowAttributes(m_requestedAttributes, param, nullptr);
        if (IsShadowAttached() != shadow.m_bShadowAttached) {
            SetShadowAttached(shadow.m_bShadowAttached);
        }
        m_bApplyingResolvedAttributes = false;
    }
    InvalidateAll();
}

void Window::InvalidateAll()
{
    if (IsWindow()) {
        UiRect rcClient;
        GetClientRect(rcClient);
        if (!rcClient.IsEmpty()) {
            Invalidate(rcClient);
        }
    }
}

void Window::UpdateKeyboardCue(bool bFromKeyboard)
{
    if (m_bKeyboardCueVisible == bFromKeyboard) {
        return;
    }
    m_bKeyboardCueVisible = bFromKeyboard;
    //Keyboard focus cue (such as focus ring) visibility changed; redraw needed
    InvalidateAll();
}

void Window::OnWindowAlphaChanged()
{
    InvalidateAll();
}

void Window::OnWindowActiveChanged(bool /*bActive*/)
{
    //Window activation state changed: redraw the whole window once (activation switches are infrequent)
    InvalidateAll();
}

void Window::OnWindowEnterFullscreen()
{
}

void Window::OnWindowExitFullscreen()
{
}

void Window::OnWindowDisplayScaleChanged(uint32_t /*nOldScaleFactor*/, uint32_t /*nNewScaleFactor*/)
{
}

void Window::GetShadowCorner(UiPadding& rcShadow) const
{
    rcShadow = m_windowRoot->GetShadowCorner();
}

void Window::GetCurrentShadowCorner(UiPadding& rcShadow) const
{
    rcShadow = m_windowRoot->GetCurrentShadowCorner();
}

bool Window::IsPtInCaptionBarControl(const UiPoint& pt) const
{
    Control* pControl = FindControl(pt);
    if (pControl) {
        if (pControl->CanPlaceCaptionBar()) {
            return true;
        }
    }
    return false;
}

bool Window::HasMinMaxBox(bool& /*bMinimizeBox*/, bool& /*bMaximizeBox*/) const
{
    return false;
}

bool Window::IsPtInMaximizeRestoreButton(const UiPoint& /*pt*/) const
{
    return false;
}

bool Window::NeedSetWindowRgn()
{
    if (!WindowBase::NeedSetWindowRgn()) {
        return false;
    }
    if (IsShadowAttached()) {
        ShadowType shadowType = GetShadowType();
        if (Shadow::IsShadowTypeNeedWindowRGN(shadowType)) {
            return true;//RGN must be set
        }
        if (!IsLayeredWindow() && (GetShadowType() == ShadowType::kShadowNoneRound)) {
            //This shadow type has rounded corners and needs RGN to maintain window rounding
            UiSize szCorner = GetWindowRgnRoundCorner();
            if (!szCorner.IsEmpty()) {
                return true;
            }
        }

    }
    return false;
}

UiSize Window::GetWindowRgnRoundCorner() const
{
    UiSize szCorner = WindowBase::GetWindowRgnRoundCorner();
#if defined (DUI_BUILD_FOR_WIN) 
    if (szCorner.IsEmpty() && !IsLayeredWindow() && (GetShadowType() == ShadowType::kShadowNoneRound)) {
        //This shadow type has rounded corners and needs RGN to maintain window rounding
        szCorner = GetShadowBorderRound();
    }
#endif
    return szCorner;
}

void Window::UpdateLayeredWindowStyleEx(bool bRedraw)
{
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    bool bNeedLayeredWindow = false;
    if (IsShadowAttached()) {
        ShadowType shadowType = GetShadowType();
        if (shadowType == ShadowType::kShadowDefault) {
            shadowType = Shadow::GetDefaultShadowType(this);
        }
        bNeedLayeredWindow = Shadow::IsShadowTypeNeedLayeredWindow(shadowType);
    }
    //Opacity/transparency also require a layered window: do not disable the layered window due to internal shadow auto-adjustments
    if ((GetLayeredWindowAlpha() < 255) || (GetLayeredWindowOpacity() < 255)) {
        bNeedLayeredWindow = true;
    }
    //When requested values explicitly enable the layered window, honor the requested values (mandatory mutual-exclusion rules for system title bar and GL backend are handled below)
    if (m_bRequestedAttributesValid &&
        m_requestedAttributes.m_bLayeredWindowDefined && m_requestedAttributes.m_bLayeredWindow) {
        bNeedLayeredWindow = true;
    }
    //System title bar and GL backend do not allow layered windows: high-priority rules disable the effective value
    if (IsUseSystemCaption()) {
        bNeedLayeredWindow = false;
    }
    IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
    if ((pRender != nullptr) && (pRender->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType)) {
        bNeedLayeredWindow = false;
    }
    if (IsLayeredWindow() != bNeedLayeredWindow) {
        OnRequestSetLayeredWindow(bNeedLayeredWindow, bRedraw);
    }
#else
    (void)bRedraw;
#endif
}

Box* Window::AttachShadow(Box* pRoot)
{
    return m_windowRoot->AttachShadow(pRoot);
}

void Window::SetShadowAttached(bool bShadowAttached)
{
    ASSERT(!m_windowRoot->IsControlFullscreen());
    if (m_windowRoot->IsControlFullscreen()) {
        return;
    }
    if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
        m_requestedAttributes.m_bShadowAttached = bShadowAttached;
        m_requestedAttributes.m_bShadowAttachedDefined = true;
    }
    if (!m_bApplyingResolvedAttributes) {
        //When the app's layer explicitly toggles shadow, shadow's dependency on layered window takes precedence over previous layered window settings
        ResetLayeredWindowSetByUser();
    }
    m_windowRoot->SetShadowAttached(bShadowAttached);

    ProcessWindowShadowTypeChanged();

    if (bShadowAttached) {
        //GL drawing does not support self-drawn shadows: after enabling shadow, switch to an available shadow type
        ApplyGLShadowType();
    }
}

void Window::SetShadowType(ShadowType nShadowType)
{
    ASSERT(!m_windowRoot->IsControlFullscreen());
    if (m_windowRoot->IsControlFullscreen()) {
        return;
    }
    if (m_bRequestedAttributesValid && !m_bApplyingResolvedAttributes) {
        m_requestedAttributes.m_nShadowType = nShadowType;
        m_requestedAttributes.m_bShadowTypeDefined = true;
    }
    if (!m_bApplyingResolvedAttributes) {
        //When the app's layer explicitly switches shadow type, shadow's dependency on layered window takes precedence over previous layered window settings
        ResetLayeredWindowSetByUser();
    }
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    IRender* pRender = IsRenderCreated() ? GetRender() : nullptr;
    if ((pRender != nullptr) && (pRender->GetRenderBackendType() == RenderBackendType::kNativeGL_BackendType) &&
        !IsUseSystemCaption()) {
        ShadowType nAppShadowType = nShadowType;
        if (nAppShadowType == ShadowType::kShadowDefault) {
            nAppShadowType = Shadow::GetDefaultShadowType(this);
        }
        //Record the shadow type expected by the app layer to restore when switching back to CPU drawing, avoiding display anomalies when switching back and forth
        m_savedShadowType = nAppShadowType;
        m_bShadowTypeSaved = true;
        //GL backend does not support self-drawn shadows; substitute an available shadow type to avoid failure to display
        nShadowType = GetGLShadowType(nAppShadowType);
    }
#endif
    ApplyShadowType(nShadowType);
}

void Window::ApplyShadowType(ShadowType nShadowType)
{
    m_windowRoot->SetShadowType(nShadowType);

    ProcessWindowShadowTypeChanged();
}

void Window::ProcessWindowShadowTypeChanged()
{
    if (m_bDeferShadowUpdate) {
        //During initialization: coalesce multiple shadow state changes and process once at window initialization
        m_bShadowUpdatePending = true;
        return;
    }
    m_bShadowUpdatePending = false;
    UpdateWindowRGN(true); //Handle RGN
    UpdateLayeredWindowStyleEx(true); //Update the window's layered window attributes
    OnWindowShadowTypeChanged();
}

ShadowType Window::GetShadowType() const
{
    return m_windowRoot->GetShadowType();
}

std::string Window::GetShadowImage() const
{
    return m_windowRoot->GetShadowImage();
}

void Window::SetShadowImage(const std::string& shadowImage)
{
    m_windowRoot->SetShadowImage(shadowImage);
}

void Window::SetShadowBorderSize(int32_t nShadowBorderSize)
{
    m_windowRoot->SetShadowBorderSize(nShadowBorderSize);
}

int32_t Window::GetShadowBorderSize() const
{
    return m_windowRoot->GetShadowBorderSize();
}

void Window::SetShadowBorderColor(const std::string& shadowBorderColor)
{
    m_windowRoot->SetShadowBorderColor(shadowBorderColor);
}

std::string Window::GetShadowBorderColor() const
{
    return m_windowRoot->GetShadowBorderColor();
}

UiPadding Window::GetCurrentShadowCorner() const
{
    return m_windowRoot->GetCurrentShadowCorner();
}

bool Window::IsShadowAttached() const
{
    return m_windowRoot->IsShadowAttached();
}

UiPadding Window::GetShadowCorner() const
{
    return m_windowRoot->GetShadowCorner();
}

void Window::SetShadowCorner(const UiPadding& rcShadowCorner)
{
    m_windowRoot->SetShadowCorner(rcShadowCorner);
}

void Window::SetShadowBorderRound(UiSize szBorderRound)
{
    m_windowRoot->SetShadowBorderRound(szBorderRound);
}

void Window::SetEnableShadowSnap(bool bEnable)
{
    m_windowRoot->SetEnableShadowSnap(bEnable);
}

bool Window::IsEnableShadowSnap() const
{
    return m_windowRoot->IsEnableShadowSnap();
}

UiSize Window::GetShadowBorderRound() const
{
    return m_windowRoot->GetShadowBorderRound();
}

void Window::SetInitSize(int cx, int cy)
{
    ASSERT(IsWindow());
    if (GetRoot() == nullptr) {
        m_szInitSize.cx = cx;
        m_szInitSize.cy = cy;
    }
    else {
        Resize(cx, cy, true, false);
    }
}

void Window::OnDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor)
{
    if ((nOldScaleFactor == nNewScaleFactor) || (nNewScaleFactor == 0)) {
        return;
    }
    if (!Dpi().CheckDisplayScaleFactor(nNewScaleFactor)) {
        return;
    }
    WindowBase::OnDisplayScaleChanged(nOldScaleFactor, nNewScaleFactor);

    //Update DPI-related attributes of the window itself
    m_renderOffset = Dpi().GetScalePoint(m_renderOffset, nOldScaleFactor);

    //Update DPI-related attributes of layout and controls
    SetArrange(true);

    Box* pRoot = GetRoot();
    if (pRoot != nullptr) {
        pRoot->ChangeDpiScale(nOldScaleFactor, nNewScaleFactor);
        pRoot->Arrange();
        Invalidate(pRoot->GetPos());
    }

    //Window shadow (must be last because internal code may use shadow size and other info)
    m_windowRoot->ChangeDpiScale(Dpi(), nOldScaleFactor, nNewScaleFactor);
}

LRESULT Window::OnWindowMessage(UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/, bool& bHandled)
{
    bHandled = false;
    return 0;
}

LRESULT Window::OnWindowPosChangedMsg(const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if (m_pFocus != nullptr) {
        m_pFocus->SendEvent(kEventWindowPosChanged);
        if (windowFlag.expired()) {
            return 0;
        }
    }
    return 0;
}

LRESULT Window::OnSizeMsg(WindowSizeType sizeType, const UiSize& /*newWindowSize*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();

    //Adjust Render size to match the client area size
    ResizeRenderToClientSize();

    Box* pRoot = GetRoot();
    if (pRoot != nullptr) {
        pRoot->Arrange();
    }
    if (sizeType == WindowSizeType::kSIZE_MAXIMIZED) {
        //Maximized
        m_windowRoot->ProcessWindowMaximized();
    }
    else if (sizeType == WindowSizeType::kSIZE_RESTORED) {
        //Restored
        m_windowRoot->ProcessWindowRestored();
    }
    else {
        //Size changed
        m_windowRoot->ProcessWindowResized();
    }

    //After window size changes, update the mouse input region of shadow areas (used on Wayland for shadow click-through)
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->UpdateShadowInputRegion();
    }

    if (windowFlag.expired()) {
        return 0;
    }
    if (m_pFocus != nullptr) {
        EventArgs msgData;
        msgData.eventData = (int32_t)sizeType;
        m_pFocus->SendEvent(kEventWindowSize, msgData);
    }
    return 0;
}

LRESULT Window::OnMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if (m_pFocus != nullptr) {
        EventArgs msgData;
        msgData.ptMouse = ptTopLeft;
        m_pFocus->SendEvent(kEventWindowMove, msgData);
        if (windowFlag.expired()) {
            return 0;
        }
    }
    //If the window extends beyond the screen, draw the whole window to avoid failure to draw content that moves onto the screen from outside
    UiRect rcWindow;
    GetWindowRect(rcWindow);
    UiRect rcMonitor;
    GetMonitorWorkRect(rcMonitor);
    if ((rcWindow.left < rcMonitor.left) ||
        (rcWindow.top < rcMonitor.top) ||
        (rcWindow.right > rcMonitor.right) ||
        (rcWindow.bottom > rcMonitor.bottom)) {
        InvalidateAll();
    }
    return 0;
}

LRESULT Window::OnShowWindowMsg(bool bShow, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    OnShowWindow(bShow);
    return 0;
}

bool Window::ResizeRenderToClientSize() const
{
    bool bRet = false;
    UiRect rcClient;
    GetClientRect(rcClient);
    ASSERT(m_render != nullptr);
    if ((m_render != nullptr) && !rcClient.IsEmpty()) {
        if ((m_render->GetWidth() != rcClient.Width()) || (m_render->GetHeight() != rcClient.Height())) {
            bRet = m_render->Resize(rcClient.Width(), rcClient.Height());
            ASSERT(bRet && "Window::ResizeRenderToClientSize failed!");
        }
        else {
            bRet = true;
        }
    }
    return bRet;
}

bool Window::OnPreparePaint()
{
    GlobalManager::Instance().AssertUIThread();
    if (!IsWindow()) {
        return false;
    }
    if (m_render == nullptr) {
        return false;
    }
    if (IsWindowMinimized() || (GetRoot() == nullptr)) {
        return false;
    }
    //Update state and create Render, etc.
    if (!PreparePaint(true)) {
        return false;
    }

    //Callback for completing UI layout initialization (called before the first paint)
    if (!m_bInitLayout) {
        m_bInitLayout = true;
        OnInitLayout();

        //Further check whether layout needs updating
        PreparePaint(true);
    }
    return true;
}

LRESULT Window::OnPaintMsg(const UiRect& rcPaint, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "PaintWindow 1, Window::OnPaintMsg";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    bHandled = false;
    if (!IsWindowFirstShown()) {
        //The first paint must be complete (to avoid incomplete UI display when part of the initial window is off-screen and the window is then dragged to the center)
        UiRect rc;
        GetClientRect(rc);
        bHandled = Paint(rc);
    }
    else {
        //On non-first paints, draw only dirty regions
        bHandled = Paint(rcPaint);
    }

    //Application startup time statistics, measured until the first paint completes
    static bool bStartupEnd = false;
    if (!bStartupEnd) {
        bStartupEnd = true;
        PerformanceUtilHelper::Instance().EndStat("Application Startup"); //Application startup time statistics
    }
    return 0;
}
bool Window::Paint(const UiRect& rcPaint)
{
    GlobalManager::Instance().AssertUIThread();
    IRender* pRender = GetRender();
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return false;
    }

#if defined (DUI_BUILD_FOR_WIN) && !defined(DUI_RICH_EDIT_DRAW_OPT)
    bool bNeedClearAlpha = true;  //On Windows, when using the system RichEdit's own drawing, background clearing is required or text display will be abnormal
#else
    bool bNeedClearAlpha = false; //No clearing needed by default; window shadow handles clearing itself
#endif
    if (!bNeedClearAlpha) {
        //Dynamically detect whether background clearing is needed (based on whether the root container's background color or the root container has an Alpha value set)
        Box* pXmlRoot = GetXmlRoot();
        if (pXmlRoot->IsAlpha()) {
            bNeedClearAlpha = true;
        }
        else {
            UiColor bkColorValue;
            std::string bkColor = pXmlRoot->GetBkColor();
            if (!bkColor.empty()) {
                bkColorValue = pXmlRoot->GetUiColor(bkColor);
            }
            if (bkColorValue.GetAlpha() != 255) {
                bNeedClearAlpha = true;
            }
        }
    }

    if (!rcPaint.IsEmpty() && bNeedClearAlpha) {
#if DUI_PERFORMANCE_STAT_ENABLED
        //Performance statistics
        static size_t statNameHash = 0;
        if (statNameHash == 0) {
            std::string statName = "PaintWindow 2, Window::Paint ClearAlpha(Full)";
            statNameHash = std::hash<std::string>{}(statName);
            PerformanceUtilHelper::Instance().AddStat(statName);
        }
        PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

        //Clear background
        pRender->ClearAlpha(rcPaint);
    }
    else if (IsShadowAttached()) {
        //Clear only the shadow area, not other areas
        const UiPadding rcShadowCorner = GetCurrentShadowCorner();
        if (!rcShadowCorner.IsEmpty()) {
#if DUI_PERFORMANCE_STAT_ENABLED
            //Performance statistics
            static size_t statNameHash = 0;
            if (statNameHash == 0) {
                std::string statName = "PaintWindow 2, Window::Paint ClearAlpha(Shadow)";
                statNameHash = std::hash<std::string>{}(statName);
                PerformanceUtilHelper::Instance().AddStat(statName);
            }
            PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

            const UiSize szShadowBorderRound = GetShadowBorderRound();
            UiRect rcClient;
            GetClientRect(rcClient);
            if (!rcClient.IsEmpty()) {
                UiRect rcShadow;

                //Top shadow area
                rcShadow = rcClient;
                rcShadow.bottom = rcClient.top + rcShadowCorner.top + szShadowBorderRound.cy;
                UiRect rcClearRect;
                if (UiRect::Intersect(rcClearRect, rcShadow, rcPaint)) {
                    pRender->ClearAlpha(rcClearRect);
                }
                //Bottom shadow area
                rcShadow = rcClient;
                rcShadow.top = rcClient.bottom - rcShadowCorner.bottom - szShadowBorderRound.cy;
                if (UiRect::Intersect(rcClearRect, rcShadow, rcPaint)) {
                    pRender->ClearAlpha(rcClearRect);
                }
                //Left shadow area
                rcShadow = rcClient;
                rcShadow.right = rcClient.left + rcShadowCorner.left + szShadowBorderRound.cx;
                if (UiRect::Intersect(rcClearRect, rcShadow, rcPaint)) {
                    pRender->ClearAlpha(rcClearRect);
                }
                //Right shadow area
                rcShadow = rcClient;
                rcShadow.left = rcShadow.right - rcShadowCorner.right - szShadowBorderRound.cx;
                if (UiRect::Intersect(rcClearRect, rcShadow, rcPaint)) {
                    pRender->ClearAlpha(rcClearRect);
                }
            }
        }
    }

    // Paint
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return false;
    }
    if (pRoot->IsVisible()) {
#if DUI_PERFORMANCE_STAT_ENABLED
        //Performance statistics
        static size_t statNameHash = 0;
        if (statNameHash == 0) {
            std::string statName = "PaintWindow 3, Window::Paint AlphaPaint(Root Box)";
            statNameHash = std::hash<std::string>{}(statName);
            PerformanceUtilHelper::Instance().AddStat(statName);
        }
        PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

        AutoClip rectClip(pRender, rcPaint, true);
        UiPoint ptOldWindOrg = pRender->OffsetWindowOrg(m_renderOffset);
        pRoot->AlphaPaint(pRender, rcPaint);
        pRender->SetWindowOrg(ptOldWindOrg);
    }
    else {
        UiColor bkColor = UiColor(UiColors::LightGray);
        if (!pRoot->GetBkColor().empty()) {
            bkColor = pRoot->GetUiColor(pRoot->GetBkColor());
        }
        pRender->FillRect(UiRectF::MakeFromRect(rcPaint), bkColor);
    }

#if defined (DUI_BUILD_FOR_WIN) && !defined(DUI_RICH_EDIT_DRAW_OPT)
    //Repair alpha channel before painting
    if (!rcPaint.IsEmpty()) {
        PerformanceUtil statPerformance("PaintWindow 4, Window::Paint RestoreAlpha");
        Shadow* pShadow = m_windowRoot->GetShadow();
        if ((pShadow != nullptr) && IsShadowAttached() && !Shadow::IsSystemShadowType(GetShadowType()) &&
            (m_renderOffset.x == 0) && (m_renderOffset.y == 0)) {
            //Recover alpha channel values zeroed by GDI drawing
            UiRect rcNewPaint = rcPaint;
            rcNewPaint.Intersect(pRoot->GetPosWithoutPadding());
            UiPadding rcRootPadding = pRoot->GetPadding();

            //Account for rounded corners
            rcRootPadding.left += 1;
            rcRootPadding.top += 1;
            rcRootPadding.right += 1;
            rcRootPadding.bottom += 1;
            pRender->RestoreAlpha(rcNewPaint, rcRootPadding);//Currently only Windows RichEdit drawing causes window transparency, so restore is needed
        }
        else {
            UiRect rcNewPaint = rcPaint;
            UiRect rcRootPaddingPos = pRoot->GetPosWithoutPadding();
            rcNewPaint.Intersect(rcRootPaddingPos);
            UiPadding rcRootPadding;
            pRender->RestoreAlpha(rcNewPaint, rcRootPadding);//Currently only Windows RichEdit drawing causes window transparency, so restore is needed
        }
    }
#endif
    return true;
}

std::shared_ptr<IBitmap> Window::Snapshot()
{
    GlobalManager::Instance().AssertUIThread();
    if (!IsWindow()) {
        return nullptr;
    }
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return nullptr;
    }
    UiRect rcClient;
    GetClientRect(rcClient);
    if (rcClient.IsEmpty()) {
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }
    std::unique_ptr<IRender> pRender = pRenderFactory->CreateOffscreenRender(
        (uint32_t)rcClient.Width(), (uint32_t)rcClient.Height(), GetRenderDpi());
    if (pRender == nullptr) {
        return nullptr;
    }
    //Keep snapshot background transparent, preserving only window content
    pRender->Clear(UiColor());
    if (pRoot->IsVisible()) {
        AutoClip rectClip(pRender.get(), rcClient, true);
        const UiPoint ptOldWindowOrg = pRender->OffsetWindowOrg(m_renderOffset);
        pRoot->AlphaPaint(pRender.get(), rcClient);
        pRender->SetWindowOrg(ptOldWindowOrg);
    }
    return std::shared_ptr<IBitmap>(pRender->MakeImageSnapshot());
}

LRESULT Window::OnSetFocusMsg(WindowBase* /*pLostFocusWindow*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    //On focus gain, close the input method if there is no focused control
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    ControlPtr pFocus = m_pFocus;
    if ((pFocus != nullptr) && pFocus->IsEnabled()) {
        pFocus->SendEvent(kEventWindowSetFocus);

        //Reactivate control focus (does not change the control's Hovered state; focus visuals are expressed by the focus ring)
        if (!windowFlag.expired() && (pFocus == m_pFocus)) {
            pFocus->SendEvent(kEventSetFocus);
        }
    }
    else {
        NativeWnd()->SetImeOpenStatus(false);
    }
    return 0;
}

LRESULT Window::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    //When focus transfers to a no-activate child window of this window (e.g., an autocomplete popup), it is not a real focus loss:
    //that window does not receive keyboard input; keyboard input should still go to the focused control in this window;
    //If treated as focus loss, the input box would lose focus and close focus-dependent popups, making clicks on popup candidates unresponsive.
    if ((pSetFocusWindow != nullptr) && (pSetFocusWindow->GetParentWindow() == this)) {
        Window* pSetFocusWnd = dynamic_cast<Window*>(pSetFocusWindow);
        if ((pSetFocusWnd != nullptr) && pSetFocusWnd->NativeWnd()->IsWindowNoActivate()) {
            //Mark as handled: do not broadcast the window-level "focus lost" event (used to handle multi-focus issues)
            bHandled = true;
            return 0;
        }
    }
    ControlPtr pEventClick = m_pEventClick;
    if (!Keyboard::IsKeyDown(VirtualKeyCode::kVK_LBUTTON) &&
        !Keyboard::IsKeyDown(VirtualKeyCode::kVK_RBUTTON) &&
        !Keyboard::IsKeyDown(VirtualKeyCode::kVK_MBUTTON)) {
        //Clear only when no mouse button is down; otherwise clear on mouse up to avoid affecting click handling in unfocused state
        m_pEventClick = nullptr;
    }

    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if (pEventClick != nullptr) {
        pEventClick->SendEvent(kEventWindowKillFocus);
        if (windowFlag.expired()) {
            return 0;
        }
    }
    ControlPtr pFocus = m_pFocus;
    if ((pFocus != nullptr) && (pFocus != pEventClick)) {
        pFocus->SendEvent(kEventWindowKillFocus);
        if (windowFlag.expired()) {
            return 0;
        }
    }
    return 0;
}

LRESULT Window::OnImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    bHandled = false;
    if (m_pFocus != nullptr) {
        m_pFocus->SendEvent(kEventImeSetContext, nativeMsg.wParam, nativeMsg.lParam);
        if ((m_pFocus != nullptr) && m_pFocus->IsCefOsrImeMode()) {
            bHandled = true;
        }
    }
    return 0;
}

LRESULT Window::OnImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    bHandled = false;
    if (m_pFocus != nullptr) {
        //wParam: address of the composition text, lParam: character count (under SDL the first composition character is also delivered with this event)
        m_pFocus->SendEvent(kEventImeStartComposition, nativeMsg.wParam, nativeMsg.lParam);
        if ((m_pFocus != nullptr) && m_pFocus->IsCefOsrImeMode()) {
            bHandled = true;
        }
    }
    return 0;
}

LRESULT Window::OnImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled)
{
    bHandled = false;
    if (m_pFocus != nullptr) {
        m_pFocus->SendEvent(kEventImeComposition, nativeMsg.wParam, nativeMsg.lParam);
        if ((m_pFocus != nullptr) && m_pFocus->IsCefOsrImeMode()) {
            bHandled = true;
        }
    }
    return 0;
}

LRESULT Window::OnImeEndCompositionMsg(const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    if (m_pFocus != nullptr) {
        m_pFocus->SendEvent(kEventImeEndComposition);
        if ((m_pFocus != nullptr) && m_pFocus->IsCefOsrImeMode()) {
            bHandled = true;
        }
    }
    return 0;
}

LRESULT Window::OnSetCursorMsg(const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    if (m_pEventClick != nullptr) {
        bHandled = true;
        return 0;
    }

    UiPoint pt;
    GetCursorPos(pt);
    ScreenToClient(pt);
    SetLastMousePos(pt);
    Control* pControl = FindControl(pt);
    if (pControl != nullptr) {
        //Return value pending confirmation: if the application handles this message, it should return TRUE to stop further processing or FALSE to continue.
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        std::weak_ptr<WeakFlag> controlFlag = pControl->GetWeakFlag();
        EventArgs msgData;
        msgData.ptMouse = pt;
        pControl->SendEvent(kEventSetCursor, msgData);
        bHandled = true;
        if (windowFlag.expired() || controlFlag.expired()) {
            return 0;
        }
        else if (pControl->IsCefOSR()) {
            //In offscreen rendering mode, let the system handle cursor messages; otherwise the cursor will behave abnormally
            bHandled = false;
        }
    }
    return 0;
}

LRESULT Window::OnContextMenuMsg(const UiPoint& pt, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    ReleaseCapture();

    if ((pt.x != -1) && (pt.y != -1)) {
        SetLastMousePos(pt);
        Control* pControl = FindContextMenuControl(&pt);
        if (pControl != nullptr) {
            Control* ptControl = FindControl(pt);//Control at the current click point
            std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
            EventArgs msgData;
            msgData.ptMouse = pt;
            msgData.lParam = (LPARAM)ptControl;
            pControl->SendEvent(kEventContextMenu, msgData);
            if (windowFlag.expired()) {
                return 0;
            }
        }
    }
    else {
        //If the user types SHIFT+F10, the context menu is at -1, -1,
        //the application should show the context menu at the current selection (not at (xPos, yPos)).
        Control* pControl = nullptr;
        Control* pFocusControl = GetFocusControl();
        if (pFocusControl != nullptr) {
            //Prefer matching the currently focused control
            if (pFocusControl->IsContextMenuUsed() && pFocusControl->IsEnabled() && pFocusControl->IsVisible()) {
                pControl = pFocusControl;
            }
        }
        if (pControl == nullptr) {
            pControl = FindContextMenuControl(nullptr);
        }
        if (pControl != nullptr) {
            std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
            EventArgs msgData;
            msgData.ptMouse = pt;
            msgData.lParam = 0;
            pControl->SendEvent(kEventContextMenu, msgData);
            if (windowFlag.expired()) {
                return 0;
            }
        }
    }
    return 0;
}

LRESULT Window::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //Keyboard operation: show focus ring and other keyboard focus cues (native Windows behavior)
    UpdateKeyboardCue(true);
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kAlt) {
        if (vkCode != kVK_MENU) {
            ASSERT(Keyboard::IsKeyDown(kVK_MENU));
        }
    }
#endif
    bHandled = false;
    LRESULT lResult = 0;
    if (modifierKey & ModifierKey::kAlt) {
        //Modifier key held: Alt
        m_pEventKey = m_pFocus;
        if (m_pEventKey != nullptr) {
            std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
            EventArgs msgData;
            msgData.vkCode = vkCode;
            msgData.modifierKey = modifierKey;
            msgData.wParam = nativeMsg.wParam;
            msgData.lParam = nativeMsg.lParam;
            m_pEventKey->SendEvent(kEventKeyDown, msgData);
            if (windowFlag.expired()) {
                return lResult;
            }
        }
        return lResult;
    }

    if ((vkCode == kVK_ESCAPE) && IsWindowFullscreen()) {
        //Exit fullscreen when ESC is pressed
        if (GetFullscreenControl() != nullptr) {
            ExitControlFullscreen();
        }
        else {
            ExitFullscreen();
        }
        return lResult;
    }
    if (m_pFocus != nullptr) {
        bool bMsgHandled = false;
        if (vkCode == kVK_TAB) {
            if (m_pFocus->IsVisible() &&
                m_pFocus->IsEnabled() &&
                m_pFocus->IsWantTab()) {
                bMsgHandled = false;
            }
            else {
                //Switch focused control with TAB
                SetNextTabControl(!Keyboard::IsKeyDown(kVK_SHIFT));
                bMsgHandled = true;
            }
        }
        if (!bMsgHandled) {
            m_pEventKey = m_pFocus;
            std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
            EventArgs msgData;
            msgData.vkCode = vkCode;
            msgData.modifierKey = modifierKey;
            msgData.wParam = nativeMsg.wParam;
            msgData.lParam = nativeMsg.lParam;
            m_pEventKey->SendEvent(kEventKeyDown, msgData);
            if (windowFlag.expired()) {
                return lResult;
            }
        }
    }
    else {
        m_pEventKey = nullptr;
    }
    if ((vkCode == kVK_ESCAPE) && (m_pEventClick != nullptr)) {
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        m_pEventClick->SendEvent(kEventMouseClickEsc);
        if (windowFlag.expired()) {
            return lResult;
        }
    }
    return lResult;
}

LRESULT Window::OnKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kAlt) {
        if (vkCode != kVK_MENU) {
            ASSERT(Keyboard::IsKeyDown(kVK_MENU));
        }
    }
#endif

    bHandled = false;
    LRESULT lResult = 0;
    if (m_pEventKey != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        EventArgs msgData;
        msgData.vkCode = vkCode;
        msgData.modifierKey = modifierKey;
        msgData.wParam = nativeMsg.wParam;
        msgData.lParam = nativeMsg.lParam;
        m_pEventKey->SendEvent(kEventKeyUp, msgData);
        if (windowFlag.expired()) {
            return lResult;
        }
        m_pEventKey = nullptr;
    }
    return lResult;
}

LRESULT Window::OnCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kAlt) {
        ASSERT(Keyboard::IsKeyDown(kVK_MENU));
    }
#endif

    bHandled = false;
    LRESULT lResult = 0;
    ControlPtr pFocusControl = (m_pEventKey != nullptr) ? m_pEventKey : m_pFocus;
    if (pFocusControl != nullptr) {
        EventArgs msgData;
        msgData.vkCode = vkCode;
        msgData.modifierKey = modifierKey;
        msgData.wParam = nativeMsg.wParam;
        msgData.lParam = nativeMsg.lParam;
        msgData.eventData = nativeMsg.uMsg;
        pFocusControl->SendEvent(kEventChar, msgData);
    }
    return lResult;
}

LRESULT Window::OnHotKeyMsg(int32_t /*hotkeyId*/, VirtualKeyCode /*vkCode*/, uint32_t modifierKey, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kAlt) {
        ASSERT(Keyboard::IsKeyDown(kVK_MENU));
    }
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
    if (modifierKey & ModifierKey::kWin) {
        ASSERT(Keyboard::IsKeyDown(kVK_LWIN) || Keyboard::IsKeyDown(kVK_RWIN));
    }
#endif
    (void)modifierKey;
    bHandled = false;
    return 0;
}

LRESULT Window::OnMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    LRESULT lResult = 0;
    SetLastMousePos(pt);
    Control* pControl = FindControl(pt);
    if (pControl != nullptr) {
        EventArgs msgData;
        msgData.eventData = wheelDelta;
        msgData.modifierKey = modifierKey;
        msgData.ptMouse = pt;
        msgData.wParam = nativeMsg.wParam;
        msgData.lParam = nativeMsg.lParam;
        pControl->SendEvent(kEventMouseWheel, msgData);
    }
    return lResult;
}

LRESULT Window::OnMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    //Whether to handle ToolTip (skip for NC messages, since handling them triggers WM_MOUSEMOVE and disrupts the flow)
    bool bProcessToolTip = !bFromNC;

    bHandled = false;
    LRESULT lResult = 0;
    if (bProcessToolTip) {
        m_toolTip->SetMouseTracking(this, true);
    }
    SetLastMousePos(pt);

    // Do not move the focus to the new control when the mouse is pressed
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if (!IsCaptured()) {
        if (!HandleMouseEnterLeave(pt, modifierKey, bProcessToolTip)) {
            return lResult;
        }
    }
    if (windowFlag.expired()) {
        return lResult;
    }

    //Dynamic display of the fullscreen button
    m_windowRoot->ProcessFullscreenButtonMouseMove(pt);

    EventArgs msgData;
    msgData.modifierKey = modifierKey;
    msgData.ptMouse = pt;
    msgData.wParam = nativeMsg.wParam;
    msgData.lParam = nativeMsg.lParam;
    if (m_pEventClick != nullptr) {
        m_pEventClick->SendEvent(kEventMouseMove, msgData);
    }
    else if (m_pEventHover != nullptr) {
        m_pEventHover->SendEvent(kEventMouseMove, msgData);
    }
    return lResult;
}


bool Window::HandleMouseEnterLeave(const UiPoint& pt, uint32_t modifierKey, bool bHideToolTip)
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    ControlPtr pNewHover = ControlPtr(FindControl(pt));
    //Set as the new hover control (m_pEventHover must be set first; otherwise mouse Enter/Leave handling in Control::HandleEvent conflicts)
    ControlPtr pOldHover = m_pEventHover;
    m_pEventHover = pNewHover;

    ControlPtr pNewToolTip = ControlPtr(FindToolTipControl(pt));
    //Set as the new ToolTip control
    ControlPtr pOldToolTip = m_pEventToolTip;
    m_pEventToolTip = pNewToolTip;
    if ((pNewToolTip != pOldToolTip) && (pOldToolTip != nullptr)) {
        if (bHideToolTip) {
            m_toolTip->HideToolTip();
        }
    }

    if ((pNewHover != pOldHover) && (pOldHover != nullptr)) {
        //Hover control changed; the previous hover control's tooltip should disappear
        EventArgs msgData;
        msgData.modifierKey = modifierKey;
        msgData.ptMouse = pt;
        pOldHover->SendEvent(kEventMouseLeave, msgData);
        if (windowFlag.expired()) {
            return false;
        }
    }
    ASSERT(pNewHover == m_pEventHover);
    if (pNewHover != m_pEventHover) {
        return false;
    }

    if ((pNewHover != pOldHover) && (pNewHover != nullptr)) {
        EventArgs msgData;
        msgData.modifierKey = modifierKey;
        msgData.ptMouse = pt;
        pNewHover->SendEvent(kEventMouseEnter, msgData);
        if (windowFlag.expired()) {
            return false;
        }
    }
    return true;
}

LRESULT Window::OnMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    LRESULT lResult = 0;
    m_toolTip->SetMouseTracking(this, false);
    if (IsCaptured()) {
        //Do not show ToolTip while captured
        return lResult;
    }
    Control* pNewHover = FindControl(pt);
    if (pNewHover == nullptr) {
        return lResult;
    }
    std::weak_ptr<WeakFlag> hoveredFlag = pNewHover->GetWeakFlag();
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    EventArgs msgData;
    msgData.modifierKey = modifierKey;
    msgData.ptMouse = pt;
    msgData.wParam = nativeMsg.wParam;
    msgData.lParam = nativeMsg.lParam;
    pNewHover->SendEvent(kEventMouseHover, msgData);
    if (hoveredFlag.expired() || windowFlag.expired()) {
        return lResult;
    }

    //Control displaying the ToolTip
    ControlPtr pOldToolTip = m_pEventToolTip;
    Control* pNewToolTip = FindToolTipControl(pt);
    if ((pNewToolTip != nullptr) && (pOldToolTip == pNewToolTip)) {
        //Check on-demand ToolTip display
        UiRect rect = pNewToolTip->GetPos();
        uint32_t maxWidth = pNewToolTip->GetToolTipWidth();
        std::string toolTipText = pNewToolTip->GetToolTipText();
        m_toolTip->ShowToolTip(this, rect, maxWidth, pt, toolTipText);
    }
    return lResult;
}

LRESULT Window::OnMouseLeaveMsg(const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    m_toolTip->HideToolTip();
    m_toolTip->ClearMouseTracking();
    return 0;
}

LRESULT Window::OnMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //Mouse operation: hide focus ring and other keyboard focus cues (native Windows behavior)
    UpdateKeyboardCue(false);
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseButtonDown, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonUp(kEventMouseButtonUp, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseDoubleClick, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //Mouse operation: hide focus ring and other keyboard focus cues (native Windows behavior)
    UpdateKeyboardCue(false);
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseRButtonDown, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonUp(kEventMouseRButtonUp, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseRDoubleClick, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    //Mouse operation: hide focus ring and other keyboard focus cues (native Windows behavior)
    UpdateKeyboardCue(false);
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseMButtonDown, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonUp(kEventMouseMButtonUp, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
#ifdef _DEBUG
    if (modifierKey & ModifierKey::kControl) {
        ASSERT(Keyboard::IsKeyDown(kVK_CONTROL));
    }
    if (modifierKey & ModifierKey::kShift) {
        ASSERT(Keyboard::IsKeyDown(kVK_SHIFT));
    }
#endif

    bHandled = false;
    OnButtonDown(kEventMouseMDoubleClick, pt, nativeMsg, modifierKey);
    return 0;
}

LRESULT Window::OnCaptureChangedMsg(const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    if (m_pFocus != nullptr) {
        m_pFocus->SendEvent(kEventCaptureChanged);
    }
    return 0;
}

LRESULT Window::OnWindowCloseMsg(uint32_t /*wParam*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
    return 0;
}

void Window::OnWindowCreateMsg(bool /*bDoModal*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = false;
}

void Window::OnWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap)
{
    if (IsWindowMaximized() || IsWindowMinimized()) {
        //Do not process when the window is maximized or minimized
        return;
    }
    UiRect rcSizeBox = GetSizeBox();

    //No window border; do not process
    if (rcSizeBox.left <= 0) {
        bLeftSnap = false;
    }
    if (rcSizeBox.top <= 0) {
        bTopSnap = false;
    }
    if (rcSizeBox.right <= 0) {
        bRightSnap = false;
    }
    if (rcSizeBox.bottom <= 0) {
        bBottomSnap = false;
    }
    m_windowRoot->SetWindowPosSnap(bLeftSnap, bRightSnap, bTopSnap, bBottomSnap);
}

void Window::OnButtonDown(EventType eventType, const UiPoint& pt, const NativeMsg& nativeMsg, uint32_t modifierKey)
{
    ASSERT(eventType == kEventMouseButtonDown ||
           eventType == kEventMouseRButtonDown ||
           eventType == kEventMouseMButtonDown ||
           eventType == kEventMouseDoubleClick ||
           eventType == kEventMouseRDoubleClick ||
           eventType == kEventMouseMDoubleClick);

    const bool bWindowFocused = IsWindowFocused();
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if ((eventType == kEventMouseButtonDown) || (eventType == kEventMouseMButtonDown) || (eventType == kEventMouseRButtonDown)) {
        SetCapture();
        if (windowFlag.expired()) {
            return;
        }
    }
    SetLastMousePos(pt);
    Control* pControl = FindControl(pt);
    std::weak_ptr<WeakFlag> controlFlag;
    if (pControl != nullptr) {
        controlFlag = pControl->GetWeakFlag();
        std::weak_ptr<WeakFlag> clickFlag;
        if (m_pEventClick != nullptr) {
            clickFlag = m_pEventClick->GetWeakFlag();
        }
        ControlPtr pOldEventClick = m_pEventClick;
        m_pEventClick = pControl;
        bool bOldCheckSetWindowFocus = IsCheckSetWindowFocus();
        SetCheckSetWindowFocus(false);
        pControl->SetFocus();
        if (windowFlag.expired()) {
            return;
        }
        SetCheckSetWindowFocus(bOldCheckSetWindowFocus);
        if (controlFlag.expired()) {
            if (m_pEventClick.get() == pControl) {
                m_pEventClick = nullptr;
            }
            return;
        }
        EventArgs msgData;
        msgData.modifierKey = modifierKey;
        msgData.ptMouse = pt;
        msgData.wParam = nativeMsg.wParam;
        msgData.lParam = nativeMsg.lParam;
        pControl->SendEvent(eventType, msgData);
        if (windowFlag.expired()) {
            return;
        }
        if ((pOldEventClick != nullptr) && (pOldEventClick != pControl) && !clickFlag.expired()) {
            pOldEventClick->SendEvent(kEventMouseClickChanged);
            if (windowFlag.expired()) {
                return;
            }
        }
    }
    else if (!IsUseSystemCaption()) {
        //Check whether the click is in a blank area of the window (implements clicking through shadow to windows behind)
        Shadow* pShadow = m_windowRoot->GetShadow();
        if ((pShadow != nullptr) && IsShadowAttached()) {
            if (IsPtInBlankArea(pt) && OnShadowAreaMouseDown(pt)) {
                //Click is in a blank area of the window (self-drawn shadow, etc.) and the window has handled it (e.g., closing a popup):
                //do not perform click-through or subsequent focus handling,
                //to avoid passing the click to a window behind and switching the foreground window
                return;
            }
            pShadow->CheckMouseClickOnShadow(eventType, pt);
        }
    }
    //Whether keyboard focus needs to be set to the current window:
    //1) The window did not have focus when clicked and needs to regain input focus;
    //2) When the window has controls using native child-window mode such as CEF, the child window (e.g., CEF page) may already have keyboard focus,
    //   while IsWindowFocused() on SDL is inaccurate (it relies on GetForegroundWindow and still considers the window focused),
    //   so clicking a normal control (such as the address bar) must switch keyboard focus from the native child window back to the current window,
    //   otherwise the page and UI controls both hold focus and Chinese input in the address bar fails.
    //Windows that should not steal focus (popups and other WS_EX_NOACTIVATE windows) do not acquire native input focus:
    //otherwise they would steal focus from the parent window/edit box, preventing continued input while the popup is open
    const bool bNoActivateWindow = NativeWnd()->IsWindowNoActivate();
    bool bNeedSetWindowFocus = !bWindowFocused && !bNoActivateWindow;
    if (!bNeedSetWindowFocus && !bNoActivateWindow && (pControl != nullptr) && !controlFlag.expired() && IsCheckSetWindowFocus() && !pControl->IsNativeChildWindow()) {
        bNeedSetWindowFocus = true;
    }
    if (bNeedSetWindowFocus && !windowFlag.expired()) {
        //Ensure the clicked window has input focus (fixes inability to move input focus from the page to the address bar in CEF window mode)
        CheckSetWindowFocus();
    }
}

void Window::OnButtonUp(EventType eventType, const UiPoint& pt, const NativeMsg& nativeMsg, uint32_t modifierKey)
{
    ASSERT(eventType == kEventMouseButtonUp || eventType == kEventMouseRButtonUp || eventType == kEventMouseMButtonUp);

    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if ((eventType == kEventMouseButtonUp) || (eventType == kEventMouseRButtonUp) || (eventType == kEventMouseMButtonUp)) {
        ReleaseCapture();
    }
    if (windowFlag.expired()) {
        return;
    }
    SetLastMousePos(pt);
    if (m_pEventClick != nullptr) {
        EventArgs msgData;
        msgData.modifierKey = modifierKey;
        msgData.ptMouse = pt;
        msgData.wParam = nativeMsg.wParam;
        msgData.lParam = nativeMsg.lParam;
        m_pEventClick->SendEvent(eventType, msgData);
        if (windowFlag.expired()) {
            return;
        }
        m_pEventClick = nullptr;
    }
}

void Window::ClearInputStatus()
{
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    m_pEventToolTip = nullptr;
    if (m_pEventHover != nullptr) {
        m_pEventHover->SendEvent(kEventMouseLeave);
        if (windowFlag.expired()) {
            return;
        }
        m_pEventHover = nullptr;
    }
    if (m_pEventClick != nullptr) {
        m_pEventClick->SendEvent(kEventMouseLeave);
        if (windowFlag.expired()) {
            return;
        }
        m_pEventClick = nullptr;
    }
    if (m_pEventKey != nullptr) {
        m_pEventKey->SendEvent(kEventMouseLeave);
        if (windowFlag.expired()) {
            return;
        }
        m_pEventKey = nullptr;
    }
    KillFocusControl();
}

Control* Window::GetFocusControl() const
{
    return m_pFocus.get();
}

Control* Window::GetEventClick() const
{
    return m_pEventClick.get();
}

void Window::SetFocusControl(Control* pControl)
{
    if (pControl == m_pFocus) {
        return;
    }

    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    std::weak_ptr<WeakFlag> controlFlag;
    if (pControl != nullptr) {
        controlFlag = pControl->GetWeakFlag();
    }
    ControlPtr pOldFocus = m_pFocus;
    if (pOldFocus != nullptr) {
        m_pFocus = nullptr;
        //WPARAM is the new focused control interface
        pOldFocus->SendEvent(kEventKillFocus, (WPARAM)pControl);
        if (windowFlag.expired()) {
            return;
        }
        if ((pControl != nullptr) && controlFlag.expired()) {
            //The control has been destroyed
            OnFocusControlChanged();
            return;
        }
    }
    if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsEnabled()) {
        ASSERT(pControl->GetWindow() == this);

        //Set the control as the focused control
        m_pFocus = pControl;
        m_pFocus->SendEvent(kEventSetFocus);
        if (windowFlag.expired()) {
            return;
        }
    }
    if (!windowFlag.expired() && (pOldFocus != m_pFocus)) {
        OnFocusControlChanged();
    }

    if (!windowFlag.expired() && (pControl != nullptr) && !controlFlag.expired()) {
        //Ensure the window has focus (but CEF child-window-mode controls do not compete with the child window for focus)
        if (IsCheckSetWindowFocus() && !pControl->IsNativeChildWindow()) {
            CheckSetWindowFocus();
            if (windowFlag.expired()) {
                return;
            }
        }
    }
}

void Window::SetCheckSetWindowFocus(bool bCheckSetWindowFocus)
{
    m_bCheckSetWindowFocus = bCheckSetWindowFocus;
}

bool Window::IsCheckSetWindowFocus() const
{
    return m_bCheckSetWindowFocus;
}

void Window::KillFocusControl()
{
    if (m_pFocus != nullptr) {
        std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
        m_pFocus->SendEvent(kEventKillFocus);
        if (!windowFlag.expired()) {
            m_pFocus = nullptr;
            OnFocusControlChanged();
        }
    }
}

void Window::OnFocusControlChanged()
{
    if (IsWindowFocused() && (m_pFocus == nullptr)) {
        //Close the input method when there is no focused control
        NativeWnd()->SetImeOpenStatus(false);
    }
}

Window* Window::WindowFromPoint(const UiPoint& pt, bool bIgnoreChildWindow)
{
    WindowBase* pWindow = WindowBaseFromPoint(pt, bIgnoreChildWindow);
    if (!GlobalManager::Instance().Windows().HasWindowBase(pWindow)) {
        //Do not use if it is not a window of this process, avoiding crashes with cross-process windows
        pWindow = nullptr;
    }
    if (pWindow != nullptr) {
        return dynamic_cast<Window*>(pWindow);
    }
    return nullptr;
}

void Window::UpdateToolTip()
{
    //Hide the existing one; it will update when shown again
    m_toolTip->HideToolTip();
    m_toolTip->ClearMouseTracking();
}

Control* Window::GetHoverControl() const
{
    return m_pEventHover.get();
}

bool Window::SetNextTabControl(bool bForward)
{
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return false;
    }
    // Find next/previous tabbable control
    FINDTABINFO info1 = { 0 };
    info1.pFocus = m_pFocus.get();
    info1.bForward = bForward;
    Control* pControl = pRoot->FindControl(ControlFinder::FindControlFromTab, &info1, UIFIND_VISIBLE | UIFIND_ENABLED | UIFIND_ME_FIRST);
    if (pControl == nullptr) {
        if (bForward) {
            // Wrap around
            FINDTABINFO info2 = { 0 };
            info2.pFocus = bForward ? nullptr : info1.pLast;
            info2.bForward = bForward;
            pControl = pRoot->FindControl(ControlFinder::FindControlFromTab, &info2, UIFIND_VISIBLE | UIFIND_ENABLED | UIFIND_ME_FIRST);
        }
        else {
            pControl = info1.pLast;
        }
    }
    if (pControl != nullptr) {
        //Mark this focus change as coming from the TAB key so controls like edit boxes can distinguish the focus source
        m_bTabFocusChange = true;
        SetFocusControl(pControl);
        m_bTabFocusChange = false;
    }
    return true;
}

void Window::SetArrange(bool bArrange)
{
    m_bIsArranged = bArrange;
}

void Window::PostQuitMsgWhenClosed(bool bPostQuitMsg)
{
    m_bPostQuitMsgWhenClosed = bPostQuitMsg;
}

bool Window::IsRenderCreated() const
{
    return m_render != nullptr;
}

ui::IRender* Window::GetRender() const
{
    //Assertion here: when business logic reaches this point, render must have been created; otherwise logic is broken (e.g., control size estimation and automatic ToolTip width setup would fail)
    ASSERT(m_render != nullptr);
    ResizeRenderToClientSize();
    return m_render.get();
}

ui::IRenderWindow* Window::GetRenderWindow() const
{
    ASSERT(m_render != nullptr);
    ResizeRenderToClientSize();
    return m_render.get();
}

class RenderWindowDpi : public IRenderDpi
{
public:
    explicit RenderWindowDpi(Window* pWindow) : m_pWindow(pWindow)
    {
        m_windowFlag = pWindow->GetWeakFlag();
    }
    virtual ~RenderWindowDpi() override {}

    /** Scale an integer according to the UI scaling factor
    * @param[in] iValue Integer
    * @return int The scaled value
    */
    virtual int32_t GetScaleInt(int32_t iValue) const override
    {
        const DpiManager& dpi = ((m_pWindow != nullptr) && !m_windowFlag.expired()) ? m_pWindow->Dpi() : GlobalManager::Instance().Dpi();
        return dpi.GetScaleInt(iValue);
    }

    /** Scale an integer according to the UI scaling factor
    * @param [in] fValue Floating-point value
    * @return The scaled value
    */
    virtual float GetScaleFloat(float fValue) const override
    {
        const DpiManager& dpi = ((m_pWindow != nullptr) && !m_windowFlag.expired()) ? m_pWindow->Dpi() : GlobalManager::Instance().Dpi();
        return dpi.GetScaleFloat(fValue);
    }

private:
    Window* m_pWindow;
    std::weak_ptr<WeakFlag> m_windowFlag;
};

std::shared_ptr<IRenderDpi> Window::GetRenderDpi()
{
    IRenderDpiPtr spRenderDpi = std::make_shared<RenderWindowDpi>(this);
    return spRenderDpi;
}

void Window::SetWindowAttributesApplied(bool bApplied)
{
    m_bWindowAttributesApplied = bApplied;
}

bool Window::IsWindowAttributesApplied() const
{
    return m_bWindowAttributesApplied;
}

void Window::OnShowWindow(bool bShow)
{
    if (bShow && !m_bFirstLayout && (GetRoot() != nullptr)) {
        //First display
        PreparePaint(false);
    }
}

bool Window::PreparePaint(bool bArrange)
{
    //When estimating control sizes, Render needs width/height data, so Resize initialization is required
    bool bRet = ResizeRenderToClientSize();
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return false;
    }

    bool bUpdated = false;
    if (m_bIsArranged && pRoot->IsArranged()) {
        //If the root's configured width and height are auto, adjust the window size automatically
        AutoResizeWindow(true);
        bUpdated = true;
    }

    //Lay out the controls
    if (bArrange) {
        ArrangeRoot();
        bUpdated = true;
    }

    if (bUpdated) {
        //Window size or other changes may occur in between; sync needed
        bRet = ResizeRenderToClientSize();
    }
    return bRet;
}

bool Window::AutoResizeWindow(bool bRepaint)
{
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return false;
    }
    bool bResized = false;
    if ((pRoot != nullptr) && (!pRoot->GetFixedWidth().IsStretch() || !pRoot->GetFixedHeight().IsStretch())) {
        //Root container attributes: if width or height is not stretch type, automatically adjust the window size based on the root container's size
        UiSize maxSize(999999, 999999);
        const UiEstSize estSize = pRoot->EstimateSize(maxSize);
        if (!estSize.cx.IsStretch() || !estSize.cy.IsStretch()) {
            UiSize newSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());
            newSize.cx = std::clamp(newSize.cx, pRoot->GetMinWidth(), pRoot->GetMaxWidth());
            newSize.cy = std::clamp(newSize.cy, pRoot->GetMinHeight(), pRoot->GetMaxHeight());

            if (Dpi().HasPixelDensity()) {
                //Convert to window size
                newSize.cx = (int32_t)std::round(newSize.cx / Dpi().GetPixelDensity());
                newSize.cy = (int32_t)std::round(newSize.cy / Dpi().GetPixelDensity());
            }

            UiRect rcWindow;
            GetWindowRect(rcWindow);
            if (estSize.cx.IsStretch()) {
                newSize.cx = rcWindow.Width();
            }
            if (estSize.cy.IsStretch()) {
                newSize.cy = rcWindow.Height();
            }
            //Window height and width cannot be set to 0 (note: SDL does not support it internally)
            newSize.cx = std::max(newSize.cx, 1);
            newSize.cy = std::max(newSize.cy, 1);
            if ((rcWindow.Width() != newSize.cx) || (rcWindow.Height() != newSize.cy)) {
                Resize(newSize.cx, newSize.cy, true, false);
                bResized = true;
                if (bRepaint) {
                    InvalidateAll();
                }
            }
        }
    }
    return bResized;
}

void Window::UpdateLayoutNow()
{
    if (GetRoot() == nullptr) {
        return;
    }
    //Execute pending layout: only re-layout when a control has requested it; return immediately when there is no request
    ArrangeRoot();
}

void Window::UpdateWindowSizeAndLayout()
{
    if (GetRoot() == nullptr) {
        return;
    }
    //When estimating control sizes, Render needs width/height data, so Resize initialization is required
    ResizeRenderToClientSize();
    //If the root's configured width and height are auto, adjust the window size according to content
    AutoResizeWindow(false);
    //Execute pending control layout (the window size is now fixed and the layout result matches the window size)
    ArrangeRoot();
    //Window size may have changed in between; sync the Render size
    ResizeRenderToClientSize();
}

void Window::ArrangeRoot()
{
    UiRect rcClient;
    GetClientRect(rcClient);
    if (rcClient.IsEmpty()) {
        return;
    }
    Box* pRoot = GetRoot();
    if (pRoot == nullptr) {
        return;
    }

    //Allow Root to set Margin
    UiRect rcRoot = rcClient;
    UiMargin rcRootMargin = pRoot->GetMargin();
    rcRoot.Deflate(rcRootMargin);

    if (m_bIsArranged) {
        m_bIsArranged = false;
        if (pRoot->IsArranged() || (pRoot->GetPos() != rcRoot)) {
            //Re-layout all controls
            pRoot->SetPos(rcRoot);
        }
        else {
            //Re-layout only controls that have updates
            Control* pControl = pRoot->FindControl(ControlFinder::FindControlFromUpdate, nullptr, UIFIND_VISIBLE | UIFIND_ME_FIRST);
            while (pControl != nullptr) {
                pControl->SetPos(pControl->GetPos());
                //ASSERT(!pControl->IsArranged());
                pControl = pRoot->FindControl(ControlFinder::FindControlFromUpdate, nullptr, UIFIND_VISIBLE | UIFIND_ME_FIRST);
            }
        }
        if (!m_bFirstLayout) {
            m_bFirstLayout = true;
            OnFirstLayout();
        }
    }
    else if (pRoot->GetPos() != rcRoot) {
        //Re-layout all controls
        pRoot->SetPos(rcRoot);
    }
}

void Window::SetRenderOffset(UiPoint renderOffset)
{
    m_renderOffset = renderOffset;
    InvalidateAll();
}

void Window::SetRenderOffsetX(int renderOffsetX)
{
    m_renderOffset.x = renderOffsetX;
    InvalidateAll();
}

void Window::SetRenderOffsetY(int renderOffsetY)
{
    m_renderOffset.y = renderOffsetY;
    InvalidateAll();
}

void Window::OnFirstLayout()
{
    Box* pRoot = GetRoot();
    if ((pRoot != nullptr) && pRoot->IsVisible()) {
        pRoot->SetFadeVisible(true);
    }
}

Control* Window::OnFindControl(const UiPoint& pt) const
{
    return FindControl(pt);
}

Control* Window::FindControl(const UiPoint& pt) const
{
    if (GetRoot() == nullptr) {
        return nullptr;
    }
    Control* pControl = m_controlFinder.FindControl(pt);
    if ((pControl != nullptr) && (pControl->GetWindow() != this)) {
        ASSERT(0);
        pControl = nullptr;
    }
    return pControl;
}

Control* Window::FindToolTipControl(const UiPoint& pt) const
{
    if (GetRoot() == nullptr) {
        return nullptr;
    }
    Control* pControl = m_controlFinder.FindToolTipControl(pt);
    if (pControl != nullptr) {
        Window* pWindow = pControl->GetWindow();
        if (pWindow != this) {
            //ASSERT(0); for menus, this case occurs when a submenu is popped up
            pControl = nullptr;
        }
    }
    return pControl;
}

Control* Window::FindContextMenuControl(const UiPoint* pt) const
{
    Control* pControl = m_controlFinder.FindContextMenuControl(pt);
    if ((pControl != nullptr) && (pControl->GetWindow() != this)) {
        ASSERT(0);
        pControl = nullptr;
    }
    return pControl;
}

Box* Window::FindDroppableBox(const UiPoint& pt, uint8_t nDropInId) const
{
    Box* pControl = m_controlFinder.FindDroppableBox(pt, nDropInId);
    if ((pControl != nullptr) && (pControl->GetWindow() != this)) {
        ASSERT(0);
        pControl = nullptr;
    }
    return pControl;
}

Control* Window::FindControl(const std::string& strName) const
{
    return m_controlFinder.FindSubControlByName(GetRoot(), strName);
}

Control* Window::FindSubControlByPoint(Control* pParent, const UiPoint& pt) const
{
    return m_controlFinder.FindSubControlByPoint(pParent, pt);
}

Control* Window::FindSubControlByName(Control* pParent, const std::string& strName) const
{
    return m_controlFinder.FindSubControlByName(pParent, strName);
}

Shadow* Window::GetShadow() const
{
    return m_windowRoot->GetShadow();
}

void Window::NotifyWindowEnterFullscreen()
{
    //When entering fullscreen, restore the margins set when maximized
    m_windowRoot->ProcessWindowEnterFullscreen();
}

void Window::NotifyWindowExitFullscreen()
{
    //Window exits fullscreen state
    m_windowRoot->ProcessWindowExitFullscreen();
}

bool Window::SetFullscreenControl(Control* pFullscreenControl, const std::string& exitButtonClass)
{
    return m_windowRoot->SetFullscreenControl(pFullscreenControl, exitButtonClass);
}

void Window::ExitControlFullscreen()
{
    m_windowRoot->ExitControlFullscreen();
}

Control* Window::GetFullscreenControl() const
{
    return m_windowRoot->GetFullscreenControl();
}

void Window::OnDropEnterMsg(ControlDropType /*dropType*/, void* /*pDropData*/)
{
}

void Window::OnDropOverMsg(ControlDropType /*dropType*/, void* /*pDropData*/)
{
}

void Window::OnDropMsg(ControlDropType /*dropType*/, void* /*pDropData*/)
{
}

void Window::OnDropLeaveMsg()
{
}

void Window::OnDisplayResolutionChangedMsg(int32_t /*nColorDepth*/, int32_t /*nScreenWidth*/, int32_t /*nScreenHeight*/)
{
}

void Window::OnDisplayScaleChangedMsg(float /*fNewDisplayScale*/, float /*fNewPixelDensity*/)
{
}

void Window::OnDwmCompositionChangedMsg(bool bDwmCompositionEnabled)
{
    if (!bDwmCompositionEnabled && IsShadowAttached()) {
        //After DWM is disabled (only possible on Windows 7; DWM cannot be disabled starting from Windows 8)
        ShadowType shadowType = GetShadowType();
        if (shadowType == ShadowType::kShadowDefault) {
            shadowType = Shadow::GetDefaultShadowType(this);
        }
        if (Shadow::IsSystemShadowType(shadowType)) {
            //Automatically switch to an available shadow type
            SetShadowType(ShadowType::kShadowNone);
        }
    }
}

void Window::NotifyLanguageChanged()
{
    //When multilingual support is enabled, TextId takes priority: update the window title bar text
    if (!GetTextId().empty()) {
        SetTextId(GetTextId());
    }

    //Notify all controls to re-apply language resources and re-layout
    Box* pBox = GetRoot();
    if (pBox != nullptr) {
        pBox->OnLanguageChanged(false);
        pBox->SetPos(pBox->GetPos());
    }

    //Notify the window itself (subclasses may override) and send the language-change event
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    if (OnLanguageChanged() && !windowFlag.expired()) {
        SendWindowEvent(kWindowLanguageChangedMsg);
    }

    //Redraw the UI after language changes
    if (!windowFlag.expired()) {
        InvalidateAll();
    }
}

void Window::NotifyThemeChanged()
{
    //Notify all controls to re-apply the theme and re-layout
    std::weak_ptr<WeakFlag> windowFlag = GetWeakFlag();
    Box* pBox = GetRoot();
    if (pBox != nullptr) {
        pBox->OnThemeChanged(false);
        pBox->SetPos(pBox->GetPos());
    }
    if (windowFlag.expired()) {
        return;
    }

    //Notify the window itself (subclasses may override) and send the theme-change event

    if (OnThemeChanged() && !windowFlag.expired()) {
        SendWindowEvent(kWindowThemeChangedMsg);
    }
    //Redraw the UI after the theme changes
    if (!windowFlag.expired()) {
        InvalidateAll();
    }
}

bool Window::OnLanguageChanged()
{
    return true;
}
bool Window::OnThemeChanged()
{
    return true;
}

void Window::SetAlphaFixCorner(const UiRect& /*rc*/, bool /*bNeedDpiScale*/)
{
}

void Window::AddTextColor(const std::string& strName, const std::string& strValue)
{
    m_compatTextColorMap[strName] = strValue;
}

UiColor Window::GetTextColor(const std::string& strName) const
{
    auto it = m_compatTextColorMap.find(strName);
    if (it == m_compatTextColorMap.end()) {
        return UiColor();
    }
    return ColorManager::ConvertToUiColor(it->second);
}

void Window::RemoveTextColor(const std::string& strName)
{
    m_compatTextColorMap.erase(strName);
}

bool Window::IsUseDefaultShadowAttached() const
{
    Shadow* pShadow = GetShadow();
    return (pShadow != nullptr) ? pShadow->IsUseDefaultShadowAttached() : false;
}

void Window::SetUseDefaultShadowAttached(bool bDefault)
{
    Shadow* pShadow = GetShadow();
    if (pShadow != nullptr) {
        pShadow->SetUseDefaultShadowAttached(bDefault);
    }
}

} // namespace ui
