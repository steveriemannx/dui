#ifndef UI_CONTROL_MENU_H_
#define UI_CONTROL_MENU_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Box/ListBox.h"
#include "dui/Core/ControlPtrT.h"

namespace ui {

//Menu alignment
enum MenuAlignment
{
    eMenuAlignment_Left         = 1 << 1,
    eMenuAlignment_Top          = 1 << 2,
    eMenuAlignment_Right        = 1 << 3,
    eMenuAlignment_Bottom       = 1 << 4,
    eMenuAlignment_Intelligent  = 1 << 5    //Intelligently avoid being occluded
};

//Menu close type
enum class MenuCloseType
{
    eMenuCloseThis,  //Used to close the menu window at the current level, e.g. when the mouse enters
    eMenuCloseAll     //Close all menu windows, e.g. when focus is lost
};

//Type of menu popup position
enum class MenuPopupPosType
{   //Which position of the menu the mouse click point belongs to        1.-----.2       1 top-left 2 top-right
    //                                     |     |
    //Here it is assumed that users prefer intelligent behavior               3.-----.4       3 bottom-left 4 bottom-right
    RIGHT_BOTTOM    = eMenuAlignment_Right | eMenuAlignment_Bottom | eMenuAlignment_Intelligent,
    RIGHT_TOP       = eMenuAlignment_Right | eMenuAlignment_Top    | eMenuAlignment_Intelligent,
    LEFT_BOTTOM     = eMenuAlignment_Left  | eMenuAlignment_Bottom | eMenuAlignment_Intelligent,
    LEFT_TOP        = eMenuAlignment_Left  | eMenuAlignment_Top    | eMenuAlignment_Intelligent,
    //Here normal, non-intelligent
    RIGHT_BOTTOM_N  = eMenuAlignment_Right | eMenuAlignment_Bottom,
    RIGHT_TOP_N     = eMenuAlignment_Right | eMenuAlignment_Top,
    LEFT_BOTTOM_N   = eMenuAlignment_Left  | eMenuAlignment_Bottom,
    LEFT_TOP_N      = eMenuAlignment_Left  | eMenuAlignment_Top
};

#include "observer_impl_base.hpp"
struct ContextMenuParam
{
    MenuCloseType wParam;
    /** Window related to the menu (used to find the parent menu for eMenuCloseThis)
    *   Uses ControlPtrT for lifetime protection: automatically becomes invalid after the window is destroyed (get() returns nullptr),
    *   avoiding dangling pointers if the window is destroyed during broadcasting
    */
    ControlPtrT<WindowBase> pWindow;
};

typedef class ObserverImpl<bool, ContextMenuParam> ContextMenuObserver;
typedef class ReceiverImpl<bool, ContextMenuParam> ContextMenuReceiver;

/////////////////////////////////////////////////////////////////////////////////////
//


/** Callback function prototype for selecting a menu item: called after the menu disappears to obtain which menu item the user clicked (mouse click or keyboard Enter activation)
* @param [in] menuName Menu name (i.e. the name attribute in XML, representing the menu item ID)
* @param [in] nMenuLevel Menu level (0 means first-level menu, 1 means second-level menu, ...)
* @param [in] itemName Name of the menu item, equivalent to a command ID (i.e. the name attribute in XML, representing the menu item ID)
* @param [in] nItemIndex Index of the menu item (0-based index)
*/
typedef std::function<void (const std::string& menuName, int32_t nMenuLevel,
                            const std::string& itemName, size_t nItemIndex)> MenuItemActivatedEvent;

class MenuItem;
class MenuBar;
class AnimationPlayer;
class DpiManager;

/** Menu class, main features:
*  1. Load menu content from XML resource files and pop up at the specified position
*  2. Support multi-level submenus; submenus use separate XML templates
*  3. Support intelligent alignment to avoid menus being occluded by screen edges
*  4. After a menu item is activated (mouse click or keyboard Enter), notify the caller via callback
*/
class DUI_API Menu : public WindowImplBase, public ContextMenuReceiver
{
    typedef WindowImplBase BaseClass;
public:
    /** Constructor; initializes the menu's parent window handle
    * @param [in] pParentWindow Parent window of the menu
    * @param [in] pRelatedControl Associated control of the menu; when the menu pops up, the associated control's state is set to Pushed
    * @param [in] pMenuBar Associated menu bar control interface
    */
    explicit Menu(Window* pParentWindow,
                  Control* pRelatedControl = nullptr,
                  MenuBar* pMenuBar = nullptr);

    /** Destructor
    */
    virtual ~Menu() override;

    /** Set the resource loading folder name; if not set, defaults internally to "menu"
    *   XML file resources (images, XML, etc.) are all looked up in this folder
    */
    void SetSkinFolder(const std::string& skinFolder);

    /** Set the XML template file and attributes for multi-level submenus
    @param [in] submenuXml XML template file name for submenus; if not set, defaults internally to "submenu.xml"
    @param [in] submenuNodeName Name of the node in the submenu XML file where submenu items are inserted; if not set, defaults internally to "submenu"
    */
    void SetSubMenuXml(const std::string& submenuXml, const std::string& submenuNodeName);

    /** Initialize menu configuration and show the menu
    *   After returning, menu items can be found via FindControl for further operations
    * @param [in] xml Menu XML resource file name; internally concatenated with GetSkinFolder() to form the full path
    * @param [in] point Menu popup position, screen coordinates
    * @param [in] popupPosType Menu popup position type
    * @param [in] noFocus Do not activate the window after the menu pops up, to avoid stealing focus
    * @param [in] pOwner Parent menu interface; if not nullptr, this menu is in multi-level menu mode
    */
    void ShowMenu(const std::string& xml, 
                  const UiPoint& point,
                  MenuPopupPosType popupPosType = MenuPopupPosType::LEFT_TOP, 
                  bool noFocus = false,
                  MenuItem* pOwner = nullptr);

    /** Close the menu
    */
    void CloseMenu();

    /** Register callback for menu item activation, called after the menu disappears to obtain which menu item the user clicked (mouse click or keyboard Enter activation)
    * @param [in] callback Callback function
    */
    void AttachMenuItemActivated(MenuItemActivatedEvent callback);

    /** Clear all callbacks
    */
    void ClearMenuItemActivated();

public:
    /** Add a submenu item
    * @param [in] pMenuItem Submenu item
    * @return true indicates added successfully
    */
    bool AddMenuItem(MenuItem* pMenuItem);

    /** Add a submenu item at the specified position
    * @param [in] pMenuItem Submenu item
    * @param [in] iIndex Index of the insertion position
    * @return true indicates added successfully
    */
    bool AddMenuItemAt(MenuItem* pMenuItem, size_t iIndex);

    /** Remove a menu item
    * @param [in] pMenuItem Menu item to remove
    * @return true indicates removed successfully
    */
    bool RemoveMenuItem(MenuItem* pMenuItem);

    /** Remove the menu item at the specified position
    * @param [in] iIndex Index of the menu item
    * @return true indicates removed successfully
    */
    bool RemoveMenuItemAt(size_t iIndex);

    /** Get the number of menu items
    * @return Returns the number of menu items
    */
    size_t GetMenuItemCount() const;

    /** Get the menu item at the specified position
    * @param [in] iIndex Index of the menu item
    * @return Returns the menu item pointer, or nullptr if not found
    */
    MenuItem* GetMenuItemAt(size_t iIndex) const;

    /** Get a menu item by name
    * @param [in] name Menu item name (name attribute in XML)
    * @return Returns the menu item pointer, or nullptr if not found
    */
    MenuItem* GetMenuItemByName(const std::string& name) const;

    /** Get the control associated with the menu
    * @return Returns the associated control pointer
    */
    Control* GetRelatedControl() const;

    /** Recalculate the menu size and position after dynamically adding/removing menu items
    */
    void RefreshMenuLayout();

    /** Close all currently open menus (used by DUI platform event integration)
    */
    static void CloseAllMenus();

    /** When the host's native window moves, close menus whose parent window is that window (used by DUI platform event integration)
    */
    static void CloseMenusIfHostWindowMoved(WindowBase* pHostWindow);

    /** Close the submenu after the mouse leaves it (used by DUI platform event integration)
    */
    static void CloseSubmenusOutsidePointer();

    /** Determine whether a native window belongs to an open menu (used by DUI platform event integration)
    */
    static bool IsOpenMenuWindow(void* pNativeWindow);

    /** Close all currently open submenus while keeping the top-level menu (used by DUI platform event integration)
    */
    static void CloseSubmenus();

private:
    friend MenuItem; //Needs access to some private member functions

    //Get the global menu Observer object
    static ContextMenuObserver& GetMenuObserver();

    //Detach association with the parent menu object
    void DetachOwner();

    /** Detach associations between this menu's submenu windows and menu items, and close those submenu windows
    *   Must be called before the window's native handle is destroyed, ensuring submenu windows are not destroyed later than this menu's control tree
    */
    void DetachSubMenuWnds();

private:
    // Resize the menu
    bool ResizeMenu();

    // Resize the submenu
    bool ResizeSubMenu();

    /** Prefetch the window's initial size (menu XML usually does not need to set the size attribute, so this size is optional)
    * @param [out] szWindow Window size (including shadow area, layout coordinates); if XML does not define size, returns (0,0) meaning size unknown
    * @param [out] rcShadow Shadow margins (layout coordinates), always valid
    */
    void GetPrefetchWindowSize(UiSize& szWindow, UiPadding& rcShadow);

    /** Calculate the display rectangle of the menu window (layout coordinates)
    * @param [in] szMenuWindow Window size (including shadow area)
    * @param [in] rcShadowCorner Shadow margins
    * @param [in] rcWork Monitor work area
    * @param [in] ptAnchor Anchor point of the popup position
    * @return Window rectangle (layout coordinates)
    */
    UiRect CalcMenuWindowRect(const UiSize& szMenuWindow, const UiPadding& rcShadowCorner,
                              const UiRect& rcWork, const UiPoint& ptAnchor) const;

    /** Calculate the display rectangle of the submenu window (layout coordinates)
    * @param [in] szSubMenuWindow Submenu window size (including shadow area)
    * @param [in] rcCorner Shadow margins
    * @param [in] rcWork Monitor work area
    * @param [in] dpi DPI object used for coordinate conversion
    * @return Window rectangle (layout coordinates, including shadow area)
    */
    UiRect CalcSubMenuWindowRect(const UiSize& szSubMenuWindow, const UiPadding& rcCorner,
                                 const UiRect& rcWork, const DpiManager& dpi) const;

    /** Get the ListBox interface of the layout manager
    */
    ListBox* GetLayoutListBox() const;

    /** Menu item activated (by mouse click or keyboard Enter)
    * @param [in] menuName Menu name (i.e. the name attribute in XML, representing the menu item ID)
    * @param [in] nMenuLevel Menu level (0 means first-level menu, 1 means second-level menu, ...)
    * @param [in] itemName Name of the menu item (i.e. the name attribute in XML, representing the menu item ID)
    * @param [in] nItemIndex Index of the menu item (0-based index)
    */
    void OnMenuItemActivated(const std::string& menuName, int32_t nMenuLevel,
                             const std::string& itemName, size_t nItemIndex);

private:

    /** Close the entire menu tree: close all submenus, the current menu itself, and all parent menus
    */
    void CloseMenuTree();

    /** Start the global "click outside menu to close" detection (only needs to start once per process, valid while menus are shown)
    *   Serves as a fallback for focus-loss closing: when the menu window did not receive focus (noFocus), focus changes are not perceived by the menu,
    *   or clicks are consumed by other windows/native child windows, the menu can still be closed by detecting the mouse down position
    */
    static void StartOutsideClickCheck();

    /** Global polling callback for "click outside menu to close" (UI thread)
    */
    static void OnOutsideClickCheckTick();

    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    virtual bool Receive(ContextMenuParam param) override;

    /// Override parent class methods to provide customized behavior; refer to the parent class declarations: skin files and window initialization
    virtual ui::Control* CreateControl(const std::string& pstrClass) override;
    virtual std::string GetSkinFolder() override;
    virtual std::string GetSkinFile() override;
    virtual void PreInitWindow() override;

    /** Called when the window is about to be closed (the window's native handle is not yet destroyed)
    */
    virtual void OnPreCloseWindow() override;
    virtual void OnCloseWindow() override;

    /** Called when the window is destroyed; this is the last message for the window (the default implementation cleans up resources and destroys the window object)
    */
    virtual void OnFinalMessage() override;

    /** Window loses focus (WM_KILLFOCUS)
    * @param [in] pSetFocusWindow Window receiving keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message received from the system
    * @param [out] bHandled Whether the message has been handled; returning true means the message was handled successfully and need not be passed to the window procedure; returning false means pass the message on to the window procedure
    * @return Result of handling the message; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** When the mouse is pressed in the menu window's self-drawn shadow area: treated as clicking outside the menu, closing the menu
    */
    virtual bool OnShadowAreaMouseDown(const UiPoint& pt) override;

    /** Determine whether the click position belongs to a blank area of the menu window (hits no control):
    *   To avoid dead zones in shadow determination caused by DPI/snap/root-node margin inconsistencies,
    *   any position within the menu window that hits no control is uniformly treated as "click outside the menu" for closing the menu
    */
    virtual bool IsPtInBlankArea(const UiPoint& pt) const override;


    /** Key down (WM_KEYDOWN or WM_SYSKEYDOWN)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message received from the system
    * @param [out] bHandled Whether the message has been handled; returning true means the message was handled successfully and need not be passed to the window procedure; returning false means pass the message on to the window procedure
    * @return Result of handling the message; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    //Blocked messages
    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    virtual LRESULT OnContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    //Menu parent window
    Window* m_pParentWindow;

    //Menu popup position
    UiPoint m_menuPoint;

    //Type of menu popup position
    MenuPopupPosType m_popupPosType;

    //Resource loading folder name
    UiString m_skinFolder;

    //XML template file name for submenus
    UiString m_submenuXml;

    //Name of the node in the submenu XML file where submenu items are inserted
    UiString m_submenuNodeName;

    //XML file name of the menu resource
    UiString m_xml;

    //Whether the menu is in no-focus mode when popped up
    bool m_noFocus;

    //Parent menu interface of the menu
    MenuItem* m_pOwner;

    //Validity flag for the menu's parent menu interface: used to determine whether m_pOwner has been destroyed
    std::weak_ptr<WeakFlag> m_pOwnerFlag;

    //Menu layout interface
    ControlPtrT<ListBox> m_pListBox;

    //Associated control
    ControlPtrT<Control> m_pRelatedControl;

    //Associated menu bar control interface
    ControlPtrT<MenuBar> m_pMenuBar;

private:
    //Menu item activation callback function
    std::vector<MenuItemActivatedEvent> m_callbackList;

    //Activated menu item information
    struct ActiveMenuItem
    {
        std::string m_menuName;
        int32_t m_menuLevel = 0;
        std::string m_itemName;
        size_t m_itemIndex = Box::InvalidIndex;
    };
    std::unique_ptr<ActiveMenuItem> m_pActiveMenuItem;

    //Fade-in animation player when the menu is shown (controlled by the global PopupAnimation switch)
    std::unique_ptr<AnimationPlayer> m_pFadeInPlayer;
};

/** Menu item, main features:
*  1. Acts as an item in a menu and may contain submenus
*  2. Supports dynamically adding and removing submenu items
*  3. Expands submenus on mouse hover and triggers the menu item activation callback when activated
*/
class DUI_API MenuItem : public ListBoxItem
{
    typedef ListBoxItem BaseClass;
public:
    explicit MenuItem(Window* pWindow);

    /** Add a submenu item
    * @param [in] pMenuItem Submenu item
    * @return true indicates added successfully
    */
    bool AddSubMenuItem(MenuItem* pMenuItem);

    /** Add a submenu item at the specified position
    * @param [in] pMenuItem Submenu item
    * @param [in] iIndex Index of the insertion position
    * @return true indicates added successfully
    */
    bool AddSubMenuItemAt(MenuItem* pMenuItem, size_t iIndex);

    /** Remove a submenu item
    * @param [in] pMenuItem Submenu item to remove
    * @return true indicates removed successfully
    */
    bool RemoveSubMenuItem(MenuItem* pMenuItem);

    /** Remove the submenu item at the specified position
    * @param [in] iIndex Index of the submenu item
    * @return true indicates removed successfully
    */
    bool RemoveSubMenuItemAt(size_t iIndex);

    /** Remove all submenu items
    */
    void RemoveAllSubMenuItem();

    /** Get the number of submenu items
    * @return Returns the number of submenu items
    */
    size_t GetSubMenuItemCount() const;

    /** Get the submenu item at the specified position
    * @param [in] iIndex Index of the submenu item
    * @return Returns the submenu item pointer, or nullptr if not found
    */
    MenuItem* GetSubMenuItemAt(size_t iIndex) const;

    /** Get a submenu item by name
    * @param [in] name Submenu item name (name attribute in XML)
    * @return Returns the submenu item pointer, or nullptr if not found
    */
    MenuItem* GetSubMenuItemByName(const std::string& name) const;

    /** Menu item activated (clicked or activated via Enter)
    */
    virtual void Activate(const EventArgs* pMsg) override;

private:
    //Get all submenu items under a menu item (only menu sub-item elements)
    static void GetAllSubMenuItem(const MenuItem* pParentElementUI, 
                                  std::vector<MenuItem*>& submenuItems);

    //Get all submenu controls under a menu item (including menu sub-item elements and other controls)
    static void GetAllSubMenuControls(const MenuItem* pParentElementUI,
                                      std::vector<Control*>& submenuControls);

private:
    /// Override parent class methods to provide customized behavior; refer to the parent class declarations
    virtual bool ButtonUp(const ui::EventArgs& msg) override;
    virtual bool MouseEnter(const ui::EventArgs& msg) override;
    virtual void PaintChild(ui::IRender* pRender, const ui::UiRect& rcPaint) override;

    /** Calculate control size (width and height)
        If an image is set and either width or height is set to auto, the final size is calculated from the image size and text size
     *  @param [in] szAvailable Available size, excluding padding and margins
     *  @return Estimated size of the control, including padding (Box) but excluding margins
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;

private:
    friend Menu; //Needs access to some private member functions

    /** Whether it contains submenu items (does not create submenu windows)
    */
    bool HasSubMenuItem() const;

    /** Check for a submenu; if it is a submenu, create and show the submenu window
    * @return true indicates there is a submenu and it has been shown
    */
    bool CheckSubMenuItem();

    /** Create and show the submenu window
    */
    void CreateMenuWnd();

private:
    //Submenu window interface
    Menu* m_pSubWindow;
};

} // namespace ui

#endif // UI_CONTROL_MENU_H_
