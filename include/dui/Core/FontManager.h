#ifndef UI_CORE_FONTMANAGER_H_
#define UI_CORE_FONTMANAGER_H_

#include "dui/Core/UiFont.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

namespace ui 
{
class IFont;
class IFallbackFontMgr;
class DpiManager;

/** Font size information
*/
struct FontSizeInfo
{
    std::string fontSizeName;   //Display name of the font size, e.g. "Size 5"
    float fFontSize = 0;    //Unit: pixels, without DPI adaptation
    float fDpiFontSize = 0; //Unit: pixels, with DPI adaptation
};

/** Font manager
*/
class DUI_API FontManager
{
public:
    FontManager();
    ~FontManager();
    FontManager(const FontManager&) = delete;
    FontManager& operator = (const FontManager&) = delete;

public:
    /** Add font information; the font size has not been DPI-processed
     * @param [in] fontId ID tag identifying the font
     * @param [in] fontInfo Font attribute information; the font size is the original size without DPI scaling
     * @param [in] bDefault Whether to set it as the default font
     */
    bool AddFont(const std::string& fontId, const UiFont& fontInfo, bool bDefault);

    /** Get the font interface; if no font is found for fontId, it continues to look up m_defaultFontId
    * @param [in] fontId Font ID
    * @param [in] dpi DPI scaling manager used to scale the font size
    * @return Returns the font interface on success; callers do not need to release the resource. Returns nullptr on failure
    */
    IFont* GetIFont(const std::string& fontId, const DpiManager& dpi);

    /** Get the font interface; if no font is found for fontId, it continues to look up m_defaultFontId
    * @param [in] fontId Font ID
    * @param [in] nZoomPercent Font size zoom percentage used to scale the font size; for example, 100 means 100% and 200 means 200%
    * @return Returns the font interface on success; callers do not need to release the resource. Returns nullptr on failure
    */
    IFont* GetIFont(const std::string& fontId, uint32_t nZoomPercent);

    /** Whether the font ID exists
    * @param [in] fontId ID tag identifying the font
    */
    bool HasFontId(const std::string& fontId) const;

    /** Remove a font ID
    * @param [in] fontId ID tag identifying the font
    */
    bool RemoveFontId(const std::string& fontId);

    /** Remove a font cache entry to free memory
    * @param [in] fontId Font ID
    * @param [in] nZoomPercent Font size zoom percentage used to scale the font size; for example, 100 means 100% and 200 means 200%
    */
    bool RemoveIFont(const std::string& fontId, uint32_t nZoomPercent);

    /** Remove all fonts, excluding already loaded font files
     */
    void RemoveAllFonts();

    /** Fallback font manager (when the supported fonts cannot display a character, the fallback font manager is queried to display the text correctly)
    */
    IFallbackFontMgr* GetFallbackFontMgr() const;

public:
    /** Get the default font ID
    */
    const std::string& GetDefaultFontId() const;

    /** Set the default font list
    * @param [in] defaultFontFamilyNames Font list with different fonts separated by commas, e.g. "Microsoft YaHei,SimSun"
    */
    void SetDefaultFontFamilyNames(const std::string& defaultFontFamilyNames);

    /** Set the default fallback font list, used for displaying Emoji characters/extended Han characters (Han characters represented by 2 UTF16 characters), etc.
    *   Note: When none of the fonts in this list can display a character, the default font list (SetDefaultFontFamilyNames) continues to be used as the last fallback level,
    *         so that fonts without common Han characters such as Arial can still display Chinese and other text properly.
    * @param [in] fallbackFontFamilyNames Fallback font list with different fonts separated by commas, e.g. "Segoe UI Emoji,Noto Color Emoji, MingLiU-ExtB"
    */
    void SetFallbackFontFamilyNames(const std::string& fallbackFontFamilyNames);

public:
    /** @brief Add a font file; once added it can be used like a normal font
      * @param[in] strFontFile Font file name, a relative path; font files are stored in the directory: "<resource path>\font\"
      * @param[in] strFontDesc Font description information
      * @return No return value
      */
    bool AddFontFile(const std::string& strFontFile, const std::string& strFontDesc);

    /** @brief Remove all added font files
      * @return No return value
      */
    void RemoveAllFontFiles();

public:
    /** Clear font caches (takes effect immediately after switching themes)
    */
    void ClearFontCache();

    /** Get the font cache version number (incremented each time the font cache is cleared; used to determine whether a cached IFont* is stale)
    */
    uint32_t GetCacheVersion() const;

public:
    /** Get the list of available font names
    * @param [out] fontNameList Returns the list of available font names
    */
    void GetFontNameList(std::vector<std::string>& fontNameList) const;

    /** Set the default font size list (overrides the built-in default list); font size values are not DPI-scaled
    */
    void SetFontSizeList(const std::vector<FontSizeInfo>& fontSizeList);

    /** Get the default font size list; font size values are not DPI-scaled
    * @param [out] fontSizeList Font size information
    */
    void GetFontSizeList(std::vector<FontSizeInfo>& fontSizeList) const;

    /** Get the default font size list (with DPI scaling applied)
    * @param [in] dpi DPI scaling manager used to scale the font size
    * @param [in,out] fontSizeList Font size information
    */
    void GetDpiFontSizeList(const DpiManager& dpi, std::vector<FontSizeInfo>& fontSizeList) const;

    /** Apply DPI scaling to the font list
    * @param [in,out] fontSizeList Font size information
    * @param [in] dpi DPI scaling manager used to scale the font size
    */
    void DpiScaleFontSizeList(std::vector<FontSizeInfo>& fontSizeList, const DpiManager& dpi) const;

private:
    /** Get the actual font ID after DPI scaling
    */
    std::string GetDpiFontId(const std::string& fontId, uint32_t nZoomPercent) const;

    /** Initialize default fonts
    */
    void InitDefaultFont();

    /** An IFont font data entry has been removed
    */
    void OnIFontDataRemoved(IFont* pIFont);

private:
    /** Custom font data: key is FontID, value is font description information
    */
    std::unordered_map<std::string, UiFont> m_fontIdMap;

    /** Custom font information: key is FontId
    */
    std::unordered_map<std::string, std::unique_ptr<IFont>> m_fontMap;

    /** Fallback font manager
    */
    class FallbackFontMgrImpl;
    friend class FallbackFontMgrImpl;
    std::unique_ptr<FallbackFontMgrImpl> m_pFallbackFontMgr;

    /** Fallback font cache entry
    */
    struct FallbackFontCacheEntry
    {
        /** Font information of the source font (used for diagnostics and validation)
        */
        UiFont m_fontInfo;

        /** Fallback font list (owns their lifetimes)
        */
        std::vector<std::unique_ptr<IFont>> m_fallbackFonts;

        /** Fallback font cache for each character: key is the UTF32 code point, value is the corresponding fallback font
            (nullptr means no usable fallback font was found).
            The same character (such as an emoji) queries fallback fonts on every layout pass; this cache avoids
            repeatedly scanning the fallback font list and significantly reduces layout time for text containing fallback characters such as emoji.
        */
        std::unordered_map<uint32_t, IFont*> m_charFontMap;
    };

    /** Fallback font information: key is the font signature (IFont::GetFontKey, independent of the IFont object's lifetime)
    */
    std::unordered_map<uint64_t, FallbackFontCacheEntry> m_fallbackFontMap;

    /** Default font ID
    */
    std::string m_defaultFontId;

    /** Default font list
    */
    std::vector<std::string> m_defaultFontFamilyNames;

    /** Default font size list
    */
    std::vector<FontSizeInfo> m_fontSizeList;

    /** Fallback font list
    */
    std::vector<std::string> m_fallbackFontFamilyNames;

    /** Whether the default font list has been initialized
    */
    bool m_bDefaultFontInited;

    /** Whether the fallback font list has been initialized
    */
    bool m_bFallbackFontInited;

    /** Font cache version number (incremented each time the font cache is cleared)
    */
    uint32_t m_nCacheVersion;
};

}
#endif //UI_CORE_FONTMANAGER_H_
