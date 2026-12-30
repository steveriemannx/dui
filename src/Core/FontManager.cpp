#include "dui/Core/FontManager.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/DpiManager.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/LogUtil.h"
#include <memory>

namespace ui 
{

/** Compute font signature: mixes font name, font size, and font style
*   Note: this function is used only when the font implementation does not provide a signature (IFont::GetFontKey returns 0), ensuring the fallback font cache remains usable
*/
static uint64_t CalcFontKey(const IFont* pFont)
{
    const uint64_t fnvPrime = 1099511628211ULL;
    uint64_t fontKey = 14695981039346656037ULL;
    const std::string fontName = pFont->FontName();
    const uint8_t* pData = (const uint8_t*)fontName.c_str();
    const size_t byteCount = StringUtil::StringLen(fontName.c_str()) * sizeof(std::string::value_type);
    for (size_t i = 0; i < byteCount; ++i) {
        fontKey ^= pData[i];
        fontKey *= fnvPrime;
    }
    uint8_t flags = 0;
    if (pFont->IsBold()) {
        flags |= 0x01;
    }
    if (pFont->IsItalic()) {
        flags |= 0x02;
    }
    if (pFont->IsUnderline()) {
        flags |= 0x04;
    }
    if (pFont->IsStrikeOut()) {
        flags |= 0x08;
    }
    fontKey ^= (uint64_t)(uint32_t)pFont->FontSize();
    fontKey *= fnvPrime;
    fontKey ^= flags;
    fontKey *= fnvPrime;
    // 0 means the font does not support a signature and cannot be used as a cache key
    return (fontKey != 0) ? fontKey : 1;
}

/** Font fallback manager (when the supported font cannot display a character, it queries the fallback font manager to display text correctly)
*   Currently used for displaying Emoji text, extended CJK characters, etc.
*/
class FontManager::FallbackFontMgrImpl : public IFallbackFontMgr
{
public:
    /** Constructor
    */
    explicit FallbackFontMgrImpl(FontManager* pFontManager) :
        m_pFontManager(pFontManager)
    {
    }

    /** Create a fallback font interface for the specified font
    * @param [in] pFont Current font interface
    * @param [in] unicodeChar UTF32 character; 0 means do not check whether the character is supported
    * @return Returns the corresponding fallback font interface
    */
    virtual IFont* CreateFallbackFont(const IFont* pFont, uint32_t unicodeChar) override
    {
        ASSERT((pFont != nullptr) && (m_pFontManager != nullptr));
        if ((pFont == nullptr) || (m_pFontManager == nullptr)) {
            return nullptr;
        }
        // Note: use a reference here to avoid copying the font name list on each fallback (hot path)
        const std::vector<std::string>& fallbackFontFamilyNames = m_pFontManager->m_fallbackFontFamilyNames;
        const std::vector<std::string>& defaultFontFamilyNames = m_pFontManager->m_defaultFontFamilyNames;
        if (fallbackFontFamilyNames.empty() && defaultFontFamilyNames.empty()) {
            return nullptr;
        }

        // Get the font signature as the key for the fallback font cache
        // Use the precomputed integer font signature: lookup cost is on par with pointer keys and unaffected by IFont object lifetime
        uint64_t fontKey = pFont->GetFontKey();
        if (fontKey == 0) {
            // This font implementation does not provide a signature (only third-party implementations reach here); compute it on the fly from font info
            fontKey = CalcFontKey(pFont);
        }

        // Query the cache first; if present, return directly
        auto cacheIter = m_pFontManager->m_fallbackFontMap.find(fontKey);
        if (cacheIter != m_pFontManager->m_fallbackFontMap.end()) {
            // Prefer the per-character cache: the lookup result for the same character (e.g. emoji) does not change,
            // and a direct hit avoids scanning the fallback font list on every layout (hot path optimization)
            if (unicodeChar != 0) {
                auto charIter = cacheIter->second.m_charFontMap.find(unicodeChar);
                if (charIter != cacheIter->second.m_charFontMap.end()) {
                    return charIter->second;
                }
            }
#ifdef _DEBUG
            // Entries with the same signature should belong to the same font (64-bit signature collision probability is negligible; common fields are verified here)
            ASSERT(cacheIter->second.m_fontInfo.m_fontSize == pFont->FontSize());
            ASSERT(cacheIter->second.m_fontInfo.m_bBold == pFont->IsBold());
            ASSERT(cacheIter->second.m_fontInfo.m_bItalic == pFont->IsItalic());
            ASSERT(cacheIter->second.m_fontInfo.m_bUnderline == pFont->IsUnderline());
            ASSERT(cacheIter->second.m_fontInfo.m_bStrikeOut == pFont->IsStrikeOut());
#endif
            const std::vector<IFont*>& fallbackFontList = cacheIter->second.m_fallbackFonts;
            for (IFont* pCacheFont : fallbackFontList) {
                if (pCacheFont == nullptr) {
                    continue;
                }
                if (unicodeChar == 0) {
                    // Do not check whether the character is supported
                    return pCacheFont;
                }
                else if (pCacheFont->IsUnicodeCharSupported(unicodeChar)) {
                    // Character is supported; record in character cache and return directly
                    cacheIter->second.m_charFontMap[unicodeChar] = pCacheFont;
                    return pCacheFont;
                }
            }
        }

        IFontMgr* pFontMgr = nullptr;
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        if (pRenderFactory != nullptr) {
            pFontMgr = pRenderFactory->GetFontMgr();
        }
        ASSERT(pFontMgr != nullptr);
        if (pFontMgr == nullptr) {
            return nullptr;
        }

        // Font info of the source font (only the font name is replaced when creating a fallback font)
        UiFont fontInfo;
        fontInfo.m_fontName = pFont->FontName();
        fontInfo.m_fontSize = pFont->FontSize();
        fontInfo.m_bUnderline = pFont->IsUnderline();
        fontInfo.m_bStrikeOut = pFont->IsStrikeOut();
        fontInfo.m_bItalic = pFont->IsItalic();
        fontInfo.m_bBold = pFont->IsBold();

        // Fallback font cache entry (records source font info for diagnostics and verification)
        FontManager::FallbackFontCacheEntry& cacheEntry = m_pFontManager->m_fallbackFontMap[fontKey];
        cacheEntry.m_fontInfo = fontInfo;

        IFont* pRetFallbackFont = nullptr;
        // Fallback order:
        // 1. Fallback font list configured in the theme (dedicated fonts for Emoji, extended CJK, etc.), matched first,
        //   to avoid Emoji and similar characters being rendered by the body font;
        // 2. Default body font list (e.g. Microsoft YaHei, SimSun) as the final fallback level,
        //   ensuring fonts like Arial without common CJK characters can still display Chinese and other text normally.
        const std::vector<std::string>* fontFamilyNameLists[] = { &fallbackFontFamilyNames, &defaultFontFamilyNames };
        for (const std::vector<std::string>* pFontFamilyNames : fontFamilyNameLists) {
            for (const std::string& fallbackFontName : *pFontFamilyNames) {
                if (fallbackFontName.empty()) {
                    continue;
                }
                if (!pFontMgr->HasFontName(fallbackFontName)) {
                    // Font does not exist
                    continue;
                }
                IFont* pFallbackFont = pRenderFactory->CreateIFont();
                ASSERT(pFallbackFont != nullptr);
                if (pFallbackFont == nullptr) {
                    continue;
                }
                // RAII wrapper: ensures correct release even on exception paths
                std::unique_ptr<IFont> pFallbackFontHolder(pFallbackFont);
                fontInfo.m_fontName = fallbackFontName; // Set the fallback font name
                bool isInitOk = pFallbackFont->InitFont(fontInfo);
                ASSERT(isInitOk);
                if (unicodeChar != 0) {
                    if (!pFallbackFont->IsUnicodeCharSupported(unicodeChar)) {
                        // This font does not support this character
                        isInitOk = false;
                    }
                }
                if (!isInitOk) {
                    // RAII automatically releases pFallbackFont
                    continue;
                }

                // Stop after finding the first match
                // Transfer ownership to pRetFallbackFont and null out the RAII releaser
                pRetFallbackFont = pFallbackFontHolder.release();
                break;
            }
            if (pRetFallbackFont != nullptr) {
                // Already matched in an earlier font list; skip remaining lists
                break;
            }
        }
        if (pRetFallbackFont != nullptr) {
            // Add to the cache list to manage its lifetime
            cacheEntry.m_fallbackFonts.push_back(pRetFallbackFont);
        }
        if (unicodeChar != 0) {
            // Record the lookup result for this character (cache nullptr when not found to avoid repeated scans)
            cacheEntry.m_charFontMap[unicodeChar] = pRetFallbackFont;
        }
        return pRetFallbackFont;
    }

private:
    // Font manager interface
    FontManager* m_pFontManager;
};

FontManager::FontManager():
    m_bDefaultFontInited(false),
    m_bFallbackFontInited(false),
    m_nCacheVersion(0)
{
    m_pFallbackFontMgr = std::make_unique<FallbackFontMgrImpl>(this);
}

FontManager::~FontManager()
{
    RemoveAllFonts();
    RemoveAllFontFiles();
    m_pFallbackFontMgr.reset();
}

bool FontManager::AddFont(const std::string& fontId, const UiFont& fontInfo, bool bDefault)
{
    ASSERT(!fontId.empty());
    if (fontId.empty()) {
        return false;
    }

    ASSERT(fontInfo.m_fontSize > 0);
    if (fontInfo.m_fontSize <= 0) {
        return false;
    }
#ifdef _DEBUG
    if (!GlobalManager::Instance().Theme().IsSwitchingTheme()) {
        // Overriding is allowed when switching themes; assert when overriding in other cases
        auto iter = m_fontIdMap.find(fontId);
        if (iter != m_fontIdMap.end()) {
            ASSERT(iter->second == fontInfo);
        }
    }
#endif

    // Save font info without creating font data
    m_fontIdMap[fontId] = fontInfo;
    if (bDefault) {
        // Default font ID
        m_defaultFontId = fontId;
    }
    return true;
}

const std::string& FontManager::GetDefaultFontId() const
{
    return m_defaultFontId;
}

void FontManager::SetDefaultFontFamilyNames(const std::string& defaultFontFamilyNames)
{
    m_defaultFontFamilyNames.clear();
    m_bDefaultFontInited = false;
    if (!defaultFontFamilyNames.empty()) {
        std::vector<std::string> fontFamilyNames = StringUtil::Split(defaultFontFamilyNames, ",");
        for (std::string fontFamilyName : fontFamilyNames) {
            StringUtil::Trim(fontFamilyName);
            if (!fontFamilyName.empty()) {
                m_defaultFontFamilyNames.push_back(fontFamilyName);
            }
        }
    }
    // Clear font cache data
    ClearFontCache();
}

void FontManager::SetFallbackFontFamilyNames(const std::string& fallbackFontFamilyNames)
{
    m_fallbackFontFamilyNames.clear();
    m_bFallbackFontInited = false;
    if (!fallbackFontFamilyNames.empty()) {
        std::vector<std::string> fontFamilyNames = StringUtil::Split(fallbackFontFamilyNames, ",");
        for (std::string fontFamilyName : fontFamilyNames) {
            StringUtil::Trim(fontFamilyName);
            if (!fontFamilyName.empty()) {
                m_fallbackFontFamilyNames.push_back(fontFamilyName);
            }
        }
    }
    // Clear font cache data
    ClearFontCache();
}

void FontManager::InitDefaultFont()
{
    if (m_bDefaultFontInited && m_bFallbackFontInited) {
        return;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return;
    }
    IFontMgr* pFontMgr = pRenderFactory->GetFontMgr();
    if (pFontMgr == nullptr) {
        return;
    }
    if (!m_bDefaultFontInited && !m_defaultFontFamilyNames.empty()) {
        auto pos = m_defaultFontFamilyNames.begin();
        while (pos != m_defaultFontFamilyNames.end()) {
            const std::string& fontFamilyName = *pos;
            if (!pFontMgr->HasFontName(fontFamilyName)) {
                // Remove fonts that do not exist
                pos = m_defaultFontFamilyNames.erase(pos);
            }
            else {
                break;
            }
        }
        m_bDefaultFontInited = true;
        if (!m_defaultFontFamilyNames.empty()) {
            pFontMgr->SetDefaultFontName(m_defaultFontFamilyNames.front());
        }
    }

    if (!m_bFallbackFontInited && !m_fallbackFontFamilyNames.empty()) {
        // All fonts need to be validated once
        auto pos = m_fallbackFontFamilyNames.begin();
        while (pos != m_fallbackFontFamilyNames.end()) {
            const std::string& fontFamilyName = *pos;
            if (!pFontMgr->HasFontName(fontFamilyName)) {
                // Remove fonts that do not exist
                pos = m_fallbackFontFamilyNames.erase(pos);
            }
            else {
                ++pos;
            }
        }
        m_bFallbackFontInited = true;
    }
}

/** Get the default font name
*/
static std::string GetDefaultFontName()
{
#ifdef DUI_BUILD_FOR_WIN
    return "Microsoft YaHei";
#elif defined DUI_BUILD_FOR_MACOS
    return "PingFang SC";
#elif defined DUI_BUILD_FOR_LINUX
    return "Noto Sans CJK SC";
#elif defined DUI_BUILD_FOR_FREEBSD
    return "Noto Sans CJK SC";
#else
    return "RobotoMono";
#endif
}

std::string FontManager::GetDpiFontId(const std::string& fontId, uint32_t nZoomPercent) const
{
    std::string dpiFontId;
    if (!fontId.empty()) {
        dpiFontId = fontId + "@" + StringUtil::UInt32ToString(nZoomPercent);
    }
    return dpiFontId;
}

IFont* FontManager::GetIFont(const std::string& fontId, const DpiManager& dpi)
{
    return GetIFont(fontId, dpi.GetDisplayScaleFactor());
}

IFont* FontManager::GetIFont(const std::string& fontId, uint32_t nZoomPercent)
{
    ASSERT(nZoomPercent != 0);
    if (nZoomPercent == 0) {
        nZoomPercent = 100;
    }
    // Look in the cache first
    IFont* pFont = nullptr;
    if (!fontId.empty()) {        
        std::string dpiFontId = GetDpiFontId(fontId, nZoomPercent);
        auto iter = m_fontMap.find(dpiFontId);
        if (iter != m_fontMap.end()) {
            pFont = iter->second;
        }
    }
    if (pFont == nullptr) {
        auto iter = m_fontIdMap.find(fontId);
#ifdef _DEBUG
        // Assert if the font ID does not exist, making configuration errors easier to catch during development
        ASSERT(fontId.empty() || (iter != m_fontIdMap.end()));
#endif
        if ((iter == m_fontIdMap.end()) && !m_defaultFontId.empty()) {
            // No such font ID; use the default font ID
            std::string dpiFontId = GetDpiFontId(m_defaultFontId, nZoomPercent);
            auto pos = m_fontMap.find(dpiFontId);
            if (pos != m_fontMap.end()) {
                pFont = pos->second;
            }
        }
    }
    if (pFont != nullptr) {
        // Use the font data already created in the cache
        return pFont;
    }

    // Not in cache; need to create the font
    UiFont fontInfo;
    std::string realFontId = fontId;
    auto iter = m_fontIdMap.find(realFontId);
    if (iter == m_fontIdMap.end()) {
        realFontId = m_defaultFontId;
        iter = m_fontIdMap.find(realFontId);
        if (iter != m_fontIdMap.end()) {
            fontInfo = iter->second;
        }
        else {
            realFontId.clear();
        }
    }
    else {
        fontInfo = iter->second;
    }
    ASSERT(!realFontId.empty());
    if (realFontId.empty()) {
        // No such font ID
        return nullptr;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }

    // Initialize the default font name
    InitDefaultFont();

    std::string dpiFontId = GetDpiFontId(realFontId, nZoomPercent);
    if (fontInfo.m_fontName.empty() || 
        StringUtil::IsEqualNoCase(fontInfo.m_fontName.c_str(), "system")) {
        if (!m_defaultFontFamilyNames.empty()) {
            fontInfo.m_fontName = m_defaultFontFamilyNames.front();
        }
        else {
            // Fallback setting (if a default font is set, this path is not reached)
            fontInfo.m_fontName = GetDefaultFontName();
        }
    }

    // Perform DPI scaling on the font size
    ASSERT(fontInfo.m_fontSize > 0);
    if (nZoomPercent != 100) {
        fontInfo.m_fontSize = DpiManager::MulDiv(fontInfo.m_fontSize, (int32_t)nZoomPercent, 100);
        if (fontInfo.m_fontSize < 1) {
            fontInfo.m_fontSize = 1;
        }
    }

    pFont = pRenderFactory->CreateIFont();
    ASSERT(pFont != nullptr);
    if (pFont == nullptr) {
        return nullptr;
    }
    bool isInitOk = pFont->InitFont(fontInfo);
    ASSERT(isInitOk);
    if (!isInitOk) {
        delete pFont;
        pFont = nullptr;
        return nullptr;
    }
    m_fontMap.insert(std::make_pair(dpiFontId, pFont));
    return pFont;
}

bool FontManager::HasFontId(const std::string& fontId) const
{
    auto pos = m_fontIdMap.find(fontId);
    bool bFound = pos != m_fontIdMap.end();
    return bFound;
}

bool FontManager::RemoveFontId(const std::string& fontId)
{
    ASSERT(fontId != m_defaultFontId);
    if (fontId == m_defaultFontId) {
        return false;
    }
    bool bDeleted = false;
    bool bFontDeleted = false;
    const std::string zoomFontId = fontId + "@";
    auto iter = m_fontMap.begin();
    while (iter != m_fontMap.end()) {
        if (iter->first.find(zoomFontId) == 0) {
            // Matched font ID
            if (iter->second != nullptr) {
                OnIFontDataRemoved(iter->second);
                delete iter->second;// IFont pointer
                bFontDeleted = true;
            }
            bDeleted = true;
            iter = m_fontMap.erase(iter);
        }
        else {
            ++iter;
        }
    }
    auto pos = m_fontIdMap.find(fontId);
    if (pos != m_fontIdMap.end()) {
        m_fontIdMap.erase(pos);
        bDeleted = true;
    }
    if (bFontDeleted) {
        // Font data deleted; increment cache version so externally cached IFont* pointers are invalidated
        ++m_nCacheVersion;
    }
    return bDeleted;
}

bool FontManager::RemoveIFont(const std::string& fontId, uint32_t nZoomPercent)
{
    bool bDeleted = false;
    if (!fontId.empty()) {
        std::string realFontId = GetDpiFontId(fontId, nZoomPercent);
        auto iter = m_fontMap.find(realFontId);
        if (iter != m_fontMap.end()) {
            // Matched font ID
            if (iter->second != nullptr) {
                OnIFontDataRemoved(iter->second);
                delete iter->second;// IFont pointer
                // Font data deleted; increment cache version so externally cached IFont* pointers are invalidated
                ++m_nCacheVersion;
            }
            bDeleted = true;
            m_fontMap.erase(iter);
        }
    }
    return bDeleted;
}

void FontManager::RemoveAllFonts()
{
    ClearFontCache();

    m_defaultFontId.clear();
    m_fontIdMap.clear();    
}

void FontManager::ClearFontCache()
{
    // Increment the font cache version to invalidate externally cached IFont* pointers
    ++m_nCacheVersion;

    // Clear font cache data for the font ID
    for (const auto& fontInfo : m_fontMap) {
        IFont* pFont = fontInfo.second;
        if (pFont != nullptr) {
            delete pFont;
        }
    }
    m_fontMap.clear();

    // Clear the font fallback cache
    for (const auto& fallbackFont : m_fallbackFontMap) {
        const std::vector<IFont*>& fontList = fallbackFont.second.m_fallbackFonts;
        for (IFont* pFont : fontList) {
            if (pFont != nullptr) {
                delete pFont;
            }
        }
    }    
    m_fallbackFontMap.clear();

    // Clear the font cache inside the font manager
    IFontMgr* pFontMgr = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory != nullptr) {
        pFontMgr = pRenderFactory->GetFontMgr();
    }
    if (pFontMgr != nullptr) {
        pFontMgr->ClearFontCache();
    }
}

uint32_t FontManager::GetCacheVersion() const
{
    return m_nCacheVersion;
}

bool FontManager::AddFontFile(const std::string& strFontFile, const std::string& /*strFontDesc*/)
{
    IFontMgr* pFontMgr = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory != nullptr) {
        pFontMgr = pRenderFactory->GetFontMgr();
    }
    ASSERT(pFontMgr != nullptr);
    if (pFontMgr == nullptr) {
        return false;
    }

    std::vector<FilePath> searchDirList;
    searchDirList.push_back(GlobalManager::Instance().GetFontFilePath());
    searchDirList.push_back(GlobalManager::Instance().GetCurrentResourceRootPath());
    const bool isMemoryArchive = GlobalManager::Instance().MemoryResources().IsOpen();
    bool bRet = false;
    for (const FilePath& searchDir : searchDirList) {
        FilePath fontFilePath = searchDir;
        fontFilePath /= FilePath(strFontFile);
        if (isMemoryArchive) {
            std::vector<unsigned char> file_data;
            if (GlobalManager::Instance().MemoryResources().GetData(fontFilePath, file_data)) {
                // Load the font from the embedded resource archive.
                bRet = pFontMgr->LoadFontFileData(file_data.data(), file_data.size());
            }
        }
        else if (GlobalManager::Instance().Zip().IsUseZip()) {
            std::vector<unsigned char> file_data;
            if (GlobalManager::Instance().Zip().GetZipData(fontFilePath, file_data)) {
                // Load from memory stream
                bRet = pFontMgr->LoadFontFileData(file_data.data(), file_data.size());
            }
        }
        else {
            // Load from file
            bRet = pFontMgr->LoadFontFile(fontFilePath.ToString());
        }
        if (bRet) {
            break;
        }
    }
    ASSERT(bRet);
    return bRet;
}

void FontManager::RemoveAllFontFiles()
{
    IFontMgr* pFontMgr = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory != nullptr) {
        pFontMgr = pRenderFactory->GetFontMgr();
    }
    if (pFontMgr != nullptr) {
        pFontMgr->ClearFontFiles();
    }
}

void FontManager::GetFontNameList(std::vector<std::string>& fontNameList) const
{
    fontNameList.clear();
    IFontMgr* pFontMgr = nullptr;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory != nullptr) {
        pFontMgr = pRenderFactory->GetFontMgr();
    }
    ASSERT(pFontMgr != nullptr);
    if (pFontMgr == nullptr) {
        return;
    }
    uint32_t nFontCount = pFontMgr->GetFontCount();
    for (uint32_t nIndex = 0; nIndex < nFontCount; ++nIndex) {
        std::string fontName = pFontMgr->GetFontName(nIndex);
        if (!fontName.empty()) {
            fontNameList.push_back(fontName);
        }
    }
    if (!fontNameList.empty()) {
        std::sort(fontNameList.begin(), fontNameList.end());
    }
    else {
        // An empty font list usually means the platform font backend is disabled: Linux/FreeBSD uses Skia's fontconfig backend
        // (SkFontMgr_New_FontConfig in FontMgr_Skia.cpp); if Skia is built without this backend, it silently returns an empty set,
        // resulting in all text failing to display with no error. A warning is logged here to point to the build configuration rather than misdiagnosing it as a layout issue.
        std::string log = StringUtil::Printf(
            ("[WARN] FontManager::GetFontNameList: font list is empty, please check the font backend "
               "of the platform (Linux/FreeBSD requires Skia built with "
               "skia_enable_fontmgr_fontconfig=true and skia_use_freetype=true)"));
        LogUtil::OutputLine(log);
    }
}

void FontManager::SetFontSizeList(const std::vector<FontSizeInfo>& fontSizeList)
{
    m_fontSizeList = fontSizeList;
}

void FontManager::GetFontSizeList(std::vector<FontSizeInfo>& fontSizeList) const
{
    fontSizeList = m_fontSizeList; // By default, the externally set font size list has the highest priority
    if (fontSizeList.empty()) {
        fontSizeList.push_back({ "8",  8.0f, 0 });
        fontSizeList.push_back({ "9",  9.0f, 0 });
        fontSizeList.push_back({ "10", 10.0f, 0 });
        fontSizeList.push_back({ "11", 11.0f, 0 });
        fontSizeList.push_back({ "12", 12.0f, 0 });
        fontSizeList.push_back({ "14", 14.0f, 0 });
        fontSizeList.push_back({ "16", 16.0f, 0 });
        fontSizeList.push_back({ "18", 18.0f, 0 });
        fontSizeList.push_back({ "20", 20.0f, 0 });
        fontSizeList.push_back({ "22", 22.0f, 0 });
        fontSizeList.push_back({ "24", 24.0f, 0 });
        fontSizeList.push_back({ "26", 26.0f, 0 });
        fontSizeList.push_back({ "28", 28.0f, 0 });
        fontSizeList.push_back({ "32", 32.0f, 0 });
        fontSizeList.push_back({ "36", 36.0f, 0 });
        fontSizeList.push_back({ "48", 48.0f, 0 });
        fontSizeList.push_back({ "72", 72.0f, 0 });

        // Get the Chinese font size list
        // 1 inch,95.6; Da Te Hao,83.7; Te Hao,71.7; Chu Hao,56.0; Xiao Chu,48.0; No.1,34.7; Xiao Yi,32.0; No.2,29.3; Xiao Er,24.0; No.3,21.3; Xiao San,20.0; No.4,18.7; Xiao Si,16.0; No.5,14.0; Xiao Wu,12.0; No.6,10.0; Xiao Liu,8.7; No.7,7.3; No.8,6.7
        std::string fontSizeListString = GlobalManager::GetTextById("STRID_PUBLIC_FONT_SIZE_LIST");
        if (!fontSizeListString.empty()) {
            std::vector<std::string> fontSizePairList = StringUtil::Split(fontSizeListString, ";");
            for (const std::string& fontSizePair : fontSizePairList) {
                std::vector<std::string> fontSizeName = StringUtil::Split(fontSizePair, ",");
                if (fontSizeName.size() != 2) {
                    continue;
                }
                std::string name = *fontSizeName.begin();
                std::string value = *fontSizeName.rbegin();
                StringUtil::Trim(name);
                StringUtil::Trim(value);
                if (!name.empty() && !value.empty()) {
                    float fValue = StringUtil::StringToFloat(value.c_str(), nullptr);
                    fontSizeList.push_back({ name, fValue, 0 });
                }
            }
        }
    }    
}

void FontManager::GetDpiFontSizeList(const DpiManager& dpi, std::vector<FontSizeInfo>& fontSizeList) const
{
    // Get the default font list, values before DPI scaling
    GetFontSizeList(fontSizeList);

    // Update DPI-adaptive values
    DpiScaleFontSizeList(fontSizeList, dpi);
}

void FontManager::DpiScaleFontSizeList(std::vector<FontSizeInfo>& fontSizeList, const DpiManager& dpi) const
{
    // Update DPI-adaptive values
    for (FontSizeInfo& fontSize : fontSizeList) {
        int32_t nSize = static_cast<int32_t>(fontSize.fFontSize * 1000);
        dpi.ScaleInt(nSize);
        fontSize.fDpiFontSize = nSize / 1000.0f;
    }
}

IFallbackFontMgr* FontManager::GetFallbackFontMgr() const
{
    return m_pFallbackFontMgr.get();
}

void FontManager::OnIFontDataRemoved(IFont* pIFont)
{
    if (pIFont == nullptr) {
        return;
    }
    // Look up by font signature (signature is unaffected by IFont object lifetime)
    uint64_t fontKey = pIFont->GetFontKey();
    if (fontKey == 0) {
        fontKey = CalcFontKey(pIFont);
    }
    auto iter = m_fallbackFontMap.find(fontKey);
    if (iter != m_fallbackFontMap.end()) {
        for (IFont* pFont : iter->second.m_fallbackFonts) {
            if (pFont != nullptr) {
                delete pFont;
            }
        }
        m_fallbackFontMap.erase(iter);
    }
}

}// namespace ui
