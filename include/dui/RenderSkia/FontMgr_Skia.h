#ifndef UI_RENDER_SKIA_FONT_MGR_H_
#define UI_RENDER_SKIA_FONT_MGR_H_

#include "dui/Render/IRender.h"
#include <memory>

/** Skia font type
*/
class SkFont;

namespace ui 
{

/** Implementation of the font manager interface
*/
class FontMgr_Skia: public IFontMgr
{
public:
    explicit FontMgr_Skia();
    FontMgr_Skia(const FontMgr_Skia&) = delete;
    FontMgr_Skia& operator=(const FontMgr_Skia&) = delete;
    virtual ~FontMgr_Skia() override;

public:
    /** Gets the number of fonts
    * @return The number of fonts
    */
    virtual uint32_t GetFontCount() const override;

    /** Gets a font name
    * @param [in] nIndex Font index: [0, GetFontCount())
    * @return The font name; returns an empty string if the index is invalid or lookup fails
    */
    virtual std::string GetFontName(uint32_t nIndex) const override;

    /** Checks whether the font exists
    * @param [int] fontName Font name
    * @return Returns true if a font with that name exists, otherwise false
    */
    virtual bool HasFontName(const std::string& fontName) const override;

    /** Sets the default font name (used when the font to load does not exist)
    * @param [in] fontName Default font name
    */
    virtual void SetDefaultFontName(const std::string& fontName) override;

    /** Loads the specified font file
    * @param [in] fontFilePath Font file path (local absolute path)
    * @return true on success, false on failure
    */
    virtual bool LoadFontFile(const std::string& fontFilePath) override;

    /** Loads the specified font data
    * @param [in] data In-memory font file data
    * @param [in] length Length of the in-memory font file data
    * @return true on success, false on failure
    */
    virtual bool LoadFontFileData(const void* data, size_t length) override;

    /** Clears loaded font files
    */
    virtual void ClearFontFiles() override;

    /** Clears the font cache
    */
    virtual void ClearFontCache() override;

    /** Sets the fallback font manager
    * @param [in] pFallbackFontMgr Fallback font manager (its lifetime is managed by the caller that sets it)
    */
    virtual void SetFallbackFontMgr(IFallbackFontMgr* pFallbackFontMgr) override;

    /** Gets the fallback font manager
    * @return The fallback font manager; callers must not retain this pointer
    */
    virtual IFallbackFontMgr* GetFallbackFontMgr() const override;

public:
    /** Creates a Skia font
    * @param [in] fontInfo Font attributes
    * @return A Skia font pointer on success; the pointed-to font must be deleted with DeleteSkFont
    */
    SkFont* CreateSkFont(const UiFont& fontInfo);

    /** Deletes a Skia font
    */
    void DeleteSkFont(SkFont* pSkFont);

public:
    /** Returns a pointer to sk_sp<SkFontMgr> (&sk_sp<SkFontMgr>)
    */
    void* GetSkiaFontMgrPtr() const;

private:
    /** Internal implementation class
    */
    class TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} // namespace ui

#endif // UI_RENDER_SKIA_FONT_MGR_H_
