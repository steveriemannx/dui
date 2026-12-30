#ifndef UI_CONTROL_BREADCRUMB_H_
#define UI_CONTROL_BREADCRUMB_H_

#include "dui/Core/Control.h"
#include <vector>

namespace ui {

/** Breadcrumb current item change data (used for the kEventValueChanged event; pEventData points to this struct)
*/
struct BreadcrumbValue
{
    size_t currentIndex = 0; // New current item index
    size_t oldIndex = 0;     // Current item index before the change
};

/** Breadcrumb navigation control (inherits Control, fully custom-drawn)
 *
 *  Used for navigation scenarios such as file/directory paths, site hierarchies, and settings page hierarchies:
 *  shows a row of clickable ancestor paths plus the current item, expressing "which level I am at and how to return to an upper level".
 *  Its semantics differ from AddressBar (browser address bar) and Stepper (process state machine), so it is implemented separately.
 *
 *  Data model: item texts are separated by `|`; the current item follows the last item by default,
 *  but can also be specified explicitly via the `current` attribute or the C++ API; disabled items cannot be clicked.
 *
 *  XML attributes:
 *  - item_text: item texts, separated by `|`
 *  - item_text_id: multi-language IDs for item texts, separated by `|` (automatically refreshed on language switch)
 *  - current / current_index: current item index (0-based), defaults to -1 = automatically follow the last item
 *  - separator / separator_text: separator between items, default "›"
 *  - spacing: spacing on both sides of the separator (pixels, DPI-scaled), default 4
 *  - item_padding: left/right inner padding of the item click area (pixels, DPI-scaled), default 6
 *  - item_round: corner radius of the hover/pressed capsule background (pixels, DPI-scaled), default 4
 *  - click_to_jump: whether clicking an ancestor item switches the current item, default true
 *  - disabled_items: list of disabled item indices, separated by `|` or `,`, such as "1|2"
 *  - item_color / current_color / hovered_color / pressed_color / disabled_color: text color for each state
 *  - hover_bg_color / pressed_bg_color: capsule background color for hover/pressed states (leave empty to draw no background)
 *  - separator_color: separator color
 *  - font: font ID for normal items and separators, default system_regular_14
 *  - current_font: font ID for the current item, default system_bold_14 (bold emphasis)
 *
 *  Notes: when the width is insufficient, drawing is right-aligned as a whole (cropped at the left) to keep the last/current item visible;
 *         text color priority: disabled > pressed > hovered > current > normal;
 *         interactive items draw a rounded capsule background when hovered/pressed, and the current item is distinguished by bold font.
 */
class DUI_API Breadcrumb : public Control
{
    typedef Control BaseClass;

public:
    /** Item data
    */
    struct Item
    {
        std::string text; // Item text
    };

public:
    explicit Breadcrumb(Window* pWindow);
    Breadcrumb(const Breadcrumb& r) = delete;
    Breadcrumb& operator=(const Breadcrumb& r) = delete;
    ~Breadcrumb() override;

    /** Get the control type
    */
    std::string GetType() const override;

    /** Set XML attributes
    */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Draw the breadcrumb content
    */
    void PaintStateImages(IRender* pRender) override;

    /** Refresh multi-language data bindings when the language changes
    */
    using Control::OnLanguageChanged;
    void OnLanguageChanged(bool bRedraw) override;

    /** Left mouse button down: click an ancestor item to switch the current item
    */
    bool ButtonDown(const EventArgs& msg) override;

    /** Left mouse button up: end the pressed state
    */
    bool ButtonUp(const EventArgs& msg) override;

    /** Mouse move: update the hovered item (for hover state and cursor)
    */
    bool MouseMove(const EventArgs& msg) override;

    /** Mouse leave control: clear hover/pressed states
    */
    bool MouseLeave(const EventArgs& msg) override;

public:
    /** Append an item
    */
    void AddItem(const std::string& text);

    /** Insert an item at the specified position
    */
    bool InsertItem(size_t index, const std::string& text);

    /** Remove the specified item
    */
    bool RemoveItemAt(size_t index);

    /** Clear all items (also clears the disabled set)
    */
    void ClearItems();

    /** Set items in bulk (replace all)
    */
    void SetItems(const std::vector<Item>& items);

    /** Get the number of items
    */
    size_t GetItemCount() const { return m_items.size(); }

    /** Get the specified item
    */
    const Item* GetItemAt(size_t index) const;

    /** Get all items
    */
    const std::vector<Item>& GetItems() const { return m_items; }

    /** Get the current item index (clamped to the valid range; returns 0 when empty)
    */
    size_t GetCurrentIndex() const;

    /** Set the current item index (automatically clamped; triggers the kEventValueChanged event when the index changes)
    */
    void SetCurrentIndex(size_t nIndex);

    /** Set the current item index (does not trigger events; for internal synchronization)
    */
    void SetCurrentIndexNoEvent(size_t nIndex);

    /** Jump to the specified item (returns false if the target is disabled or the index is out of range; triggers events)
    */
    bool GoTo(size_t nIndex);

    /** Jump to the specified item (does not trigger events)
    */
    bool GoToNoEvent(size_t nIndex);

    /** Set whether the specified item is disabled
    */
    void SetItemEnabled(size_t index, bool bEnabled);

    /** Get whether the specified item is available (not disabled)
    */
    bool IsItemEnabled(size_t index) const;

    /** Set disabled items in bulk (replace all)
    */
    void SetDisabledItems(const std::vector<size_t>& disabledItems);

    /** Get the list of disabled items
    */
    const std::vector<size_t>& GetDisabledItems() const { return m_disabledItems; }

    /** Set the separator text
    */
    void SetSeparator(const std::string& strSeparator);

    /** Get the separator text
    */
    const std::string& GetSeparator() const { return m_strSeparator; }

    /** Set the spacing on both sides of the separator (pixels, automatically DPI-scaled)
    */
    void SetSpacing(int32_t nSpacing);

    /** Get the spacing on both sides of the separator (unscaled raw value)
    */
    int32_t GetSpacing() const { return m_nSpacing; }

    /** Set the left/right inner padding of the item click area (pixels, automatically DPI-scaled)
    */
    void SetItemPadding(int32_t nPadding);

    /** Get the left/right inner padding of the item click area (unscaled raw value)
    */
    int32_t GetItemPadding() const { return m_nItemPadding; }

    /** Set whether clicking an ancestor item is allowed to jump
    */
    void SetClickToJump(bool bEnable);

    /** Get whether clicking an ancestor item is allowed to jump
    */
    bool IsClickToJump() const { return m_bClickToJump; }

    /** Set the clickable item color (semantic color name or color value)
    */
    void SetItemColor(const std::string& strColor);

    /** Get the clickable item color
    */
    const std::string& GetItemColor() const { return m_strItemColor; }

    /** Set the current item color
    */
    void SetCurrentColor(const std::string& strColor);

    /** Get the current item color
    */
    const std::string& GetCurrentColor() const { return m_strCurrentColor; }

    /** Set the hovered item color
    */
    void SetHoveredColor(const std::string& strColor);

    /** Get the hovered item color
    */
    const std::string& GetHoveredColor() const { return m_strHoveredColor; }

    /** Set the pressed item color
    */
    void SetPressedColor(const std::string& strColor);

    /** Get the pressed item color
    */
    const std::string& GetPressedColor() const { return m_strPressedColor; }

    /** Set the disabled item color
    */
    void SetDisabledColor(const std::string& strColor);

    /** Get the disabled item color
    */
    const std::string& GetDisabledColor() const { return m_strDisabledColor; }

    /** Set the separator color
    */
    void SetSeparatorColor(const std::string& strColor);

    /** Get the separator color
    */
    const std::string& GetSeparatorColor() const { return m_strSeparatorColor; }

    /** Set the font ID
    */
    void SetFont(const std::string& strFontId);

    /** Get the font ID
    */
    const std::string& GetFont() const { return m_strFont; }

    /** Set the current item font ID (bold emphasis)
    */
    void SetCurrentFont(const std::string& strFontId);

    /** Get the current item font ID
    */
    const std::string& GetCurrentFont() const { return m_strCurrentFont; }

    /** Set the hovered capsule background color (leave empty to draw no background)
    */
    void SetHoveredBgColor(const std::string& strColor);

    /** Get the hovered capsule background color
    */
    const std::string& GetHoveredBgColor() const { return m_strHoveredBgColor; }

    /** Set the pressed capsule background color (leave empty to draw no background)
    */
    void SetPressedBgColor(const std::string& strColor);

    /** Get the pressed capsule background color
    */
    const std::string& GetPressedBgColor() const { return m_strPressedBgColor; }

    /** Set the capsule background corner radius (pixels, automatically DPI-scaled)
    */
    void SetItemRound(int32_t nRound);

    /** Get the capsule background corner radius (unscaled raw value)
    */
    int32_t GetItemRound() const { return m_nItemRound; }

    /** Listen for current item change events
    * @param [in] callback Callback invoked after the current item changes
    * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
    * Parameter description:
    *   wParam: 3 (breadcrumb mode marker)
    *   lParam: 0
    *   pEventData: points to BreadcrumbValue (containing currentIndex / oldIndex);
    *               valid only during this callback dispatch; do not store the pointer
    */
    void AttachCurrentChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

private:
    /** Layout entry (shared by drawing and hit testing)
    */
    struct LayoutEntry
    {
        int32_t nItemIndex = -1; // Item index; -1 indicates a separator
        UiRect rc;               // Rectangle for drawing and hit testing the item/separator
    };

    /** Parse XML data binding fields (`|` separated, replace all)
    * @param [in] strValue Field value string
    * @param [in] bTranslate Whether this is multi-language ID mode (each segment is resolved via STRID from the language file)
    */
    void ParseItemsField(const std::string& strValue, bool bTranslate = false);

    /** Parse the list of disabled item indices
    */
    void ParseDisabledItems(const std::string& strValue);

    /** Dispatch the current item change event (not dispatched when m_bMuteEvent is true)
    * @param [in] nOldIndex Index before the change
    */
    void EmitCurrentChanged(size_t nOldIndex);

    /** Clamp the explicit current index to the valid range (-1 means follow the last item automatically; left unchanged)
    */
    void ClampCurrentIndex();

    /** Determine whether an item is interactive (clickable ancestor item)
    */
    bool IsItemInteractive(size_t index) const;

    /** Get whether the specified item is disabled
    */
    bool IsItemDisabled(size_t index) const;

    /** Measure text width
    * @param [in] strFontId Font ID used for measurement
    */
    int32_t MeasureTextWidth(IRender* pRender, const std::string& strText, const std::string& strFontId);

    /** Compute layout and update m_layout (called when drawing)
    */
    void BuildLayout(IRender* pRender, const UiRect& rc);

    /** Hit test: returns the item index under the mouse, or -1 if none
    */
    int32_t HitTestItem(const UiPoint& ptMouse) const;

    /** Draw text (wraps DrawStringParam)
    * @param [in] strFontId Font ID used for drawing
    */
    void DrawBreadcrumbText(IRender* pRender, const std::string& strText, const UiRect& rc, uint32_t uFormat,
                            UiColor textColor, const std::string& strFontId);

    /** Update the mouse cursor based on the hovered item
    */
    void UpdateCursor(int32_t nHoveredIndex);

private:
    /** All items
    */
    std::vector<Item> m_items;

    /** Set of disabled item indices
    */
    std::vector<size_t> m_disabledItems;

    /** Multi-language item ID string (raw value of item_text_id, re-parsed on language switch)
    */
    std::string m_strItemTextIds;

    /** Separator text
    */
    std::string m_strSeparator;

    /** Text color for each state (semantic color name or color value)
    */
    std::string m_strItemColor;
    std::string m_strCurrentColor;
    std::string m_strHoveredColor;
    std::string m_strPressedColor;
    std::string m_strDisabledColor;
    std::string m_strSeparatorColor;

    /** Capsule background color for hover / pressed states (leave empty to draw none)
    */
    std::string m_strHoveredBgColor;
    std::string m_strPressedBgColor;

    /** Font ID (normal items and separators)
    */
    std::string m_strFont;

    /** Current item font ID (bold emphasis)
    */
    std::string m_strCurrentFont;

    /** Current item index (-1 means automatically follow the last item)
    */
    int32_t m_nCurrentIndex;

    /** Spacing on both sides of the separator (raw value before DPI scaling)
    */
    int32_t m_nSpacing;

    /** Left/right inner padding of the item click area (raw value before DPI scaling)
    */
    int32_t m_nItemPadding;

    /** Capsule background corner radius (raw value before DPI scaling)
    */
    int32_t m_nItemRound;

    /** Whether clicking an ancestor item is allowed to jump
    */
    bool m_bClickToJump;

    /** Whether event dispatch is suppressed (true during NoEvent)
    */
    bool m_bMuteEvent;

    /** Currently hovered item index (-1 means none)
    */
    int32_t m_nHoveredIndex;

    /** Currently pressed item index (-1 means none)
    */
    int32_t m_nPressedIndex;

    /** Layout from the most recent draw (used for hit testing)
    */
    std::vector<LayoutEntry> m_layout;
};

} // namespace ui

#endif // UI_CONTROL_BREADCRUMB_H_
