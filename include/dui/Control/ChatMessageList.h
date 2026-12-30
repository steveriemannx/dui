#ifndef UI_CONTROL_CHATMESSAGELIST_H_
#define UI_CONTROL_CHATMESSAGELIST_H_

#include "dui/Box/ScrollBox.h"
#include "dui/Image/Image.h"
#include <vector>
#include <functional>
#include <map>
#include <memory>
#include <chrono>

namespace ui {

/** Chat message side
*/
enum class ChatMessageSide
{
    kOther = 0,   //Other party's message (left side)
    kSelf = 1,    //Own message (right side)
    kSystem = 2   //System notice (centered)
};

/** Message type
*/
enum class ChatMessageType
{
    kText = 0,    //Plain text message
    kSystem = 1,  //System notice (centered small text, no avatar)
    kImage = 2    //Image message (draws an image inside the bubble)
};

/** Message status
 *
 *  Only messages sent by yourself (ChatMessageSide::kSelf) draw status text,
 *  shown below the bubble and right-aligned to the bubble.
 */
enum class ChatMessageStatus
{
    kNone = 0,       //No status (default, no status text drawn)
    kSending = 1,    //Sending
    kFailed = 2,     //Failed to send (clicking the status area retries)
    kDelivered = 3,  //Delivered
    kRead = 4        //Read
};

/** Message hit area (used in click/right-click callbacks to distinguish which part was clicked)
*/
enum class ChatMessageHitArea
{
    kNone = 0,     //Did not hit any message
    kBubble = 1,   //Bubble area (including text inside the bubble)
    kAvatar = 2,   //Avatar area
    kStatus = 3,   //Status text area (sending/failed/delivered/read)
    kQuote = 4     //Quote block area (double-click jumps to the quoted message)
};

/** Message event parameters: callback arguments for click, right-click, and double-click
*/
struct ChatMessageEvent
{
    size_t nIndex = 0;                                       //Index of the message in the list
    int64_t id = 0;                                          //Message id
    ChatMessageStatus status = ChatMessageStatus::kNone;     //Message status
    ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;  //Hit area
    UiPoint ptMouse;                                         //Mouse position (control client coordinates)
};

/** Message click callback prototype: notification only; the return value is ignored
*/
typedef std::function<void (const ChatMessageEvent& messageEvent)> ChatMessageClickEvent;

/** Message double-click/right-click callback prototype
 *  @return true means the application layer handled it and the control skips the default behavior:
 *          double-click no longer selects the word at the clicked position; right-click no longer shows the default context menu.
 */
typedef std::function<bool (const ChatMessageEvent& messageEvent)> ChatMessageActionEvent;

/** Chat message list control (inherits ScrollBox with self-painted messages + framework scroll bar)
 *
 *  Simulates a real IM chat interface: message bubbles are laid out in left/right columns, bubble width adapts to text,
 *  avatars are colored circles (optionally with initials), optional time separators, supports scrolling and auto-scroll to bottom.
 *  Supports mouse drag text selection, double-click word selection, Ctrl+C copy, and context menu.
 *  Own messages can show send status (sending/failed/delivered/read),
 *  and click/right-click/double-click event callbacks are provided.
 *
 *  XML attributes:
 *  - avatar_size: avatar diameter (pixels, DPI-scaled), default 36
 *  - bubble_max_width: maximum bubble width (pixels, DPI-scaled), default 480
 *  - bubble_padding_h / bubble_padding_v: bubble padding (pixels, DPI-scaled), default 12 / 8
 *  - bubble_radius: bubble corner radius (pixels, DPI-scaled), default 10
 *  - bubble_spacing: spacing between adjacent messages (pixels, DPI-scaled), default 14
 *  - show_time: whether to show time separators, default true
 *  - avatar_font: avatar text font, default system_bold_14
 *  - text_font: message body font, default system_regular_14
 *  - time_font: time text font, default system_regular_12
 *  - bubble_color_self: own message bubble background color (semantic color name), default color_accent
 *  - bubble_color_other: other party's message bubble background color (semantic color name), default bg_window_card
 *  - text_color_self: own message text color (semantic color name), default color_white
 *  - text_color_other: other party's message text color (semantic color name), default text_default
 *  - avatar_color: avatar text color (semantic color name), default color_white
 *  - system_text_color: system notice text color (semantic color name), default text_muted
 *  - selection_bk_color: text selection background color (semantic color name), default bg_control_selected
 *  - selection_text_color: text selection text color (semantic color name), default text_default
 *  - show_status: whether to show message status text, default true
 *  - status_font: status text font, default system_regular_12
 *  - status_text_color: status text color (semantic color name), default text_muted
 *  - status_failed_color: status text color when sending fails (semantic color name), default color_error
 *  - scrollbar_track_color: scroll bar track color, default bg_scrollbar_normal
 *  - scrollbar_thumb_color: scroll bar thumb color, default bg_scrollbar_thumb_normal
 *  - auto_hide_scrollbar: whether to show the scroll bar only on mouse hover, default true
 *  - enable_selection: whether mouse drag text selection is allowed, default true
 *  - show_new_message_tip: whether to show the "N new messages" tip when not scrolled to the bottom, default true
 */
class DUI_API ChatMessageList : public ScrollBox
{
    typedef ScrollBox BaseClass;

public:
    /** Single message
    */
    /** A message
    *
    *  Image resource protocol:
    *  - avatarImage / imagePath are image resource paths; they can be absolute paths
    *    or relative to the "image folder" (SetImageFolder);
    *    when the image folder is empty, paths are relative to the window xml directory (consistent with normal_image on other controls).
    *  - The display size of image messages is specified by imageWidth / imageHeight (logical pixels, DPI-scaled);
    *    when both are 0, the original image size is used and limited by image_max_width / image_max_height.
    *  - Vector images such as SVG cannot report their original size; specifying the display size explicitly is recommended.
    */
    struct Message
    {
        ChatMessageSide side = ChatMessageSide::kOther;
        ChatMessageType type = ChatMessageType::kText;
        ChatMessageStatus status = ChatMessageStatus::kNone;
        int64_t id = 0;            //Unique message identifier (0 means unspecified)
        std::string text;              //Message text
        std::string avatarText;        //Avatar text (usually the first character of the name)
        std::string time;              //Time text (used for time separators)
        std::string avatarImage;       //Avatar image path (if empty, draws with avatar text)
        std::string imagePath;         //Image path for image messages (valid when type is kImage)
        int32_t imageWidth = 0;    //Image display width (<=0 means use original size)
        int32_t imageHeight = 0;   //Image display height (<=0 means use original size)
        std::string quoteText;         //Quoted message: summary of the quoted text
        std::string quoteName;         //Quoted message: nickname of the quoted sender
        int64_t quoteId = 0;       //Quoted message: id of the quoted message (>0 allows double-clicking the quote block to jump)
        bool bRecalled = false;    //Whether the message was recalled (after recall, only notice text is shown and cannot be selected or copied)
    };

public:
    explicit ChatMessageList(Window* pWindow);
    ChatMessageList(const ChatMessageList& r) = delete;
    ChatMessageList& operator=(const ChatMessageList& r) = delete;
    ~ChatMessageList() override;

    /** Gets the control type
    */
    std::string GetType() const override;

    /** Sets XML attributes
    */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Sets position: overridden to actively drive the scroll bar range in self-painted content mode
    */
    void SetPos(UiRect rc) override;

    /** Sets the associated window: overridden to enable the scroll bar
    */
    void SetWindow(Window* pWindow) override;

    /** Scroll offset changed: self-painted content must follow the framework scroll bar offset
    */
    void OnScrollOffsetChanged(const UiSize& oldScrollOffset, const UiSize& newScrollOffset) override;

    /** Paints the message list
    */
    void PaintStateImages(IRender* pRender) override;

    /** Mouse interaction: wheel scrolling and text selection
    */
    bool ButtonDown(const EventArgs& msg) override;
    bool ButtonUp(const EventArgs& msg) override;
    bool MouseMove(const EventArgs& msg) override;
    bool MouseWheel(const EventArgs& msg) override;
    bool MouseEnter(const EventArgs& msg) override;
    bool MouseLeave(const EventArgs& msg) override;
    bool ButtonDoubleClick(const EventArgs& msg) override;

    /** Keyboard: handles Ctrl+C / Ctrl+A
    */
    void HandleEvent(const EventArgs& msg) override;

public:
    /** Appends a message
     *  @return Message id (can be used later with SetMessageStatus / UpdateMessage / RemoveMessage)
    */
    int64_t AddMessage(const Message& message);

    /** Appends a message (convenience overload)
     *  @return Message id
    */
    int64_t AddMessage(ChatMessageSide side, const std::string& strText,
                       const std::string& strAvatarText = "", const std::string& strTime = "");

    /** Inserts a message at the specified position
     *  @return Message id
    */
    int64_t InsertMessage(size_t index, const Message& message);

    /** Updates message content by message id (does nothing if the id is not found)
    */
    bool UpdateMessage(int64_t id, const Message& message);

    /** Removes a message by message id (returns false if the id is not found)
    */
    bool RemoveMessage(int64_t id);

    /** Finds a message by message id
    */
    const Message* GetMessageById(int64_t id) const;

    /** Clears all messages
    */
    void ClearMessages();

    /** Gets the number of messages
    */
    size_t GetMessageCount() const { return m_messages.size(); }

    /** Gets the message at the specified index
    */
    const Message* GetMessageAt(size_t index) const;

public:
    /** Message status interfaces
    */
    /** Sets status by message id (returns false if the id is not found)
    */
    bool SetMessageStatus(int64_t id, ChatMessageStatus status);

    /** Sets status by message index (returns false if the index is out of range)
    */
    bool SetMessageStatusAt(size_t index, ChatMessageStatus status);

    /** Gets the status of the specified message (returns kNone if the index is out of range)
    */
    ChatMessageStatus GetMessageStatus(size_t index) const;

    /** Customizes the text shown for a status (pass an empty string to restore the default text)
     *
     *  Default text is obtained from multi-language resources (STRID_PUBLIC_CHAT_STATUS_*),
     *  and updates automatically after switching languages.
     */
    void SetStatusText(ChatMessageStatus status, const std::string& strText);

    /** Gets the text currently shown for a status (resolved via multi-language)
    */
    std::string GetStatusText(ChatMessageStatus status) const;

    /** Sets whether to show message status text
    */
    void SetShowStatus(bool bShowStatus);
    bool IsShowStatus() const { return m_bShowStatus; }

public:
    /** Message event callbacks
    */
    /** Clicks a message (left button pressed and released without dragging to select text in between)
     *
     *  When clicking the status area of a failed message, hitArea is kStatus and status is kFailed,
     *  allowing the application layer to resend.
     */
    void AttachMessageClick(const ChatMessageClickEvent& callback);

    /** Double-clicks a message: the default behavior selects the word at the mouse position; skipped if the callback returns true
    */
    void AttachMessageDoubleClick(const ChatMessageActionEvent& callback);

    /** Right-clicks a message: the default behavior shows the menu bound by AttachPopupMenu; skipped if the callback returns true
    */
    void AttachMessageRightClick(const ChatMessageActionEvent& callback);

    /** Scrolls to the bottom (shows the latest messages)
    */
    void ScrollToBottom();

    /** Gets the current scroll offset (pixels, vertical)
    */
    int32_t GetChatScrollPos() const { return static_cast<int32_t>(BaseClass::GetScrollPos().cy); }

    /** Sets the current scroll offset (pixels, automatically clamped)
    */
    void SetChatScrollPos(int32_t nPos);

    /** Whether to auto-scroll to the bottom (applies when appending messages), default true
     *
     *  Auto-scroll only happens when the view is already at the bottom; when the user scrolls up through history,
     *  new messages do not pull the view away but count as "unread" (see GetUnreadBelowCount).
     *  Own messages (ChatMessageSide::kSelf) are exempt: they always scroll to the bottom after appending.
    */
    void SetAutoScrollToBottom(bool bAutoScroll);
    bool IsAutoScrollToBottom() const { return m_bAutoScrollToBottom; }

    /** Whether the current view is at the bottom (allows a small pixel tolerance)
    */
    bool IsNearBottom() const;

    /** Gets the number of messages below the view that have not been seen yet
     *
     *  The unread count is derived from the "read position": a message is considered seen once it fully enters view, so scrolling down
     *  decreases the count automatically and reaches 0 at the bottom; scrolling up never increases it again.
    */
    int32_t GetUnreadBelowCount() const;

    /** Marks all current messages as read (does not change the scroll position)
    */
    void ClearUnreadBelowCount();

    /** Whether to show the "back to latest messages" tip, default true
    */
    void SetShowNewMessageTip(bool bShow);
    bool IsShowNewMessageTip() const { return m_bShowNewMessageTip; }

    /** Sets the avatar diameter (pixels, automatically DPI-scaled)
    */
    void SetAvatarSize(int32_t nSize);
    int32_t GetAvatarSize() const { return m_nAvatarSize; }

    /** Sets the maximum bubble width (pixels, automatically DPI-scaled)
    */
    void SetBubbleMaxWidth(int32_t nWidth);
    int32_t GetBubbleMaxWidth() const { return m_nBubbleMaxWidth; }

    /** Sets the bubble corner radius (pixels, automatically DPI-scaled)
    */
    void SetBubbleRadius(int32_t nRadius);
    int32_t GetBubbleRadius() const { return m_nBubbleRadius; }

    /** Sets whether to show time separators
    */
    void SetShowTime(bool bShowTime);
    bool IsShowTime() const { return m_bShowTime; }

    /** Sets the image resource directory (relative to the window xml directory); empty means use paths in messages directly
    */
    void SetImageFolder(const std::string& strFolder);
    const std::string& GetImageFolder() const { return m_strImageFolder; }

    /** Sets the maximum display size of image messages (pixels, automatically DPI-scaled)
    */
    void SetImageMaxSize(int32_t nWidth, int32_t nHeight);
    UiSize GetImageMaxSize() const { return UiSize(m_nImageMaxWidth, m_nImageMaxHeight); }

    /** Sets the quote block text color (semantic color name)
    */
    void SetQuoteTextColor(const std::string& strColor);

    /** Sets the quote block background color (semantic color name)
    */
    void SetQuoteBkColor(const std::string& strColor);

    /** Sets the recall notice text color (semantic color name)
    */
    void SetRecalledTextColor(const std::string& strColor);

    /** Sets the locate highlight stroke color (semantic color name)
    */
    void SetHighlightColor(const std::string& strColor);

    /** Recalls a message (returns false if the message id does not exist)
    *
     *  After recall, the message only shows notice text (the notice is passed by the application layer via strRecallText;
     *  if empty, the message's original text is kept unchanged); the original content is no longer shown and is excluded from text selection and copying.
    */
    bool RecallMessage(int64_t id, const std::string& strRecallText = std::string());

    /** Queries whether a message has been recalled
    */
    bool IsMessageRecalled(int64_t id) const;

    /** Scrolls to the specified message (returns false if the message id does not exist)
    */
    bool ScrollToMessage(int64_t id);

    /** Queries the message hit at the current mouse position (message id; 0 means no hit)
     *
     *  The context menu is created before the right-click callback; if the application layer wants to
     *  decide menu item availability based on "which message was clicked", it can call this interface.
    */
    int64_t GetMessageIdAtCursor();

    /** Gets the message id hit when the context menu was created (0 means no hit)
     *
     *  When a menu item is clicked the mouse has already moved onto the menu, so hit testing by mouse position is no longer accurate;
     *  the application layer should use the id from this interface when handling menu items.
    */
    int64_t GetContextMenuMessageId() const { return m_nContextMenuMessageId; }

    /** Sets the bubble background color (semantic color name)
    */
    void SetBubbleColor(ChatMessageSide side, const std::string& strColor);

    /** Sets the message text color (semantic color name)
    */
    void SetTextColor(ChatMessageSide side, const std::string& strColor);

    /** Sets the avatar text color (semantic color name)
    */
    void SetAvatarTextColor(const std::string& strColor);

    /** Sets the system notice text color (semantic color name)
    */
    void SetSystemTextColor(const std::string& strColor);

    /** Sets the selection background color (semantic color name)
    */
    void SetSelectionBkColor(const std::string& strColor);

    /** Sets the selection text color (semantic color name)
    */
    void SetSelectionTextColor(const std::string& strColor);

    /** Sets the scroll bar track color (semantic color name or color value)
    */
    void SetScrollbarTrackColor(const std::string& strColor);

    /** Sets the scroll bar thumb color (semantic color name or color value)
    */
    void SetScrollbarThumbColor(const std::string& strColor);

    /** Sets whether to show the scroll bar only on mouse hover
    */
    void SetAutoHideScrollbar(bool bAutoHide);
    bool IsAutoHideScrollbar() const { return m_bAutoHideScrollbar; }

    /** Sets whether mouse drag text selection is allowed
    */
    void SetEnableSelection(bool bEnable);
    bool IsEnableSelection() const { return m_bEnableSelection; }

public:
    /** Text selection interfaces
    */
    /** Whether there is currently selected text
    */
    bool HasSelection() const;

    /** Gets the selected text
    */
    std::string GetSelectedText() const;

    /** Clears the selection
    */
    void ClearSelection();

    /** Selects the text of all visible messages
    */
    void SelectAll();

    /** Selects all text of a message (returns false if the index is out of range or the text is empty)
    */
    bool SelectMessageText(size_t nIndex);

    /** Copies selected text to the clipboard (returns false when there is no selection)
    */
    bool CopySelectedText();

    /** Copies all message text to the clipboard
    */
    bool CopyAllText();

    /** Binds the right-click context menu (built-in menu items are "Copy/Select All")
    */
    bool AttachPopupMenu(const std::string& menuXml = std::string(),
                         const ContextMenuActionEvent& actionCallback = nullptr,
                         const ContextMenuCreatingEvent& creatingCallback = nullptr);

    /** Handles activation of a context menu item
     *
     *  When AttachPopupMenu has no callback specified, clicks on the control's built-in menu (Copy/Select All) are routed here.
     */
    void OnContextMenuAction(const std::string& strItemName);

    /** Refreshes the enabled state of context menu items based on the current state
     *
     *  The message list is read-only: "Copy" is meaningless without a selection and "Select All" is meaningless without messages,
     *  so the corresponding items are disabled here to avoid unresponsive clicks or accidentally copying everything.
     */
    void UpdateContextMenuItemEnabled(Menu* pMenu);

    /** When the context menu pops up, if there is no selection and the right-click lands on a message, selects that message
     *
     *  The framework "creates the menu first, then dispatches the right-click event to the application layer"; selecting the message inside the callback is too late,
     *  and menu item availability would remain at "no selection", so the control performs this step itself.
     */
    void PrepareContextMenuSelection();

private:
    /** Gets the visible content area height (control height minus padding)
    */
    int32_t GetVisibleHeight() const;

    /** Gets the content area width (fixed reserved scroll bar width, kept constant to avoid interacting with the scroll range)
    */
    int32_t CalcContentWidth() const;

    /** Calculates the content area width for the specified control rectangle (used to precompute content size before layout starts)
    */
    int32_t CalcContentWidthFor(const UiRect& rcControl) const;

    /** Updates message layout and placeholder control height for the control rectangle so ScrollBox can derive the correct scroll range
    */
    void UpdateContentSize(const UiRect& rcControl);

    /** Paints a single message
    */
    void PaintMessage(IRender* pRender, size_t nMessageIndex, const Message& message, const UiRect& rcMessage);

    /** Paints a time separator
    */
    void PaintTimeDivider(IRender* pRender, const std::string& strTime, const UiRect& rcDivider);

    /** Gets the rectangle of the "back to latest messages" tip (returns an empty rectangle when not shown)
    */
    UiRect GetNewMessageTipRect(IRender* pRender);

    /** Gets the text of the "back to latest messages" tip (including the unread count)
    */
    std::string GetNewMessageTipText() const;

    /** Paints the "back to latest messages" tip
    */
    void PaintNewMessageTip(IRender* pRender);

    /** Syncs selection indices after a message is inserted to prevent the selection from shifting to other messages
    */
    void SyncSelectionOnInsert(size_t nInsertIndex);

    /** Advances the "read position" based on the current scroll position: a message is considered seen once it fully enters view
     *
     *  Only computed when layout data is available; the read position increases monotonically and never moves backward when scrolling up,
     *  which distinguishes "newly arrived but not yet seen" from "seen and scrolled back up".
    */
    void UpdateReadPos();

    /** Invalidates the line-wrap cache of a message (invalidates all when nIndex is out of range)
    */
    void InvalidateLineCache(size_t nIndex);

    /** Calculates the height occupied by a single message (including status text, excluding the time separator above)
     *  @param [in] nMessageIndex Message index (for reusing the line-wrap result cache)
    */
    int32_t CalcMessageHeight(IRender* pRender, const Message& message, int32_t nContentWidth,
                             size_t nMessageIndex);

    /** Whether a time separator should be drawn for this message
    */
    bool IsTimeDividerShown(size_t nIndex) const;

    /** Ensures the layout cache is valid: recomputes heights and rebuilds the message offset table as needed
     *  @param [in] nContentWidth Content area width (when different from the cached width, all message heights are invalidated)
     *  @return Whether the layout is usable
    */
    bool EnsureLayout(IRender* pRender, int32_t nContentWidth);

    /** Gets the rectangle of a message (requires EnsureLayout first)
    */
    bool GetMessageRect(size_t nIndex, UiRect& rcMessage) const;

    /** Finds the first visible message at the specified content offset (relative to content top) (requires EnsureLayout first)
    */
    size_t FindFirstVisibleIndex(int32_t nContentOffset) const;

    /** Updates the scroll range
    */
    void UpdateScrollRange(IRender* pRender);

    /** Text line: one line after automatic word wrapping at the bubble width
     *
     *  Text painting, selection highlight, and hit testing all use this line data,
     *  so text layout and highlight boxes align precisely.
    */
    struct TextLine
    {
        int32_t nStart = 0;   //Start character index (inclusive)
        int32_t nEnd = 0;     //End character index (exclusive; newline characters are not counted)
    };

    /** Message layout information: rectangles of the bubble and text
    */
    struct BubbleLayout
    {
        UiRect rcBubble;      //Bubble rectangle
        UiRect rcText;        //Text rectangle inside the bubble
        UiRect rcAvatar;      //Avatar rectangle
        UiRect rcStatus;      //Status text rectangle (unused when bShowStatus is false)
        UiRect rcQuote;       //Quote block rectangle (unused when bHasQuote is false)
        UiRect rcImage;       //Image rectangle for image messages (unused when bHasImage is false)
        int32_t nTextWidth = 0;
        int32_t nTextHeight = 0;
        int32_t nLineHeight = 0;            //Line height of single-line text
        std::vector<TextLine> lines;        //Character ranges of each wrapped line (used when computing wrapping internally)
        const std::vector<TextLine>* pCachedLines = nullptr; //Points to cached line data on cache hit to avoid per-frame copying
        /** Gets valid line data: references the cache directly on cache hit, otherwise uses the locally computed result
        */
        const std::vector<TextLine>& GetLines() const { return (pCachedLines != nullptr) ? *pCachedLines : lines; }
        bool bShowStatus = false;
        bool bHasQuote = false;             //Whether this is a quoted message
        bool bHasImage = false;             //Whether this is an image message
        bool bRecalled = false;             //Whether the message was recalled
        bool bValid = false;
    };

    /** Line-wrap result cache: line data for the same message at the same text width only needs to be computed once
     *
     *  Painting, hit testing, and height calculation all use line data; without caching, every visible message
     *  would recompute O(log n) text measurements on every frame while scrolling.
    */
    struct LineCache
    {
        int32_t nMaxTextWidth = -1;   //Maximum text width corresponding to the cache; -1 means not cached yet
        int32_t nLineHeight = 0;      //Single-line line height
        std::vector<TextLine> lines;  //Character ranges of each wrapped line
    };

    /** Calculates the bubble layout of a message (bubble width adapts to text, height follows the wrapped lines)
     *  @param [out] layout Calculation result (including wrapped line data)
     *  @param [in] nMessageIndex Message index (for reusing the line-wrap result cache)
    */
    bool CalcBubbleLayout(IRender* pRender, const Message& message, const UiRect& rcMessage,
                          BubbleLayout& layout, size_t nMessageIndex);

    /** Calculates the maximum bubble width
    */
    int32_t CalcMaxBubbleWidth(int32_t nContentWidth) const;

    /** Calculates the natural width of text (single line)
    */
    int32_t MeasureNaturalTextWidth(IRender* pRender, const std::string& strText, const std::string& strFontId) const;

    /** Measures text height (supports multi-line wrapping)
    */
    int32_t MeasureTextHeight(IRender* pRender, const std::string& strText, int32_t nWidth, const std::string& strFontId);

    /** Draws text (named to avoid conflicting with the Windows SDK DrawText macro)
    */
    void DrawChatText(IRender* pRender, const std::string& strText, const UiRect& rc, uint32_t uFormat,
                      const std::string& strColor, const std::string& strFontId);

    /** Draws message text, drawing selected segments in the selection text color
    */
    void DrawMessageText(IRender* pRender, size_t nMessageIndex, const Message& message,
                         const BubbleLayout& layout, const std::string& strTextColor);

    /** Paints the avatar (colored circle + initial, or avatar image)
    */
    void PaintAvatar(IRender* pRender, const UiRect& rcAvatar, const std::string& strText);

    /** Paints the avatar image (used when avatarImage is non-empty)
    */
    void PaintAvatarImage(IRender* pRender, const UiRect& rcAvatar, const Message& message);

    /** Paints the quote block (summary of the quoted message)
    */
    void PaintQuote(IRender* pRender, const Message& message, const BubbleLayout& layout);

    /** Paints an image message
    */
    void PaintChatImage(IRender* pRender, const Message& message, const BubbleLayout& layout);

    /** Gets the full resource path of an image (joins the image folder)
    */
    std::string GetChatImagePath(const std::string& strPath) const;

    /** Gets (and caches) the image object
    */
    std::shared_ptr<Image> GetChatImage(const std::string& strPath);

    /** Prepares the source region of an image (the image's original size region)
     *
     *  Image::GetCurrentBitmap requires a non-empty source region; otherwise it returns nullptr directly.
    */
    void PrepareImageSource(const std::shared_ptr<Image>& pImage, UiRect& rcSource);

    /** Gets the display size of an image message
     *
     *  Prefers the size specified in the message; when unspecified, uses the image's original size, limited by the maximum size.
    */
    UiSize GetChatImageSize(const Message& message);

    /** Gets the original size of an image (returns an empty size when unavailable, e.g. for vector images)
    */
    UiSize GetChatImageOriginSize(const std::string& strPath);

    /** Whether a message participates in text selection (image and recalled messages have no selectable text)
    */
    bool IsSelectableMessage(const Message& message) const;

    /** Generates a stable color based on the avatar text
    */
    UiColor GetAvatarColor(const std::string& strText) const;

    /** Message hit testing: finds the message, hit area, and character index at the mouse position
     *  @param [out] nMessageIndex Message index
     *  @param [out] hitArea Hit area
     *  @param [out] nCharIndex Text character index (UTF-16 code unit index); -1 when not hitting the text area
     *  @return Whether a message was hit
    */
    bool HitTestMessage(const UiPoint& ptMouse, size_t& nMessageIndex,
                        ChatMessageHitArea& hitArea, int32_t& nCharIndex);

    /** Message hit testing (for drag selection): always returns the nearest character position
     *
     *  Unlike HitTestMessage, when the mouse falls in the spacing between messages, a time separator, or whitespace beside messages,
     *  the position is clamped to the nearest character (end of the previous message / start or end of this message),
     *  so drag selection can extend continuously across messages without breaking in gaps.
     */
    bool HitTestMessageClamped(const UiPoint& ptMouse, size_t& nMessageIndex, int32_t& nCharIndex);

    /** Recomputes the selection range from "anchor + drag end" and refreshes painting
    */
    void ApplySelectionRange(size_t nMessageIndex, int32_t nCharIndex);

    /** Updates auto-scroll state during drag selection: scrolls content at a fixed interval once the mouse is dragged outside the visible area
    */
    void UpdateDragAutoScroll(const UiPoint& ptMouse);

    /** Posts an auto-scroll task
    */
    void PostDragScrollTask();

    /** Auto-scroll task: scrolls one frame and recomputes the selection, re-queuing if needed
    */
    void OnDragScrollTask();

    /** Stops drag-selection auto-scrolling
    */
    void StopDragAutoScroll();

    /** Paints message status text (sending/failed/delivered/read)
    */
    void PaintStatus(IRender* pRender, const Message& message, const BubbleLayout& layout);

    /** Gets the status text color (semantic color name)
    */
    std::string GetStatusColor(ChatMessageStatus status) const;

    /** Calculates the width of a text prefix (for character positioning)
    */
    int32_t MeasureTextPrefixWidth(IRender* pRender, const std::string& strText, int32_t nCharCount,
                                    const std::string& strFontId);

    /** Calculates the width of a text range [nStart, nEnd) (for in-line character positioning)
    */
    int32_t MeasureTextRangeWidth(IRender* pRender, const std::string& strText, int32_t nStart, int32_t nEnd,
                                  const std::string& strFontId);

    /** Gets the single-line height of text
     *
     *  Note: do not measure the entire text (that yields the total height of multi-line text);
     *  a few typical characters are measured here to get the line height, used uniformly for multi-line text.
    */
    int32_t GetTextLineHeight(IRender* pRender, const std::string& strFontId);

    /** Wraps text at the maximum width and outputs the character range of each line
     *
     *  Explicit newline characters ('\n' or '\r') in the text force a line break; the rest is greedily wrapped by width,
     *  preferring to break at spaces/hyphens to avoid splitting English words in the middle.
    */
    void WrapTextLines(IRender* pRender, const std::string& strText, int32_t nMaxWidth,
                       const std::string& strFontId, std::vector<TextLine>& lines);

    /** Hit testing within the text area: locates the character index from mouse coordinates (line-based, supports multi-line text)
    */
    int32_t HitTestTextChar(IRender* pRender, const std::string& strText, const BubbleLayout& layout,
                            const UiPoint& ptMouse);

    /** Paints the selection background
    */
    void PaintSelection(IRender* pRender, size_t nMessageIndex, const BubbleLayout& layout);

    /** Internal implementation for adding a message
     *  @return Message id
    */
    int64_t InsertMessageInternal(size_t index, const Message& message);

    /** Generates a unique message id
    */
    int64_t GenerateMessageId();

    /** Marks a message's height cache as invalid (re-measured on next layout)
    */
    void MarkMessageHeightDirty(size_t nIndex);

    /** Updates the content height cache (called when messages or width change)
    */
    void InvalidateLayoutCache();

    /** Called when width changes: all message heights must be re-measured
    */
    void InvalidateWidthCache();

    /** Creates/updates the placeholder control that carries the total content height
     *
     *  ScrollBox derives its scroll range from child control layout sizes; self-painted content has no child controls,
     *  which would make ScrollBox decide "no scrolling needed" and hide the scroll bar. Here a transparent placeholder control
     *  carries the total content height so the framework can automatically manage scroll bar range, position, and visibility.
     */
    void UpdateContentPlaceholder(int32_t nContentHeight);

private:
    /** Message data
    */
    std::vector<Message> m_messages;

    /** Transparent placeholder control carrying the total content height (for ScrollBox to derive the scroll range)
    */
    ControlPtrT<Control> m_pContentPlaceholder;

    /** Cached height of a single message (including status text); -1 means to be calculated
    */
    std::vector<int32_t> m_msgHeights;

    /** Offset of each message top relative to the content top (monotonically increasing); rebuilt when layout changes
    */
    std::vector<int32_t> m_msgOffsets;

    /** Line-wrap result cache for each message (one-to-one with the message count)
    */
    std::vector<LineCache> m_msgLineCache;

    /** Whether the layout cache is invalid (set when messages are added/removed/updated or spacing/time separator config changes)
    */
    bool m_bLayoutDirty;

    /** Content width corresponding to the layout cache; -1 means not laid out yet
    */
    int32_t m_nLayoutWidth;

    /** Avatar diameter (pixels, DPI-scaled)
    */
    int32_t m_nAvatarSize;

    /** Maximum bubble width (pixels, DPI-scaled)
    */
    int32_t m_nBubbleMaxWidth;

    /** Bubble padding (pixels, DPI-scaled)
    */
    int32_t m_nBubblePaddingH;
    int32_t m_nBubblePaddingV;

    /** Bubble corner radius (pixels, DPI-scaled)
    */
    int32_t m_nBubbleRadius;

    /** Spacing between adjacent messages (pixels, DPI-scaled)
    */
    int32_t m_nBubbleSpacing;

    /** Whether to show time separators
    */
    bool m_bShowTime;

    /** Fonts
    */
    std::string m_strAvatarFont;
    std::string m_strTextFont;
    std::string m_strTimeFont;

    /** Colors (semantic color names)
    */
    std::string m_strBubbleColorSelf;
    std::string m_strBubbleColorOther;
    std::string m_strTextColorSelf;
    std::string m_strTextColorOther;
    std::string m_strAvatarTextColor;
    std::string m_strSystemTextColor;
    std::string m_strSelectionBkColor;
    std::string m_strSelectionTextColor;
    std::string m_strScrollbarTrackColor;
    std::string m_strScrollbarThumbColor;

    /** Whether to show the scroll bar only on mouse hover
    */
    bool m_bAutoHideScrollbar;

    /** Image resource directory (relative to the window xml directory); empty means use paths in messages directly
    */
    std::string m_strImageFolder;

    /** Maximum display size of image messages (pixels, DPI-scaled)
    */
    int32_t m_nImageMaxWidth;
    int32_t m_nImageMaxHeight;

    /** Colors of the quote block and recall notice (semantic color names)
    */
    std::string m_strQuoteTextColor;
    std::string m_strQuoteBkColor;
    std::string m_strRecalledTextColor;
    std::string m_strHighlightColor;

    /** Image object cache (path -> image object) to avoid reloading every frame
    */
    std::map<std::string, std::shared_ptr<Image>> m_chatImages;

    /** Original image size cache (path -> size)
    */
    std::map<std::string, UiSize> m_chatImageSizes;

    /** Whether to auto-scroll to the bottom
    */
    bool m_bAutoScrollToBottom;

    /** Read position: the first m_nReadPos messages have been seen (monotonically increasing, adjusted when structure changes)
    */
    int32_t m_nReadPos;

    /** Whether to show the "back to latest messages" tip
    */
    bool m_bShowNewMessageTip;

    /** Whether mouse drag text selection is allowed
    */
    bool m_bEnableSelection;

    /** Current scroll offset (pixels)
    */
    int32_t m_nScrollPos;

    /** Total content height (pixels)
    */
    int32_t m_nContentHeight;

    /** Status text configuration
    */
    bool m_bShowStatus;
    std::string m_strStatusFont;
    std::string m_strStatusTextColor;
    std::string m_strStatusFailedColor;

    /** Custom status texts (empty string means use the default text from multi-language resources)
    */
    std::string m_strStatusTextSending;
    std::string m_strStatusTextFailed;
    std::string m_strStatusTextDelivered;
    std::string m_strStatusTextRead;

    /** Message event callbacks
    */
    ChatMessageClickEvent m_msgClickCallback;
    ChatMessageActionEvent m_msgDoubleClickCallback;
    ChatMessageActionEvent m_msgRightClickCallback;

    /** Click state: records the hit message and area on press; triggers the click callback on release if no drag selection occurred
    */
    bool m_bPendingClick;
    size_t m_nClickIndex;
    ChatMessageHitArea m_eClickArea;

    /** Message id hit when the context menu was created (used to locate the message when a menu item is clicked)
    */
    int64_t m_nContextMenuMessageId;

    /** Locate highlight: briefly outlines a message when jumping to it
    */
    int64_t m_nLocateHighlightId;
    std::chrono::steady_clock::time_point m_tpLocateHighlightExpire;

    /** Text selection state
    */
    bool m_bSelecting;          //Dragging to select
    bool m_bPendingSelect;       //Mouse is pressed, waiting for movement beyond the threshold to start selecting
    bool m_bHasSelection;        //Whether there is currently a selection
    UiPoint m_ptMouseDown;       //Mouse down position
    UiPoint m_ptSelectEnd;       //Last mouse position during drag selection (used to recompute selection after auto-scrolling)
    size_t m_nAnchorIndex;       //Message index of the drag selection anchor (position at mouse down, unchanged during drag)
    int32_t m_nAnchorChar;       //Character index of the drag selection anchor
    size_t m_nSelStartIndex;     //Selection start message index
    size_t m_nSelEndIndex;       //Selection end message index
    int32_t m_nSelStartChar;     //Selection start character index
    int32_t m_nSelEndChar;       //Selection end character index

    /** Auto-scroll state during drag selection: scrolls content at a fixed interval once the mouse is dragged outside the visible area
    */
    int32_t m_nDragScrollDir;    //Scroll direction: -1 up, 1 down, 0 no scrolling
    bool m_bDragScrollPosted;    //Whether a scroll task has been posted (to avoid duplicate queuing)
};

} // namespace ui

#endif // UI_CONTROL_CHATMESSAGELIST_H_
