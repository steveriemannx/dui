#ifndef UI_CONTROL_URL_BAR_H_
#define UI_CONTROL_URL_BAR_H_

#include "dui/Box/HBox.h"
#include "dui/Control/CheckBox.h"
#include <vector>

namespace ui
{
class RichEdit;
class AutoCompleteFlyout;
class Control;

/** Browser address bar control (UrlBar): security status icon + URL edit box + history suggestion dropdown
*
*   Appearance and interaction are modeled after common browser address bars:
*   - A security status icon is shown on the left: a lock icon for https and a globe icon for other schemes; clicking it fires an event
*   - The middle is a single-line edit box; it selects all text when focused, and shows a clear button when the text is non-empty
*   - A favorite button is shown on the right (unfavorited/favorited states); clicking it toggles the state and fires an event
*   - On input, history is filtered and a suggestion dropdown is shown; Up/Down navigate, Enter confirms, and Esc dismisses it
*
*   Suggestion dropdown open/close rules (modeled after the Edge address bar):
*   Open: only when text is entered in the edit box and there are matches; focusing the edit box or clicking the address bar does not open it.
*   Close: pressing Esc; pressing Enter to submit (including a selected candidate); clicking a candidate; input text has no matches or is empty;
*         the edit box loses focus; the mouse is pressed outside the address bar and dropdown popup (including the web page area, title bar/tab bar, etc.
*         non-client areas, and other windows); the window is hidden or minimized.
*   The popup is a non-activating window (WS_EX_NOACTIVATE): while open, input focus remains in the edit box and typing can continue.
*   - Pressing Enter normalizes the input (completes the scheme, converts local paths to file://, applies the search template),
*     and the normalized URL is sent to the application layer via the kEventUrlChanged event to perform navigation
*   - Pressing Esc cancels editing, restores the most recently committed URL, and fires kEventUrlCancel
*
*   XML attributes (in addition to the common HBox attributes):
*     prompt_text         Placeholder text of the edit box
*     prompt_text_id      Multi-language ID of the edit box placeholder text
*     prompt_color        Placeholder text color of the edit box
*     text                Initial URL text
*     text_id             Multi-language ID of the initial URL text (when set together with text, the attribute set later takes effect)
*     search_url_template Search URL template (must contain "%s", e.g. "https://www.bing.com/search?q=%s");
*                         when the input does not look like a URL, a search URL is generated from this template; if empty, "https://" is prepended
*     history_enabled     Whether to record and display URL history (default true)
*     max_history         Maximum number of URL history entries to keep (default 20)
*     history_file        URL history persistence file (relative paths are based on the executable directory); no persistence if empty
*     max_visible         Maximum number of visible suggestion rows (default 8; a scroll bar appears when exceeded)
*     secure              Initial security state (true shows the lock icon, false shows the globe icon; default false)
*     default_context_menu Whether to enable the edit box's default context menu (forwarded to the internal edit box)
*     clear_button_enabled Whether to enable the edit box's clear button (default true)
*     favorite_button_enabled Whether to show the favorite button on the right (default true)
*     favorite            Initial favorite state (true shows a filled star, false shows an outline star; default false)
*
*   Events:
*   - kEventUrlChanged: fired after the user submits a new URL (pressing Enter or selecting a suggestion); no parameters;
*                       the normalized URL is obtained via GetUrl()
*   - kEventUrlCancel: fired after the user presses Esc to cancel editing and restores the committed URL; no parameters
*   - kEventTextChanged: fired when the internal edit box text changes (in real time as the user types)
*   - kEventUrlBarIconClick: fired after clicking the security status icon on the left; no parameters
*   - kEventUrlBarFavoriteClick: fired after clicking the favorite button on the right to toggle the favorite state; no parameters;
*                       the current favorite state is obtained via IsFavorite()
*
*   Skin classes (defined in global.xml): url_bar / url_bar_icon_secure / url_bar_icon_insecure /
*   url_bar_edit / url_bar_clear_btn / url_bar_fav_btn; the dropdown popup reuses auto_complete_flyout /
*   auto_complete_list / auto_complete_item
*/
class DUI_API UrlBar : public HBox
{
    typedef HBox BaseClass;

    // The internal edit box subclass needs to call the private key preprocessing interface
    friend class UrlBarEdit;
public:
    explicit UrlBar(Window* pWindow);
    UrlBar(const UrlBar& r) = delete;
    UrlBar& operator=(const UrlBar& r) = delete;
    virtual ~UrlBar() override;

    /// Override the parent class methods to provide custom behavior; see the parent class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Gives focus to the control (focus is actually set on the internal edit box)
    */
    virtual void SetFocus() override;

    /** Gets the internal edit box control
    */
    RichEdit* GetEditControl() const;

    /** Gets the current URL (the most recently committed URL, with the full scheme)
    */
    std::string GetUrl() const;

    /** Sets the current URL (used to synchronize the address bar display after page navigation)
    *   If the edit box is being edited by the user (it has focus and the text has been modified), the user input is not overwritten
    */
    void SetUrl(const std::string& url);

    /** Gets the raw text in the edit box (may be uncommitted input)
    */
    std::string GetEditText() const;

    /** Selects all text in the edit box
    */
    void SelectAll();

    /** Commits the input in the edit box (same effect as pressing Enter)
    *   Normalizes the URL and fires kEventUrlChanged so the application layer can perform navigation
    */
    void Submit();

    /** Sets the search URL template (must contain the "%s" placeholder)
    */
    void SetSearchUrlTemplate(const std::string& urlTemplate);

    /** Gets the search URL template
    */
    std::string GetSearchUrlTemplate() const;

    /** Sets the security state (true shows the lock icon, false shows the globe icon)
    */
    void SetSecure(bool bSecure);

    /** Whether currently in a secure state (https)
    */
    bool IsSecure() const;

    /** Sets whether to show the favorite button on the right (shown by default)
    */
    void SetFavoriteButtonEnabled(bool bEnabled);

    /** Whether the favorite button on the right is shown
    */
    bool IsFavoriteButtonEnabled() const;

    /** Sets the favorite state (true = favorited, shows a filled star; false = not favorited, shows an outline star)
    */
    void SetFavorite(bool bFavorite);

    /** Whether it is favorited
    */
    bool IsFavorite() const;

    /** Sets whether to enable the edit box's clear button (enabled by default)
    */
    void SetClearButtonEnabled(bool bEnabled);

    /** Whether the edit box's clear button is enabled
    */
    bool IsClearButtonEnabled() const;

    /** @name URL history
    *   Automatically recorded when a URL is committed (MRU: most recently used first), and used as the candidate data source for the suggestion dropdown
    */
    ///@{
    /** Sets whether to record and display URL history
    */
    void SetHistoryEnabled(bool bEnabled);

    /** Whether to record and display URL history
    */
    bool IsHistoryEnabled() const;

    /** Sets the maximum number of URL history entries to keep
    */
    void SetMaxHistory(int32_t nMax);

    /** Gets the maximum number of URL history entries to keep
    */
    int32_t GetMaxHistory() const;

    /** Sets the maximum number of visible candidate rows in the suggestion dropdown
    */
    void SetMaxVisible(int32_t nMaxVisible);

    /** Gets the maximum number of visible candidate rows in the suggestion dropdown
    */
    int32_t GetMaxVisible() const;

    /** Gets the URL history (most recently used first)
    */
    std::vector<std::string> GetHistory() const;

    /** Clears the URL history
    */
    void ClearHistory();

    /** Explicitly appends a URL history entry (normally the application layer does not need to call this; the control records URLs automatically when committed)
    */
    void AddHistory(const std::string& url);

    /** Sets the URL history persistence file (relative paths are based on the executable directory); no persistence if empty
    */
    void SetHistoryFile(const std::string& historyFile);

    /** Gets the URL history persistence file path
    */
    std::string GetHistoryFile() const;
    ///@}

public:
    /** Listens for the URL submit event (fired after pressing Enter or selecting a suggestion)
    */
    void AttachUrlChanged(const EventCallback& callback, EventCallbackID callbackID = 0)
    {
        AttachEvent(kEventUrlChanged, callback, callbackID);
    }

    /** Listens for the cancel-edit event (fired after pressing Esc to restore the committed URL)
    */
    void AttachUrlCancel(const EventCallback& callback, EventCallbackID callbackID = 0)
    {
        AttachEvent(kEventUrlCancel, callback, callbackID);
    }

    /** Listens for clicks on the security status icon on the left
    */
    void AttachIconClick(const EventCallback& callback, EventCallbackID callbackID = 0)
    {
        AttachEvent(kEventUrlBarIconClick, callback, callbackID);
    }

    /** Listens for clicks on the favorite button on the right
    */
    void AttachFavoriteClick(const EventCallback& callback, EventCallbackID callbackID = 0)
    {
        AttachEvent(kEventUrlBarFavoriteClick, callback, callbackID);
    }

protected:
    /** Initialization interface: creates child controls such as the security status icon and edit box
    */
    virtual void OnInit() override;

    /** Whether a focus rectangle needs to be drawn
    *   Focus actually lands on the internal edit box; this control draws the focus rectangle instead,
    *   so that the focus rectangle matches the capsule-shaped rounded border of the address bar
    */
    virtual bool ShouldPaintFocusRect() const override;

private:
    /** Handles edit box text changes: refreshes the suggestion dropdown and security status icon, and forwards kEventTextChanged
    */
    void OnEditInput();

    /** Edit box loses focus: close the history suggestion dropdown
    */
    void OnEditKillFocus();

    /** Edit box key preprocessing (Up/Down/Enter/Esc)
    * @return true means the key was handled and is not passed to the edit box
    */
    bool HandleEditKeyDown(const EventArgs& msg);

    /** Commits the edit box input: normalizes it to a URL, records history, and fires kEventUrlChanged
    */
    void CommitInput();

    /** Cancels editing: restores the most recently committed URL and fires kEventUrlCancel
    */
    void CancelEdit();

    /** Refreshes the suggestion popup (open/update/close), with re-entrancy protection
    */
    void UpdatePopup();

    /** Actual implementation of suggestion popup refresh (called only by UpdatePopup)
    */
    void UpdatePopupInternal();

    /** Opens the suggestion popup
    */
    void OpenPopup();

    /** Closes the suggestion popup (if open)
    */
    void ClosePopup();

    /** Candidate confirmed (keyboard Enter/mouse click): fills in the URL and submits
    * @param [in] nIndex Index of the candidate in m_candidates
    */
    void OnCandidateSelected(size_t nIndex);

    /** Builds the candidate list m_candidates (filters history by the input text)
    */
    void BuildCandidates();

    /** Determines whether a single candidate matches the input text (case-insensitive substring match)
    */
    bool MatchItem(const std::string& item, const std::string& input) const;

    /** Updates the security status icon from the current URL
    */
    void UpdateSecureIcon();

    /** Shows the specified security status icon
    */
    void ApplySecureIcon(bool bSecure);

    /** Favorite state changed: synchronizes internal state and fires the kEventUrlBarFavoriteClick event
    */
    void OnFavoriteChanged();

    /** Loads URL history from the persistence file
    */
    void LoadHistory();

    /** Saves URL history to the persistence file
    */
    void SaveHistory();

    /** Gets the full path of the URL history file
    */
    std::string GetHistoryFilePath() const;

private:
    /** Internal edit box
    */
    ControlPtrT<RichEdit> m_pEdit;

    /** Security status icon (https)
    */
    ControlPtrT<Control> m_pIconSecure;

    /** Insecure status icon (other schemes)
    */
    ControlPtrT<Control> m_pIconInsecure;

    /** Favorite button on the right (unfavorited/favorited states)
    */
    ControlPtrT<CheckBox> m_pFavButton;

    /** Favorite state (caches the favorite attribute from XML before OnInit)
    */
    bool m_bFavorite;

    /** Initial URL text (caches the text attribute from XML before OnInit)
    */
    UiString m_initText;

    /** Multi-language ID of the initial URL text (cached before OnInit)
    */
    UiString m_initTextId;

    /** Placeholder text (cached before OnInit)
    */
    UiString m_promptText;

    /** Multi-language ID of the placeholder text (cached before OnInit)
    */
    UiString m_promptTextId;

    /** Placeholder text color (cached before OnInit)
    */
    UiString m_promptColor;

    /** Whether the internal edit box enables the default context menu (cached before OnInit)
    */
    UiString m_defaultContextMenu;

    /** Search URL template (contains the "%s" placeholder)
    */
    UiString m_searchUrlTemplate;

    /** Most recently committed URL (with the full scheme)
    */
    UiString m_committedUrl;

    /** Whether currently in a secure state (https)
    */
    bool m_bSecure;

    /** Whether the edit box text has been modified by the user (used to avoid page navigation overwriting user input)
    */
    bool m_bEditModifiedByUser;

    /** Re-entrancy guard for popup refresh
    */
    bool m_bUpdatingPopup;

    /** Whether the user has navigated candidates with Up/Down keys (determines whether Enter "submits input" or "selects a candidate")
    */
    bool m_bUserNavigated;

    /** Suggestion popup (destroyed and cleared by the framework after closing)
    */
    AutoCompleteFlyout* m_pFlyout;

    /** URL history (MRU: most recently used first)
    */
    std::vector<UiString> m_history;

    /** Currently displayed candidate list (consistent with the popup display)
    */
    std::vector<UiString> m_candidates;

    /** Maximum visible candidate rows in the dropdown (default 8)
    */
    int32_t m_nMaxVisible;

    /** Maximum number of URL history entries to keep (default 20)
    */
    int32_t m_nMaxHistory;

    /** Whether to record and display URL history (default true)
    */
    bool m_bHistoryEnabled;

    /** Whether to enable the edit box's clear button (default true)
    */
    bool m_bClearButtonEnabled;

    /** Whether to show the favorite button on the right (default true)
    */
    bool m_bFavoriteButtonEnabled;

    /** URL history persistence file (relative paths are based on the executable directory)
    */
    UiString m_historyFile;
};

}//namespace ui

#endif //UI_CONTROL_URL_BAR_H_
