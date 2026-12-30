#ifndef UI_CORE_SHADOW_H_
#define UI_CORE_SHADOW_H_

#include "dui/Core/UiSize.h"
#include "dui/Core/UiRect.h"
#include "dui/Core/Box.h"
#include "dui/Core/ControlPtrT.h"

namespace ui 
{

class Box;
class Control;
class Window;
class DpiManager;

/** Shadow type
*/
enum class ShadowType
{
    kShadowDefault       = 0,    //Default shadow (used by default when not specified)
    kShadowBig           = 1,    //Large shadow, square corners (suitable for regular windows)
    kShadowBigRound      = 2,    //Large shadow, rounded corners (suitable for regular windows)
    kShadowSmall         = 3,    //Small shadow, square corners (suitable for regular windows)
    kShadowSmallRound    = 4,    //Small shadow, rounded corners (suitable for regular windows)
    kShadowMenu          = 5,    //Small shadow, square corners (suitable for popup windows such as menus)
    kShadowMenuRound     = 6,    //Small shadow, rounded corners (suitable for popup windows such as menus)
    kShadowNone          = 7,    //No shadow, with border, square corners
    kShadowNoneRound     = 8,    //No shadow, with border, rounded corners
    kShadowCustom        = 9,    //User-defined shadow (setting it clears the default shadow properties; subsequently call SetShadowImage, SetShadowCorner, SetShadowBorderRound to set shadow properties)

    kShadowSystemDefault    = 10,   //Use the operating system's default shadow
    kShadowSystemDoNotRound = 11,   //Use the operating system shadow, square corners
    kShadowSystemRound      = 12,   //Use the operating system shadow, rounded corners
    kShadowSystemSmallRound = 13,   //Use the operating system shadow, small rounded corners

    // DUI fork compatibility aliases (old nested-enum names)
    kShadowFirst = 0,
    kShadowDrawBig = kShadowBig,
    kShadowDrawBigRound = kShadowBigRound,
    kShadowDrawSmall = kShadowSmall,
    kShadowDrawSmallRound = kShadowSmallRound,
    kShadowDrawMenu = kShadowMenu,
    kShadowDrawMenuRound = kShadowMenuRound,
    kShadowDrawNone = kShadowNone,
    kShadowDrawNoneRound = kShadowNoneRound,
    kShadowDrawCustom = kShadowCustom,
    kShadowDrawDefault = kShadowDefault,
    kShadowCount = kShadowSystemSmallRound + 1,
};

/** Window shadow properties
*/
class DUI_API Shadow
{
public:
    using ShadowType = ui::ShadowType;
    Shadow(Window* pWindow);
    bool IsUseDefaultShadowAttached() const { return m_bUseDefaultShadowAttached; }
    void SetUseDefaultShadowAttached(bool bDefault) { m_bUseDefaultShadowAttached = bDefault; }

public:
    /** Get the identifier string corresponding to the shadow type (matches the suffix of option names in pages)
    */
    static std::string GetShadowTypeName(ShadowType nShadowType);

    /** Get the corresponding shadow type from a string
    */
    static bool GetShadowType(const std::string& typeString, ShadowType& nShadowType);

    /** Get the default shadow type
    * @param [in] pWindow Associated window, used to determine whether system shadows are supported; may be nullptr
    * @return Returns the default shadow type (returns a shadow type other than ShadowType::kShadowDefault)
    */
    static ShadowType GetDefaultShadowType(const Window* pWindow);

    /** Get the default shadow type (independent of the window object; usable for derivation during parsing)
    *   Rule: use the system shadow when supported; otherwise use the self-drawn default shadow (rounded corners).
    * @param [in] bSystemShadowSupported Whether the window supports system shadows
    * @return Returns the default shadow type (returns a shadow type other than ShadowType::kShadowDefault)
    */
    static ShadowType GetDefaultShadowType(bool bSystemShadowSupported);

    /** Get the supported shadow type according to window properties
    */
    static ShadowType GetSupportedShadowType(const Window* pWindow, ShadowType nShadowType);

    /** Get the supported shadow type according to "whether system shadows are supported" (independent of the window object; usable for derivation during parsing)
    * @param [in] nShadowType Shadow type (cannot be ShadowType::kShadowDefault)
    * @param [in] bSystemShadowSupported Whether the window supports system shadows
    */
    static ShadowType GetSupportedShadowType(ShadowType nShadowType, bool bSystemShadowSupported);

    /** Whether this is a system shadow type
    */
    static bool IsSystemShadowType(ShadowType nShadowType);

    /** Whether this shadow type requires layered window properties (a window supporting transparency)
    */
    static bool IsShadowTypeNeedLayeredWindow(ShadowType nShadowType);

    /** Whether this shadow type requires setting the window RGN (to prevent the window's rounded corners from affecting the shadow effect)
    */
    static bool IsShadowTypeNeedWindowRGN(ShadowType nShadowType);

    /** Get the parameters corresponding to the default shadow type
    * @param [in] pWindow Associated window
    * @param [in,out] nShadowType Shadow type
    * @param [out] szBorderRound Returns the corner radius, without DPI scaling
    * @param [out] rcShadowCorner Returns the nine-slice properties of the shadow asset, without DPI scaling
    * @param [out] shadowImage Returns the shadow image properties, including the nine-slice properties of the shadow image
    * @param [in] pShadowObj Associated shadow object
    */
    static bool GetShadowParam(const Window* pWindow,
                               ShadowType& nShadowType,
                               UiSize& szBorderRound,
                               UiPadding& rcShadowCorner,
                               std::string& shadowImage,
                               Shadow* pShadowObj = nullptr);

public:
    /** Constructor
     @param [in] pWindow Associated window
     @param [in] bShadowAttached Set true to support the shadow effect, false to not support the shadow effect
    */
    Shadow(Window* pWindow, bool bShadowAttached);

    /** Set whether to support the shadow effect
     * @param[in] bShadowAttached Set true to support the shadow effect, false to not support the shadow effect
     */
    void SetShadowAttached(bool bShadowAttached);

    /** Determine whether the shadow effect is currently supported
     */
    bool IsShadowAttached() const;

    /** Initialize the shadow state: ensure OnShadowAttached runs at least once
     *  Must be called once before the window is first shown; otherwise shadow-related flows will behave abnormally
     * @return Whether shadow initialization was performed (when returning true, the caller needs to handle window RGN and other properties)
     */
    bool InitializeShadow();

    /** Set the shadow type
    */
    void SetShadowType(ShadowType nShadowType);

    /** Get the shadow type
    */
    ShadowType GetShadowType() const;

    /** Whether the system-level window shadow is currently in use
    */
    bool IsSystemShadowEnabled() const;
    bool IsSystemShadowEnabled(ShadowType nShadowType) const;

    /** Set the nine-slice description of the shadow asset
    * @param [in] rcShadowCorner Nine-slice properties of the shadow image, values without DPI scaling
    */
    void SetShadowCorner(const UiPadding& rcShadowCorner);

    /** Get the configured shadow nine-slice properties
     *@return Returns the nine-slice properties set via SetShadowCorner, values without DPI scaling
     */
    UiPadding GetShadowCorner() const;

    /** Get the current shadow nine-slice properties (already DPI-scaled)
     *@return If the shadow is not attached or the window is maximized, returns UiPadding(0, 0, 0, 0); otherwise returns the configured nine-slice properties (already DPI-scaled)
     */
    UiPadding GetCurrentShadowCorner() const;

    /** Set the shadow corner radius
    * @param [in] szBorderRound Shadow corner radius, value without DPI scaling
    */
    void SetShadowBorderRound(UiSize szBorderRound);

    /** Get the shadow corner radius
    * @return Returns the shadow corner radius, value without DPI scaling
    */
    UiSize GetShadowBorderRound() const;

    /** Set shadow image properties
     */
    void SetShadowImage(const std::string& shadowImage);

    /** Get shadow image properties
     */
    const std::string& GetShadowImage() const;

    /** Set the shadow border size (without DPI scaling)
    */
    void SetShadowBorderSize(int32_t nShadowBorderSize);

    /** Get the shadow border size (without DPI scaling)
    */
    int32_t GetShadowBorderSize() const;

    /** Set the shadow border color
    */
    void SetShadowBorderColor(const std::string& shadowBorderColor);

    /** Get the shadow border color
    */
    const std::string& GetShadowBorderColor() const;

public:
    /** Attach the shadow to the window's top-level container, taking exclusive ownership.
     * @param[in] pXmlRoot The window's top-level container, i.e. the top-level container in the XML configuration
     * @return Owner of the shadow container when a shadow is attached, otherwise the supplied root;
     *         null when the supplied root was null or the shadow container could not adopt it
     */
    std::unique_ptr<Box> AttachShadowOwned(std::unique_ptr<Box> pXmlRoot);

    /** Legacy ownership-transfer adapter for AttachShadowOwned.
     * @param[in] pXmlRoot The window's top-level container; ownership is transferred
     */
    Box* AttachShadow(Box* pXmlRoot);

    /** Get the container pointer after the shadow is attached
     */
    Box* GetShadowBox() const;

    /** Determine whether a shadow Box is attached
     */
    bool HasShadowBox() const;

    /** Get the top-level container from the XML configuration (the Box passed to AttachShadow)
     */
    Box* GetAttachedXmlRoot() const;

    /** Detach the top-level container from the shadow.
     * The shadow container itself remains alive and is released by its external owner.
     * @return Owner of the detached top-level container, or null on failure
     */
    std::unique_ptr<Box> DetachShadowOwned();

    /** Legacy ownership-transfer adapter for DetachShadowOwned.
     * Destroys the shadow container and returns the detached top-level container with
     * ownership transferred to the caller.
     */
    Box* DettachShadow();

    /** Set whether the window is maximized or restored
     * @param[in] bWindowMaximized Set true for maximized, false for restored initial state
     */
    void MaximizedOrRestored(bool bWindowMaximized);

    /** Clear the image cache
     */
    void ClearImageCache();

    /** Update the control size and layout when DPI changes
    * @param [in] dpi DPI manager
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching the value of Dpi().GetScale()
    */
    void ChangeDpiScale(const DpiManager& dpi, uint32_t nOldDpiScale, uint32_t nNewDpiScale);

    /** Set window snap-to-edge properties
    */
    void SetWindowPosSnap(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap);

    /** Set whether the shadow supports window snap-to-edge operations
    */
    void SetEnableShadowSnap(bool bEnable);

    /** Get whether the shadow supports window snap-to-edge operations
    */
    bool IsEnableShadowSnap() const;

    /** Check whether the click landed on the shadow; if so, handle the related logic (mouse click-through, etc.)
    * @param [in] eventType Event type
    * @param [in] pt Mouse position
    */
    void CheckMouseClickOnShadow(EventType eventType, const UiPoint& pt);

    /** Set whether to support click-through functionality for the shadow
    */
    void SetEnableClickThroughWindow(bool bEnable);

    /** Get whether click-through functionality for the shadow is supported
    */
    bool IsEnableClickThroughWindow() const;

    /** Update the mouse input region of the shadow area
    *   Only effective on Wayland: excludes the shadow area from the window's input region so the window manager delivers clicks to the window below;
    *   No-op on other platforms
    */
    void UpdateShadowInputRegion();

private:
    /** Attach the shadow to the window
     * @param [in] pShadowBox New root container interface, the shadow container
     * @param [in] pXmlRoot Original root container interface, the XML root container
     * @param [in] bShadowAttached true means the window has a shadow attached and the shadow needs to be shown; false means the window has no shadow attached and does not need to show a shadow
     * @param [in] bWindowMaximized true means the window is maximized, false means the window is not maximized
     */
    void DoAttachShadow(Box* pShadowBox, Box* pXmlRoot, bool bShadowAttached, bool bWindowMaximized) const;

    /** Shadow attached event
    * @param [in] Input shadow type
    */
    void OnShadowAttached(ShadowType nShadowType);

    /** Update shadow properties
     */
    void UpdateShadow();

    /** Update the window's snap-to-edge properties
     */
    void UpdateWindowPosSnap();

private:
    //Whether the shadow effect is supported
    bool m_bShadowAttached;

    //Whether the window is currently maximized
    bool m_bWindowMaximized;

    /** Set whether to support click-through functionality for the shadow
     */
    bool m_bEnableClickThroughWindow;

    /** Whether the shadow supports window snap-to-edge operations
     */
    bool m_bEnableShadowSnap;

    /** Window snap-to-edge properties (left, top, right, bottom)
     */
    bool m_bLeftSnap;
    bool m_bTopSnap;
    bool m_bRightSnap;
    bool m_bBottomSnap;

    //Shadow image properties
    std::string m_shadowImage;

    //Shadow nine-slice properties (without DPI scaling)
    UiPadding m_rcShadowCorner;

    //Shadow corner radius (without DPI scaling)
    UiSize m_szBorderRound;

    /** Shadow border size (without DPI scaling)
     */
    int32_t m_nShadowBorderSize;

    /** Shadow border color
     */
    std::string m_shadowBorderColor;

    //Shadow container interface
    BoxPtr m_pShadowBox;

    //Shadow container interface
    BoxPtr m_pXmlRootBox;

    //Associated window
    Window* m_pWindow;

    //Shadow type
    ShadowType m_nShadowType;

    //Whether the shadow state has been initialized (whether OnShadowAttached has run)
    bool m_bShadowInited;
    bool m_bUseDefaultShadowAttached = true;

};

}

#endif // UI_CORE_SHADOW_H_
