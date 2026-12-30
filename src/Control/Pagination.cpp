#include "dui/Control/Pagination.h"
#include "dui/Control/Button.h"
#include "dui/Control/CheckBox.h"
#include "dui/Control/Combo.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>

namespace ui
{

Pagination::Pagination(Window* pWindow) :
    BaseClass(pWindow),
    m_nPageCount(0),
    m_nCurrentPage(1),
    m_nTotalCount(0),
    m_nPageSize(0),
    m_nMaxVisibleCount(7),
    m_bShowPrevNext(true),
    m_bShowFirstLast(false),
    m_strPrevText("‹"),
    m_strNextText("›"),
    m_strFirstText("«"),
    m_strLastText("»"),
    m_strEllipsisText("…"),
    m_strButtonClass("pagination_page"),
    m_nButtonWidth(32),
    m_nButtonHeight(32),
    m_bRebuildPending(false),
    m_bMuteEvent(false),
    m_bShowPageSize(false),
    m_pageSizeOptions({ 10, 20, 50, 100 }),
    m_strPageSizeClass("pagination_page_size"),
    m_strPageSizeFormat("%d"),
    m_nPageSizeWidth(112),
    m_rebuildFlag()
{
}

Pagination::~Pagination()
{
    // Cancel the pending rebuild timer
    m_rebuildFlag.Cancel();
}

std::string Pagination::GetType() const
{
    return DUI_CTR_PAGINATION;
}

void Pagination::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    const std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "page_count") || (strName == "total_page")) {
        SetPageCount(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "current_page") || (strName == "page")) {
        SetCurrentPageNoEvent(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "total_count") {
        m_nTotalCount = StringUtil::StringToInt32(strValue);
        if (m_nTotalCount < 0) {
            m_nTotalCount = 0;
        }
        if ((m_nTotalCount > 0) && (m_nPageSize > 0)) {
            SetPageCount((m_nTotalCount + m_nPageSize - 1) / m_nPageSize);
        }
    }
    else if (strName == "page_size") {
        m_nPageSize = StringUtil::StringToInt32(strValue);
        if (m_nPageSize < 0) {
            m_nPageSize = 0;
        }
        if ((m_nTotalCount > 0) && (m_nPageSize > 0)) {
            SetPageCount((m_nTotalCount + m_nPageSize - 1) / m_nPageSize);
        }
    }
    else if ((strName == "show_page_size") || (strName == "showpagesize")) {
        SetShowPageSize(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "page_size_options") || (strName == "pagesizeoptions")) {
        SetPageSizeOptions(strValue);
    }
    else if ((strName == "page_size_format") || (strName == "pagesizeformat")) {
        SetPageSizeFormat(strValue);
    }
    else if ((strName == "page_size_format_id") || (strName == "pagesizeformatid")) {
        SetPageSizeFormatId(strValue);
    }
    else if ((strName == "page_size_class") || (strName == "pagesizeclass")) {
        SetPageSizeClass(strValue);
    }
    else if ((strName == "page_size_width") || (strName == "pagesizewidth")) {
        SetPageSizeWidth(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "max_visible_count") || (strName == "maxvisiblecount")) {
        SetMaxVisibleCount(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "show_prev_next") || (strName == "showprevnext")) {
        m_bShowPrevNext = StringUtil::IsValueTrue(strValue);
        RequestRebuild();
    }
    else if ((strName == "show_first_last") || (strName == "showfirstlast")) {
        m_bShowFirstLast = StringUtil::IsValueTrue(strValue);
        RequestRebuild();
    }
    else if ((strName == "prev_text") || (strName == "prevtext")) {
        m_strPrevText = strValue;
        RequestRebuild();
    }
    else if ((strName == "next_text") || (strName == "nexttext")) {
        m_strNextText = strValue;
        RequestRebuild();
    }
    else if ((strName == "first_text") || (strName == "firsttext")) {
        m_strFirstText = strValue;
        RequestRebuild();
    }
    else if ((strName == "last_text") || (strName == "lasttext")) {
        m_strLastText = strValue;
        RequestRebuild();
    }
    else if ((strName == "ellipsis_text") || (strName == "ellipsistext")) {
        m_strEllipsisText = strValue;
        RequestRebuild();
    }
    else if ((strName == "button_class") || (strName == "buttonclass")) {
        SetButtonClass(strValue);
    }
    else if ((strName == "button_width") || (strName == "buttonwidth")) {
        m_nButtonWidth = StringUtil::StringToInt32(strValue);
        RequestRebuild();
    }
    else if ((strName == "button_height") || (strName == "buttonheight")) {
        m_nButtonHeight = StringUtil::StringToInt32(strValue);
        RequestRebuild();
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

// ---- Data model ----

void Pagination::ClampCurrentPage()
{
    if (m_nPageCount <= 0) {
        m_nCurrentPage = 1;
        return;
    }
    if (m_nCurrentPage < 1) {
        m_nCurrentPage = 1;
    }
    else if (m_nCurrentPage > m_nPageCount) {
        m_nCurrentPage = m_nPageCount;
    }
}

void Pagination::EmitPageChanged(int32_t nOldPage, int32_t nOldPageSize)
{
    if (m_bMuteEvent) {
        return;
    }
    // Page number is carried through pEventData (a stack temporary valid only during this synchronous dispatch)
    PaginationValue value;
    value.page = m_nCurrentPage;
    value.oldPage = nOldPage;
    value.pageSize = m_nPageSize;
    value.oldPageSize = nOldPageSize;
    SendEvent(kEventValueChanged, 0, 0, static_cast<void*>(&value));
}

void Pagination::SetPageCount(int32_t nPageCount)
{
    if (nPageCount < 0) {
        nPageCount = 0;
    }
    if (m_nPageCount == nPageCount) {
        return;
    }
    m_nPageCount = nPageCount;
    ClampCurrentPage();
    RequestRebuild();
}

void Pagination::SetCurrentPage(int32_t nPage)
{
    const int32_t nOldPage = m_nCurrentPage;
    int32_t nNewPage = nPage;
    if (m_nPageCount <= 0) {
        nNewPage = 1;
    }
    else {
        if (nNewPage < 1) {
            nNewPage = 1;
        }
        if (nNewPage > m_nPageCount) {
            nNewPage = m_nPageCount;
        }
    }
    if (nNewPage == nOldPage) {
        return;
    }
    m_nCurrentPage = nNewPage;
    RequestRebuild();
    EmitPageChanged(nOldPage, m_nPageSize);
}

void Pagination::SetCurrentPageNoEvent(int32_t nPage)
{
    const bool bOldMute = m_bMuteEvent;
    m_bMuteEvent = true;
    SetCurrentPage(nPage);
    m_bMuteEvent = bOldMute;
}

void Pagination::SetTotalCount(int32_t nTotalCount, int32_t nPageSize)
{
    m_nTotalCount = (nTotalCount < 0) ? 0 : nTotalCount;
    m_nPageSize = (nPageSize < 0) ? 0 : nPageSize;
    if ((m_nTotalCount > 0) && (m_nPageSize > 0)) {
        SetPageCount((m_nTotalCount + m_nPageSize - 1) / m_nPageSize);
    }
}

bool Pagination::Next()
{
    if (m_nCurrentPage >= m_nPageCount) {
        return false;
    }
    SetCurrentPage(m_nCurrentPage + 1);
    return true;
}

bool Pagination::Prev()
{
    if (m_nCurrentPage <= 1) {
        return false;
    }
    SetCurrentPage(m_nCurrentPage - 1);
    return true;
}

bool Pagination::GoTo(int32_t nPage)
{
    if ((nPage < 1) || (nPage > m_nPageCount)) {
        return false;
    }
    SetCurrentPage(nPage);
    return true;
}

void Pagination::SetMaxVisibleCount(int32_t nCount)
{
    if (nCount < 3) {
        nCount = 3;
    }
    if (m_nMaxVisibleCount != nCount) {
        m_nMaxVisibleCount = nCount;
        RequestRebuild();
    }
}

void Pagination::SetButtonClass(const std::string& strClass)
{
    if (m_strButtonClass != strClass) {
        m_strButtonClass = strClass;
        RequestRebuild();
    }
}

// ---- Page size selector ----

void Pagination::SetShowPageSize(bool bShow)
{
    if (m_bShowPageSize == bShow) {
        return;
    }
    m_bShowPageSize = bShow;
    RequestRebuild();
}

void Pagination::SetPageSize(int32_t nPageSize)
{
    if ((nPageSize <= 0) || (nPageSize == m_nPageSize)) {
        return;
    }
    const int32_t nOldPage = m_nCurrentPage;
    const int32_t nOldPageSize = m_nPageSize;
    m_nPageSize = nPageSize;
    if (m_nTotalCount > 0) {
        SetPageCount((m_nTotalCount + m_nPageSize - 1) / m_nPageSize);
    }
    // Return to page 1 after changing the page size
    if (m_nPageCount > 0) {
        m_nCurrentPage = 1;
    }
    RequestRebuild();
    EmitPageChanged(nOldPage, nOldPageSize);
}

void Pagination::SetPageSizeOptions(const std::vector<int32_t>& options)
{
    std::vector<int32_t> validOptions;
    for (int32_t nValue : options) {
        if ((nValue > 0) && (std::find(validOptions.begin(), validOptions.end(), nValue) == validOptions.end())) {
            validOptions.push_back(nValue);
        }
    }
    if (validOptions.empty() || (validOptions == m_pageSizeOptions)) {
        return;
    }
    m_pageSizeOptions = validOptions;
    RequestRebuild();
}

void Pagination::SetPageSizeOptions(const std::string& strOptions)
{
    std::string strValue = strOptions;
    StringUtil::ReplaceAll("|", ",", strValue);
    std::vector<int32_t> options;
    const std::vector<std::string> items = StringUtil::Split(strValue, ",");
    for (const std::string& strItem : items) {
        std::string strText = strItem;
        StringUtil::Trim(strText);
        const int32_t nValue = StringUtil::StringToInt32(strText);
        if (nValue > 0) {
            options.push_back(nValue);
        }
    }
    SetPageSizeOptions(options);
}

void Pagination::SetPageSizeFormat(const std::string& strFormat)
{
    if (m_strPageSizeFormat == strFormat) {
        return;
    }
    m_strPageSizeFormat = strFormat;
    if (m_bShowPageSize) {
        RequestRebuild();
    }
}

void Pagination::SetPageSizeFormatId(const std::string& strFormatId)
{
    if (m_strPageSizeFormatId == strFormatId) {
        return;
    }
    m_strPageSizeFormatId = strFormatId;
    if (m_bShowPageSize) {
        RequestRebuild();
    }
}

void Pagination::SetPageSizeClass(const std::string& strClass)
{
    if (m_strPageSizeClass == strClass) {
        return;
    }
    m_strPageSizeClass = strClass;
    if (m_bShowPageSize) {
        RequestRebuild();
    }
}

void Pagination::SetPageSizeWidth(int32_t nWidth)
{
    if (nWidth < 0) {
        nWidth = 0;
    }
    if (m_nPageSizeWidth == nWidth) {
        return;
    }
    m_nPageSizeWidth = nWidth;
    if (m_bShowPageSize) {
        RequestRebuild();
    }
}

std::string Pagination::FormatPageSizeText(int32_t nPageSize) const
{
    std::string strFormat = m_strPageSizeFormat;
    if (!m_strPageSizeFormatId.empty()) {
        const std::string strLangText = GlobalManager::GetTextById(m_strPageSizeFormatId);
        if (!strLangText.empty()) {
            strFormat = strLangText;
        }
    }
    if (strFormat.empty()) {
        strFormat = "%d";
    }
    // Use text replacement instead of printf to avoid undefined behavior caused by other % escapes in the format string
    const std::string strValue = StringUtil::Printf("%d", nPageSize);
    if (strFormat.find("%d") == std::string::npos) {
        return strFormat + strValue;
    }
    StringUtil::ReplaceAll("%d", strValue, strFormat);
    return strFormat;
}

Control* Pagination::CreatePageSizeCombo()
{
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || m_pageSizeOptions.empty()) {
        return nullptr;
    }

    std::vector<int32_t> options = m_pageSizeOptions;
    // When the current page size is not among the candidates, prepend it to ensure the selector shows the correct value
    if ((m_nPageSize > 0) && (std::find(options.begin(), options.end(), m_nPageSize) == options.end())) {
        options.insert(options.begin(), m_nPageSize);
    }

    Combo* pCombo = new Combo(pWindow);
    pCombo->SetClass(m_strPageSizeClass.empty() ? "pagination_page_size" : m_strPageSizeClass);
    pCombo->SetComboType(Combo::kCombo_DropList);
    if (m_nButtonHeight > 0) {
        pCombo->SetFixedHeight(UiFixedInt(m_nButtonHeight), false, true);
    }
    if (m_nPageSizeWidth > 0) {
        pCombo->SetFixedWidth(UiFixedInt(m_nPageSizeWidth), false, true);
    }
    const int32_t nDropWidth = (m_nPageSizeWidth > 0) ? m_nPageSizeWidth : 96;
    const int32_t nDropHeight = static_cast<int32_t>(options.size()) * 26 + 8;
    pCombo->SetDropBoxSize(UiSize(nDropWidth, nDropHeight), true);

    size_t nSelIndex = Box::InvalidIndex;
    for (size_t i = 0; i < options.size(); ++i) {
        const size_t nItemIndex = pCombo->AddTextItem(FormatPageSizeText(options[i]));
        pCombo->SetItemData(nItemIndex, static_cast<size_t>(options[i]));
        if (options[i] == m_nPageSize) {
            nSelIndex = nItemIndex;
        }
    }
    // When no page size is set, select the first candidate by default
    if ((nSelIndex == Box::InvalidIndex) && !options.empty()) {
        nSelIndex = 0;
        m_nPageSize = options[0];
    }
    if (nSelIndex != Box::InvalidIndex) {
        pCombo->SetCurSel(nSelIndex);
    }

    pCombo->AttachSelect([this](const EventArgs& args) -> bool {
        Combo* pSender = dynamic_cast<Combo*>(args.GetSender());
        if (pSender == nullptr) {
            return true;
        }
        const size_t nIndex = pSender->GetCurSel();
        if ((nIndex == Box::InvalidIndex) || !pSender->HasItemData(nIndex)) {
            return true;
        }
        SetPageSize(static_cast<int32_t>(pSender->GetItemData(nIndex)));
        return true;
        });

    if (!AddItem(pCombo)) {
        delete pCombo;
        return nullptr;
    }
    return pCombo;
}

void Pagination::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    // After a language change, the text of the page size candidates must be regenerated
    if (m_bShowPageSize && !m_strPageSizeFormatId.empty()) {
        RequestRebuild();
    }
}

// ---- Button rebuild ----

void Pagination::RequestRebuild()
{
    m_bRebuildPending = true;
    // Use a one-shot timer to defer the rebuild until after the current event dispatch returns,
    // avoiding deletion of a child control (page button) inside its own click event
    m_rebuildFlag.Cancel();
    std::function<void()> callback = UiBind(&Pagination::OnRebuildTimer, this);
    GlobalManager::Instance().Timer().AddTimer(m_rebuildFlag.GetWeakFlag(), callback, 1, 1);
}

void Pagination::OnRebuildTimer()
{
    if (!m_bRebuildPending) {
        return;
    }
    m_bRebuildPending = false;
    RebuildButtons();
}

std::vector<int32_t> Pagination::CalcVisiblePages() const
{
    std::vector<int32_t> pages; // 0 represents an ellipsis
    const int32_t nTotal = m_nPageCount;
    if (nTotal <= 0) {
        return pages;
    }
    int32_t nMax = m_nMaxVisibleCount;
    if (nMax < 3) {
        nMax = 3;
    }
    if (nTotal <= nMax) {
        for (int32_t i = 1; i <= nTotal; ++i) {
            pages.push_back(i);
        }
        return pages;
    }

    // Number of middle page numbers other than the first page, last page and two ellipses
    int32_t nMiddles = nMax - 4;
    if (nMiddles < 1) {
        nMiddles = 1;
    }
    const int32_t nHalf = nMiddles / 2;
    int32_t nStart = m_nCurrentPage - nHalf;
    int32_t nEnd = m_nCurrentPage + (nMiddles - nHalf - 1);

    if (nStart <= 2) {
        // Near the first page: no ellipsis on the left
        nStart = 2;
        nEnd = nStart + nMiddles - 1;
        if (nEnd > (nTotal - 1)) {
            nEnd = nTotal - 1;
        }
        pages.push_back(1);
        for (int32_t i = nStart; i <= nEnd; ++i) {
            pages.push_back(i);
        }
        if (nEnd < (nTotal - 1)) {
            pages.push_back(0);
        }
        pages.push_back(nTotal);
    }
    else if (nEnd >= (nTotal - 1)) {
        // Near the last page: no ellipsis on the right
        nEnd = nTotal - 1;
        nStart = nEnd - nMiddles + 1;
        if (nStart < 2) {
            nStart = 2;
        }
        pages.push_back(1);
        if (nStart > 2) {
            pages.push_back(0);
        }
        for (int32_t i = nStart; i <= nEnd; ++i) {
            pages.push_back(i);
        }
        pages.push_back(nTotal);
    }
    else {
        // Middle: ellipses on both sides
        pages.push_back(1);
        pages.push_back(0);
        for (int32_t i = nStart; i <= nEnd; ++i) {
            pages.push_back(i);
        }
        pages.push_back(0);
        pages.push_back(nTotal);
    }
    return pages;
}

Control* Pagination::CreateTextButton(const std::string& strText)
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    Button* pButton = new Button(pWindow);
    // Navigation / ellipsis buttons are plain Buttons and cannot use the page button class (it contains CheckBox-specific attributes such as selected_*, which Button does not recognize and would assert)
    pButton->SetClass("pagination_nav_btn");
    pButton->SetText(strText);
    if (m_nButtonWidth > 0) {
        pButton->SetFixedWidth(UiFixedInt(m_nButtonWidth), false, true);
    }
    if (m_nButtonHeight > 0) {
        pButton->SetFixedHeight(UiFixedInt(m_nButtonHeight), false, true);
    }
    if (!AddItem(pButton)) {
        delete pButton;
        return nullptr;
    }
    return pButton;
}

Control* Pagination::CreatePageButton(int32_t nPage, bool bSelected)
{
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    CheckBox* pCheckBox = new CheckBox(pWindow);
    pCheckBox->SetClass(m_strButtonClass);
    pCheckBox->SetText(StringUtil::Printf("%d", nPage));
    pCheckBox->SetSelected(bSelected);
    if (m_nButtonWidth > 0) {
        pCheckBox->SetFixedWidth(UiFixedInt(m_nButtonWidth), false, true);
    }
    if (m_nButtonHeight > 0) {
        pCheckBox->SetFixedHeight(UiFixedInt(m_nButtonHeight), false, true);
    }

    // Clicking a page number jumps to it; clicking an already selected page number triggers "deselect", so select it again
    pCheckBox->AttachSelect([this, nPage](const EventArgs& /*args*/) -> bool {
        GoTo(nPage);
        return true;
    });
    pCheckBox->AttachUnSelect([this, nPage](const EventArgs& args) -> bool {
        if (nPage == m_nCurrentPage) {
            if (CheckBox* pSender = dynamic_cast<CheckBox*>(args.GetSender())) {
                pSender->SetSelected(true);
            }
        }
        return true;
    });

    if (!AddItem(pCheckBox)) {
        delete pCheckBox;
        return nullptr;
    }
    return pCheckBox;
}

void Pagination::RebuildButtons()
{
    // Remove all old buttons first
    RemoveAllItems();
    if ((m_nPageCount <= 0) || (GetWindow() == nullptr)) {
        Invalidate();
        return;
    }

    // First page / previous page
    if (m_bShowFirstLast) {
        if (Control* pFirst = CreateTextButton(m_strFirstText)) {
            pFirst->AttachClick([this](const EventArgs& /*args*/) -> bool {
                GoTo(1);
                return true;
            });
        }
    }
    if (m_bShowPrevNext) {
        if (Control* pPrev = CreateTextButton(m_strPrevText)) {
            pPrev->AttachClick([this](const EventArgs& /*args*/) -> bool {
                Prev();
                return true;
            });
        }
    }

    // Page number buttons (including ellipses)
    const std::vector<int32_t> pages = CalcVisiblePages();
    for (int32_t nPage : pages) {
        if (nPage == 0) {
            CreateTextButton(m_strEllipsisText);
        }
        else {
            CreatePageButton(nPage, nPage == m_nCurrentPage);
        }
    }

    // Next page / last page
    if (m_bShowPrevNext) {
        if (Control* pNext = CreateTextButton(m_strNextText)) {
            pNext->AttachClick([this](const EventArgs& /*args*/) -> bool {
                Next();
                return true;
            });
        }
    }
    if (m_bShowFirstLast) {
        if (Control* pLast = CreateTextButton(m_strLastText)) {
            pLast->AttachClick([this](const EventArgs& /*args*/) -> bool {
                GoTo(m_nPageCount);
                return true;
            });
        }
    }

    // Page size selector (optional feature, hidden by default)
    if (m_bShowPageSize) {
        CreatePageSizeCombo();
    }

    Invalidate();
}

} // namespace ui
