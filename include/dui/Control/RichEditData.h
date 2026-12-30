#ifndef UI_CONTROL_RICHEDIT_DATA_H_
#define UI_CONTROL_RICHEDIT_DATA_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/SharePtr.h"
#include "dui/Render/IRender.h"
#include <unordered_map>
#include <map>
#include <list>

namespace ui
{
/** Physical line range corresponding to the visible text area (used to lazily build the draw cache by visible area)
*/
struct RichTextVisibleRange
{
    /** First physical line number (inclusive) */
    size_t m_nFirstLine = 0;

    /** Last physical line number (inclusive) */
    size_t m_nLastLine = 0;

    /** Logical row index corresponding to the first physical line */
    uint32_t m_nFirstRowIndex = 0;

    /** Top Y coordinate of the first physical line (content coordinates, excluding vertical alignment offset) */
    int32_t m_nFirstLineTop = 0;

    /** Bottom Y coordinate of the content for draw cache construction (construction stops upon reaching this position) */
    int32_t m_nBottom = 0;

    /** Total number of logical rows in the full text */
    uint32_t m_nTotalRowCount = 0;
};

/** Interface for generating formatted text used for drawing text
*/
class DUI_API IRichTextData
{
public:
    /** Converts text into a drawable format
    * @param [in] textView Text view split and organized by line, one item per line (lines split at '\n')
    * @param [out] richTextDataList Returns the formatted text; the returned container count must match the passed textView; if a line is not updated, it can be filled with empty data: RichTextData()
    * @param [in] nStartLine Starting line number to recompute (used for incremental computation)
    * @param [in] modifiedLines Line numbers that were modified (used for incremental computation)
    */
    virtual bool GetRichTextForDraw(const std::vector<std::wstring_view>& textView,
                                    RichTextDataList& richTextDataList,
                                    size_t nStartLine = (size_t)-1,
                                    const std::vector<size_t>& modifiedLines = std::vector<size_t>()) const = 0;

    /** Gets the text drawing rectangle (call this interface at any time when needed to obtain the rectangle for drawing text)
    * @return Returns the current text drawing rectangle; padding and scrollbar space must be excluded from it
    */
    virtual UiRect GetRichTextDrawRect() const = 0;

    /** Gets the drawing opacity
    */
    virtual uint8_t GetDrawAlpha() const = 0;

    /** Event indicating that the text area has been recalculated
    */
    virtual void OnTextRectsChanged() = 0;

    /** Gets the line height
    */
    virtual int32_t GetTextRowHeight() const = 0;

    /** Gets the caret width
    */
    virtual int32_t GetTextCaretWidth() const = 0;

    /** Whether password mode is currently enabled
    */
    virtual bool IsTextPasswordMode() const = 0;

    /** Handles display characters in password mode
    */
    virtual void ReplacePasswordChar(std::wstring& text) const = 0;

    /** Gets the text length limit
    */
    virtual int32_t GetTextLimitLength() const = 0;

    /** Called when the text length exceeds the limit and this modification is discarded
    */
    virtual void OnTextLimitExceeded() = 0;

    /** Whether the text is in read-only mode
    */
    virtual bool IsTextReadOnlyMode() const = 0;

    /** Whether the text is in disabled mode
    */
    virtual bool IsTextDisabledMode() const = 0;
};

class DUI_API RichEditData
{
public:
    explicit RichEditData(IRichTextData* pRichTextData);
    RichEditData(const RichEditData&) = delete;
    RichEditData& operator=(const RichEditData&) = delete;
    virtual ~RichEditData();

public:
    /** Sets the associated render interface
    */
    void SetRender(IRender* pRender);

    /** Sets the associated render interface factory
    */
    void SetRenderFactory(IRenderFactory* pRenderFactory);

    /** Sets single-line text mode; text is not wrapped when drawing and newline characters ('\n') are ignored
    */
    void SetSingleLineMode(bool bSingleLineMode);

    /** Whether single-line text mode is enabled
    */
    bool IsSingleLineMode() const;

    /** Sets the horizontal alignment of the text (applies to the entire text)
    */
    void SetTextHAlignType(HorAlignType hAlignType);

    /** Gets the horizontal alignment of the text
    */
    HorAlignType GetHAlignType() const;

    /** Sets the vertical alignment of the text (applies to the entire text)
    */
    void SetTextVAlignType(VerAlignType vAlignType);

    /** Gets the vertical alignment of the text
    */
    VerAlignType GetVAlignType() const;

    /** Scrollbar position of the text
    */
    void SetScrollOffset(const UiSize& szScrollOffset);

    /** Computes the rectangle needed to display the text (used to estimate the control size)
    * @param [int] rcAvailable Available rectangle
    */
    UiRect EstimateTextDisplayBounds(const UiRect& rcAvailable);

public:
    /** Sets the text and clears the Undo/Redo history
     * @param [in] text Text content
     * @return Returns true if the text changed, false if it did not change
     */
    bool SetText(const std::wstring& text);

    /** Replaces text in the specified range (all text addition, modification and deletion operations go through this function)
     *  (1) If nStartChar == nEndChar, inserts text at this position
     *  (2) If nEndChar > nStartChar, replaces text
     *  (3) If nStartChar < nEndChar, the arguments are invalid
     * @param [in] text Text content
     * @param [in] nStartChar Start index
     * @param [in] nEndChar End index
     * @param [in] bCanUndo Whether undo is allowed; true means allowed, otherwise false
     * @param [in] bClearRedo Whether to clear the Redo list; effective only when bCanUndo is false
     * @param [in] bMergeUndo Whether to try merging with the previous undo record (consecutive input/deletion is merged into one)
     * @return Returns true if the text changed, false if it did not change
     */
    bool ReplaceText(int32_t nStartChar, int32_t nEndChar, const std::wstring& text, bool bCanUndo = true, bool bClearRedo = true, bool bMergeUndo = false);

    /** Gets the text
    */
    std::wstring GetText() const;

    /** Gets the text view; the text view is organized by line, one item per line (lines split at '\n')
    */
    void GetTextView(std::vector<std::wstring_view>& textView) const;

    /** Gets the text view for the specified physical line range (used to lazily build the draw cache by visible area)
    * @param [out] textView Returned text view, one item per line
    * @param [in] nFirstLine First physical line number
    * @param [in] nLineCount Number of lines
    */
    void GetTextView(std::vector<std::wstring_view>& textView, size_t nFirstLine, size_t nLineCount) const;

    /** Gets the physical line range corresponding to the visible area (prefetches one screen above and below, used to lazily build the draw cache by visible area)
    * @param [in] rcDrawText Text drawing area (excluding scroll offset)
    * @param [in] szScrollOffset Scrollbar position
    * @param [out] range Returned line range information
    * @return Returns true on success, false if line data is not ready yet (the caller should fall back to full construction)
    */
    bool GetVisibleLineRange(const UiRect& rcDrawText, const UiSize& szScrollOffset, RichTextVisibleRange& range) const;

    /** Gets the content length (number of characters in UTF-16 encoding)
     * @return Returns the text content length
     */
    size_t GetTextLength() const;

    /** Whether it is empty
    */
    bool IsEmpty() const;

    /** Gets the text in the specified range [nStartChar, nEndChar)
     * @param[in] nStartChar Start index
     * @param[in] nEndChar End index
     */
    std::wstring GetTextRange(int32_t nStartChar, int32_t nEndChar) const;

    /** Determines whether the specified range contains text content
     * @param[in] nStartChar Start index
     * @param[in] nEndChar End index
     */
    bool HasTextRange(int32_t nStartChar, int32_t nEndChar) const;

    /** Sets the undo limit
    */
    void SetUndoLimit(uint32_t nUndoLimit);

    /** Gets the undo limit
    */
    uint32_t GetUndoLimit() const;

    /** Whether undo is available
    */
    bool CanUndo() const;

    /** Undo operation
     * @param [out] nEndCharIndex Returns the ending character index
     * @return Returns true on success, false on failure
     */
    bool Undo(int32_t& nEndCharIndex);

    /** Whether redo is available
    */
    bool CanRedo() const;

    /** Redo operation
     * @param [out] nEndCharIndex Returns the ending character index
     * @return Returns true on success, false on failure
     */
    bool Redo(int32_t& nEndCharIndex);

    /** Clears the undo list
    */
    void EmptyUndoBuffer();

    /** Clears the content
     */
    void Clear();

    /** Finds text
    * @param [in] bMatchCase Whether to match case when searching
    * @param [in] bMatchWholeWord Whether to match whole words when searching
    * @param [in] bFindDown Whether to search forward; true means forward, false means reverse
    * @param [in] nFindStartChar Start value of the character search range
    * @param [in] nFindEndChar End value of the character search range
    * @param [in] findText Text content to search for
    * @param [out] chrgText Matched text, as a range of character indexes
    */
    bool FindRichText(bool bMatchCase, bool bMatchWholeWord, bool bFindDown,
                      int32_t nFindStartChar, int32_t nFindEndChar,
                      const std::wstring& findText,
                      int32_t& nFoundStartChar, int32_t& nFoundEndChar) const;

public:
    /** Gets the total number of lines
     * @return Returns the total number of lines
     */
    int32_t GetRowCount();

    /** Gets one line of data
     * @param[in] nRowIndex Line number
     * @return Returns the retrieved line of data
     */
    std::wstring GetRowText(int32_t nRowIndex);

    /** Gets the first character index of the specified line
     * @param[in] nRowIndex Line number
     * @return Returns the first character index of the specified line, or -1 on failure
     */
    int32_t RowIndex(int32_t nRowIndex);

    /** Gets the data length of the specified line
     * @param[in] nRowIndex Line number
     * @return Returns the data length of the specified line
     */
    int32_t RowLength(int32_t nRowIndex);

    /** Gets the line number containing the specified character
     * @param[in] nCharIndex Character index
     * @return Returns the line number containing the character
     */
    int32_t RowFromChar(int32_t nCharIndex);

public:
    /** Gets the caret position of the specified character
    * @param[in] nCharIndex Character index position
    */
    UiPoint CaretPosFromChar(int32_t nCharIndex);

    /** Retrieves the client-area coordinates of the specified character in the edit control.
     * @param[in] nCharIndex Character index position
     * @return Returns the client-area coordinates containing the character.
     */
    UiPoint PosFromChar(int32_t nCharIndex);

    /** Retrieves information about the character closest to the specified point in the edit control's client area
     * @param[in] pt Coordinate information (the caller is responsible for handling the scrollbar offset)
     * @return Returns the zero-based character index of the character closest to the specified point. If the specified point is beyond the last character in the control, the return value indicates the last character in the edit control.
     */
    int32_t CharFromPos(UiPoint pt);

    /** Retrieves information about the character closest to the specified point in the edit control's client area
     * @param[in] pt Coordinate information (the caller is responsible for handling the scrollbar offset)
     * @param[out] bAtRowEnd Returns true when the point is to the right of the visible row's content (with soft wrapping, the caret must be shown at the end of the previous visible row)
     * @return Returns the zero-based character index of the character closest to the specified point. If the specified point is beyond the last character in the control, the return value indicates the last character in the edit control.
     */
    int32_t CharFromPos(UiPoint pt, bool& bAtRowEnd);

    /** Gets the rectangle of the line containing the specified character (including areas without text)
    * @param[in] nCharIndex Character index
    */
    UiRect GetCharRowRect(int32_t nCharIndex);

    /** Gets the rectangles of the lines containing the selected text
     * @param [in] nStartChar Start index
     * @param [in] nEndChar End index
     * @param [out] rowTextRectFs Rectangle of each line (logical rows)
     */
    void GetCharRangeRects(int32_t nStartChar, int32_t nEndChar, std::map<int32_t, UiRectF>& rowTextRectFs);

public:
    /** Gets the index of the next valid character (newline characters are skipped)
    * @param [in] nCharIndex Character index
    * @return Returns the index of the next valid character
    */
    int32_t GetNextValidCharIndex(int32_t nCharIndex);

    /** Gets the index of the previous valid character (newline characters are skipped)
    * @param [in] nCharIndex Character index
    * @return Returns the index of the previous valid character
    */
    int32_t GetPrevValidCharIndex(int32_t nCharIndex);

    /** Gets the index of the next valid word (split by spaces or punctuation)
    * @param [in] nCharIndex Character index
    * @return Returns the index of the next valid character
    */
    int32_t GetNextValidWordIndex(int32_t nCharIndex);

    /** Gets the index of the previous valid word (split by spaces or punctuation)
    * @param [in] nCharIndex Character index
    * @return Returns the index of the previous valid character
    */
    int32_t GetPrevValidWordIndex(int32_t nCharIndex);

    /** Gets the start and end indexes of the word near the current position
    * @param [in] nCharIndex Character index
    * @param [out] nWordStartIndex Start index of the word
    * @param [out] nWordEndIndex End index of the word
    */
    bool GetCurrentWordIndex(int32_t nCharIndex, int32_t& nWordStartIndex, int32_t& nWordEndIndex);

    /** Gets the character index at the start of this line
    * @param [in] nCharIndex Character index
    * @return Returns the character index at the start of this line
    */
    int32_t GetRowStartCharIndex(int32_t nCharIndex);

    /** Gets the character index at the end of this line
    * @param [in] nCharIndex Character index
    * @return Returns the character index at the end of this line
    */
    int32_t GetRowEndCharIndex(int32_t nCharIndex);

    /** Gets the character index at the start of this visual row (the logical row after automatic wrapping)
    * @param [in] nCharIndex Character index
    * @return Returns the character index at the start of this visual row
    */
    int32_t GetVisualRowStartCharIndex(int32_t nCharIndex);

    /** Gets the caret index at the end of this visual row (the logical row after automatic wrapping)
    * With soft wrapping, returns the start index of the next visual row (the caret must be shown at the end of the current visual row);
    * with hard wrapping, returns the position before the newline character (same as the return value of GetRowEndCharIndex)
    * @param [in] nCharIndex Character index
    * @return Returns the caret index at the end of this visual row
    */
    int32_t GetVisualRowEndCharIndex(int32_t nCharIndex);

    /** Determines whether the specified index is the start of a continuation row produced by soft wrapping (automatic wrapping)
    * @param [in] nCharIndex Character index
    * @return Returns true if the index is a row start produced by soft wrapping (in this case the caret is shown at the end of the previous visual row)
    */
    bool IsSoftWrapRowStartCharIndex(int32_t nCharIndex);

    /** Gets the caret coordinates for the specified index when it is shown at the end of the previous visual row
    * @param [in] nCharIndex Character index (must be a row start index produced by soft wrapping)
    * @return Returns the caret coordinates (client-area coordinates)
    */
    UiPoint CaretPosFromVisualRowEnd(int32_t nCharIndex);

    /** Gets the character width corresponding to the index
    * @param [in] nCharIndex Character index
    */
    int32_t GetCharWidthValue(int32_t nCharIndex);

public:
    /** Sets the text draw cache
    */
    void SetDrawRichTextCache(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache);

    /** Gets the text draw cache
    */
    const std::shared_ptr<DrawRichTextCache>& GetDrawRichTextCache() const;

    /** Clears the draw cache
    */
    void ClearDrawRichTextCache();

    /** Sets the physical line range covered by the draw cache
    */
    void SetDrawRichTextCacheRange(size_t nFirstLine, size_t nLineCount);

    /** Whether the physical line range covered by the draw cache matches the specified range
    */
    bool IsDrawRichTextCacheRangeMatched(size_t nFirstLine, size_t nLineCount) const;

    /** Marks the cache as needing recalculation
    */
    void SetCacheDirty(bool bDirty);

    /** Gets the rectangle occupied by the text
    */
    const UiRect& GetTextRect() const;

    /** Gets the vertical alignment offset
    */
    int32_t GetTextRectOfssetY() const;

    /** Gets the horizontal alignment offset (by logical row)
    */
    const std::vector<int32_t>& GetTextRowXOffset() const;

    /** Checks and recalculates text areas as needed
    */
    void CheckCalcTextRects();

    /** Truncates text according to the character count limit
    */
    void TruncateLimitText(std::wstring& text, int32_t nLimitLen) const;

private:
    /** Converts internal coordinates to external coordinates
    */
    const UiPoint& ConvertToExternal(UiPoint& pt) const;
    const UiRect& ConvertToExternal(UiRect& rect) const;
    const UiRectF& ConvertToExternal(UiRectF& rect) const;

    /** Converts external coordinates to internal coordinates
    */
    const UiPoint& ConvertToInternal(UiPoint& pt) const;
    const UiRect& ConvertToInternal(UiRect& rect) const;

private:
    /** Sets the text drawing area
    */
    void SetTextDrawRect(const UiRect& rcTextDrawRect, bool bCheckDirty);

    /** Splits text into multiple lines by newline characters ('\n')
    */
    void SplitLines(const std::wstring_view& textView, std::vector<std::wstring_view>& lineTextViewList) const;

    /** Clears the undo list
    */
    void ClearUndoList();

    /** Records an operation in the undo list
    */
    void AddToUndoList(int32_t nStartChar, const std::wstring& newText, const std::wstring& oldText, bool bMergeUndo = false);

    /** Computes the rectangle occupied by the text from the cache
    */
    void CalcCacheTextRects(UiRect& rcTextRect) const;

    /** Updates the vertical coordinate of each text line according to alignment
    */
    void UpdateRowTextOffsetY(RichTextLineInfoList& lineTextInfo, int32_t nOffsetY) const;

    /** Updates the horizontal coordinate of each text line according to alignment
    */
    void UpdateRowTextOffsetX(RichTextLineInfoList& lineTextInfo, HorAlignType hAlignType, std::vector<int32_t>& rowXOffset, bool& bTextRectXOffsetUpdated) const;

    /** Updates the index data of physical lines: row index range (m_lineRowBeginIndex) and line top coordinate (m_lineTop)
    * @param [in] nStartLine Physical line from which to start updating (data of preceding lines remains unchanged)
    */
    void UpdateLineIndexData(size_t nStartLine);

    /** Computes text area information (full recalculation)
    */
    void CalcTextRectsFull();

    /** Computes text area information (recalculates only the modified text)
    * @param [in] nStartLine Starting line number to recalculate
    * @param [in] modifiedLines Modified line numbers
    * @param [in] deletedLines Deleted lines
    */
    void CalcTextRectsPart(size_t nStartLine,
                           const std::vector<size_t>& modifiedLines,
                           const std::vector<size_t>& deletedLines);

    /** In edit mode, if the last character is a newline, appends an empty line so the caret can be positioned on the final empty line
    */
    void AppendEmptyLine(RichTextLineInfoList& lineTextInfo) const;

    /** Removes the final empty line
    */
    void RemoveEmptyLine(RichTextLineInfoList& lineTextInfo) const;

    /** Checks whether the line data is valid
    */
    void CheckLineTextData(const RichTextLineInfoList& lineTextInfo, size_t nIndex) const;

    /** Locates the lines containing the character range and the offset within each line
    * @param [in] nStartChar Start index
    * @param [in] nEndChar End index, nEndChar >= nStartChar
    * @param [out] nStartLine Start line number, physical line
    * @param [out] nEndLine  End line number, physical line, nEndLine >= nStartLine
    * @param [out] nStartCharLineOffset Offset of the start character within the start line, valid range [0, line text length)
    * @param [out] nEndCharLineOffset Offset of the end character within the end line, valid range [0, line text length)
    */
    bool FindLineTextPos(int32_t nStartChar, int32_t nEndChar,
                         size_t& nStartLine, size_t& nEndLine,
                         size_t& nStartCharLineOffset, size_t& nEndCharLineOffset) const;

    /** Determines whether a character is a separator (space, punctuation, etc.)
    */
    bool IsSeperatorChar(std::wstring::value_type ch) const;

    /** Gets the physical line number and the logical row index within the line for the specified character
    * @param [in] nCharIndex Character index position
    * @param [out] nLineNumber Physical line number
    * @param [out] nLineRowIndex Logical row index within the physical line (numbered from 0 in each line)
    * @param [out] nStartCharRowOffset Character offset within the logical row
    */
    bool GetCharLineRowIndex(int32_t nCharIndex,
                             size_t& nLineNumber,
                             size_t& nLineRowIndex,
                             size_t& nStartCharRowOffset) const;

    /** Gets the data of the line containing the specified character
    * @param [in] nCharIndex Character index position
    * @param [out] nStartCharRowOffset Character offset within the logical row
    */
    const RichTextRowInfo* GetCharRowInfo(int32_t nCharIndex, size_t& nStartCharRowOffset) const;

    /** Gets the line containing a point
    */
    const RichTextRowInfo* GetRowInfoFromPoint(const UiPoint& pt) const;

    /** Gets the data of the first line
    */
    const RichTextRowInfo* GetFirstRowInfo() const;

    /** Gets the data of the last line
    */
    const RichTextRowInfo* GetLastRowInfo() const;

    /** Gets the start character index of a line of data; returns (size_t)-1 if not found
    */
    size_t GetRowInfoStartIndex(const RichTextRowInfo* pRowInfo) const;

    /** Updates line height data (update after incremental drawing)
    * @param [in] nDrawStartLineIndex Line from which to start processing
    */
    void UpdateRowInfo(size_t nDrawStartLineIndex);

    /** Gets the caret position for empty text
    */
    UiPoint PosForEmptyText() const;

    /** Union functions suited to business logic
    */
    void UnionRect(UiRect& rect, const UiRect& r) const;
    void UnionRectF(UiRectF& rect, const UiRectF& r) const;

private:
    /** Interface for generating drawable text
    */
    IRichTextData* m_pRichText;

    /** Whether single-line text mode is enabled
    */
    bool m_bSingleLineMode;

    /** Text horizontal alignment
    */
    HorAlignType m_hAlignType;

    /** Text vertical alignment
    */
    VerAlignType m_vAlignType;

    /** Associated render interface
    */
    IRender* m_pRender;

    /** Associated render interface factory
    */
    IRenderFactory* m_pRenderFactory;

    /** Text drawing area
    */
    UiRect m_rcTextDrawRect;

    /** Area occupied by the text
    */
    UiRect m_rcTextRect;

    /** Whether the vertical offset (Y coordinate) of the text has been updated
    */
    bool m_bTextRectYOffsetUpdated;

    /** Whether the horizontal offset (X coordinate) of the text has been updated
    */
    bool m_bTextRectXOffsetUpdated;

    /** List of horizontal offsets per line (logical rows)
    */
    std::vector<int32_t> m_rowXOffset;

    /** Scrollbar position of the text
    */
    UiSize m_szScrollOffset;

private:
    /** Text data, split by physical lines
    */
    RichTextLineInfoList m_lineTextInfo;

    /** Text draw cache
    */
    std::shared_ptr<DrawRichTextCache> m_spDrawRichTextCache;

    /** First physical line number covered by the draw cache (the draw cache is lazily built by visible area and covers only some lines)
    */
    size_t m_nDrawCacheFirstLine = 0;

    /** Number of physical lines covered by the draw cache (0 means the draw cache is empty)
    */
    size_t m_nDrawCacheLineCount = 0;

    /** First logical row index of each physical line (m_lineRowBeginIndex[i] is the number of logical rows before line i;
        there is one extra element at the end representing the total logical row count of the full text)
    */
    std::vector<uint32_t> m_lineRowBeginIndex;

    /** Top Y coordinate of each physical line (content coordinates, excluding vertical alignment offset)
    */
    std::vector<int32_t> m_lineTop;

    /** Cache data validity flag
    */
    bool m_bCacheDirty;

private:
    /** Undo data
    */
    struct TUndoData
    {
        int32_t m_nStartChar = -1;
        std::wstring m_newText;
        std::wstring m_oldText;
    };

    /** Undo data list
    */
    std::list<TUndoData> m_undoList;

    /** Redo data list
    */
    std::list<TUndoData> m_redoList;

    /** Whether the previous undo record may still be merged (consecutive input/deletion is merged into one record)
    */
    bool m_bLastUndoCanMerge;

    /** Maximum number of undo/redo steps
    */
    uint32_t m_nUndoLimit;
};

} //namespace ui

#endif // UI_CONTROL_RICHEDIT_DATA_H_
