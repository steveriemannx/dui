#include "dui/Control/UrlBar.h"
#include "dui/Control/UrlBarUtil.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/AutoComplete.h"
#include "dui/Control/Button.h"
#include "dui/Control/CheckBox.h"
#include "dui/Core/Control.h"
#include "dui/Core/Window.h"
#include "dui/Core/Callback.h"
#include "dui/Core/Keycode.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

#include <memory>

namespace ui
{

/** Single-line edit box used internally by UrlBar: intercepts up/down arrow keys, Enter and Esc
*/
class UrlBarEdit : public RichEdit
{
    typedef RichEdit BaseClass;
public:
    explicit UrlBarEdit(Window* pWindow) :
        RichEdit(pWindow),
        m_pOwner(nullptr)
    {
    }

    /** Sets the host control
    */
    void SetOwner(UrlBar* pOwner)
    {
        m_pOwner = pOwner;
    }

    virtual bool OnKeyDown(const EventArgs& msg) override
    {
        // The edit box has started receiving keys (including navigation keys): hide the host's focus ring
        ClearFocusFromTab();

        // Navigation keys are handed to the host instead of the edit box (to avoid moving the caret/inserting a newline on Enter)
        if ((m_pOwner != nullptr) && m_pOwner->HandleEditKeyDown(msg)) {
            return true;
        }
        return BaseClass::OnKeyDown(msg);
    }

    /** The focus ring is drawn by the host control: notify the host to repaint when the edit box state changes
    */
    virtual void ClearFocusFromTab() override
    {
        bool bFocusFromTab = IsFocusFromTab();
        BaseClass::ClearFocusFromTab();
        if (bFocusFromTab && (m_pOwner != nullptr)) {
            m_pOwner->Invalidate();
        }
    }

private:
    /** Host control (non-owning observer; the host's container owns this edit box)
    */
    UrlBar* m_pOwner;
};

UrlBar::UrlBar(Window* pWindow) :
    BaseClass(pWindow),
    m_pEdit(nullptr),
    m_pIconSecure(nullptr),
    m_pIconInsecure(nullptr),
    m_pFavButton(nullptr),
    m_bSecure(false),
    m_bEditModifiedByUser(false),
    m_bUpdatingPopup(false),
    m_bUserNavigated(false),
    m_pFlyout(nullptr),
    m_nMaxVisible(8),
    m_nMaxHistory(20),
    m_bHistoryEnabled(true),
    m_bClearButtonEnabled(true),
    m_bFavoriteButtonEnabled(true),
    m_bFavorite(false)
{
}

UrlBar::~UrlBar()
{
    ClosePopup();
}

std::string UrlBar::GetType() const
{
    return DUI_CTR_URL_BAR;
}

void UrlBar::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    // These attributes must be forwarded to the internal edit box; child controls do not exist before OnInit, so cache them first
    if ((strName == "prompt_text") || (strName == "prompttext")) {
        m_promptText = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "prompt_text_id") || (strName == "prompt_textid") || (strName == "prompttextid")) {
        m_promptTextId = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "prompt_color") || (strName == "promptcolor")) {
        m_promptColor = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if (strName == "text") {
        m_initText = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "text_id") || (strName == "textid")) {
        m_initTextId = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if (strName == "search_url_template") {
        SetSearchUrlTemplate(strValue);
    }
    else if (strName == "history_enabled") {
        SetHistoryEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "max_history") {
        SetMaxHistory(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "history_file") {
        SetHistoryFile(strValue);
    }
    else if (strName == "max_visible") {
        SetMaxVisible(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "secure") {
        SetSecure(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "default_context_menu") {
        m_defaultContextMenu = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if (strName == "clear_button_enabled") {
        SetClearButtonEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "favorite_button_enabled") {
        SetFavoriteButtonEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "favorite") {
        SetFavorite(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void UrlBar::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    // The focus frame is now drawn by this control (matching the capsule rounded border); the internal edit box does not draw a rectangular focus border
    SetShowFocusedRect(true);

    // Left security status icon (clickable; clicking fires kEventUrlBarIconClick; does not take focus)
    auto pIconSecure = std::make_unique<Button>(GetWindow());
    pIconSecure->SetClass("url_bar_icon_secure");
    pIconSecure->SetNoFocus();
    pIconSecure->SetVisible(false);
    pIconSecure->AttachClick([this](const EventArgs& /*args*/) {
        SendEvent(kEventUrlBarIconClick);
        return true;
        });
    Button* pIconSecureRaw = pIconSecure.get();
    if (AddOwnedItem(std::move(pIconSecure))) {
        m_pIconSecure = pIconSecureRaw;
    }

    auto pIconInsecure = std::make_unique<Button>(GetWindow());
    pIconInsecure->SetClass("url_bar_icon_insecure");
    pIconInsecure->SetNoFocus();
    pIconInsecure->AttachClick([this](const EventArgs& /*args*/) {
        SendEvent(kEventUrlBarIconClick);
        return true;
        });
    Button* pIconInsecureRaw = pIconInsecure.get();
    if (AddOwnedItem(std::move(pIconInsecure))) {
        m_pIconInsecure = pIconInsecureRaw;
    }

    // Center edit box
    auto pEdit = std::make_unique<UrlBarEdit>(GetWindow());
    pEdit->SetOwner(this);
    m_pEdit = pEdit.get();
    m_pEdit->SetClass("url_bar_edit");
    m_pEdit->SetAttribute("want_tab", "false");
    // Placeholder hint enabled by default
    m_pEdit->SetAttribute("prompt_mode", "true");
    if (!m_promptText.empty()) {
        m_pEdit->SetAttribute("prompt_text", std::string(m_promptText.c_str()));
    }
    if (!m_promptTextId.empty()) {
        m_pEdit->SetAttribute("prompt_text_id", std::string(m_promptTextId.c_str()));
    }
    if (!m_promptColor.empty()) {
        m_pEdit->SetAttribute("prompt_color", std::string(m_promptColor.c_str()));
    }
    if (!m_defaultContextMenu.empty()) {
        m_pEdit->SetAttribute("default_context_menu", std::string(m_defaultContextMenu.c_str()));
    }
    // Right clear button (shown automatically when text is non-empty; click clears; reuses RichEdit's built-in mechanism)
    m_pEdit->SetAttribute("clear_btn_class", "url_bar_clear_btn");
    // Clear button switch (enabled by default)
    m_pEdit->SetClearButtonEnabled(m_bClearButtonEnabled);
    // Select all on focus for convenient direct entry of a new URL
    m_pEdit->SetSelAllOnFocus(true);
    if (!m_initText.empty()) {
        m_pEdit->SetText(m_initText.c_str());
        m_committedUrl = m_initText;
    }
    if (!m_initTextId.empty()) {
        m_pEdit->SetAttribute("text_id", std::string(m_initTextId.c_str()));
    }
    if (!AddOwnedItem(std::move(pEdit))) {
        m_pEdit = nullptr;
        return;
    }

    // Rightmost favorite button (two states: not favorited/favorited; click toggles and fires kEventUrlBarFavoriteClick; does not take focus)
    auto pFavButton = std::make_unique<CheckBox>(GetWindow());
    pFavButton->SetClass("url_bar_fav_btn");
    pFavButton->SetNoFocus();
    pFavButton->SetVisible(m_bFavoriteButtonEnabled);
    pFavButton->Selected(m_bFavorite, false); // Apply the initial favorite state (no event fired)
    pFavButton->AttachSelect([this](const EventArgs& /*args*/) {
        OnFavoriteChanged();
        return true;
        });
    pFavButton->AttachUnSelect([this](const EventArgs& /*args*/) {
        OnFavoriteChanged();
        return true;
        });
    CheckBox* pFavButtonRaw = pFavButton.get();
    if (AddOwnedItem(std::move(pFavButton))) {
        m_pFavButton = pFavButtonRaw;
    }

    // Forward internal edit box events: text changes and Enter submission
    m_pEdit->AttachTextChanged([this](const EventArgs& /*args*/) {
        OnEditInput();
        return true;
        });
    m_pEdit->AttachReturn([this](const EventArgs& /*args*/) {
        CommitInput();
        return true;
        });
    m_pEdit->AttachSetFocus([this](const EventArgs& /*args*/) {
        // Repaint when focus moves into the edit box to update the focus frame drawn by this control;
        // Reference Edge address bar: do not expand the suggestion dropdown on focus, only on input
        Invalidate();
        return true;
        });
    m_pEdit->AttachKillFocus([this](const EventArgs& /*args*/) {
        // Repaint when focus leaves the edit box to update the focus frame drawn by this control
        Invalidate();
        OnEditKillFocus();
        return true;
        });

    // Load URL history
    LoadHistory();
    // Initialize the security status icon for the current URL
    UpdateSecureIcon();
}

bool UrlBar::ShouldPaintFocusRect() const
{
    // Focus actually lands on the internal edit box: draw the focus frame only when focus enters the edit box via the TAB key,
    // not on mouse click, programmatic focus, or after text editing starts
    if ((m_pEdit == nullptr) || !m_pEdit->IsFocused() || !IsShowFocusedRect() || !m_pEdit->IsFocusFromTab()) {
        return false;
    }
    // Do not draw the focus frame when the window is not active (e.g. a popup menu is open)
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindowFocused()) {
        return false;
    }
    // Consistent with native Windows behavior: show the focus frame only when the most recent input came from the keyboard; hide it after mouse clicks
    return pWindow->IsKeyboardCueVisible();
}

void UrlBar::SetFocus()
{
    if (m_pEdit != nullptr) {
        m_pEdit->SetFocus();
    }
    else {
        BaseClass::SetFocus();
    }
}

RichEdit* UrlBar::GetEditControl() const
{
    return m_pEdit.get();
}

std::string UrlBar::GetUrl() const
{
    return std::string(m_committedUrl.c_str());
}

void UrlBar::SetUrl(const std::string& url)
{
    m_committedUrl = url.c_str();
    if (m_pEdit == nullptr) {
        m_initText = url.c_str();
        UpdateSecureIcon();
        return;
    }
    // Do not overwrite user input while the user is editing
    if (m_pEdit->IsFocused() && m_bEditModifiedByUser) {
        return;
    }
    // While the user is typing in the address bar (edit box focused and suggestion flyout open), a URL change caused by page load completion
    // must not close the flyout: otherwise, if the page finishes loading during user input,
    // the flyout would "flash and disappear"
    if (!(m_pEdit->IsFocused() && (m_pFlyout != nullptr) && m_pFlyout->IsOpen())) {
        ClosePopup();
    }
    m_pEdit->SetTextNoEvent(url);
    const int32_t nTextLength = m_pEdit->GetTextLength();
    m_pEdit->SetSel(nTextLength, nTextLength);
    m_bEditModifiedByUser = false;
    m_bUserNavigated = false;
    UpdateSecureIcon();
}

std::string UrlBar::GetEditText() const
{
    if (m_pEdit != nullptr) {
        return m_pEdit->GetText();
    }
    return std::string(m_initText.c_str());
}

void UrlBar::SelectAll()
{
    if (m_pEdit != nullptr) {
        m_pEdit->SetSelAll();
    }
}

void UrlBar::Submit()
{
    CommitInput();
}

void UrlBar::SetSearchUrlTemplate(const std::string& urlTemplate)
{
    m_searchUrlTemplate = urlTemplate.c_str();
}

std::string UrlBar::GetSearchUrlTemplate() const
{
    return std::string(m_searchUrlTemplate.c_str());
}

void UrlBar::SetSecure(bool bSecure)
{
    ApplySecureIcon(bSecure);
}

bool UrlBar::IsSecure() const
{
    return m_bSecure;
}

void UrlBar::SetFavoriteButtonEnabled(bool bEnabled)
{
    m_bFavoriteButtonEnabled = bEnabled;
    if (m_pFavButton != nullptr) {
        m_pFavButton->SetVisible(bEnabled);
    }
}

bool UrlBar::IsFavoriteButtonEnabled() const
{
    return m_bFavoriteButtonEnabled;
}

void UrlBar::SetFavorite(bool bFavorite)
{
    m_bFavorite = bFavorite;
    if (m_pFavButton != nullptr) {
        m_pFavButton->Selected(bFavorite, false); // Refresh the UI without firing events
    }
}

bool UrlBar::IsFavorite() const
{
    if (m_pFavButton != nullptr) {
        return m_pFavButton->IsSelected();
    }
    return m_bFavorite;
}

void UrlBar::OnFavoriteChanged()
{
    if (m_pFavButton != nullptr) {
        m_bFavorite = m_pFavButton->IsSelected();
    }
    // The state has toggled; the business layer can get the current state via IsFavorite()
    SendEvent(kEventUrlBarFavoriteClick);
}

void UrlBar::SetClearButtonEnabled(bool bEnabled)
{
    m_bClearButtonEnabled = bEnabled;
    if (m_pEdit != nullptr) {
        m_pEdit->SetClearButtonEnabled(bEnabled);
    }
}

bool UrlBar::IsClearButtonEnabled() const
{
    return m_bClearButtonEnabled;
}

void UrlBar::SetHistoryEnabled(bool bEnabled)
{
    m_bHistoryEnabled = bEnabled;
    if (!m_bHistoryEnabled) {
        ClosePopup();
    }
}

bool UrlBar::IsHistoryEnabled() const
{
    return m_bHistoryEnabled;
}

void UrlBar::SetMaxHistory(int32_t nMax)
{
    if (nMax < 1) {
        nMax = 1;
    }
    if (nMax > 1000) {
        nMax = 1000;
    }
    m_nMaxHistory = nMax;
    const size_t nOldSize = m_history.size();
    while (static_cast<int32_t>(m_history.size()) > m_nMaxHistory) {
        m_history.pop_back();
    }
    if (m_history.size() != nOldSize) {
        SaveHistory();
    }
}

int32_t UrlBar::GetMaxHistory() const
{
    return m_nMaxHistory;
}

void UrlBar::SetMaxVisible(int32_t nMaxVisible)
{
    if (nMaxVisible < 1) {
        nMaxVisible = 1;
    }
    if (nMaxVisible > 100) {
        nMaxVisible = 100;
    }
    m_nMaxVisible = nMaxVisible;
    if (m_pFlyout != nullptr) {
        m_pFlyout->SetMaxVisible(m_nMaxVisible);
    }
}

int32_t UrlBar::GetMaxVisible() const
{
    return m_nMaxVisible;
}

std::vector<std::string> UrlBar::GetHistory() const
{
    std::vector<std::string> result;
    result.reserve(m_history.size());
    for (const UiString& item : m_history) {
        result.push_back(item.c_str());
    }
    return result;
}

void UrlBar::ClearHistory()
{
    m_history.clear();
    ClosePopup();
    SaveHistory();
}

void UrlBar::AddHistory(const std::string& url)
{
    if (!m_bHistoryEnabled) {
        return;
    }
    const std::string text = StringUtil::Trim(url.c_str());
    if (text.empty()) {
        return;
    }
    UiString historyUrl(text.c_str());
    for (auto it = m_history.begin(); it != m_history.end(); ++it) {
        // URL hostnames are case-insensitive; avoid recording the same URL with different casing
        if (StringUtil::IsEqualNoCase(it->c_str(), historyUrl.c_str())) {
            m_history.erase(it);
            break;
        }
    }
    m_history.insert(m_history.begin(), historyUrl);
    while (static_cast<int32_t>(m_history.size()) > m_nMaxHistory) {
        m_history.pop_back();
    }
    SaveHistory();
}

void UrlBar::SetHistoryFile(const std::string& historyFile)
{
    UiString newHistoryFile = historyFile.c_str();
    if (m_historyFile == newHistoryFile) {
        return;
    }
    m_historyFile = newHistoryFile;
    if (IsInited()) {
        // Reload history after switching the persistence file
        m_history.clear();
        LoadHistory();
    }
}

std::string UrlBar::GetHistoryFile() const
{
    return std::string(m_historyFile.c_str());
}

void UrlBar::OnEditInput()
{
    m_bEditModifiedByUser = true;
    // Update the security status icon in real time while typing (e.g. pasting an https URL)
    UpdateSecureIcon();
    // Filter history by the text and expand the suggestion flyout while typing
    UpdatePopup();
    // Forward the text change event
    SendEvent(kEventTextChanged);
}

void UrlBar::OnEditKillFocus()
{
    // Input is no longer possible after the edit box loses focus; the suggestion flyout must close
    ClosePopup();
}

bool UrlBar::HandleEditKeyDown(const EventArgs& msg)
{
    if (msg.vkCode == kVK_ESCAPE) {
        CancelEdit();
        return true;
    }
    if ((m_pFlyout == nullptr) || !m_pFlyout->IsOpen()) {
        // Flyout not open: hand back to the edit box default handling (Enter -> kEventReturn)
        return false;
    }
    if (msg.vkCode == kVK_DOWN) {
        m_bUserNavigated = true;
        m_pFlyout->MoveSelection(1);
        return true;
    }
    if (msg.vkCode == kVK_UP) {
        m_bUserNavigated = true;
        m_pFlyout->MoveSelection(-1);
        return true;
    }
    if (msg.vkCode == kVK_RETURN) {
        // Navigated with up/down keys and a candidate is highlighted: Enter selects that candidate
        if (m_bUserNavigated) {
            const size_t nIndex = m_pFlyout->GetSelectedIndex();
            if (nIndex != Box::InvalidIndex) {
                OnCandidateSelected(nIndex);
                return true;
            }
        }
        CommitInput();
        return true;
    }
    return false;
}

void UrlBar::CommitInput()
{
    if (m_pEdit == nullptr) {
        return;
    }
    const std::string rawText = m_pEdit->GetText();
    const std::string input = StringUtil::Trim(rawText.c_str());
    if (input.empty()) {
        // Empty input does not navigate; only close the suggestion flyout
        ClosePopup();
        return;
    }
    const std::string url = UrlNormalizeInput(input, std::string(m_searchUrlTemplate.c_str()));
    if (url.empty()) {
        return;
    }

    ClosePopup();
    m_bUserNavigated = false;
    m_bEditModifiedByUser = false;
    m_committedUrl = url.c_str();
    if (url != rawText) {
        // Fill back the normalized URL (without triggering text change, to avoid reopening the suggestion flyout)
        m_pEdit->SetTextNoEvent(url);
        const int32_t nTextLength = m_pEdit->GetTextLength();
        m_pEdit->SetSel(nTextLength, nTextLength);
    }
    UpdateSecureIcon();
    AddHistory(url);
    if (!m_pEdit->IsFocused()) {
        // After submitting, ensure the edit box keeps focus so the user can continue typing
        m_pEdit->SetFocus();
    }
    SendEvent(kEventUrlChanged);
}

void UrlBar::CancelEdit()
{
    if (m_pEdit == nullptr) {
        return;
    }
    ClosePopup();
    m_bEditModifiedByUser = false;
    m_bUserNavigated = false;
    // Restore to the most recently submitted URL and select all for easy re-entry
    m_pEdit->SetTextNoEvent(std::string(m_committedUrl.c_str()));
    const int32_t nTextLength = m_pEdit->GetTextLength();
    m_pEdit->SetSel(0, nTextLength);
    UpdateSecureIcon();
    SendEvent(kEventUrlCancel);
}

void UrlBar::UpdatePopup()
{
    // Reentrancy guard: AutoCompleteFlyout::ShowAt may briefly steal foreground focus from the parent window when creating the flyout window,
    // and restoring focus synchronously triggers edit box events, which may indirectly cause nested UpdatePopup calls;
    // without blocking this, the flyout would be created repeatedly
    if (m_bUpdatingPopup) {
        return;
    }
    m_bUpdatingPopup = true;
    UpdatePopupInternal();
    m_bUpdatingPopup = false;
}

void UrlBar::UpdatePopupInternal()
{
    if (m_pEdit == nullptr) {
        return;
    }
    // Clear the "navigated" state when rebuilding the candidate list
    m_bUserNavigated = false;
    BuildCandidates();

    if (m_candidates.empty()) {
        ClosePopup();
        return;
    }

    // When the flyout is already open: refresh candidate content and height in place, reusing the same window
    if ((m_pFlyout != nullptr) && m_pFlyout->IsOpen()) {
        // Select no candidate by default (to avoid a full-row gray highlight); selection is made with the up/down keys
        if (m_pFlyout->UpdateItems(m_candidates, Box::InvalidIndex)) {
            return;
        }
        // Update failed (window no longer valid): fall back to the rebuild path
        m_pFlyout = nullptr;
    }
    OpenPopup();
}

void UrlBar::OpenPopup()
{
    if (m_pEdit == nullptr) {
        return;
    }
    // Flyout width matches the control client area (GetPos is in physical pixels, XML sizes are in DIP, so conversion is needed)
    int32_t nWidth = GetPos().Width();
    if (nWidth <= 0) {
        return;
    }
    Window* pOwnerWindow = GetWindow();
    if (pOwnerWindow != nullptr) {
        // Physical pixels -> DIP: handles both pixel density and UI scale factor
        nWidth = pOwnerWindow->Dpi().GetDipSizeFromClientSize(nWidth);
    }

    // m_pFlyout is a non-owning observer: the framework owns the flyout after ShowAt succeeds.
    AutoCompleteFlyout* pFlyout = new AutoCompleteFlyout(GetWindow());
    pFlyout->SetMaxVisible(m_nMaxVisible);
    // Follow anchor movement: reposition the flyout synchronously when the window moves or the layout changes, so it stays attached to the address bar
    pFlyout->SetFollowAnchor(true);
    pFlyout->AttachItemSelect(UiBind(this, [this](size_t nIndex) {
        OnCandidateSelected(nIndex);
        }, std::placeholders::_1));
    pFlyout->AttachClosed(UiBind(this, [this](Flyout::CloseReason /*reason*/) {
        m_pFlyout = nullptr;
        }, std::placeholders::_1));

    // On ShowAt failure the object has already been destroyed by the framework and callbacks will not fire again
    // Initially select no candidate (to avoid a gray highlighted row as soon as the address bar expands); selection is made with the up/down keys
    if (pFlyout->ShowAt(this, m_candidates, Box::InvalidIndex, nWidth, Flyout::Placement::Bottom)) {
        m_pFlyout = pFlyout;
    }
}

void UrlBar::ClosePopup()
{
    if (m_pFlyout != nullptr) {
        // Clear first to avoid reentrancy during the Dismiss callback
        AutoCompleteFlyout* pFlyout = m_pFlyout;
        m_pFlyout = nullptr;
        pFlyout->Dismiss();
    }
}

void UrlBar::OnCandidateSelected(size_t nIndex)
{
    if (nIndex >= m_candidates.size()) {
        return;
    }
    const std::string url = m_candidates[nIndex].c_str();

    ClosePopup();
    m_bUserNavigated = false;
    m_bEditModifiedByUser = false;
    m_committedUrl = url.c_str();
    if (m_pEdit != nullptr) {
        // Fill back the URL without triggering textChanged, to avoid reopening the flyout after filling back
        m_pEdit->SetTextNoEvent(url);
        const int32_t nTextLength = m_pEdit->GetTextLength();
        m_pEdit->SetSel(nTextLength, nTextLength);
    }
    UpdateSecureIcon();
    AddHistory(url);
    if ((m_pEdit != nullptr) && !m_pEdit->IsFocused()) {
        m_pEdit->SetFocus();
    }
    SendEvent(kEventUrlChanged);
}

void UrlBar::BuildCandidates()
{
    m_candidates.clear();
    if (!m_bHistoryEnabled || m_history.empty() || (m_pEdit == nullptr)) {
        return;
    }
    const std::string input = StringUtil::Trim(m_pEdit->GetText().c_str());
    if (input.empty()) {
        // Do not expand the suggestion dropdown when the address bar has no input (only show matching history while typing)
        return;
    }
    m_candidates.reserve(m_history.size());
    for (const UiString& historyUrl : m_history) {
        if (MatchItem(historyUrl.c_str(), input)) {
            m_candidates.push_back(historyUrl);
        }
    }
}

bool UrlBar::MatchItem(const std::string& item, const std::string& input) const
{
    const std::string lowerItem = StringUtil::MakeLowerString(item);
    const std::string lowerInput = StringUtil::MakeLowerString(input);
    return lowerItem.find(lowerInput) != std::string::npos;
}

void UrlBar::UpdateSecureIcon()
{
    const std::string scheme = UrlGetScheme(GetEditText());
    ApplySecureIcon(scheme == "https");
}

void UrlBar::ApplySecureIcon(bool bSecure)
{
    m_bSecure = bSecure;
    if (m_pIconSecure != nullptr) {
        m_pIconSecure->SetVisible(bSecure);
    }
    if (m_pIconInsecure != nullptr) {
        m_pIconInsecure->SetVisible(!bSecure);
    }
}

void UrlBar::LoadHistory()
{
    if (!m_bHistoryEnabled || m_historyFile.empty()) {
        return;
    }
    const std::string historyFilePath = GetHistoryFilePath();
    std::vector<uint8_t> fileData;
    if (!FileUtil::ReadFileData(FilePath(historyFilePath.c_str()), fileData) || fileData.empty()) {
        return;
    }
    std::string utf8Data(fileData.begin(), fileData.end());
    size_t nStart = 0;
    while (nStart < utf8Data.size()) {
        size_t nEnd = utf8Data.find('\n', nStart);
        if (nEnd == std::string::npos) {
            nEnd = utf8Data.size();
        }
        std::string line = utf8Data.substr(nStart, nEnd - nStart);
        if (!line.empty() && (line.back() == '\r')) {
            line.pop_back();
        }
        if (!line.empty()) {
            const std::string url = StringUtil::Trim(StringConvert::UTF8ToT(line).c_str());
            if (!url.empty()) {
                bool bExists = false;
                for (const UiString& item : m_history) {
                    if (StringUtil::IsEqualNoCase(item.c_str(), url.c_str())) {
                        bExists = true;
                        break;
                    }
                }
                if (!bExists) {
                    m_history.push_back(url.c_str());
                }
            }
        }
        nStart = nEnd + 1;
    }
    while (static_cast<int32_t>(m_history.size()) > m_nMaxHistory) {
        m_history.pop_back();
    }
}

void UrlBar::SaveHistory()
{
    if (m_historyFile.empty()) {
        return;
    }
    std::string utf8Data;
    for (const UiString& url : m_history) {
        utf8Data += StringConvert::TToUTF8(url.c_str());
        utf8Data += '\n';
    }
    FilePath historyFilePath(GetHistoryFilePath().c_str());
    if (historyFilePath.IsEmpty()) {
        return;
    }
    // Ensure the directory containing the history file exists
    FilePathUtil::CreateDirectories(historyFilePath.GetParentPath().ToString());
    FileUtil::WriteFileData(historyFilePath, utf8Data);
}

std::string UrlBar::GetHistoryFilePath() const
{
    if (m_historyFile.empty()) {
        return std::string();
    }
    FilePath historyFilePath(m_historyFile.c_str());
    if (historyFilePath.IsRelativePath()) {
        // Relative path: append to the directory containing the executable
        historyFilePath = FilePathUtil::JoinFilePath(FilePathUtil::GetCurrentModuleDirectory(), historyFilePath);
    }
    return historyFilePath.ToString();
}

}//namespace ui
