#include "dui/Core/WindowAttributes.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/StringUtil.h"
#include "third_party/xml/pugixml.hpp"

#include <functional>

namespace ui
{

namespace
{
    /** Whether the shadow request requires a layered window (on Windows without SDL, custom-drawn shadows must use a layered window)
    */
    bool IsShadowRequestNeedLayeredWindow(const WindowAttributeValues& values, const ShadowResolveParam& param)
    {
        if (!param.m_bLayeredRequiredForSelfDrawnShadow || param.m_bGlBackendActive) {
            return false;
        }
        if (values.m_bShadowAttachedDefined && !values.m_bShadowAttached) {
            return false;
        }
        ShadowType nShadowType = values.m_bShadowTypeDefined ? values.m_nShadowType : ShadowType::kShadowDefault;
        if (nShadowType == ShadowType::kShadowDefault) {
            nShadowType = Shadow::GetDefaultShadowType(param.m_bSystemShadowSupported);
        }
        nShadowType = Shadow::GetSupportedShadowType(nShadowType, param.m_bSystemShadowSupported);
        return Shadow::IsShadowTypeNeedLayeredWindow(nShadowType);
    }

    /** Gets the attribute list defined in the Class (style) (supports aliases)
    */
    std::string GetWindowClassAttributes(const std::string& strClassName)
    {
        const GlobalManager& globalManager = GlobalManager::Instance();
        if (!globalManager.IsInUIThread()) {
            //Non-UI threads (such as unit tests) do not query global styles, avoiding triggering UI-thread assertions
            return std::string();
        }
        std::string classAttributes = globalManager.GetClassAttributes(strClassName);
        if (classAttributes.empty()) {
            //Supports referencing styles through aliases
            const std::string aliasValue = globalManager.GetAliasValue(strClassName);
            if (!aliasValue.empty()) {
                classAttributes = globalManager.GetClassAttributes(aliasValue);
            }
        }
        return classAttributes;
    }

    /** Records warning information for window configuration (corrections when attribute values are invalid or configurations conflict; output uniformly by the caller)
    */
    void AddAttributeWarning(std::vector<std::string>* pWarnings, const std::string& strAttribute,
                             const std::string& strValue, const std::string& strReason)
    {
        if (pWarnings == nullptr) {
            return;
        }
        pWarnings->push_back(StringUtil::Printf("attribute=\"%s\", value=\"%s\": %s",
                                                strAttribute.c_str(), strValue.c_str(), strReason.c_str()));
    }
}

bool ParseWindowAttributeValues(const pugi::xml_node& root, WindowAttributeValues& values,
                                const Window* pWindow)
{
    values = WindowAttributeValues();
    if (root.empty()) {
        return false;
    }
    if (!StringUtil::IsEqualNoCase(root.name(), "Window")) {
        return false;
    }

    //Apply a single attribute to values
    std::function<void(const std::string&, const std::string&)> applyAttribute;
    applyAttribute = [&values, pWindow](const std::string& strName, const std::string& strValue2) {
        //Window attributes support variable expansion (consistent with control attributes), e.g.: caption="0,0,0,${SIZE_TITLEBAR_HEIGHT}"
        const std::string strValue = GlobalManager::Instance().GetExpandVarStrings(strValue2);
        if (StringUtil::IsEqualNoCase(strName, "use_system_caption")) {
            values.m_bUseSystemCaption = StringUtil::IsValueTrue(strValue);
            values.m_bUseSystemCaptionDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "size_box") ||
                 StringUtil::IsEqualNoCase(strName, "sizebox")) {
            AttributeUtil::ParseRectValue(strValue.c_str(), values.m_rcSizeBox, false);
            values.m_bSizeBoxDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "caption")) {
            AttributeUtil::ParseRectValue(strValue.c_str(), values.m_rcCaption);
            values.m_bCaptionDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "snap_layout_menu")) {
            values.m_bEnableSnapLayoutMenu = StringUtil::IsValueTrue(strValue);
            values.m_bEnableSnapLayoutMenuDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "sys_menu")) {
            values.m_bEnableSysMenu = StringUtil::IsValueTrue(strValue);
            values.m_bEnableSysMenuDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "sys_menu_rect")) {
            AttributeUtil::ParseRectValue(strValue.c_str(), values.m_rcSysMenuRect);
            values.m_bSysMenuRectDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "icon")) {
            values.m_windowIcon = strValue;
            values.m_bWindowIconDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "text")) {
            values.m_windowText = strValue;
            values.m_bWindowTextDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "text_id") ||
                 StringUtil::IsEqualNoCase(strName, "textid")) {
            values.m_windowTextId = strValue;
            values.m_bWindowTextIdDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "round_corner") ||
                 StringUtil::IsEqualNoCase(strName, "roundcorner")) {
            AttributeUtil::ParseSizeValue(strValue.c_str(), values.m_szRoundCorner);
            if ((values.m_szRoundCorner.cx == 0) != (values.m_szRoundCorner.cy == 0)) {
                //The two parameters must either both equal 0 or both be greater than 0
                AddAttributeWarning(&values.m_warnings, strName, strValue,
                                    "the two values must be both zero or both positive, ignored");
            }
            else {
                values.m_bRoundCornerDefined = true;
            }
        }
        else if (StringUtil::IsEqualNoCase(strName, "size_contain_shadow")) {
            values.m_bSizeContainShadow = StringUtil::IsValueTrue(strValue);
            values.m_bSizeContainShadowDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_attached") ||
                 StringUtil::IsEqualNoCase(strName, "shadowattached")) {
            values.m_bShadowAttached = StringUtil::IsValueTrue(strValue);
            values.m_bShadowAttachedDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_type")) {
            ShadowType nShadowType = ShadowType::kShadowDefault;
            if (Shadow::GetShadowType(strValue, nShadowType)) {
                values.m_nShadowType = nShadowType;
                values.m_bShadowTypeDefined = true;
            }
            else {
                AddAttributeWarning(&values.m_warnings, strName, strValue, "invalid value, ignored");
            }
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_image") ||
                 StringUtil::IsEqualNoCase(strName, "shadowimage")) {
            values.m_shadowImage = strValue;
            values.m_bShadowImageDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_corner") ||
                 StringUtil::IsEqualNoCase(strName, "shadowcorner")) {
            AttributeUtil::ParsePaddingValue(strValue.c_str(), values.m_rcShadowCorner);
            values.m_bShadowCornerDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_border_round")) {
            AttributeUtil::ParseSizeValue(strValue.c_str(), values.m_szShadowBorderRound);
            values.m_bShadowBorderRoundDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_border_size")) {
            values.m_nShadowBorderSize = StringUtil::StringToInt32(strValue);
            values.m_bShadowBorderSizeDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_border_color")) {
            values.m_shadowBorderColor = strValue;
            values.m_bShadowBorderColorDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "shadow_snap")) {
            values.m_bEnableShadowSnap = StringUtil::IsValueTrue(strValue);
            values.m_bEnableShadowSnapDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "layered_window") ||
                 StringUtil::IsEqualNoCase(strName, "layeredwindow")) {
            values.m_bLayeredWindow = StringUtil::IsValueTrue(strValue);
            values.m_bLayeredWindowDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "alpha")) {
            //Set window transparency (0 - 255), valid only when using a layered window
            const int32_t nAlpha = StringUtil::StringToInt32(strValue);
            if ((nAlpha >= 0) && (nAlpha <= 255)) {
                values.m_nAlpha = nAlpha;
                values.m_bAlphaDefined = true;
            }
            else {
                AddAttributeWarning(&values.m_warnings, strName, strValue, "value out of range [0,255], ignored");
            }
        }
        else if (StringUtil::IsEqualNoCase(strName, "opacity")) {
            //Set window opacity (0 - 255); this value is used as a parameter in SetLayeredWindowAttributes
            const int32_t nOpacity = StringUtil::StringToInt32(strValue);
            if ((nOpacity >= 0) && (nOpacity <= 255)) {
                values.m_nOpacity = nOpacity;
                values.m_bOpacityDefined = true;
            }
            else {
                AddAttributeWarning(&values.m_warnings, strName, strValue, "value out of range [0,255], ignored");
            }
        }
        else if (StringUtil::IsEqualNoCase(strName, "drag_drop")) {
            values.m_bEnableDragDrop = StringUtil::IsValueTrue(strValue);
            values.m_bEnableDragDropDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "render_backend_type")) {
            RenderBackendType backendType = RenderBackendType::kRaster_BackendType;
            if (StringUtil::IsEqualNoCase(strValue, "GL") ||
                StringUtil::IsEqualNoCase(strValue, "GPU")) {
                backendType = RenderBackendType::kNativeGL_BackendType;
            }
            else if (!StringUtil::IsEqualNoCase(strValue, "CPU")) {
                //Invalid configuration value: handle as CPU rendering and record a warning
                ASSERT(0);
                AddAttributeWarning(&values.m_warnings, strName, strValue,
                                    "invalid value, use CPU rendering");
            }
            values.m_renderBackendType = backendType;
            values.m_bRenderBackendTypeDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "vsync")) {
            values.m_bVsync = StringUtil::IsValueTrue(strValue);
            values.m_bVsyncDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "msaa")) {
            int32_t nMsaaSampleCount = StringUtil::StringToInt32(strValue);
            if (nMsaaSampleCount < 0) {
                AddAttributeWarning(&values.m_warnings, strName, strValue,
                                    "negative value, reset to 0");
                nMsaaSampleCount = 0;
            }
            values.m_nMsaaSampleCount = nMsaaSampleCount;
            values.m_bMsaaDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "sdl_render_name")) {
            //Name of the desired SDL Render
            values.m_sdlRenderName = strValue;
            values.m_bSdlRenderNameDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "size")) {
            AttributeUtil::ParseWindowSize(pWindow, strValue.c_str(), values.m_szSize,
                                           &values.m_bSizeScaledCX, &values.m_bSizeScaledCY,
                                           &values.m_bSizePercentCX, &values.m_bSizePercentCY);
            values.m_bSizeDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "min_size") ||
                 StringUtil::IsEqualNoCase(strName, "mininfo")) {
            AttributeUtil::ParseSizeValue(strValue.c_str(), values.m_szMinSize);
            values.m_bMinSizeDefined = true;
        }
        else if (StringUtil::IsEqualNoCase(strName, "max_size") ||
                 StringUtil::IsEqualNoCase(strName, "maxinfo")) {
            AttributeUtil::ParseSizeValue(strValue.c_str(), values.m_szMaxSize);
            values.m_bMaxSizeDefined = true;
        }
        else {
            //Unrecognized attribute: record it for the caller to warn uniformly
            values.m_unknownAttributes.push_back(strName);
        }
    };

    //Apply attributes defined in the Class (style) and its parent Classes: parent Class first, current Class second
    std::vector<std::string> resolvedClasses;
    std::function<void(const std::string&, int32_t)> applyClassAttributes;
    applyClassAttributes = [&](const std::string& strClassList, int32_t nDepth) {
        if (nDepth > 16) {
            //Prevent cyclic references between Classes from causing infinite recursion
            return;
        }
        const std::vector<std::string> classList = StringUtil::Split(strClassList, " \t\r\n");
        for (const std::string& strClassName : classList) {
            if (strClassName.empty()) {
                continue;
            }
            bool bResolved = false;
            for (const std::string& strResolvedName : resolvedClasses) {
                if (StringUtil::IsEqualNoCase(strResolvedName, strClassName)) {
                    bResolved = true;
                    break;
                }
            }
            if (bResolved) {
                continue;
            }
            resolvedClasses.push_back(strClassName);

            const std::string classAttributes = GetWindowClassAttributes(strClassName);
            if (classAttributes.empty()) {
                //Attributes defined by this Class were not found
                continue;
            }
            std::vector<std::pair<std::string, std::string>> attributeList;
            if (!AttributeUtil::ParseAttributeList(classAttributes, attributeList)) {
                continue;
            }
            //First recursively apply parent Class, then apply the remaining attributes in the current Class
            for (const auto& attribute : attributeList) {
                if (StringUtil::IsEqualNoCase(attribute.first, "class")) {
                    applyClassAttributes(attribute.second, nDepth + 1);
                }
            }
            for (const auto& attribute : attributeList) {
                if (StringUtil::IsEqualNoCase(attribute.first, "class")) {
                    continue;
                }
                applyAttribute(attribute.first, attribute.second);
            }
        }
    };

    //First apply common attributes defined by the Class, then apply attributes of the node itself (node attributes have higher priority)
    const std::string strClassList = root.attribute("class").as_string();
    if (!strClassList.empty()) {
        applyClassAttributes(strClassList, 0);
    }
    for (pugi::xml_attribute attr : root.attributes()) {
        const std::string strName = attr.name();
        if (StringUtil::IsEqualNoCase(strName, "class")) {
            //Class attributes were already handled above
            continue;
        }
        applyAttribute(strName, attr.value());
    }
    return true;
}

ShadowAttributes ResolveShadowAttributes(const WindowAttributeValues& values,
                                         const ShadowResolveParam& param,
                                         std::vector<std::string>* pWarnings)
{
    ShadowAttributes shadow;

    //When using the system title bar, the effective shadow must be disabled (the requested value is retained)
    const bool bUseSystemCaption = values.m_bUseSystemCaptionDefined && values.m_bUseSystemCaption;
    shadow.m_bShadowAttached = (!values.m_bShadowAttachedDefined || values.m_bShadowAttached) && !bUseSystemCaption;
    if (bUseSystemCaption && (!values.m_bShadowAttachedDefined || values.m_bShadowAttached)) {
        AddAttributeWarning(pWarnings, "shadow_attached", "true",
                            ("conflicts with use_system_caption=\"true\", shadow is temporarily disabled, "
                               "the configured value is preserved"));
    }

    //Derive the effective shadow type
    shadow.m_nShadowType = values.m_bShadowTypeDefined ? values.m_nShadowType : ShadowType::kShadowDefault;
    if (shadow.m_nShadowType == ShadowType::kShadowDefault) {
        shadow.m_nShadowType = Shadow::GetDefaultShadowType(param.m_bSystemShadowSupported);
    }
    //When system shadows are unsupported, convert to an actually supported custom-drawn shadow type
    shadow.m_nShadowType = Shadow::GetSupportedShadowType(shadow.m_nShadowType, param.m_bSystemShadowSupported);

    //When GL is effective, custom-drawn shadows are not allowed: switch to system shadow (when supported) or None
    if (shadow.m_bShadowAttached && param.m_bGlBackendActive &&
        Shadow::IsShadowTypeNeedLayeredWindow(shadow.m_nShadowType)) {
        shadow.m_nShadowType = param.m_bSystemShadowSupported ? ShadowType::kShadowSystemDefault
                                                              : ShadowType::kShadowNone;
        AddAttributeWarning(pWarnings, "shadow_type", "self_drawn",
                            ("conflicts with render_backend_type=\"GL\", switched to a supported shadow type, "
                               "the configured value is preserved"));
    }

    //Windows non-SDL: when the layered window is disabled, custom-drawn shadows cannot be drawn; effective shadow is disabled (requested value retained)
    if (shadow.m_bShadowAttached && param.m_bLayeredRequiredForSelfDrawnShadow && !param.m_bLayeredWindow &&
        Shadow::IsShadowTypeNeedLayeredWindow(shadow.m_nShadowType)) {
        shadow.m_bShadowAttached = false;
        AddAttributeWarning(pWarnings, "shadow_attached", "true",
                            ("requires a layered window, shadow is temporarily disabled, "
                               "the configured value is preserved"));
    }

    if (!shadow.m_bShadowAttached) {
        //Shadow disabled: clear nine-patch attributes (shadow image no longer participates in calculations)
        shadow.m_rcShadowCorner.Clear();
        return shadow;
    }
    if (!values.m_rcShadowCorner.IsEmpty()) {
        //Valid nine-patch attributes configured in XML: use them directly
        shadow.m_rcShadowCorner = values.m_rcShadowCorner;
        return shadow;
    }

    //No nine-patch attributes configured (or parsed result is empty): get default nine-patch attributes by shadow type
    UiSize szBorderRound;
    std::string shadowImage;
    Shadow::GetShadowParam(nullptr, shadow.m_nShadowType,
                           szBorderRound, shadow.m_rcShadowCorner, shadowImage);
    return shadow;
}

LayeredWindowAttributes ResolveLayeredWindowAttributes(const WindowAttributeValues& values,
                                                       const ShadowResolveParam& param,
                                                       std::vector<std::string>* pWarnings)
{
    LayeredWindowAttributes result;
    const bool bSdl = param.m_bSdlTransparent;
    const bool bUseSystemCaption = values.m_bUseSystemCaptionDefined && values.m_bUseSystemCaption;
    const bool bAlphaRequest = values.m_bAlphaDefined && (values.m_nAlpha < 255);
    const bool bOpacityRequest = values.m_bOpacityDefined && (values.m_nOpacity < 255);

    bool bDefined = values.m_bLayeredWindowDefined;
    bool bLayered = values.m_bLayeredWindow;
    if (!bDefined) {
        if (bSdl) {
            //SDL: layered_window means SDL_WINDOW_TRANSPARENT; enabled by default when not explicitly configured
            bDefined = true;
            bLayered = param.m_bSdlTransparentSupported;
            if (!bLayered) {
                AddAttributeWarning(pWarnings, "layered_window", "true",
                                    ("the current platform or renderer does not support transparent windows, "
                                       "the configured value is preserved"));
            }
        }
        else if (param.m_bGlBackendActive) {
            //GL effective: layered window is not allowed
            bDefined = true;
            bLayered = false;
        }
        else if (bUseSystemCaption) {
            //Using system title bar: disable layered window by default
            bDefined = true;
            bLayered = false;
        }
        else if (bOpacityRequest || bAlphaRequest) {
            //Using opacity/alpha: layered window is required by default
            bDefined = true;
            bLayered = true;
        }
        else if (IsShadowRequestNeedLayeredWindow(values, param)) {
            //Shadow type requires a layered window
            bDefined = true;
            bLayered = true;
        }
    }

    //Conflict handling: high-priority conditions disable the effective value of the layered window; the requested value is retained
    if (!bSdl && bUseSystemCaption && bLayered) {
        if (values.m_bLayeredWindowDefined && values.m_bLayeredWindow) {
            AddAttributeWarning(pWarnings, "layered_window", "true",
                                ("conflicts with use_system_caption=\"true\", layered window is disabled, "
                                   "the configured value is preserved"));
        }
        bLayered = false;
    }
    if (!bSdl && param.m_bGlBackendActive && bLayered) {
        AddAttributeWarning(pWarnings, "layered_window", "true",
                            ("conflicts with render_backend_type=\"GL\", layered window is disabled, "
                               "the configured value is preserved"));
        bLayered = false;
    }
    if (bSdl && bLayered && !param.m_bSdlTransparentSupported) {
        AddAttributeWarning(pWarnings, "layered_window", "true",
                            "transparent windows are not supported, the configured value is preserved");
        bLayered = false;
    }

    result.m_bIsLayeredWindow = bLayered;
    result.m_bIsLayeredWindowDefined = bDefined;

    //Transparency/opacity: only record the effective value that needs to be set
    bool bAlphaEffective = bAlphaRequest;
    bool bOpacityEffective = bOpacityRequest;
    if (bSdl) {
        //SDL: opacity maps directly to SDL_SetWindowOpacity and does not depend on transparent windows; alpha depends on transparent windows
        if (!bLayered && bAlphaEffective) {
            AddAttributeWarning(pWarnings, "alpha", StringUtil::Printf("%d", values.m_nAlpha),
                                "requires a transparent window, ignored, the configured value is preserved");
            bAlphaEffective = false;
        }
    }
    else if (!bLayered) {
        //Windows non-SDL: both transparency and opacity require a layered window
        if (bAlphaEffective) {
            AddAttributeWarning(pWarnings, "alpha", StringUtil::Printf("%d", values.m_nAlpha),
                                "requires a layered window, ignored, the configured value is preserved");
            bAlphaEffective = false;
        }
        if (bOpacityEffective) {
            AddAttributeWarning(pWarnings, "opacity", StringUtil::Printf("%d", values.m_nOpacity),
                                "requires a layered window, ignored, the configured value is preserved");
            bOpacityEffective = false;
        }
    }
    if (bAlphaEffective) {
        result.m_nAlpha = values.m_nAlpha;
        result.m_bAlphaDefined = true;
    }
    if (bOpacityEffective) {
        result.m_nOpacity = values.m_nOpacity;
        result.m_bOpacityDefined = true;
    }
    return result;
}

RenderBackendAttributes ResolveRenderBackendAttributes(const WindowAttributeValues& values,
                                                       const RenderBackendResolveParam& param,
                                                       std::vector<std::string>* pWarnings)
{
    RenderBackendAttributes result;
    //Field-by-field parsing: XML > default configuration (global configuration) > built-in default values
    result.m_backendType = values.m_bRenderBackendTypeDefined ? values.m_renderBackendType
                                                              : param.m_defaultBackendType;
    result.m_nMsaaSampleCount = values.m_bMsaaDefined ? values.m_nMsaaSampleCount
                                                      : param.m_nDefaultMsaaSampleCount;
    //The vsync attribute in XML being true means enabling vertical sync
    result.m_bDisableVsync = values.m_bVsyncDefined ? !values.m_bVsync
                                                    : param.m_bDefaultDisableVsync;

    //When the platform/build does not support GL, normalize to CPU in the Resolve stage and record a warning (avoid silently changing in SetRenderBackendType)
    if ((result.m_backendType == RenderBackendType::kNativeGL_BackendType) && !param.m_bGlSupported) {
        result.m_backendType = RenderBackendType::kRaster_BackendType;
        result.m_nMsaaSampleCount = 0;
        result.m_bDisableVsync = false;
        result.m_bFallbackToRaster = true;
        AddAttributeWarning(pWarnings, "render_backend_type", "GL",
                            ("GL backend is not supported in this build/platform, use CPU rendering, "
                               "the configured value is preserved"));
    }
    return result;
}

ResolvedWindowAttributes ResolveWindowAttributes(const WindowAttributeValues& values,
                                                 const RenderBackendResolveParam& renderParam,
                                                 const ShadowResolveParam& param,
                                                 std::vector<std::string>* pWarnings)
{
    ResolvedWindowAttributes resolved;

    //[Step 1/2] Render backend: the highest-priority effective conclusion; subsequent conflicts follow it
    resolved.m_render = ResolveRenderBackendAttributes(values, renderParam, pWarnings);

    ShadowResolveParam shadowParam = param;
    shadowParam.m_bGlBackendActive = (resolved.m_render.m_backendType == RenderBackendType::kNativeGL_BackendType);

    //[Step 2] Layered window: determine the effective value from the requested value and render backend
    resolved.m_layered = ResolveLayeredWindowAttributes(values, shadowParam, pWarnings);

    //[Step 3] Shadow: use the final layered window state to determine whether custom-drawn shadows are available
    shadowParam.m_bLayeredWindow = resolved.m_layered.m_bIsLayeredWindow;
    resolved.m_shadow = ResolveShadowAttributes(values, shadowParam, pWarnings);
    return resolved;
}

UiSize ResolveWindowInitSize(const WindowAttributeValues& values,
                             const WindowInitSizeResolveParam& param,
                             const DpiManager& dpi,
                             std::vector<std::string>* pWarnings)
{
    UiSize initSize;
    if (!values.m_bSizeDefined) {
        return initSize;
    }
    int32_t cx = values.m_szSize.cx;
    int32_t cy = values.m_szSize.cy;

    //If min/max attributes have not been DPI-scaled, DPI-scale them first, then clamp
    UiSize minSize = param.m_szMinSize;
    UiSize maxSize = param.m_szMaxSize;
    if (!param.m_bMinMaxScaled && values.m_bSizeScaledCX) {
        dpi.ScaleWindowSize(minSize.cx);
        dpi.ScaleWindowSize(maxSize.cx);
    }
    if (!param.m_bMinMaxScaled && values.m_bSizeScaledCY) {
        dpi.ScaleWindowSize(minSize.cy);
        dpi.ScaleWindowSize(maxSize.cy);
    }

    //min_size greater than max_size is a configuration conflict: ignore max_size to ensure the minimum size constraint is not violated
    if ((minSize.cx > 0) && (maxSize.cx > 0) && (minSize.cx > maxSize.cx)) {
        AddAttributeWarning(pWarnings, "max_size", StringUtil::Printf("%d", maxSize.cx),
                            "is smaller than min_size, ignored");
        maxSize.cx = 0;
    }
    if ((minSize.cy > 0) && (maxSize.cy > 0) && (minSize.cy > maxSize.cy)) {
        AddAttributeWarning(pWarnings, "max_size", StringUtil::Printf("%d", maxSize.cy),
                            "is smaller than min_size, ignored");
        maxSize.cy = 0;
    }

    bool bClamped = false;
    if ((minSize.cx > 0) && (cx < minSize.cx)) {
        cx = minSize.cx;
        bClamped = true;
    }
    if ((maxSize.cx > 0) && (cx > maxSize.cx)) {
        cx = maxSize.cx;
        bClamped = true;
    }
    if ((minSize.cy > 0) && (cy < minSize.cy)) {
        cy = minSize.cy;
        bClamped = true;
    }
    if ((maxSize.cy > 0) && (cy > maxSize.cy)) {
        cy = maxSize.cy;
        bClamped = true;
    }
    if (bClamped) {
        AddAttributeWarning(pWarnings, "size", StringUtil::Printf("%d,%d", values.m_szSize.cx, values.m_szSize.cy),
                            "clamped to the min_size/max_size range");
    }

    //If the size value has not been DPI-scaled, apply DPI scaling
    if (!values.m_bSizeScaledCX) {
        dpi.ScaleWindowSize(cx);
    }
    if (!values.m_bSizeScaledCY) {
        dpi.ScaleWindowSize(cy);
    }

    if (!param.m_bSizeContainShadow && param.m_bShadowAttached && !param.m_bWindowMaximized) {
        //Window size specified in XML configuration; if a fixed value is set, it does not include the shadow area
        if (!values.m_bSizePercentCX) {
            UiPadding rcShadowCorner = param.m_rcShadowCorner;
            dpi.ScaleWindowSize(rcShadowCorner.left);
            dpi.ScaleWindowSize(rcShadowCorner.right);
            cx += rcShadowCorner.left + rcShadowCorner.right;
        }
        if (!values.m_bSizePercentCY) {
            UiPadding rcShadowCorner = param.m_rcShadowCorner;
            dpi.ScaleWindowSize(rcShadowCorner.top);
            dpi.ScaleWindowSize(rcShadowCorner.bottom);
            cy += rcShadowCorner.top + rcShadowCorner.bottom;
        }
    }
    AttributeUtil::ValidateWindowSize(param.m_pWindow, cx, cy);
    initSize.cx = cx;
    initSize.cy = cy;
    return initSize;
}

} // namespace ui
