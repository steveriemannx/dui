#ifndef UI_CONTROL_ADDRESS_BAR_H_
#define UI_CONTROL_ADDRESS_BAR_H_

#include "dui/Box/HBox.h"
#include "dui/Control/Button.h"
#include "dui/Core/Callback.h"
#include <functional>
#include <vector>

namespace ui
{
class RichEdit;
class Menu;
class AutoCompleteFlyout;

/** Address bar control used to display local file system paths
*/
class DUI_API AddressBar : public HBox
{
    typedef HBox BaseClass;

    //The internal edit box subclass needs to call the private key preprocessing interface
    friend class AddressBarEdit;
public:
    explicit AddressBar(Window* pWindow);
    virtual ~AddressBar() override;

    /** Gets the control type
    */
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void SetPos(UiRect rc) override;

    /** Key handling (handles arrow keys when focus is on a breadcrumb child control)
    */
    virtual bool OnKeyDown(const EventArgs& msg) override;

    /** Sets the path
    */
    void SetAddressPath(const std::string& addressPath);

    /** Gets the path
    */
    std::string GetAddressPath() const;

    /** Shows or hides the address bar edit box
    * @param [in] bShow true to show the edit box, false to hide it
    */
    void ShowAddressEdit(bool bShow);

    /** Enters path editing state: shows the edit box, selects the current path, and sets focus
    *   Equivalent to the control's built-in F6/Ctrl+L shortcut behavior, reusable by external commands (menus, toolbars, window-level shortcuts)
    */
    void EnterAddressEdit();

    /** The subpath last clicked by the user on an address bar subpath button
    */
    std::string GetClickedAddressPath() const;

    /** Gets the path last displayed by the control
    */
    std::string GetPreviousAddressPath() const;

    /** Whether editing is active (edit box visible)
    */
    bool IsEditing() const;

public:
    /** Sets whether to show the path tooltip
    */
    void SetEnablePathTooltip(bool bEnable);

    /** Gets whether the path tooltip is shown
    */
    bool IsEnablePathTooltip() const;

    /** Sets whether to automatically update the display controls on Enter
    */
    void SetReturnUpdateUI(bool bUpdateUI);

    /** Gets whether the display controls update automatically on Enter
    */
    bool IsReturnUpdateUI() const;

    /** Sets whether to automatically update the display controls on ESC
    */
    void SetEscUpdateUI(bool bUpdateUI);

    /** Gets whether the display controls update automatically on ESC
    */
    bool IsEscUpdateUI() const;

    /** Sets whether to automatically update the display controls on focus loss
    */
    void SetKillFocusUpdateUI(bool bUpdateUI);

    /** Gets whether the display controls update automatically on focus loss
    */
    bool IsKillFocusUpdateUI() const;

    /** Sets the edit box Class
    */
    void SetRichEditClass(const std::string& editClass);

    /** Gets the edit box Class
    */
    std::string GetRichEditClass() const;

    /** Sets the Class of the "Restore current path" button to the right of the edit box
    */
    void SetResetButtonClass(const std::string& resetButtonClass);

    /** Gets the Class of the "Restore current path" button to the right of the edit box
    */
    std::string GetResetButtonClass() const;

    /** Sets the Class of the address bar path container (HBox); each subpath has its own HBox container
    */
    void SetSubPathHBoxClass(const std::string& hboxClass);

    /** Gets the Class of the address bar path container (HBox)
    */
    std::string GetSubPathHBoxClass() const;

    /** Sets the Class of address bar subpath buttons
    */
    void SetSubPathBtnClass(const std::string& subPathBtnClass);

    /** Gets the Class of address bar subpath buttons
    */
    std::string GetSubPathBtnClass() const;

    /** Sets the Class of the address bar root path (the "/" path)
    */
    void SetSubPathRootClass(const std::string& subPathRootClass);

    /** Gets the Class of the address bar root path (the "/" path)
    */
    std::string GetSubPathRootClass() const;

    /** Sets the Class of the address bar drive root path (Windows drive)
    */
    void SetSubPathDriveClass(const std::string& subPathDriveClass);

    /** Gets the Class of the address bar drive root path
    */
    std::string GetSubPathDriveClass() const;

    /** Sets the emphasis Class of the address bar current path (last segment)
    */
    void SetSubPathCurrentClass(const std::string& subPathCurrentClass);

    /** Gets the emphasis Class of the address bar current path (last segment)
    */
    std::string GetSubPathCurrentClass() const;

    /** Sets the Class of the collapsed segment ("…") button
    */
    void SetCollapseBtnClass(const std::string& collapseBtnClass);

    /** Gets the Class of the collapsed segment ("…") button
    */
    std::string GetCollapseBtnClass() const;

    /** Sets the Class of the address bar path separator
    */
    void SetPathSeparatorClass(const std::string& pathSeparatorClass);

    /** Gets the Class of the address bar path separator
    */
    std::string GetPathSeparatorClass() const;

    /** Sets the blank width on the right side of the address bar (DIP)
    */
    void SetRightPadding(int32_t nPadding);

    /** Gets the blank width on the right side of the address bar (DIP)
    */
    int32_t GetRightPadding() const;

    /** Sets the display text when the path is empty (such as "This PC")
    */
    void SetEmptyDisplayText(const std::string& text);

    /** Gets the display text when the path is empty
    */
    std::string GetEmptyDisplayText() const;

    /** Sets the multi-language ID for the display text when the path is empty
    */
    void SetEmptyDisplayTextId(const std::string& textId);

    /** Gets the multi-language ID for the display text when the path is empty
    */
    std::string GetEmptyDisplayTextId() const;

    /** Sets whether to record path history (used for auto-completion)
    */
    void SetHistoryEnabled(bool bEnable);

    /** Gets whether path history is recorded
    */
    bool IsHistoryEnabled() const;

    /** Sets the maximum number of path history entries to keep
    */
    void SetMaxHistory(int32_t nMax);

    /** Gets the maximum number of path history entries to keep
    */
    int32_t GetMaxHistory() const;

    /** Appends a path history entry (moves it to the front if it already exists)
    */
    void AddPathHistory(const std::string& path);

    /** Gets the path history (most recently used first)
    */
    std::vector<std::string> GetPathHistory() const;

    /** Clears the path history
    */
    void ClearPathHistory();

    /** Sets whether dragging a directory onto the address bar navigates to it
    */
    void SetEnableDropNavigation(bool bEnable);

    /** Gets whether dragging a directory onto the address bar navigates to it
    */
    bool IsEnableDropNavigation() const;

public:
    /** Listens for path change events on the address bar (edit box data is applied on Enter or focus loss)
    * @param [in] callback Event handling callback; see the EventCallback declaration
    * @param [in] callbackID ID associated with this callback (used to remove it)
    */
    void AttachPathChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventPathChanged, callback, callbackID); }

    /** Listens for user clicks on subpath buttons in the address bar
    * @param [in] callback Event handling callback; see the EventCallback declaration
    * @param [in] callbackID ID associated with this callback (used to remove it)
    */
    void AttachPathClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventPathClick, callback, callbackID); }

    /** Pre-commit callback: on Enter/focus loss, first asks the business layer to confirm (or normalize the path)
    *   Returning false rejects the commit; the address bar keeps the original path and does not dispatch kEventPathChanged;
    *   The callback may modify newPath (for example, normalize a file path to its parent directory).
    */
    typedef std::function<bool (std::string& newPath)> AddressBarPathChangingEvent;
    void AttachPathChanging(const AddressBarPathChangingEvent& callback);

    /** Clears the pre-commit callback
    */
    void DetachPathChanging();

    /** Enables/disables the built-in context menu (copy path, show in file manager, open parent directory)
    *   Disabled by default; when enabled, right-clicking pops up the built-in menu and stops further dispatch of that event
    * @param [in] bEnable true to enable, false to disable
    */
    void SetDefaultContextMenuEnabled(bool bEnable);

    /** Whether the built-in context menu is enabled
    */
    bool IsDefaultContextMenuEnabled() const;

    /** Sets the path history persistence file (an empty string means in-memory storage only)
    * @param [in] historyFile File path (UTF-8 or local encoding per platform convention)
    */
    void SetHistoryFile(const std::string& historyFile);

    /** Gets the path history persistence file
    */
    std::string GetHistoryFile() const;

    /** Sets the path error state (callable when the business layer rejects a commit; cleared automatically on input change or successful commit)
    *   The error state is indicated by a red border without changing the path content
    * @param [in] bError true for error state
    */
    void SetPathError(bool bError);

    /** Whether the path is in an error state
    */
    bool IsPathError() const;

    /** Listens for Enter events on the address bar
    * @param [in] callback Event handling callback; see the EventCallback declaration
    * @param [in] callbackID ID associated with this callback (used to remove it)
    */
    void AttachReturn(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventReturn, callback, callbackID); }

    /** Listens for ESC events on the address bar
    * @param [in] callback Event handling callback; see the EventCallback declaration
    * @param [in] callbackID ID associated with this callback (used to remove it)
    */
    void AttachEsc(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventEsc, callback, callbackID); }

protected:
    /** Initialization
    */
    virtual void OnInit() override;

    /** Visibility state change event
    * @param [in] bChanged true if the state changed, false if it did not
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** Language change: refreshes text such as "This PC"
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** Theme change: fonts and spacing may change; invalidate the layout cache and measure again
    */
    virtual void OnThemeChanged(bool bRedraw) override;

    /** DPI scale change: text measurements change with scale; invalidate the layout cache and measure again
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

private:
    /** Path segment information
    */
    struct PathSegment
    {
        std::string m_displayName;  //Display name
        std::string m_fullPath;     //Full local path
        bool m_bRoot;           //Whether this is a root node (drive root, UNC root, Unix root)
        bool m_bDrive;          //Whether this is a Windows drive root
        bool m_bComputer;       //Whether this is "This PC" (placeholder display when the path is empty)
    };

    /** Ensures the control for path segment nIndex has been created (reuses existing controls)
    */
    void EnsureSubPathControls(size_t nIndex);

    /** Updates the display content of the control for path segment nIndex
    */
    void UpdateSubPathControls(size_t nIndex, const PathSegment& segment, bool bShowSeparator, bool bCurrent);

    /** Builds the path segment list from a path
    *   Supports UNC paths (\\\\server\\share), extended-length paths (\\\\?\\), user home paths starting with "~", and relative paths
    */
    void BuildPathSegments(const std::string& addressPath, std::vector<PathSegment>& segments) const;

    /** Expands a user home path starting with "~"
    */
    std::string ExpandUserPath(const std::string& path) const;

    /** Handles built-in address bar navigation shortcuts: Alt+Up for parent directory, F6/Ctrl+L to enter edit mode
    * @return true if the key was handled
    */
    bool HandleNavigationKeyDown(const EventArgs& msg);

    /** Navigates to the parent directory (computed from breadcrumb segments; compatible with UNC and \\\\?\\ paths)
    * @return true if navigation occurred
    */
    bool NavigateToParentPath();

    /** Moves keyboard focus to the first or last visible path segment
    */
    void FocusSubPathEdge(bool bFirst);

    /** Moves keyboard focus between breadcrumb buttons
    */
    void MoveSubPathFocus(size_t nIndex, bool bLeft);

    /** Enter pressed in the address bar edit box
    */
    void OnAddressBarReturn();

    /** ESC pressed in the address bar edit box
    */
    void OnAddressBarEsc();

    /** Focus gained event
    */
    void OnAddressBarSetFocus(Control* pNewFocus);

    /** Focus lost event
    */
    void OnAddressBarKillFocus(Control* pNewFocus);

    /** Checks whether a control is within this control's subtree
    */
    bool IsChildControl(const Control* pControl) const;

    /** User clicked a subpath
    */
    void OnClickedSubPath(const std::string& filePath);

    /** Sets the address display controls
    * @param [in] addressPath Path to display
    * @param [in] bForce true to force a refresh even if the path is unchanged (for refreshing disk volume names, etc.)
    * @return Returns true if the displayed path changed
    */
    bool UpdateAddressBarControls(const std::string& addressPath, bool bForce);

    /** Updates the state of the address display controls (computes collapsing and width)
    */
    void UpdateAddressBarControlsStatus();

    /** Invalidates the layout result cache (called after font, theme, or DPI changes) and measures again immediately
    */
    void InvalidateLayoutCache();

    /** Clears the auto-completion directory entry cache
    */
    void ClearAutoCompleteCache();

    /** Commits a path (shared entry point for Enter, focus loss, and drag-and-drop)
    * @param [in] rawPath Path entered by the user or obtained from drag-and-drop
    * @param [in] bHideEdit true to exit editing state after committing
    * @return Returns true if the commit was accepted
    */
    bool CommitAddressPath(const std::string& rawPath, bool bHideEdit);

    /** Restores the edit box text to the currently displayed path
    * @param [in] bSetFocus Whether to also set focus to the edit box (focus must not be stolen on focus loss)
    */
    void ResetEditText(bool bSetFocus = true);

    /** After hiding the edit box, restores focus to the current path segment button if no control in the window has focus
    */
    void RestoreBreadcrumbFocus();

    /** Shows the drop-down menu for collapsed paths
    */
    void ShowCollapsedPathMenu();

    /** Shows the drop-down menu for recent paths
    */
    void ShowPathHistoryMenu();

    /** Shows the built-in context menu
    * @param [in] ptMouse Right-click position (client coordinates)
    */
    void ShowDefaultContextMenu(const UiPoint& ptMouse);

    /** Updates the visibility of the "Recent paths" button based on history and editing state
    */
    void UpdateHistoryButtonVisible();

    /** Gets the full path of the path history file: relative paths are resolved against the executable directory
    */
    std::string GetHistoryFilePath() const;

    /** Loads path history from the persistence file
    */
    void LoadPathHistory();

    /** Saves path history to the persistence file
    */
    void SavePathHistory();

    /** Sets drag-and-drop hover highlighting
    */
    void SetDropHighlight(bool bHighlight);

    /** Refreshes the border color based on error state and drag-and-drop highlight state
    */
    void UpdateBorderHighlight();

    /** Updates the auto-completion popup
    */
    void UpdateAutoCompletePopup();

    /** Opens the auto-completion popup
    */
    void OpenAutoCompletePopup();

    /** Closes the auto-completion popup
    */
    void CloseAutoCompletePopup();

    /** Builds the auto-completion candidate list
    */
    void BuildAutoCompleteCandidates(const std::string& input);

    /** Enumerates subdirectory names and file names in a directory (results are cached for auto-completion)
    * @param [in] dirPath Directory path
    * @param [out] dirNames Subdirectory names (sorted by name)
    * @param [out] fileNames File names (sorted by name)
    * @return Returns true if the directory exists and enumeration succeeded
    */
    bool ScanDirectoryNames(const std::string& dirPath, std::vector<std::string>& dirNames, std::vector<std::string>& fileNames);

    /** Delays saving path history (debounced: multiple navigations in a short time write the file only once)
    */
    void ScheduleSavePathHistory();

    /** Edit box key preprocessing (intercepts Up/Down/Enter/Esc while the popup is open)
    * @return true if the key was handled and is no longer passed to the edit box
    */
    bool HandleEditKeyDown(const EventArgs& msg);

    /** Drag-and-drop data arrived
    */
    bool OnDropData(const EventArgs& msg);

private:
    /** Address bar edit box control
    */
    ControlPtrT<RichEdit> m_pRichEdit;

    /** Address bar selection interface control
    */
    ControlPtrT<HBox> m_pBarBox;

    /** "Restore current path" button to the right of the edit box
    */
    ControlPtrT<Button> m_pResetBtn;

    /** Middle collapsed segment ("…") button
    */
    ControlPtrT<Button> m_pCollapseBtn;

    /** "Recent paths" drop-down button
    */
    ControlPtrT<Button> m_pHistoryBtn;

    /** Currently displayed path segment information (one-to-one with the HBoxes in m_pBarBox)
    */
    std::vector<PathSegment> m_pathSegments;

    /** Container controls corresponding to path segments (reused, not deleted)
    */
    std::vector<HBox*> m_subPathBoxes;

    /** Collapsed path segments (used by the "…" drop-down menu)
    */
    std::vector<PathSegment> m_collapsedSegments;

    /** Currently set path
    */
    UiString m_addressPath;

    /** Path currently displayed by the control
    */
    UiString m_showAddressPath;

    /** Path previously displayed by the control
    */
    UiString m_prevShowAddressPath;

    /** Currently clicked subpath
    */
    UiString m_clickedAddressPath;

    /** Edit box Class
    */
    UiString m_editClass;

    /** Class of the "Restore current path" button to the right of the edit box
    */
    UiString m_resetBtnClass;

    /** Container (HBox) Class for address bar subpaths
    */
    UiString m_subPathHBoxClass;

    /** Class for address bar subpath buttons
    */
    UiString m_subPathBtnClass;

    /** Class for the address bar root path (the "/" path)
    */
    UiString m_subPathRootClass;

    /** Class for the address bar drive root path (Windows drive)
    */
    UiString m_subPathDriveClass;

    /** Emphasis Class for the address bar current path (last segment)
    */
    UiString m_subPathCurrentClass;

    /** Class for the collapsed segment ("…") button
    */
    UiString m_collapseBtnClass;

    /** Class for the address bar path separator
    */
    UiString m_pathSeparatorClass;

    /** Display text when the path is empty
    */
    UiString m_emptyDisplayText;

    /** Multi-language ID for the display text when the path is empty
    */
    UiString m_emptyDisplayTextId;

    /** Whether to show the tooltip
    */
    bool m_bEnableTooltip;

    /** Automatically update display controls on Enter
    */
    bool m_bReturnUpdateUI;

    /** Automatically update display controls on ESC
    */
    bool m_bEscUpdateUI;

    /** Automatically update display controls on focus loss
    */
    bool m_bKillFocusUpdateUI;

    /** Whether an update operation is currently in progress
    */
    bool m_bUpdatingUI;

    /** Right blank width (DIP)
    */
    int32_t m_nRightPadding;

    /** Pre-commit callback
    */
    AddressBarPathChangingEvent m_pathChangingCallback;

    /** Path history (most recently used first)
    */
    std::vector<UiString> m_pathHistory;

    /** Maximum number of path history entries to keep
    */
    int32_t m_nMaxHistory;

    /** Whether to record path history
    */
    bool m_bHistoryEnabled;

    /** Whether drag-and-drop navigation is supported
    */
    bool m_bEnableDropNavigation;

    /** Auto-completion popup (destroyed and cleared by the framework after closing)
    */
    AutoCompleteFlyout* m_pFlyout;

    /** Auto-completion candidate list
    */
    std::vector<UiString> m_candidates;

    /** Re-entrancy guard for auto-completion refreshes
    */
    bool m_bUpdatingPopup;

    /** Whether the user has navigated candidates with the up/down keys
    */
    bool m_bUserNavigated;

    /** Whether the built-in context menu is enabled
    */
    bool m_bDefaultContextMenu;

    /** Path history persistence file
    */
    UiString m_historyFile;

    /** Whether the path is in an error state
    */
    bool m_bPathError;

    /** Whether drag-and-drop hover highlighting is active
    */
    bool m_bDropHighlight;

    /** Border colors before highlighting (saved per control state for restoration)
    */
    std::vector<std::string> m_savedBorderColors;

    /** Available width at the last layout computation (physical pixels; -1 means not yet computed)
    */
    int32_t m_nLayoutWidth;

    /** Available height at the last layout computation (physical pixels)
    */
    int32_t m_nLayoutHeight;

    /** Layout cache epoch: incremented when theme, font, or DPI changes so the cache key always changes
    */
    uint64_t m_nLayoutEpoch;

    /** Layout epoch used at the last layout computation
    */
    uint64_t m_nLayoutEpochUsed;

    /** Path segment version: incremented when the path or segment content changes
    */
    uint64_t m_nPathVersion;

    /** Path segment version at the last layout computation
    */
    uint64_t m_nLayoutPathVersion;

    /** Visual state last applied to subpath buttons (avoids re-parsing styles on every layout)
    */
    struct SubPathButtonState
    {
        std::string m_className;    //Last applied Class
        std::string m_displayText;  //Last applied display text
        std::string m_toolTipText;  //Last applied tooltip
    };

    /** Cached visual state for each path segment button (one-to-one with m_subPathBoxes)
    */
    std::vector<SubPathButtonState> m_subPathButtonStates;

    /** Directory entry cache used by auto-completion (avoids re-enumerating the directory on every key press)
    */
    struct AutoCompleteDirCache
    {
        std::string m_dirPath;                //Cached directory path (empty means cache invalid)
        std::vector<std::string> m_dirNames;  //Subdirectory names (sorted by name)
        std::vector<std::string> m_fileNames; //File names (sorted by name)
    };

    /** Auto-completion directory entry cache (caches only the most recently enumerated directory)
    */
    AutoCompleteDirCache m_autoCompleteCache;

    /** Debounce timer for saving path history
    */
    WeakCallbackFlag m_historySaveTimerFlag;

    /** ID of the path history save timer (0 means no timer)
    */
    size_t m_nHistorySaveTimerId;

    /** Whether path history has changes not yet written to disk
    */
    bool m_bHistoryDirty;
};

}//namespace ui

#endif //UI_CONTROL_ADDRESS_BAR_H_
