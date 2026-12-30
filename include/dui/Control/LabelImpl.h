#ifndef UI_CONTROL_LABEL_IMPL_H_
#define UI_CONTROL_LABEL_IMPL_H_

#include "dui/Core/Control.h"
#include "dui/Render/IRender.h"

namespace ui
{
class TextDrawer;

/** Interface for getting text, with virtual function support
*/
class DUI_API LabelOwner
{
public:
    virtual ~LabelOwner() = default;

    /** Gets the text content
    */
    virtual std::string GetText() const = 0;

    /** Sets the text content
    * @param [in] strText Text content
    */
    virtual void SetText(const std::string& strText) = 0;

    /** Gets the text content ID (supports multiple languages)
    */
    virtual std::string GetTextId() const = 0;

    /** Sets the text content ID (supports multiple languages)
    * @param [in] strTextId ID of the text content
    */
    virtual void SetTextId(const std::string& strTextId) = 0;
};

/** Internal implementation of the label control, used to display text
*/
class DUI_API LabelImpl
{
public:
    explicit LabelImpl(Control* pOwner);
    ~LabelImpl();

    /// Override the base class method to provide customized functionality; refer to the base class declaration
    bool HasHoveredStateColor();
    bool OnSetAttribute(const std::string& strName, const std::string& strValue);
    void OnPaintText(IRender* pRender);

    /** The bound window has changed
    */
    void OnWindowChanged();

    /** The language has changed
    */
    void OnLanguageChanged();

    /** The theme has changed
    */
    void OnThemeChanged();

    /** DPI has changed; update the control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching Dpi().GetScale()
    */
    void OnDpiScaleChanged(uint32_t nOldDpiScale, uint32_t nNewDpiScale);
    
    /** Calculates the text area size (width and height)
     *  @param [in] szAvailable Available size, excluding padding and margins
     *  @return Estimated control text size, including padding (Box) but excluding margins
     */
    UiSize OnEstimateText(UiSize szAvailable);

    /** Calculates the text area size (width and height) using the specified text content (not the control's current text)
     *  Used by subclasses to pass sample text of the same width as the displayed content for estimation when the text is empty, avoiding auto-size collapse.
     *  @param [in] textValue Text content used for estimation
     *  @param [in] szAvailable Available size, excluding padding and margins
     *  @return Estimated control text size, including padding (Box) but excluding margins
     */
    UiSize OnEstimateTextWith(const std::string& textValue, UiSize szAvailable);

public:
    /** Gets the text content
    */
    std::string GetText() const;

    /** Sets the text content
    * @param [in] strText Text content
    */
    void SetText(const std::string& strText);

    /** Gets the text content ID (supports multiple languages)
    */
    std::string GetTextId() const;

    /** Sets the text content ID (supports multiple languages)
    * @param [in] strTextId ID of the text content
    */
    void SetTextId(const std::string& strTextId);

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
    */
    void SetRichText(bool bRichText);

    /** Gets whether the text content is RichText
    */
    bool IsRichText() const;

    /** Checks whether the text is equal
    */
    bool IsTextEquals(const std::string& text) const;

public:
    /** Restores the default text style
    * @param [in] bRedraw true to redraw, false not to redraw
    */
    void SetDefaultTextStyle(bool bRedraw);

    /** Sets the text style
     * @param [in] uStyle Style to set
     * @param [in] bRedraw true to redraw, false not to redraw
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
     * @param [in] dwTextColor Color string for the state; this value must exist in global.xml
     * @return None
     */
    void SetStateTextColor(ControlStateType stateType, const std::string& dwTextColor);

    /** Gets the actual rendered text color for the specified state
     * @param [in] buttonStateType Which state's color to get
     * @param [out] stateType The actually rendered state
     * @return Returns the color string, which is defined in global.xml
     */
    std::string GetPaintStateTextColor(ControlStateType buttonStateType, ControlStateType& stateType);

    /** Gets the current font ID
     * @return Returns the font ID, which is identified in global.xml
     */
    std::string GetFontId() const;

    /** Sets the current font ID
     * @param[in] strFontId Font ID to set; this font ID must exist in global.xml
     */
    void SetFontId(const std::string& strFontId);

    /** Gets the text padding
     * @return Returns the text padding information
     */
    UiPadding GetTextPadding() const;

    /** Sets the text padding information
     * @param [in] padding Padding information
     * @param [in] bNeedDpiScale Whether to support DPI scaling
     */
    void SetTextPadding(UiPadding padding, bool bNeedDpiScale);

    /** Checks whether single-line mode is enabled
     * @return Returns true for single-line mode, otherwise false
     */
    bool IsSingleLine() const;

    /** Enables single-line text mode
     * @param [in] bSingleLine true for single-line text mode, otherwise false
     */
    void SetSingleLine(bool bSingleLine);

    /** Sets whether the tooltip shown on mouse hover is displayed only when an ellipsis appears
    * @param [in] bAutoShow true to show only when an ellipsis appears; false to apply no control
    */
    void SetAutoShowToolTipEnabled(bool bAutoShow);

    /** Gets whether the tooltip shown on mouse hover is displayed only when an ellipsis appears
    */
    bool IsAutoShowToolTipEnabled() const;

    /** Gets the automatically shown tooltip text
    */
    std::string GetAutoToolTipText() const;

    /** Sets whether to replace newline escapes (converts the string "\\n" to the newline character "\n", allowing the two characters (\n) to be used in XML as a newline and thus supporting multi-line text)
    * @param [in] bReplaceNewline true to replace, false not to replace
    */
    void SetReplaceNewline(bool bReplaceNewline);

    /** Gets whether to replace newline escapes (converts the string "\\n" to the newline character "\n", allowing the two characters (\n) to be used in XML as a newline and thus supporting multi-line text)
    * @return true to replace, false not to replace
    */
    bool IsReplaceNewline() const;

    /** Sets the line spacing (effective for both horizontal and vertical text)
     *  Once set, the actual line spacing is: font size * mul + add
     * @param [in] mul Line spacing multiplier, a multiple of the font size (typically 1.0 by default, i.e. 100% of the font size), used to adjust line spacing proportionally.
     * @param [in] add Additional line spacing, a fixed additional pixel value (typically 0 by default), used to add a fixed offset (pixels) on top of the proportional adjustment.
     * @param [in] bNeedDpiScale Whether to support DPI scaling
     */
    void SetLineSpacing(float mul, float add, bool bNeedDpiScale);

    /** Gets the line spacing (effective for both horizontal and vertical text)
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
    /** Sets the text direction: true for vertical text, false for horizontal text
     *    Horizontal text: left to right, top to bottom
     *    Vertical text: top to bottom, right to left
     */
    void SetVerticalText(bool bVerticalText);

    /** Gets the text direction
    @return true for vertical text, false for horizontal text
    */
    bool IsVerticalText() const;

    /** When drawing text vertically, sets character spacing to use the font's default height instead of the actual height of each character (all characters have equal height when displayed)
    */
    void SetUseFontHeight(bool bUseFontHeight);

    /** Gets whether, when drawing text vertically, character spacing uses the font's default height instead of the actual height of each character (all characters have equal height when displayed)
    */
    bool IsUseFontHeight() const;

    /** Sets whether letters, digits and similar characters are rotated 90 degrees clockwise when drawing text vertically
    */
    void SetRotate90ForAscii(bool bRotate90ForAscii);

    /** Gets whether letters, digits and similar characters are rotated 90 degrees clockwise when drawing text vertically
    */
    bool IsRotate90ForAscii() const;

public:
    /** Gets the parameters currently used to measure/draw text
    * @return Returns the currently set parameters, excluding the values of limitWidth/limitHeight fields
    */
    MeasureStringParam GetMeasureParam() const;

    /** Gets the parameters currently used to draw text
    * @return Returns the currently set parameters, excluding the values of textRect/dwTextColor/uFade fields
    */
    DrawStringParam GetDrawParam() const;

    /** Helper function that gets the valid text style, retaining supported styles including alignment (see DrawStringFormat for details)
    * @param [in] nTextFormat Text style
    * @return Returns the supported text style flag bits
    */
    static uint32_t GetValidTextStyle(uint32_t nTextFormat);

    /** Checks whether the tooltip needs to be shown automatically
    */
    void CheckShowToolTip();

    /** Implementation function for drawing text
    * @param [in] rc Actual drawing area, excluding padding (the caller must subtract padding)
    * @param [in] pRender Render interface
    */
    void DoPaintText(const UiRect& rc, IRender* pRender);

private:
    /** Gets the text from the owner (supports virtual functions)
    */
    std::string GetOwnerText() const;

    /** Invalidates the parsed text cache (when text content, text ID, language or newline replacement changes)
    */
    void InvalidateTextCache();

    /** Invalidates the tooltip measurement result cache (when attributes affecting text measurement change)
    */
    void InvalidateMeasureCache();

    /** Gets the current font (cached to avoid looking up the font on every measure/draw)
    */
    IFont* GetFont() const;

    /** Gets the text drawing implementation (created only in RichText mode; normal text uses the render interface directly, avoiding allocating this object for every control)
    */
    TextDrawer* GetTextDrawer();

    /** Invalidates the RichText parsing cache (no-op when TextDrawer has not been created)
    */
    void InvalidateRichTextCache();

    /** Cache of tooltip measurement results (see the member variable section below)
    */
    struct ToolTipCache;

    /** Implementation and cache of optional features (see the member variable section below)
    */
    struct Extras;

    /** Reference to the tooltip cache (created on first use)
    */
    ToolTipCache& EnsureToolTipCache();

    /** Measures text size (RichText mode uses TextDrawer; normal text uses the render interface directly)
    */
    UiRect MeasureText(IRender* pRender, const std::string& strText, const MeasureStringParam& measureParam);

    /** Draws text (RichText mode uses TextDrawer; normal text uses the render interface directly)
    *  Note: must not be named DrawText because a Windows system header defines the macro: #define DrawText DrawTextW
    */
    void DrawLabelText(IRender* pRender, const std::string& strText, const DrawStringParam& drawParam);

private:
    //Memory layout: members are ordered by decreasing alignment width (8-byte pointers -> 4-byte integers/floats -> 2-byte/1-byte members);
    //1-byte bool flags are packed into a single 4-byte member as bitfields so that the struct has no internal alignment padding
    //(currently sizeof is 104 bytes, with 8-byte alignment on x64)

    /** Associated control
    */
    Control* m_pOwner;

    /** LabelOwner interface corresponding to the associated control (cached at construction to avoid RTTI on hot paths such as painting)
    */
    LabelOwner* m_pLabelOwner;

    //Text content
    UiString m_sText;

    //Text ID, used for multi-language support
    UiString m_sTextId;

    //Font ID
    UiString m_sFontId;

    //Parsed cache of text content (used only for text ID lookup and newline replacement; literal text is not cached to save memory)
    mutable UiString m_sTextCache;

    //Text color map for each state (default/hover/pressed/disabled)
    std::unique_ptr<StateColorMap> m_pTextColorMap;

    //Font cache: avoids looking up the font on every measure/draw; invalidated when the font cache version changes
    //(SetFontId/OnDpiScaleChanged clear the cache directly when the font ID or DPI changes, so no extra version number needs to be stored)
    mutable IFont* m_pFont;

    //Implementation and cache of optional features (defined below; allocated only when needed, normal controls only hold this pointer)
    std::unique_ptr<Extras> m_pExtras;

    //Text alignment attribute
    uint32_t m_uTextStyle;

    //Font cache version corresponding to the cached font
    mutable uint32_t m_nFontCacheVersion;

    /** Boolean flags (packed as bitfields to avoid each flag taking a separate byte and causing alignment padding)
    */
    struct Flags
    {
        bool m_bSingleLine : 1;             //Whether single-line text: true for single-line, false for multi-line
        bool m_bAutoShowToolTipEnabled : 1; //Whether automatic tooltip display is enabled
        bool m_bAutoShowTooltip : 1;        //Whether the tooltip should currently be shown automatically
        bool m_bReplaceNewline : 1;         //Whether to replace newline escapes
        bool m_bVerticalText : 1;           //Text direction: true for vertical, false for horizontal
        bool m_bUseFontHeight : 1;          //Use the font's default height when drawing vertically
        bool m_bRotate90ForAscii : 1;       //Rotate letters/digits etc. 90 degrees clockwise when drawing vertically
        bool m_bRichText : 1;               //Whether the text content is RichText
        mutable bool m_bTextCacheValid : 1; //Whether the parsed text cache is valid
    };
    Flags m_flags;

    //Actual line spacing = font size × m_fSpacingMul + m_fSpacingAdd
    //Line spacing multiplier: a multiple of the font size (typically 1.0 by default, i.e. 100% of the font size), used to adjust line spacing proportionally
    float m_fSpacingMul;

    //Additional line spacing: a fixed additional pixel value (typically 0 by default), used to add a fixed offset (pixels) on top of the proportional adjustment
    float m_fSpacingAdd;

    //Spacing between each character (pixels)
    float m_fWordSpacing;

    //Text padding
    UiPadding16 m_rcTextPadding;

    /** Cache of tooltip measurement results
    */
    struct ToolTipCache
    {
        uint32_t m_nFontVersion = 0;    //Font cache version corresponding to the cache
        int32_t m_nLimitSize = 0;       //Measurement limit size corresponding to the cache (width limit for horizontal text, height limit for vertical text)
        int32_t m_nWidth = 0;           //Available width corresponding to the cache
        int32_t m_nHeight = 0;          //Available height corresponding to the cache
        uint32_t m_nDpiScale = 0;       //DPI scale percentage corresponding to the cache
        bool m_bValid = false;          //Whether the cache is valid
        bool m_bOverflow = false;       //Cached result: whether the text overflows the display area
    };

    /** Implementation and cache of optional features (TextDrawer and tooltip cache are allocated only when needed, avoiding this memory cost for normal controls)
    */
    struct Extras
    {
        /** Text drawing implementation (created only in RichText mode)
        */
        std::unique_ptr<TextDrawer> m_pTextDrawer;

        /** Cache of tooltip measurement results
        */
        ToolTipCache m_toolTipCache;
    };
};

}

#endif // UI_CONTROL_LABEL_IMPL_H_
