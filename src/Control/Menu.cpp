#include "dui/Control/Menu.h"
#include "dui/Control/MenuListBox.h"
#include "dui/Control/MenuBar.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Animation/PopupAnimation.h"
#include "dui/Animation/AnimationPlayer.h"

#if defined (DUI_BUILD_FOR_SDL)
    #include <SDL3/SDL.h>
#endif

namespace ui {

// Menu Observer object: function-local static object, unique per process, lifetime managed with the process
ContextMenuObserver& Menu::GetMenuObserver()
{
    static ContextMenuObserver s_context_menu_observer;
    return s_context_menu_observer;
}

namespace
{
    /** Gets the root menu of the menu tree that owns the window (returns nullptr if the window is not a menu)
    *   A submenu window's parent window is its parent menu window, so walking up the parent window chain finds the root menu
    */
    Menu* GetRootMenu(WindowBase* pWindow)
    {
        Menu* pMenu = dynamic_cast<Menu*>(pWindow);
        if (pMenu == nullptr) {
            return nullptr;
        }
        WindowBase* pParentWindow = pMenu->GetParentWindow();
        while (pParentWindow != nullptr) {
            Menu* pParentMenu = dynamic_cast<Menu*>(pParentWindow);
            if (pParentMenu == nullptr) {
                break;
            }
            pMenu = pParentMenu;
            pParentWindow = pMenu->GetParentWindow();
        }
        return pMenu;
    }

    /** Synchronously hides the entire menu tree (without destroying windows)
    *   Note: menu item click callbacks may pop up native modal dialogs (such as MessageBox);
    *   with the SDL implementation, no window-focus-lost event is dispatched while a dialog blocks, so the menu remains visible below the dialog;
    *   therefore, when a leaf menu item is clicked, synchronously hide the menu tree first to match the native Windows behavior.
    */
    void HideMenuWindowTree(Menu* pMenu)
    {
        while (pMenu != nullptr) {
            if (!pMenu->IsClosingWnd()) {
                pMenu->ShowWindow(kSW_HIDE);
            }
            WindowBase* pParentWindow = pMenu->GetParentWindow();
            pMenu = dynamic_cast<Menu*>(pParentWindow);
        }
    }

    /** Polling interval (ms) for the global "close menu when clicking outside it" detection
    */
    const int32_t kMenuOutsideCheckIntervalMs = 50;

    /** State of the global "close menu when clicking outside it" detection (accessed only on the UI thread)
    */
    struct TMenuOutsideCheckState
    {
        size_t nTaskId = 0;             // Polling task ID; 0 means detection is not started
        bool bPointerDownLast = false;  // Whether the mouse was pressed at the last poll, used to detect the press edge
    };

    TMenuOutsideCheckState& GetMenuOutsideCheckState()
    {
        static TMenuOutsideCheckState s_state;
        return s_state;
    }

    /** Determines whether any mouse button is pressed (for polling, cross-platform)
    *   SDL mode requires global mouse state: the menu window may not have focus, and a click may land on a window outside the menu,
    *   in which case SDL_GetMouseState cannot reflect button state
    */
    bool IsMouseButtonDownAny()
    {
#if defined (DUI_BUILD_FOR_SDL)
        const SDL_MouseButtonFlags nButtonState = SDL_GetGlobalMouseState(nullptr, nullptr);
        return (nButtonState & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK | SDL_BUTTON_MMASK)) != 0;
#else
        return Keyboard::IsKeyDown(kVK_LBUTTON) ||
               Keyboard::IsKeyDown(kVK_RBUTTON) ||
               Keyboard::IsKeyDown(kVK_MBUTTON);
#endif
    }
}

// Management class for second-level or deeper submenus
class SubMenu: public ui::ListBoxItem
{
public:
    explicit SubMenu(Window* pWindow):
        ListBoxItem(pWindow)
    {
        // Default width and height are both set to auto
        SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
        SetFixedWidth(UiFixedInt::MakeAuto(), false, false);
    }
};

ui::Control* Menu::CreateControl(const std::string& pstrClass)
{
    if (pstrClass == DUI_CTR_MENU_ITEM){
        return new MenuItem(this);
    }
    else if (pstrClass == DUI_CTR_SUB_MENU) {
        return new SubMenu(this);
    }
    else if (pstrClass == DUI_CTR_MENU_LISTBOX) {
        return new MenuListBox(this);
    }
    return nullptr;
}

bool Menu::Receive(ContextMenuParam param)
{
    switch (param.wParam)
    {
    case MenuCloseType::eMenuCloseAll:
        CloseMenu();
        break;
        case MenuCloseType::eMenuCloseThis:
        {
            Window* pParentWindow = GetParentWindow();
            while (pParentWindow != nullptr) {
                if (param.pWindow.get() == pParentWindow) {
                    CloseMenu();
                    break;
                }
                pParentWindow = pParentWindow->GetParentWindow();
            }
        }
        break;
    default:
        break;
    }

    return true;
}

Menu::Menu(Window* pParentWindow, Control* pRelatedControl, MenuBar* pMenuBar):
    m_pParentWindow(pParentWindow),
    m_pRelatedControl(pRelatedControl),
    m_pMenuBar(pMenuBar),
    m_menuPoint({ 0, 0 }),
    m_popupPosType(MenuPopupPosType::RIGHT_TOP),
    m_noFocus(false),
    m_pOwner(nullptr),
    m_pOwnerFlag(),
    m_pListBox(nullptr)
{
    m_skinFolder = std::string(DUI_PUBLIC_RES_DIR) + std::string("/menu/");
    m_submenuXml = std::string("submenu.xml");
    m_submenuNodeName = std::string("submenu");
}

Menu::~Menu()
{
    if (m_pFadeInPlayer != nullptr) {
        m_pFadeInPlayer->Stop();
        m_pFadeInPlayer.reset();
    }
    // If the menu item still references this window, clear that association to avoid the item holding a destroyed submenu window pointer
    if ((m_pOwner != nullptr) && !m_pOwnerFlag.expired() && (m_pOwner->m_pSubWindow == this)) {
        m_pOwner->m_pSubWindow = nullptr;
    }
    m_pOwner = nullptr;
    m_pOwnerFlag.reset();
    // Unregister from the Menu Observer; in scenarios such as window creation failure, OnCloseWindow is not triggered,
    // and if not unregistered here, the global Observer would retain pointers to freed objects
    RemoveObserver();
}

void Menu::CloseAllMenus()
{
    ContextMenuParam param;
    param.pWindow = nullptr;
    param.wParam = MenuCloseType::eMenuCloseAll;
    GetMenuObserver().RBroadcast(param);
}

void Menu::CloseMenusIfHostWindowMoved(WindowBase* pHostWindow)
{
    if (pHostWindow == nullptr) {
        return;
    }
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pMenu = dynamic_cast<Menu*>(pReceiver);
        if ((pMenu != nullptr) && (pMenu->GetParentWindow() == pHostWindow)) {
            CloseAllMenus();
            break;
        }
        pReceiver = iterator.next();
    }
}

void Menu::CloseSubmenusOutsidePointer()
{
    std::vector<Menu*> openMenus;
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pMenu = dynamic_cast<Menu*>(pReceiver);
        if ((pMenu != nullptr) && pMenu->IsWindow() && pMenu->IsWindowVisible()) {
            openMenus.push_back(pMenu);
        }
        pReceiver = iterator.next();
    }
    if (openMenus.empty()) {
        return;
    }
    UiPoint pt;
    openMenus.front()->GetCursorPos(pt);

    auto isDescendant = [](Menu* ancestor, Menu* child) -> bool {
        Menu* cur = child;
        while ((cur != nullptr) && (cur->m_pOwner != nullptr)) {
            Menu* parentMenu = dynamic_cast<Menu*>(cur->m_pOwner->GetWindow());
            if (parentMenu == nullptr) {
                return false;
            }
            if (parentMenu == ancestor) {
                return true;
            }
            cur = parentMenu;
        }
        return false;
    };

    for (Menu* menu : openMenus) {
        if ((menu == nullptr) || (menu->m_pOwner == nullptr)) {
            // Only submenus close when the mouse leaves; top-level menus stay open
            continue;
        }

        bool bKeepOpen = false;

        // Keep open while the mouse is over the submenu window itself
        UiRect rcSub;
        menu->GetWindowRect(rcSub);
        if (rcSub.ContainsPt(pt)) {
            bKeepOpen = true;
        }

        // Keep open while the mouse is still over the owning menu item, allowing movement from the parent item across the gap into the submenu
        if (!bKeepOpen) {
            UiRect rcParentItem = menu->m_pOwner->GetPos();
            Window* pOwnerWnd = menu->m_pOwner->GetWindow();
            if (pOwnerWnd != nullptr) {
                pOwnerWnd->ClientToScreen(rcParentItem);
                if (rcParentItem.ContainsPt(pt)) {
                    bKeepOpen = true;
                }
            }
        }

        // Keep all ancestor menus of descendant submenus open, allowing continued movement into the next level
        if (!bKeepOpen) {
            for (Menu* other : openMenus) {
                if ((other == nullptr) || (other == menu) || (other->m_pOwner == nullptr)) {
                    continue;
                }
                UiRect rcOther;
                other->GetWindowRect(rcOther);
                if (rcOther.ContainsPt(pt) && isDescendant(menu, other)) {
                    bKeepOpen = true;
                    break;
                }
            }
        }

        if (!bKeepOpen) {
            menu->CloseMenu();
        }
    }
}

bool Menu::IsOpenMenuWindow(void* pNativeWindow)
{
    if (pNativeWindow == nullptr) {
        return false;
    }
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pMenu = dynamic_cast<Menu*>(pReceiver);
        if (pMenu != nullptr) {
#if defined(DUI_BUILD_FOR_MACOS)
            // NSEvent.window is an NSWindow, while GetWindowHandle() is the NSView used for rendering
            if ((pMenu->NativeWnd() != nullptr) && (pMenu->NativeWnd()->GetNSWindow() == pNativeWindow)) {
#else
            if (pMenu->GetWindowHandle() == pNativeWindow) {
#endif
                return true;
            }
        }
        pReceiver = iterator.next();
    }
    return false;
}

void Menu::CloseSubmenus()
{
    std::vector<Menu*> menus;
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pMenu = dynamic_cast<Menu*>(pReceiver);
        if ((pMenu != nullptr) && (pMenu->m_pOwner != nullptr)) {
            menus.push_back(pMenu);
        }
        pReceiver = iterator.next();
    }
    for (Menu* pMenu : menus) {
        pMenu->CloseMenu();
    }
}

void Menu::SetSkinFolder(const std::string& skinFolder)
{
    m_skinFolder = skinFolder;
}

void Menu::SetSubMenuXml(const std::string& submenuXml, const std::string& submenuNodeName)
{
    m_submenuXml = submenuXml;
    m_submenuNodeName = submenuNodeName;
}

void Menu::ShowMenu(const std::string& xml, const UiPoint& point, MenuPopupPosType popupPosType, bool noFocus, MenuItem* pOwner)
{
    m_menuPoint = point;
    m_popupPosType = popupPosType;

    m_xml = xml;
    m_noFocus = noFocus;
    m_pOwner = pOwner;
    m_pOwnerFlag = (pOwner != nullptr) ? pOwner->GetWeakFlag() : std::weak_ptr<WeakFlag>();

    Menu::GetMenuObserver().AddReceiver(this);
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUP;
    createWndParam.m_dwExStyle = kWS_EX_TOPMOST;
    if (m_pParentWindow == nullptr) {
        // When the parent window is empty, set the ToolWindow attribute to avoid appearing in the status bar
        createWndParam.m_dwExStyle |= kWS_EX_TOOLWINDOW;
    }
    // Compute the initial position when creating the window: first estimate the target position from the popup alignment, then create the window directly at the target position.
    // On macOS (Cocoa), showing a window may first place it at the "creation position" and then apply later positioning;
    // if the creation position is not the target position, one frame is displayed at the wrong position before jumping to the correct position, causing visible jitter.
    // Notes:
    //  1. The creation position of a submenu is already precomputed by the parent menu from the submenu anchor (point); only top-level menus are precomputed here;
    //  2. Menu XML generally does not need a size attribute; when the window size cannot be estimated (0), position is computed from the anchor and shadow margins,
    //     size-dependent offsets and smart snapping are skipped, and the position is corrected from the actual size before the window is shown.
    UiPoint ptInitPos = point;
    if (m_pOwner == nullptr) {
        UiSize szInitWindow;
        UiPadding rcInitShadow;
        GetPrefetchWindowSize(szInitWindow, rcInitShadow);

        // Coordinate conversion uniformly uses the parent window's DPI: the menu and parent window are necessarily on the same monitor,
        // and using the parent window as the reference avoids coordinate drift caused by mismatched DPI state between the two windows
        const DpiManager& dpi = (m_pParentWindow != nullptr) ? m_pParentWindow->Dpi() : Dpi();
        UiRect rcWork;
        if (GetMonitorWorkRect(point, rcWork) && !rcWork.IsEmpty()) {
            dpi.WindowSizeToClientSize(rcWork);
            UiPoint ptAnchor(point);
            dpi.WindowSizeToClientSize(ptAnchor);
            UiRect rcInitWnd = CalcMenuWindowRect(szInitWindow, rcInitShadow, rcWork, ptAnchor);
            dpi.ClientSizeToWindowSize(rcInitWnd);
            ptInitPos = UiPoint(rcInitWnd.left, rcInitWnd.top);
        }
    }
    createWndParam.m_nX = ptInitPos.x;
    createWndParam.m_nY = ptInitPos.y;
    CreateWnd(m_pParentWindow, createWndParam);

    // Menu fade-in animation: set Alpha to 0 before showing, then animate to fully opaque when shown
    PopupAnimation::PlayFadeIn(this, m_pFadeInPlayer);

    if (m_pMenuBar != nullptr) {
        // If shown in a MenuBar, set padding.top to 0 so the top shadow does not interfere with hover menu switching
        UiPadding rcShadowCorner = GetShadowCorner();
        rcShadowCorner.top = 0;
        SetShadowCorner(rcShadowCorner);
    }
    
    bool bShown = false;
    if (m_pOwner) {
        bShown = ResizeSubMenu();
    }
    else {
        bShown = ResizeMenu();
    }
    if (!bShown) {
        if (noFocus) {
            ShowWindow(kSW_SHOW_NA);
        }
        else {
            ShowWindow(kSW_SHOW_NORMAL);
        }
    }
    KeepParentActive();
    // Correct menu item widths to keep them consistent
    UpdateWindow();
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    if (pLayoutListBox != nullptr) {
        std::vector<MenuItem*> allMenuItems;
        const size_t nItemCount = pLayoutListBox->GetItemCount();
        for (size_t i = 0; i < nItemCount; ++i) {
            MenuItem* pMenuItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(i));
            if (pMenuItem != nullptr) {
                allMenuItems.push_back(pMenuItem);
            }
        }
        int32_t nMaxWidth = 0;
        for (auto pMenuItem : allMenuItems) {
            if (pMenuItem == nullptr) {
                continue;
            }
            if (pMenuItem->GetFixedWidth().IsInt32()) {
                nMaxWidth = std::max(nMaxWidth, pMenuItem->GetFixedWidth().GetInt32());
            }
            else if (pMenuItem->GetFixedWidth().IsAuto()) {
                nMaxWidth = std::max(nMaxWidth, pMenuItem->GetWidth());
            }
        }
        if (nMaxWidth > 0) {
            for (auto pMenuItem : allMenuItems) {
                if (pMenuItem == nullptr) {
                    continue;
                }
                if (pMenuItem->GetFixedWidth().IsAuto() || pMenuItem->GetFixedWidth().IsInt32()) {
                    pMenuItem->SetFixedWidth(UiFixedInt(nMaxWidth), true, false);
                }
            }
        }        
    }

    // Start global detection for "close menu when clicking outside it" as a fallback for focus-loss closing
    // (only needs to be started once per process; stops automatically when all menus are closed)
    StartOutsideClickCheck();
}

void Menu::CloseMenu()
{
    // Close immediately to avoid interfering with consecutive operations
    CloseWnd();
}

void Menu::DetachOwner()
{
    if (m_pOwner == nullptr) {
        m_pOwnerFlag.reset();
        return;
    }
    if (m_pOwnerFlag.expired()) {
        // The menu item may already be destroyed: asynchronous window destruction order may differ from the window hosting the menu item,
        // so do not access the menu item or its child controls, or freed memory would be written
        m_pOwner = nullptr;
        m_pOwnerFlag.reset();
        return;
    }
    if (m_pOwner->m_pSubWindow != this) {
        // The menu item is already associated with a new submenu window (this window is a late-closing old window):
        // do not touch shared controls, to avoid corrupting the new submenu window's layout
        m_pOwner = nullptr;
        m_pOwnerFlag.reset();
        return;
    }
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    if (pLayoutListBox != nullptr) {
        pLayoutListBox->SelectItem(Box::InvalidIndex, false, false);
    }

    // Detach nodes that will be added to the Layout in OnInitWindow
    std::vector<Control*> submenuControls;
    MenuItem::GetAllSubMenuControls(m_pOwner, submenuControls);
    for (auto pItem : submenuControls) {
        if (pItem != nullptr) {
            pItem->SetWindow(nullptr);
            pItem->SetParent(nullptr);
        }
    }

    if (pLayoutListBox != nullptr) {
        pLayoutListBox->RemoveAllItems();
    }
    m_pOwner->m_pSubWindow = nullptr;
    m_pOwner->Invalidate();
    m_pOwner = nullptr;
    m_pOwnerFlag.reset();
}

void Menu::DetachSubMenuWnds()
{
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    if (pLayoutListBox == nullptr) {
        return;
    }
    // Collect all menu items of this menu (including items nested in SubMenu nodes)
    std::vector<MenuItem*> menuItems;
    const size_t nItemCount = pLayoutListBox->GetItemCount();
    for (size_t i = 0; i < nItemCount; ++i) {
        Control* pControl = pLayoutListBox->GetItemAt(i);
        MenuItem* pMenuItem = dynamic_cast<MenuItem*>(pControl);
        if (pMenuItem != nullptr) {
            menuItems.push_back(pMenuItem);
            std::vector<MenuItem*> subMenuItems;
            MenuItem::GetAllSubMenuItem(pMenuItem, subMenuItems);
            for (auto pSubMenuItem : subMenuItems) {
                if (pSubMenuItem != nullptr) {
                    menuItems.push_back(pSubMenuItem);
                }
            }
            continue;
        }
        // Menu items may also be located in a SubMenu container
        SubMenu* pSubMenu = dynamic_cast<SubMenu*>(pControl);
        if (pSubMenu != nullptr) {
            const size_t nSubItemCount = pSubMenu->GetItemCount();
            for (size_t j = 0; j < nSubItemCount; ++j) {
                MenuItem* pSubMenuItem = dynamic_cast<MenuItem*>(pSubMenu->GetItemAt(j));
                if (pSubMenuItem != nullptr) {
                    menuItems.push_back(pSubMenuItem);
                }
            }
        }
    }
    // Disconnect submenu windows from menu items first, then close the submenu windows:
    // submenu window destruction is asynchronous and may occur after this menu's control tree is freed; disconnecting early prevents them from accessing freed menu items
    for (auto pMenuItem : menuItems) {
        if (pMenuItem == nullptr) {
            continue;
        }
        Menu* pSubWindow = pMenuItem->m_pSubWindow;
        if (pSubWindow == nullptr) {
            continue;
        }
        // Detach the submenu's references to menu items and shared controls (this menu's control tree is still valid at this point)
        pSubWindow->DetachOwner();
        if (pMenuItem->m_pSubWindow == pSubWindow) {
            // Fallback cleanup here if DetachOwner did not clear the association (abnormal scenario)
            pMenuItem->m_pSubWindow = nullptr;
        }
        pSubWindow->CloseMenu();
    }
}

std::string Menu::GetSkinFolder()
{
    return m_skinFolder.c_str();
}

std::string Menu::GetSkinFile() 
{
    return m_xml.c_str();
}

bool Menu::OnShadowAreaMouseDown(const UiPoint& /*pt*/)
{
    // Clicking the menu's self-drawn shadow area is treated as clicking outside the menu: close the entire menu tree.
    // Return true so the window consumes the mouse message, preventing the click from passing through to the window behind and changing the foreground window
    CloseMenuTree();
    return true;
}

void Menu::CloseMenuTree()
{
    // 1. Close all submenus
    ContextMenuParam param;
    param.pWindow = this;
    param.wParam = MenuCloseType::eMenuCloseThis;
    GetMenuObserver().RBroadcast(param);

    // 2. Close itself
    CloseMenu();

    // 3. Close all parent menus (parent menus do not receive this focus-loss message and must be closed explicitly)
    WindowBase* pParentWindow = GetParentWindow();
    while (pParentWindow != nullptr) {
        Menu* pParentMenu = dynamic_cast<Menu*>(pParentWindow);
        if (pParentMenu == nullptr) {
            break;
        }
        pParentMenu->CloseMenu();
        pParentWindow = pParentMenu->GetParentWindow();
    }
}

void Menu::StartOutsideClickCheck()
{
    TMenuOutsideCheckState& state = GetMenuOutsideCheckState();
    if (state.nTaskId != 0) {
        // Already detecting
        return;
    }
    // Use the current mouse button state as the initial value to avoid misclassifying the click that opened the menu as a "click outside the menu"
    // (for example, menu bar menus open on mouse press)
    state.bPointerDownLast = IsMouseButtonDownAny();
    state.nTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        []() { Menu::OnOutsideClickCheckTick(); },
        kMenuOutsideCheckIntervalMs);
}

void Menu::OnOutsideClickCheckTick()
{
    TMenuOutsideCheckState& state = GetMenuOutsideCheckState();
    if (state.nTaskId == 0) {
        // Detection has stopped
        return;
    }
    state.nTaskId = 0;

    // Collect currently open menu windows
    std::vector<Menu*> menuList;
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pMenu = dynamic_cast<Menu*>(pReceiver);
        if ((pMenu != nullptr) && pMenu->IsWindow() && pMenu->IsWindowVisible()) {
            menuList.push_back(pMenu);
        }
        pReceiver = iterator.next();
    }
    if (menuList.empty()) {
        // All menus are closed; stop detection
        state.bPointerDownLast = false;
        return;
    }

    // Detect the mouse press edge
    const bool bPointerDown = IsMouseButtonDownAny();
    const bool bPointerPressed = bPointerDown && !state.bPointerDownLast;
    state.bPointerDownLast = bPointerDown;
    if (bPointerPressed) {
        // Get the cursor position (screen coordinates, same coordinate system as GetWindowRect)
        UiPoint ptCursor;
        menuList[0]->GetCursorPos(ptCursor);

        // Determine whether the click position falls inside any menu window (including its shadow area)
        bool bInMenuWindow = false;
        for (Menu* pMenu : menuList) {
            UiRect rcWindow;
            pMenu->GetWindowRect(rcWindow);
            if (!rcWindow.IsEmpty() && rcWindow.ContainsPt(ptCursor)) {
                bInMenuWindow = true;
                break;
            }
        }
        if (!bInMenuWindow) {
            // The click falls outside all menu windows: close all menus.
            // This is the fallback for "close menu when clicking outside it": when the menu window did not receive focus (noFocus),
            // the focus change was not perceived by the menu (activation failed), or the click was consumed by another window/native child window,
            // the menu can still be closed by detecting where the mouse was pressed
            ContextMenuParam param;
            param.pWindow = nullptr;
            param.wParam = MenuCloseType::eMenuCloseAll;
            GetMenuObserver().RBroadcast(param);
        }
    }

    // Continue to the next detection round
    state.nTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        []() { Menu::OnOutsideClickCheckTick(); },
        kMenuOutsideCheckIntervalMs);
}

bool Menu::IsPtInBlankArea(const UiPoint& pt) const
{
    // A click inside a menu window that hits no control is uniformly treated as "clicking outside the menu":
    // self-drawn shadow margin detection may have dead zones due to DPI, edge snapping, or mismatches between root margins and layout;
    // here we no longer rely on shadow margins, avoiding the problem that clicking blank menu space fails to close the menu
    UiRect rcClient;
    GetClientRect(rcClient);
    if (rcClient.IsEmpty() || !rcClient.ContainsPt(pt)) {
        return false;
    }
    return FindControl(pt) == nullptr;
}

LRESULT Menu::OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled)
{
    LRESULT lResult = BaseClass::OnKillFocusMsg(pSetFocusWindow, nativeMsg, bHandled);
    bHandled = true;

    // When the current menu window is closing (e.g. the mouse moved to a sibling menu item, the submenu is closing and being destroyed),
    // focus loss caused by window destruction must not propagate to parent menus:
    // when a submenu is destroyed, the system transfers focus to another window (possibly the parent menu, main window, or an empty window);
    // if treated as "focus moved outside the menu tree", the parent menu or even the root menu would close together
    if (IsClosingWnd()) {
        return lResult;
    }

    // When focus moves within the same menu tree (switching between parent and child menus), do not close the menu;
    // Note: the decision must be based on the "menu tree", not merely whether the new focus window is a menu window,
    // otherwise when another window or another menu pops up, this menu would mistakenly think focus was only passed to its own submenu and stay open
    if ((pSetFocusWindow != nullptr) && (GetRootMenu(pSetFocusWindow) == GetRootMenu(this))) {
        return lResult;
    }

    // Focus moved outside the menu tree: close the entire menu tree
    CloseMenuTree();
    return lResult;
}

LRESULT Menu::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    if (vkCode == kVK_ESCAPE) {
        bHandled = true;
        if ((m_pOwner == nullptr) && (m_pMenuBar != nullptr)) {
            // Notify the menu bar to return keyboard focus to the corresponding top-level menu button
            m_pMenuBar->OnMenuKeyDownMsg(this, vkCode, modifierKey);
        }
        CloseMenu();
    }
    else if (vkCode == kVK_LEFT) {
        if (m_pOwner != nullptr) {
            // Close the submenu
            bHandled = true;
            CloseMenu();
        }
        else {
            // Intercept the event and notify the MenuBar
            bHandled = true;
            if (m_pMenuBar != nullptr) {
                m_pMenuBar->OnMenuKeyDownMsg(this, vkCode, modifierKey);
            }
        }
    }
    else if (vkCode == kVK_RIGHT) {        
        ListBox* pLayoutListBox = Menu::GetLayoutListBox();
        if (pLayoutListBox != nullptr) {
            size_t index = pLayoutListBox->GetCurSel();
            MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(index));
            if (pItem != nullptr) {
                if (pItem->CheckSubMenuItem()) {
                    // Expanded the submenu
                    bHandled = true;
                }
            }
        }
        if (!bHandled) {
            // Intercept the event and notify the MenuBar
            bHandled = true;
            if (m_pMenuBar != nullptr) {
                m_pMenuBar->OnMenuKeyDownMsg(this, vkCode, modifierKey);
            }
        }
    }
    else if (vkCode == kVK_RETURN || vkCode == kVK_SPACE) {
        bHandled = true;
        ListBox* pLayoutListBox = Menu::GetLayoutListBox();
        if (pLayoutListBox != nullptr) {
            size_t index = pLayoutListBox->GetCurSel();
            MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(index));
            if (pItem != nullptr) {
                if (!pItem->CheckSubMenuItem()) {
                    // On Enter, activate the currently selected menu item
                    pItem->Activate(nullptr);
                    // eMenuCloseAll does not use pWindow;
                    // and Activate() may trigger application callbacks (even destroying the current menu window),
                    // so do not capture this here to avoid a dangling pointer
                    ContextMenuParam param;
                    param.pWindow = nullptr;
                    param.wParam = MenuCloseType::eMenuCloseAll;
                    Menu::GetMenuObserver().RBroadcast(param);
                }
            }
        }
    }
    else if (vkCode == kVK_DOWN || vkCode == kVK_UP) {
        bHandled = true;
        // Support Up/Down keys to switch the current menu item
        ListBox* pLayoutListBox = Menu::GetLayoutListBox();
        if ((pLayoutListBox != nullptr) && (pLayoutListBox->GetItemCount() > 0)) {
            // Select the currently hot menu item by default to support keyboard operation
            size_t nCurSel = pLayoutListBox->GetCurSel();
            if (!Box::IsValidItemIndex(nCurSel)) {
                bool bFoundItem = false;
                for (size_t nIndex = 0; nIndex < pLayoutListBox->GetItemCount(); ++nIndex) {
                    MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(nIndex));
                    if ((pItem != nullptr) && pItem->IsVisible() && pItem->IsEnabled()) {
                        if (pItem->GetState() == ControlStateType::kControlStateHovered) {
                            pLayoutListBox->SelectItem(nIndex, false, false);
                            bFoundItem = true;
                            break;
                        }
                    }
                }
                if (!bFoundItem) {
                    // If no item in Hovered state is found
                    if (vkCode == kVK_DOWN) {
                        // Select the first
                        for (size_t nIndex = 0; nIndex < pLayoutListBox->GetItemCount(); ++nIndex) {
                            MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(nIndex));
                            if ((pItem != nullptr) && pItem->IsVisible() && pItem->IsEnabled()) {
                                pLayoutListBox->SelectItem(nIndex, false, false);
                                break;
                            }
                        }
                    }
                    else {
                        // Select the last
                        int32_t nIndex = (int32_t)pLayoutListBox->GetItemCount() - 1;
                        for (; nIndex >= 0; --nIndex) {
                            MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(nIndex));
                            if ((pItem != nullptr) && pItem->IsVisible() && pItem->IsEnabled()) {
                                pLayoutListBox->SelectItem(nIndex, false, false);
                                break;
                            }
                        }
                    }
                }
            }
            else {
                // Control selecting the next menu item
                size_t nStartItemIndex = 0;
                std::vector<size_t> validMenuItemIndexList;
                for (size_t nIndex = 0; nIndex < pLayoutListBox->GetItemCount(); ++nIndex) {
                    MenuItem* pItem = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(nIndex));
                    if ((pItem != nullptr) && pItem->IsVisible() && pItem->IsEnabled()) {                        
                        if (nCurSel == nIndex) {
                            nStartItemIndex = validMenuItemIndexList.size();
                        }
                        validMenuItemIndexList.push_back(nIndex);
                    }
                }

                if (vkCode == kVK_DOWN) {
                    size_t nNextMenuItemIndex = nStartItemIndex + 1;
                    if (nNextMenuItemIndex >= validMenuItemIndexList.size()) {
                        nNextMenuItemIndex = 0;
                    }
                    if (nNextMenuItemIndex < validMenuItemIndexList.size()) {
                        pLayoutListBox->SelectItem(validMenuItemIndexList[nNextMenuItemIndex], false, false);
                    }
                }
                else {
                    size_t nNextMenuItemIndex = nStartItemIndex - 1;
                    if (nStartItemIndex == 0) {
                        nNextMenuItemIndex = validMenuItemIndexList.size() - 1;
                    }
                    if (nNextMenuItemIndex >= validMenuItemIndexList.size()) {
                        nNextMenuItemIndex = 0;
                    }
                    if (nNextMenuItemIndex < validMenuItemIndexList.size()) {
                        pLayoutListBox->SelectItem(validMenuItemIndexList[nNextMenuItemIndex], false, false);
                    }
                }
            }
        }
    }
    if (bHandled) {
        // Already handled
        return 0;
    }
    else {
        return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
    }
}

LRESULT Menu::OnContextMenuMsg(const UiPoint& /*pt*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = true;
    return 0;
}

LRESULT Menu::OnMouseRButtonDownMsg(const UiPoint& /*pt*/, uint32_t /*modifierKey*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = true;
    return 0;
}

LRESULT Menu::OnMouseRButtonUpMsg(const UiPoint& /*pt*/, uint32_t /*modifierKey*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = true;
    return 0;
}

LRESULT Menu::OnMouseRButtonDbClickMsg(const UiPoint& /*pt*/, uint32_t /*modifierKey*/, const NativeMsg& /*nativeMsg*/, bool& bHandled)
{
    bHandled = true;
    return 0;
}

void Menu::GetPrefetchWindowSize(UiSize& szWindow, UiPadding& rcShadow)
{
    szWindow.Clear();
    rcShadow.Clear();

    // Parse window XML attributes (results are cached inside the window and reused in CreateWnd, not parsed repeatedly)
    WindowCreateAttributes createAttributes;
    GetCreateWindowAttributes(createAttributes);

    // The window is not created yet; coordinate conversion uses the parent window's DPI
    const DpiManager& dpi = (m_pParentWindow != nullptr) ? m_pParentWindow->Dpi() : Dpi();

    // Shadow margin is in DIP and must be converted to layout coordinates
    rcShadow = createAttributes.m_rcShadowCorner;
    dpi.ScalePadding(rcShadow);

    // Menu XML generally does not set a size attribute, so the window size is optional:
    // when unavailable, return (0,0) to indicate unknown size so the caller skips size-related calculations
    if ((createAttributes.m_szInitSize.cx > 0) && (createAttributes.m_szInitSize.cy > 0)) {
        // Window size (including shadow area) is in window coordinates and must be converted to layout coordinates
        szWindow = createAttributes.m_szInitSize;
        dpi.WindowSizeToClientSize(szWindow);
    }
}

UiRect Menu::CalcMenuWindowRect(const UiSize& szMenuWindow, const UiPadding& rcShadowCorner,
                                const UiRect& rcWork, const UiPoint& ptAnchor) const
{
    // Window size may be unknown (0 when menu XML defines no size): position can only be estimated from the anchor and shadow margins;
    // size-dependent offsets (right/bottom alignment) and smart snapping must be skipped to avoid invalid positions
    const bool bWidthKnown = szMenuWindow.cx > 0;
    const bool bHeightKnown = szMenuWindow.cy > 0;

    UiSize szMenuClient = szMenuWindow;
    szMenuClient.cx -= rcShadowCorner.left + rcShadowCorner.right;
    szMenuClient.cy -= rcShadowCorner.top + rcShadowCorner.bottom; // Remove the shadow area here, i.e. the user's visually effective area

    UiPoint point(ptAnchor);  // Note: there is a bug here: because the point is within the window, it directly triggers mouseenter and brings up the submenu, so offset by 1 pixel
    if (static_cast<int>(m_popupPosType) & static_cast<int>(eMenuAlignment_Right)) {
        if (bWidthKnown) {
            point.x += -szMenuWindow.cx + rcShadowCorner.right + rcShadowCorner.left;
            point.x -= 1;
        }
    }
    else if (static_cast<int>(m_popupPosType) & static_cast<int>(eMenuAlignment_Left)) {
        point.x += 1;
    }
    if (static_cast<int>(m_popupPosType) & static_cast<int>(eMenuAlignment_Bottom)) {
        if (bHeightKnown) {
            point.y += -szMenuWindow.cy + rcShadowCorner.bottom + rcShadowCorner.top;
            point.y += 1;
        }
    }
    else if (static_cast<int>(m_popupPosType) & static_cast<int>(eMenuAlignment_Top)) {
        point.y += 1;
    }
    if (static_cast<int>(m_popupPosType) & static_cast<int>(eMenuAlignment_Intelligent)) {
        if (bWidthKnown) {
            if (point.x < rcWork.left) {
                point.x = rcWork.left;
            }
            else if (point.x + szMenuClient.cx > rcWork.right) {
                point.x = rcWork.right - szMenuClient.cx;
            }
        }
        if (bHeightKnown) {
            if (point.y < rcWork.top) {
                point.y = rcWork.top;
            }
            else if (point.y + szMenuClient.cy > rcWork.bottom) {
                point.y = rcWork.bottom - szMenuClient.cy;
            }
        }
    }

    const int32_t x = point.x - rcShadowCorner.left;
    const int32_t y = point.y - rcShadowCorner.top;
    return UiRect(x, y, x + szMenuWindow.cx, y + szMenuWindow.cy);
}

UiRect Menu::CalcSubMenuWindowRect(const UiSize& szSubMenuWindow, const UiPadding& rcCorner,
                                   const UiRect& rcWork, const DpiManager& dpi) const
{
    ASSERT(m_pOwner != nullptr);
    if (m_pOwner == nullptr) {
        return UiRect();
    }
    Window* pOwnerWindow = m_pOwner->GetWindow();
    if (pOwnerWindow == nullptr) {
        return UiRect();
    }

    // Position the popup window in absolute space
    UiRect rcOwner = m_pOwner->GetPos();
    UiRect rc = rcOwner;

    UiRect rcWindow;
    pOwnerWindow->GetWindowRect(rcWindow);
    dpi.WindowSizeToClientSize(rcWindow);

    int32_t cxFixed = szSubMenuWindow.cx - rcCorner.left - rcCorner.right;
    int32_t cyFixed = szSubMenuWindow.cy - rcCorner.top - rcCorner.bottom;
    if (cxFixed < 0) {
        cxFixed = 0;
    }
    if (cyFixed < 0) {
        cyFixed = 0;
    }
    if (szSubMenuWindow.cx < (rcCorner.left + rcCorner.right)) {
        // Window size has not taken effect yet; need to estimate
        Box* pRoot = GetRoot();
        if (pRoot != nullptr) {
            UiSize maxSize(999999, 999999);
            UiEstSize estSize = pRoot->EstimateSize(maxSize);
            if (!estSize.cx.IsStretch() && !estSize.cy.IsStretch()) {
                UiSize needSize = MakeSize(estSize);
                if (needSize.cx < pRoot->GetMinWidth()) {
                    needSize.cx = pRoot->GetMinWidth();
                }
                if (needSize.cx > pRoot->GetMaxWidth()) {
                    needSize.cx = pRoot->GetMaxWidth();
                }
                if (needSize.cy < pRoot->GetMinHeight()) {
                    needSize.cy = pRoot->GetMinHeight();
                }
                if (needSize.cy > pRoot->GetMaxHeight()) {
                    needSize.cy = pRoot->GetMaxHeight();
                }
                cxFixed = needSize.cx - rcCorner.left - rcCorner.right;
                cyFixed = needSize.cy - rcCorner.top - rcCorner.bottom;
            }
        }
    }

    // Remove shadow
    rcWindow.Deflate(rcCorner);

    pOwnerWindow->ClientToScreen(rc);
    dpi.WindowSizeToClientSize(rc);

    rc.left = rcWindow.right;
    rc.right = rc.left + cxFixed;
    rc.bottom = rc.top + cyFixed;

    bool bReachBottom = false;
    bool bReachRight = false;

    UiRect rcPreWindow;
    ContextMenuObserver::Iterator<bool, ContextMenuParam> iterator(GetMenuObserver());
    ReceiverImplBase<bool, ContextMenuParam>* pReceiver = iterator.next();
    while (pReceiver != nullptr) {
        Menu* pContextMenu = dynamic_cast<Menu*>(pReceiver);
        if (pContextMenu != nullptr) {
            pContextMenu->GetWindowRect(rcPreWindow);  // The shadow must be subtracted
            dpi.WindowSizeToClientSize(rcPreWindow);

            bReachRight = (rcPreWindow.left + rcCorner.left) >= rcWindow.right;
            bReachBottom = (rcPreWindow.top + rcCorner.top) >= rcWindow.bottom;
            if (pContextMenu->GetWindowHandle() == pOwnerWindow->GetWindowHandle()
                || bReachBottom || bReachRight) {
                break;
            }
        }
        pReceiver = iterator.next();
    }
    if (bReachBottom) {
        rc.bottom = rcWindow.top;
        rc.top = rc.bottom - cyFixed;
    }

    if (bReachRight) {
        rc.right = rcWindow.left;
        rc.left = rc.right - cxFixed;
    }

    if (rc.bottom > rcWork.bottom) {
        rc.bottom = rc.top;
        rc.top = rc.bottom - cyFixed;
    }

    // Insufficient space to show on the right; flip to show on the left.
    // Note: on Linux (Wayland), a submenu window is a child popup (xdg_popup) of the parent menu window;
    // popup window coordinates are offsets relative to the parent window, and the compositor (Mutter) requires the popup to be within the parent window;
    // negative horizontal offsets are clamped back near 0. Therefore, in this case the submenu cannot be shown to the left of the parent menu
    // and will overlap the parent menu (a Wayland platform limitation that cannot be avoided by adjusting coordinates).
    if (rc.right > rcWork.right) {
        rc.right = rcWindow.left;
        rc.left = rc.right - cxFixed;
    }

    if (rc.top < rcWork.top) {
        rc.top = rcOwner.top;
        rc.bottom = rc.top + cyFixed;
    }

    if (rc.left < rcWork.left) {
        rc.left = rcWindow.right;
        rc.right = rc.left + cxFixed;
    }

    const int32_t nNewWidth = rc.Width() + rcCorner.left + rcCorner.right;
    const int32_t nNewHeight = rc.Height() + rcCorner.top + rcCorner.bottom;
    const int32_t x = rc.left - rcCorner.left;
    const int32_t y = rc.top - rcCorner.top;
    return UiRect(x, y, x + nNewWidth, y + nNewHeight);
}

bool Menu::ResizeMenu()
{
    ui::Control* pRoot = GetRoot();
    ASSERT(pRoot != nullptr);
    if (pRoot == nullptr) {
        return false;
    }
    // The screen where the click occurs is the primary screen
    ui::UiRect rcWork;
    GetMonitorWorkRect(m_menuPoint, rcWork);
    Dpi().WindowSizeToClientSize(rcWork);
    Dpi().WindowSizeToClientSize(m_menuPoint);

    ui::UiSize szMenuWindow = { rcWork.Width(), rcWork.Height()};
    UiEstSize estSize = pRoot->EstimateSize(szMenuWindow);   // The size returned here includes the shadow size
    if (estSize.cx.IsInt32()) {
        szMenuWindow.cx = estSize.cx.GetInt32();
    }
    if (estSize.cy.IsInt32()) {
        szMenuWindow.cy = estSize.cy.GetInt32();
    }

    UiPadding rcShadowCorner = pRoot->GetPadding(); // Area occupied by the window shadow
    UiRect rcWindow = CalcMenuWindowRect(szMenuWindow, rcShadowCorner, rcWork, m_menuPoint);
    Dpi().ClientSizeToWindowSize(rcWindow);
    Dpi().ClientSizeToWindowSize(m_menuPoint);

    SetWindowPos(InsertAfterWnd(InsertAfterFlag::kHWND_TOPMOST),
                 rcWindow.left, rcWindow.top,
                 rcWindow.Width(), rcWindow.Height(),
                 kSWP_SHOWWINDOW | (m_noFocus ? kSWP_NOACTIVATE : 0));

    if (!m_noFocus) {
        SetWindowForeground();
        ListBox* pLayoutListBox = Menu::GetLayoutListBox();
        SetFocusControl(pLayoutListBox);
    }
    return true;
}

bool Menu::ResizeSubMenu()
{
    ASSERT(m_pOwner != nullptr);
    if (m_pOwner == nullptr) {
        return false;
    }
    ASSERT(m_pOwner->GetWindow() != nullptr);
    if (m_pOwner->GetWindow() == nullptr) {
        return false;
    }

    // Get the current size of the submenu window (including shadow area)
    UiRect rcClient;
    GetClientRect(rcClient);
    const UiSize szSubMenuWindow(rcClient.Width(), rcClient.Height());
    const UiPadding rcCorner = GetCurrentShadowCorner();

    UiRect rcWork;
    GetMonitorWorkRect(m_menuPoint, rcWork);
    Dpi().WindowSizeToClientSize(rcWork);

    // Calculate the display position of the submenu window
    UiRect rcWindow = CalcSubMenuWindowRect(szSubMenuWindow, rcCorner, rcWork, Dpi());
    Dpi().ClientSizeToWindowSize(rcWindow);

    // Adjust window position and show the window, but do not resize it
    SetWindowPos(InsertAfterWnd(InsertAfterFlag::kHWND_TOPMOST),
                 rcWindow.left, rcWindow.top,
                 rcWindow.Width(), rcWindow.Height(),
                 kSWP_SHOWWINDOW | kSWP_NOSIZE | (m_noFocus ? kSWP_NOACTIVATE : 0));

    if (!m_noFocus) {
        SetWindowForeground();
        SetFocusControl(Menu::GetLayoutListBox());
    }
    return true;
}

void Menu::PreInitWindow()
{
    // Must call the base class implementation first
    BaseClass::PreInitWindow();

    ASSERT(m_pListBox == nullptr);
    if (m_pOwner != nullptr) {
        m_pListBox = dynamic_cast<ui::ListBox*>(FindControl(m_submenuNodeName.c_str()));
        ASSERT(m_pListBox != nullptr);
        if (m_pListBox == nullptr) {
            return;
        }
        // Do not let the Child object auto-destroy (it is copied from the owner; resources are shared and the Owner manages its lifetime)
        m_pListBox->SetAutoDestroyChild(false);

        // Get the control to be drawn for the submenu item and add it to the Layout
        std::vector<Control*> submenuControls;
        MenuItem::GetAllSubMenuControls(m_pOwner, submenuControls);
        for (auto pControl : submenuControls) {
            if (pControl != nullptr) {
                m_pListBox->AddItem(pControl);
                continue;
            }
        }
    }
    else {
        m_pListBox = dynamic_cast<ui::ListBox*>(GetRoot());
        if (m_pListBox == nullptr) {
            // Allow an outer shadow layer
            if ((GetRoot() != nullptr) && (GetRoot()->GetItemCount() > 0)) {
                m_pListBox = dynamic_cast<ui::ListBox*>(GetRoot()->GetItemAt(0));
            }
        }
        ASSERT(m_pListBox != nullptr);
    }

    // After the menu is shown, put the associated control into the Push state (asynchronously)
    if (m_pRelatedControl != nullptr) {
        m_pRelatedControl->SetState(kControlStatePressed);
    }
}

Control* Menu::GetRelatedControl() const
{
    return m_pRelatedControl.get();
}

void Menu::RefreshMenuLayout()
{
    if (m_pOwner != nullptr) {
        ResizeSubMenu();
    }
    else {
        ResizeMenu();
    }
}

ListBox* Menu::GetLayoutListBox() const
{
    return m_pListBox.get();
}

void Menu::OnMenuItemActivated(const std::string& menuName, int32_t nMenuLevel,
                               const std::string& itemName, size_t nItemIndex)
{
    Menu* pParentMenu = nullptr;
    if (GetParentWindow() != nullptr) {
        pParentMenu = dynamic_cast<Menu*>(GetParentWindow());
    }
    if (pParentMenu != nullptr) {
        pParentMenu->OnMenuItemActivated(menuName, nMenuLevel + 1, itemName, nItemIndex);
    }
    else {
        // Already a top-level menu
        m_pActiveMenuItem = std::make_unique<ActiveMenuItem>();
        m_pActiveMenuItem->m_itemIndex = nItemIndex;
        m_pActiveMenuItem->m_itemName = itemName;
        m_pActiveMenuItem->m_menuLevel = nMenuLevel;
        m_pActiveMenuItem->m_menuName = menuName;
    }
}

void Menu::AttachMenuItemActivated(MenuItemActivatedEvent callback)
{
    if (callback != nullptr) {
        m_callbackList.push_back(callback);
    }
}

void Menu::ClearMenuItemActivated()
{
    m_callbackList.clear();
}

void Menu::OnFinalMessage()
{
    // Send callback to notify that an item has been selected
    if ((m_pActiveMenuItem != nullptr) && !m_callbackList.empty()) {
        ActiveMenuItem activeData = *m_pActiveMenuItem;
        std::vector<MenuItemActivatedEvent> callbackList(m_callbackList);
        for (MenuItemActivatedEvent callback : callbackList) {
            if (callback) {
                callback(activeData.m_menuName, activeData.m_menuLevel,
                         activeData.m_itemName, activeData.m_itemIndex);
            }
        }
    }
    BaseClass::OnFinalMessage();
}

void Menu::OnPreCloseWindow()
{
    // The window is about to close: before destroying the native handle, detach all submenu windows from menu items and close them,
    // ensuring submenu windows do not outlive this menu's control tree (under SDL window closing is asynchronous and destruction order is uncontrolled)
    DetachSubMenuWnds();
    BaseClass::OnPreCloseWindow();
}

void Menu::OnCloseWindow()
{
    RemoveObserver();
    DetachOwner();

    if (m_pRelatedControl != nullptr) {
        // Restore the associated control's state
        UiPoint pt;
        GetCursorPos(pt);
        m_pRelatedControl->ScreenToClient(pt);
        pt.Offset(m_pRelatedControl->GetScrollOffsetInScrollBox());
        if (m_pRelatedControl->GetRect().ContainsPt(pt)) {
            if (m_pRelatedControl->GetState() != ui::kControlStateHovered) {
                m_pRelatedControl->SetState(ui::kControlStateHovered);
            }            
        }
        else {
            if (m_pRelatedControl->GetState() != ui::kControlStateNormal) {
                m_pRelatedControl->SetState(ui::kControlStateNormal);
            }
        }
    }
    BaseClass::OnCloseWindow();
}

bool Menu::AddMenuItem(MenuItem* pMenuItem)
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    ASSERT(pLayoutListBox != nullptr);
    if (pLayoutListBox != nullptr) {
        return pLayoutListBox->AddItem(pMenuItem);
    }
    return false;
}

bool Menu::AddMenuItemAt(MenuItem* pMenuItem, size_t iIndex)
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    ASSERT(pLayoutListBox != nullptr);
    if (pLayoutListBox == nullptr) {
        return false;
    }
    
    size_t itemIndex = 0;
    MenuItem* pElementUI = nullptr;
    const size_t count = pLayoutListBox->GetItemCount();
    for (size_t i = 0; i < count; ++i) {
        Control* pControl = pLayoutListBox->GetItemAt(i);
        pElementUI = dynamic_cast<MenuItem*>(pControl);
        if (pElementUI != nullptr) {
            if (itemIndex == iIndex) {
                return pLayoutListBox->AddItemAt(pMenuItem, i);
            }
            ++itemIndex;
        }
        pElementUI = nullptr;
    }
    return false;
}

bool Menu::RemoveMenuItem(MenuItem* pMenuItem)
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    ASSERT(pLayoutListBox != nullptr);
    MenuItem* pElementUI = nullptr;
    if (pLayoutListBox != nullptr) {
        const size_t count = pLayoutListBox->GetItemCount();
        for (size_t i = 0; i < count; ++i) {
            pElementUI = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(i));
            if (pMenuItem == pElementUI) {
                pLayoutListBox->RemoveItemAt(i);
                return true;
            }
            pElementUI = nullptr;
        }
    }
    return false;
}

bool Menu::RemoveMenuItemAt(size_t iIndex)
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    MenuItem* pMenuElementUI = GetMenuItemAt(iIndex);
    if (pMenuElementUI != nullptr) {
        return RemoveMenuItem(pMenuElementUI);
    }
    return false;
}

size_t Menu::GetMenuItemCount() const
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    if (pLayoutListBox == nullptr) {
        return 0;
    }
    size_t itemCount = 0;
    const size_t count = pLayoutListBox->GetItemCount();
    for (size_t i = 0; i < count; ++i) {
        if (dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(i)) != nullptr) {
            ++itemCount;
        }
    }
    return itemCount;
}

MenuItem* Menu::GetMenuItemAt(size_t iIndex) const
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    ASSERT(pLayoutListBox != nullptr);
    if (pLayoutListBox == nullptr) {
        return nullptr;
    }
    size_t itemIndex = 0;
    MenuItem* pElementUI = nullptr;
    const size_t count = pLayoutListBox->GetItemCount();
    for (size_t i = 0; i < count; ++i) {
        Control* pControl = pLayoutListBox->GetItemAt(i);
        pElementUI = dynamic_cast<MenuItem*>(pControl);
        if (pElementUI != nullptr) {
            if (itemIndex == iIndex) {
                break;
            }
            ++itemIndex;
        }
        pElementUI = nullptr;
    }
    return pElementUI;
}

MenuItem* Menu::GetMenuItemByName(const std::string& name) const
{
    // Currently only the top-level menu can access this interface
    ASSERT(m_pOwner == nullptr);
    ListBox* pLayoutListBox = Menu::GetLayoutListBox();
    ASSERT(pLayoutListBox != nullptr);
    MenuItem* pElementUI = nullptr;
    if (pLayoutListBox != nullptr) {
        const size_t count = pLayoutListBox->GetItemCount();
        for (size_t i = 0; i < count; ++i) {
            pElementUI = dynamic_cast<MenuItem*>(pLayoutListBox->GetItemAt(i));
            if ((pElementUI != nullptr) && (pElementUI->IsNameEquals(name))) {
                break;
            }
            pElementUI = nullptr;
        }
    }
    return pElementUI;
}

MenuItem::MenuItem(Window* pWindow):
    ListBoxItem(pWindow),
    m_pSubWindow(nullptr)
{
    // Do not let child controls respond to mouse messages on the menu element
    SetMouseChildEnabled(false);
}

void MenuItem::GetAllSubMenuItem(const MenuItem* pParentElementUI,
                                       std::vector<MenuItem*>& submenuItems)
{
    submenuItems.clear();
    ASSERT(pParentElementUI != nullptr);
    if (pParentElementUI == nullptr) {
        return;
    }
    const size_t itemCount = pParentElementUI->GetItemCount();
    for (size_t i = 0; i < itemCount; ++i) {
        Control* pControl = pParentElementUI->GetItemAt(i);
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr) {
            submenuItems.push_back(menuElementUI);
            continue;
        }

        menuElementUI = nullptr;
        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            const size_t count = subMenu->GetItemCount();
            for (size_t j = 0; j < count; ++j) {
                menuElementUI = dynamic_cast<MenuItem*>(subMenu->GetItemAt(j));
                if (menuElementUI != nullptr) {
                    submenuItems.push_back(menuElementUI);
                    continue;
                }
            }
        }
    }
}

void MenuItem::GetAllSubMenuControls(const MenuItem* pParentElementUI,
                                           std::vector<Control*>& submenuControls)
{
    submenuControls.clear();
    ASSERT(pParentElementUI != nullptr);
    if (pParentElementUI == nullptr) {
        return;
    }
    const size_t itemCount = pParentElementUI->GetItemCount();
    for (size_t i = 0; i < itemCount; ++i) {
        Control* pControl = pParentElementUI->GetItemAt(i);
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr) {
            submenuControls.push_back(menuElementUI);
            continue;
        }

        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            const size_t count = subMenu->GetItemCount();
            for (size_t j = 0; j < count; ++j) {
                Control* pSubControl = subMenu->GetItemAt(j);
                if (pSubControl != nullptr) {
                    submenuControls.push_back(pSubControl);
                }
            }
        }
    }
}

bool MenuItem::AddSubMenuItem(MenuItem* pMenuItem)
{
    return AddItem(pMenuItem);
}

bool MenuItem::AddSubMenuItemAt(MenuItem* pMenuItem, size_t iIndex)
{
    const size_t subMenuCount = GetSubMenuItemCount();
    ASSERT(iIndex <= subMenuCount);
    if (iIndex > subMenuCount) {
        return false;
    }
    
    size_t itemIndex = 0;
    const size_t itemCount = GetItemCount();
    for (size_t i = 0; i < itemCount; ++i) {
        Control* pControl = GetItemAt(i);
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr) {
            if (itemIndex == iIndex) {
                // Matched under the current node
                return AddItemAt(pMenuItem, i);
            }
            ++itemIndex;
            continue;
        }

        menuElementUI = nullptr;
        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            const size_t count = subMenu->GetItemCount();
            for (size_t j = 0; j < count; ++j) {
                menuElementUI = dynamic_cast<MenuItem*>(subMenu->GetItemAt(j));
                if (menuElementUI != nullptr) {
                    if (itemIndex == iIndex) {
                        // Matched in a SubMenu under the current node
                        return subMenu->AddItemAt(pMenuItem, j);
                    }
                    ++itemIndex;
                    continue;
                }
            }
        }
    }
    // If not matched, append to the end
    return AddItem(pMenuItem);
}

bool MenuItem::RemoveSubMenuItem(MenuItem* pMenuItem)
{
    const size_t itemCount = GetItemCount();
    for (size_t i = 0; i < itemCount; ++i) {
        Control* pControl = GetItemAt(i);
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr) {
            if (pMenuItem == menuElementUI) {
                // Matched under the current node
                return RemoveItemAt(i);
            }
            continue;
        }

        menuElementUI = nullptr;
        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            const size_t count = subMenu->GetItemCount();
            for (size_t j = 0; j < count; ++j) {
                menuElementUI = dynamic_cast<MenuItem*>(subMenu->GetItemAt(j));
                if (menuElementUI != nullptr) {
                    if (menuElementUI == pMenuItem) {
                        // Matched in a SubMenu under the current node
                        return subMenu->RemoveItemAt(j);
                    }
                    continue;
                }
            }
        }
    }
    return false;
}
bool MenuItem::RemoveSubMenuItemAt(size_t iIndex)
{
    size_t itemIndex = 0;
    const size_t itemCount = GetItemCount();
    for (size_t i = 0; i < itemCount; ++i) {
        Control* pControl = GetItemAt(i);
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr) {
            if (itemIndex == iIndex) {
                // Matched under the current node
                return RemoveItemAt(i);
            }
            ++itemIndex;
            continue;
        }

        menuElementUI = nullptr;
        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            const size_t count = subMenu->GetItemCount();
            for (size_t j = 0; j < count; ++j) {
                menuElementUI = dynamic_cast<MenuItem*>(subMenu->GetItemAt(j));
                if (menuElementUI != nullptr) {
                    if (itemIndex == iIndex) {
                        // Matched in a SubMenu under the current node
                        return subMenu->RemoveItemAt(j);
                    }
                    ++itemIndex;
                    continue;
                }
            }
        }
    }
    return false;
}

void MenuItem::RemoveAllSubMenuItem()
{
    RemoveAllItems();
}

size_t MenuItem::GetSubMenuItemCount() const
{
    std::vector<MenuItem*> submenuItems;
    GetAllSubMenuItem(this, submenuItems);
    return submenuItems.size();
};

MenuItem* MenuItem::GetSubMenuItemAt(size_t iIndex) const
{
    MenuItem* foundItem = nullptr;
    std::vector<MenuItem*> submenuItems;
    GetAllSubMenuItem(this, submenuItems);
    if (iIndex < submenuItems.size()) {
        foundItem = submenuItems.at(iIndex);
    }
    return foundItem;
}

MenuItem* MenuItem::GetSubMenuItemByName(const std::string& name) const
{
    std::vector<MenuItem*> submenuItems;
    GetAllSubMenuItem(this, submenuItems);
    MenuItem* subMenuItem = nullptr;
    for (auto item : submenuItems) {
        if ((item != nullptr) && (item->GetName() == name)) {
            subMenuItem = item;
            break;
        }
    }
    return subMenuItem;
}

bool MenuItem::ButtonUp(const ui::EventArgs& msg)
{
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return false;
    }
    std::weak_ptr<WeakFlag> weakFlag = pWindow->GetWeakFlag();
    bool ret = BaseClass::ButtonUp(msg);
    if (ret && !weakFlag.expired() && !msg.IsSenderExpired()) {
        // Show the submenu here if there is one
        if (!CheckSubMenuItem()){
            ContextMenuParam param;
            param.pWindow = pWindow;
            param.wParam = MenuCloseType::eMenuCloseAll;
            Menu::GetMenuObserver().RBroadcast(param);
        }
    }
    return ret;
}

bool MenuItem::MouseEnter(const ui::EventArgs& msg)
{
    Window* pWindow = GetWindow();
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return BaseClass::MouseEnter(msg);
    }
    std::weak_ptr<WeakFlag> weakFlag = pWindow->GetWeakFlag();
    bool ret = BaseClass::MouseEnter(msg);
    if (!weakFlag.expired() && IsHoveredState() && !msg.IsSenderExpired()) {
        // Show the submenu here if there is one
        if (!CheckSubMenuItem()) {
            ContextMenuParam param;
            param.pWindow = pWindow;
            param.wParam = MenuCloseType::eMenuCloseThis;
            Menu::GetMenuObserver().RBroadcast(param);
            // Must set the previously selected item to unselected here
            if (!weakFlag.expired() && (GetOwner() != nullptr)) {
                GetOwner()->SelectItem(Box::InvalidIndex, false, false);
            }
        }
    }
    return ret;
}

void MenuItem::PaintChild(ui::IRender* pRender, const ui::UiRect& rcPaint)
{
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    for (auto item : m_items) {
        Control* pControl = item;
        if (pControl == nullptr) {
            continue;
        }

        // For multi-level menu item content, do not draw
        MenuItem* menuElementUI = dynamic_cast<MenuItem*>(pControl);
        if (menuElementUI != nullptr){
            continue;
        }
        SubMenu* subMenu = dynamic_cast<SubMenu*>(pControl);
        if (subMenu != nullptr) {
            continue;
        }
        
        if (!pControl->IsVisible()) {
            continue;
        }
        pControl->AlphaPaint(pRender, rcPaint);
    }
}

bool MenuItem::HasSubMenuItem() const
{
    for (auto item : m_items) {
        if ((dynamic_cast<MenuItem*>(item) != nullptr) ||
            (dynamic_cast<SubMenu*>(item) != nullptr)) {
            return true;
        }
    }
    return false;
}

bool MenuItem::CheckSubMenuItem()
{
    bool hasSubMenu = false;
    for (auto item : m_items) {
        if ((dynamic_cast<MenuItem*>(item) != nullptr) ||
            (dynamic_cast<SubMenu*>(item) != nullptr)) {
            hasSubMenu = true;
            break;
        }
    }
    if (hasSubMenu) {
        if (GetOwner() != nullptr) {
            GetOwner()->SelectItem(GetListBoxIndex(), true, true);
        }
        if (m_pSubWindow == nullptr) {
            Window* pWindow = GetWindow();
            if ((pWindow != nullptr) && pWindow->IsClosingWnd()) {
                // Do not create a new submenu window while a menu window is closing:
                // otherwise the submenu window may be destroyed after the parent menu's control tree is destroyed
                return false;
            }
            CreateMenuWnd();
        }
        else {
            // The last shown submenu window has not disappeared yet; do not show again
            hasSubMenu = false;
        }
    }
    return hasSubMenu;
}

void MenuItem::CreateMenuWnd()
{
    ASSERT(m_pSubWindow == nullptr);
    if (m_pSubWindow != nullptr) {
        return;
    }

    Window* pWindow = GetWindow();
    m_pSubWindow = new Menu(pWindow, nullptr);
    ContextMenuParam param;
    param.pWindow = pWindow;
    param.wParam = MenuCloseType::eMenuCloseThis;
    Menu::GetMenuObserver().RBroadcast(param);

    // Parent-level menu window interface, used for synchronizing configuration information
    Menu* pParentWindow = dynamic_cast<Menu*>(pWindow);
    ASSERT(pParentWindow != nullptr);
    if (pParentWindow != nullptr) {
        const std::string skinFolder = pParentWindow->GetSkinFolder();
        m_pSubWindow->SetSkinFolder(skinFolder);
        FilePath xmlPath = pParentWindow->GetXmlPath();
        FilePath subXmlFile = FilePath(pParentWindow->m_submenuXml.c_str());
        // Convention: the submenu XML and parent menu XML files are in the same directory
        bool bSubMenuXmlChecked = false;
        if (!xmlPath.IsEmpty()) {
            if (GlobalManager::Instance().Theme().IsResFileExists(FilePathUtil::JoinFilePath(xmlPath, subXmlFile), FilePath(skinFolder))) {
                subXmlFile = FilePathUtil::JoinFilePath(xmlPath, subXmlFile);
                bSubMenuXmlChecked = true;
            }
        }
        if (!bSubMenuXmlChecked) {
            if (!GlobalManager::Instance().Theme().IsResFileExists(subXmlFile, FilePath(skinFolder))) {
                // Look for submenu.xml in the public/menu directory of the public resources
                const FilePath publicMenuPath(std::string(DUI_PUBLIC_RES_DIR) + "/menu"); //"public/menu"
                if (GlobalManager::Instance().Theme().IsResFileExists(FilePathUtil::JoinFilePath(publicMenuPath, subXmlFile), FilePath())) {
                    subXmlFile = FilePathUtil::JoinFilePath(publicMenuPath, subXmlFile);
                    bSubMenuXmlChecked = true;
                }
            }
        }
        m_pSubWindow->SetSubMenuXml(pParentWindow->m_submenuXml.c_str(), pParentWindow->m_submenuNodeName.c_str());

        // Set the top-left coordinates of the submenu window (avoid a black flash when the submenu pops up)
        UiPoint subMenuPt;
        if (pWindow != nullptr) {
            UiRect rcOwner = GetPos();
            UiRect rc = rcOwner;
            // GetWindowRect returns screen coordinates (window coordinates), while the shadow margin is in layout coordinates (physical pixels),
            // so convert the shadow margin to window coordinates first; otherwise the submenu initial position is offset when pixel density > 1
            UiPadding rcCorner = pWindow->GetCurrentShadowCorner();
            UiPadding rcCornerWindow = rcCorner;
            pWindow->Dpi().ClientSizeToWindowSize(rcCornerWindow);
            UiRect rcWindow;
            GetWindow()->GetWindowRect(rcWindow);
            // Remove shadow
            rcWindow.Deflate(rcCornerWindow);
            GetWindow()->ClientToScreen(rc);
            rc.left = rcWindow.right;
            subMenuPt.x = rc.left - rcCornerWindow.left;
            subMenuPt.y = rc.top - rcCornerWindow.top;
        }
        m_pSubWindow->ShowMenu(subXmlFile.ToString(), subMenuPt, MenuPopupPosType::RIGHT_BOTTOM, false, this);
        if (!m_pSubWindow->IsWindow()) {
            // Submenu XML does not exist or creation failed: OnFinalMessage will not be triggered,
            // so the Observer must be unregistered and the object released actively; otherwise the global Observer keeps a dangling pointer and the menu item can never expand a submenu again
            m_pSubWindow->RemoveObserver();
            delete m_pSubWindow;
            m_pSubWindow = nullptr;
        }
    }
}

void MenuItem::Activate(const EventArgs* pMsg)
{
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    ControlPtrT<Menu> pMenu(dynamic_cast<Menu*>(GetWindow()));
    if (!HasSubMenuItem()) {
        // Hide the menu tree first: if the callback pops up a native modal dialog, the SDL implementation does not dispatch focus-loss events,
        // and the menu would remain visible below the dialog
        if (pMenu != nullptr) {
            HideMenuWindowTree(pMenu.get());
        }
    }
    BaseClass::Activate(pMsg);
    if (weakFlag.expired() || (pMenu == nullptr)) {
        // The control has become invalid while handling the event
        return;
    }
    std::string itemName = GetName();
    size_t nItemIndex = GetListBoxIndex();
    if (pMenu != nullptr) {
        std::string menuName;
        if (pMenu->GetLayoutListBox() != nullptr) {
            menuName = pMenu->GetLayoutListBox()->GetName();
        }
        pMenu->OnMenuItemActivated(menuName, 0, itemName, nItemIndex);
    }
}

UiEstSize MenuItem::EstimateSize(UiSize szAvailable)
{
    // Same code as Box::EstimateSize, but filters out SubMenu from m_items
    bool bRemoved = false;
    std::vector<Control*> items = m_items;
    auto iter = m_items.begin();
    while (iter != m_items.end()) {
        if (dynamic_cast<SubMenu*>(*iter) != nullptr) {
            iter = m_items.erase(iter);
            bRemoved = true;
        }
        else {
            ++iter;
        }
    }
    UiEstSize estSize = BaseClass::EstimateSize(szAvailable);
    if (bRemoved) {
        m_items.swap(items);
    }
    return estSize;
}

} // namespace ui
