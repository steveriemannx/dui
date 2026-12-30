#ifndef UI_CONTROL_LABEL_H_
#define UI_CONTROL_LABEL_H_

#include "dui/Control/LabelImpl.h"
#include "dui/Core/DpiManager.h"
#include "dui/Box/HBox.h"
#include "dui/Box/VBox.h"

namespace ui
{
/** Label control (template) for displaying text
*/
template<typename T = Control>
class LabelTemplate : public T, public LabelOwner
{
    typedef T BaseClass;
public:
    explicit LabelTemplate(Window* pWindow);
    virtual ~LabelTemplate() override;

    /// Overrides base class methods to provide custom behavior; see the base class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void SetPos(UiRect rc) override;
    virtual void SetWindow(Window* pWindow) override;
    virtual void PaintText(IRender* pRender) override;
    virtual bool HasHoveredState() override;
    virtual std::string GetToolTipText() const override;
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;
    virtual void OnThemeChanged(bool bRedraw) override;
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Calculates the text area size (width and height)
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated text size of the control, including padding (Box) but excluding margin
     */
    virtual UiSize EstimateText(UiSize szAvailable) override;

    /** Estimates text size using the specified text content (for subclasses to supply sample text when their text is empty, avoiding auto-size collapse)
     *  @param [in] textValue Text content used for estimation
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated text size of the control, including padding (Box) but excluding margin
     */
    UiSize EstimateTextWith(const std::string& textValue, UiSize szAvailable);

public:
    /** Gets the text content
    */
    virtual std::string GetText() const override;

    /** Sets the text content
    * @param [in] strText Text content
    */
    virtual void SetText(const std::string& strText) override;

    /** Gets the text content ID (supports localization)
    */
    virtual std::string GetTextId() const override;

    /** Sets the text content ID (supports localization)
    * @param [in] strTextId Text content ID
    */
    virtual void SetTextId(const std::string& strTextId) override;

    /** Gets the text content (UTF8 format)
    */
    std::string GetUTF8Text() const;

    /** Sets the text content (UTF8 format)
    * @param [in] strText Text content in UTF8 format
    */
    void SetUTF8Text(const std::string& strText);

    /** Gets the text content ID (UTF8 format)
    */
    std::string GetUTF8TextId() const;

    /** Sets the text content ID (UTF8 format)
    */
    void SetUTF8TextId(const std::string& strTextId);

    /** Sets whether the text content is RichText
     * @param [in] bRichText True enables RichText mode; the text content may be in RichText format
     *             Example: "A simple <b>window</b><br/>with a <u>title bar</u> and <u>regular buttons</u>, <b>bold, <font color='#FF0000'>red text</font></b>"
     *             Note: In RichText mode, the following features are not supported:
     *                  (1) The path_ellipsis property is not supported
     *                  (2) The vertical_text property is not supported (nor vertical-text-related properties)
     */
    void SetRichText(bool bRichText);

    /** Gets whether the text content is RichText
    */
    bool IsRichText() const;

    /** Checks whether text is equal
    */
    bool IsTextEquals(const std::string& text) const;

public:
    /** Restores the default text style
    * @param [in] bRedraw True to redraw, false to skip redraw
    */
    void SetDefaultTextStyle(bool bRedraw);

    /** Sets the text style
     * @param [in] uStyle Style to set
     * @param [in] bRedraw True to redraw, false to skip redraw
     */
    void SetTextStyle(uint32_t uStyle, bool bRedraw);

    /** Gets the text style
     * @return Returns the text style
     */
    uint32_t GetTextStyle() const;

    /** Gets the text color for the specified state
     * @param [in] stateType State flag to query
     * @return Returns the text color for the specified state
     */
    std::string GetStateTextColor(ControlStateType stateType) const;

    /** Sets the text color for the specified state
     * @param [in] stateType State flag to set
     * @param [in] dwTextColor State color string to set; the value must exist in global.xml
     * @return None
     */
    void SetStateTextColor(ControlStateType stateType, const std::string& dwTextColor);

    /** Gets the actual rendered text color for the specified state
     * @param [in] buttonStateType State for which to query the color
     * @param [out] stateType State actually rendered
     * @return Returns the color string, which is defined in global.xml
     */
    std::string GetPaintStateTextColor(ControlStateType buttonStateType, ControlStateType& stateType);

    /** Gets the current font ID
     * @return Returns the font ID, which is identified in global.xml
     */
    std::string GetFontId() const;

    /** Sets the current font ID
     * @param[in] strFontId Font ID to set; it must exist in global.xml
     */
    void SetFontId(const std::string& strFontId);

    /** Gets text padding
     * @return Returns text padding information
     */
    UiPadding GetTextPadding() const;

    /** Sets text padding information
     * @param [in] padding Padding information
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     */
    void SetTextPadding(UiPadding padding, bool bNeedDpiScale);

    /** Checks whether single-line mode is enabled
     * @return Returns true for single-line mode, otherwise false
     */
    bool IsSingleLine() const;

    /** Sets single-line text mode
     * @param [in] bSingleLine True enables single-line mode, otherwise false
     */
    void SetSingleLine(bool bSingleLine);

    /** Sets whether the tooltip shown on hover appears only when an ellipsis is present
    * @param [in] bAutoShow True shows tooltip only when an ellipsis appears; false applies no control
    */
    void SetAutoToolTip(bool bAutoShow);

    /** Gets whether the hover tooltip appears only when an ellipsis is present
    */
    bool IsAutoToolTip() const;

    /** Sets whether to replace newline escapes (replaces the string "\\n" with a newline character "\n", so XML can use these two characters (\n) as a newline to support multi-line text)
    * @param [in] bReplaceNewline True to replace, false to not replace
    */
    void SetReplaceNewline(bool bReplaceNewline);

    /** Gets whether newline escapes are replaced (replaces the string "\\n" with a newline character "\n", so XML can use these two characters (\n) as a newline to support multi-line text)
    * @return True to replace, false to not replace
    */
    bool IsReplaceNewline() const;

    /** Sets line spacing (applies to both horizontal and vertical text)
     *  Once set, the actual line spacing is: font size * mul + add
     * @param [in] mul Line spacing multiplier, proportional to the font size (typically 1.0, i.e. 100% of font size), used to scale line spacing.
     * @param [in] add Additional line spacing, a fixed pixel offset (typically 0), added on top of the proportional adjustment (in pixels)
     * @param [in] bNeedDpiScale Whether to apply DPI scaling
     */
    void SetLineSpacing(float mul, float add, bool bNeedDpiScale);

    /** Gets line spacing (applies to both horizontal and vertical text)
     * @param [out] mul Returns the line spacing multiplier
     * @param [out] add Returns the additional line spacing (pixels, already DPI-scaled)
     */
    void GetLineSpacing(float* mul, float* add) const;

    /** Sets the spacing between two adjacent characters (pixels)
    */
    void SetWordSpacing(float fWordSpacing, bool bNeedDpiScale);

    /** Sets the spacing between two adjacent characters (pixels, already DPI-scaled)
    */
    float GetWordSpacing() const;

public:
    /** Sets text direction: true for vertical text, false for horizontal text
     *    Horizontal text: left to right, top to bottom
     *    Vertical text: top to bottom, right to left
     */
    void SetVerticalText(bool bVerticalText);

    /** Gets the text direction
    @return true for vertical text, false for horizontal text
    */
    bool IsVerticalText() const;

    /** For vertical text drawing, sets character spacing to use the font's default height instead of each character's actual height (all characters render at equal height)
    */
    void SetUseFontHeight(bool bUseFontHeight);

    /** Gets whether vertical text drawing uses the font's default height for character spacing instead of each character's actual height (all characters render at equal height)
    */
    bool IsUseFontHeight() const;

    /** For vertical text drawing, sets whether letters, digits, and similar characters are rotated 90 degrees clockwise
    */
    void SetRotate90ForAscii(bool bRotate90ForAscii);

    /** Gets whether, for vertical text drawing, letters, digits, and similar characters are rotated 90 degrees clockwise
    */
    bool IsRotate90ForAscii() const;

public:
    /** Gets the current parameters for measuring text to draw
    * @return Returns the currently configured parameters, excluding limitWidth/limitHeight values
    */
    MeasureStringParam GetMeasureParam() const;

    /** Gets the current parameters for drawing text
    * @return Returns the currently configured parameters, excluding textRect/dwTextColor/uFade values
    */
    DrawStringParam GetDrawParam() const;

    /** Helper function that obtains the correct text format, preserving supported formats including alignment (see DrawStringFormat for details)
    * @param [in] nTextFormat Text format
    * @return Returns the supported text format flags
    */
    static uint32_t GetValidTextStyle(uint32_t nTextFormat);

protected:
    /** Implementation function for drawing text
    * @param [in] rc Actual drawing rectangle, excluding padding (the caller must subtract padding)
    * @param [in] pRender Render interface
    */
    void DoPaintText(const UiRect& rc, IRender* pRender);

private:
    //Internal implementation of the feature (embedded member: stored in the same block as the control to avoid extra heap allocation and improve access performance)
    LabelImpl m_impl;
};

template<typename T>
LabelTemplate<T>::LabelTemplate(Window* pWindow) :
    T(pWindow),
    m_impl(this)
{
}

template<typename T>
LabelTemplate<T>::~LabelTemplate()
{
}

template<typename T>
inline std::string LabelTemplate<T>::GetType() const { return DUI_CTR_LABEL; }

template<>
inline std::string LabelTemplate<Box>::GetType() const { return DUI_CTR_LABELBOX; }

template<>
inline std::string LabelTemplate<HBox>::GetType() const { return DUI_CTR_LABELHBOX; }

template<>
inline std::string LabelTemplate<VBox>::GetType() const { return DUI_CTR_LABELVBOX; }

template<typename T>
void LabelTemplate<T>::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = this->GetExpandVarStrings(strValue2);
    if (!m_impl.OnSetAttribute(strName, strValue)) {
        BaseClass::SetAttribute(strName, strValue);
    }
}

template<typename T>
void LabelTemplate<T>::SetWindow(Window* pWindow)
{
    Window* pOldWindow = this->GetWindow();
    BaseClass::SetWindow(pWindow);
    if (pOldWindow != pWindow) {
        m_impl.OnWindowChanged();
    }
}

template<typename T>
void LabelTemplate<T>::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!this->Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    m_impl.OnDpiScaleChanged(nOldDpiScale, nNewDpiScale);
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

template<typename T>
void LabelTemplate<T>::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    //Update the text cache and ToolTip data first, then re-layout:
    //Re-layout re-measures the text; if the cache is not invalidated, auto width/height would be computed from the previous language's text
    m_impl.OnLanguageChanged();
    this->RelayoutOrRedraw();
}

template<typename T>
void LabelTemplate<T>::OnThemeChanged(bool bRedraw)
{
    BaseClass::OnThemeChanged(bRedraw);
    //In RichText mode, text colors are generated during parsing, so the parse cache must be invalidated after a theme change
    m_impl.OnThemeChanged();
}

template<typename T>
uint32_t LabelTemplate<T>::GetValidTextStyle(uint32_t nTextFormat)
{
    return LabelImpl::GetValidTextStyle(nTextFormat);
}

template<typename T>
void LabelTemplate<T>::SetAutoToolTip(bool bAutoShow)
{
    m_impl.SetAutoShowToolTipEnabled(bAutoShow);
}

template<typename T>
bool LabelTemplate<T>::IsAutoToolTip() const
{
    return m_impl.IsAutoShowToolTipEnabled();
}

template<typename T>
void LabelTemplate<T>::SetReplaceNewline(bool bReplaceNewline)
{
    m_impl.SetReplaceNewline(bReplaceNewline);
}

template<typename T>
bool LabelTemplate<T>::IsReplaceNewline() const
{
    return m_impl.IsReplaceNewline();
}

template<typename T>
void LabelTemplate<T>::SetVerticalText(bool bVerticalText)
{
    m_impl.SetVerticalText(bVerticalText);
}

template<typename T>
bool LabelTemplate<T>::IsVerticalText() const
{
    return m_impl.IsVerticalText();
}

template<typename T>
void LabelTemplate<T>::SetLineSpacing(float mul, float add, bool bNeedDpiScale)
{
    m_impl.SetLineSpacing(mul, add, bNeedDpiScale);
}

template<typename T>
void LabelTemplate<T>::GetLineSpacing(float* mul, float* add) const
{
    m_impl.GetLineSpacing(mul, add);
}

template<typename T>
void LabelTemplate<T>::SetWordSpacing(float fWordSpacing, bool bNeedDpiScale)
{
    m_impl.SetWordSpacing(fWordSpacing, bNeedDpiScale);
}

template<typename T>
float LabelTemplate<T>::GetWordSpacing() const
{
    return m_impl.GetWordSpacing();
}

template<typename T>
void LabelTemplate<T>::SetUseFontHeight(bool bUseFontHeight)
{
    m_impl.SetUseFontHeight(bUseFontHeight);
}

template<typename T>
bool LabelTemplate<T>::IsUseFontHeight() const
{
    return m_impl.IsUseFontHeight();
}

template<typename T>
void LabelTemplate<T>::SetRotate90ForAscii(bool bRotate90ForAscii)
{
    m_impl.SetRotate90ForAscii(bRotate90ForAscii);
}

template<typename T>
bool LabelTemplate<T>::IsRotate90ForAscii() const
{
    return m_impl.IsRotate90ForAscii();
}

template<typename T>
MeasureStringParam LabelTemplate<T>::GetMeasureParam() const
{
    return m_impl.GetMeasureParam();
}

template<typename T>
DrawStringParam LabelTemplate<T>::GetDrawParam() const
{
    return m_impl.GetDrawParam();
}

template<typename T /*= Control*/>
void ui::LabelTemplate<T>::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    m_impl.CheckShowToolTip();
}

template<typename T>
std::string LabelTemplate<T>::GetToolTipText() const
{
    std::string toolTip = BaseClass::GetToolTipText();
    if (toolTip.empty()) {
        toolTip = m_impl.GetAutoToolTipText();
    }
    return toolTip;
}

template<typename T>
std::string LabelTemplate<T>::GetText() const
{
    return m_impl.GetText();
}

template<typename T>
void LabelTemplate<T>::SetText(const std::string& strText)
{
    m_impl.SetText(strText);
}

template<typename T>
std::string LabelTemplate<T>::GetTextId() const
{
    return m_impl.GetTextId();
}

template<typename T>
void LabelTemplate<T>::SetTextId(const std::string& strTextId)
{
    m_impl.SetTextId(strTextId);
}

template<typename T>
std::string LabelTemplate<T>::GetUTF8Text() const
{
    return m_impl.GetUTF8Text();
}

template<typename T>
void LabelTemplate<T>::SetUTF8Text(const std::string& strText)
{
    m_impl.SetUTF8Text(strText);
}

template<typename T>
void LabelTemplate<T>::SetUTF8TextId(const std::string& strTextId)
{
    m_impl.SetUTF8TextId(strTextId);
}

template<typename T>
std::string LabelTemplate<T>::GetUTF8TextId() const
{
    return m_impl.GetUTF8TextId();
}

template<typename T>
void LabelTemplate<T>::SetRichText(bool bRichText)
{
    m_impl.SetRichText(bRichText);
}

template<typename T>
bool LabelTemplate<T>::IsRichText() const
{
    return m_impl.IsRichText();
}

template<typename T>
bool LabelTemplate<T>::IsTextEquals(const std::string& text) const
{
    return m_impl.IsTextEquals(text);
}

template<typename T>
bool LabelTemplate<T>::HasHoveredState()
{
    if (BaseClass::HasHoveredState()) {
        return true;
    }
    return m_impl.HasHoveredStateColor();
}

template<typename T>
UiSize LabelTemplate<T>::EstimateText(UiSize szAvailable)
{
    return m_impl.OnEstimateText(szAvailable);
}

template<typename T>
UiSize LabelTemplate<T>::EstimateTextWith(const std::string& textValue, UiSize szAvailable)
{
    return m_impl.OnEstimateTextWith(textValue, szAvailable);
}

template<typename T>
void LabelTemplate<T>::PaintText(IRender* pRender)
{
    m_impl.OnPaintText(pRender);
}

template<typename T>
void LabelTemplate<T>::SetTextStyle(uint32_t uStyle, bool bRedraw)
{
    m_impl.SetTextStyle(uStyle, bRedraw);
}

template<typename T>
void LabelTemplate<T>::SetDefaultTextStyle(bool bRedraw)
{
    m_impl.SetDefaultTextStyle(bRedraw);
}

template<typename T>
uint32_t LabelTemplate<T>::GetTextStyle() const
{
    return m_impl.GetTextStyle();
}

template<typename T>
std::string LabelTemplate<T>::GetStateTextColor(ControlStateType stateType) const
{
    return m_impl.GetStateTextColor(stateType);
}

template<typename T>
void LabelTemplate<T>::SetStateTextColor(ControlStateType stateType, const std::string& dwTextColor)
{
    m_impl.SetStateTextColor(stateType, dwTextColor);
}

template<typename T /*= Control*/>
std::string ui::LabelTemplate<T>::GetPaintStateTextColor(ControlStateType buttonStateType, ControlStateType& stateType)
{
    return m_impl.GetPaintStateTextColor(buttonStateType, stateType);
}

template<typename T>
std::string LabelTemplate<T>::GetFontId() const
{
    return m_impl.GetFontId();
}

template<typename T>
void LabelTemplate<T>::SetFontId(const std::string& strFontId)
{
    m_impl.SetFontId(strFontId);
}

template<typename T>
UiPadding LabelTemplate<T>::GetTextPadding() const
{
    return m_impl.GetTextPadding();
}

template<typename T>
void LabelTemplate<T>::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
{
    m_impl.SetTextPadding(padding, bNeedDpiScale);   
}

template<typename T>
bool LabelTemplate<T>::IsSingleLine() const
{
    return m_impl.IsSingleLine();
}

template<typename T>
void LabelTemplate<T>::SetSingleLine(bool bSingleLine)
{
    m_impl.SetSingleLine(bSingleLine);
}

template<typename T>
void LabelTemplate<T>::DoPaintText(const UiRect& rc, IRender* pRender)
{
    m_impl.DoPaintText(rc, pRender);
}

typedef LabelTemplate<Control> Label;
typedef LabelTemplate<Box> LabelBox;
typedef LabelTemplate<HBox> LabelHBox;
typedef LabelTemplate<VBox> LabelVBox;

}

#endif // UI_CONTROL_LABEL_H_
