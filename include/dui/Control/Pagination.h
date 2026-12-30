#ifndef UI_CONTROL_PAGINATION_H_
#define UI_CONTROL_PAGINATION_H_

#include "dui/Box/HBox.h"
#include "dui/Core/Callback.h"

namespace ui {

/** Page change data (used for the kEventValueChanged event; pEventData points to this structure)
*/
struct PaginationValue
{
    int32_t page = 1;           //New current page number (1-based)
    int32_t oldPage = 1;        //Page number before the change
    int32_t pageSize = 0;       //New number of items per page (0 means not enabled / unknown)
    int32_t oldPageSize = 0;    //Number of items per page before the change
};

/** Pagination control (inherits HBox, data-driven, dynamically creates page buttons)
 *
 *  Used for page navigation in reports, tables, lists, etc.: previous page / next page + page buttons,
 *  the current page button is shown in the selected state; when there are more pages than the display limit, they are collapsed with `…`,
 *  always keeping the first page / last page and the pages near the current page.
 *
 *  Skin-driven: page buttons reference styles in global.xml via `button_class` (including normal / hover / selected states),
 *  colors use semantic colors, and no hard-coded color values are used on the C++ side.
 *
 *  XML attributes:
 *  - page_count (alias total_page): total number of pages, default 0
 *  - current_page (alias page): current page number (1-based), default 1, clamped to [1, page_count]
 *  - total_count: total number of records (used together with page_size to derive page_count, optional)
 *  - page_size: number of records per page (optional; when both it and total_count are > 0, page_count is derived first)
 *  - show_page_size: whether to show the page size selector (optional feature, default false)
 *  - page_size_options: page size candidates, default 10,20,50,100 (separated by commas or |)
 *  - page_size_format / page_size_format_id: candidate text format, containing a %d placeholder (such as "%d items/page"); ID takes priority
 *  - page_size_class: skin Class referenced by the page size selector, default pagination_page_size
 *  - page_size_width: width of the page size selector (pixels, DPI-scaled), default 96
 *  - max_visible_count: maximum number of page number buttons shown in the number area (including first and last), default 7, excess pages are collapsed with `…`
 *  - show_prev_next: whether to show previous page / next page, default true
 *  - show_first_last: whether to show first page / last page buttons, default false
 *  - prev_text / next_text: previous page / next page text, default ‹ / ›
 *  - first_text / last_text: first page / last page text, default « / »
 *  - ellipsis_text: ellipsis text, default …
 *  - button_class: skin Class referenced by page buttons, default pagination_page
 *  - button_width / button_height: page button size (pixels, DPI-scaled), default 32 / 32, 0 = auto-size
 */
class DUI_API Pagination : public HBox
{
    typedef HBox BaseClass;

public:
    explicit Pagination(Window* pWindow);
    Pagination(const Pagination& r) = delete;
    Pagination& operator=(const Pagination& r) = delete;
    ~Pagination() override;

    /** Get the control type
    */
    std::string GetType() const override;

    /** Set XML attributes
    */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Called when the language changes, refreshing the text of the page size selector
    */
    using Control::OnLanguageChanged;
    void OnLanguageChanged(bool bRedraw) override;

public:
    /** Get the total number of pages
    */
    int32_t GetPageCount() const { return m_nPageCount; }

    /** Set the total number of pages (rebuilds the page buttons when it changes)
    */
    void SetPageCount(int32_t nPageCount);

    /** Get the current page number (1-based)
    */
    int32_t GetCurrentPage() const { return m_nCurrentPage; }

    /** Set the current page number (clamped to [1, page_count]; dispatches the kEventValueChanged event when it changes)
    */
    void SetCurrentPage(int32_t nPage);

    /** Set the current page number (does not trigger an event)
    */
    void SetCurrentPageNoEvent(int32_t nPage);

    /** Derive the total number of pages from the total record count and records per page (and rebuild the page buttons)
    */
    void SetTotalCount(int32_t nTotalCount, int32_t nPageSize);

    /** Go forward one page (returns false if out of range); dispatches an event when it changes
    */
    bool Next();

    /** Go back one page (returns false if out of range); dispatches an event when it changes
    */
    bool Prev();

    /** Jump to the specified page (returns false if out of range); dispatches an event when it changes
    */
    bool GoTo(int32_t nPage);

    /** Get the maximum number of page number buttons shown in the number area
    */
    int32_t GetMaxVisibleCount() const { return m_nMaxVisibleCount; }

    /** Set the maximum number of page number buttons shown in the number area
    */
    void SetMaxVisibleCount(int32_t nCount);

    /** Set the skin Class referenced by page buttons
    */
    void SetButtonClass(const std::string& strClass);

    /** Get the skin Class referenced by page buttons
    */
    std::string GetButtonClass() const { return m_strButtonClass; }

public:
    /** Whether to show the page size selector (default false)
    */
    bool IsShowPageSize() const { return m_bShowPageSize; }

    /** Set whether to show the page size selector
    */
    void SetShowPageSize(bool bShow);

    /** Get the current page size (0 means not set)
    */
    int32_t GetPageSize() const { return m_nPageSize; }

    /** Set the page size (when it changes, resets to page 1 and dispatches the kEventValueChanged event)
    * @param [in] nPageSize Number of items per page, must be > 0
    */
    void SetPageSize(int32_t nPageSize);

    /** Get the page size candidates
    */
    const std::vector<int32_t>& GetPageSizeOptions() const { return m_pageSizeOptions; }

    /** Set the page size candidates (automatically deduplicated and non-positive values filtered out)
    */
    void SetPageSizeOptions(const std::vector<int32_t>& options);

    /** Set the page size candidates (string separated by commas or |)
    */
    void SetPageSizeOptions(const std::string& strOptions);

    /** Set the text format for page size candidates (containing a %d placeholder, such as "%d items/page")
    */
    void SetPageSizeFormat(const std::string& strFormat);

    /** Set the language ID of the text format for page size candidates (takes priority over SetPageSizeFormat)
    */
    void SetPageSizeFormatId(const std::string& strFormatId);

    /** Set the skin Class referenced by the page size selector
    */
    void SetPageSizeClass(const std::string& strClass);

    /** Set the width of the page size selector (pixels, DPI-scaled; 0 = auto-size)
    */
    void SetPageSizeWidth(int32_t nWidth);

    /** Listen for the page change event
    * @param [in] callback Callback function after the page changes
    * @param [in] callbackID ID corresponding to the callback function (used to remove the callback function)
    * Parameter description:
    *   wParam: 0
    *   lParam: 0
    *   pEventData: Points to PaginationValue (containing page / oldPage / pageSize / oldPageSize),
    *               valid only during this callback dispatch; do not save this pointer
    */
    void AttachPageChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

private:
    /** Request rebuilding the page buttons (deferred via a one-shot timer until after the current event dispatch returns,
    *  to avoid deleting a child control from its own click event handler)
    */
    void RequestRebuild();

    /** Rebuild timer callback
    */
    void OnRebuildTimer();

    /** Rebuild the page buttons (first remove all buttons, then recreate them from the data)
    */
    void RebuildButtons();

    /** Calculate the page number sequence to show in the number area (0 means ellipsis)
    */
    std::vector<int32_t> CalcVisiblePages() const;

    /** Create a text button (first page / previous page / next page / last page / ellipsis)
    */
    Control* CreateTextButton(const std::string& strText);

    /** Create a page number button (CheckBox, supports selected-state highlighting)
    * @param [in] nPage Page number corresponding to the button
    * @param [in] bSelected Whether it is the current page (selected state)
    */
    Control* CreatePageButton(int32_t nPage, bool bSelected);

    /** Create a page size selector (Combo, only created when show_page_size is true)
    */
    Control* CreatePageSizeCombo();

    /** Format the display text of a page size candidate (applies page_size_format / page_size_format_id)
    */
    std::string FormatPageSizeText(int32_t nPageSize) const;

    /** Dispatch the page change event (not dispatched when m_bMuteEvent is true)
    * @param [in] nOldPage Page number before the change
    * @param [in] nOldPageSize Number of items per page before the change
    */
    void EmitPageChanged(int32_t nOldPage, int32_t nOldPageSize);

    /** Clamp the current page number to [1, page_count]
    */
    void ClampCurrentPage();

private:
    /** Total number of pages
    */
    int32_t m_nPageCount;

    /** Current page number (1-based)
    */
    int32_t m_nCurrentPage;

    /** Total number of records (optional, used to derive the total number of pages)
    */
    int32_t m_nTotalCount;

    /** Number of records per page (optional)
    */
    int32_t m_nPageSize;

    /** Maximum number of page number buttons shown in the number area
    */
    int32_t m_nMaxVisibleCount;

    /** Whether to show previous page / next page
    */
    bool m_bShowPrevNext;

    /** Whether to show first page / last page
    */
    bool m_bShowFirstLast;

    /** Previous page / next page / first page / last page / ellipsis text
    */
    std::string m_strPrevText;
    std::string m_strNextText;
    std::string m_strFirstText;
    std::string m_strLastText;
    std::string m_strEllipsisText;

    /** Skin Class referenced by page buttons
    */
    std::string m_strButtonClass;

    /** Page button width / height (raw values before DPI scaling, 0 = auto-size)
    */
    int32_t m_nButtonWidth;
    int32_t m_nButtonHeight;

    /** Whether a rebuild is pending
    */
    bool m_bRebuildPending;

    /** Whether event dispatch is suppressed (true during NoEvent)
    */
    bool m_bMuteEvent;

    /** Whether to show the page size selector
    */
    bool m_bShowPageSize;

    /** Page size candidates
    */
    std::vector<int32_t> m_pageSizeOptions;

    /** Skin Class referenced by the page size selector
    */
    std::string m_strPageSizeClass;

    /** Text format for page size candidates (containing a %d placeholder)
    */
    std::string m_strPageSizeFormat;

    /** Language ID of the text format for page size candidates (takes priority over m_strPageSizeFormat)
    */
    std::string m_strPageSizeFormatId;

    /** Width of the page size selector (raw value before DPI scaling, 0 = auto-size)
    */
    int32_t m_nPageSizeWidth;

    /** Rebuild timer cancellation flag
    */
    WeakCallbackFlag m_rebuildFlag;
};

} // namespace ui

#endif // UI_CONTROL_PAGINATION_H_
