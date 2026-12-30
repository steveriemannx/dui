#if !defined(UI_CONTROL_RICHEDIT_WINDOWS_H_)
#define UI_CONTROL_RICHEDIT_WINDOWS_H_

#include "dui/Control/RichEditDefs.h"
#include <memory>

#if defined(DUI_BUILD_FOR_WIN)

#include "dui/Control/RichEditCtrl_Windows.h"

/** Defines a macro switch that controls whether RichText functionality is enabled (enabled by default)
*/
#define DUI_RICHEDIT_SUPPORT_RICHTEXT 1

namespace ui 
{

class RichEditHost;
class ControlDropTarget_Windows;
class VBox;

/** RichEdit on Windows is implemented using Windows APIs and supports only the Windows platform
*/
class DUI_API RichEdit : public ScrollBox
{
    typedef ScrollBox BaseClass;
public:
    explicit RichEdit(Window* pWindow);
    RichEdit(const RichEdit& r) = delete;
    RichEdit& operator=(const RichEdit& r) = delete;
    virtual ~RichEdit() override;
public:
    //Overrides of base class virtual functions
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& pstrName, const std::string& pstrValue) override;
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;
    virtual void SetPos(UiRect rc) override;
    virtual void SetScrollPos(UiSize64 szPos) override;
    virtual void PaintStateImages(IRender* pRender) override;
    virtual void ClearImageCache() override;
    virtual void HandleEvent(const EventArgs& msg) override;
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;
    virtual UiSize EstimateText(UiSize szAvailable) override;

    /** Theme changed; refresh appearance/color-related content
    * @param [in] bRedraw true indicates internal redrawing is needed; otherwise the control does not need to redraw internally and the caller requests redraw
    */
    virtual void OnThemeChanged(bool bRedraw) override;

public:
    /** Set the control text; triggers the text change event
     * @param [in] strText Text content to set
     */
    void SetText(const std::wstring& strText);
    void SetText(const std::string& strText);

    /** Set the control text without triggering the text change event
     * @param [in] strText Text content to set
     */
    void SetTextNoEvent(const std::string& strText);

    /** Set the control's text ID
     * @param[in] strTextId ID to set; this ID must exist in the loaded language file
     */
    void SetTextId(const std::string& strTextId);

    /** Get the text in the control
     * @return Returns the text content in the control
     */
    std::string GetText() const;

    /** Get content length (Unicode encoding, number of characters)
     * @return Returns content length
     */
    int32_t GetTextLength() const;

    /** Get the currently configured font index
     * @return Returns the font index (corresponding to the font order in global.xml)
     */
    std::string GetFontId() const;

    /** Set the font index
     * @param[in] index Font index to set (corresponding to the font order in global.xml)
     */
    void SetFontId(const std::string& strFontId);

    /** Get font information (font size is DPI-scaled)
    * @return In RichText mode, returns the font information of the currently selected text; otherwise returns the default font information
    */
    UiFont GetFontInfo() const;

    /** Set font information (higher priority; overrides the font set via SetFontId)
    * @param [in] fontInfo Font information; the font size is DPI-scaled
    */
    bool SetFontInfo(const UiFont& fontInfo);

    /** Get the currently used font ID
    * @return Return value is the same as GetFontId()
    */
    std::string GetCurrentFontId() const;

    /** Set normal text color
     * @param[in] dwTextColor Text color to set
     */
    void SetTextColor(const std::string& dwTextColor);

    /** Get normal text color
     */
    std::string GetTextColor() const;

    /** Get selected text color (valid only in rich text mode)
    */
    std::string GetSelectionTextColor() const;

    /** Set selected text color (valid only in rich text mode)
     * @param[in] textColor Text color to set
     */
    void SetSelectionTextColor(const std::string& textColor);

    /** Set text color for the Disabled state
     * @param[in] dwTextColor Text color to set
     */
    void SetDisabledTextColor(const std::string& dwTextColor);

    /** Get text color for the Disabled state
     */
    std::string GetDisabledTextColor() const;

public:
    /** Set whether to show prompt text
 * @param[in] bPrompt true shows the prompt text, false hides it
 */
    void SetPromptMode(bool bPrompt);

    /** Get prompt text
     */
    std::string GetPromptText() const;

    /** Get prompt text
     * @return Returns prompt text in UTF8 format
     */
    std::string GetUTF8PromptText() const;

    /** Set prompt text
     * @param[in] strText Prompt text to set
     */
    void SetPromptText(const std::string& strText);

    /** Set prompt text
     * @param[in] strText Prompt text to set in UTF8 format
     */
    void SetUTF8PromptText(const std::string& strText);

    /** Set prompt text ID
     * @param[in] strText Prompt text ID to set; this ID must exist in the loaded language file
     */
    void SetPromptTextId(const std::string& strTextId);

    /** Set prompt text ID
     * @param[in] strText Prompt text ID to set in UTF8 format; this ID must exist in the loaded language file
     */
    void SetUTF8PromptTextId(const std::string& strTextId);

public:
    /** Set text padding information
     * @param[in] padding Padding information
     * @param[in] bNeedDpiScale Whether DPI scaling is supported
     */
    void SetTextPadding(UiPadding padding, bool bNeedDpiScale);

    /** Get text padding
     */
    UiPadding GetTextPadding() const;

    /** Whether this is multiline text
    */
    bool IsMultiLine() const;

    /** Set whether this is multiline text
    */
    void SetMultiLine(bool bMultiLine);

    /** Get the display mode for text that overflows the rectangle
     * @return Returns true when content wraps in multiline mode; false indicates truncation
     */
    bool IsWordWrap() const;

    /** Set the display mode for text that overflows the rectangle
     * @param[in] bWordWrap When true, content wraps in multiline mode; false indicates truncation
     */
    void SetWordWrap(bool bWordWrap);

    /** Determine whether the TAB key message is accepted
     * @return Returns true if accepted: TAB is converted to text as an input character; false means TAB is used as a control shortcut and not as input text
     */
    virtual bool IsWantTab() const override;

    /** Determine whether the TAB key message is accepted
     * @param[in] bWantTab true means accepted: TAB is converted to text as an input character; false means TAB is used as a control shortcut and not as input text
     */
    void SetWantTab(bool bWantTab);

    /** Determine whether the Enter key message is accepted
     * @return Returns true if accepted: Enter is converted to text as an input character; false means Enter is used as a control shortcut and not as input text
     */
    bool IsWantReturn() const;

    /** Set whether the Enter key message is accepted
     * @param[in] bWantReturn true means accepted: Enter is converted to text as an input character; false means Enter is used as a control shortcut and not as input text
     */
    void SetWantReturn(bool bWantReturn);

    /** Determine whether the CTRL+RETURN key combination message is accepted
     * @return Returns true if accepted, false if not
     */
    bool IsWantCtrlReturn() const;

    /** Set whether the CTRL+RETURN key combination message is accepted
     * @param[in] bWantCtrlReturn true accepts the message, false does not accept it
     */
    void SetWantCtrlReturn(bool bWantCtrlReturn);

    /** Whether it is read-only
     * @return Returns true for read-only state, otherwise false
     */
    bool IsReadOnly() const;

    /** Whether focus was obtained by TAB key navigation (focus rectangle is drawn only in this state)
    * @return Returns true when focus was obtained via TAB key navigation; false when obtained another way or text editing has started
    */
    bool IsFocusFromTab() const { return m_bFocusFromTab; }

    /** Set whether to enable the clear button (enabled by default; when disabled, the clear button is not shown even when the edit box has focus)
    */
    void SetClearButtonEnabled(bool bEnabled);

    /** Whether the clear button is enabled
    */
    bool IsClearButtonEnabled() const { return m_bClearButtonEnabled; }

    /** Set the control to read-only state
     * @param[in] bReadOnly true makes the control read-only; false makes it writable
     */
    void SetReadOnly(bool bReadOnly);

    /** Whether this is a password control
     * @return Returns true for a password control, otherwise false
     */
    bool IsPasswordMode() const;

    /** Set the control to password mode (displays ***)
     * @param[in] bPasswordMode true makes the control display ***; false displays normal content
     */
    void SetPasswordMode(bool bPasswordMode);

    /** Set whether to show the password
    */
    void SetShowPassword(bool bShow);

    /** Whether the password is shown
    */
    bool IsShowPassword() const;

    /** Set the password character
    */
    void SetPasswordChar(std::wstring::value_type ch);

    /** Set whether input characters are briefly shown and then hidden (effective only when IsShowPassword() is true, i.e. in password mode)
    */
    void SetFlashPasswordChar(bool bFlash);

    /** Get whether input characters are briefly shown and then hidden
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

    /** Get the number format (64-bit signed integer format, such as "I64d", etc.)
    */
    void SetNumberFormat64(const std::string& numberFormat);

    /** Get the number format (64-bit signed integer format)
    */
    std::string GetNumberFormat64() const;

    /** Get the character limit
     * @return Returns the character limit
     */
    int32_t GetLimitText() const;

    /** Set the character limit
     * @param [in] iChars Number of characters to limit
     */
    void SetLimitText(int32_t iChars);

    /** Get which characters are allowed as input
    */
    std::string GetLimitChars() const;

    /** Set which characters are allowed as input; for example, a color value can set: limit_chars="#0123456789ABCDEFabcdef"
    * @param [in] limitChars List of allowed input characters
    */
    void SetLimitChars(const std::string& limitChars);

    /** Get the image for the focused state
    * @return Returns the image for the focused state
    */
    std::string GetFocusedImage();

    /** Set the image for the focused state
     * @param[in] strImage Image position to set
     */
    void SetFocusedImage(const std::string& strImage);

    /** Set whether zooming with Ctrl + mouse wheel is allowed
    */
    void SetEnableWheelZoom(bool bEnable);

    /** Get whether zooming with Ctrl + mouse wheel is allowed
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
    * @param [in] spinClass Class attribute of the Spin control; the string must contain 3 values; see the rich_edit_spin setting in global.xml for details
    *             Example values: rich_edit_spin_box,rich_edit_spin_btn_up,rich_edit_spin_btn_down
    * @param [in] nMin Minimum numeric value
    * @param [in] nMax Maximum numeric value; if nMin and nMax are both 0, no minimum or maximum is set
    */
    bool SetEnableSpin(bool bEnable, const std::string& spinClass, int64_t nMin = 0, int64_t nMax = 0);

    /** Set the step size for each adjustment using Spin buttons (and arrow keys in number mode)
    * @param [in] nStep Step value; must be greater than 0; default value is 1
    */
    void SetSpinStep(int32_t nStep);

    /** Get the step size for each Spin button adjustment
    */
    int32_t GetSpinStep() const;

public:
    /** Create the caret
     * @param [in] xWidth Caret width
     * @param [in] yHeight Caret height
     */
    void CreateCaret(int32_t xWidth, int32_t yHeight);

    /** Get caret width and height
    */
    void GetCaretSize(int32_t& xWidth, int32_t& yHeight) const;

    /** Set whether to show the caret
     * @param [in] fShow true shows the caret, false hides it
     */
    void ShowCaret(bool fShow);

    /** Set caret color
     * @param[in] dwColor Color value to set; this value must exist in global.xml
     */
    void SetCaretColor(const std::string& dwColor);

    /** Get caret color
     * @return Returns caret color
     */
    std::string GetCaretColor() const;

    /** Get caret rectangle position
     * @return Returns caret rectangle position
     */
    UiRect GetCaretRect() const;

    /** Set caret position
     * @param [in] xPos X-axis coordinate
     * @param [in] yPos Y-axis coordinate
     */
    void SetCaretPos(int32_t xPos, int32_t yPos);

    /** Get caret position
     * @param [out] xPos X-axis coordinate
     * @param [out] yPos Y-axis coordinate
    */
    void GetCaretPos(int32_t& xPos, int32_t& yPos) const;

    /** Do not show the caret in read-only mode
    */
    void SetNoCaretReadonly();

    /** Set whether to use the Control's caret
    */
    void SetUseControlCursor(bool bUseControlCursor);

    /** Get line spacing multiplier
    */
    float GetRowSpacingMul() const;

    /** Set line spacing multiplier (effective only when IsRichText() is true)
    */
    void SetRowSpacingMul(float fRowSpacingMul);

public:
    /** Listen for the Enter key down event
     * @param [in] callbackID ID corresponding to this callback function (used to remove the callback)
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachReturn(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventReturn, callback, callbackID); }

    /** Listen for the ESC key down event
     * @param [in] callback Custom callback invoked when Enter is pressed
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachEsc(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventEsc, callback, callbackID); }

    /** Listen for the TAB key down event
     * @param [in] callback Custom callback invoked when TAB is pressed
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachTab(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTab, callback, callbackID); }

    /* Listen for the zoom ratio change event
     * @param [in] callback Custom callback after the text is modified
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachZoom(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventZoom, callback, callbackID); }

    /* Listen for the text modified event
     * @param [in] callback Custom callback after the text is modified
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachTextChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTextChanged, callback, callbackID); }

    /* Listen for the text selection change event
     * @param [in] callback Custom callback after the text selection changes
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the hyperlink clicked event
     * @param [in] callback Callback invoked after the hyperlink is clicked
     * @param [in] callback Custom callback invoked when Enter is pressed
     */
    void AttachLinkClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLinkClick, callback, callbackID); }

public:
    /** Get the modified flag
     * @return Returns true if the modified flag is set, otherwise false
     */
    bool GetModify() const;

    /** Set the modified flag
     * @param[in] bModified true means the text has been modified, false means unmodified; default is true
     */
    void SetModify(bool bModified = true);

    /** Select all
     * @return Returns the amount of selected content
     */
    int32_t SetSelAll();

    /** Select no content
     */
    void SetSelNone();

    /** Set whether to clear the selection on focus loss
     * @param[in] bOnSel true clears the selection, false keeps it
     */
    void SetNoSelOnKillFocus(bool bOnSel);

    /** Set whether to select all content on focus gain
     * @param[in] bSelAll true selects all content on focus gain, false does not
     */
    void SetSelAllOnFocus(bool bSelAll);

    /** Get the start and end positions of the selected text
     * @param[in] nStartChar Returns the start position
     * @param[in] nEndChar Returns the end position
     */
    void GetSel(int32_t& nStartChar, int32_t& nEndChar) const;

    /** Select a range of content
     * @param[in] nStartChar Start position to select
     * @param[in] nEndChar End position to select
     * @return Returns the number of selected characters
     */
    int32_t SetSel(int32_t nStartChar, int32_t nEndChar);

    /** Replace the selected content
     * @param[in] lpszNewText Text to replace with
     * @param[in] bCanUndo Whether it can be undone; true means yes, otherwise false
     */
    void ReplaceSel(const std::string& lpszNewText, bool bCanUndo);

    /** Get the selected text content
     * @return Returns the selected text content
     */
    std::string GetSelText() const;

    /** Get content in the specified range
     * @param[in] nStartChar Start position
     * @param[in] nEndChar End position
     * @return Returns the content at the specified positions
     */
    std::string GetTextRange(int32_t nStartChar, int32_t nEndChar) const;

    /** Set whether the selected text is hidden or shown
     * @param [in] bHide true hides, false shows
     * @param [in] bChangeStyle Whether to change the style; true changes it, false does not
     */
    void HideSelection(bool bHide = true, bool bChangeStyle = false);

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

    /** Get total line count
     * @return Returns total line count
     */
    int32_t GetLineCount() const;

    /** Get one line of data
     * @param[in] nIndex Line index to retrieve
     * @param[in] nMaxLength Maximum data length to retrieve for the current line
     * @return Returns the retrieved line data
     */
    std::string GetLine(int32_t nIndex, int32_t nMaxLength) const;

    /** Get the index of the first character of the specified line
     * @param[in] nLine Which line to retrieve; defaults to -1, meaning the line at the current insertion point
     * @return Returns the index of the first character of the specified line
     */
    int32_t LineIndex(int32_t nLine = -1) const;

    /** Get the data length of the specified line
     * @param[in] nLine Which line to retrieve; defaults to -1, meaning the line at the current insertion point
     * @return Returns the data length of the specified line
     */
    int32_t LineLength(int32_t nLine = -1) const;

    /** Scroll text
     * @param[in] nLines Specifies the vertical scroll direction
     * @return Returns true on success, false on failure
     */
    bool LineScroll(int32_t nLines);

    /** Get the line number containing the specified character
     * @param[in] nIndex Character index position
     * @return Returns the line number containing the character
     */
    int32_t LineFromChar(int32_t nIndex) const;

    /** Retrieve the client-area coordinates of the specified character in the edit control.
     * @param[in] nChar Character index position
     * @return Returns the client-area coordinates of the character.
     */
    UiPoint PosFromChar(int32_t nChar) const;

    /** Get information about the character nearest to the specified point in the edit control's client area
     * @param[in] pt Coordinate information
     * @return Zero-based character index of the character nearest to the specified point. If the point is beyond the last character in the control, the return value indicates the last character in the edit control.
     */
    int32_t CharFromPos(UiPoint pt) const;

    /** Clear the undo list
     */
    void EmptyUndoBuffer();

    /** Set the number of entries the undo list can hold
     * @param [in] nLimit Maximum number of entries the undo list can hold
     * @return Returns the undo list capacity after setting
     */
    uint32_t SetUndoLimit(uint32_t nLimit);

public:
    /** Scroll the scrollbar up
     * @param[in] deltaValue Unused
     */
    virtual void LineUp(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Scroll the scrollbar down
     * @param[in] deltaValue Unused
     */
    virtual void LineDown(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Page up
     */
    virtual void PageUp() override;

    /** Page down
     */
    virtual void PageDown() override;

    /** Scroll to the top
     */
    virtual void HomeUp() override;

    /** Scroll to the bottom
     * @param[in] arrange Unused
     */
    virtual void EndDown(bool arrange = true) override;

    /** Scroll the scrollbar left
     * @param[in] deltaValue Unused
     */
    virtual void LineLeft(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Scroll the scrollbar right
     * @param[in] deltaValue Unused
     */
    virtual void LineRight(int32_t deltaValue = DUI_NOSET_VALUE) override;

    /** Page left horizontally
     */
    virtual void PageLeft() override;

    /** Page right horizontally
     */
    virtual void PageRight() override;

    /** Scroll to the far left
     */
    virtual void HomeLeft() override;

    /** Scroll to the far right
     */
    virtual void EndRight() override;

public:
    /** Convert screen coordinates to client coordinates
    */
    virtual bool ScreenToClient(UiPoint& pt) override;

    /** Convert client coordinates to screen coordinates
    */
    virtual bool ClientToScreen(UiPoint& pt) override;

    /** Convert font size to the Rich Edit control's font height
    */
    int32_t ConvertToFontHeight(int32_t fontSize) const;

    /** Find text
    * @param [in] findParam Search parameters
    * @param [out] chrgText Matched text, as a range of character indices
    */
    bool FindRichText(const FindTextParam& findParam, TextCharRange& chrgText) const;

    /** Get the text content and convert it to a number
    */
    int64_t GetTextNumber() const;

    /** Convert a number to text and set the text content
    */
    void SetTextNumber(int64_t nValue);

    /** Adjust the numeric text value (virtual function: subclasses such as SpinBox can override it to support decimals or custom formats)
    */
    virtual void AdjustTextNumber(int32_t nDelta);

    /** Set whether to replace line breaks (replaces the string "\\n" with the line break character "\n", so the two characters (\n) can be used in XML as a line break to support multiline text)
    * @param [in] bReplaceNewline true replaces, false does not
    */
    void SetReplaceNewline(bool bReplaceNewline);

    /** Get whether line breaks are replaced (replaces the string "\\n" with the line break character "\n", so the two characters (\n) can be used in XML as a line break to support multiline text)
    * @return true replaces, false does not
    */
    bool IsReplaceNewline() const;

    /** Set whether to hide the selection
     */
    void SetHideSelection(bool fHideSelection);

    /** Whether selected text is hidden (whether selection content is hidden when the control is inactive)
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

    /** Set whether drag-and-drop is enabled
    */
    virtual void SetEnableDragDrop(bool bEnable) override;

    /** Determine whether drag-and-drop is enabled
    */
    virtual bool IsEnableDragDrop() const override;

    /** Get the drop target interface
    * @return Returns the drop target interface; nullptr means drag-and-drop is not supported
    */
    virtual ControlDropTarget_Windows* GetControlDropTarget() override;

#if defined(DUI_RICHEDIT_SUPPORT_RICHTEXT)
public:
    /** Whether it is in rich text mode
     * @return Returns true for rich text mode: supports rich text formats and RTF format
               Returns false for plain text mode: text in plain text controls can have only one format
     */
    bool IsRichText() const;

    /** Set the control to rich text mode
     * @param[in] bRichText true sets rich text mode, false sets plain text mode
     */
    void SetRichText(bool bRichText);

    /** Set whether to preserve the bounds of the selected content
    */
    void SetSaveSelection(bool fSaveSelection);

    /** Get the control's selection type
     * @return Returns the control's selection type; see: https://docs.microsoft.com/en-us/windows/desktop/controls/em-selectiontype
        SEL_TEXT: Text.
        SEL_OBJECT: At least one COM object.
        SEL_MULTICHAR: More than one character of text.
        SEL_MULTIOBJECT: More than one COM object.
     */
    WORD GetSelectionType() const;

    /** Find text
    */
    int32_t FindRichText(DWORD dwFlags, FINDTEXTW& ft) const;

    /** Find text
    */
    int32_t FindRichText(DWORD dwFlags, FINDTEXTEXW& ft) const;

    /** Set zoom percentage
    * @param [in] fZoomRatio Zoom ratio; for example "100" means 100% (no zoom), "200" means 200% zoom
    */
    void SetZoomPercent(uint32_t nZoomPercent);

    /** Get zoom percentage
    */
    uint32_t GetZoomPercent() const;

    /** Get whether automatic URL detection is enabled (read from RichEditHost)
     * @return Returns true if automatic detection is enabled, otherwise false
     */
    bool GetAutoURLDetect() const;

    /** Set whether automatic URL detection is enabled
     * @param[in] bAutoDetect true detects URLs, false does not; default is true
     * @return Returns true on success, false on failure
     */
    bool SetAutoURLDetect(bool bAutoDetect = true);

    /** Get the control's event mask
     * @return Returns the event mask
     */
    DWORD GetEventMask() const;

    /** Set the control's event mask
     * @param[in] dwEventMask Event mask value to set
     * @return Returns the event mask value before setting
     */
    DWORD SetEventMask(DWORD dwEventMask);

    /** Select a range of content
     * @param[in] cr Start and end positions of the text to select
     * @return Returns the number of selected characters
     */
    int32_t SetSel(CHARRANGE& cr);

    /** Whether emitting a Beep sound is allowed
    */
    bool GetAllowBeep() const;

    /** Set whether emitting a Beep sound is allowed
    */
    void SetAllowBeep(bool bAllowBeep);

    /** Set the caret to a visible position
     */
    void ScrollCaret();

    /** Insert text
     * @param[in] nInsertAfterChar Insertion position
     * @param[in] text Text to insert
     * @param[in] bCanUndo Whether it can be undone; true means yes, otherwise false; default is false
     * @return Returns the text position after insertion
     */
    int32_t InsertText(int32_t nInsertAfterChar, const std::string& text, bool bCanUndo = false);

    /** Append text
     * @param [in] text Text to append
     * @param [in] bCanUndo Whether it can be undone; true means yes, otherwise false; default is false
     * @param [in] bScrollBottom Whether to scroll the view to the bottom
     * @return Returns the text position after appending
     */
    int32_t AppendText(const std::string& text, bool bCanUndo = false, bool bScrollBottom = true);

    /** Get character format
     * @param[out] cf Returns the retrieved character format
     * @return Returns the value of dwMask in parameter cf
     */
    DWORD GetDefaultCharFormat(CHARFORMAT2W& cf) const;

    /** Set the default character format
     * @param[in] cf Character format to set
     * @return Returns true on success, false on failure
     */
    bool SetDefaultCharFormat(CHARFORMAT2W& cf);

    /** Get the character format of the selection
     * @param[out] cf Returns the retrieved character format
     * @return Returns the value of dwMask in parameter cf
     */
    DWORD GetSelectionCharFormat(CHARFORMAT2W& cf) const;

    /** Set the character format of the selection
     * @param[in] cf Character format to set
     * @return Returns true on success, false on failure
     */
    bool SetSelectionCharFormat(CHARFORMAT2W& cf);

    /** Set the word format at the current insertion point
     * @param[in] cf Word format to set
     * @return Returns true on success, false on failure
     */
    bool SetWordCharFormat(CHARFORMAT2W& cf);

    /** Get the current paragraph format
     * @param[out] pf Returns the current paragraph format
     * @return Returns the dwMask member of parameter pf
     */
    DWORD GetParaFormat(PARAFORMAT2& pf) const;

    /** Set the current paragraph format
     * @param[in] pf Paragraph format style to set
     * @return Returns true on success, otherwise false
     */
    bool SetParaFormat(PARAFORMAT2& pf);

    /** Get the start and end positions of the selected text
     * @param[out] cr Returns start and end positions
     */
    void GetSel(CHARRANGE& cr) const;

    /** Check whether the specified clipboard format can be pasted
     * @param[in] nFormat Format to check
     * @return Returns true if possible, otherwise false
     */
    BOOL CanPaste(UINT nFormat);

    /** Paste a specific clipboard format into the control
     * @param[in] uClipFormat Clipboard format to specify
     * @param[in] dwAspect Presentation aspect to specify
     * @param[in] hMF If dwAspect is DVASPECT_ICON, this parameter should contain an icon handle
     */
    void PasteSpecial(UINT uClipFormat, DWORD dwAspect = 0, HMETAFILE hMF = 0);

    /** Add a callback to control input content
     * @param[in] nFormat Replacement option specifying the data format; see: https://docs.microsoft.com/en-us/windows/desktop/controls/em-streamin
     * @param[in] es Structure containing custom callbacks
     * @return Returns the size of data read from the stream
     */
    long StreamIn(UINT nFormat, EDITSTREAM& es);

    /** Specify a callback to control output content
     * @param[in] nFormat Replacement option specifying the data format; see: https://docs.microsoft.com/en-us/windows/desktop/controls/em-streamin
     * @param[in] es Structure containing custom callbacks
     * @return Returns the size of data written to the stream
     */
    long StreamOut(UINT nFormat, EDITSTREAM& es);

    /** Append colored text
     * @param[in] str Text content
     * @param[in] color Color value; this value must exist in global.xml
     */
    void AddColorText(const std::string& str, const std::string& color);

    /** Add a hyperlink with the specified font and text color
     * @param[in] str Text content
     * @param[in] color Text color
     * @param[in] linkInfo Link address
     * @param[in] font Font index
     */
    void AddLinkColorTextEx(const std::string& str, const std::string& color, const std::string& linkInfo = "", const std::string& strFontId = "");

#endif

protected:

    //Some virtual functions of the base class
    virtual bool CanPlaceCaptionBar() const override;
    virtual void OnInit() override;
    virtual uint32_t GetControlFlags() const override;

    //Message handlers
    virtual bool OnSetCursor(const EventArgs& msg) override;
    virtual bool OnSetFocus(const EventArgs& msg) override;
    virtual bool OnKillFocus(const EventArgs& msg) override;

    /** Whether to draw the focus rectangle: the edit box shows it only after focus was obtained via TAB and before text editing starts
    */
    virtual bool ShouldPaintFocusRect() const override;

    /** Clear the "focus obtained via TAB" state; the focus rectangle is no longer shown once text editing starts
    */
    virtual void ClearFocusFromTab();

    /** Text character input message
    * @param msg Specific parameter information for text input; details of parameter values follow
    *            ASSERT(msg.eventType == ui::kEventChar)
    *            1. Windows API implementation:
    *               ASSERT((msg.eventData == WM_CHAR) || (msg.eventData == WM_SYSCHAR) || (msg.eventData == WM_UNICHAR));
    *               wParam and lParam are the wParam and lParam values of the corresponding OS message
    *            2. On other platforms, text is delivered through the platform input event path.
    */
    virtual bool OnChar(const EventArgs& msg) override;
    virtual bool OnKeyDown(const EventArgs& msg) override;
    virtual bool OnImeStartComposition(const EventArgs& msg) override;
    virtual bool OnImeEndComposition(const EventArgs& msg) override;
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintBorder(IRender* pRender) override;

    /** Adjust position information of all inner child controls
     * @param[in] items Control list
     */
    virtual void ArrangeChildren(const std::vector<Control*>& items) const;

    /** Enabled state change event
    * @param [in] bChanged true indicates the state changed, false indicates it did not
    */
    virtual void OnSetEnabled(bool bChanged) override;

private:
    /** Show the RichEdit context menu
    * @param [in] point Client-area coordinates (menu popup position)
    * @param [in] bUpdateCaretPos Whether to move the caret to point (true for menus produced by mouse clicks;
    *                             false for menus produced by keyboard shortcuts, keeping the caret position unchanged)
    */
    void ShowPopupMenu(const ui::UiPoint& point, bool bUpdateCaretPos);

    /** Determine whether a character is in the allowed character list
    */
    bool IsInLimitChars(std::wstring::value_type charValue) const;

    /** Determine whether pasting is allowed (checks character and number restrictions)
    * @return If true is returned, pasting is not allowed
    */
    bool IsPasteLimited() const;

    /** Check whether the character satisfies input restrictions
    */
    bool IsInvalidInputChar(std::wstring::value_type charValue) const;

private:
    /** Trigger the text change event
    */
    void OnTextChanged();

    /** Set the Class name for Spin functionality
    */
    bool SetSpinClass(const std::string& spinClass);

    /** Start the timer for adjusting the numeric text value
    */
    void StartAutoAdjustTextNumberTimer(int32_t nDelta);

    /** Start automatically adjusting the numeric text value
    */
    void StartAutoAdjustTextNumber(int32_t nDelta);

    /** Stop automatically adjusting the numeric text value
    */
    void StopAutoAdjustTextNumber();

private:
    /** Set the Class name for the clear button functionality
    */
    void SetClearBtnClass(const std::string& btnClass);

    /** Set the Class name for the show-password button functionality
    */
    void SetShowPasswordBtnClass(const std::string& btnClass);

    /** Set the font ID
    */
    void SetFontIdInternal(const std::string& fontId);

    /** Set the font color
    */
    void SetTextColorInternal(const UiColor& textColor);

    /** Get the format corresponding to the font
    */
    void GetCharFormat(const std::string& fontId, CHARFORMAT2W& cf) const;

    //Horizontal and vertical text alignment
    void SetTextHAlignType(HorAlignType alignType);
    void SetTextVAlignType(VerAlignType alignType);

    /** Draw using a private DC
    */
    void PaintRichEdit(IRender* pRender, const UiRect& rcPaint);

    /** Draw the caret
     * @param[in] pRender Rendering engine
     * @param[in] rcPaint Drawing position
     */
    void PaintCaret(IRender* pRender, const UiRect& rcPaint);

    /** Toggle whether the caret is visible
    */
    void ChangeCaretVisible();

    /** Draw prompt text
     * @param[in] pRender Rendering engine
     */
    void PaintPromptText(IRender* pRender);

    /** Implementation of the message-forwarding control
    */
    void OnMouseMessage(uint32_t uMsg, const EventArgs& msg);

    /** Get clipboard string
    */
    static void GetClipboardText(std::wstring& out);

private:
    //A set of functions used by RichEditHost
    friend class RichEditHost;

    /** Handling of Notify messages
    */
    void OnTxNotify(DWORD iNotify, void* pv);

    /** Get the associated window handle
    */
    HWND GetWindowHWND() const;

    /** Get the device context for drawing
    */
    HDC GetDrawDC() const;

    /** Get the rectangle bounds of the text area
    */
    UiSize GetNaturalSize(LONG width, LONG height);

    /** Set a timer (used by internal callbacks)
    */
    void SetTimer(UINT idTimer, UINT uTimeout);

    /** Cancel a timer (used by internal callbacks)
    */
    void KillTimer(UINT idTimer);

    /** Get the current zoom ratio, expressed as numerator/denominator: 1/64 < (wParam / lParam) < 64
     * @param[out] nNum Zoom ratio numerator
     * @param[out] nDen Zoom ratio denominator
     * @return Returns TRUE if the message was handled
     */
    bool GetZoom(int& nNum, int& nDen) const;

    /** Set the zoom ratio
     * @param[in] nNum Zoom ratio numerator, range: [0, 64]
     * @param[in] nDen Zoom ratio denominator, range: [0, 64]
     * @return Returns true on success, false on failure
     */
    bool SetZoom(int nNum, int nDen);

    /** Reset zoom to the initial state
     * @return Returns true on success, otherwise false
     */
    bool SetZoomOff();

    /** Select all when focus is obtained
    */
    void CheckSelAllOnFocus();

    /** Set line spacing multiplier
    */
    void DoSetRowSpacingMul(float fRowSpacingMul);

private:
    /** Tears down the host text services and releases its initial COM reference. */
    struct RichEditHostDeleter
    {
        void operator()(RichEditHost* pHost) const noexcept;
    };

    //Helper class for the RichEdit control
    RichEditCtrl m_richCtrl;

    //RichEdit Host class; owns the host and performs ShutdownTextServices()/Release() on teardown
    std::unique_ptr<RichEditHost, RichEditHostDeleter> m_pRichHost;

    float m_fRowSpacingMul;     //Line spacing multiplier
    bool m_bWantTab;            //Whether to accept the TAB key; when true, TAB is treated as text input; otherwise TAB is filtered out
    bool m_bWantReturn;         //Whether to accept the Enter key; when true, Enter is treated as text input; otherwise Enter is filtered out
    bool m_bWantCtrlReturn;     //Whether to accept Ctrl + Enter; when true, Enter is treated as text input; otherwise Enter is filtered out
     
    bool m_bSelAllEver;         //Select all only on the first mouse-up after focus is gained

    bool m_bNoSelOnKillFocus;   //Clear text selection on focus loss (for m_bEnabled && IsReadOnly())
    bool m_bSelAllOnFocus;      //Select all text on focus gain (for m_bEnabled && !IsReadOnly())
    bool m_bHideSelection;      //Whether the selection is hidden
    bool m_bContextMenuShown;   //Whether the context menu is currently shown

    bool m_bIsComposition;      //Whether the IME composition window is visible

    bool m_bFocusFromTab;       //Whether focus was obtained via TAB (focus rectangle shown only in this state, cleared after text editing starts)

private:
    bool m_bNoCaretReadonly;    //Do not show the caret in read-only mode
    bool m_bIsCaretVisible;     //Whether the caret is visible
    int32_t m_iCaretPosX;       //Caret X coordinate
    int32_t m_iCaretPosY;       //Caret Y coordinate
    int32_t m_iCaretWidth;      //Caret width
    int32_t m_iCaretHeight;     //Caret height
    UiString m_sCaretColor;     //Caret color

    WeakCallbackFlag m_drawCaretFlag;   //Lifetime of the caret drawing timer
    std::map<UINT, WeakCallbackFlag> m_timerFlagMap; //Internal timers

private:
    UiString m_sFontId;                 //Font ID
    UiString m_sTextColor;              //Normal text color
    UiString m_sDisabledTextColor;      //Text color for the Disabled state
    UiPadding16 m_rcTextPadding;        //Text padding

    UiString m_sFocusBottomBorderColor; //Bottom border color in the focused state
    
    UiString m_sPromptColor;            //Prompt text color
    UiString m_sPromptText;             //Prompt text content (shown only when the edit box is empty)
    UiString m_sPromptTextId;           //Prompt text ID
    bool m_bAllowPrompt;                //Whether prompt text is supported

    uint8_t m_nFocusBottomBorderSize;    //Bottom border size in the focused state

private:
    /** Whether to use the caret configured by Control
    */
    bool m_bUseControlCursor;

    /** Whether zooming with Ctrl + mouse wheel is allowed
    */
    bool m_bEnableWheelZoom;

    /** Whether the default context menu is allowed
    */
    bool m_bEnableDefaultContextMenu;

    /** Whether triggering the text change event is disabled
    */
    bool m_bDisableTextChangeEvent;

    //Whether to replace line breaks (replaces the string "\\n" with the line break character "\n", so the two characters (\n) can be used in XML as a line break to support multiline text)
    bool m_bReplaceNewline;

    /** Set the maximum allowed number (effective only when IsNumberOnly() is true)
    */
    int64_t m_maxNumber;

    /** Set the minimum allowed number (effective only when IsNumberOnly() is true)
    */
    int64_t m_minNumber;

    /** Number format
    */
    UiString m_numberFormat;

    /** List of allowed input characters
    */
    std::unique_ptr<std::wstring::value_type[]> m_pLimitChars;

    /** Container for Spin functionality
    */
    ControlPtrT<VBox> m_pSpinBox;

    /** Step size for each adjustment by Spin buttons (and arrow keys in number mode)
    */
    int32_t m_nSpinStep;

    /** Lifetime management for the automatic numeric text adjustment timer
    */
    WeakCallbackFlag m_flagAdjustTextNumber;

    /** Image shown when focused
    */
    std::unique_ptr<Image> m_pFocusedImage;

    /** Clear function button (effective only in non-read-only mode; non-owning observer, owned by this control's item tree)
    */
    Control* m_pClearButton;

    /** Whether the clear button is enabled (enabled by default)
    */
    bool m_bClearButtonEnabled;

    /** Show/hide password button (effective only in password mode; non-owning observer, owned by this control's item tree)
    */
    Control* m_pShowPasswordButton;

private:
    /** Data structure required for drawing
    */
    struct TxDrawData
    {
    public:
        /** DC required for drawing
        */
        HDC m_hDrawDC;

        /** Original bitmap data of the DC resource
        */
        HGDIOBJ m_hOldBitmap;

        /** Bitmap resource
        */
        HBITMAP m_hBitmap;

        /** Bitmap size
        */
        UiSize m_szBitmap;

        /** Bitmap data pointer
        */
        LPVOID m_pBitmapBits ;

    public:
        TxDrawData();
        ~TxDrawData();

        /** Clean up resources
        */
        void Clear();

        /** Check and rebuild the bitmap
        */
        bool CheckCreateBitmap(HDC hWindowDC, int32_t nWidth, int32_t nHeight);
    };

    /** Data required for drawing
    */
    TxDrawData m_txDrawData;

    /** Alpha channel cache for drawing
    */
    class FastBytes;
    std::unique_ptr<FastBytes> m_pAlphaValues;

    /** Temporary buffer for partial bitmap readback (used only when reading back dirty regions)
    */
    std::unique_ptr<FastBytes> m_pReadBackPixels;

private:
#if !defined(DUI_UNICODE)
    /** Input character in MBCS mode
    */
    std::vector<BYTE> m_pendingChars;

    /** Time of the last input
    */
    DWORD m_dwLastCharTime = 0;
#endif

    /** Interface implementing drag-and-drop; non-null means the feature is enabled
    */
    std::unique_ptr<ControlDropTarget_Windows> m_pControlDropTarget;
};

} // namespace ui

#endif

#endif
