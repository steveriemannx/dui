#include "dui/Control/AddressBar.h"
#include "dui/Control/AddressBarPathUtil.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/Button.h"
#include "dui/Control/Label.h"
#include "dui/Control/Menu.h"
#include "dui/Control/AutoComplete.h"
#include "dui/Box/ListBox.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Keycode.h"
#include "dui/Core/ControlDropTarget.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/Clipboard.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <memory>
#if defined(DUI_BUILD_FOR_WIN)
    #include "dui/Utils/DiskUtils_Windows.h"
    #include <shellapi.h>
#endif

namespace ui
{

namespace
{
/** Debounce delay (ms) for saving path history: merges disk writes from multiple rapid navigations
*/
const uint32_t kPathHistorySaveDelayMs = 1000;

/** Maximum number of entries scanned when enumerating directories for autocomplete (avoids blocking input on the first scan of huge directories)
*/
const size_t kMaxAutoCompleteScanCount = 2000;

/** Returns the layout ListBox owned by a top-level Menu.
*   Mirrors Menu's own root lookup for legacy menus; the returned pointer is a
*   non-owning borrow valid while pMenu is alive.
*/
ListBox* GetMenuLayoutListBox(Menu* pMenu)
{
    if (pMenu == nullptr) {
        return nullptr;
    }
    Box* pRoot = pMenu->GetRoot();
    ListBox* pListBox = dynamic_cast<ListBox*>(pRoot);
    if ((pListBox == nullptr) && (pRoot != nullptr) && (pRoot->GetItemCount() > 0)) {
        pListBox = dynamic_cast<ListBox*>(pRoot->GetItemAt(0));
    }
    return pListBox;
}
}//namespace

/** Single-line edit control used internally by AddressBar: intercepts Up/Down, Enter, and Esc while the suggestion popup is open
*/
class AddressBarEdit : public RichEdit
{
    typedef RichEdit BaseClass;
public:
    explicit AddressBarEdit(Window* pWindow) :
        RichEdit(pWindow),
        m_pOwner(nullptr)
    {
    }

    /** Sets the host control
    */
    void SetOwner(AddressBar* pOwner)
    {
        m_pOwner = pOwner;
    }

    virtual bool OnKeyDown(const EventArgs& msg) override
    {
        // While the popup is open, pass navigation keys to the host instead of the edit control
        if ((m_pOwner != nullptr) && m_pOwner->HandleEditKeyDown(msg)) {
            return true;
        }
        return BaseClass::OnKeyDown(msg);
    }

private:
    /** Host control
    */
    AddressBar* m_pOwner;
};

AddressBar::AddressBar(Window* pWindow):
    HBox(pWindow),
    m_pRichEdit(nullptr),
    m_pBarBox(nullptr),
    m_pResetBtn(nullptr),
    m_pCollapseBtn(nullptr),
    m_pHistoryBtn(nullptr),
    m_bEnableTooltip(true),
    m_bReturnUpdateUI(true),
    m_bEscUpdateUI(true),
    m_bKillFocusUpdateUI(true),
    m_bUpdatingUI(false),
    m_nRightPadding(16),
    m_nMaxHistory(20),
    m_bHistoryEnabled(true),
    m_bEnableDropNavigation(true),
    m_pFlyout(nullptr),
    m_bUpdatingPopup(false),
    m_bUserNavigated(false),
    m_bDefaultContextMenu(false),
    m_bPathError(false),
    m_bDropHighlight(false),
    m_nLayoutWidth(-1),
    m_nLayoutHeight(-1),
    m_nLayoutEpoch(0),
    m_nLayoutEpochUsed(0),
    m_nPathVersion(0),
    m_nLayoutPathVersion(0),
    m_nHistorySaveTimerId(0),
    m_bHistoryDirty(false),
    m_editClass("address_bar_edit"),
    m_resetBtnClass("address_bar_reset_btn"),
    m_subPathHBoxClass("address_bar_sub_path_hbox"),
    m_subPathBtnClass("address_bar_sub_path_btn"),
    m_subPathRootClass("address_bar_sub_path_root"),
    m_subPathDriveClass("address_bar_sub_path_drive"),
    m_subPathCurrentClass("address_bar_sub_path_btn_current"),
    m_collapseBtnClass("address_bar_sub_path_collapse"),
    m_pathSeparatorClass("address_bar_path_separator")
{
}

AddressBar::~AddressBar()
{
    // Stop the history debounce timer and flush unsaved changes
    m_historySaveTimerFlag.Cancel();
    if (m_nHistorySaveTimerId != 0) {
        GlobalManager::Instance().Timer().RemoveTimer(m_nHistorySaveTimerId);
        m_nHistorySaveTimerId = 0;
    }
    if (m_bHistoryDirty) {
        m_bHistoryDirty = false;
        SavePathHistory();
    }
    CloseAutoCompletePopup();
}

std::string AddressBar::GetType() const { return DUI_CTR_ADDRESS_BAR; }

void AddressBar::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "address_path") {
        SetAddressPath(strValue);
    }
    else if (strName == "path_tooltip") {
        SetEnablePathTooltip(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "return_update_ui") {
        SetReturnUpdateUI(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "esc_update_ui") {
        SetEscUpdateUI(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "kill_focus_update_ui") {
        SetKillFocusUpdateUI(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "rich_edit_class") {
        SetRichEditClass(strValue);
    }
    else if (strName == "reset_button_class") {
        SetResetButtonClass(strValue);
    }
    else if (strName == "sub_path_hbox_class") {
        SetSubPathHBoxClass(strValue);
    }
    else if (strName == "sub_path_button_class") {
        SetSubPathBtnClass(strValue);
    }
    else if (strName == "sub_path_root_class") {
        SetSubPathRootClass(strValue);
    }
    else if (strName == "sub_path_drive_class") {
        SetSubPathDriveClass(strValue);
    }
    else if (strName == "sub_path_current_class") {
        SetSubPathCurrentClass(strValue);
    }
    else if (strName == "collapse_button_class") {
        SetCollapseBtnClass(strValue);
    }
    else if (strName == "path_separator_class") {
        SetPathSeparatorClass(strValue);
    }
    else if (strName == "right_padding") {
        SetRightPadding(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "empty_display_text") {
        SetEmptyDisplayText(strValue);
    }
    else if (strName == "empty_display_text_id") {
        SetEmptyDisplayTextId(strValue);
    }
    else if (strName == "history_enabled") {
        SetHistoryEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "max_history") {
        SetMaxHistory(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "drop_navigation") {
        SetEnableDropNavigation(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "default_context_menu") {
        SetDefaultContextMenuEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "history_file") {
        SetHistoryFile(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void AddressBar::SetEnablePathTooltip(bool bEnable)
{
    if (m_bEnableTooltip != bEnable) {
        m_bEnableTooltip = bEnable;
        // How the tooltip cache is populated has changed; it must be re-applied
        m_subPathButtonStates.clear();
    }
}

bool AddressBar::IsEnablePathTooltip() const
{
    return m_bEnableTooltip;
}

void AddressBar::SetReturnUpdateUI(bool bUpdateUI)
{
    m_bReturnUpdateUI = bUpdateUI;
}

bool AddressBar::IsReturnUpdateUI() const
{
    return m_bReturnUpdateUI;
}

void AddressBar::SetEscUpdateUI(bool bUpdateUI)
{
    m_bEscUpdateUI = bUpdateUI;
}

bool AddressBar::IsEscUpdateUI() const
{
    return m_bEscUpdateUI;
}

void AddressBar::SetKillFocusUpdateUI(bool bUpdateUI)
{
    m_bKillFocusUpdateUI = bUpdateUI;
}

bool AddressBar::IsKillFocusUpdateUI() const
{
    return m_bKillFocusUpdateUI;
}

void AddressBar::SetRichEditClass(const std::string& editClass)
{
    m_editClass = editClass;
}

std::string AddressBar::GetRichEditClass() const
{
    return m_editClass.c_str();
}

void AddressBar::SetResetButtonClass(const std::string& resetButtonClass)
{
    m_resetBtnClass = resetButtonClass;
    if (m_pResetBtn != nullptr) {
        m_pResetBtn->SetClass(m_resetBtnClass.c_str());
    }
}

std::string AddressBar::GetResetButtonClass() const
{
    return m_resetBtnClass.c_str();
}

void AddressBar::SetSubPathHBoxClass(const std::string& hboxClass)
{
    m_subPathHBoxClass = hboxClass;
}

std::string AddressBar::GetSubPathHBoxClass() const
{
    return m_subPathHBoxClass.c_str();
}

void AddressBar::SetSubPathBtnClass(const std::string& subPathBtnClass)
{
    m_subPathBtnClass = subPathBtnClass;
    m_subPathButtonStates.clear();
}

std::string AddressBar::GetSubPathBtnClass() const
{
    return m_subPathBtnClass.c_str();
}

void AddressBar::SetSubPathRootClass(const std::string& subPathRootClass)
{
    m_subPathRootClass = subPathRootClass;
    m_subPathButtonStates.clear();
}

std::string AddressBar::GetSubPathRootClass() const
{
    return m_subPathRootClass.c_str();
}

void AddressBar::SetSubPathDriveClass(const std::string& subPathDriveClass)
{
    m_subPathDriveClass = subPathDriveClass;
    m_subPathButtonStates.clear();
}

std::string AddressBar::GetSubPathDriveClass() const
{
    return m_subPathDriveClass.c_str();
}

void AddressBar::SetSubPathCurrentClass(const std::string& subPathCurrentClass)
{
    m_subPathCurrentClass = subPathCurrentClass;
    m_subPathButtonStates.clear();
}

std::string AddressBar::GetSubPathCurrentClass() const
{
    return m_subPathCurrentClass.c_str();
}

void AddressBar::SetCollapseBtnClass(const std::string& collapseBtnClass)
{
    m_collapseBtnClass = collapseBtnClass;
    if (m_pCollapseBtn != nullptr) {
        m_pCollapseBtn->SetClass(m_collapseBtnClass.c_str());
    }
}

std::string AddressBar::GetCollapseBtnClass() const
{
    return m_collapseBtnClass.c_str();
}

void AddressBar::SetPathSeparatorClass(const std::string& pathSeparatorClass)
{
    m_pathSeparatorClass = pathSeparatorClass;
}

std::string AddressBar::GetPathSeparatorClass() const
{
    return m_pathSeparatorClass.c_str();
}

void AddressBar::SetRightPadding(int32_t nPadding)
{
    m_nRightPadding = std::max(nPadding, 0);
    if (m_pBarBox != nullptr) {
        m_pBarBox->SetPadding(UiPadding(0, 0, m_nRightPadding, 0), true);
    }
    UpdateAddressBarControlsStatus();
}

int32_t AddressBar::GetRightPadding() const
{
    return m_nRightPadding;
}

void AddressBar::SetEmptyDisplayText(const std::string& text)
{
    m_emptyDisplayText = text;
}

std::string AddressBar::GetEmptyDisplayText() const
{
    if (!m_emptyDisplayText.empty()) {
        return m_emptyDisplayText.c_str();
    }
    if (!m_emptyDisplayTextId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_emptyDisplayTextId.c_str());
    }
    return std::string();
}

void AddressBar::SetEmptyDisplayTextId(const std::string& textId)
{
    m_emptyDisplayTextId = textId;
    if (m_showAddressPath.empty()) {
        UpdateAddressBarControls(m_showAddressPath.c_str(), true);
    }
}

std::string AddressBar::GetEmptyDisplayTextId() const
{
    return m_emptyDisplayTextId.c_str();
}

void AddressBar::SetHistoryEnabled(bool bEnable)
{
    m_bHistoryEnabled = bEnable;
    UpdateHistoryButtonVisible();
}

bool AddressBar::IsHistoryEnabled() const
{
    return m_bHistoryEnabled;
}

void AddressBar::SetMaxHistory(int32_t nMax)
{
    m_nMaxHistory = std::max(nMax, 1);
    const size_t nOldSize = m_pathHistory.size();
    while ((int32_t)m_pathHistory.size() > m_nMaxHistory) {
        m_pathHistory.pop_back();
    }
    if (m_pathHistory.size() != nOldSize) {
        ScheduleSavePathHistory();
    }
    UpdateHistoryButtonVisible();
}

int32_t AddressBar::GetMaxHistory() const
{
    return m_nMaxHistory;
}

void AddressBar::AddPathHistory(const std::string& path)
{
    if (!m_bHistoryEnabled || path.empty()) {
        return;
    }
    // Path normalization: trim leading/trailing whitespace, expand "~", and strip trailing redundant separators (e.g. "E:\dir\" becomes "E:\dir"),
    // to avoid duplicates in autocomplete history ("E:\dir\" and "E:\dir")
    const std::string normalizedPath = NormalizeAddressBarHistoryPath(path);
    if (normalizedPath.empty()) {
        return;
    }
    UiString historyPath = normalizedPath.c_str();
    for (auto it = m_pathHistory.begin(); it != m_pathHistory.end(); ++it) {
        // Windows paths are case-insensitive; avoid recording the same path with different casing
        if (StringUtil::IsEqualNoCase(it->c_str(), historyPath.c_str())) {
            m_pathHistory.erase(it);
            break;
        }
    }
    m_pathHistory.insert(m_pathHistory.begin(), historyPath);
    while ((int32_t)m_pathHistory.size() > m_nMaxHistory) {
        m_pathHistory.pop_back();
    }
    ScheduleSavePathHistory();
    UpdateHistoryButtonVisible();
}

std::vector<std::string> AddressBar::GetPathHistory() const
{
    std::vector<std::string> history;
    history.reserve(m_pathHistory.size());
    for (const UiString& path : m_pathHistory) {
        history.push_back(path.c_str());
    }
    return history;
}

void AddressBar::ClearPathHistory()
{
    m_pathHistory.clear();
    SavePathHistory();
    UpdateHistoryButtonVisible();
}

void AddressBar::SetDefaultContextMenuEnabled(bool bEnable)
{
    m_bDefaultContextMenu = bEnable;
}

bool AddressBar::IsDefaultContextMenuEnabled() const
{
    return m_bDefaultContextMenu;
}

void AddressBar::SetHistoryFile(const std::string& historyFile)
{
    UiString newHistoryFile = historyFile.c_str();
    if (m_historyFile == newHistoryFile) {
        return;
    }
    m_historyFile = newHistoryFile;
    if (IsInited()) {
        // Reload history after switching the persistence file (before Initialize only the path is recorded; OnInit loads it centrally)
        m_pathHistory.clear();
        // Unflushed changes from the old file are no longer written to the new file
        m_bHistoryDirty = false;
        LoadPathHistory();
        UpdateHistoryButtonVisible();
    }
}

std::string AddressBar::GetHistoryFile() const
{
    return m_historyFile.c_str();
}

void AddressBar::LoadPathHistory()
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
    std::vector<UiString> paths;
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
            // History files may be edited manually: use the same normalization rules as AddPathHistory to avoid duplicate entries
            const std::string path = NormalizeAddressBarHistoryPath(StringConvert::UTF8ToT(line).c_str());
            if (!path.empty()) {
                paths.push_back(path.c_str());
            }
        }
        nStart = nEnd + 1;
    }
    if (paths.empty()) {
        return;
    }
    m_pathHistory.clear();
    for (const UiString& path : paths) {
        bool bExists = false;
        for (const UiString& item : m_pathHistory) {
            // Windows paths are case-insensitive
            if (StringUtil::IsEqualNoCase(item.c_str(), path.c_str())) {
                bExists = true;
                break;
            }
        }
        if (!bExists) {
            m_pathHistory.push_back(path);
        }
    }
    while ((int32_t)m_pathHistory.size() > m_nMaxHistory) {
        m_pathHistory.pop_back();
    }
    UpdateHistoryButtonVisible();
}

void AddressBar::SavePathHistory()
{
    if (m_historyFile.empty()) {
        return;
    }
    std::string utf8Data;
    for (const UiString& path : m_pathHistory) {
        utf8Data += StringConvert::TToUTF8(path.c_str());
        utf8Data += '\n';
    }
    FilePath historyFilePath(GetHistoryFilePath().c_str());
    if (historyFilePath.IsEmpty()) {
        return;
    }
    // Ensure the directory containing the history file exists (e.g. the "user" directory may not exist on first use)
    FilePathUtil::CreateDirectories(historyFilePath.GetParentPath().ToString());
    FileUtil::WriteFileData(historyFilePath, utf8Data);
}

void AddressBar::ScheduleSavePathHistory()
{
    m_bHistoryDirty = true;
    // Debounce: restart the timer to avoid repeated disk writes when the user navigates several times in a short period
    if (m_nHistorySaveTimerId != 0) {
        GlobalManager::Instance().Timer().RemoveTimer(m_nHistorySaveTimerId);
        m_nHistorySaveTimerId = 0;
    }
    m_nHistorySaveTimerId = GlobalManager::Instance().Timer().AddTimer(
        m_historySaveTimerFlag.GetWeakFlag(),
        [this]() {
            m_nHistorySaveTimerId = 0;
            if (m_bHistoryDirty) {
                m_bHistoryDirty = false;
                SavePathHistory();
            }
        }, kPathHistorySaveDelayMs, 1);
    if (m_nHistorySaveTimerId == 0) {
        // Timer creation failed: save directly to avoid losing history
        m_bHistoryDirty = false;
        SavePathHistory();
    }
}

std::string AddressBar::GetHistoryFilePath() const
{
    if (m_historyFile.empty()) {
        return std::string();
    }
    FilePath historyFilePath(m_historyFile.c_str());
    if (historyFilePath.IsRelativePath()) {
        // Relative path: resolve against the executable directory (consistent with how TreeView_settings.ini is stored)
        historyFilePath = FilePathUtil::JoinFilePath(FilePathUtil::GetCurrentModuleDirectory(), historyFilePath);
    }
    return historyFilePath.ToString();
}

void AddressBar::UpdateHistoryButtonVisible()
{
    if (m_pHistoryBtn == nullptr) {
        return;
    }
    const bool bShow = m_bHistoryEnabled && !m_pathHistory.empty() && !IsEditing();
    m_pHistoryBtn->SetVisible(bShow);
}

void AddressBar::SetPathError(bool bError)
{
    if (m_bPathError == bError) {
        return;
    }
    m_bPathError = bError;
    UpdateBorderHighlight();
}

bool AddressBar::IsPathError() const
{
    return m_bPathError;
}

void AddressBar::SetDropHighlight(bool bHighlight)
{
    if (m_bDropHighlight == bHighlight) {
        return;
    }
    m_bDropHighlight = bHighlight;
    UpdateBorderHighlight();
}

void AddressBar::UpdateBorderHighlight()
{
    if (m_bPathError || m_bDropHighlight) {
        if (m_savedBorderColors.empty()) {
            m_savedBorderColors.resize(4);
            for (int32_t i = 0; i < 4; ++i) {
                m_savedBorderColors[(size_t)i] = GetBorderColor((ControlStateType)i);
            }
        }
        // Error state takes priority over drop highlight
        SetBorderColor(m_bPathError ? std::string("color_error") : std::string("color_accent"));
    }
    else if (!m_savedBorderColors.empty()) {
        for (int32_t i = 0; i < 4; ++i) {
            SetBorderColor((ControlStateType)i, m_savedBorderColors[(size_t)i]);
        }
        m_savedBorderColors.clear();
    }
    Invalidate();
}

void AddressBar::SetEnableDropNavigation(bool bEnable)
{
    if (m_bEnableDropNavigation == bEnable) {
        return;
    }
    m_bEnableDropNavigation = bEnable;
    // Drag-and-drop capability follows the switch: when disabled, stop receiving drop events and clear the highlight
    SetAttribute("enable_drag_drop", bEnable ? "true" : "false");
    if (!bEnable) {
        SetDropHighlight(false);
    }
}

bool AddressBar::IsEnableDropNavigation() const
{
    return m_bEnableDropNavigation;
}

void AddressBar::AttachPathChanging(const AddressBarPathChangingEvent& callback)
{
    m_pathChangingCallback = callback;
}

void AddressBar::DetachPathChanging()
{
    m_pathChangingCallback = nullptr;
}

void AddressBar::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    if (IsVisible()) {
        ShowAddressEdit(false);
        UpdateAddressBarControlsStatus();
    }
}

void AddressBar::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    if (m_showAddressPath.empty()) {
        UpdateAddressBarControls(m_showAddressPath.c_str(), true);
    }
    // The button tooltip text is fetched only once during initialization and must be re-fetched after a language change
    if (m_pResetBtn != nullptr) {
        m_pResetBtn->SetToolTipText(GlobalManager::Instance().Lang().GetStringByID("STRID_ADDRESS_BAR_RESET_PATH"));
    }
    if (m_pHistoryBtn != nullptr) {
        m_pHistoryBtn->SetToolTipText(GlobalManager::Instance().Lang().GetStringByID("STRID_ADDRESS_BAR_RECENT_PATHS"));
    }
}

void AddressBar::OnThemeChanged(bool bRedraw)
{
    BaseClass::OnThemeChanged(bRedraw);
    // After a theme change, the Class of path segment buttons must re-resolve styles
    m_subPathButtonStates.clear();
    if (m_bPathError || m_bDropHighlight) {
        // Error/drop highlight still applies: discard border color backups from the old theme and re-sample from the new theme
        m_savedBorderColors.clear();
        UpdateBorderHighlight();
    }
    // Theme changes replace fonts and spacing, changing text measurements; previous layout caches are no longer valid
    InvalidateLayoutCache();
}

void AddressBar::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    // After a DPI scale change, text measurements change even if the available width (DIP) is unchanged
    InvalidateLayoutCache();
}

void AddressBar::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    // Update child control states
    UpdateAddressBarControlsStatus();
}

bool AddressBar::OnKeyDown(const EventArgs& msg)
{
    // Focus on a breadcrumb button is handled by the button's own callback; here we handle focus on AddressBar itself
    if (HandleNavigationKeyDown(msg)) {
        return true;
    }
    if ((msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END)) {
        FocusSubPathEdge(msg.vkCode == kVK_HOME);
        return true;
    }
    if ((msg.vkCode == kVK_RETURN) && IsEditing()) {
        OnAddressBarReturn();
        return true;
    }
    return BaseClass::OnKeyDown(msg);
}

void AddressBar::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    // Basic structure of the address bar
    //<AddressBar>
    //   <RichEdit/>  Edit control
    //   <Button/>    "Restore current path" button (shown only in edit state)
    //   <HBox>
    //        <HBox>
    //            <Button/> Directory
    //            <Button/> Separator
    //        </HBox>
    //        ...
    //        ...
    //    </HBox>
    //</AddressBar>

    if (m_pRichEdit == nullptr) {
        auto pEdit = std::make_unique<AddressBarEdit>(GetWindow());
        pEdit->SetOwner(this);
        m_pRichEdit = pEdit.get();
        if (!AddOwnedItem(std::move(pEdit))) {
            m_pRichEdit = nullptr;
            return;
        }
        m_pRichEdit->SetClass(GetRichEditClass());
        // No longer use RichEdit's built-in "Clear text" button
        m_pRichEdit->SetAttribute("clear_btn_class", "");
        m_pRichEdit->SetFixedWidth(UiFixedInt::MakeStretch(), true, false);
        m_pRichEdit->SetFixedHeight(UiFixedInt::MakeStretch(), true, false);

        m_pRichEdit->AttachSetFocus([this](const EventArgs&) {
            OnAddressBarSetFocus(m_pRichEdit.get());
            return true;
            });
        m_pRichEdit->AttachKillFocus([this](const EventArgs& args) {
            OnAddressBarKillFocus((Control*)args.wParam);
            return true;
            });
        m_pRichEdit->AttachReturn([this](const EventArgs&) {
            OnAddressBarReturn();
            return true;
            });
        m_pRichEdit->AttachEsc([this](const EventArgs&) {
            OnAddressBarEsc();
            return true;
            });
        m_pRichEdit->AttachEvent(kEventTextChanged, [this](const EventArgs&) {
            // Clear the previous path error message when the user re-enters input
            SetPathError(false);
            if (IsEditing()) {
                UpdateAutoCompletePopup();
            }
            return true;
            }, 0);
    }

    if (m_pResetBtn == nullptr) {
        auto pResetBtn = std::make_unique<Button>(GetWindow());
        m_pResetBtn = pResetBtn.get();
        if (!AddOwnedItem(std::move(pResetBtn))) {
            m_pResetBtn = nullptr;
            return;
        }
        m_pResetBtn->SetClass(GetResetButtonClass());
        m_pResetBtn->SetFixedWidth(UiFixedInt(24), true, false);
        // The reset button is an accessory of the address bar; it does not participate in TAB focus traversal or receive focus
        m_pResetBtn->SetNoFocus();
        m_pResetBtn->SetToolTipText(GlobalManager::Instance().Lang().GetStringByID("STRID_ADDRESS_BAR_RESET_PATH"));
        m_pResetBtn->SetVisible(false);
        m_pResetBtn->AttachClick([this](const EventArgs&) {
            ResetEditText();
            return true;
            });
    }

    if (m_pBarBox == nullptr) {
        auto pBarBox = std::make_unique<HBox>(GetWindow());
        m_pBarBox = pBarBox.get();
        if (!AddOwnedItem(std::move(pBarBox))) {
            m_pBarBox = nullptr;
            return;
        }
        m_pBarBox->SetFixedWidth(UiFixedInt::MakeStretch(), true, false);
        m_pBarBox->SetPadding(UiPadding(0, 0, m_nRightPadding, 0), true);

        m_pBarBox->AttachSetFocus([this](const EventArgs&) {
            ShowAddressEdit(true);
            OnAddressBarSetFocus(m_pBarBox.get());
            return true;
            });
        m_pBarBox->AttachKillFocus([this](const EventArgs& args) {
            OnAddressBarKillFocus((Control*)args.wParam);
            return true;
            });
        m_pBarBox->AttachButtonDown([this](const EventArgs&) {
            ShowAddressEdit(true);
            return true;
            });

        // Middle collapsed segment ("...") button
        auto pCollapseBtn = std::make_unique<Button>(GetWindow());
        m_pCollapseBtn = pCollapseBtn.get();
        if (!m_pBarBox->AddOwnedItem(std::move(pCollapseBtn))) {
            m_pCollapseBtn = nullptr;
            return;
        }
        m_pCollapseBtn->SetClass(GetCollapseBtnClass());
        m_pCollapseBtn->SetNoFocus();
        m_pCollapseBtn->SetVisible(false);
        m_pCollapseBtn->AttachClick([this](const EventArgs&) {
            ShowCollapsedPathMenu();
            return true;
            });
    }

    m_pRichEdit->SetVisible(false);

    // "Recent paths" dropdown button: click to open the history paths menu
    if (m_pHistoryBtn == nullptr) {
        auto pHistoryBtn = std::make_unique<Button>(GetWindow());
        m_pHistoryBtn = pHistoryBtn.get();
        if (!AddOwnedItem(std::move(pHistoryBtn))) {
            m_pHistoryBtn = nullptr;
            return;
        }
        m_pHistoryBtn->SetClass("address_bar_history_btn");
        m_pHistoryBtn->SetFixedWidth(UiFixedInt(24), true, false);
        m_pHistoryBtn->SetNoFocus();
        m_pHistoryBtn->SetVisible(false);
        m_pHistoryBtn->SetToolTipText(GlobalManager::Instance().Lang().GetStringByID("STRID_ADDRESS_BAR_RECENT_PATHS"));
        m_pHistoryBtn->AttachClick([this](const EventArgs&) {
            ShowPathHistoryMenu();
            return true;
            });
    }

    // Switch to the edit control when focus is gained
    AttachSetFocus([this](const EventArgs&) {
        ShowAddressEdit(true);
        return true;
        });
    AttachButtonDown([this](const EventArgs&) {
        ShowAddressEdit(true);
        return true;
        });

    // Context menu: determine the clicked breadcrumb path from the mouse position (external code uses GetClickedAddressPath)
    AttachContextMenu([this](const EventArgs& msg) {
        // Recompute the clicked path segment from the current position on each right-click
        m_clickedAddressPath = m_addressPath;
        for (size_t index = 0; (index < m_subPathBoxes.size()) && (index < m_pathSegments.size()); ++index) {
            Control* pBox = m_subPathBoxes[index];
            if ((pBox != nullptr) && pBox->IsVisible() && pBox->GetRect().ContainsPt(msg.ptMouse)) {
                m_clickedAddressPath = m_pathSegments[index].m_fullPath;
                break;
            }
        }
        if (m_bDefaultContextMenu) {
            ShowDefaultContextMenu(msg.ptMouse);
            // Built-in menu already handled it; stop further dispatch so an external menu is not also shown
            return false;
        }
        // Returning true continues dispatching the event so externally bound context menu handlers also receive it
        return true;
        });

    // Support dragging directories onto the address bar for navigation, highlighting the border while hovering
    // Drag-and-drop capability follows the drop_navigation setting, avoiding overwrite by enable_drag_drop in XML
    SetAttribute("enable_drag_drop", m_bEnableDropNavigation ? "true" : "false");
    AttachEvent(kEventDropData, [this](const EventArgs& args) {
        SetDropHighlight(false);
        return OnDropData(args);
        }, 0);
    AttachDropOver([this](const EventArgs&) {
        if (!m_bEnableDropNavigation) {
            return false;
        }
        SetDropHighlight(true);
        return true;
        });
    AttachDropLeave([this](const EventArgs&) {
        SetDropHighlight(false);
        return true;
        });

    // Initialize the address bar display content (placeholder text such as "This PC" when the path is empty)
    m_pRichEdit->SetTextNoEvent(m_addressPath.c_str());
    UpdateAddressBarControls(m_addressPath.c_str(), true);
    LoadPathHistory();
    // The initial path (e.g. address_path configured in XML) should also enter history
    if (!m_addressPath.empty()) {
        AddPathHistory(m_addressPath.c_str());
    }
    UpdateHistoryButtonVisible();
}

void AddressBar::ShowAddressEdit(bool bShow)
{
    if (IsEditing() == bShow) {
        if (bShow && (m_pRichEdit != nullptr)) {
            m_pRichEdit->SetFocus();
        }
        return;
    }
    if (!bShow) {
        CloseAutoCompletePopup();
    }
    if (m_pBarBox != nullptr) {
        m_pBarBox->SetVisible(!bShow);
    }
    if (m_pResetBtn != nullptr) {
        m_pResetBtn->SetVisible(bShow);
    }
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetVisible(bShow);
        if (bShow) {
            // Directory contents may have changed upon entering edit state; clear the autocomplete directory cache
            ClearAutoCompleteCache();
            // Upon entering edit state, initialize the edit control with the currently displayed path
            m_pRichEdit->SetTextNoEvent(GetAddressPath());
            m_pRichEdit->SetSel(0, -1);
            m_pRichEdit->SetFocus();
        }
    }
    // Hide the "Recent paths" button in edit state; show it in breadcrumb state based on history availability
    UpdateHistoryButtonVisible();
    if (!bShow) {
        // After the edit control is hidden, focus becomes empty; restore to breadcrumbs so keyboard operation remains usable
        RestoreBreadcrumbFocus();
    }
}

void AddressBar::EnterAddressEdit()
{
    ShowAddressEdit(true);
    // ShowAddressEdit returns early when already in edit state; also ensure the cache is refreshed here
    ClearAutoCompleteCache();
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetSel(0, -1);
        m_pRichEdit->SetFocus();
    }
}

bool AddressBar::IsEditing() const
{
    return (m_pRichEdit != nullptr) && m_pRichEdit->IsVisible();
}

void AddressBar::ResetEditText(bool bSetFocus)
{
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetTextNoEvent(GetAddressPath());
        m_pRichEdit->SetSel(0, -1);
        if (bSetFocus) {
            m_pRichEdit->SetFocus();
        }
    }
}

void AddressBar::RestoreBreadcrumbFocus()
{
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindowFocused() || (pWindow->GetFocusControl() != nullptr)) {
        // Window is inactive or focus is already on another control: do not steal focus
        return;
    }
    if (m_pBarBox == nullptr) {
        return;
    }
    // Get the last visible path segment button (usually the current directory)
    for (size_t i = m_subPathBoxes.size(); i > 0; --i) {
        HBox* pBox = m_subPathBoxes[i - 1];
        if ((pBox == nullptr) || !pBox->IsVisible()) {
            continue;
        }
        Control* pBtn = pBox->GetItemAt(0);
        if ((pBtn != nullptr) && pBtn->IsVisible() && pBtn->IsEnabled()) {
            pBtn->SetFocus();
            return;
        }
    }
}

void AddressBar::EnsureSubPathControls(size_t nIndex)
{
    ASSERT(m_pBarBox != nullptr);
    if (m_pBarBox == nullptr) {
        return;
    }
    // Reuse existing controls
    if (nIndex < m_subPathBoxes.size()) {
        return;
    }
    while (m_subPathBoxes.size() <= nIndex) {
        auto pBoxOwned = std::make_unique<HBox>(GetWindow());
        HBox* pBox = pBoxOwned.get();
        if (!m_pBarBox->AddOwnedItem(std::move(pBoxOwned))) {
            return;
        }
        pBox->SetClass(GetSubPathHBoxClass());
        pBox->SetNoFocus();

        auto pDisplayNameBtnOwned = std::make_unique<Button>(GetWindow());
        Button* pDisplayNameBtn = pDisplayNameBtnOwned.get();
        if (!pBox->AddOwnedItem(std::move(pDisplayNameBtnOwned))) {
            return;
        }
        pDisplayNameBtn->SetClass(GetSubPathBtnClass());
        pDisplayNameBtn->SetTabStop(true);

        const size_t nSegmentIndex = m_subPathBoxes.size();
        pDisplayNameBtn->AttachClick([this, nSegmentIndex, pDisplayNameBtn](const EventArgs&) {
            if (nSegmentIndex < m_pathSegments.size()) {
                OnClickedSubPath(m_pathSegments[nSegmentIndex].m_fullPath);
            }
            // Give focus to the breadcrumbs after clicking a path segment (focus may be reset during navigation, so do it after navigation)
            // to support subsequent keyboard use (Home/End, Alt+Up, F6, etc.)
            if (pDisplayNameBtn->IsVisible()) {
                pDisplayNameBtn->SetFocus();
            }
            return true;
            });
        // Context menu: forward to AddressBar's kEventContextMenu event
        pDisplayNameBtn->AttachContextMenu([this, nSegmentIndex](const EventArgs&) {
            if (nSegmentIndex < m_pathSegments.size()) {
                m_clickedAddressPath = m_pathSegments[nSegmentIndex].m_fullPath;
                SendEvent(kEventContextMenu);
            }
            return true;
            });
        // Keyboard: Left/Right arrow keys move focus among breadcrumbs; Home/End jump to the first/last segment; Enter activates
        pDisplayNameBtn->AttachEvent(kEventKeyDown, [this, nSegmentIndex](const EventArgs& msg) {
            if ((msg.vkCode == kVK_LEFT) || (msg.vkCode == kVK_RIGHT)) {
                MoveSubPathFocus(nSegmentIndex, msg.vkCode == kVK_LEFT);
                return true;
            }
            if ((msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END)) {
                FocusSubPathEdge(msg.vkCode == kVK_HOME);
                return true;
            }
            if (HandleNavigationKeyDown(msg)) {
                return true;
            }
            if ((msg.vkCode == kVK_RETURN) || (msg.vkCode == kVK_SPACE)) {
                if (nSegmentIndex < m_pathSegments.size()) {
                    OnClickedSubPath(m_pathSegments[nSegmentIndex].m_fullPath);
                }
                return true;
            }
            return false;
            }, 0);

        auto pArrowBtn = std::make_unique<Button>(GetWindow());
        pArrowBtn->SetClass(GetPathSeparatorClass());
        pArrowBtn->SetNoFocus();
        pArrowBtn->SetMouseEnabled(false);
        if (!pBox->AddOwnedItem(std::move(pArrowBtn))) {
            return;
        }

        // Non-owning view: m_pBarBox owns pBox through AddOwnedItem.
        m_subPathBoxes.push_back(pBox);
    }
}

void AddressBar::MoveSubPathFocus(size_t nIndex, bool bLeft)
{
    if (nIndex >= m_subPathBoxes.size()) {
        return;
    }
    size_t nTarget = Box::InvalidIndex;
    if (bLeft) {
        for (size_t i = nIndex; i > 0; --i) {
            if (m_subPathBoxes[i - 1]->IsVisible()) {
                nTarget = i - 1;
                break;
            }
        }
    }
    else {
        for (size_t i = nIndex + 1; i < m_subPathBoxes.size(); ++i) {
            if (m_subPathBoxes[i]->IsVisible()) {
                nTarget = i;
                break;
            }
        }
    }
    if (nTarget == Box::InvalidIndex) {
        return;
    }
    HBox* pTargetBox = m_subPathBoxes[nTarget];
    Control* pBtn = pTargetBox->GetItemAt(0);
    if (pBtn != nullptr) {
        pBtn->SetFocus();
    }
}

void AddressBar::FocusSubPathEdge(bool bFirst)
{
    size_t nTarget = Box::InvalidIndex;
    if (bFirst) {
        for (size_t i = 0; i < m_subPathBoxes.size(); ++i) {
            if (m_subPathBoxes[i]->IsVisible()) {
                nTarget = i;
                break;
            }
        }
    }
    else {
        for (size_t i = m_subPathBoxes.size(); i > 0; --i) {
            if (m_subPathBoxes[i - 1]->IsVisible()) {
                nTarget = i - 1;
                break;
            }
        }
    }
    if (nTarget == Box::InvalidIndex) {
        return;
    }
    Control* pBtn = m_subPathBoxes[nTarget]->GetItemAt(0);
    if (pBtn != nullptr) {
        pBtn->SetFocus();
    }
}

bool AddressBar::NavigateToParentPath()
{
    if (m_pathSegments.size() < 2) {
        // Already at the root path
        return false;
    }
    const std::string parentPath = m_pathSegments[m_pathSegments.size() - 2].m_fullPath;
    if (parentPath.empty()) {
        return false;
    }
    if (IsEditing()) {
        ShowAddressEdit(false);
    }
    OnClickedSubPath(parentPath);
    return true;
}

bool AddressBar::HandleNavigationKeyDown(const EventArgs& msg)
{
    const bool bCtrl = (msg.modifierKey & kControl) != 0;
    const bool bAlt = (msg.modifierKey & kAlt) != 0;

    // Alt+Up: navigate to the parent directory
    if ((msg.vkCode == kVK_UP) && bAlt && !bCtrl) {
        return NavigateToParentPath();
    }
    // F6 / Ctrl+L: enter edit state and select the entire current path (consistent with Explorer behavior)
    if ((msg.vkCode == kVK_F6) || ((msg.vkCode == kVK_L) && bCtrl && !bAlt)) {
        EnterAddressEdit();
        return true;
    }
    return false;
}

void AddressBar::UpdateSubPathControls(size_t nIndex, const PathSegment& segment, bool bShowSeparator, bool bCurrent)
{
    ASSERT(nIndex < m_subPathBoxes.size());
    if (nIndex >= m_subPathBoxes.size()) {
        return;
    }
    HBox* pBox = m_subPathBoxes[nIndex];
    Button* pDisplayNameBtn = dynamic_cast<Button*>(pBox->GetItemAt(0));
    Button* pArrowBtn = dynamic_cast<Button*>(pBox->GetItemAt(1));
    if (pDisplayNameBtn == nullptr) {
        return;
    }

    std::string className = GetSubPathBtnClass();
    if (segment.m_bComputer) {
        className = "address_bar_sub_path_computer";
    }
    else if (segment.m_bRoot) {
        if (segment.m_bDrive) {
            className = GetSubPathDriveClass();
        }
        else {
            className = GetSubPathRootClass();
        }
    }
    // Current segment uses accent style; "This PC"/root node/drive letters keep their icon style to avoid losing icons
    if (bCurrent && !segment.m_bComputer && !segment.m_bRoot) {
        className = GetSubPathCurrentClass();
    }
    const std::string toolTipText = m_bEnableTooltip ? segment.m_fullPath : std::string();

    // Write only when the visual state changes, avoiding reparsing Class and text on every layout
    if (nIndex >= m_subPathButtonStates.size()) {
        m_subPathButtonStates.resize(nIndex + 1);
    }
    SubPathButtonState& buttonState = m_subPathButtonStates[nIndex];
    if (buttonState.m_className != className) {
        pDisplayNameBtn->SetClass(className);
        buttonState.m_className = className;
    }
    if (buttonState.m_displayText != segment.m_displayName) {
        pDisplayNameBtn->SetText(segment.m_displayName);
        buttonState.m_displayText = segment.m_displayName;
    }
    if (buttonState.m_toolTipText != toolTipText) {
        pDisplayNameBtn->SetToolTipText(toolTipText);
        buttonState.m_toolTipText = toolTipText;
    }
    if (pArrowBtn != nullptr) {
        pArrowBtn->SetVisible(bShowSeparator);
    }
}

std::string AddressBar::ExpandUserPath(const std::string& path) const
{
    return ExpandAddressBarUserPath(path);
}

void AddressBar::BuildPathSegments(const std::string& addressPath, std::vector<PathSegment>& segments) const
{
    std::vector<AddressBarPathSegment> utilSegments;
    BuildAddressBarPathSegments(addressPath, GetEmptyDisplayText(), utilSegments);
    segments.clear();
    segments.reserve(utilSegments.size());
    for (const AddressBarPathSegment& utilSegment : utilSegments) {
        PathSegment segment;
        segment.m_displayName = utilSegment.m_displayName;
        segment.m_fullPath = utilSegment.m_fullPath;
        segment.m_bRoot = utilSegment.m_bRoot;
        segment.m_bDrive = utilSegment.m_bDrive;
        segment.m_bComputer = utilSegment.m_bComputer;
        segments.push_back(segment);
    }
}

bool AddressBar::UpdateAddressBarControls(const std::string& addressPath, bool bForce)
{
    bool bChanged = (m_showAddressPath != addressPath);
    if (!bChanged && !bForce) {
        return false;
    }
    m_prevShowAddressPath = m_showAddressPath;
    m_showAddressPath = addressPath;
    m_addressPath = addressPath;
    m_clickedAddressPath.clear();
    if (bChanged) {
        // Directory contents may have changed after the path changed; invalidate the autocomplete cache
        ClearAutoCompleteCache();
    }

    std::vector<PathSegment> segments;
    BuildPathSegments(addressPath, segments);
    m_pathSegments.swap(segments);
    // Path segment content changed; invalidate the layout cache
    ++m_nPathVersion;

    if (m_pBarBox != nullptr) {
        for (size_t i = 0; i < m_pathSegments.size(); ++i) {
            EnsureSubPathControls(i);
        }
    }
    UpdateAddressBarControlsStatus();
    return bChanged;
}

void AddressBar::UpdateAddressBarControlsStatus()
{
    if ((m_pBarBox == nullptr) || (m_pRichEdit == nullptr)) {
        return;
    }
    UiRect rc = GetPos();
    rc.Deflate(GetPadding());
    int32_t nBarWidth = rc.Width();
    UiPadding rcPadding = m_pBarBox->GetPadding();
    nBarWidth -= (rcPadding.left + rcPadding.right);

    // When neither the path nor the available width/height changed, no need to remeasure all segments (common case when resizing the window)
    if ((m_nLayoutWidth == nBarWidth) && (m_nLayoutHeight == rc.Height()) &&
        (m_nLayoutPathVersion == m_nPathVersion) && (m_nLayoutEpochUsed == m_nLayoutEpoch)) {
        return;
    }

    // After adjusting visibility or max width, child controls in the container must be rearranged; otherwise old positions remain when width changes
    auto reArrangeSubPaths = [this]() {
        if (m_pBarBox != nullptr) {
            m_pBarBox->SetPos(m_pBarBox->GetPos());
        }
    };

    const size_t nCount = m_subPathBoxes.size();
    if ((nCount == 0) || (m_pathSegments.empty())) {
        for (HBox* pBox : m_subPathBoxes) {
            pBox->SetVisible(false);
        }
        if (m_pCollapseBtn != nullptr) {
            m_pCollapseBtn->SetVisible(false);
        }
        reArrangeSubPaths();
        m_nLayoutWidth = nBarWidth;
        m_nLayoutHeight = rc.Height();
        m_nLayoutPathVersion = m_nPathVersion;
        m_nLayoutEpochUsed = m_nLayoutEpoch;
        return;
    }

    // Restore all controls to their original widths first, then measure
    for (size_t i = 0; i < nCount; ++i) {
        HBox* pBox = m_subPathBoxes[i];
        Button* pNameBtn = dynamic_cast<Button*>(pBox->GetItemAt(0));
        if (pNameBtn != nullptr) {
            pNameBtn->SetMaxWidth(INT32_MAX, false);
        }
        pBox->SetVisible(i < m_pathSegments.size());
    }
    if (m_pCollapseBtn != nullptr) {
        m_pCollapseBtn->SetVisible(false);
    }

    std::vector<int32_t> widths;
    widths.resize(m_pathSegments.size(), 0);
    const int32_t nLastIndex = (int32_t)m_pathSegments.size() - 1;
    int32_t nTotalWidth = 0;
    const UiSize szAvailable(rc.Width(), rc.Height());
    for (size_t i = 0; i < m_pathSegments.size(); ++i) {
        HBox* pBox = m_subPathBoxes[i];
        Button* pNameBtn = dynamic_cast<Button*>(pBox->GetItemAt(0));
        Button* pSepBtn = dynamic_cast<Button*>(pBox->GetItemAt(1));
        UiPadding boxPadding = pBox->GetPadding();
        UiMargin boxMargin = pBox->GetMargin();
        int32_t nWidth = 0;
        if (pNameBtn != nullptr) {
            nWidth += pNameBtn->EstimateSize(szAvailable).cx.GetInt32();
            UiMargin nameMargin = pNameBtn->GetMargin();
            nWidth += (nameMargin.left + nameMargin.right);
        }
        nWidth += (boxPadding.left + boxPadding.right);
        nWidth += (boxMargin.left + boxMargin.right);
        if ((pSepBtn != nullptr) && (i < (size_t)nLastIndex)) {
            nWidth += pSepBtn->EstimateSize(szAvailable).cx.GetInt32();
            UiMargin sepMargin = pSepBtn->GetMargin();
            nWidth += (sepMargin.left + sepMargin.right);
        }
        widths[i] = nWidth;
        nTotalWidth += nWidth;
    }

    if ((nBarWidth <= 0) || (nTotalWidth <= nBarWidth)) {
        // Width is sufficient: show all
        for (size_t i = 0; i < nCount; ++i) {
            m_subPathBoxes[i]->SetVisible(i < m_pathSegments.size());
        }
        for (size_t i = 0; i < m_pathSegments.size(); ++i) {
            UpdateSubPathControls(i, m_pathSegments[i], i < (size_t)nLastIndex, i == (size_t)nLastIndex);
            Button* pNameBtn = dynamic_cast<Button*>(m_subPathBoxes[i]->GetItemAt(0));
            if (pNameBtn != nullptr) {
                pNameBtn->SetMaxWidth(INT32_MAX, false);
            }
        }
        if (m_pCollapseBtn != nullptr) {
            m_pCollapseBtn->SetVisible(false);
        }
        m_collapsedSegments.clear();
        reArrangeSubPaths();
        m_nLayoutWidth = nBarWidth;
        m_nLayoutHeight = rc.Height();
        m_nLayoutPathVersion = m_nPathVersion;
        m_nLayoutEpochUsed = m_nLayoutEpoch;
        return;
    }

    // Width is insufficient: determine each segment's visibility by priority
    //  1) The current segment (last one) is shown in full first;
    //  2) Next ensure the "..." collapse entry is visible; otherwise collapsed parent directories cannot be accessed;
    //  3) With remaining width, show non-current segments from the end backward (closer to the current segment has higher priority);
    //  4) The root segment has the lowest priority; if it does not fit, collapse it with the middle segments into the "..." menu.
    std::vector<bool> showFlags(m_pathSegments.size(), false);
    showFlags[nLastIndex] = true;

    Button* pCollapseBtn = m_pCollapseBtn.get();
    int32_t nCollapseWidth = 0;
    if (pCollapseBtn != nullptr) {
        nCollapseWidth = pCollapseBtn->EstimateSize(szAvailable).cx.GetInt32();
        UiMargin collapseMargin = pCollapseBtn->GetMargin();
        nCollapseWidth += (collapseMargin.left + collapseMargin.right);
    }
    const int32_t nMinLastWidth = Dpi().GetScaleInt(28);// Minimum available width of the current segment (DIP)

    bool bShowCollapse = false;
    int32_t nLastWidth = widths[nLastIndex];
    int32_t nRemain = nBarWidth - nLastWidth;
    if (nRemain >= 0) {
        // Current segment can be shown in full: sum the total width of the remaining segments
        int32_t nOthersWidth = 0;
        for (int32_t i = 0; i < nLastIndex; ++i) {
            nOthersWidth += widths[i];
        }
        if (nOthersWidth <= nRemain) {
            // Remaining segments can also all be shown (normally covered by the branch above; kept as a fallback)
            for (int32_t i = 0; i < nLastIndex; ++i) {
                showFlags[i] = true;
            }
        }
        else if (nRemain >= nCollapseWidth) {
            // "..." is needed: reserve its width, then show as many non-current segments as possible from the end backward
            bShowCollapse = true;
            int32_t nAvailable = nRemain - nCollapseWidth;
            for (int32_t i = nLastIndex - 1; i >= 0; --i) {
                if (nAvailable >= widths[i]) {
                    showFlags[i] = true;
                    nAvailable -= widths[i];
                }
                else {
                    break;
                }
            }
        }
        else if (nBarWidth >= nCollapseWidth + nMinLastWidth) {
            // Current segment fits, but "..." does not: shrink the current segment to make room for the collapse entry (still showing part of the directory name)
            bShowCollapse = true;
            nLastWidth = nBarWidth - nCollapseWidth;
        }
        // Otherwise: even "..." does not fit; show only the current segment
    }
    else if ((nLastIndex > 0) && (nBarWidth >= nCollapseWidth + nMinLastWidth)) {
        // The current segment itself exceeds the address bar width: shrink it and keep the "..." collapse entry
        bShowCollapse = true;
        nLastWidth = nBarWidth - nCollapseWidth;
    }
    else {
        // Show only the current segment, filling the available width
        nLastWidth = nBarWidth;
    }

    m_collapsedSegments.clear();
    for (size_t i = 0; i < m_pathSegments.size(); ++i) {
        HBox* pBox = m_subPathBoxes[i];
        bool bCurrent = (i == (size_t)nLastIndex);
        pBox->SetVisible(showFlags[i]);
        UpdateSubPathControls(i, m_pathSegments[i], !bCurrent, bCurrent);
        Button* pNameBtn = dynamic_cast<Button*>(pBox->GetItemAt(0));
        if (pNameBtn != nullptr) {
            if (bCurrent) {
                // The maximum width used by the current segment must subtract container padding and outer margin; overflow is truncated with an ellipsis
                UiPadding boxPadding = pBox->GetPadding();
                UiMargin boxMargin = pBox->GetMargin();
                UiMargin nameMargin = pNameBtn->GetMargin();
                int32_t nMaxWidth = nLastWidth - (boxPadding.left + boxPadding.right)
                                  - (boxMargin.left + boxMargin.right)
                                  - (nameMargin.left + nameMargin.right);
                pNameBtn->SetMaxWidth(std::max(nMaxWidth, 0), false);
            }
            else {
                pNameBtn->SetMaxWidth(INT32_MAX, false);
            }
        }
        if (!showFlags[i] && !bCurrent) {
            m_collapsedSegments.push_back(m_pathSegments[i]);
        }
    }

    if (pCollapseBtn != nullptr) {
        if (bShowCollapse) {
            // Place the collapse button before the first displayed non-current segment (or before the current segment)
            size_t nInsertIndex = (size_t)nLastIndex;
            for (size_t i = 1; i < (size_t)nLastIndex; ++i) {
                if (showFlags[i]) {
                    nInsertIndex = i;
                    break;
                }
            }
            pCollapseBtn->SetVisible(true);
            m_pBarBox->SetItemIndex(pCollapseBtn, nInsertIndex);
        }
        else {
            pCollapseBtn->SetVisible(false);
        }
    }
    reArrangeSubPaths();
    m_nLayoutWidth = nBarWidth;
    m_nLayoutHeight = rc.Height();
    m_nLayoutPathVersion = m_nPathVersion;
    m_nLayoutEpochUsed = m_nLayoutEpoch;
}

void AddressBar::InvalidateLayoutCache()
{
    // Increment the layout generation: forces a full remeasure next time even if width/height and path are unchanged (font/theme/DPI change cases)
    ++m_nLayoutEpoch;
    m_nLayoutWidth = -1;
    m_nLayoutHeight = -1;
    UpdateAddressBarControlsStatus();
}

void AddressBar::ClearAutoCompleteCache()
{
    m_autoCompleteCache.m_dirPath.clear();
    m_autoCompleteCache.m_dirNames.clear();
    m_autoCompleteCache.m_fileNames.clear();
}

void AddressBar::OnClickedSubPath(const std::string& filePath)
{
    m_clickedAddressPath = filePath;
    if (!m_clickedAddressPath.empty()) {
        SendEvent(kEventPathClick);
    }
}

std::string AddressBar::GetClickedAddressPath() const
{
    return m_clickedAddressPath.c_str();
}

void AddressBar::OnAddressBarSetFocus(Control* /*pNewFocus*/)
{
    SendEvent(kEventSetFocus);
}

bool AddressBar::IsChildControl(const Control* pControl) const
{
    const Control* p = pControl;
    while (p != nullptr) {
        if (p == this) {
            return true;
        }
        p = p->GetParent();
    }
    return false;
}

void AddressBar::OnAddressBarKillFocus(Control* pNewFocus)
{
    if (IsChildControl(pNewFocus)) {
        // Focus is still inside AddressBar (e.g. moving between edit control, reset button, breadcrumb buttons): do not commit
        return;
    }
    bool bAccepted = false;
    bool bChanged = false;
    // Keep edit state and input when the window loses activation (e.g. Alt+Tab), consistent with Explorer;
    // when focus moves to another control in the window, exit edit state and restore the breadcrumb display
    // Note: do not test whether pNewFocus is empty (hidden/disabled controls also produce empty focus)
    Window* pWindow = GetWindow();
    const bool bWindowDeactivated = (pWindow == nullptr) || !pWindow->IsWindowFocused();
    if (IsEditing()) {
        std::string addressPath = m_pRichEdit->GetText();
        if (m_bKillFocusUpdateUI) {
            bAccepted = CommitAddressPath(addressPath, !bWindowDeactivated);
        }
        else if (!bWindowDeactivated) {
            // On focus loss, restore the text to the current path (without stealing focus) and exit edit state
            ResetEditText(false);
            ShowAddressEdit(false);
        }
    }
    else {
        ShowAddressEdit(false);
    }
    bChanged = bAccepted && (GetPreviousAddressPath() != GetAddressPath());
    SendEvent(kEventKillFocus, (WPARAM)pNewFocus);
    if (bChanged) {
        SendEvent(kEventPathChanged);
    }
}

void AddressBar::OnAddressBarReturn()
{
    std::string addressPath;
    if (m_pRichEdit != nullptr) {
        addressPath = m_pRichEdit->GetText();
    }
    bool bAccepted = false;
    if (m_bReturnUpdateUI) {
        bAccepted = CommitAddressPath(addressPath, true);
    }
    SendEvent(kEventReturn);
    if (bAccepted && (GetPreviousAddressPath() != GetAddressPath())) {
        SendEvent(kEventPathChanged);
    }
}

void AddressBar::OnAddressBarEsc()
{
    if (m_bEscUpdateUI) {
        m_bUpdatingUI = true;
        ShowAddressEdit(false);
        m_bUpdatingUI = false;
    }
    SendEvent(kEventEsc);
}

bool AddressBar::CommitAddressPath(const std::string& rawPath, bool bHideEdit)
{
    if (m_bUpdatingUI) {
        return false;
    }
    std::string addressPath = rawPath;
    StringUtil::Trim(addressPath);
    // Expand "~" to the user's home directory (both business-layer validation and later display use the expanded path)
    addressPath = ExpandUserPath(addressPath);

    // Pre-commit: allow the business layer to validate/normalize the path (e.g. convert a file path to its parent directory)
    if ((m_pathChangingCallback != nullptr) && !addressPath.empty()) {
        std::string newPath = addressPath;
        bool bAccept = m_pathChangingCallback(newPath);
        if (!bAccept) {
            // Reject commit: show a control-level error state (red border), restore the edit control, and exit edit state without dispatching kEventPathChanged
            SetPathError(true);
            ResetEditText(false);
            if (bHideEdit) {
                ShowAddressEdit(false);
            }
            return false;
        }
        StringUtil::Trim(newPath);
        addressPath = newPath;
    }

    m_bUpdatingUI = true;
    if (m_pBarBox != nullptr) {
        UpdateAddressBarControls(addressPath, true);
    }
    m_addressPath = addressPath;
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetTextNoEvent(GetAddressPath());
    }
    if (bHideEdit) {
        ShowAddressEdit(false);
    }
    if (!addressPath.empty()) {
        AddPathHistory(addressPath);
    }
    // Commit succeeded: clear the error state
    SetPathError(false);
    m_bUpdatingUI = false;
    return true;
}

void AddressBar::SetAddressPath(const std::string& addressPath)
{
    // Expand "~" to the user's home directory so the displayed path matches the actual path
    const std::string expandedPath = ExpandUserPath(addressPath);
    m_addressPath = expandedPath;
    if ((m_pRichEdit != nullptr) && !IsEditing()) {
        // Do not overwrite user input in edit state
        m_pRichEdit->SetTextNoEvent(expandedPath);
    }
    if (m_pBarBox != nullptr) {
        // Do not rebuild breadcrumbs when the path is unchanged (repeatedly setting the same path is common, e.g. refreshing the view)
        bool bChanged = UpdateAddressBarControls(expandedPath, false);
        if (bChanged) {
            AddPathHistory(expandedPath);
        }
    }
}

std::string AddressBar::GetAddressPath() const
{
    return m_addressPath.c_str();
}

std::string AddressBar::GetPreviousAddressPath() const
{
    return m_prevShowAddressPath.c_str();
}

void AddressBar::ShowCollapsedPathMenu()
{
    if (m_collapsedSegments.empty() || (m_pCollapseBtn == nullptr) || (GetWindow() == nullptr)) {
        return;
    }
    UiRect rcCollapse = m_pCollapseBtn->GetPos();
    GetWindow()->ClientToScreen(rcCollapse);

    Menu* pMenu = new Menu(GetWindow(), m_pCollapseBtn.get());
    pMenu->SetSkinFolder(std::string(DUI_PUBLIC_RES_DIR) + std::string("/address_bar/"));
    std::vector<PathSegment> collapsed = m_collapsedSegments;
    pMenu->AttachMenuItemActivated([this, collapsed](const std::string& /*menuName*/, int32_t /*nMenuLevel*/,
                                                     const std::string& /*itemName*/, size_t nItemIndex) {
        if (nItemIndex < collapsed.size()) {
            OnClickedSubPath(collapsed[nItemIndex].m_fullPath);
        }
    });
    pMenu->ShowMenu("address_bar_menu.xml",
                    UiPoint(rcCollapse.left, rcCollapse.bottom),
                    MenuPopupPosType::LEFT_TOP_N);
    // Menu exposes only legacy raw AddMenuItem; add through its owned layout ListBox instead.
    ListBox* pMenuListBox = GetMenuLayoutListBox(pMenu);
    if (pMenuListBox == nullptr) {
        return;
    }
    std::vector<MenuItem*> menuItems;
    int32_t nMaxItemWidth = 0;
    // Minimum width of menu items (DIP, converted by DPI to layout units)
    const int32_t nMinItemWidth = Dpi().GetScaleInt(120);
    for (const PathSegment& segment : collapsed) {
        auto pMenuItemOwned = std::make_unique<MenuItem>(GetWindow());
        MenuItem* pMenuItem = pMenuItemOwned.get();
        pMenuItem->SetClass("menu_element");

        // Text in menu items must be displayed by a Label control (with direct SetText the item has no child control and width becomes 0)
        auto pLabelOwned = std::make_unique<Label>(GetWindow());
        Label* pLabel = pLabelOwned.get();
        pLabel->SetClass("menu_text");
        pLabel->SetText(segment.m_displayName);
        pLabel->SetMouseEnabled(false);
        pLabel->SetKeyboardEnabled(false);
        if (!pMenuItem->AddOwnedItem(std::move(pLabelOwned))) {
            continue;
        }

        // Compute menu item width from the actual text width, avoiding truncated long directory names from a fixed width
        // ("menu_element" width is auto; when created dynamically the width cannot be computed and the menu width becomes 0, so it must be set explicitly)
        // EstimateText returns units used by layout (already DPI-scaled), so no additional DPI scaling is needed when setting it
        const UiSize szText = pLabel->EstimateText(UiSize(INT32_MAX, INT32_MAX));
        const UiPadding rcItemPadding = pMenuItem->GetControlPadding();
        int32_t nItemWidth = szText.cx + rcItemPadding.left + rcItemPadding.right;
        nItemWidth = std::max(nItemWidth, nMinItemWidth);
        pMenuItem->SetFixedWidth(UiFixedInt(nItemWidth), true, false);
        nMaxItemWidth = std::max(nMaxItemWidth, nItemWidth);

        if (!pMenuListBox->AddOwnedItem(std::move(pMenuItemOwned))) {
            continue;
        }
        menuItems.push_back(pMenuItem);
    }
    // All menu items use the maximum width uniformly so widths are consistent and text is aligned
    for (MenuItem* pMenuItem : menuItems) {
        pMenuItem->SetFixedWidth(UiFixedInt(nMaxItemWidth), true, false);
    }
    // Menu items are added dynamically after display; recompute the menu size and position
    pMenu->RefreshMenuLayout();
}

void AddressBar::ShowPathHistoryMenu()
{
    if (!m_bHistoryEnabled || m_pathHistory.empty() || (GetWindow() == nullptr)) {
        return;
    }
    UiRect rcBtn(0, 0, 0, 0);
    if (m_pHistoryBtn != nullptr) {
        rcBtn = m_pHistoryBtn->GetPos();
        GetWindow()->ClientToScreen(rcBtn);
    }

    Menu* pMenu = new Menu(GetWindow(), m_pHistoryBtn.get());
    pMenu->SetSkinFolder(std::string(DUI_PUBLIC_RES_DIR) + std::string("/address_bar/"));
    std::vector<UiString> history = m_pathHistory;
    pMenu->AttachMenuItemActivated([this, history](const std::string& /*menuName*/, int32_t /*nMenuLevel*/,
                                                   const std::string& /*itemName*/, size_t nItemIndex) {
        if (nItemIndex < history.size()) {
            OnClickedSubPath(history[nItemIndex].c_str());
        }
    });
    pMenu->ShowMenu("address_bar_menu.xml",
                    UiPoint(rcBtn.left, rcBtn.bottom),
                    MenuPopupPosType::RIGHT_TOP);

    // Menu exposes only legacy raw AddMenuItem; add through its owned layout ListBox instead.
    ListBox* pMenuListBox = GetMenuLayoutListBox(pMenu);
    if (pMenuListBox == nullptr) {
        return;
    }
    // Show at most the 10 most recently used history paths
    const int32_t nMaxCount = 10;
    const int32_t nMinItemWidth = Dpi().GetScaleInt(120);
    int32_t nMaxItemWidth = 0;
    std::vector<MenuItem*> menuItems;
    for (size_t i = 0; (i < m_pathHistory.size()) && ((int32_t)i < nMaxCount); ++i) {
        auto pMenuItemOwned = std::make_unique<MenuItem>(GetWindow());
        MenuItem* pMenuItem = pMenuItemOwned.get();
        pMenuItem->SetClass("menu_element");
        auto pLabelOwned = std::make_unique<Label>(GetWindow());
        Label* pLabel = pLabelOwned.get();
        pLabel->SetClass("menu_text");
        pLabel->SetText(m_pathHistory[i].c_str());
        pLabel->SetMouseEnabled(false);
        pLabel->SetKeyboardEnabled(false);
        if (!pMenuItem->AddOwnedItem(std::move(pLabelOwned))) {
            continue;
        }

        const UiSize szText = pLabel->EstimateText(UiSize(INT32_MAX, INT32_MAX));
        const UiPadding rcItemPadding = pMenuItem->GetControlPadding();
        int32_t nItemWidth = std::max(szText.cx + rcItemPadding.left + rcItemPadding.right, nMinItemWidth);
        pMenuItem->SetFixedWidth(UiFixedInt(nItemWidth), true, false);
        nMaxItemWidth = std::max(nMaxItemWidth, nItemWidth);

        if (!pMenuListBox->AddOwnedItem(std::move(pMenuItemOwned))) {
            continue;
        }
        menuItems.push_back(pMenuItem);
    }
    for (MenuItem* pMenuItem : menuItems) {
        pMenuItem->SetFixedWidth(UiFixedInt(nMaxItemWidth), true, false);
    }
    pMenu->RefreshMenuLayout();
}

void AddressBar::ShowDefaultContextMenu(const UiPoint& ptMouse)
{
    if (GetWindow() == nullptr) {
        return;
    }
    UiPoint ptScreen = ptMouse;
    GetWindow()->ClientToScreen(ptScreen);

    std::string clickedPath = m_clickedAddressPath.c_str();
    if (clickedPath.empty()) {
        clickedPath = GetAddressPath();
    }

    Menu* pMenu = new Menu(GetWindow(), this);
    pMenu->SetSkinFolder(std::string(DUI_PUBLIC_RES_DIR) + std::string("/address_bar/"));
    pMenu->AttachMenuItemActivated([this, clickedPath](const std::string& /*menuName*/, int32_t /*nMenuLevel*/,
                                                       const std::string& /*itemName*/, size_t nItemIndex) {
        if (nItemIndex == 0) {
            // Copy full path
            Clipboard::SetClipboardText(StringConvert::TToUTF8(clickedPath));
        }
        else if (nItemIndex == 1) {
            // Show in File Explorer (Windows platform)
#if defined(DUI_BUILD_FOR_WIN)
            std::string params = "/select,\"";
            params += clickedPath;
            params += "\"";
            std::wstring paramsW = StringConvert::TToWString(params);
            ::ShellExecuteW(nullptr, L"open", L"explorer.exe", paramsW.c_str(), nullptr, SW_SHOWNORMAL);
#endif
        }
        else if (nItemIndex == 2) {
            // Open parent directory
            FilePath parentPath = FilePath(clickedPath).GetParentPath();
            if (!parentPath.IsEmpty() && parentPath.IsExistsDirectory()) {
                OnClickedSubPath(parentPath.ToString());
            }
        }
    });
    pMenu->ShowMenu("address_bar_menu.xml", ptScreen, MenuPopupPosType::LEFT_TOP_N);

    // Menu exposes only legacy raw AddMenuItem; add through its owned layout ListBox instead.
    ListBox* pMenuListBox = GetMenuLayoutListBox(pMenu);
    if (pMenuListBox == nullptr) {
        return;
    }
    const int32_t nMinItemWidth = Dpi().GetScaleInt(120);
    const std::string itemTexts[] = { "STRID_ADDRESS_BAR_COPY_PATH",
                                  "STRID_ADDRESS_BAR_REVEAL",
                                  "STRID_ADDRESS_BAR_OPEN_PARENT" };
    int32_t nMaxItemWidth = 0;
    std::vector<MenuItem*> menuItems;
    for (const std::string& textId : itemTexts) {
        auto pMenuItemOwned = std::make_unique<MenuItem>(GetWindow());
        MenuItem* pMenuItem = pMenuItemOwned.get();
        pMenuItem->SetClass("menu_element");
        auto pLabelOwned = std::make_unique<Label>(GetWindow());
        Label* pLabel = pLabelOwned.get();
        pLabel->SetClass("menu_text");
        pLabel->SetTextId(textId);
        pLabel->SetMouseEnabled(false);
        pLabel->SetKeyboardEnabled(false);
        if (!pMenuItem->AddOwnedItem(std::move(pLabelOwned))) {
            continue;
        }

        const UiSize szText = pLabel->EstimateText(UiSize(INT32_MAX, INT32_MAX));
        const UiPadding rcItemPadding = pMenuItem->GetControlPadding();
        int32_t nItemWidth = std::max(szText.cx + rcItemPadding.left + rcItemPadding.right, nMinItemWidth);
        pMenuItem->SetFixedWidth(UiFixedInt(nItemWidth), true, false);
        nMaxItemWidth = std::max(nMaxItemWidth, nItemWidth);

        if (!pMenuListBox->AddOwnedItem(std::move(pMenuItemOwned))) {
            continue;
        }
        menuItems.push_back(pMenuItem);
    }
    for (MenuItem* pMenuItem : menuItems) {
        pMenuItem->SetFixedWidth(UiFixedInt(nMaxItemWidth), true, false);
    }
    pMenu->RefreshMenuLayout();
}

bool AddressBar::HandleEditKeyDown(const EventArgs& msg)
{
    // Do not handle navigation keys after the edit control is hidden (delayed messages or residual focus may still deliver key events)
    if (!IsEditing()) {
        return false;
    }
    // Edit state also supports Alt+Up for parent, F6/Ctrl+L for select-all (Home/End are left to the edit control for cursor movement)
    if (HandleNavigationKeyDown(msg)) {
        return true;
    }
    if (msg.vkCode == kVK_TAB) {
        // Tab completion: when the popup is open use the current selection (defaults to the first item if not navigated); otherwise regenerate candidates from current input and complete the first item
        size_t nIndex = Box::InvalidIndex;
        if ((m_pFlyout != nullptr) && m_pFlyout->IsOpen()) {
            nIndex = m_pFlyout->GetSelectedIndex();
        }
        else {
            const std::string editText = (m_pRichEdit != nullptr) ? m_pRichEdit->GetText() : std::string();
            BuildAutoCompleteCandidates(editText);
            nIndex = 0;
        }
        if ((nIndex == Box::InvalidIndex) || (nIndex >= m_candidates.size())) {
            nIndex = 0;
        }
        if (nIndex < m_candidates.size()) {
            std::string completedPath = m_candidates[nIndex].c_str();
            // When the completion result is an existing directory, append a path separator to allow continuing with the next path level
            FilePath completedFilePath(completedPath);
            if (completedFilePath.IsExistsDirectory()) {
                completedFilePath.FormatPathAsDirectory();
                completedPath = completedFilePath.ToString();
            }
            if (m_pRichEdit != nullptr) {
                m_pRichEdit->SetTextNoEvent(completedPath);
                m_pRichEdit->SetSel(m_pRichEdit->GetTextLength(), m_pRichEdit->GetTextLength());
            }
            // Close the candidate popup after completing to avoid immediately showing the next-level candidate list
            CloseAutoCompletePopup();
        }
        else if (GetWindow() != nullptr) {
            // No completable candidates: discard current input and move focus to the next control
            // (Restore the current path first to avoid committing a partial path on focus loss and triggering navigation or showing an error state)
            ResetEditText();
            GetWindow()->SetNextTabControl(true);
        }
        return true;
    }
    if ((m_pFlyout == nullptr) || !m_pFlyout->IsOpen()) {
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
    if (msg.vkCode == kVK_ESCAPE) {
        CloseAutoCompletePopup();
        return true;
    }
    if (msg.vkCode == kVK_RETURN) {
        if (m_bUserNavigated) {
            const size_t nIndex = m_pFlyout->GetSelectedIndex();
            if (nIndex != Box::InvalidIndex && nIndex < m_candidates.size()) {
                if (m_pRichEdit != nullptr) {
                    m_pRichEdit->SetTextNoEvent(m_candidates[nIndex].c_str());
                    m_pRichEdit->SetSel(m_pRichEdit->GetTextLength(), m_pRichEdit->GetTextLength());
                }
                CloseAutoCompletePopup();
                bool bAccepted = CommitAddressPath(m_candidates[nIndex].c_str(), true);
                SendEvent(kEventReturn);
                if (bAccepted && (GetPreviousAddressPath() != GetAddressPath())) {
                    SendEvent(kEventPathChanged);
                }
                return true;
            }
        }
        return false;
    }
    return false;
}

void AddressBar::UpdateAutoCompletePopup()
{
    if (m_bUpdatingPopup) {
        return;
    }
    m_bUpdatingPopup = true;
    m_bUserNavigated = false;
    const std::string editText = (m_pRichEdit != nullptr) ? m_pRichEdit->GetText() : std::string();
    BuildAutoCompleteCandidates(editText);
    const int32_t nHighlightChars = static_cast<int32_t>(editText.size());
    if (m_candidates.empty()) {
        CloseAutoCompletePopup();
    }
    else if ((m_pFlyout != nullptr) && m_pFlyout->IsOpen()) {
        m_pFlyout->SetHighlightChars(nHighlightChars);
        m_pFlyout->UpdateItems(m_candidates, 0);
    }
    else {
        // Width matches the address bar client area (GetPos is in physical pixels)
        int32_t nWidth = GetPos().Width();
        if (nWidth > 0) {
            Window* pOwnerWindow = GetWindow();
            if (pOwnerWindow != nullptr) {
                nWidth = pOwnerWindow->Dpi().GetDipSizeFromClientSize(nWidth);
            }
            AutoCompleteFlyout* pFlyout = new AutoCompleteFlyout(GetWindow());
            pFlyout->SetHighlightChars(nHighlightChars);
            pFlyout->AttachItemSelect(UiBind(this, [this](size_t nIndex) {
                if (nIndex < m_candidates.size()) {
                    if (m_pRichEdit != nullptr) {
                        m_pRichEdit->SetTextNoEvent(m_candidates[nIndex].c_str());
                        m_pRichEdit->SetSel(m_pRichEdit->GetTextLength(), m_pRichEdit->GetTextLength());
                    }
                    CloseAutoCompletePopup();
                    bool bAccepted = CommitAddressPath(m_candidates[nIndex].c_str(), true);
                    SendEvent(kEventReturn);
                    if (bAccepted && (GetPreviousAddressPath() != GetAddressPath())) {
                        SendEvent(kEventPathChanged);
                    }
                }
                }, std::placeholders::_1));
            pFlyout->AttachClosed(UiBind(this, [this, pFlyout](Flyout::CloseReason /*reason*/) {
                if (m_pFlyout == pFlyout) {
                    m_pFlyout = nullptr;
                }
                }, std::placeholders::_1));
            if (pFlyout->ShowAt(this, m_candidates, 0, nWidth, Flyout::Placement::Bottom)) {
                m_pFlyout = pFlyout;
            }
        }
    }
    m_bUpdatingPopup = false;
}

void AddressBar::CloseAutoCompletePopup()
{
    if (m_pFlyout != nullptr) {
        AutoCompleteFlyout* pFlyout = m_pFlyout;
        m_pFlyout = nullptr;
        pFlyout->Dismiss();
    }
    m_bUserNavigated = false;
}

void AddressBar::BuildAutoCompleteCandidates(const std::string& input)
{
    m_candidates.clear();
    if (input.empty()) {
        return;
    }
    // Prefix matching (Windows paths are case-insensitive)
    auto MatchPrefix = [](const std::string& text, const std::string& prefix) {
        if (text.size() < prefix.size()) {
            return false;
        }
#if defined(DUI_BUILD_FOR_WIN)
        return StringUtil::IsEqualNoCase(text.substr(0, prefix.size()), prefix);
#else
        return text.compare(0, prefix.size(), prefix.c_str()) == 0;
#endif
    };
    auto AddCandidate = [this](const std::string& path) {
        const std::string candidate = path;
        for (const UiString& exist : m_candidates) {
            // Windows paths are case-insensitive
            if (StringUtil::IsEqualNoCase(exist.c_str(), candidate.c_str())) {
                return;
            }
        }
        m_candidates.push_back(candidate.c_str());
    };

    // 1. History matching (up to 10 entries)
    if (m_bHistoryEnabled) {
        int32_t nHistoryCount = 0;
        for (const UiString& historyPath : m_pathHistory) {
            if (nHistoryCount >= 10) {
                break;
            }
            const std::string historyText = historyPath.c_str();
            if (MatchPrefix(historyText, input)) {
                AddCandidate(historyText);
                ++nHistoryCount;
            }
        }
    }

    // 2. File system completion: enumerate same-named subdirectories/files under the "directory part" (up to 10 entries)
    const size_t nSep = input.find_last_of("\\/");
    std::string dirPart;
    std::string namePart;
    if (nSep == std::string::npos) {
#if defined(DUI_BUILD_FOR_WIN)
        // Drive letter only (e.g. "C:"): use the drive root as the directory part and complete items under the root directory
        if ((input.size() >= 2) && (input[1] == ':')) {
            dirPart = input.substr(0, 2) + "\\";
            namePart = input.substr(2);
        }
        else {
            return;
        }
#else
        return;
#endif
    }
    else if (nSep == 0) {
        return;
    }
    else {
        dirPart = input.substr(0, nSep + 1);
        namePart = input.substr(nSep + 1);
    }
    if (m_autoCompleteCache.m_dirPath != dirPart) {
        // Re-enumerate when directory contents change; reuse the cache for consecutive input within the same directory to avoid scanning on every keystroke
        m_autoCompleteCache.m_dirPath = dirPart;
        m_autoCompleteCache.m_dirNames.clear();
        m_autoCompleteCache.m_fileNames.clear();
        if (!ScanDirectoryNames(dirPart, m_autoCompleteCache.m_dirNames, m_autoCompleteCache.m_fileNames)) {
            // Directory does not exist or cannot be read: do not cache the result; retry on next input
            m_autoCompleteCache.m_dirPath.clear();
        }
    }
    int32_t nFileSystemCount = 0;
    for (const std::string& name : m_autoCompleteCache.m_dirNames) {
        if (nFileSystemCount >= 10) {
            break;
        }
        if (MatchPrefix(name, namePart)) {
            AddCandidate(dirPart + name);
            ++nFileSystemCount;
        }
    }
    for (const std::string& name : m_autoCompleteCache.m_fileNames) {
        if (nFileSystemCount >= 10) {
            break;
        }
        if (MatchPrefix(name, namePart)) {
            AddCandidate(dirPart + name);
            ++nFileSystemCount;
        }
    }
}

bool AddressBar::ScanDirectoryNames(const std::string& dirPath, std::vector<std::string>& dirNames, std::vector<std::string>& fileNames)
{
    std::error_code ec;
    const std::filesystem::path path(StringConvert::TToWString(dirPath));
    if (!std::filesystem::is_directory(path, ec)) {
        return false;
    }
    const auto options = std::filesystem::directory_options::skip_permission_denied;
    const std::filesystem::directory_iterator end;
    size_t nScanned = 0;
    for (std::filesystem::directory_iterator it(path, options, ec); !ec && (it != end); it.increment(ec)) {
        if (nScanned >= kMaxAutoCompleteScanCount) {
            // Limit the scan count per operation to avoid blocking input on the first scan of huge directories
            break;
        }
        ++nScanned;
#if defined(DUI_BUILD_FOR_WIN)
        std::string name = StringConvert::WStringToT(it->path().filename().native());
#else
        std::string name = it->path().filename().native();
#endif
        if (name.empty()) {
            continue;
        }
        std::error_code typeEc;
        if (it->is_directory(typeEc)) {
            dirNames.push_back(name);
        }
        else {
            fileNames.push_back(name);
        }
    }
    if (ec) {
        // Iteration failed midway: do not cache partial results; let the caller rescan next time
        dirNames.clear();
        fileNames.clear();
        return false;
    }
    std::sort(dirNames.begin(), dirNames.end());
    std::sort(fileNames.begin(), fileNames.end());
    return true;
}

bool AddressBar::OnDropData(const EventArgs& msg)
{
    if (!m_bEnableDropNavigation || (msg.lParam == 0)) {
        return false;
    }
    std::vector<std::string> fileList;
#if defined(DUI_BUILD_FOR_WIN)
    if (msg.wParam == kControlDropTypeWindows) {
        const ControlDropData_Windows* pData = (const ControlDropData_Windows*)msg.lParam;
        if (pData != nullptr) {
            fileList = pData->m_fileList;
        }
    }
#endif
    if (fileList.empty()) {
        return false;
    }

    // Multiple file drop: prefer navigating to the first existing directory; if none, navigate to the parent directory of the first existing file
    std::string dropDirectory;
    for (const std::string& filePath : fileList) {
        FilePath path(filePath);
        if (path.IsExistsDirectory()) {
            dropDirectory = path.ToString();
            break;
        }
    }
    if (dropDirectory.empty()) {
        for (const std::string& filePath : fileList) {
            FilePath path(filePath);
            if (!path.IsExistsPath()) {
                continue;
            }
            FilePath parentPath = path.GetParentPath();
            if (parentPath.IsExistsDirectory()) {
                dropDirectory = parentPath.ToString();
                break;
            }
        }
    }
    if (dropDirectory.empty()) {
        return false;
    }

    ShowAddressEdit(true);
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetTextNoEvent(dropDirectory);
    }
    bool bAccepted = CommitAddressPath(dropDirectory, true);
    SendEvent(kEventReturn);
    if (bAccepted && (GetPreviousAddressPath() != GetAddressPath())) {
        SendEvent(kEventPathChanged);
    }
    return true;
}

}//namespace ui
