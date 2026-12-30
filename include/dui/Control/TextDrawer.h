#ifndef UI_CONTROL_TEXT_DRAWER_H_
#define UI_CONTROL_TEXT_DRAWER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Control/RichText.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Implementation class for text drawing, supports plain text drawing and RichText text drawing
*/
class DUI_API TextDrawer
{
public:
    TextDrawer();
    ~TextDrawer();

public:
    /** Calculate the width and height of the specified text string
     * @param [in] pRender Rendering engine object
     * @param [in] strText Text content
     * @param [in] measureParam Parameters related to measurement
     * @param [in] fontId Default font ID
     * @param [in] bRichText true means the text content is RichText, false means the text content is plain text
     * @param [in] pOwner Associated control interface
     * @return Returns the width and height of the text string, with the result expressed as a rectangle
     */
    UiRect MeasureString(IRender* pRender,
                         const std::string& strText,
                         const MeasureStringParam& measureParam,
                         const std::string& fontId,
                         bool bRichText,
                         Control* pOwner);

    /** Draw text
     * @param [in] pRender Rendering engine object
     * @param [in] strText Text content
     * @param [in] drawParam Parameters related to text drawing
     * @param [in] fontId Default font ID
     * @param [in] bRichText true means the text content is RichText, false means the text content is plain text
     * @param [in] pOwner Associated control interface
     */
    void DrawString(IRender* pRender,
                    const std::string& strText,
                    const DrawStringParam& drawParam,
                    const std::string& fontId,
                    bool bRichText,
                    Control* pOwner);

    /** Set that the original text content has changed (when the text content changes, it needs to be re-parsed)
    */
    void SetTextChanged();

    /** The window of the associated control has changed (synchronize the window associated with RichText to avoid switching windows on every measurement/paint)
    * @param [in] pOwner The associated control interface
    */
    void OnWindowChanged(Control* pOwner);

    /** Strip rich text markup and return plain text
     *  Used for fallback painting of vertical text and for ToolTip display in rich text mode
     */
    static std::string ToPlainText(const std::string& strRichText);

private:
    /** Synchronize the window associated with RichText (switch only when the window actually changes, to avoid reparsing the text)
    * @param [in] pOwner The associated control interface
    */
    void SyncWindow(Control* pOwner);

    /** Get the plain text used for fallback rendering of vertical text (cached to avoid parsing every frame)
    */
    const std::string& GetPlainText(const std::string& strText);

    /** Synchronize text drawing properties
    * @param [in] uFormat Text format; see the enum DrawStringFormat definition
    * @param [in] fSpacingMul Line spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of the font size)
    * @param [in] fSpacingAdd Additional line spacing: a fixed additional pixel value (default is usually 0)
    * @param [in] fLetterSpacing Spacing between adjacent characters (in pixels, already DPI-scaled)
    * @param [in] fontId Default font ID
    */
    void UpdateTextDrawProps(uint32_t uFormat, float fSpacingMul, float fSpacingAdd, float fLetterSpacing, const std::string& fontId);

private:
    /** Implementation and cache used in RichText mode (created only when needed; plain text mode does not occupy this memory)
    */
    struct RichTextState;

    /** Get the RichText state, created on first use
    */
    RichTextState& EnsureRichTextState();

    /** RichText related state (created lazily; nullptr in plain text mode)
    */
    std::unique_ptr<RichTextState> m_pRichTextState;
};

}//namespace ui

#endif //UI_CONTROL_TEXT_DRAWER_H_
