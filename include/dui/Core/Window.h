#ifndef UI_CORE_WINDOW_H_
#define UI_CORE_WINDOW_H_

#include "dui/Core/WindowBase.h"
#include "dui/Core/WindowAttributes.h"
#include "dui/Core/Shadow.h"
#include "dui/Core/ControlFinder.h"
#include "dui/Core/ColorManager.h"
#include "dui/Core/ThemeManager.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/FilePath.h"

namespace ui
{

class Box;
class Control;
class ToolTip;
class WindowBuilder;
class WindowRoot;

/** Window class
*  // Basic initialization sequence for external callers:
*  1. Call Window::CreateWnd to create the window;
*  // The following may be implemented in the PreInitWindow function:
*  2. Window::SetResourcePath;
*  3. WindowBuilder::Create to obtain Box* pRoot;
*  4. Window::AttachShadow(pRoot) to obtain a shadow-attached Box* pRoot that supports window shadow effects;
*  5. Window::AttachBox(pRoot);
*/
class DUI_API Window : public WindowBase
{
public:
    Window();
    Window(const Window& r) = delete;
    Window& operator=(const Window& r) = delete;
    virtual ~Window() override;

public:
    /** Sets the window resource path (relative to the resource root directory)
    * @param [in] strPath Path to set
    */
    void SetResourcePath(const FilePath& strPath);

    /** Gets the window resource path
    */
    const FilePath& GetResourcePath() const;

    /** Sets the path where the XML file associated with the window is located (relative to GetResourcePath())
    * @param [in] xmlPath Path to set
    */
    void SetXmlPath(const FilePath& xmlPath);

    /** Gets the path where the XML file associated with the window is located
    * @return Returns the subdirectory containing the XML file; the actual XML file path is: GetResourcePath() + GetXmlPath()
    */
    const FilePath& GetXmlPath() const;

    /** Binds the top-level container of the window, taking exclusive ownership.
    * @param [in] pRoot Container owner, usually the outermost container configured in XML
    */
    bool AttachBoxOwned(std::unique_ptr<Box> pRoot);

    /** Binds the top-level container of the window
    * @param [in] pRoot Container pointer, usually the outermost container configured in XML; ownership is transferred to the window
    * @note Legacy ownership-transfer adapter for AttachBoxOwned
    */
    bool AttachBox(Box* pRoot);

    /** Gets the top-level container of the window
    @return Returns the window's top-level container, which may be the shadow Box container (when AttachBox is called) or the Box container configured in XML
    */
    Box* GetRoot() const;

    /** Gets the top-level container configured in XML
    @return Returns the Box container configured in XML
    */
    Box* GetXmlRoot() const;

    /** Gets the parent window
    */
    Window* GetParentWindow() const;

    /** Requests quitting the message loop when the window is closed
    * @param [in] bPostQuitMsg If true, requests quitting the message loop when the window is closed
    */
    void PostQuitMsgWhenClosed(bool bPostQuitMsg);

    /** Sets the render backend type and parameters for the window's rendering engine
    * @param [in] backendType Render backend type of the rendering engine
    *        Note: kNativeGL_BackendType is supported only on Windows;
    *              Other platforms automatically fall back to CPU rendering; Windows ARM64 also does not support GL
    * @param [in] nMsaaSampleCount MSAA sample count (effective only for OpenGL; 0 means use the default; minimum 1, invalid values are treated as 1)
    * @param [in] bDisableVsync Whether to disable vertical sync (effective only for OpenGL; true disables, false enables)
    * @return Returns true on success, otherwise false
    */
    bool SetRenderBackendType(RenderBackendType backendType, int32_t nMsaaSampleCount = 0, bool bDisableVsync = kDefaultDisableVsync);

    /** Sets the render backend type for the window's rendering engine
     * @return Returns true on success, otherwise false
     */

    /** Gets the render backend type of the rendering engine
    */
    RenderBackendType GetRenderBackendType() const;

    /** Gets the MSAA sample count of the rendering engine
    */
    int32_t GetRenderMsaaSampleCount() const;

    /** Gets the vertical sync setting of the rendering engine (true means vertical sync is disabled)
    */
    bool IsRenderDisableVsync() const;

    /** Saves the requested window attribute values (called by WindowBuilder after parsing XML)
    *   On dynamic switches (GL↔CPU, system caption bar toggle, etc.), re-resolves from the requested values and restores attributes disabled by conflicts.
    */
    void SetRequestedWindowAttributes(const WindowAttributeValues& values);

    /** Gets the requested window attribute values (valid only after SetRequestedWindowAttributes has been called)
    */
    const WindowAttributeValues& GetRequestedWindowAttributes() const;

    /** Sets the window icon (supports *.ico; other formats are also supported, but ICO is recommended)
    *  @param [in] iconFilePath Icon file path (relative to the resource root directory)
    */
    bool SetWindowIcon(const std::string& iconFilePath);

public:
    /** @name Window shadow related interfaces
    * @{
    */
    /** Attaches window shadow, taking exclusive ownership of the XML root
    * @param pXmlRoot Top-level container configured in the XML file
    * @return Owner of the shadow container if IsShadowAttached() is true; otherwise owner of pXmlRoot
    */
    virtual std::unique_ptr<Box> AttachShadowOwned(std::unique_ptr<Box> pXmlRoot);

    /** Attaches window shadow
    * @param pXmlRoot Top-level container configured in the XML file; ownership is transferred
    * @return If IsShadowAttached() is true, returns the shadow container pointer; if IsShadowAttached() is false, returns pXmlRoot
    * @note Legacy ownership-transfer adapter for AttachShadowOwned
    */
    virtual Box* AttachShadow(Box* pXmlRoot);

    /** Sets whether the window has a shadow effect
    * @param [in] bShadowAttached Attach when true, do not attach when false
    */
    void SetShadowAttached(bool bShadowAttached);

    /** Gets whether a shadow effect is attached
    */
    bool IsShadowAttached() const;

    /** Sets the shadow type
    */
    void SetShadowType(ShadowType nShadowType);

    /** Gets the shadow type
    */
    ShadowType GetShadowType() const;

    /** Gets the shadow image
    */
    std::string GetShadowImage() const;

    /** Sets the window shadow image
    * @param [in] shadowImage Image path
    */
    void SetShadowImage(const std::string& shadowImage);

    /** Sets the shadow border size (unscaled by DPI)
    */
    void SetShadowBorderSize(int32_t nShadowBorderSize);

    /** Gets the shadow border size (unscaled by DPI)
    */
    int32_t GetShadowBorderSize() const;

    /** Sets the shadow border color
    */
    void SetShadowBorderColor(const std::string& shadowBorderColor);

    /** Gets the shadow border color
    */
    std::string GetShadowBorderColor() const;

    /** Gets the current shadow nine-patch properties (DPI-scaled)
     *@return If the shadow is not attached or the window is maximized, returns UiPadding(0, 0, 0, 0); otherwise returns the configured nine-patch properties (DPI-scaled)
     */
    UiPadding GetCurrentShadowCorner() const;

    /** Gets the configured shadow nine-patch properties
     *@return Returns the nine-patch properties set via SetShadowCorner, unscaled by DPI
     */
    UiPadding GetShadowCorner() const;

    /** Sets the nine-patch description of the shadow asset
    * @param [in] rcShadowCorner Nine-patch properties of the shadow image, unscaled by DPI
    */
    void SetShadowCorner(const UiPadding& rcShadowCorner);

    /** Gets the shadow corner radius
    * @return Returns the shadow corner radius, unscaled by DPI
    */
    UiSize GetShadowBorderRound() const;

    /** Sets the shadow corner radius
    * @param [in] szBorderRound Shadow corner radius, unscaled by DPI
    */
    void SetShadowBorderRound(UiSize szBorderRound);

    /** Sets whether the shadow supports window edge snapping
    */
    void SetEnableShadowSnap(bool bEnable);

    /** Gets whether the shadow supports window edge snapping
    */
    bool IsEnableShadowSnap() const;

    /** @}*/

public:
    /** Gets the control that currently has focus
    */
    Control* GetFocusControl() const;

    /** Gets the control for the current mouse event
    */
    Control* GetEventClick() const;

    /** Sets focus to the specified control (makes the window the focused window and the control the focused control)
    * @param [in] pControl Control pointer
    */
    void SetFocusControl(Control* pControl);

    /** Removes focus from the control (does not affect window focus)
    */
    void KillFocusControl();

    /** Whether to also set window focus when setting control focus (i.e. when calling SetFocusControl)
    */
    void SetCheckSetWindowFocus(bool bCheckSetWindowFocus);

    /** Whether window focus is also set when control focus is set (i.e. when calling SetFocusControl)
    */
    bool IsCheckSetWindowFocus() const;

    /** Gets which control the mouse is currently over
    */
    Control* GetHoverControl() const;

    /** Moves control focus to the next (or previous) control
    * @param [in] bForward true for the next control, otherwise false; default is true
    */
    bool SetNextTabControl(bool bForward = true);

public:
    /** @name Window drawing related interfaces
    * @{
    */
    /** Sets whether controls have been laid out
    * @param [in] bArrange true if already arranged, otherwise false
    */
    void SetArrange(bool bArrange);

    /** Clears the image cache
    */
    void ClearImageCache();

    /** Marks the window area as invalid
    */
    void InvalidateAll();

    /** Whether the most recent input came from the keyboard (used to decide whether to show keyboard focus cues such as the focus rectangle)
    *  Native Windows behavior: show focus cues after keyboard input and hide them after mouse clicks
    * @return true if the most recent input was keyboard input; false if it was mouse input or there has been no input yet
    */
    bool IsKeyboardCueVisible() const { return m_bKeyboardCueVisible; }

    /** Whether control focus is currently being changed via the TAB key (used by controls such as edit boxes to distinguish the focus source)
    * @return true if focus is being changed via TAB; false for other methods (mouse click, code assignment, etc.)
    */
    bool IsTabFocusChange() const { return m_bTabFocusChange; }

    /** @} */

public:
    /**@name Control lookup related interfaces
    * @{
    */
    /** Finds the control at the specified coordinates using default flags: UIFIND_VISIBLE | UIFIND_HITTEST | UIFIND_TOP_FIRST
    * @param [in] pt Specified coordinates
    */
    Control* FindControl(const UiPoint& pt) const;

    /** Finds the control that supports ToolTip at the specified coordinates
    */
    Control* FindToolTipControl(const UiPoint& pt) const;

    /** Finds the control that can respond to WM_CONTEXTMENU at the specified coordinates
    * @param [in] pt Specified coordinates
    */
    Control* FindContextMenuControl(const UiPoint* pt) const;

    /** Finds a Box container that supports drag-and-drop
    * @param [in] pt Specified coordinates
    * @param [in] nDropInId Drop ID value (each control can set an ID to receive drops)
    */
    Box* FindDroppableBox(const UiPoint& pt, uint8_t nDropInId) const;

    /** Finds a control by control name
    * @param [in] strName Control name (note: case-sensitive)
    */
    Control* FindControl(const std::string& strName) const;

    /** Finds a child control by coordinates
    * @param [in] pParent Control to search within
    * @param [in] pt Coordinates to look up
    */
    Control* FindSubControlByPoint(Control* pParent, const UiPoint& pt) const;

    /** Finds a child control by name
    * @param [in] pParent Control to search within
    * @param [in] strName Name to look up (note: case-sensitive)
    */
    Control* FindSubControlByName(Control* pParent, const std::string& strName) const;

    /** @} */

public:
    /** Gets the window interface corresponding to a point
    * @param [in] pt Screen coordinate point
    * @param [in] bIgnoreChildWindow true to ignore child windows, false to not ignore child windows
    */
    Window* WindowFromPoint(const UiPoint& pt, bool bIgnoreChildWindow = false);

    /** Updates ToolTip information (the ToolTip information has changed)
    */
    void UpdateToolTip();

public:
    /** Sets the initial window size, corresponding to the size attribute in the XML file
    * @param [in] cx Width, already DPI-scaled
    * @param [in] cy Height, already DPI-scaled
    */
    void SetInitSize(int cx, int cy);

    /** Initializes a control; called when adding a control to a container (used to cache control names)
    * @param [in] pControl Control pointer
    */
    bool InitControls(Control* pControl);

    /** Reaps a control
    * @param [in] pControl Control pointer
    */
    void ReapObjects(Control* pControl);

    /** Adds a common style
    * @param [in] strClassName Name of the common style
    * @param [in] strControlAttrList Common style data in XML-escaped format
    */
    void AddClass(const std::string& strClassName, const std::string& strControlAttrList);

    /** Gets the content of the specified common style
    * @param [in] strClassName Common style name
    * @return Returns the common style content for the specified name, in XML-escaped format
    */
    std::string GetClassAttributes(const std::string& strClassName) const;

    /** Removes a common style
    * @param [in] strClassName Name of the common style to remove
    */
    bool RemoveClass(const std::string& strClassName);

    /** Removes all common styles
    */
    void RemoveAllClass();

public:
    /** Adds a color value for use within the window (fixed color; does not support color theme switching)
    * @param [in] strName Color name (e.g. white)
    * @param [in] strValue Color value (e.g. #FFFFFFFF)
    */
    void AddThemeColor(const std::string& strName, const std::string& strValue);

    /** Adds a color value for use within the window (fixed color; does not support color theme switching)
    * @param [in] strName Color name (e.g. white)
    * @param [in] argb Color value in ARGB format
    */
    void AddThemeColor(const std::string& strName, UiColor argb);

    /** Removes the color property with the specified name (fixed color; does not support color theme switching)
    * @param [in] strName Name of the color to remove
    */
    void RemoveThemeColor(const std::string& strName);

    /** Gets the value of a color by name
    * @param [in] strName Name of the color to get
    * @return Returns the color value in ARGB format
    */
    UiColor GetThemeColor(const std::string& strName) const;

public:
    /** Opens a color theme configuration so that the window uses its own color manager (ColorManager) instead of the global color manager (GlobalManager::Instance().Color())
    * @param [in] themePath Path of the theme resources, e.g. "color_light" for the default light theme and "color_dark" for the default dark theme
    */
    /** Compatibility no-op for old DUI alpha-fix-corner option. */
    void SetAlphaFixCorner(const UiRect& rc, bool bNeedDpiScale);

    bool OpenColorTheme(const FilePath& themePath);

    /** Opens a color theme configuration so that the window uses its own color manager (ColorManager) instead of the global color manager (GlobalManager::Instance().Color())
    * @param [in] themeXmlFileData XML file data of the theme resources
    */
    bool OpenColorThemeData(const std::string& themeXmlFileData);

    /** Closes the opened color theme configuration and uses the global color manager (GlobalManager::Instance().Color())
    */
    void CloseColorTheme();

    /** Determines whether the current theme is a dark theme
    */
    bool IsColorThemeDarkMode() const;

    /** Gets the XML configuration data of the window's own color theme
    * @return Returns the theme data set via OpenColorTheme/OpenColorThemeData; returns an empty string if no private color theme is set
    */
    const std::string& GetColorThemeXmlData() const;

    /** Gets the default disabled-state text color
     * @return String representation of the default disabled-state color
     */
    void AddTextColor(const std::string& strName, const std::string& strValue);
    UiColor GetTextColor(const std::string& strName) const;
    void RemoveTextColor(const std::string& strName);

    const std::string& GetDefaultDisabledTextColor();

    /** Gets the default text color
     */
    const std::string& GetDefaultTextColor();

public:
    /** Adds an option group
    * @param [in] strGroupName Group name
    * @param [in] pControl Control pointer
    */
    bool AddOptionGroup(const std::string& strGroupName, Control* pControl);

    /** Gets the list of controls in the specified option group
    * @param [in] strGroupName Name of the specified group
    * @return Returns the list of all controls in the group
    */
    std::vector<Control*>* GetOptionGroup(const std::string& strGroupName);

    /** Removes an option group
    * @param [in] strGroupName Group name
    * @param [in] pControl Control pointer
    */
    void RemoveOptionGroup(const std::string& strGroupName, Control* pControl);

    /** Removes all option groups
    */
    void RemoveAllOptionGroups();

public:
    /** Whether the specified key is pressed in this message
    * @param [in] msg Message currently being processed
    * @param [in] modifierKey Keyboard state to check
    */
    bool IsKeyDown(const EventArgs& msg, ModifierKey modifierKey) const;

    /** Determines whether the rendering engine object has been created
    */
    virtual bool IsRenderCreated() const override;

    /** Gets the rendering engine object
    */
    virtual IRender* GetRender() const override;

    /** Gets the window rendering engine object (includes window-related capabilities such as window refresh, platform DC and window shape)
    */
    IRenderWindow* GetRenderWindow() const;

    /** Creates a snapshot image of the window content (renders the window client area to an off-screen canvas)
    * @return Returns the snapshot bitmap, managed by the caller; returns nullptr if the window has not been created or creation failed
    * @note Must be called on the window's UI thread; the snapshot does not include the system-drawn title bar or system shadow
    */
    std::shared_ptr<IBitmap> Snapshot();

    /** Gets the DPI conversion object associated with this window for use by Render
    */
    std::shared_ptr<IRenderDpi> GetRenderDpi();

    /** Sets whether window attributes have been applied (avoids applying window attributes repeatedly)
    */
    void SetWindowAttributesApplied(bool bApplied);

    /** Gets whether window attributes have been applied
    */
    bool IsWindowAttributesApplied() const;

    /** Initializes the skin configuration file
    * @param [in] skinFolder Window skin directory, as a relative path
    * @param [in] skinFile Window skin XML description file
    */
    void InitSkin(const std::string& skinFolder, const std::string& skinFile);

public:
    /**  Called when creating the window; implemented by subclasses to return the window skin directory
    * @return Subclasses must implement and return the window skin directory as a relative path
    */
    virtual std::string GetSkinFolder();

    /**  Called when creating the window; implemented by subclasses to return the window skin XML description file
    * @return Subclasses must implement and return the window skin XML description file
    *         The returned content may be XML file content (a string starting with the '<' character),
    *         or a file path (a string not starting with '<'); the file must be found under the GetSkinFolder() path
    */
    virtual std::string GetSkinFile();

    /** Called when the control to create is not a standard control name
    * @param [in] strClass Control name
    * @return Returns a custom control pointer; generally creates a custom control based on the strClass parameter
    */
    virtual Control* CreateControl(const std::string& strClass);

public:
    /** Sets a specified window attribute
     * @param[in] strName Attribute name to set (e.g. width)
     * @param[in] strValue Attribute value to set (e.g. 100)
     */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue);

    /** Sets the class global attribute of the control
     * @param[in] strClass Class name to set; this name must exist in global.xml
     */
    void SetClass(const std::string& strClass);

    /** Applies a list of attributes
     * @param[in] strList String representation of the attribute list, e.g. `width="800" height="600"`
     */
    void ApplyAttributeList(const std::string& strList);

    /** Sets whether drag-and-drop operations are allowed (dropping text and dropping files)
    * @param [in] bEnable true allows drag-and-drop, false disallows drag-and-drop
    */
    void SetEnableDragDrop(bool bEnable);

    /** Unregisters a drop interface
    */
    bool IsEnableDragDrop() const;

public:
    /** Sets the control displayed in fullscreen; after entering fullscreen, call ExitFullscreen() to exit fullscreen
    * @param [in] pFullscreenControl Control to display in fullscreen
    * @param [in] exitButtonClass Class name of the exit-fullscreen button; if empty, displaying the "exit fullscreen" button is not supported
    *             The default exit-fullscreen class name is "btn_exit_fullscreen", defined in globlal.xml
    */
    bool SetFullscreenControl(Control* pFullscreenControl,
                              const std::string& exitButtonClass = "btn_exit_fullscreen");

    /** Gets the control displayed in fullscreen
    * @return Returns the fullscreen control interface; returns nullptr if no control is displayed in fullscreen
    */
    Control* GetFullscreenControl() const;

    /** Exits the control's fullscreen state and restores the state before fullscreen
    */
    void ExitControlFullscreen();

    /** Immediately executes pending control layout (does not trigger window painting)
    *   Note: changes such as control visibility only mark "needs re-layout"; actual layout is performed uniformly when the window paints;
    *        UpdateWindow on a layered window does not trigger WM_PAINT (it posts a message internally),
    *        so call this function before showing a popup/pop-up window to ensure the anchor control's final position is determined,
    *        avoiding the popup first appearing at the wrong position and then jumping to the correct position (flicker).
    */
    void UpdateLayoutNow();

    /** Immediately completes window resizing and control layout (does not trigger window painting)
    *   Note: if the root width or height is of auto type, resizes the window from the content first, then executes pending control layout.
    *        Call this function before showing popup windows (ToolTip, etc.): on the Wayland platform, popup windows (xdg_popup)
    *        fix their size when shown; resizing them after display has no effect and causes incomplete content display.
    */
    void UpdateWindowSizeAndLayout();

public:
    /** Language changed
    *   Updates the window title, notifies the control tree to reapply language resources and re-layout, then sends the kWindowLanguageChangedMsg event and repaints
    */
    void NotifyLanguageChanged();

    /** Theme changed
    *   Notifies the window itself and the control tree to reapply the theme and re-layout, sends the kWindowThemeChangedMsg event, and repaints the interface
    */
    void NotifyThemeChanged();

    /** Clears mouse and keyboard operation state
    */
    void ClearInputStatus();

protected:
    /** Initializing window data (internal function; subclasses overriding it must call the base class function, otherwise functionality is affected)
    */
    virtual void PreInitWindow() override;

    /** Initializes window data (called after window creation completes), allowing subclasses to perform initialization work
    */
    virtual void OnInitWindow() override {};

    /** Completes window data initialization
    */
    virtual void PostInitWindow() override;

    /** Completes initialization of the interface layout, including positions and sizes of controls
    */
    virtual void OnInitLayout() override {};

    /** Called when the window is about to close, allowing subclasses to perform cleanup work
    */
    virtual void OnPreCloseWindow() {};

    /** Called after the window has closed, allowing subclasses to perform cleanup work
    */
    virtual void OnCloseWindow() {};

    /** Called when the window is destroyed; this is the last message for the window (the default implementation calls delete to destroy itself; override this function if self-destruction is not desired)
    */
    virtual void OnFinalMessage();

    /** The window shadow type has changed
    */
    virtual void OnWindowShadowTypeChanged() {};

    /** Window render object creation event (newly created or recreated)
    */
    virtual void OnWindowRenderCreated();

    /** Language change event (the current language can be obtained via GlobalManager)
    * @return Returning false means the window's kWindowLanguageChangedMsg event will not be fired; otherwise the event is fired
    */
    virtual bool OnLanguageChanged();

    /** Theme change event (the current theme can be obtained via ThemeManager)
    * @return Returning false means the window's kWindowThemeChangedMsg event will not be fired; otherwise the event is fired
    */
    virtual bool OnThemeChanged();

protected:
    /** Gets the control interface at the specified coordinate point
    * @param [in] pt Client-area coordinate point
    */
    virtual Control* OnFindControl(const UiPoint& pt) const override;

    /** Switches between the system caption bar and custom-drawn caption bar
    */
    virtual void OnUseSystemCaptionBarChanged() override;

    /** Prepares for painting
    * @return Returns true to continue painting, false to stop painting
    */
    virtual bool OnPreparePaint() override;

    /** The window's layered window property has changed
    */
    virtual void OnLayeredWindowChanged() override;

    /** Updates the requested value after the system caption bar is explicitly set at runtime
    */
    virtual void OnRequestedUseSystemCaptionChanged(bool bUseSystemCaption) override;

    /** Updates the requested value after the layered window property is explicitly set at runtime
    */
    virtual void OnRequestedLayeredWindowChanged(bool bIsLayeredWindow) override;

    /** Updates the requested value after window transparency is explicitly set at runtime
    */
    virtual void OnRequestedLayeredWindowAlphaChanged(int32_t nAlpha) override;

    /** Updates the requested value after window opacity is explicitly set at runtime
    */
    virtual void OnRequestedLayeredWindowOpacityChanged(int32_t nOpacity) override;

    /** Window transparency has changed
    */
    virtual void OnWindowAlphaChanged() override;

    /** Window activation state has changed
    */
    virtual void OnWindowActiveChanged(bool bActive) override;

    /** Enters fullscreen state
    */
    virtual void OnWindowEnterFullscreen() override;

    /** Exits fullscreen state
    */
    virtual void OnWindowExitFullscreen() override;

    /** Window DPI scale changed; updates control sizes and layout (for subclass use)
    * @param [in] nOldScaleFactor Old DPI scale percentage
    * @param [in] nNewScaleFactor New DPI scale percentage, consistent with Dpi().GetDisplayScaleFactor()
    */
    virtual void OnWindowDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor) override;

    /** Gets the configured window shadow size
    * @param [out] rcShadow Returns the configured window shadow size, unscaled by DPI
    */
    virtual void GetShadowCorner(UiPadding& rcShadow) const override;

    /** Gets the current shadow nine-patch properties (DPI-scaled)
     *@param [out] rcShadow If the shadow is not attached or the window is maximized, returns UiPadding(0, 0, 0, 0); otherwise returns the configured nine-patch properties (DPI-scaled)
     */
    virtual void GetCurrentShadowCorner(UiPadding& rcShadow) const override;

    /** Determines whether a point is on a control placed in the caption bar
    */
    virtual bool IsPtInCaptionBarControl(const UiPoint& pt) const override;

    /** Determines whether maximize and minimize buttons are present
    * @param [out] bMinimizeBox Returns true if a minimize button is present
    * @param [out] bMaximizeBox Returns true if a maximize button is present
    */
    virtual bool HasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const override;

    /** Determines whether a point is on the maximize or restore button
    */
    virtual bool IsPtInMaximizeRestoreButton(const UiPoint& pt) const override;

    /** Gets window creation attributes (values read from the Window tag in the XML file)
    * @param [out] createAttributes Returns the window creation attributes read from the Window tag in the XML file
    */
    virtual void GetCreateWindowAttributes(WindowCreateAttributes& createAttributes) override;

    /** Whether to set the window shape automatically (on Windows, sets the window RGN)
    *   By default, child windows are not set automatically, while top-level windows are set automatically
    */
    virtual bool NeedSetWindowRgn() override;

    /** Gets the corner radius for the window RGN; defaults to the window corner radius, or the shadow corner radius if the window has no corner radius set
    * @return Returns the corner radius (unscaled by DPI)
    */
    virtual UiSize GetWindowRgnRoundCorner() const override;

    /** Sets the window's layered window property based on the current window shadow support (Windows only, corresponds to WS_EX_LAYERED)
    * @param [in] bRedraw Whether to redraw
    */
    virtual void UpdateLayeredWindowStyleEx(bool bRedraw);

    /** @name Window message handling related
        * @{
    */
    /** Window message dispatch function
    * @param [in] uMsg Message
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result
    */
    virtual LRESULT OnWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) override;

    /** Window creation succeeded event (WM_CREATE/WM_INITDIALOG)
    * @param [in] bDoModal Whether this is a modal dialog displayed via DoModal
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual void OnWindowCreateMsg(bool bDoModal, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window close message (WM_CLOSE)
     * @param [in] wParam The message's wParam parameter
     * @param [in] nativeMsg Raw message content received from the system
     * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
     * @return Returns the message handling result; if the application handles this message, it should return zero
     */
    virtual LRESULT OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window shown or hidden (WM_SHOWWINDOW)
    * @param [in] bShow true means the window is being shown, false means it is being hidden
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnShowWindowMsg(bool bShow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window paint (WM_PAINT)
    * @param [in] rcPaint Rectangle area to update in this paint
    * @param [in] nativeMsg Raw message content received from the system
    *             Windows implementation: nativeMsg.uMsg is WM_PAINT, nativeMsg.wParam is the window's HWND handle
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnPaintMsg(const UiRect& rcPaint, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window position and size changed (WM_WINDOWPOSCHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnWindowPosChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window size changed (WM_SIZE)
    * @param [in] sizeType Type of window size change
    * @param [in] newWindowSize New window size (width and height)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window moved (WM_MOVE)
    * @param [in] ptTopLeft X and y coordinates of the top-left corner of the window client area (screen coordinates)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window gained focus (WM_SETFOCUS)
    * @param [in] pLostFocusWindow Window that lost keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnSetFocusMsg(WindowBase* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window lost focus (WM_KILLFOCUS)
    * @param [in] pSetFocusWindow Window that receives keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Notifies the application of input focus change (WM_IME_SETCONTEXT)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** IME starts composing a string (WM_IME_STARTCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Changes key composition state (WM_IME_COMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** IME ends composition (WM_IME_ENDCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeEndCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Sets cursor (WM_SETCURSOR)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return If the application handles this message, it should return TRUE to stop further processing or FALSE to continue
    */
    virtual LRESULT OnSetCursorMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Notifies the window that the user wants to display a context menu (WM_CONTEXTMENU); the user may have right-clicked the mouse (right-clicked in the window), pressed Shift+F10, or pressed the application key (context menu key) available on some keyboards.
    * @param [in] pt Mouse position, in client coordinates; (-1,-1) means the user typed SHIFT+F10
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Key down (WM_KEYDOWN or WM_SYSKEYDOWN)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Key up (WM_KEYUP or WM_SYSKEYUP)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Key press (WM_CHAR)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Hotkey message (WM_HOTKEY)
    * @param [in] hotkeyId Hotkey ID
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt, ModifierKey::kControl, ModifierKey::kShift, ModifierKey::kWin
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnHotKeyMsg(int32_t hotkeyId, VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Mouse wheel rotation (WM_MOUSEWHEEL)
    * @param [in] wheelDelta Distance the wheel is rotated, expressed as a multiple or division of WHEEL_DELTA (120). Positive means the wheel rotates forward (away from the user); negative means backward (toward the user)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Mouse move message (WM_MOUSEMOVE)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] bFromNC true means this is a non-client message (WM_NCMOUSEMOVE), false means WM_MOUSEMOVE
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Mouse hover message (WM_MOUSEHOVER)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Mouse leave message (WM_MOUSELEAVE)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Left mouse button down message (WM_LBUTTONDOWN)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Left mouse button up message (WM_LBUTTONUP)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Left mouse button double-click message (WM_LBUTTONDBLCLK)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Right mouse button down message (WM_RBUTTONDOWN)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Right mouse button up message (WM_RBUTTONUP)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Right mouse button double-click message (WM_RBUTTONDBLCLK)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Middle mouse button down message (WM_MBUTTONDOWN)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Middle mouse button up message (WM_MBUTTONUP)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Middle mouse button double-click message (WM_MBUTTONDBLCLK)
    * @param [in] pt Mouse position, in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window lost mouse capture (WM_CAPTURECHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; true means the message was handled successfully and does not need to be passed to the window procedure; false means the message is passed on to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnCaptureChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Window position snapping
    * @param [in] bLeftSnap Window snapped to the left edge
    * @param [in] bRightSnap Window snapped to the right edge
    * @param [in] bTopSnap Window snapped to the top edge
    * @param [in] bBottomSnap Window snapped to the bottom edge
    */
    virtual void OnWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap) override;

    /** Window drag-and-drop related operation interface (interface parameters are implementation-dependent)
    * @param [in] dropType Source type of the drag-and-drop operation
    * @param [in,out] pDropData Concrete type depends on dropType:
    *                 When dropType is kControlDropTypeWindows (Windows platform SDK implementation), pDropData is of type ControlDropData_Windows*
    *                 pDropData->m_bHandled is the message-handled flag; if true, the event has been handled and is not forwarded to other UI controls, equivalent to intercepting the message
    *                 pDropData->m_hResult is the return value after message handling, ultimately returned to the operating system; on Windows, success returns S_OK
    */
    virtual void OnDropEnterMsg(ui::ControlDropType dropType, void* pDropData) override;
    virtual void OnDropOverMsg(ui::ControlDropType dropType, void* pDropData) override;
    virtual void OnDropMsg(ui::ControlDropType dropType, void* pDropData) override;
    virtual void OnDropLeaveMsg() override;

    /** Handles the system notification for screen resolution change (WM_DISPLAYCHANGE)
    * @param [in] nColorDepth New display image depth, in bits per pixel
    * @param [in] nScreenWidth Horizontal screen resolution
    * @param [in] nScreenHeight Vertical screen resolution
    */
    virtual void OnDisplayResolutionChangedMsg(int32_t nColorDepth, int32_t nScreenWidth, int32_t nScreenHeight) override;

    /** Handles the system notification for DPI change (WM_DPICHANGED)
    * @param [in] fNewDisplayScale New window display scale; 1.0f means no scaling
    * @param [in] fNewPixelDensity New window pixel density
    */
    virtual void OnDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) override;

    /** Handles the system notification for DWM composition change (WM_DWMCOMPOSITIONCHANGED)
    * @param [in] bDwmCompositionEnabled true means DWM composition is enabled, false means it is disabled
    */
    virtual void OnDwmCompositionChangedMsg(bool bDwmCompositionEnabled) override;

    /** @}*/

private:
    /** Window is closing; handles internal state (internal function)
    */
    virtual void PreCloseWindow() override final;

    /** Window has closed; handles internal state (internal function)
    */
    virtual void PostCloseWindow() override final;

    /** Called when the window is destroyed; this is the last message for the window
    */
    virtual void FinalMessage() override final;

    /** Window DPI scale changed; updates control sizes and layout (this function cannot be overridden; to handle this event, override OnWindowDisplayScaleChanged)
    * @param [in] nOldScaleFactor Old DPI scale percentage
    * @param [in] nNewScaleFactor New DPI scale percentage, consistent with Dpi().GetDisplayScaleFactor()
    */
    virtual void OnDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor) override final;

    /** Enters fullscreen state
    */
    virtual void NotifyWindowEnterFullscreen() override final;

    /** Exits fullscreen state
    */
    virtual void NotifyWindowExitFullscreen() override final;

private:
    // Handler for mouse button down messages
    void OnButtonDown(EventType eventType, const UiPoint& pt, const NativeMsg& nativeMsg, uint32_t modifierKey);

    // Handler for mouse button up messages
    void OnButtonUp(EventType eventType, const UiPoint& pt, const NativeMsg& nativeMsg, uint32_t modifierKey);

    /** Determines whether to send mouse enter or leave messages
    * @param [in] pt Current mouse position
    * @param [in] modifierKey Key modifier flags
    * @param [in] bHideToolTip Whether to hide ToolTip
    * @return Returns true if mouse enter or leave messages need to be sent, false otherwise
    */
    bool HandleMouseEnterLeave(const UiPoint& pt, uint32_t modifierKey, bool bHideToolTip);

private:
    /**@name Animation effect related interfaces
    * @{
    */
    /** Sets the render offset
    * @param [in] renderOffset Offset value
    */
    void SetRenderOffset(UiPoint renderOffset);

    /** Sets the render offset x coordinate
    * @param [in] renderOffsetX Coordinate value
    */
    void SetRenderOffsetX(int renderOffsetX);

    /** Sets the render offset y coordinate
    * @param [in] renderOffsetY Coordinate value
    */
    void SetRenderOffsetY(int renderOffsetY);

    /** @} */

private:
    /** Automatically resizes the window based on root
    * @return Returns true if the window was resized, otherwise false
    */
    bool AutoResizeWindow(bool bRepaint);

    /** Performs layout arrangement for controls
    */
    void ArrangeRoot();

    /** Cleans up window resources
    */
    void ClearWindow();

    /** Initializes layout
    */
    void OnFirstLayout();

    /** Window shown or hidden
    */
    void OnShowWindow(bool bShow);

    /** Updates window state and creates the Render, etc.
    */
    bool PreparePaint(bool bArrange);

    /** Painting function body
    * @param [in] rcPaint Rectangle area updated by this paint
    * @return Returns true if painting was performed, otherwise false
    */
    bool Paint(const UiRect& rcPaint);

    /** Resizes Render to match the current client area size
    */
    bool ResizeRenderToClientSize() const;

    /** Parses the XML file associated with the window
    */
    void ParseWindowXml();

    /** Focused control changed
    */
    void OnFocusControlChanged();

    /** Gets the shadow operation interface
    */
    Shadow* GetShadow() const;
public:
    bool IsUseDefaultShadowAttached() const;
    void SetUseDefaultShadowAttached(bool bDefault);

private:

    /** Handles shadow change event business logic
    */
    void ProcessWindowShadowTypeChanged();

    /** Gets an available shadow type for GL rendering (GL does not support custom-drawn shadows)
    */
    ShadowType GetGLShadowType(ShadowType nShadowType) const;

    /** Applies the shadow type (internal use; does not save the shadow type)
    */
    void ApplyShadowType(ShadowType nShadowType);

    /** Under GL rendering, applies an available shadow type (also saves the original shadow type for restoration when switching back to CPU rendering)
    */
    void ApplyGLShadowType();

    /** Restores the previously saved shadow type after switching back to CPU rendering
    */
    void RestoreShadowType();

private:
    // Focused control
    ControlPtr m_pFocus;

    // Hovered control under the mouse
    ControlPtr m_pEventHover;

    // ToolTip control under the mouse
    ControlPtr m_pEventToolTip;

    /** Clicked control:
        Set on WM_LBUTTONDOWN/WM_RBUTTONDOWN/WM_LBUTTONDBLCLK
        Cleared on WM_LBUTTONUP/WM_KILLFOCUS
    */
    ControlPtr m_pEventClick;

    /** Control with a keyboard key pressed
    *   Set on WM_KEYDOWN / WM_SYSKEYDOWN
    *   Cleared on WM_KEYUP / WM_SYSKEYUP
    */
    ControlPtr m_pEventKey;

    /** Control lookup helper class
    */
    ControlFinder m_controlFinder;

    /** Window root node manager (includes the Root container, shadow, control fullscreen state, etc.)
    */
    std::unique_ptr<WindowRoot> m_windowRoot;

    /** Updates the "last input source" state (keyboard/mouse): repaints the window when the state changes so the focus rectangle is shown or hidden immediately
    */
    void UpdateKeyboardCue(bool bFromKeyboard);

private:
    // Whether the most recent input came from the keyboard (used to decide whether to show keyboard focus cues such as the focus rectangle)
    bool m_bKeyboardCueVisible = false;

    // Whether control focus is currently being changed via the TAB key
    bool m_bTabFocusChange = false;

    // Whether layout has changed; if true, layout needs to be recalculated
    bool m_bIsArranged;

    // Whether layout has been initialized
    bool m_bFirstLayout;

    // Whether the layout initialization callback has been called
    bool m_bInitLayout;

    // Whether to also set window focus when setting control focus
    bool m_bCheckSetWindowFocus;

    // Render offset (used for animation)
    UiPoint m_renderOffset;

    // Rendering engine (window render interface)
    std::unique_ptr<IRenderWindow> m_render;

private:
    /** Resource path of each window (relative to the resource root directory)
    */
    FilePath m_resourcePath;

    /** Path where the window's associated XML file is located (relative to m_resourcePath); the actual XML directory is: m_resourcePath + m_xmlPath
    */
    FilePath m_xmlPath;

    /** Skin folder path
    */
    std::string m_skinFolder;

    /** Skin configuration file
    */
    std::string m_skinFile;

    /** XML parsing and control creation
    */
    std::unique_ptr<WindowBuilder> m_windowBuilder;

    /** The window's own theme color manager (does not use the global theme color manager)
    */
    std::unique_ptr<ColorManager> m_pColorManager;

    /** XML configuration data of the window's own color theme (empty means use the global color theme)
    */
    std::string m_colorThemeXmlData;

private:
    /** Mapping between class names and attributes in the window configuration
    */
    std::map<std::string, std::string> m_defaultAttrHash;

    /** Mapping between window color strings and color values (ARGB)
    */
    ColorMap m_colorMap;

    /** Controls under each Option group in this window (radio controls are grouped)
    */
    std::map<std::string, std::vector<Control*>> m_mOptionGroup;

    /** Tooltip
    */
    std::unique_ptr<ToolTip> m_toolTip;

    /** Render backend type of the rendering engine (CPU, OpenGL, etc.)
    */
    RenderBackendType m_renderBackendType;

    /** MSAA sample count for OpenGL rendering (0 means use the default)
    */
    int32_t m_nMsaaSampleCount;

    /** Whether vertical sync is disabled for OpenGL rendering
    */
    bool m_bDisableVsync;

    /** Initial window size
    */
    UiSize m_szInitSize;

    /** Requests quitting the message loop when the window is closed
    */
    bool m_bPostQuitMsgWhenClosed;

    /** Whether window attributes have been applied
    */
    bool m_bWindowAttributesApplied;

    /** Whether window initialization has completed (whether PostInitWindow has executed)
    */
    bool m_bWindowInitFinished;

    /** Whether to defer refreshing window shadow-related state (merges multiple updates during initialization to reduce repeated RGN/layered-window processing)
    */
    bool m_bDeferShadowUpdate;

    /** Whether a deferred shadow state refresh is pending
    */
    bool m_bShadowUpdatePending;

    /** Shadow type saved before switching to GL rendering (restored when switching back to CPU rendering to avoid display anomalies)
    */
    ShadowType m_savedShadowType;

    /** Whether a shadow type has been saved
    */
    bool m_bShadowTypeSaved;

    /** Requested window attribute values (XML/Class/runtime API), used to re-resolve on dynamic switches
    */
    WindowAttributeValues m_requestedAttributes;

    /** Whether the requested values are valid (window XML attributes have been parsed and saved)
    */
    bool m_bRequestedAttributesValid;

    /** Whether resolved results are currently being applied (prevents internal application from updating requested values)
    */
    bool m_bApplyingResolvedAttributes;

private:
    /** Applies the render backend configuration (does not update requested values; used by SetAttribute for field-by-field modification)
    */
    bool ApplyRenderBackendType(RenderBackendType backendType, int32_t nMsaaSampleCount, bool bDisableVsync);

    /** Re-resolves from the requested values and restores layered-window, transparency and shadow attributes disabled by dynamic switches
    */
    void RestoreRequestedWindowAttributes();
    std::map<std::string, std::string> m_compatTextColorMap;

};

} // namespace ui

#endif // UI_CORE_WINDOW_H_
