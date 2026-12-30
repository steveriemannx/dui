#ifndef UI_RENDER_SKIA_FONT_H_
#define UI_RENDER_SKIA_FONT_H_

#include "dui/Render/IRender.h"

#include <memory>

class SkFont;
class SkFontMgr;

namespace ui 
{
class FontMgr_Skia;

/** Implementation of the Skia font interface
*/
class Font_Skia: public IFont
{
public:
    explicit Font_Skia(std::shared_ptr<IFontMgr>& spFontMgr);
    Font_Skia(const Font_Skia&) = delete;
    Font_Skia& operator=(const Font_Skia&) = delete;
    virtual ~Font_Skia() override;

    /** Set font information (font size is not DPI-adapted internally)
    * @note This method only saves UiFont and clears the old SkFont; the actual SkFont is created lazily on the first call to GetFontHandle()
    */
    virtual bool InitFont(const UiFont& fontInfo) override;

    /**@brief Get the font name
     */
    virtual std::string FontName() const override { return m_uiFont.m_fontName.c_str(); }

    /**@brief Get the font size
     */
    virtual int32_t FontSize() const override { return m_uiFont.m_fontSize; }

    /**@brief Whether the font is bold
     */
    virtual bool IsBold() const override { return m_uiFont.m_bBold; }

    /**@brief Font underline state
     */
    virtual bool IsUnderline() const override { return m_uiFont.m_bUnderline; }

    /**@brief Font italic state
     */
    virtual bool IsItalic() const override { return m_uiFont.m_bItalic; }

    /**@brief Font strikeout state
     */
    virtual bool IsStrikeOut() const override { return m_uiFont.m_bStrikeOut; }

    /** Whether the current font supports the specified Unicode character
    * @param [in] unicodeChar UTF32 character
    * @return true if the character is supported, otherwise false
    */
    virtual bool IsUnicodeCharSupported(uint32_t unicodeChar) const override;

public:
    /** Get the font handle (lazy load: the Skia font object is created on the first call)
    */
    const SkFont* GetFontHandle() const;

    /** Get the font manager interface
    */
    virtual IFontMgr* GetFontMgr() const override;

    /** Get the font key (calculated from font name, size and style; computed once in InitFont)
    */
    virtual uint64_t GetFontKey() const override;

    /** Get font metrics (does not depend on Render/Canvas)
    */
    virtual bool GetFontMetrics(FontMetrics& metrics) const override;

    /** Measure the drawing width of text (does not depend on Render/Canvas; supports font fallback)
    */
    virtual float MeasureTextWidth(const std::string& text) const override;

    /** Get the font information used when creating this font
    */
    virtual bool GetFontInfo(UiFont& fontInfo) const override;

private:
    /** Delete the Skia font
    */
    void ClearSkFont();

    /** Deletes a lazily created SkFont; defined in Font_Skia.cpp where SkFont is complete. */
    struct SkFontDeleter {
        void operator()(SkFont* pSkFont) const noexcept;
    };

private:
    // Font information
    UiFont m_uiFont;

    /** Owned SkFont created lazily on the first GetFontHandle() call. */
    mutable std::unique_ptr<SkFont, SkFontDeleter> m_skFont;

    // Font manager (shared owner of the font manager; keeps m_pSkiaFontMgr alive)
    std::shared_ptr<IFontMgr> m_spFontMgr;

    // Font key (used for font-related caching to avoid recomputation)
    uint64_t m_fontKey;

    // Non-owning cached downcast of m_spFontMgr; valid while m_spFontMgr is alive
    FontMgr_Skia* m_pSkiaFontMgr = nullptr;
};

} // namespace ui

#endif // UI_RENDER_SKIA_FONT_H_
