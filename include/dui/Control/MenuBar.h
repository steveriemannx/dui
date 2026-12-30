#ifndef UI_CONTROL_MENU_BAR_H_
#define UI_CONTROL_MENU_BAR_H_

#include "dui/Control/Menu.h"
#include "dui/Control/Button.h"
#include "dui/Box/HBox.h"
#include "dui/Core/ControlPtrT.h"

namespace ui
{
/** Top-level menu item data
*/
struct MenuBarItem
{
    std::string m_menuItemId;               //ID of this menu item, used in callbacks to identify which menu command was activated
    std::string m_menuText;                 //Menu text
    std::string m_menuTextId;               //Menu text ID for multi-language support
    std::string m_menuXmlPath;              //Menu resource XML path (relative to the resources directory)

    std::string m_menuTextButtonClass;      //Class name property of the Button control displaying the menu text; empty means use the default style ("menu_bar_btn" in global.xml)
    std::string m_menuTextButtonAttributes; //Additional attribute list of the Button control displaying the menu text; may be empty
};

/** Callback prototype for selecting an item in a top-level menu: after the menu closes, used to get which menu item the user clicked (mouse click or keyboard Enter)
* @param [in] menuItemId ID of this menu item, i.e., the m_menuItemId value in MenuBarItem
* @param [in] menuName Menu name (the name attribute in XML, representing the menu item ID)
* @param [in] nMenuLevel Menu level (0 for first-level menu, 1 for second-level menu, ...)
* @param [in] itemName Name of the menu item, equivalent to a command ID (the name attribute in XML, representing the menu item ID)
* @param [in] nItemIndex Zero-based index of the menu item
*/
typedef std::function<void (const std::string& menuItemId,
                            const std::string& menuName, int32_t nMenuLevel,
                            const std::string& itemName, size_t nItemIndex)> MenuBarItemActivatedEvent;

/** Callback prototype for changes to the currently active top-level menu
* @param [in] nOldIndex Active index before the change (-1 means no active menu)
* @param [in] nNewIndex Active index after the change (-1 means no active menu)
*/
typedef std::function<void (int32_t nOldIndex, int32_t nNewIndex)> MenuBarActiveChangedEvent;

//Text button on the MenuBar
class MenuBarButton;

/** Menu bar. Key capabilities:
*  1. Displays multiple top-level menu buttons at the top of the window; clicking one pops up the corresponding menu below it
*  2. Supports dynamically adding, inserting and removing top-level menus, and setting their text, visibility and enabled state
*  3. Supports switching menus by mouse hover, as well as keyboard operations such as F10/Alt/arrow keys
*/
class DUI_API MenuBar: public HBox
{
    typedef HBox BaseClass;
public:
    explicit MenuBar(Window* pWindow);

public:
    /// Overrides base-class methods to provide custom behavior; see the base-class declarations
    virtual std::string GetType() const override;
    virtual void OnInit() override;
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;

public:
    /** Adds a top-level menu and returns its index
    * @param [in] menuItemId ID of this menu item, used in callbacks to identify which menu command was activated
    * @param [in] menuText Text of the top-level menu
    * @param [in] menuTextId Text ID of the top-level menu, for multi-language support
    * @param [in] menuXmlPath Path to the menu XML resource file
    * @param [in] menuTextButtonClass Class name property of the Button control displaying the top-level menu text; pass empty for the default
    * @param [in] menuTextButtonAttributes Additional attribute list of the Button control displaying the top-level menu text
    * @return Index on success, -1 on failure
    */
    int32_t AddTopMenu(const std::string& menuItemId,
                       const std::string& menuText,
                       const std::string& menuTextId,
                       const std::string& menuXmlPath,
                       const std::string& menuTextButtonClass = "",
                       const std::string& menuTextButtonAttributes = "");

    /** Adds a top-level menu and returns its index
    * @param [in] menuBarItem Data for the top-level menu
    * @return Index on success, -1 on failure
    */
    int32_t AddTopMenu(const MenuBarItem& menuBarItem);

    /** Inserts a top-level menu at the specified position and returns its index
    * @param [in] nMenuIndex Target index
    * @param [in] menuItemId ID of this menu item, used in callbacks to identify which menu command was activated
    * @param [in] menuText Text of the top-level menu
    * @param [in] menuTextId Text ID of the top-level menu, for multi-language support
    * @param [in] menuXmlPath Path to the menu XML resource file
    * @param [in] menuTextButtonClass Class name property of the Button control displaying the top-level menu text; pass empty for the default
    * @param [in] menuTextButtonAttributes Additional attribute list of the Button control displaying the top-level menu text
    * @return Index on success, -1 on failure
    */
    int32_t InsertTopMenu(int32_t nMenuIndex,
                          const std::string& menuItemId,
                          const std::string& menuText,
                          const std::string& menuTextId,
                          const std::string& menuXmlPath,
                          const std::string& menuTextButtonClass = "",
                          const std::string& menuTextButtonAttributes = "");

    /** Inserts a top-level menu at the specified position and returns its index
    * @param [in] menuBarItem Data for the top-level menu
    * @return Index on success, -1 on failure
    */
    int32_t InsertTopMenu(int32_t nMenuIndex, const MenuBarItem& menuBarItem);

    /** Gets top-level menu information for the specified index
    * @param [in] nMenuIndex Target index
    * @param [out] menuBarItem Data for the top-level menu
    */
    bool GetTopMenu(int32_t nMenuIndex, MenuBarItem& menuBarItem) const;

    /** Removes a top-level menu by its index
    */
    bool RemoveTopMenu(int32_t nMenuIndex);

    /** Sets the currently active top-level menu (expands its submenu)
    */
    bool SetActiveTopMenuIndex(int32_t nMenuIndex);

    /** Gets the index of the currently active top-level menu
    */
    int32_t GetActiveTopMenuIndex() const;

    /** Registers a callback for menu item activation: after the menu closes, used to get which menu item the user clicked (mouse click or keyboard Enter)
    * @param [in] callback Callback function
    */
    void AttachMenuBarItemActivated(MenuBarItemActivatedEvent callback);

    /** Clears all callback functions
    */
    void ClearMenuBarItemActivated();

    /** Sets the text of the specified top-level menu
    * @param [in] nMenuIndex Top-level menu index
    * @param [in] menuText Menu text
    * @param [in] menuTextId Menu text ID for multi-language support (takes precedence when non-empty)
    * @return true on success, false on failure
    */
    bool SetTopMenuText(int32_t nMenuIndex, const std::string& menuText, const std::string& menuTextId = "");

    /** Sets whether the specified top-level menu is enabled
    * @param [in] nMenuIndex Top-level menu index
    * @param [in] bEnable true for enabled, false for disabled
    * @return true on success, false on failure
    */
    bool SetTopMenuEnabled(int32_t nMenuIndex, bool bEnable);

    /** Sets whether the specified top-level menu is visible
    * @param [in] nMenuIndex Top-level menu index
    * @param [in] bVisible true for visible, false for hidden
    * @return true on success, false on failure
    */
    bool SetTopMenuVisible(int32_t nMenuIndex, bool bVisible);

    /** Closes the currently expanded menu
    */
    void ClosePopupMenu();

    /** Registers a callback for changes to the active top-level menu
    * @param [in] callback Callback function receiving the index before and after the change (-1 means no active menu)
    */
    void AttachMenuBarActiveChanged(MenuBarActiveChangedEvent callback);

    /** Clears callbacks for changes to the active top-level menu
    */
    void ClearMenuBarActiveChanged();

private:
    //Top-level menu item data
    struct TopMenuData
    {
        UiString m_menuItemId;               //ID of this menu item, used in callbacks to identify which menu command was activated
        UiString m_menuText;                 //Menu text
        UiString m_menuTextId;               //Menu text ID for multi-language support
        UiString m_menuXmlPath;              //Menu resource XML path

        UiString m_menuTextButtonClass;      //Class name property of the Button control displaying the menu text
        UiString m_menuTextButtonAttributes; //Additional attribute list of the Button control displaying the menu text

        ControlPtrT<MenuBarButton> m_pButton; //Corresponding top-level menu button control
    };

private:
    //Adds a top-level menu to the UI controls (returns true on success)
    bool AddTopMenuToUI(TopMenuData& menuData, size_t nInsertItem);

    //Gets the child control insertion position for inserting a top-level menu
    size_t GetInsertChildIndex(size_t nMenuIndex) const;

    //Removes a top-level menu from the UI controls
    void RemoveTopMenuFromUI(TopMenuData& menuData);

private:
    //Mouse events for top-level menu buttons
    friend class MenuBarButton;
    friend class Menu;

    /** Mouse enters a top-level menu button (used to show the submenu on demand)
    * @param [in] pButton Top-level menu button
    * @param [in] msg Mouse event data
    */
    void OnMenuMouseEnter(MenuBarButton* pButton, const EventArgs& msg);

    /** Mouse leaves a top-level menu button (used to hide the submenu on demand)
    * @param [in] pButton Top-level menu button
    * @param [in] msg Mouse event data
    */
    void OnMenuMouseLeave(MenuBarButton* pButton, const EventArgs& msg);

    //Checks and shows the submenu on demand
    void CheckShowPopupMenu(MenuBarButton* pButton);

    //Pops up the submenu for the specified top-level menu item
    void ShowPopupMenu(MenuBarButton* pButton);

    //Hides the submenu (when bNotify is false, the active-state change event is not triggered)
    void HidePopupMenu(MenuBarButton* pButton, bool bNotify = true);

    //Gets the top-level menu index for the specified button (returns -1 if not found)
    int32_t GetTopMenuIndex(MenuBarButton* pButton) const;

    //Notifies that the currently active top-level menu has changed
    void NotifyActiveChanged(int32_t nOldIndex, int32_t nNewIndex);

    //Sets focus to the currently active menu button (or the first enabled button if none is active)
    void FocusTopMenuButton();

    //Toggles keyboard focus on the menu bar (called when F10/Alt is pressed: focuses if unfocused, unfocuses if focused)
    void ToggleFocusTopMenuButton();

    /** Moves keyboard focus to the adjacent top-level menu button
    * @param [in] pButton Currently focused top-level menu button
    * @param [in] bNext true to move right, false to move left
    * @return Returns true if moved; returns false at the boundary or when movement is not possible
    */
    bool FocusAdjacentTopMenuButton(MenuBarButton* pButton, bool bNext);

    //Cancels the pending hover-switch timer
    void CancelHoverTimer();

    //Whether the current popup belongs to the specified top-level menu button
    bool IsPopupMenuOf(MenuBarButton* pButton) const;

    //Toggles the popup for the specified top-level menu button (hides if expanded, shows if not)
    void TogglePopupMenu(MenuBarButton* pButton);

    //Whether there is currently an active menu
    bool HasActivePopupMenu() const;

    /** Key pressed on a menu
    * @param [in] pMenu Menu interface
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    */
    void OnMenuKeyDownMsg(Menu* pMenu, VirtualKeyCode vkCode, uint32_t modifierKey);

protected:
    /** Visibility state change event
    * @param [in] bChanged true if the state changed, false if it did not
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** Enabled state change event
    * @param [in] bChanged true if the state changed, false if it did not
    */
    virtual void OnSetEnabled(bool bChanged) override;

private:
    //Top-level menu item data
    std::vector<TopMenuData> m_topMenuList;

    //Menu item activation callbacks
    std::vector<MenuBarItemActivatedEvent> m_callbackList;

    //Callbacks for changes to the currently active menu
    std::vector<MenuBarActiveChangedEvent> m_activeChangedList;

    //Currently active menu interface
    ControlPtrT<Menu> m_pActiveMenu;

    //Menu button waiting for hover switch
    ControlPtrT<MenuBarButton> m_pHoverButton;

    //Timer ID waiting for hover switch (0 means no timer)
    size_t m_nHoverTimerId = 0;

    //Whether the Alt key is down (used to filter auto-repeat keyboard messages)
    bool m_bAltKeyDown = false;

    //Whether the F10 key is down (used to filter auto-repeat keyboard messages)
    bool m_bF10KeyDown = false;
};

} // namespace ui

#endif // UI_CONTROL_MENU_BAR_H_
