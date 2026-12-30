#ifndef UI_CONTROL_RICHTEXT_IMPL_H_
#define UI_CONTROL_RICHTEXT_IMPL_H_

#include "dui/Core/Control.h"
#include "dui/Control/RichTextUtil.h"
#include "dui/Render/IRender.h"

#include <set>

namespace ui 
{
/** Formatted text slice produced by parsing RichText XML
*/
class DUI_API RichTextSlice
{
public:
    /** Node name
    */
    UiString m_nodeName;

    /** Text content (UTF-16 encoded)
    */
    std::wstring m_text;

    /** Hyperlink URL: "href"
    */
    UiString m_linkUrl;

    /** Custom tooltip text for the hyperlink: "title" (uses the URL as the tooltip when empty)
    */
    UiString m_linkTitle;

    /** Text color: "color"
    */
    UiString m_textColor;

    /** Background color: "color"
    */
    UiString m_bgColor;

    /** Font information
    */
    UiFont m_fontInfo;

    /** Font scale factor (for <h1>-<h6>, <sup>, <sub>); 1.0 means no scaling
    */
    float m_fFontScale = 1.0f;

    /** Baseline offset (pixels at 96 DPI; negative moves up, positive moves down), used for <sup>/<sub>
    */
    int32_t m_nBaselineOffset = 0;

    /** Baseline offset scale (percentage relative to the parent node's font size; negative moves up, positive moves down), used for <sup>/<sub>
    * Text is drawn top-aligned within the text box, so shrinking the font size raises the baseline itself; this value must therefore be set together with m_fFontScale
    */
    float m_fBaselineScale = 0.0f;

    /** Line spacing additive amount (pixels at 96 DPI), used for paragraph spacing
    */
    float m_fRowSpacingAdd = 0.0f;

    /** Horizontal alignment: -1 inherits, 0 left, 1 center, 2 right, 3 justify (for <p align>)
    */
    int8_t m_nHAlign = -1;

    /** Whether this is a horizontal rule (for <hr>)
    */
    bool m_bHorizontalRule = false;

    /** Resource path of the inline image (for <img src>)
    */
    UiString m_imageSrc;

    /** Display width of the inline image (pixels at 96 DPI; 0 means use the original size)
    */
    int32_t m_nImageWidth = 0;

    /** Display height of the inline image (pixels at 96 DPI; 0 means use the original size)
    */
    int32_t m_nImageHeight = 0;

public:
    /** Child nodes
    */
    std::vector<RichTextSlice> m_children;
};

/** Formatted text (HTML-like format)
*/
class DUI_API RichTextImpl
{
public:
    explicit RichTextImpl(Control* pOwner);
    RichTextImpl(const RichTextImpl& r) = delete;
    RichTextImpl& operator=(const RichTextImpl& r) = delete;
    ~RichTextImpl();

    /** Set properties related to formatted text
    * @param [in] strName Property name
    * @param [in] strValue Property value
    * @return true if the property is recognized and handled; false if unknown
    */
    bool SetAttribute(const std::string& strName, const std::string& strValue);

    /** Paint the formatted text
    * @param [in] pRender Render interface; does nothing if nullptr
    */
    void PaintText(IRender* pRender);

    /** The bound window has changed
    */
    void OnWindowChanged();

    /** Called when DPI changes; updates control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching Dpi().GetScale()
    */
    void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale);

    /** Calculate the text area size (width and height)
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated control text size, including padding (Box) and excluding margin
     */
    UiSize EstimateText(UiSize szAvailable);

public:
    /** Get the text padding
     */
    UiPadding GetTextPadding() const;

    /** Set text padding information; DPI adaptation is performed internally
     * @param [in] padding The four sides of the rectangle represent the four padding values
     * @param [in] bNeedDpiScale Apply DPI scaling; defaults to true
     */
    void SetTextPadding(UiPadding padding, bool bNeedDpiScale = true);

    /** Get the current font ID
     * @return Returns the font ID, which is defined in global.xml
     */
    std::string GetFontId() const;

    /** Set the current font ID
     * @param [in] strFontId Font ID to set; the ID must exist in global.xml
     */
    void SetFontId(const std::string& strFontId);

    /** Get the default text color
     */
    std::string GetTextColor() const;

    /** Set the default text color
     */
    void SetTextColor(const std::string& sTextColor);

    /** Get the line spacing multiplier
    */
    float GetRowSpacingMul() const;

    /** Line spacing multiplier: a scale factor of the font size (usually 1.0 by default, i.e., 100% of the font size), used to adjust line spacing proportionally
    */
    void SetRowSpacingMul(float fRowSpacingMul);

    /** Get the line spacing additive amount
    */
    float GetRowSpacingAdd() const;

    /** Line spacing additive amount: a fixed additional pixel value (usually 0 by default), used to add a fixed offset (in pixels) on top of the proportional adjustment
    */
    void SetRowSpacingAdd(float fRowSpacingAdd);

    /** Get how text is displayed when it exceeds the rectangle
     * @return When true and in multi-line mode, content wraps; false means truncation
     */
    bool IsWordWrap() const;

    /** Set how text is displayed when it exceeds the rectangle
     * @param[in] bWordWrap When true and in multi-line mode, content wraps; false means truncation
     */
    void SetWordWrap(bool bWordWrap);

    /** Set the horizontal text alignment
    */
    void SetTextHAlignType(HorAlignType alignType);

    /** Get the horizontal text alignment
    */
    HorAlignType GetHAlignType() const;

    /** Set the vertical text alignment
    */
    void SetTextVAlignType(VerAlignType alignType);

    /** Set whether horizontal justification is enabled
    */
    void SetTextHAlignJustify(bool bJustify);

    /** Set the spacing between two adjacent characters (in pixels, already DPI-scaled)
    */
    void SetLetterSpacing(float fLetterSpacing);

    /** Set whether an ellipsis is shown at the end when text exceeds the visible area
    */
    void SetTextOverflowEllipsis(bool bEllipsis);

    /** Get the vertical text alignment
    */
    VerAlignType GetVAlignType() const;

public:
    /** Set formatted text
    * @param [in] richText Formatted text content
    * @param [in] bRedraw true triggers a redraw; false does not
    */
    bool SetText(const std::string& richText, bool bRedraw = true);

    /** Set the formatted text ID
    * @param [in] richTextId Formatted text content ID
    * @param [in] bRedraw true triggers a redraw; false does not
    */
    bool SetTextId(const std::string& richTextId, bool bRedraw = true);

    /** Clear the original formatted text
    */
    void Clear();

    /** Append a text slice
    * @param [in] textSlice Text slice
    * @param [in] bRedraw true triggers an immediate redraw; false does not
    *                    (set to false during batch appends or parsing, then call Redraw once when done)
    */
    void AppendTextSlice(RichTextSlice&& textSlice, bool bRedraw = true);

    /** Append a text slice
    * @param [in] textSlice Text slice
    * @param [in] bRedraw true triggers an immediate redraw; false does not
    *                    (set to false during batch appends or parsing, then call Redraw once when done)
    */
    void AppendTextSlice(const RichTextSlice& textSlice, bool bRedraw = true);

    /** Append formatted text (appends after existing content without clearing it)
    * @param [in] richText Formatted text content (plain text or HTML-like tags)
    * @param [in] bRedraw true triggers a redraw after appending; false does not
    */
    bool AppendText(const std::string& richText, bool bRedraw = true);

    /** Set hyperlink text colors
    * @param [in] normalColor Color in the normal state; empty means unchanged
    * @param [in] hoveredColor Color in the hovered state; empty means unchanged
    * @param [in] pressedColor Color in the pressed state; empty means unchanged
    * @param [in] visitedColor Color in the visited (clicked) state; empty means unchanged
    */
    void SetLinkColor(const std::string& normalColor, const std::string& hoveredColor,
                      const std::string& pressedColor, const std::string& visitedColor = "");

    /** Get the number of hyperlinks (consecutive text slices with the same URL count as one link)
    */
    size_t GetLinkCount() const;

    /** Get the URL of the specified link
    * @param [in] nLinkIndex Link index, range: [0, GetLinkCount())
    * @return Returns the link URL, or an empty string if the index is invalid
    */
    std::string GetLinkUrl(size_t nLinkIndex) const;

    /** Get the drawing rectangle of the specified link
    * @param [in] nLinkIndex Link index, range: [0, GetLinkCount())
    * @param [out] rcLink Receives the link's drawing rectangle (the combined range of multiple text slices)
    * @return true on success; false if the index is invalid or the link layout has not completed
    */
    bool GetLinkRect(size_t nLinkIndex, UiRect& rcLink) const;

    /** Get the tooltip text of the specified link (title attribute; returns the URL if title is not set)
    * @param [in] nLinkIndex Link index, range: [0, GetLinkCount())
    * @return Returns the link's tooltip text, or an empty string if the index is invalid
    */
    std::string GetLinkTitle(size_t nLinkIndex) const;

    /** Get the link index currently hovered by the mouse (-1 means none)
    * Note: can be used for accessibility information (e.g., showing the hovered link URL in a status bar)
    */
    int32_t GetHoveredLinkIndex() const { return m_nHoveredLinkGroup; }

    /** Get the link index currently focused by the keyboard (-1 means none)
    */
    int32_t GetFocusedLinkIndex() const { return m_nFocusedLinkGroup; }

    /** Get paragraph spacing (pixels at 96 DPI)
    */
    int32_t GetParagraphSpacing() const { return m_nParagraphSpacing; }

    /** Trim the text according to the Trim scheme, removing extra whitespace
    * @param [in,out] text Input text to process; receives the processed text
    * @return Returns a reference to text
    */
    const std::string& TrimText(std::string& text);

    /** Trim the text according to the Trim scheme, removing extra whitespace
    * @param [in] text Input text to process
    * @return Returns the processed string
    */
    std::string TrimText(const std::string::value_type* text);

    /** Set whether redrawing is enabled
    * @param [in] bEnable true allows redrawing; false disables it
    */
    void SetEnableRedraw(bool bEnable);

    /** Get whether redrawing is enabled
    */
    bool IsEnableRedraw() const;

    /** Set the alpha used during painting (does not trigger a redraw; intended for external code to set while painting to avoid window repaints)
    * @param [in] nAlpha Alpha value, range: [0, 255]
    */
    void SetPaintAlpha(uint8_t nAlpha);

    /** Get the alpha used during painting (returns the owning control's alpha if not explicitly set)
    */
    uint8_t GetPaintAlpha() const;

public:
    /** Set whether mouse text selection is enabled (defaults to true)
    */
    void SetEnableTextSelect(bool bEnable);

    /** Get whether mouse text selection is enabled
    */
    bool IsEnableTextSelect() const { return m_bEnableTextSelect; }

    /** Whether any text is selected
    */
    bool HasSelection() const;

    /** Get the selected text (line breaks are normalized to "\r\n")
    */
    std::string GetSelectedText() const;

    /** Copy the selected text to the clipboard
    * @return true if copied; false if no text is selected
    */
    bool CopySelectedText();

    /** Select all text
    */
    void SelectAll();

    /** Clear the selection
    */
    void ClearSelection();

public:
    /** Output the formatted text
    */
    std::string ToString() const;

public:
    /** Redraw
    */
    void Redraw();

    /** Redraw
    */
    void Invalidate();

    // Mouse messages (true: message handled; false: not handled, forward to parent control)
    void ButtonDown(const EventArgs& msg);
    void ButtonUp(const EventArgs& msg);
    void MouseMove(const EventArgs& msg);
    void MouseHover(const EventArgs& msg);
    void MouseLeave(const EventArgs& msg);
    bool OnSetCursor(const EventArgs& msg);

    /** Keyboard message handling (for Tab focus and Enter activation of links)
    * @return Returns true if the message was handled
    */
    bool OnKeyDown(const EventArgs& msg);

    /** Right mouse button up (used to copy the link address)
    */
    void RButtonUp(const EventArgs& msg);

private:
    /** Formatted text, parsed structure (internal use)
    */
    class RichTextDataEx :
        public RichTextData
    {
    public:
        /** Object drawing rectangles (output parameter)
        */
        std::vector<UiRect> m_textRects;

        /** Hyperlink URL
        */
        UiString m_linkUrl;

        /** Tooltip text for the hyperlink (uses the URL when empty)
        */
        UiString m_linkTitle;

        /** Font used for the hyperlink (created during parsing and shared when painting to avoid creating font objects every frame)
        */
        SharePtr<UiFontEx> m_pLinkFontInfo;

        /** Font information during parsing (only the font index is stored in draw data)
        */
        SharePtr<UiFontEx> m_pFontInfo;

        /** Text color during parsing (only the color index is stored in draw data)
        */
        UiColor m_textColor;

        /** Background color during parsing (only the color index is stored in draw data)
        */
        UiColor m_bgColor;

        /** Inline image during parsing (only the image index is stored in draw data)
        */
        std::shared_ptr<IBitmap> m_pImage;

        /** Display width of the inline image (pixels); 0 means use the bitmap's original width
        */
        int32_t m_nImageWidth = 0;

        /** Display height of the inline image (pixels); 0 means use the bitmap's original height
        */
        int32_t m_nImageHeight = 0;

        /** Whether the mouse button is down
        */
        bool m_bMouseDown = false;

        /** Whether the mouse is hovering
        */
        bool m_bMouseHover = false;

        /** Whether the text color inherits from the control's default color (true means no explicit color was specified)
        */
        bool m_bDefaultTextColor = false;
    };

    /** Text selection: geometry information for one line of text
    */
    struct TextSelectRow
    {
        /** Left boundary of this line of text (relative to the text drawing area)
        */
        float m_fLeft = 0;

        /** Right boundary of this line of text (relative to the text drawing area)
        */
        float m_fRight = 0;

        /** Top boundary of this line (relative to the text drawing area)
        */
        int32_t m_nTop = 0;

        /** Bottom boundary of this line (relative to the text drawing area)
        */
        int32_t m_nBottom = 0;

        /** Index of this line's first character in m_selectText
        */
        size_t m_nFirstChar = 0;

        /** Width of each character in this line (one-to-one with characters in m_selectText)
        */
        std::vector<float> m_charWidths;
    };

private:
    /** Set formatted text without redrawing
    * @param [in] richText Formatted text content
    */
    bool DoSetText(const std::string& richText);

    /** Parse formatted text and generate the parsed data structure
    */
    bool ParseText(std::vector<RichTextDataEx>& outTextData) const;

    /** Get the control's default text color (uses black if no valid color is set)
    */
    UiColor GetDefaultTextColor() const;

    /** Check and parse text as needed
    */
    void CheckParseText();

    /** Parse a text slice into the drawing structure
    * @param [in] textSlice Text slice
    * @param [in] parentTextData Parent object information
    * @param [out] textData Parsed text structure
    */
    bool ParseTextSlice(const RichTextSlice& textSlice, 
                        const RichTextDataEx& parentTextData,
                        std::vector<RichTextDataEx>& textData) const;

    /** Output the formatted text
    */
    std::string ToString(const RichTextSlice& textSlice, const std::string& indent) const;

    /** Get the properties of the text being painted
    */
    uint16_t GetTextStyle() const;

    /** Get text layout data shared by painting and measurement (rebuilt only when text or layout changes)
    */
    const RichTextDataList& GetRichTextLayoutData();

    /** Calculate the target area size after drawing
    */
    void CalcDestRect(IRender* pRender, const UiRect& rc, UiRect& rect);

    /** Get grouping information for all links (consecutive text slices with the same URL are grouped together)
    * @param [out] groupStartIndexes Starting index of each link in m_textData
    * @param [out] groupUrls URL of each link
    */
    void GetLinkGroups(std::vector<size_t>& groupStartIndexes, std::vector<std::string>& groupUrls) const;

    /** Find the link group index at the given coordinates
    * @return Returns the link group index, or -1 if not found
    */
    int32_t HitTestLinkGroup(const UiPoint& ptMouse) const;

    /** Get the link URL for the specified group (does not build all group data; used by Hover/Leave events)
    * @param [in] nLinkGroupIndex Link group index
    * @return Returns the URL for that group, or an empty string if the index is invalid
    */
    std::string GetLinkGroupUrl(int32_t nLinkGroupIndex) const;

    /** Update the hovered link and dispatch Hover/Leave events
    */
    void UpdateHoveredLink(int32_t nLinkGroupIndex);

private:
    /** Get the target area for text drawing (including offsets from vertical alignment)
    */
    UiRect GetTextDrawRect(IRender* pRender);

    /** Build the selected plain text content (concatenating all text slices)
    */
    void BuildSelectText() const;

    /** Clear the text selection layout cache and selection state
    */
    void ResetTextSelect();

    /** Clear the text selection layout cache (keeping the selected character range)
    */
    void InvalidateSelectLayout();

    /** Update line/character geometry information for text selection (built as needed)
    * @param [in] pRender Render interface used to measure text
    * @return Returns true if the layout is valid
    */
    bool UpdateTextSelectLayout(IRender* pRender);

    /** Convert control coordinates to a text character index
    */
    size_t HitTestTextPos(const UiPoint& ptMouse) const;

    /** Get the start and end character indexes of the selection range (sorted)
    */
    void GetSelectionRange(size_t& nBegin, size_t& nEnd) const;

    /** Get the list of selection rectangles (relative to the text drawing area)
    */
    void GetSelectionRects(std::vector<UiRect>& selectionRects) const;

private:
    /** Associated control
    */
    Control* m_pOwner;

    /** Draw cache
    */
    std::shared_ptr<DrawRichTextCache> m_spDrawRichTextCache;

    /** Text drawing padding (corresponding to the padding on each of the four sides)
    */
    UiPadding16 m_rcTextPadding;

    /** Default font
    */
    UiString m_sFontId;

    /** Default text color
    */
    UiString m_sTextColor;

    /** Horizontal text alignment
    */
    HorAlignType m_hAlignType;

    /** Whether justification is used (text_align="justify")
    */
    bool m_bHAlignJustify = false;

    /** Vertical text alignment
    */
    VerAlignType m_vAlignType;

    /** Line spacing multiplier
    */
    float m_fRowSpacingMul;

    /** Line spacing additive amount
    */
    float m_fRowSpacingAdd;

    /** Text content to draw (before parsing)
    */
    std::vector<RichTextSlice> m_textSlice;

    /** Text content to draw (after parsing)
    */
    std::vector<RichTextDataEx> m_textData;

    /** Whether text parsing has completed (avoids re-parsing every frame when there is no text or parsing failed)
    */
    bool m_bTextParsed = false;

    /** Text data for drawing (one-to-one with parse results; rebuilt only when text or layout changes)
    */
    RichTextDataList m_richTextLayoutData;

    /** Fonts/colors/images referenced by parse results (index tables corresponding to indexes in m_textData)
    */
    mutable RichTextAttrTable m_textDataAttrs;

    /** Text color buffer for drawing (reused to avoid per-frame heap allocations)
    */
    std::vector<UiColor> m_richTextTextColorBuffer;

    /** Text layout version: incremented when text content or layout-related properties change
    */
    uint32_t m_nLayoutVersion = 0;

    /** Layout version corresponding to m_richTextLayoutData
    */
    uint32_t m_nRichTextLayoutDataVersion = 0;

    /** Text color version: incremented when the default text color changes (no need to re-parse text)
    */
    uint32_t m_nTextColorVersion = 0;

    /** Text color version corresponding to m_richTextLayoutData
    */
    uint32_t m_nRichTextLayoutColorVersion = 0;

    /** Layout version corresponding to the draw cache
    */
    uint32_t m_nDrawCacheLayoutVersion = 0;

    /** Text drawing area corresponding to the draw cache
    */
    UiRect m_drawCacheTextRect;

    /** Layout version corresponding to the per-slice drawing rectangles (m_textRects) in m_textData
    */
    uint32_t m_nTextRectsLayoutVersion = 0;

    /** Text drawing area corresponding to the per-slice drawing rectangles (m_textRects) in m_textData
    */
    UiRect m_textRectsTextRect;

    /** Cache of text measurement results (avoids repeated measurement)
    */
    UiRect m_cachedTextRect;

    /** Available size used when measuring text
    */
    UiSize m_cachedAvailableSize;

    /** Whether the text measurement cache is valid
    */
    bool m_bCachedTextRectValid = false;

    /** UI scale factor corresponding to the parsed text
    */
    uint32_t m_nTextDataDisplayScaleFactor;

    /** Hyperlink text: normal text color
    */
    UiString m_linkNormalTextColor;

    /** Hyperlink text: hover text color
    */
    UiString m_linkHoveredTextColor;

    /** Hyperlink text: mouse-pressed text color
    */
    UiString m_linkPressedTextColor;

    /** Hyperlink text: visited (clicked) text color
    */
    UiString m_linkVisitedTextColor;

    /** Set of already visited link URLs
    */
    std::set<std::string> m_visitedLinks;

    /** Link group index currently hovered by the mouse (-1 means none)
    */
    int32_t m_nHoveredLinkGroup = -1;

    /** Link group index currently focused by the keyboard (-1 means none)
    */
    int32_t m_nFocusedLinkGroup = -1;

    /** Whether the current ToolTip was set by a link (so moving the mouse away only clears the link's ToolTip)
    */
    bool m_bLinkToolTipActive = false;

    /** Letter spacing (pixels)
    */
    float m_fLetterSpacing = 0.0f;

    /** First-line indent (pixels at 96 DPI)
    */
    int32_t m_nTextIndent = 0;

    /** Paragraph spacing (pixels at 96 DPI), used for block-level tags such as <p>/<h1>-<h6>
    */
    int32_t m_nParagraphSpacing = 0;

    /** Maximum number of lines to display (0 means unlimited)
    */
    int32_t m_nMaxLines = 0;

    /** Whether an ellipsis is shown when exceeding the maximum line count (false clips directly)
    */
    bool m_bTextOverflowEllipsis = true;

    /** Text ID
    */
    UiString m_richTextId;

    /** Language file
    */
    UiString m_langFileName;

    /** Whether underline font style is shown
    */
    bool m_bLinkUnderlineFont;

    /** Text Trim policy
    */
    RichTextTrimPolicy m_trimPolicy = RichTextTrimPolicy::kAll;

    /** Whether word wrap is enabled (defaults to true)
    */
    bool m_bWordWrap;

    /** Whether to replace braces when setting the text property
    */
    bool m_bReplaceBrace;

    /** Whether redrawing is enabled
    */
    bool m_bEnableRedraw;

    /** Alpha used during painting (set externally while painting to avoid triggering window repaints via Control::SetAlpha)
    */
    uint8_t m_nPaintAlpha = 255;

    /** Whether the paint alpha was explicitly set by external code
    */
    bool m_bPaintAlphaSet = false;

    /** Whether mouse text selection is enabled
    */
    bool m_bEnableTextSelect = true;

    /** Selected plain text content (concatenated from all text slices, corresponding to character indexes in m_selectRows)
    */
    mutable std::wstring m_selectText;

    /** Geometry information for text selection (one entry per visible logical line, ordered by text order)
    */
    std::vector<TextSelectRow> m_selectRows;

    /** Whether the text selection geometry information is valid
    */
    bool m_bSelectLayoutValid = false;

    /** Text drawing area used when building text selection geometry information
    */
    UiRect m_selectLayoutRect;

    /** Start character index of the selection range (where the mouse was pressed)
    */
    size_t m_nSelectAnchor = 0;

    /** End character index of the selection range (current mouse position)
    */
    size_t m_nSelectCaret = 0;

    /** Whether text selection is being dragged
    */
    bool m_bSelecting = false;

    /** Background color of the selection area (uses the default color when empty)
    */
    UiString m_selectBgColor;
};

} // namespace ui

#endif // UI_CONTROL_RICHTEXT_IMPL_H_
