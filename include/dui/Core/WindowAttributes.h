#ifndef UI_CORE_WINDOW_ATTRIBUTES_H_
#define UI_CORE_WINDOW_ATTRIBUTES_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/Shadow.h"
#include "dui/Render/IRender.h"
#include <vector>

namespace pugi
{
    //XML parser related definitions
    class xml_node;
}

namespace ui
{

class DpiManager;
class Window;

/** Parsed result of window (Window node) attributes in XML
*
*   This structure stores only "raw parsed values" and performs no default-value inference:
*   - Each attribute has an m_bXxxDefined flag: true means the attribute is defined in XML and its value is valid;
*   - For undefined attributes, values retain the struct defaults and callers should not read them;
*   - Attribute name matching is case-insensitive and supports legacy aliases (such as sizebox, shadowattached, etc.).
*
*   The parse result is independent of attribute order in XML, and the same configuration is parsed only once.
*/
struct DUI_API WindowAttributeValues
{
    /** Whether to use the system title bar
    */
    bool m_bUseSystemCaption = false;
    bool m_bUseSystemCaptionDefined = false;

    /** Resizable border range information for the four sides of the window
    */
    UiRect m_rcSizeBox;
    bool m_bSizeBoxDefined = false;

    /** Title bar area information
    */
    UiRect m_rcCaption;
    bool m_bCaptionDefined = false;

    /** Whether to enable the snap layout menu
    */
    bool m_bEnableSnapLayoutMenu = false;
    bool m_bEnableSnapLayoutMenuDefined = false;

    /** Whether to enable the system menu
    */
    bool m_bEnableSysMenu = false;
    bool m_bEnableSysMenuDefined = false;

    /** System menu area information
    */
    UiRect m_rcSysMenuRect;
    bool m_bSysMenuRectDefined = false;

    /** Window icon
    */
    std::string m_windowIcon;
    bool m_bWindowIconDefined = false;

    /** Window title text
    */
    std::string m_windowText;
    bool m_bWindowTextDefined = false;

    /** Text ID for the window title (localization)
    */
    std::string m_windowTextId;
    bool m_bWindowTextIdDefined = false;

    /** Window corner radius
    */
    UiSize m_szRoundCorner;
    bool m_bRoundCornerDefined = false;

    /** Whether the size configured for the window includes the shadow
    */
    bool m_bSizeContainShadow = false;
    bool m_bSizeContainShadowDefined = false;

    /** Whether shadow effects are supported (defaults to "shadow supported" when undefined, consistent with the original logic)
    */
    bool m_bShadowAttached = true;
    bool m_bShadowAttachedDefined = false;

    /** Shadow type (remains kShadowDefault on parse failure, with Defined false)
    */
    ShadowType m_nShadowType = ShadowType::kShadowDefault;
    bool m_bShadowTypeDefined = false;

    /** Shadow image attribute
    */
    std::string m_shadowImage;
    bool m_bShadowImageDefined = false;

    /** Shadow nine-slice attribute (not DPI-scaled)
    */
    UiPadding m_rcShadowCorner;
    bool m_bShadowCornerDefined = false;

    /** Shadow corner radius (not DPI-scaled)
    */
    UiSize m_szShadowBorderRound;
    bool m_bShadowBorderRoundDefined = false;

    /** Shadow border size (not DPI-scaled)
    */
    int32_t m_nShadowBorderSize = 0;
    bool m_bShadowBorderSizeDefined = false;

    /** Shadow border color
    */
    std::string m_shadowBorderColor;
    bool m_bShadowBorderColorDefined = false;

    /** Whether the shadow supports window snap operations
    */
    bool m_bEnableShadowSnap = false;
    bool m_bEnableShadowSnapDefined = false;

    /** Whether this is a layered window
    */
    bool m_bLayeredWindow = false;
    bool m_bLayeredWindowDefined = false;

    /** Window transparency (0 - 255), valid only when using a layered window
    */
    int32_t m_nAlpha = 255;
    bool m_bAlphaDefined = false;

    /** Window opacity (0 - 255); this value is used as a parameter in SetLayeredWindowAttributes
    */
    int32_t m_nOpacity = 255;
    bool m_bOpacityDefined = false;

    /** Whether to enable window drag-and-drop
    */
    bool m_bEnableDragDrop = false;
    bool m_bEnableDragDropDefined = false;

    /** Backend rendering method
    */
    RenderBackendType m_renderBackendType = RenderBackendType::kRaster_BackendType;
    bool m_bRenderBackendTypeDefined = false;

    /** Whether to enable vertical sync (valid only for OpenGL rendering)
    */
    bool m_bVsync = true;
    bool m_bVsyncDefined = false;

    /** MSAA sample count (valid only for OpenGL rendering)
    */
    int32_t m_nMsaaSampleCount = 0;
    bool m_bMsaaDefined = false;

    /** Desired SDL Render name (optional parameter)
    */
    std::string m_sdlRenderName;
    bool m_bSdlRenderNameDefined = false;

    /** Initial window size
    *   m_bSizeScaledCX/CY indicates whether the width/height of m_szSize have been DPI-scaled;
    *   m_bSizePercentCX/CY indicates whether the width/height of m_szSize are calculated as screen percentages.
    */
    UiSize m_szSize;
    bool m_bSizeDefined = false;
    bool m_bSizeScaledCX = false;
    bool m_bSizeScaledCY = false;
    bool m_bSizePercentCX = false;
    bool m_bSizePercentCY = false;

    /** Minimum window size (not DPI-scaled)
    */
    UiSize m_szMinSize;
    bool m_bMinSizeDefined = false;

    /** Maximum window size (not DPI-scaled)
    */
    UiSize m_szMaxSize;
    bool m_bMaxSizeDefined = false;

    /** Attribute names not recognized in XML (used for configuration error warnings)
    */
    std::vector<std::string> m_unknownAttributes;

    /** Configuration warning messages (correction notes for invalid attribute values or configuration conflicts, output uniformly by the caller)
    */
    std::vector<std::string> m_warnings;
};

/** Parse all attributes of a window (Window node) in XML in a single pass
* @param [in] root Window node (root node of the XML)
* @param [out] values Parse result (reset before parsing)
* @param [in] pWindow Associated window used to parse the size attribute (percentages are calculated based on the screen containing the window); may be nullptr
* @return Returns true when root is a valid "Window" node; otherwise false
*/
bool DUI_API ParseWindowAttributeValues(const pugi::xml_node& root, WindowAttributeValues& values,
                                           const Window* pWindow = nullptr);

/** Input parameters for shadow resolution (does not read window state, for easy reuse and testing)
*/
struct DUI_API ShadowResolveParam
{
    /** Whether the window supports system shadows (corresponds to NativeWnd()->IsSystemShadowSupported())
    */
    bool m_bSystemShadowSupported = false;

    /** Whether the window is currently a layered window (used to determine whether self-drawn shadows are available)
    */
    bool m_bLayeredWindow = false;

    /** Whether the currently active rendering backend is GL (layered windows and self-drawn shadows are not allowed when GL is active)
    */
    bool m_bGlBackendActive = false;

    /** Whether this is an SDL build (under SDL, layered_window means SDL_WINDOW_TRANSPARENT and does not use OS layered windows)
    */
#if defined (DUI_BUILD_FOR_SDL)
    bool m_bSdlTransparent = true;
#else
    bool m_bSdlTransparent = false;
#endif

    /** Whether SDL transparent windows are supported by the platform/Render (ignored in non-SDL builds)
    */
    bool m_bSdlTransparentSupported = true;

    /** Whether self-drawn shadows must use a layered window (true for Windows non-SDL, false for SDL)
    */
#if defined (DUI_BUILD_FOR_SDL)
    bool m_bLayeredRequiredForSelfDrawnShadow = false;
#else
    bool m_bLayeredRequiredForSelfDrawnShadow = true;
#endif
};

/** Resolution result of shadow attributes
*/
struct DUI_API ShadowAttributes
{
    /** Whether shadow effects are ultimately supported
    */
    bool m_bShadowAttached = true;

    /** Final shadow type (will not equal ShadowType::kShadowDefault)
    */
    ShadowType m_nShadowType = ShadowType::kShadowDefault;

    /** Final shadow nine-slice attribute (not DPI-scaled)
    *   All zeros when shadows are not enabled
    */
    UiPadding m_rcShadowCorner;
};

/** Resolve window shadow attributes (pure function, does not depend on the window object)
*   Rules:
*   1. shadow_attached defaults to true when undefined; when explicitly set to false, the nine-slice attribute is cleared;
*   2. When the system title bar is used, the effective shadow is disabled (requested value is preserved and a warning is recorded);
*   3. When shadow_type is undefined or configured as "default", use the system shadow if the system supports it; otherwise use the default self-drawn shadow;
*   4. When GL is active, self-drawn shadows switch to system shadows (if supported) or None (requested value preserved and a warning recorded);
*   5. On Windows non-SDL, when the layered window is disabled, self-drawn shadows cannot work and the effective shadow is disabled (requested value preserved and a warning recorded);
*   6. When shadow_corner is undefined or the parse result is empty, use the default nine-slice attribute corresponding to the shadow type.
* @param [out] pWarnings Warning messages for configuration conflicts; may be nullptr
*/
ShadowAttributes DUI_API ResolveShadowAttributes(const WindowAttributeValues& values,
                                                    const ShadowResolveParam& param,
                                                    std::vector<std::string>* pWarnings = nullptr);

/** Resolution result of layered window attributes
*/
struct DUI_API LayeredWindowAttributes
{
    /** Final layered window state
    */
    bool m_bIsLayeredWindow = false;

    /** Whether the layered window state is valid (false means the window's layered window attribute does not need to change)
    */
    bool m_bIsLayeredWindowDefined = false;

    /** Effective window transparency; m_bAlphaDefined true means this value needs to be set
    */
    int32_t m_nAlpha = 255;
    bool m_bAlphaDefined = false;

    /** Effective window opacity; m_bOpacityDefined true means this value needs to be set
    */
    int32_t m_nOpacity = 255;
    bool m_bOpacityDefined = false;
};

/** Resolve window layered-window and transparency attributes (pure function, does not depend on the window object)
*   Rules (consistent with the resolution during window creation):
*   1. Explicitly configured layered_window takes precedence; an explicit false will not be re-enabled by opacity/alpha;
*   2. When unconfigured (Windows non-SDL): layered window is enabled by default when opacity < 255 or alpha < 255;
*   3. When unconfigured (Windows non-SDL): layered window is disabled by default when the system title bar or GL backend is active;
*   4. When unconfigured (Windows non-SDL): if shadows are enabled and the shadow type requires a layered window, layered window is enabled by default;
*   5. On Windows non-SDL, system title bar, GL backend, and layered window are mutually exclusive; if configured together, the layered window is disabled (a warning is recorded);
*   6. In SDL builds, when layered_window is not explicitly configured, transparent windows are enabled by default; the system title bar does not force transparent windows off;
*   7. Under SDL, opacity does not depend on transparent windows, while alpha does;
*   8. Non-layered windows do not support transparency/opacity (except opacity under SDL); on conflict, only effective values are disabled and a warning is emitted.
* @param [out] pWarnings Warning messages for configuration conflicts; may be nullptr
*/
LayeredWindowAttributes DUI_API ResolveLayeredWindowAttributes(const WindowAttributeValues& values,
                                                                  const ShadowResolveParam& param,
                                                                  std::vector<std::string>* pWarnings = nullptr);

/** Input parameters for render backend resolution (window default configuration or global configuration)
*/
struct DUI_API RenderBackendResolveParam
{
    /** Default backend rendering method
    */
    RenderBackendType m_defaultBackendType = RenderBackendType::kRaster_BackendType;

    /** Default MSAA sample count
    */
    int32_t m_nDefaultMsaaSampleCount = 0;

    /** Whether vertical sync is disabled by default
    */
    bool m_bDefaultDisableVsync = kDefaultDisableVsync;

    /** Whether the platform/build supports the GL backend (true for Windows non-SDL; false for SDL and other platforms)
    */
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    bool m_bGlSupported = true;
#else
    bool m_bGlSupported = false;
#endif
};

/** Resolution result of render backend attributes
*/
struct DUI_API RenderBackendAttributes
{
    /** Final rendering method
    */
    RenderBackendType m_backendType = RenderBackendType::kRaster_BackendType;

    /** Final MSAA sample count
    */
    int32_t m_nMsaaSampleCount = 0;

    /** Whether vertical sync is ultimately disabled
    */
    bool m_bDisableVsync = kDefaultDisableVsync;

    /** Whether normalized to CPU rendering because the platform/build does not support GL (caller outputs logs)
    */
    bool m_bFallbackToRaster = false;
};

/** Resolve window render backend attributes (pure function, does not depend on the window object)
*   Rules:
*   1. Resolve render_backend_type, msaa, vsync field by field: XML > default configuration (global configuration);
*   2. When the platform/build does not support GL, the effective backend is normalized to CPU, MSAA and vsync are reset, and a warning is recorded;
*   3. Conflicts between GL and layered windows/transparency/self-drawn shadows are disabled in order by the Layered Window and Shadow Resolve functions; no fallback is done here.
* @param [out] pWarnings Warning messages for configuration conflicts; may be nullptr
*/
RenderBackendAttributes DUI_API ResolveRenderBackendAttributes(const WindowAttributeValues& values,
                                                                  const RenderBackendResolveParam& param,
                                                                  std::vector<std::string>* pWarnings = nullptr);

/** Unified Resolve result for window attributes (in the order specified by the documentation: title bar -> render backend -> shadow -> layered window)
*/
struct DUI_API ResolvedWindowAttributes
{
    /** Render backend */
    RenderBackendAttributes m_render;

    /** Shadow */
    ShadowAttributes m_shadow;

    /** Layered window and transparency */
    LayeredWindowAttributes m_layered;
};

/** Unified Resolve of window attributes (pure function, does not depend on the window object)
*   Executed in fixed order: determine render backend -> determine shadow -> finally determine layered window;
*   Higher-priority steps only disable effective values of lower-priority attributes without modifying requested values; all conflicts are recorded as warnings.
*   The same rule set is used before and after creation to avoid inconsistent results between two resolutions.
* @param [in] renderParam Default configuration for the render backend (global configuration)
* @param [in] param Platform capabilities and current window state
* @param [out] pWarnings Warning messages for configuration conflicts; may be nullptr
*/
ResolvedWindowAttributes DUI_API ResolveWindowAttributes(const WindowAttributeValues& values,
                                                            const RenderBackendResolveParam& renderParam,
                                                            const ShadowResolveParam& param,
                                                            std::vector<std::string>* pWarnings = nullptr);

/** Input parameters for resolving the initial window size
*/
struct DUI_API WindowInitSizeResolveParam
{
    /** Effective minimum window size (not DPI-scaled)
    */
    UiSize m_szMinSize;

    /** Effective maximum window size (not DPI-scaled)
    */
    UiSize m_szMaxSize;

    /** Whether min/max have been DPI-scaled
    *   false: min/max come directly from XML and need DPI scaling;
    *   true: min/max come from the window's current settings and are already scaled values (used when applying attributes).
    */
    bool m_bMinMaxScaled = false;

    /** Effective shadow nine-slice attribute (not DPI-scaled)
    */
    UiPadding m_rcShadowCorner;

    /** Whether shadow effects are supported
    */
    bool m_bShadowAttached = true;

    /** Whether the size configured for the window includes the shadow
    */
    bool m_bSizeContainShadow = false;

    /** Whether the window is maximized
    */
    bool m_bWindowMaximized = false;

    /** Associated window used to validate the upper limit of the window size; may be nullptr (in which case the primary display is used)
    */
    const Window* m_pWindow = nullptr;
};

/** Resolve the initial window size (pure function)
*   Rules (consistent with the calculation during window creation):
*   1. When min/max have not been scaled yet, scale them by DPI first, then clamp size against them;
*   2. Scale size if it has not been DPI-scaled;
*   3. When size does not include the shadow, expand on all sides according to the shadow nine-slice (percentage width/height are not expanded);
*   4. Finally validate the window size to avoid exceeding the work area of the containing screen.
* @param [out] pWarnings Warning messages for configuration conflicts; may be nullptr
* @return Returns the final window size; when the XML has no size attribute, returns an empty size
*/
UiSize DUI_API ResolveWindowInitSize(const WindowAttributeValues& values,
                                        const WindowInitSizeResolveParam& param,
                                        const DpiManager& dpi,
                                        std::vector<std::string>* pWarnings = nullptr);

} // namespace ui

#endif // UI_CORE_WINDOW_ATTRIBUTES_H_
