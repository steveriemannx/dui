#ifndef UI_CONTROL_RICHTEXT_H_
#define UI_CONTROL_RICHTEXT_H_

#include "dui/Control/RichTextImpl.h"
#include "dui/Box/HBox.h"
#include "dui/Box/VBox.h"

#include <utility>

namespace ui 
{
/** Formatted text (HTML-like format)
*/
template<typename T = Control>
class RichTextT: public T
{
    typedef T BaseClass;
public:
    explicit RichTextT(Window* pWindow);
    RichTextT(const RichTextT& r) = delete;
    RichTextT& operator=(const RichTextT& r) = delete;
    virtual ~RichTextT() override;

    /// Overrides the base class method to provide custom behavior; see the base class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void PaintText(IRender* pRender) override;

    /** Set the window that owns the container
     * @param [in] pWindow Window pointer
     */
    virtual void SetWindow(Window* pWindow) override;

    /** Called when DPI changes; updates control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Called when the language changes; refreshes content related to UI text display
    * @param [in] bRedraw true means redrawing is implemented internally; otherwise the control does not redraw internally and the caller must redraw
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** Called when the theme changes; refreshes content related to UI colors
    * @param [in] bRedraw true means redrawing is implemented internally; otherwise the control does not redraw internally and the caller must redraw
    */
    virtual void OnThemeChanged(bool bRedraw) override;

    /** Calculate the text area size (width and height)
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated control text size, including padding (Box) and excluding margin
     */
    virtual UiSize EstimateText(UiSize szAvailable) override;

public:
    /** Get the text padding
     */
    UiPadding GetTextPadding() const;

    /** Set text padding information; DPI adaptation is performed internally
     * @param [in] padding The four sides of the rectangle represent the four padding values
     * @param [in] bNeedDpiScale Apply DPI scaling; defaults to true
     */
    void SetTextPadding(const UiPadding& padding, bool bNeedDpiScale = true);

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
    *                    (set to false for batch appends, then call Redraw once when done)
    */
    void AppendTextSlice(RichTextSlice&& textSlice, bool bRedraw = true);

    /** Append a text slice
    * @param [in] textSlice Text slice
    * @param [in] bRedraw true triggers an immediate redraw; false does not
    *                    (set to false for batch appends, then call Redraw once when done)
    */
    void AppendTextSlice(const RichTextSlice& textSlice, bool bRedraw = true);

    /** Append formatted text (appends after existing content without clearing it)
    * @param [in] richText Formatted text content (plain text or HTML-like tags)
    * @param [in] bRedraw true triggers a redraw after appending; false does not
    * @return true on success; false if parsing failed (on failure it is appended as plain text)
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

    /** Get the number of hyperlinks
    */
    size_t GetLinkCount() const;

    /** Get the URL of the specified link
    */
    std::string GetLinkUrl(size_t nLinkIndex) const;

    /** Get the drawing rectangle of the specified link
    * @param [in] nLinkIndex Link index, range: [0, GetLinkCount())
    * @param [out] rcLink Receives the link's drawing rectangle
    * @return true on success; false if the index is invalid
    */
    bool GetLinkRect(size_t nLinkIndex, UiRect& rcLink) const;

    /** Get the tooltip text of the specified link (title attribute; returns the URL if title is not set)
    * @param [in] nLinkIndex Link index, range: [0, GetLinkCount())
    * @return Returns the link's tooltip text, or an empty string if the index is invalid
    */
    std::string GetLinkTitle(size_t nLinkIndex) const;

    /** Get the link index currently hovered by the mouse (-1 means none)
    */
    int32_t GetHoveredLinkIndex() const;

    /** Get the link index currently focused by the keyboard (-1 means none)
    */
    int32_t GetFocusedLinkIndex() const;

    /** Set whether mouse text selection is enabled (defaults to true)
    */
    void SetEnableTextSelect(bool bEnable);

    /** Get whether mouse text selection is enabled
    */
    bool IsEnableTextSelect() const;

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

    /** Re-layout and redraw (used with AppendTextSlice's bRedraw=false; call once after batch appends complete)
    */
    void Redraw();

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

    /** Set the alpha used during painting (does not trigger a redraw; intended for external code to set while painting)
    * @param [in] nAlpha Alpha value, range: [0, 255]
    */
    void SetPaintAlpha(uint8_t nAlpha);

    /** Get the alpha used during painting
    */
    uint8_t GetPaintAlpha() const;

public:
    /** Output the formatted text
    */
    std::string ToString() const;

    /** Listen for hyperlink click events
     * @param [in] callback Callback invoked after a hyperlink is clicked
     * @param [in] callbackID ID of the callback (used to remove the callback)
     */
    void AttachLinkClick(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventLinkClick, callback, callbackID); }

    /** Listen for mouse-enter hyperlink events (WPARAM is the link URL)
    */
    void AttachLinkHover(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventLinkHover, callback, callbackID); }

    /** Listen for mouse-leave hyperlink events (WPARAM is the link URL)
    */
    void AttachLinkLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventLinkLeave, callback, callbackID); }

    /** Get the implementation interface
    */
    RichTextImpl* GetRichTextImpl() const { return m_impl.get(); }

private:
    // Mouse messages (true: message handled; false: not handled, forward to parent control)
    virtual bool ButtonDown(const EventArgs& msg) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual bool MouseMove(const EventArgs& msg) override;
    virtual bool MouseHover(const EventArgs& msg) override;
    virtual bool MouseLeave(const EventArgs& msg) override;
    virtual bool OnSetCursor(const EventArgs& msg) override;
    virtual bool OnKeyDown(const EventArgs& msg) override;
    virtual bool RButtonUp(const EventArgs& msg) override;

private:

    // Internal implementation
    std::unique_ptr<RichTextImpl> m_impl;
};

template<typename T>
RichTextT<T>::RichTextT(Window* pWindow) :
    T(pWindow)
{
    m_impl = std::make_unique<RichTextImpl>(this);
}

template<typename T>
RichTextT<T>::~RichTextT()
{
    m_impl.reset();
}

template<typename T>
inline std::string RichTextT<T>::GetType() const { return DUI_CTR_RICHTEXT; }

template<>
inline std::string RichTextT<Box>::GetType() const { return DUI_CTR_RICHTEXT_BOX; }

template<>
inline std::string RichTextT<HBox>::GetType() const { return DUI_CTR_RICHTEXT_HBOX; }

template<>
inline std::string RichTextT<VBox>::GetType() const { return DUI_CTR_RICHTEXT_VBOX; }

template<typename T>
void RichTextT<T>::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = this->GetExpandVarStrings(strValue2);
    if (!m_impl->SetAttribute(strName, strValue)) {
        BaseClass::SetAttribute(strName, strValue);
    }
}

template<typename T>
void RichTextT<T>::SetWindow(Window* pWindow)
{
    BaseClass::SetWindow(pWindow);
    m_impl->OnWindowChanged();
}

template<typename T>
void RichTextT<T>::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    m_impl->ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

template<typename T>
void RichTextT<T>::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    m_impl->Redraw();
}

template<typename T>
void RichTextT<T>::OnThemeChanged(bool bRedraw)
{
    BaseClass::OnThemeChanged(bRedraw);
    m_impl->Redraw();
}

template<typename T>
UiSize RichTextT<T>::EstimateText(UiSize szAvailable)
{
    return m_impl->EstimateText(szAvailable);
}

template<typename T>
void RichTextT<T>::PaintText(IRender* pRender)
{
    m_impl->PaintText(pRender);
}

template<typename T>
UiPadding RichTextT<T>::GetTextPadding() const
{
    return m_impl->GetTextPadding();
}

template<typename T>
void RichTextT<T>::SetTextPadding(const UiPadding& padding, bool bNeedDpiScale)
{
    m_impl->SetTextPadding(padding, bNeedDpiScale);
}

template<typename T>
const std::string& RichTextT<T>::TrimText(std::string& text)
{
    return m_impl->TrimText(text);
}

template<typename T>
std::string RichTextT<T>::TrimText(const std::string::value_type* text)
{
    return m_impl->TrimText(text);
}

template<typename T>
void RichTextT<T>::SetEnableRedraw(bool bEnable)
{
    m_impl->SetEnableRedraw(bEnable);
}

template<typename T>
bool RichTextT<T>::IsEnableRedraw() const
{
    return m_impl->IsEnableRedraw();
}

template<typename T>
void RichTextT<T>::SetPaintAlpha(uint8_t nAlpha)
{
    m_impl->SetPaintAlpha(nAlpha);
}

template<typename T>
uint8_t RichTextT<T>::GetPaintAlpha() const
{
    return m_impl->GetPaintAlpha();
}

template<typename T>
bool RichTextT<T>::SetText(const std::string& richText, bool bRedraw)
{
    return m_impl->SetText(richText, bRedraw);
}

template<typename T>
bool RichTextT<T>::SetTextId(const std::string& richTextId, bool bRedraw)
{
    return m_impl->SetTextId(richTextId, bRedraw);
}

template<typename T>
void RichTextT<T>::Clear()
{
    m_impl->Clear();
}

template<typename T>
std::string RichTextT<T>::GetFontId() const
{
    return m_impl->GetFontId();
}

template<typename T>
void RichTextT<T>::SetFontId(const std::string& strFontId)
{
    m_impl->SetFontId(strFontId);
}

template<typename T>
std::string RichTextT<T>::GetTextColor() const
{
    return m_impl->GetTextColor();
}

template<typename T>
void RichTextT<T>::SetTextColor(const std::string& sTextColor)
{
    m_impl->SetTextColor(sTextColor);
}

template<typename T>
float RichTextT<T>::GetRowSpacingMul() const
{
    return m_impl->GetRowSpacingMul();
}

template<typename T>
void RichTextT<T>::SetRowSpacingMul(float fRowSpacingMul)
{
    m_impl->SetRowSpacingMul(fRowSpacingMul);
}

template<typename T>
float RichTextT<T>::GetRowSpacingAdd() const
{
    return m_impl->GetRowSpacingAdd();
}

template<typename T>
void RichTextT<T>::SetRowSpacingAdd(float fRowSpacingAdd)
{
    m_impl->SetRowSpacingAdd(fRowSpacingAdd);
}

template<typename T>
bool RichTextT<T>::IsWordWrap() const
{
    return m_impl->IsWordWrap();
}

template<typename T>
void RichTextT<T>::SetWordWrap(bool bWordWrap)
{
    m_impl->SetWordWrap(bWordWrap);
}

template<typename T>
void RichTextT<T>::SetTextHAlignType(HorAlignType alignType)
{
    m_impl->SetTextHAlignType(alignType);
}

template<typename T>
HorAlignType RichTextT<T>::GetHAlignType() const
{
    return m_impl->GetHAlignType();
}

template<typename T>
void RichTextT<T>::SetTextVAlignType(VerAlignType alignType)
{
    m_impl->SetTextVAlignType(alignType);
}

template<typename T>
void RichTextT<T>::SetTextHAlignJustify(bool bJustify)
{
    m_impl->SetTextHAlignJustify(bJustify);
}

template<typename T>
void RichTextT<T>::SetLetterSpacing(float fLetterSpacing)
{
    m_impl->SetLetterSpacing(fLetterSpacing);
}

template<typename T>
void RichTextT<T>::SetTextOverflowEllipsis(bool bEllipsis)
{
    m_impl->SetTextOverflowEllipsis(bEllipsis);
}

template<typename T>
VerAlignType RichTextT<T>::GetVAlignType() const
{
    return m_impl->GetVAlignType();
}

template<typename T>
void RichTextT<T>::AppendTextSlice(RichTextSlice&& textSlice, bool bRedraw)
{
    // Whether to redraw is handled internally by RichTextImpl according to the parameter
    m_impl->AppendTextSlice(std::move(textSlice), bRedraw);
}

template<typename T>
void RichTextT<T>::AppendTextSlice(const RichTextSlice& textSlice, bool bRedraw)
{
    // Whether to redraw is handled internally by RichTextImpl according to the parameter
    m_impl->AppendTextSlice(textSlice, bRedraw);
}

template<typename T>
void RichTextT<T>::Redraw()
{
    m_impl->Redraw();
}

template<typename T>
bool RichTextT<T>::AppendText(const std::string& richText, bool bRedraw)
{
    return m_impl->AppendText(richText, bRedraw);
}

template<typename T>
void RichTextT<T>::SetLinkColor(const std::string& normalColor, const std::string& hoveredColor,
                                const std::string& pressedColor, const std::string& visitedColor)
{
    m_impl->SetLinkColor(normalColor, hoveredColor, pressedColor, visitedColor);
}

template<typename T>
size_t RichTextT<T>::GetLinkCount() const
{
    return m_impl->GetLinkCount();
}

template<typename T>
std::string RichTextT<T>::GetLinkUrl(size_t nLinkIndex) const
{
    return m_impl->GetLinkUrl(nLinkIndex);
}

template<typename T>
bool RichTextT<T>::GetLinkRect(size_t nLinkIndex, UiRect& rcLink) const
{
    return m_impl->GetLinkRect(nLinkIndex, rcLink);
}

template<typename T>
std::string RichTextT<T>::GetLinkTitle(size_t nLinkIndex) const
{
    return m_impl->GetLinkTitle(nLinkIndex);
}

template<typename T>
int32_t RichTextT<T>::GetHoveredLinkIndex() const
{
    return m_impl->GetHoveredLinkIndex();
}

template<typename T>
int32_t RichTextT<T>::GetFocusedLinkIndex() const
{
    return m_impl->GetFocusedLinkIndex();
}

template<typename T>
void RichTextT<T>::SetEnableTextSelect(bool bEnable)
{
    m_impl->SetEnableTextSelect(bEnable);
}

template<typename T>
bool RichTextT<T>::IsEnableTextSelect() const
{
    return m_impl->IsEnableTextSelect();
}

template<typename T>
bool RichTextT<T>::HasSelection() const
{
    return m_impl->HasSelection();
}

template<typename T>
std::string RichTextT<T>::GetSelectedText() const
{
    return m_impl->GetSelectedText();
}

template<typename T>
bool RichTextT<T>::CopySelectedText()
{
    return m_impl->CopySelectedText();
}

template<typename T>
void RichTextT<T>::SelectAll()
{
    m_impl->SelectAll();
}

template<typename T>
void RichTextT<T>::ClearSelection()
{
    m_impl->ClearSelection();
}

template<typename T>
std::string RichTextT<T>::ToString() const
{
    return m_impl->ToString();
}

template<typename T>
bool RichTextT<T>::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    m_impl->ButtonDown(msg);
    return bRet;
}

template<typename T>
bool RichTextT<T>::ButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonUp(msg);
    m_impl->ButtonUp(msg);
    return bRet;
}

template<typename T>
bool RichTextT<T>::MouseMove(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseMove(msg);
    m_impl->MouseMove(msg);
    return bRet;
}

template<typename T>
bool RichTextT<T>::MouseHover(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseHover(msg);
    m_impl->MouseHover(msg);
    return bRet;
}

template<typename T>
bool RichTextT<T>::MouseLeave(const EventArgs& msg)
{
    m_impl->MouseLeave(msg);
    return BaseClass::MouseLeave(msg);
}

template<typename T>
bool RichTextT<T>::OnSetCursor(const EventArgs& msg)
{
    if (!m_impl->OnSetCursor(msg)) {
        return BaseClass::OnSetCursor(msg);
    }
    return true;
}

template<typename T>
bool RichTextT<T>::OnKeyDown(const EventArgs& msg)
{
    if (m_impl->OnKeyDown(msg)) {
        return true;
    }
    return BaseClass::OnKeyDown(msg);
}

template<typename T>
bool RichTextT<T>::RButtonUp(const EventArgs& msg)
{
    m_impl->RButtonUp(msg);
    return BaseClass::RButtonUp(msg);
}

typedef RichTextT<Control> RichText;
typedef RichTextT<Box>     RichTextBox;
typedef RichTextT<HBox>    RichTextHBox;
typedef RichTextT<VBox>    RichTextVBox;

} // namespace ui

#endif // UI_CONTROL_RICHTEXT_H_
