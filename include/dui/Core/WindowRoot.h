#ifndef UI_CORE_WINDOW_ROOT_H_
#define UI_CORE_WINDOW_ROOT_H_

#include "dui/Core/ControlPtrT.h"
#include "dui/Core/Shadow.h"
#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"

namespace ui
{

class Box;
class Control;
class Window;
class FullscreenBox;
class ControlFinder;
class DpiManager;

/** Window root node manager class
*
*  Core component responsible for managing the window's root container, window shadow, and control fullscreen state
*
*  This class encapsulates all member variables and business logic related to the root node, shadow,
*  and control fullscreen in the Window class, reducing Window class complexity and improving maintainability
*
*  Main features include:
*  - Management of the window root container (AttachBox, GetRoot, GetXmlRoot, etc.)
*  - Management of the window shadow (creation, destruction, property settings, etc.)
*  - Management of the control fullscreen feature (entering and exiting fullscreen state)
*  - Margin adjustment when the window is maximized/restored
*
*  Usage:
*  The Window class holds a smart pointer to WindowRoot and manages the above features indirectly through it
*/
class DUI_API WindowRoot
{
public:
    /** Constructor
    * @param [in] pWindow Associated window pointer, must not be null
    */
    explicit WindowRoot(Window* pWindow);

    /** Copy constructor is disabled
    */
    WindowRoot(const WindowRoot& r) = delete;

    /** Assignment operator is disabled
    */
    WindowRoot& operator=(const WindowRoot& r) = delete;

    /** Destructor
    *  Cleans up the root container and shadow resources
    */
    ~WindowRoot();

public:
    /** Gets the window's root container
    * @return Pointer to the window root container; may be the shadow container (after AttachShadow is called),
    *         or the original Box container configured in XML
    */
    Box* GetRoot() const;

    /** Gets the original root container configured in XML
    * @return The Box container configured in the XML file, excluding the shadow container
    */
    Box* GetXmlRoot() const;

    /** Binds the window's root container, taking exclusive ownership.
    * @param [in] pRoot Root container owner to bind; may be null
    * @return true on success, false otherwise
    * @note Clears the old root container first, then sets the new root container and updates the control finder
    */
    bool AttachBoxOwned(std::unique_ptr<Box> pRoot);

    /** Legacy ownership-transfer adapter for AttachBoxOwned.
    * @param [in] pRoot Root container pointer; ownership is transferred to the window
    * @return true on success, false otherwise
    */
    bool AttachBox(Box* pRoot);

public:
    /** Gets the window shadow object pointer
    * @return Pointer to the shadow object
    * @note In control fullscreen state, returns nullptr if the root container is a FullscreenBox
    */
    Shadow* GetShadow() const;

    /** Creates the window shadow object
    * @param [in] bLayeredWindow Whether it is a layered window
    *         true - layered window (such as a transparent window)
    *         false - normal window
    * @note If the shadow already exists, it is not created again
    */
    void CreateShadow(bool bLayeredWindow);

public:
    /** Determines whether control fullscreen state is currently active
    * @return true if in control fullscreen state, false otherwise
    */
    bool IsControlFullscreen() const;

public:
    /** Sets the control to display in fullscreen
    * @param [in] pFullscreenControl Pointer to the control to display in fullscreen
    * @param [in] exitButtonClass Class name of the exit-fullscreen button; if empty, no exit button is shown
    * @return true on success, false on failure
    * @note After entering fullscreen, ExitControlFullscreen() can be used to exit
    */
    bool SetFullscreenControl(Control* pFullscreenControl, const std::string& exitButtonClass);

    /** Gets the control currently displayed in fullscreen
    * @return Pointer to the control currently displayed in fullscreen, or nullptr if none
    */
    Control* GetFullscreenControl() const;

    /** Exits the control's fullscreen display state
    *  Restores the window state from before the control entered fullscreen
    */
    void ExitControlFullscreen();

public:
    /** Handles the window maximized event, called when the window switches from normal or minimized to maximized
    */
    void ProcessWindowMaximized();

    /** Handles the window restored event, called when the window switches from maximized to normal
    */
    void ProcessWindowRestored();

    /** Handles the window resized event
    */
    void ProcessWindowResized();

    /** Handles the window enter fullscreen event, called when the window enters fullscreen mode
    */
    void ProcessWindowEnterFullscreen();

    /** Handles the window exit fullscreen event, called when the window exits fullscreen mode
    */
    void ProcessWindowExitFullscreen();

    /** Handles mouse move events for the fullscreen button
    * @param [in] pt Current mouse position in client coordinates
    * @note Used to implement dynamic show/hide of the fullscreen button
    */
    void ProcessFullscreenButtonMouseMove(const UiPoint& pt);

public:
    /** Attaches the shadow to the window's root container, taking exclusive ownership.
    * @param [in] pXmlRoot Original root container configured in XML
    * @return Owner of the shadow Box if attached, otherwise the original root container
    */
    std::unique_ptr<Box> AttachShadowOwned(std::unique_ptr<Box> pXmlRoot);

    /** Legacy ownership-transfer adapter for AttachShadowOwned.
    * @param [in] pXmlRoot Original root container configured in XML; ownership is transferred
    * @return The shadow Box if attached, otherwise the original root container
    */
    Box* AttachShadow(Box* pXmlRoot);

    /** Sets whether the shadow effect is attached
    * @param [in] bShadowAttached true to enable shadow, false to disable shadow
    * @note Setting it automatically calls ProcessWindowShadowTypeChanged to handle binding logic
    */
    void SetShadowAttached(bool bShadowAttached);

    /** Gets whether the shadow effect is attached
    * @return true if shadow is attached, false otherwise
    */
    bool IsShadowAttached() const;

    /** Sets the shadow type
    * @param [in] nShadowType Shadow type
    * @see The ShadowType enum defines all available shadow types
    */
    void SetShadowType(ShadowType nShadowType);

    /** Gets the current shadow type
    * @return The currently set shadow type
    */
    ShadowType GetShadowType() const;

    /** Gets the shadow image property
    * @return Path string of the shadow image
    */
    std::string GetShadowImage() const;

    /** Sets the shadow image
    * @param [in] shadowImage Path of the shadow image
    */
    void SetShadowImage(const std::string& shadowImage);

    /** Sets the shadow border size (not DPI-scaled)
    * @param [in] nShadowBorderSize Shadow border size in pixels
    */
    void SetShadowBorderSize(int32_t nShadowBorderSize);

    /** Gets the shadow border size (not DPI-scaled)
    * @return Shadow border size in pixels
    */
    int32_t GetShadowBorderSize() const;

    /** Sets the shadow border color
    * @param [in] shadowBorderColor Shadow border color as an ARGB-format string
    */
    void SetShadowBorderColor(const std::string& shadowBorderColor);

    /** Gets the shadow border color
    * @return Shadow border color string
    */
    std::string GetShadowBorderColor() const;

    /** Gets the current shadow nine-slice corner properties (DPI-scaled)
    * @return Empty UiPadding(0,0,0,0) if the shadow is not attached or the window is maximized,
    *         otherwise the scaled nine-slice properties
    */
    UiPadding GetCurrentShadowCorner() const;

    /** Gets the configured shadow nine-slice properties (not DPI-scaled)
    * @return The nine-slice properties set via SetShadowCorner
    */
    UiPadding GetShadowCorner() const;

    /** Sets the shadow nine-slice description
    * @param [in] rcShadowCorner Nine-slice properties of the shadow image, not DPI-scaled
    */
    void SetShadowCorner(const UiPadding& rcShadowCorner);

    /** Sets the shadow corner radius (not DPI-scaled)
    * @param [in] szBorderRound Shadow corner radius
    */
    void SetShadowBorderRound(UiSize szBorderRound);

    /** Gets the shadow corner radius (not DPI-scaled)
    * @return Shadow corner radius
    */
    UiSize GetShadowBorderRound() const;

    /** Sets whether the shadow supports window snapping to screen edges
    * @param [in] bEnable true to enable snapping, false to disable snapping
    * @note Snapping allows the window to attach to screen edges
    */
    void SetEnableShadowSnap(bool bEnable);

    /** Gets whether the shadow supports window snapping to screen edges
    * @return true if snapping is enabled, false otherwise
    */
    bool IsEnableShadowSnap() const;

public:
    /** Sets the window snap properties
    * @param [in] bLeftSnap Snap to the left edge
    * @param [in] bRightSnap Snap to the right edge
    * @param [in] bTopSnap Snap to the top edge
    * @param [in] bBottomSnap Snap to the bottom edge
    */
    void SetWindowPosSnap(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap);

    /** Clears image caches
    *  Clears image caches of the root container and its child controls to free memory
    * @note If a shadow Box exists, its image cache is cleared as well
    */
    void ClearImageCache();

    /** Updates related properties when the DPI scale factor changes
    * @param [in] dpi DPI manager reference
    * @param [in] nOldScaleFactor Old DPI scale percentage
    * @param [in] nNewScaleFactor New DPI scale percentage
    */
    void ChangeDpiScale(const DpiManager& dpi, uint32_t nOldScaleFactor, uint32_t nNewScaleFactor);

public:
    /** Sets the control finder pointer
    * @param [in] pControlFinder Control finder pointer
    * @note Used to automatically update the control finder's root node during AttachBox
    */
    void SetControlFinder(ControlFinder* pControlFinder);

    /** Releases all resources
    */
    void Clear();

private:
    /** Handles the window shadow type changed event, called when the window shadow type changes
    */
    void ProcessWindowShadowTypeChanged();

    /** Enters control fullscreen mode (internal function)
    * @param [in] pFullscreenControl Control to display in fullscreen
    * @param [in] exitButtonClass Class name of the exit-fullscreen button
    * @return true on success, false on failure
    * @note Creates the FullscreenBox and performs the fullscreen setup
    */
    bool EnterControlFullscreen(Control* pFullscreenControl, const std::string& exitButtonClass);

    /** Gets the window margin when maximized (internal function)
    * @note Calculates and sets the margin based on the current window size and screen work area
    */
    UiMargin GetWindowMaximizedMargin() const;

    /** Clears the root container
    *  Deletes and resets the current root container pointer
    */
    void ClearRoot();

    /** Clears the shadow object
    *  Resets and destroys the shadow object
    */
    void ClearShadow();

    /** Updates the margin for system shadow borders, window borders, fullscreen, and maximized states to avoid content being obscured
    */
    void UpdateXmlRootMargin();

private:
    /** Associated window pointer
    */
    Window* m_pWindow;

    /** Active root container owner
    *  May be the original Box configured in XML, wrapped by a shadow Box, or a FullscreenBox
    */
    std::unique_ptr<Box> m_pRoot;

    /** Original root container owner while a control is displayed fullscreen
    */
    std::unique_ptr<Box> m_pSuspendedRoot;

    /** Window shadow object
    *  Manages the window's shadow effect
    */
    std::unique_ptr<Shadow> m_shadow;

    /** Whether control fullscreen state is currently active
    *  true - in control fullscreen state, false - normal state
    */
    bool m_bControlFullscreen;

    /** Original Margin value of the root container
    */
    UiMargin m_rcXmlRootMargin;

    /** Control finder pointer
    *  Used to quickly find controls
    */
    ControlFinder* m_pControlFinder;
};

} // namespace ui

#endif // UI_CORE_WINDOW_ROOT_H_
