#ifndef UI_CONTROL_RICHEDIT_SDL_H_
#define UI_CONTROL_RICHEDIT_SDL_H_

#include "dui/Control/RichEditDefs.h"
#include "dui/Control/RichEditData.h"
#include <memory>

namespace ui
{

class VBox;
class DrawRichTextCache;

/** Cross-platform rich text edit control (RichEdit2); key features:
*  1. Cross-platform custom-drawn implementation supporting single-line/multi-line text, password mode, and read-only mode
*  2. Supports rich text formatting, alignment, font and color settings
*  3. Supports text selection, caret operations, scrolling, zooming, and input methods
*  4. Supports editing operations such as drag and drop, copy/paste, and undo/redo
*/
class DUI_API RichEdit2 : public ScrollBox, protected IRichTextData
{
    typedef ScrollBox BaseClass;
public:
    explicit RichEdit2(Window* pWindow);
    RichEdit2(const RichEdit2& r) = delete;
    RichEdit2& operator=(const RichEdit2& r) = delete;
    virtual ~RichEdit2() override;
public:
    //Overrides of base class virtual functions
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& pstrName, const std::string& pstrValue) override;
    virtual void HandleEvent(const EventArgs& msg) override;
    virtual void SetWindow(Window* pWindow) override;
    virtual void SetPos(UiRect rc) override;
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;
    virtual void PaintStateImages(IRender* pRender) override;
    virtual void ClearImageCache() override;
    virtual UiSize EstimateText(UiSize szAvailable) override;
    virtual UiSize64 CalcRequiredSize(const UiRect& rc, bool bEstimateOnly) override;
    virtual void OnScrollOffsetChanged(const UiSize& oldScrollOffset, const UiSize& newScrollOffset) override;

public:
    /** Set the control text; triggers the text changed event
     * @param [in] strText Text content to set
     */
    void SetText(const std::wstring& strText);
    void SetText(const std::string& strText);

    /** Set the control text without triggering the text changed event
     * @param [in] strText Text content to set
     */
    void SetTextNoEvent(const std::string& strText);

    /** Set the ID corresponding to the control text
     * @param[in] strTextId The ID to set; this ID must exist in the loaded language files
     */
    void SetTextId(const std::string& strTextId);

    /** Get the text in the control
     * @return Returns the text content in the control
     */
    std::string GetText() const;
    std::string GetTextA() const;
    std::wstring GetTextW() const;

    /** Get the content length (in UTF-16 code units; a supplementary-plane character such as an emoji counts as 2)
     * @return Returns the content length
     */
    int32_t GetTextLength() const;

    /** Insert text
     * @param[in] nInsertAfterChar Position to insert at
     * @param[in] text Text to insert
     * @param[in] bCanUndo Whether undo is allowed; true for yes, otherwise false; defaults to false
     * @return Returns the text position after insertion
     */
    int32_t InsertText(int32_t nInsertAfterChar, const std::string& text, bool bCanUndo = false);

    /** Append text
     * @param [in] text Text to append
     * @param [in] bCanUndo Whether undo is allowed; true for yes, otherwise false; defaults to false
     * @param [in] bScrollBottom Whether to scroll the view to the bottom
     * @return Returns the text position after appending
     */
    int32_t AppendText(const std::string& text, bool bCanUndo = false, bool bScrollBottom = true);

    /** Whether it is empty
    */
    bool IsEmpty() const;

    /** Set the font Id
     * @param[in] index Font Id to set (corresponds to a font ID in global.xml)
     */
    void SetFontId(const std::string& strFontId);

    /** Get the currently set font Id (the font ID set via SetFontId)
     * @return Returns the font Id (corresponds to a font ID in global.xml)
     */
    std::string GetFontId() const;

    /** Get font information (font size has been DPI-scaled)
    */
    UiFont GetFontInfo() const;

    /** Set font information (higher priority; overrides the font set via SetFontId)
     * @param [in] fontInfo Font information; font size has been DPI-scaled
    */
    bool SetFontInfo(const UiFont& fontInfo);

    /** Get the currently used font ID
     * @return If the font was set via SetFontInfo, returns the font ID used internally; if SetFontInfo was never called, returns the font ID set via SetFontId
    */
    std::string GetCurrentFontId() const;

    /** Set the normal text color
     * @param[in] dwTextColor Text color to set
     */
    void SetTextColor(const std::string& dwTextColor);

    /** Get the normal text color
     */
    std::string GetTextColor() const;

    /** Get the selected text color (not supported)
    */
    std::string GetSelectionTextColor() const;

    /** Set the selected text color (not supported)
     * @param[in] textColor Text color to set
     */
    void SetSelectionTextColor(const std::string& textColor);

    /** Set the text color for the Disabled state
     * @param[in] dwTextColor Text color to set
     */
    void SetDisabledTextColor(const std::string& dwTextColor);

    /** Get the text color for the Disabled state
     */
    std::string GetDisabledTextColor() const;

    /** Set the background color of selected text (focused state)
    */
    void SetSelectionBkColor(const std::string& selectionBkColor);

    /** Get the background color of selected text (focused state)
    */
    std::string GetSelectionBkColor() const;

    /** Set the background color of selected text (unfocused state)
    */
    void SetInactiveSelectionBkColor(const std::string& selectionBkColor);

    /** Get the background color of selected text (unfocused state)
    */
    std::string GetInactiveSelectionBkColor() const;

    /** Set the background color of the current row (the caret row, focused state)
    */
    void SetCurrentRowBkColor(const std::string& currentRowBkColor);

    /** Get the background color of the current row (focused state)
    */
    std::string GetCurrentRowBkColor() const;

    /** Set the background color of the current row (the caret row, unfocused state)
    */
    void SetInactiveCurrentRowBkColor(const std::string& currentRowBkColor);

    /** Get the background color of the current row (unfocused state)
    */
    std::string GetInactiveCurrentRowBkColor() const;

    /** Get the row spacing multiplier
    */
    float GetRowSpacingMul() const;

    /** Row spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of the font size), used to adjust row spacing proportionally
    */
    void SetRowSpacingMul(float fRowSpacingMul);

    /** Get the row spacing addition
    */
    float GetRowSpacingAdd() const;

    /** Row spacing addition: a fixed additional pixel value (default is usually 0), used to add a fixed offset (pixels) on top of the proportional adjustment
    */
    void SetRowSpacingAdd(float fRowSpacingAdd);

public:
    /** Set whether prompt text is allowed to be shown
     * @param[in] bPrompt Set to true to show, false to hide
     */
    void SetPromptMode(bool bPrompt);

    /** Get whether prompt text is allowed to be shown
    */
    bool AllowPromptMode() const;

    /** Get the prompt text
     */
    std::string GetPromptText() const;

    /** Set the prompt text
     * @param[in] strText Prompt text to set
     */
    void SetPromptText(const std::string& strText);

    /** Set the prompt text ID
     * @param[in] strTextId Prompt text ID to set; this ID must exist in the loaded language files
     */
    void SetPromptTextId(const std::string& strTextId);

    /** Set the prompt text color
    */
    void SetPromptTextColor(const std::string& promptColor);

    /** Get the prompt text color
    */
    std::string GetPromptTextColor() const;

public:
    /** Set text padding information
     * @param[in] padding Padding information
     * @param[in] bNeedDpiScale Whether DPI scaling is supported
     */
    void SetTextPadding(UiPadding padding, bool bNeedDpiScale);

    /** Get text padding
     */
    UiPadding GetTextPadding() const;

    /** Whether this is multi-line text (multi-line is supported by default, not single-line mode)
    */
    bool IsMultiLine() const;

    /** Set whether this is multi-line text
    */
    void SetMultiLine(bool bMultiLine);

    /** Get how text is displayed when it overflows the rectangle
     * @return When true and in multi-line mode, content wraps; false means content is truncated
     */
    bool IsWordWrap() const;

    /** Set how text is displayed when it overflows the rectangle
     * @param[in] bWordWrap When true and in multi-line mode, content wraps; false means content is truncated
     */
    void SetWordWrap(bool bWordWrap);

    /** Determine whether the TAB key message is accepted
     * @return Returns true if accepted; the TAB key is converted to a text character; false if not accepted; the TAB key acts as a control shortcut rather than an input character
     */
    virtual bool IsWantTab() const override;

    /** Determine whether the TAB key message is accepted
     * @param[in] bWantTab True if accepted; the TAB key is converted to a text character; false if not accepted; the TAB key acts as a control shortcut rather than an input character
     */
    void SetWantTab(bool bWantTab);

    /** Determine whether the Enter key message is accepted
     * @return Returns true if accepted; the Enter key is converted to a text character; false if not accepted; the Enter key acts as a control shortcut rather than an input character
     */
    bool IsWantReturn() const;

    /** Set whether the Enter key message is accepted
     * @param[in] bWantReturn True if accepted; the Enter key is converted to a text character; false if not accepted; the Enter key acts as a control shortcut rather than an input character
     */
    void SetWantReturn(bool bWantReturn);

    /** Determine whether the CTRL+RETURN key combination message is accepted
     * @return Returns true if accepted, false if not accepted
     */
    bool IsWantCtrlReturn() const;

    /** Set whether the CTRL+RETURN key combination message is accepted
     * @param[in] bWantCtrlReturn True accepts the message, false does not accept it
     */
    void SetWantCtrlReturn(bool bWantCtrlReturn);

    /** Whether it is in read-only state
     * @return Returns true for read-only, otherwise false
     */
    bool IsReadOnly() const;

    /** Whether focus was obtained by TAB key navigation (the focus rectangle is drawn only in this state)
    * @return Returns true if the current focus was obtained via TAB; false if obtained otherwise or text editing has started
    */
    bool IsFocusFromTab() const { return m_bFocusFromTab; }

    /** Set whether the clear button is enabled (enabled by default; when disabled, the clear button is not shown even when the edit box has focus)
    */
    void SetClearButtonEnabled(bool bEnabled);

    /** Whether the clear button is enabled
    */
    bool IsClearButtonEnabled() const { return m_bClearButtonEnabled; }

    /** Set the control to read-only state
     * @param[in] bReadOnly Set true to make the control read-only, false for writable state
     */
    void SetReadOnly(bool bReadOnly);

    /** Whether the control is in password mode
     * @return Returns true if it is a password control, otherwise false
     */
    bool IsPasswordMode() const;

    /** Set the control to password mode (displays ***)
     * @param[in] bPasswordMode Set true to display *** for content, false to display normal content
     */
    void SetPasswordMode(bool bPasswordMode);

    /** Set whether to show the password
    */
    void SetShowPassword(bool bShow);

    /** Whether to show the password
    */
    bool IsShowPassword() const;

    /** Set the password character
    */
    void SetPasswordChar(std::wstring::value_type ch);

    /** Get the password character
    */
    std::wstring::value_type GetPasswordChar() const;

    /** Set whether typed characters are briefly shown and then hidden (effective only in password mode when IsShowPassword() is true)
    */
    void SetFlashPasswordChar(bool bFlash);

    /** Get whether typed characters are briefly shown and then hidden
    */
    bool IsFlashPasswordChar() const;

    /** Whether only numbers may be entered
    */
    bool IsNumberOnly() const;

    /** Set whether only numbers may be entered
    */
    void SetNumberOnly(bool bNumberOnly);

    /** Set the maximum allowed number (effective only when IsNumberOnly() is true)
    */
    void SetMaxNumber(int64_t maxNumber);

    /** Get the maximum allowed number
    */
    int64_t GetMaxNumber() const;

    /** Set the minimum allowed number (effective only when IsNumberOnly() is true)
    */
    void SetMinNumber(int64_t minNumber);

    /** Get the minimum allowed number
    */
    int64_t GetMinNumber() const;

    /** Set the number format (format for 64-bit signed integers, e.g. "%I64d")
    */
    void SetNumberFormat64(const std::string& numberFormat);

    /** Get the number format (format for 64-bit signed integers)
    */
    std::string GetNumberFormat64() const;

    /** Get the character limit count
     * @return Returns the character limit count
     */
    int32_t GetLimitText() const;

    /** Set the character limit count
     * @param [in] iChars Maximum number of characters
     */
    void SetLimitText(int32_t iChars);

    /** Get which characters are allowed as input
    */
    std::string GetLimitChars() const;

    /** Set which characters are allowed as input; for example, for color values: limit_chars="#0123456789ABCDEFabcdef"
    * @param [in] limitChars List of allowed input characters
    */
    void SetLimitChars(const std::string& limitChars);

    /** Get the image for the focused state
    * @return Returns the image for the focused state
    */
    std::string GetFocusedImage();

    /** Set the image for the focused state
     * @param[in] strImage Image location to set
     */
    void SetFocusedImage(const std::string& strImage);

    /** Set the zoom percentage
    * @param [in] fZoomRatio Zoom ratio, e.g. "100" means 100% (no scaling); "200" means 200% zoom
    */
    void SetZoomPercent(uint32_t nZoomPercent);

    /** Get the zoom percentage
    */
    uint32_t GetZoomPercent() const;

    /** Set whether zoom can be adjusted with Ctrl + mouse wheel
    */
    void SetEnableWheelZoom(bool bEnable);

    /** Get whether zoom can be adjusted with Ctrl + mouse wheel
    */
    bool IsEnableWheelZoom(void) const;

    /** Whether the default context menu is allowed
    */
    void SetEnableDefaultContextMenu(bool bEnable);

    /** Whether the default context menu is allowed
    */
    bool IsEnableDefaultContextMenu() const;

    /** Set whether Spin control support is enabled
    * @param [in] bEnable true enables Spin control support, false disables it
    * @param [in] spinClass Class attribute of the Spin control; the string must contain 3 values, see the rich_edit_spin setting in global.xml
    *             Example values: rich_edit_spin_box,rich_edit_spin_btn_up,rich_edit_spin_btn_down
    * @param [in] nMin Minimum number value
    * @param [in] nMax Maximum number value; if nMin and nMax are both 0, no minimum or maximum is set
    */
    bool SetEnableSpin(bool bEnable, const std::string& spinClass, int64_t nMin = 0, int64_t nMax = 0);

    /** Set whether drag-and-drop is allowed
    */
    virtual void SetEnableDragDrop(bool bEnable) override;

    /** Determine whether drag-and-drop is enabled
    */
    virtual bool IsEnableDragDrop() const override;

    /** Get the drag-and-drop interface
    * @return Returns the drop target interface; nullptr if drag-and-drop is not supported
    */
    virtual ControlDropTarget_Windows* GetControlDropTarget() override;

    /** Set whether drag-out (as a drag source) is allowed
    * @param [in] bEnable true allows drag-out, false disallows it
    * @note Windows platform only
    */
    void SetEnableDragOut(bool bEnable);

    /** Determine whether drag-out is enabled
    * @return Returns true if drag-out is enabled, false if not
    */
    bool IsEnableDragOut() const;

    /** Check whether a drop operation can be performed at the current mouse position
    * @param [in] ptMouse Current mouse position, in client coordinates
    */
    bool CanDropTextOnMousePosition(const UiPoint& ptMouse);

    /** Set the character position for the drop operation (to support RichEdit internal drag-and-drop)
    * @param [in] nDropPos Character position for the drop
    */
    void SetDropTextPosition(int32_t nDropPos);

    /** Set the horizontal text alignment
    */
    void SetTextHAlignType(HorAlignType alignType);

    /** Get the horizontal text alignment
    */
    HorAlignType GetHAlignType() const;

    /** Set the vertical text alignment
    */
    void SetTextVAlignType(VerAlignType alignType);

    /** Get the vertical text alignment
    */
    VerAlignType GetVAlignType() const;

public:
    /** Create the caret
     * @param [in] xWidth Caret width
     * @param [in] yHeight Caret height
     */
    void CreateCaret(int32_t xWidth, int32_t yHeight);

    /** Get the caret width and height
    */
    void GetCaretSize(int32_t& xWidth, int32_t& yHeight) const;

    /** Set whether to show the caret
     * @param [in] fShow Set true to show, false to hide
     */
    void ShowCaret(bool fShow);

    /** Set the caret color
     * @param[in] dwColor Color value to set; this value must exist in global.xml
     */
    void SetCaretColor(const std::string& dwColor);

    /** Get the caret color
     * @return Returns the caret color
     */
    std::string GetCaretColor() const;

    /** Get the caret rectangle position
     * @return Returns the caret rectangle position
     */
    UiRect GetCaretRect() const;

    /** Scroll the caret into view
     */
    void ScrollCaret();

    /** Set the caret position
     * @param [in] xPos X-axis coordinate
     * @param [in] yPos Y-axis coordinate
     */
    void SetCaretPos(int32_t xPos, int32_t yPos);

    /** Get the caret position
     * @param [out] xPos X-axis coordinate
     * @param [out] yPos Y-axis coordinate
    */
    void GetCaretPos(int32_t& xPos, int32_t& yPos) const;

    /** Hide the caret in read-only mode
    */
    void SetNoCaretReadonly();

    /** Set whether to use the Control cursor
    */
    void SetUseControlCursor(bool bUseControlCursor);

public:
    /** Listen for the Enter key press event
     * @param [in] callback Custom callback for the Enter key press
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachReturn(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventReturn, callback, callbackID); }

    /** Listen for the ESC key press event
     * @param [in] callback Custom callback for the ESC key press
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachEsc(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventEsc, callback, callbackID); }

    /** Listen for the TAB key press event
     * @param [in] callback Custom callback for the TAB key press
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachTab(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTab, callback, callbackID); }

    /* Listen for the zoom ratio change event
     * @param [in] callback Custom callback after the zoom ratio changes
     */
    void AttachZoom(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventZoom, callback, callbackID); }

    /* Listen for the text modified event
     * @param [in] callback Custom callback after the text is modified
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachTextChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTextChanged, callback, callbackID); }

    /* Listen for the input text exceeding the limit event (when the limit_text limit is exceeded, the modification is discarded)
     * @param [in] callback Custom callback after the text exceeds the limit
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachTextLimit(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTextLimit, callback, callbackID); }

    /* Listen for the text selection change event
     * @param [in] callback Custom callback after the text selection changes
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for hyperlink click events
     * @param [in] callback Callback after a hyperlink is clicked
     * @param [in] callbackID ID associated with the callback (used to remove the callback)
     */
    void AttachLinkClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLinkClick, callback, callbackID); }

public:
    /** Get the modified flag
     * @return Returns true if the modified flag is set, otherwise false
     */
    bool GetModify() const;

    /** Set the modified flag
     * @param[in] bModified Set to true to indicate the text has been modified, false for unmodified; defaults to true
     */
    void SetModify(bool bModified = true);

    /** Select all
     * @return Returns the number of selected items
     */
    int32_t SetSelAll();

    /** Clear selection (select nothing)
     */
    void SetSelNone();

    /** Set whether the selection is cleared on losing focus
     * @param[in] bOnSel Set true to clear the selection, false not to clear
     */
    void SetNoSelOnKillFocus(bool bOnSel);

    /** Set whether all content is selected on gaining focus
     * @param[in] bSelAll Set true to select all content on gaining focus, false not to
     */
    void SetSelAllOnFocus(bool bSelAll);

    /** Get the start and end positions of the selected text
     * @param[in] nStartChar Returns the start character position of the selected text (0-based index); returns -1 if no text is selected
     * @param[in] nEndChar Returns the index of the character after the last selected character; returns 0 if no text is selected
     */
    void GetSel(int32_t& nStartChar, int32_t& nEndChar) const;

    /** Select a range of content
     * @param[in] nStartChar Start position of the selection
     * @param[in] nEndChar End position of the selection
     * @return Returns the number of selected characters
     */
    int32_t SetSel(int32_t nStartChar, int32_t nEndChar);

    /** Replace the selected content
     * @param [in] newText Target text to replace with
     * @param [in] bCanUndo Whether undo is allowed; true for yes, otherwise false
     */
    bool ReplaceSel(const std::string& newText, bool bCanUndo);

    /** Get the selected text content
     * @return Returns the selected text content
     */
    std::string GetSelText() const;

    /** Whether there is currently selected text
    */
    bool HasSelText() const;

    /** Get the content of the specified range
     * @param[in] nStartChar Start position
     * @param[in] nEndChar End position
     * @return Returns the content at the specified position
     */
    std::string GetTextRange(int32_t nStartChar, int32_t nEndChar) const;

    /** Set whether to hide or show the selected text (whether to hide the selection when the control is inactive)
     * @param [in] bHideSelection Whether to hide; true hides, false shows
     */
    void SetHideSelection(bool bHideSelection);
    void HideSelection(bool bHideSelection);

    /** Whether the selected text is hidden (whether to hide the selection when the control is inactive)
    */
    bool IsHideSelection() const;

    /** Set the bottom border size in the focused state
    * @param [in] nBottomBorderSize Bottom border size (not DPI-scaled)
    * @param [in] bNeedDpiScale Whether DPI scaling is supported
    */
    void SetFocusedBottomBorderSize(int32_t nBottomBorderSize);

    /** Get the bottom border size in the focused state (not DPI-scaled)
    */
    int32_t GetFocusedBottomBorderSize() const;

    /** Set the bottom border color in the focused state
    */
    void SetFocusedBottomBorderColor(const std::string& bottomBorderColor);

    /** Get the bottom border color in the focused state
    */
    std::string GetFocusedBottomBorderColor() const;

    /** Whether Redo is available
    */
    bool CanRedo() const;

    /** Redo operation
     * @return Returns true on success, false on failure
     */
    bool Redo();

    /** Whether undo is available
    */
    bool CanUndo() const;

    /** Undo operation
     * @return Returns true on success, false on failure
     */
    bool Undo();

    /** Delete the currently selected content
     */
    void Clear();

    /** Copy the selected content
     */
    void Copy();

    /** Cut the selected content
     */
    void Cut();

    /** Paste
     */
    void Paste();

    /** Check whether pasting is possible
    */
    bool CanPaste() const;

    /** Get the total line count
     * @return Returns the total line count
     */
    int32_t GetLineCount() const;

    /** Get one line of data
     * @param[in] nIndex Line number to get
     * @param[in] nMaxLength Maximum data length to get for the current line
     * @return Returns the retrieved line of data
     */
    std::string GetLine(int32_t nIndex, int32_t nMaxLength) const;

    /** Get the index of the first character of the specified line
     * @param[in] nLine Which line to get; defaults to -1, meaning the line at the current insertion point
     * @return Returns the index of the first character of the specified line
     */
    int32_t LineIndex(int32_t nLine = -1) const;

    /** Get the data length of the specified line
     * @param[in] nLine Which line to get; defaults to -1, meaning the line at the current insertion point
     * @return Returns the data length of the specified line
     */
    int32_t LineLength(int32_t nLine = -1) const;

    /** Scroll the text
     * @param[in] nLines Specifies the vertical scroll direction
     * @return Returns true on success, false on failure
     */
    bool LineScroll(int32_t nLines);

    /** Get the line number of the specified character
     * @param[in] nIndex Character index position
     * @return Returns the line number where the current character is located
     */
    int32_t LineFromChar(int32_t nIndex) const;

    /** Retrieves the client-area coordinates of the specified character in the edit control.
     * @param[in] nChar Character index position
     * @return The return value contains the client-area coordinates of the character.
     */
    UiPoint PosFromChar(int32_t nChar) const;

    /** Gets information about the character nearest to the specified point in the edit control's client area
     * @param[in] pt Coordinate information
     * @return The return value specifies the zero-based index of the character nearest to the specified point. If the specified point is beyond the last character in the control, the return value indicates the last character in the edit control.
     */
    int32_t CharFromPos(UiPoint pt);

    /** Empty the undo buffer
     */
    void EmptyUndoBuffer();

    /** Set the number of items the undo list can hold
     * @param [in] nLimit Maximum number of items the undo list can hold
     */
    void SetUndoLimit(uint32_t nLimit);

    /** Ensure the character is within the visible range
    * @param [in] nCharIndex Character position
    */
    void EnsureCharVisible(int32_t nCharIndex);

    /** Find text
    * @param [in] findParam Search parameters
    * @param [out] chrgText Matched text, character index range
    */
    bool FindRichText(const FindTextParam& findParam, TextCharRange& chrgText) const;

    /** Whether it is in rich text mode
     * @return Always returns false: plain text mode, rich text mode is not supported
     */
    bool IsRichText() const;

    /** Get the text content and convert it to a number
    */
    int64_t GetTextNumber() const;

    /** Convert a number to text and set the text content
    */
    void SetTextNumber(int64_t nValue);

    /** Adjust the text numeric value (virtual function: subclasses such as SpinBox can override to support decimals or custom formats)
    */
    virtual void AdjustTextNumber(int32_t nDelta);

    /** Set whether to replace newline escapes (replaces the string "\\n" with the newline character "\n", so that the two characters (\n) can be used in XML as a newline to support multi-line text)
    * @param [in] bReplaceNewline true means replace, false means do not replace
    */
    void SetReplaceNewline(bool bReplaceNewline);

    /** Get whether newline escapes are replaced (replaces the string "\\n" with the newline character "\n", so that the two characters (\n) can be used in XML as a newline to support multi-line text)
    * @return true means replace, false means do not replace
    */
    bool IsReplaceNewline() const;

public:
    /** Scroll up one line
     * @param[in] deltaValue Scroll distance; defaults to DUI_NOSET_VALUE
     */
    virtual void LineUp(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Scroll down one line
     * @param[in] deltaValue Scroll distance; defaults to DUI_NOSET_VALUE
     */
    virtual void LineDown(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Scroll up one page
     */
    virtual void PageUp() override;

    /** Scroll down one page
     */
    virtual void PageDown() override;

    /** Return to the top
     */
    virtual void HomeUp() override;

    /** Scroll to the bottom
     * @param[in] arrange Whether to reset the scroll bar position; defaults to true
     */
    virtual void EndDown(bool arrange = true) override;

    /** Scroll horizontally left
     * @param[in] deltaValue Scroll distance; defaults to DUI_NOSET_VALUE
     */
    virtual void LineLeft(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Scroll horizontally right
     * @param[in] deltaValue Scroll distance; defaults to DUI_NOSET_VALUE
     */
    virtual void LineRight(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Page horizontally left
     */
    virtual void PageLeft() override;

    /** Page horizontally right
     */
    virtual void PageRight() override;

    /** Return to the leftmost position
     */
    virtual void HomeLeft() override;

    /** Return to the rightmost position
     */
    virtual void EndRight() override;

protected:

    //Some base class virtual functions
    virtual bool CanPlaceCaptionBar() const override;
    virtual void OnInit() override;
    virtual uint32_t GetControlFlags() const override;
    virtual void OnSetVisible(bool bChanged) override;
    //Message handling functions
    virtual bool OnSetCursor(const EventArgs& msg) override;
    virtual bool OnSetFocus(const EventArgs& msg) override;
    virtual bool OnKillFocus(const EventArgs& msg) override;

    /** Whether to draw the focus rectangle: the edit box shows the focus rectangle only after receiving focus via TAB and before text editing has started
    */
    virtual bool ShouldPaintFocusRect() const override;

    /** Clear the "focus from TAB" state; the focus rectangle is no longer shown once text editing starts
    */
    virtual void ClearFocusFromTab();

    /// Override parent class methods to provide customized functionality; please refer to the parent class declarations
    virtual bool OnImeStartComposition(const EventArgs& msg) override;
    virtual bool OnImeComposition(const EventArgs& msg) override;
    virtual bool OnImeEndComposition(const EventArgs& msg) override;

    /** Text character input message
    * @param msg Specific parameter information for text input; values are detailed below
    *            ASSERT(msg.eventType == ui::kEventChar)
    *            1. When implemented with Windows API:
    *               ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
    *               wParam and lParam values are the wParam and lParam values of the corresponding OS message
    *            2. When implemented with SDL, text is obtained as follows (wParam is a std::wstring::value_type* pointer, lParam is the string length):
    *               std::wstring text;
    *               if((msg.eventData == SDL_EVENT_TEXT_INPUT) && (msg.wParam != 0) && (msg.lParam > 0)) {
    *                   text = (std::wstring::value_type*)msg.wParam;
    *               }
    */
    virtual bool OnChar(const EventArgs& msg) override;
    virtual bool OnKeyDown(const EventArgs& msg) override;
    virtual bool OnKeyUp(const EventArgs& msg) override;

    //Mouse messages (return true: message handled; return false: message not handled and must be forwarded to the parent control)
    virtual bool ButtonDown(const EventArgs& msg) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual bool ButtonDoubleClick(const EventArgs& msg) override;
    virtual bool RButtonDown(const EventArgs& msg) override;
    virtual bool RButtonUp(const EventArgs& msg) override;
    virtual bool MouseMove(const EventArgs& msg) override;
    virtual bool MouseWheel(const EventArgs& msg) override;
    virtual bool OnWindowKillFocus(const EventArgs& msg) override;//The window to which the control belongs lost focus

    //Drawing-related functions
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintBorder(IRender* pRender) override;

    /** Generate a drawable format from text
    * @param [in] textView Text view split into lines, one entry per line (lines split by '\n')
    * @param [out] richTextDataList Returns formatted text; the container count should match the input textView; for unchanged lines, fill empty data: RichTextData()
    * @param [in] nStartLine Starting line number for recalculation (used in incremental computation)
    * @param [in] modifiedLines Line numbers that were modified (used in incremental computation)
    */
    virtual bool GetRichTextForDraw(const std::vector<std::wstring_view>& textView,
                                    RichTextDataList& richTextDataList,
                                    size_t nStartLine = (size_t)-1,
                                    const std::vector<size_t>& modifiedLines = std::vector<size_t>()) const override;

    /** Get the text drawing rectangle range (may be called at any time when needed)
    * @return Returns the current text drawing rectangle range, excluding padding and scrollbar space
    */
    virtual UiRect GetRichTextDrawRect() const override;

    /** Get the drawing opacity
    */
    virtual uint8_t GetDrawAlpha() const override;

    /** Event indicating that text regions have been recalculated
    */
    virtual void OnTextRectsChanged() override;

    /** Get the line height value
    */
    virtual int32_t GetTextRowHeight() const override;

    /** Get the caret width
    */
    virtual int32_t GetTextCaretWidth() const override;

    /** Whether it is currently in password mode
    */
    virtual bool IsTextPasswordMode() const override;

    /** Process display characters in password mode
    */
    virtual void ReplacePasswordChar(std::wstring& text) const override;

    /** Get the text limit length
    */
    virtual int32_t GetTextLimitLength() const override;

    /** Called when the text length exceeds the limit and the modification is discarded
    */
    virtual void OnTextLimitExceeded() override;

    /** Whether text is in read-only mode
    */
    virtual bool IsTextReadOnlyMode() const override;

    /** Whether text is in disabled mode
    */
    virtual bool IsTextDisabledMode() const override;

    /** Enabled state change event
    * @param [in] bChanged true indicates the state changed, false indicates it did not change
    */
    virtual void OnSetEnabled(bool bChanged) override;

    /** When inside a ScrollBox, whether to precalculate the actual area size and then lay out child controls according to the actual area size
     *  For some layouts, when inside a ScrollBox, layout must be based on the actual area size rather than the display area (factors: presence of stretch-type child controls, horizontal and vertical alignment)
     * @return Returns true to precalculate the actual area size and then lay out child controls according to it when inside a ScrollBox
     *         Returns false to lay out child controls directly without special handling when inside a ScrollBox
     */
    virtual bool IsScrollBoxLayoutByActualAreaSize() const override;

private:
    /** Left mouse button down event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    * @param [in] bShiftDown Whether the Shift key is pressed
    */
    void OnLButtonDown(const UiPoint& ptMouse, Control* pSender, bool bShiftDown);

    /** Left mouse button up event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    */
    void OnLButtonUp(const UiPoint& ptMouse, Control* pSender);

    /** Left mouse button double-click event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    */
    void OnLButtonDoubleClick(const UiPoint& ptMouse, Control* pSender);

    /** Right mouse button down event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    */
    void OnRButtonDown(const UiPoint& ptMouse, Control* pSender);

    /** Right mouse button up event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    */
    void OnRButtonUp(const UiPoint& ptMouse, Control* pSender);

    /** Mouse move event handler
    * @param [in] ptMouse Mouse position (window client coordinates)
    * @param [in] pSender Event sender control
    */
    void OnMouseMove(const UiPoint& ptMouse, Control* pSender);

    /** Mouse wheel event handler (Ctrl + wheel zooms text)
    * @param [in] wheelDelta Wheel delta
    * @param [in] bCtrlDown Whether the Ctrl key is pressed
    */
    void OnMouseWheel(int32_t wheelDelta, bool bCtrlDown);

    /** Handling when the window to which the control belongs loses focus; resets mouse state
    */
    void OnWindowKillFocus();

    /** Determine whether the current mouse press is a triple click (the interval from the last double-click is short enough and the click positions are close)
    * @param [in] ptMouse Mouse position
    * @param [in] bReset Whether to reset the double-click state when matched (after reset, triple clicks are no longer recognized)
    */
    bool IsTripleClick(const UiPoint& ptMouse, bool bReset);

private:
    /** Show the RichEdit context menu
    * @param [in] point Client-area coordinates (menu popup position)
    * @param [in] bUpdateCaretPos Whether to move the caret to the position of point (true for menus opened by mouse click;
    *                             false for menus opened by keyboard shortcut, in which case the caret position stays unchanged)
    */
    void ShowPopupMenu(const ui::UiPoint& point, bool bUpdateCaretPos);

    /** Determine whether a character is in the allowed character list
    */
    bool IsInLimitChars(std::wstring::value_type charValue) const;

    /** Determine whether a paste operation is allowed (checks character restrictions and number restrictions)
    * @param [in] strClipText Clipboard text content
    * @return If true, pasting is not allowed
    */
    bool IsPasteLimited(const std::wstring& strClipText) const;

private:
    /** Trigger the text changed event
    */
    void OnTextChanged();

    /** Set the Class name for the Spin feature
    */
    bool SetSpinClass(const std::string& spinClass);

    /** Start the timer for adjusting the text numeric value
    */
    void StartAutoAdjustTextNumberTimer(int32_t nDelta);

    /** Start automatic adjustment of the text numeric value
    */
    void StartAutoAdjustTextNumber(int32_t nDelta);

    /** Stop automatic adjustment of the text numeric value
    */
    void StopAutoAdjustTextNumber();

public:
    /** Set the step for each adjustment of the Spin buttons (and arrow keys in number mode)
    * @param [in] nStep Step value; must be greater than 0; defaults to 1
    */
    void SetSpinStep(int32_t nStep);

    /** Get the step for each Spin button adjustment
    */
    int32_t GetSpinStep() const;

private:
    /** Set the Class name for the clear button feature
    */
    void SetClearBtnClass(const std::string& btnClass);

    /** Set the Class name for the show password button feature
    */
    void SetShowPasswordBtnClass(const std::string& btnClass);

    /** Set the font ID
    */
    void SetFontIdInternal(const std::string& fontId);

    /** Get the font interface
    */
    IFont* GetIFontInternal(const std::string& fontId) const;

    /** Get the font ID internal to this control
    */
    std::string GetInternalFontId() const;

    /** Draw the caret
     * @param[in] pRender Rendering engine
     * @param[in] rcPaint Drawing area
     */
    void PaintCaret(IRender* pRender, const UiRect& rcPaint);

    /** Draw composition text during IME composition input (underlined)
    */
    void PaintCompositionText(IRender* pRender);

    /** Update the content of the IME composition text (inline display during composition)
    */
    void UpdateCompositionText(const EventArgs& msg);

    /** Draw the background color of the current edit row
    */
    void PaintCurrentRowBkColor(IRender* pRender, const UiRect& rcPaint);

    /** Draw the selection background color
    */
    void PaintSelectionColor(IRender* pRender, const UiRect& rcPaint);

    /** Toggle whether the caret is visible
    */
    void ChangeCaretVisible();

    /** Draw the prompt text
     * @param[in] pRender Rendering engine
     */
    void PaintPromptText(IRender* pRender);

    /** Stop the password character flash
    */
    void StopFlashPasswordChar();

    /** Get the mask text used for drawing in password mode (cached; rebuilt only when text/password properties change)
    */
    const std::wstring& GetPasswordTextForDraw();

    /** Mark the password mask text cache as invalid
    */
    void InvalidatePasswordTextCache();

    /** Get the next zoom percentage value
    * @param [in] nOldZoomPercent Current zoom percentage
    * @param [in] bZoomIn true means zoom in, false means zoom out
    */
    uint32_t GetNextZoomPercent(uint32_t nOldZoomPercent, bool bZoomIn) const;

    /** Zoom percentage changed
    */
    void OnZoomPercentChanged(uint32_t nOldZoomPercent, uint32_t nNewZoomPercent);

    /** Font changed
    */
    void OnFontChanged(const std::string& fontId);

private:

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    /** Get the associated window
    */
    HWND GetWindowHWND() const;
#endif

private:
    /** Adjust the caret position (by point coordinates)
    * @param [in] pt Position to adjust to (client coordinates)
    */
    void SetCaretPos(const UiPoint& pt);

    /** Adjust the caret position (by character position)
    */
    void SetCaretPos(int32_t nCharPosIndex);

    /** Update the caret position from the character index: if this index is the start of a continuation line produced by soft wrapping, the caret is displayed at the end of the previous visual line
    * @param [in] nCharIndex Character index where the caret is located
    * @param [in] bAtRowEnd Whether this caret position is to the right of the visual line content (for soft wrapping it needs to be displayed at the end of the previous visual line)
    */
    void UpdateCaretRowEndAffinity(int32_t nCharIndex, bool bAtRowEnd);

    /** Get the character index nearest to the specified point
    * @param [in] pt Coordinate information (the caller is responsible for handling scrollbar offset)
    * @param [out] bAtRowEnd Returns true if the point is to the right of the content of its visual line
    */
    int32_t CharFromPos(UiPoint pt, bool& bAtRowEnd);

    /** Calculate the nearest character index from layout coordinates
    * @param [in] pt Layout coordinates (same coordinate system as PosFromChar's return value, already includes outer scroll container offset)
    * @param [out] bAtRowEnd Returns true if the point is to the right of the content of its visual line
    */
    int32_t CharFromLayoutPos(UiPoint pt, bool& bAtRowEnd);

    /** Set the caret position
     * @param [in] xPos X-axis coordinate
     * @param [in] yPos Y-axis coordinate
     */
    void SetCaretPosInternal(int32_t xPos, int32_t yPos);

    /** Get the attributes of the currently drawn text
    */
    uint16_t GetTextStyle() const;

    /** Generate a drawable format from text
    */
    bool GetRichTextForDraw(RichTextDataList& richTextDataList) const;

    /** Release drawing cache and reused drawing data containers (called when text is cleared or the control is hidden, returning occupied memory)
    */
    void ReleaseDrawData();

    /** Generate a drawable format from text in the specified line range
    * @param [out] richTextDataList Returns formatted text data
    * @param [in] nFirstLine Starting line number
    * @param [in] nLineCount Number of lines
    */
    bool GetRichTextForDraw(RichTextDataList& richTextDataList, size_t nFirstLine, size_t nLineCount) const;

    /** In single-line mode, normalize newline characters to spaces (consistent with Windows native single-line edit box behavior)
    */
    void NormalizeSingleLineText(std::wstring& text) const;

    /** Get the text drawing area
    * @param [in] rc Current control rectangle
    * @return Returns the text drawing area (minus padding and minus scrollbar width and height)
    */
    UiRect GetTextDrawRect(const UiRect& rc) const;

    /** Redraw (without recalculating layout)
    */
    void Redraw();

    /** Clear the drawing cache and redraw (needed when row spacing, font, etc. cause layout changes)
    */
    void ClearCacheAndRedraw();

    /** Check whether the view needs scrolling
    */
    void OnCheckScrollView();

    /** Performed mouse marquee selection (coordinates include scrollPos)
    * @param [in] ptMouseDown64 Start point of mouse press
    * @param [in] ptMouseMove64 End point of mouse movement
    */
    void OnFrameSelection(UiSize64 ptMouseDown64, UiSize64 ptMouseMove64);

    /** At the current caret position, insert a character (text input mode)
    */
    void OnInputChar(const EventArgs& msg);

    /** Whether the Enter key is treated as text input (used to decide whether the key event should continue propagating upward)
    */
    bool CanInputReturn(const EventArgs& msg) const;

    /** Check the Shift and Ctrl key flags
    */
    void CheckKeyDownStartIndex(const EventArgs& msg);

    /** Handle view-scrolling arrow key shortcuts (Ctrl + arrow keys)
    */
    bool OnCtrlArrowKeyDownScrollView(const EventArgs& msg);

    /** Get the distance to scroll one line vertically, aligned to lines
    */
    int32_t GetLineScrollDeltaValue(bool bLineDown) const;

    /** Get the distance to scroll one page vertically, aligned to pages
    */
    int32_t GetPageScrollDeltaValue(bool bPageDown) const;

    /** Arrow key shortcut handling
    */
    bool OnArrowKeyDown(const EventArgs& msg);

    /** Select a range of content (internal function)
     * @param[in] nStartChar Start position of the selection
     * @param[in] nEndChar End position of the selection
     * @return Returns the start index of the selected text
     */
    int32_t InternalSetSel(int32_t nStartChar, int32_t nEndChar);

    /** Remove unsupported password characters
    */
    bool RemoveInvalidPasswordChar(std::string& text);
    bool RemoveInvalidPasswordChar(std::wstring& text);

    /** Update the scroll bar range
    */
    void UpdateScrollRange();

    /** Select all on gaining focus
    */
    void CheckSelAllOnFocus();

#ifndef DUI_BUILD_FOR_SDL
    /** Get the input characters (Windows API implementation part)
    */
    std::wstring GetInputTextW(UINT uMsg, WPARAM wParam);
#endif

    /** Check whether a drag-and-drop operation can start
    * @param [in] ptMouse Current mouse position, client coordinates
    */
    void CheckDragOutStart(const UiPoint& ptMouse);

    /** Determine whether the current mouse position is over the selected text
    * @param [in] ptMouse Current mouse position, client coordinates
    */
    bool IsMouseOnSelectionText(const UiPoint& ptMouse);

    /** Check whether to start a drag-and-drop operation
    * @param [in] ptMouse Current mouse position, client coordinates
    */
    void CheckDoDragDrop(const UiPoint& ptMouse);

    /** Perform a drag-and-drop operation
    * @param [in] text Text content to drag and drop
    * @param [out] bCtrlPressedAtDrop Whether the Ctrl key is pressed when the drag ends (mouse released)
    * @return Drag-and-drop effect: DROPEFFECT_NONE means cancel, DROPEFFECT_COPY means copy, DROPEFFECT_MOVE means move
    * @note Windows platform only
    */
    uint32_t DoDragDrop(const std::wstring& text, bool& bCtrlPressedAtDrop);

private:
    bool m_bWantTab;            //Whether TAB is accepted: if true, TAB is treated as text input; otherwise TAB is filtered out
    bool m_bWantReturn;         //Whether Enter is accepted: if true, Enter is treated as text input; otherwise Enter is filtered out
    bool m_bWantCtrlReturn;     //Whether Ctrl + Enter is accepted: if true, Enter is treated as text input; otherwise Enter is filtered out

    bool m_bSelAllEver;         //Select all only on the first mouse release after gaining focus

    bool m_bNoSelOnKillFocus;   //Clear text selection on losing focus (for m_bEnabled && IsReadOnly())
    bool m_bSelAllOnFocus;      //Select all text on gaining focus (for m_bEnabled && !IsReadOnly())
    bool m_bIsComposition;      //Whether the IME composition window is visible
    std::wstring m_strCompositionText; //Composition text during IME composition input (for inline display)

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    #ifdef DUI_UNICODE
        WCHAR m_chHighSurrogate;          //First part of a text input character
    #else
        std::vector<BYTE> m_pendingChars; //Input characters in MBCS mode
        DWORD m_dwLastCharTime;           //Time of the last input
    #endif
#endif

    bool m_bReadOnly;           //Whether in read-only mode
    bool m_bPasswordMode;       //Whether in password mode
    bool m_bShowPassword;       //Whether to show the password
    std::wstring::value_type m_chPasswordChar;   //Password character
    bool m_bFlashPasswordChar;  //Whether to briefly show the password character and then hide it
    bool m_bInputPasswordChar;  //Whether a password is currently being entered
    bool m_bPasswordTextCacheValid;  //Whether the password mask text cache is valid
    std::wstring m_passwordTextCache;    //Cached mask text used for drawing in password mode

    bool m_bNumberOnly;         //Whether only numbers may be entered
    bool m_bWordWrap;           //When display exceeds the boundary, whether to wrap automatically

    int32_t m_nLimitText;       //Maximum text character count (a limit applies only when positive)
    bool m_bModified;           //Whether the text content has been modified

private:
    bool m_bNoCaretReadonly;    //Do not show the caret in read-only mode
    bool m_bIsCaretVisible;     //Whether the caret is visible
    int32_t m_iCaretPosX;       //Caret X coordinate
    int32_t m_iCaretPosY;       //Caret Y coordinate
    int32_t m_iCaretWidth;      //Caret width
    int32_t m_iCaretHeight;     //Caret height
    UiString m_sCaretColor;     //Caret color

    int32_t m_nRowHeight;       //Row height (logical line), related to the font

    WeakCallbackFlag m_drawCaretFlag;   //Lifetime of the timer that draws the caret

private:
    UiString m_sFontId;                 //Font ID
    UiString m_sTextColor;              //Normal text color
    UiString m_sDisabledTextColor;      //Text color for the Disabled state
    UiPadding16 m_rcTextPadding;        //Text padding

    UiString m_sFocusBottomBorderColor; //Bottom border color in the focused state

    UiString m_sCurrentRowBkColor;         //Background color of the current row (caret row, focused state)
    UiString m_sInactiveCurrentRowBkColor; //Background color of the current row (caret row, unfocused state)
    UiString m_sSelectionBkColor;          //Background color of selected text (focused state)
    UiString m_sInactiveSelectionBkColor;  //Background color of selected text (unfocused state)

    UiString m_sPromptColor;            //Prompt text color
    UiString m_sPromptText;             //Prompt text content (shown only when the edit box is empty)
    UiString m_sPromptTextId;           //Prompt text ID
    bool m_bAllowPrompt;                //Whether prompt text is supported

    uint8_t m_nFocusBottomBorderSize;   //Bottom border size in the focused state
    float m_fRowSpacingMul;             //Row spacing multiplier
    float m_fRowSpacingAdd;             //Row spacing addition

private:
    /** Whether to use the cursor set by Control
    */
    bool m_bUseControlCursor;

    /** Zoom percentage; 100 means 100%
    */
    uint16_t m_nZoomPercent;

    /** Whether zoom can be adjusted with Ctrl + mouse wheel
    */
    bool m_bEnableWheelZoom;

    /** Whether the default context menu is allowed
    */
    bool m_bEnableDefaultContextMenu;

    /** Whether the text changed event is suppressed
    */
    bool m_bDisableTextChangeEvent;

    //Whether to replace newline escapes (replaces the string "\\n" with the newline character "\n", so that the two characters (\n) can be used in XML as a newline to support multi-line text)
    bool m_bReplaceNewline;

    /** Set the maximum allowed number (effective only when IsNumberOnly() is true)
    */
    int64_t m_maxNumber;

    /** Set the minimum allowed number (effective only when IsNumberOnly() is true)
    */
    int64_t m_minNumber;

    /** List of allowed input characters
    */
    std::unique_ptr<std::wstring::value_type[]> m_pLimitChars;

    /** Number format
    */
    UiString m_numberFormat;

    /** Container for the Spin feature
    */
    ControlPtrT<VBox> m_pSpinBox;

    /** Step for each adjustment of Spin buttons (and arrow keys in number mode)
    */
    int32_t m_nSpinStep;

    /** Lifetime management of the timer that automatically adjusts the text numeric value
    */
    WeakCallbackFlag m_flagAdjustTextNumber;

    /** Image shown when focused
    */
    std::unique_ptr<Image> m_pFocusedImage;

    /** Clear button (effective only in non-read-only mode)
    */
    Control* m_pClearButton;

    /** Whether the clear button is enabled (enabled by default)
    */
    bool m_bClearButtonEnabled;

    /** Show/hide password button (effective only in password mode)
    */
    Control* m_pShowPasswordButton;

    /** Whether to hide the selection when the control is inactive (when shown: selected text background differs from normal text)
    */
    bool m_bHideSelection;

    /** Whether the control is currently active
    */
    bool m_bActive;

    /** Whether focus was obtained via TAB (the focus rectangle is shown only in this state and cleared once text editing starts)
    */
    bool m_bFocusFromTab;

    /** Whether text input is in progress
    */
    bool m_bTextInputMode;

private:
    /** Text content management interface
    */
    std::unique_ptr<RichEditData> m_pTextData;

    /** Reusable container for drawing data: avoids creating text fragment arrays every frame; capacity is released when text is cleared or the control is hidden
    */
    RichTextDataList m_richTextDrawData;

private:
    /** Selection start character
    */
    int32_t m_nSelStartIndex;

    /** Selection end character
    */
    int32_t m_nSelEndCharIndex;

    /** Selection start character when Shift is held
    */
    int32_t m_nShiftStartIndex;

    /** Selection start character when Ctrl is held
    */
    int32_t m_nCtrlStartIndex;

    /** Current selection direction (forward or backward)
    */
    bool m_bSelForward;

    /** X coordinate used when moving with arrow keys
    */
    int32_t m_nSelXPos;

    /** Character index corresponding to the caret displayed at the end of the previous visual line (start of a soft-wrapped continuation line); -1 means not applicable
    */
    int32_t m_nCaretRowEndIndex;

    /** Time of the last double-click (milliseconds), used together with the double-click position to detect triple clicks
    */
    uint64_t m_nLastDoubleClickTime;

    /** Position of the last double-click (client coordinates), used to detect triple clicks
    */
    UiPoint m_ptLastDoubleClick;

private:
    /** Whether the left or right mouse button is pressed in the view
    */
    bool m_bMouseDownInView;

    /** Whether the left mouse button is down
    */
    bool m_bMouseDown;

    /** Whether the right mouse button is down
    */
    bool m_bRMouseDown;

    /** Whether a mouse drag operation is in progress
    */
    bool m_bInMouseMove;

    /** Mouse position when the mouse button is pressed
    */
    UiSize64 m_ptMouseDown;

    /** Mouse position while dragging
    */
    UiSize64 m_ptMouseMove;

    /** Control interface at the time the mouse was pressed
    */
    Control* m_pMouseSender;

    /** Cancellation mechanism for the view-scrolling timer
    */
    WeakCallbackFlag m_scrollViewFlag;

    /** Cancellation mechanism for the password character flash timer
    */
    WeakCallbackFlag m_falshPasswordFlag;

private:
    /** Implementation interface for drag-and-drop; if non-null, the feature is enabled
    */
    std::unique_ptr<ControlDropTarget_Windows> m_pControlDropTarget;

private:
    /** Position when the mouse was pressed (used to detect dragging)
    */
    UiSize64 m_ptDragOutStart;

    /** Whether drag-out (as a drag source) is allowed
    */
    bool m_bEnableDragOut;

    /** Mouse-down flag for drag-out
    */
    bool m_bDraggingOutMouseDown;

    /** Whether text is currently being dragged out
    */
    bool m_bDraggingOut;

    /** Position of the drag-and-drop text operation (Drop is performed here)
    */
    int32_t m_nDropTextPos;
};

} // namespace ui

#endif // UI_CONTROL_RICHEDIT_SDL_H_
