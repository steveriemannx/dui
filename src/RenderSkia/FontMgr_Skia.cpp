#include "dui/RenderSkia/FontMgr_Skia.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/FilePath.h"
#include <vector>

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkFont.h"
#include "include/core/SkData.h"

#include "include/core/SkRefCnt.h"      // Includes the full definition of sk_sp
#include "include/core/SkTypeface.h"    // Ensures the full definition of SkFontMgr

#if defined(SK_BUILD_FOR_MAC)
    #include "include/ports/SkFontMgr_mac_ct.h"  // macOS-specific API
#endif

#if defined(SK_BUILD_FOR_WIN)
    #include "include/ports/SkTypeface_win.h"
#elif defined(SK_BUILD_FOR_MAC)
    #include "include/ports/SkTypeface_mac.h"
#else
    #include "include/ports/SkFontMgr_fontconfig.h"
    #include "include/ports/SkFontScanner_FreeType.h"
#endif

#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include <unordered_map>

namespace ui
{
/** Font data loaded from a file
*/
struct FontFromFile
{
    //Font name
    std::string m_fontFamilyName;

    //Font style -> font data
    std::vector<sk_sp<SkTypeface>> m_fontTypefaceList;
};

/** Font manager for fonts loaded from files
*/
class FontFileManager
{
public:
    /** Result of adding a font file
    */
    bool AddFontTypeface(const sk_sp<SkTypeface>& spTypeface)
    {
        ASSERT(spTypeface != nullptr);
        if (spTypeface == nullptr) {
            return false;
        }

        //After loading succeeds, add it to the manager for centralized management
        SkString fontName;
        spTypeface->getFamilyName(&fontName);
        ASSERT(!fontName.isEmpty());
        if (fontName.isEmpty()) {
            return false;
        }

        std::string fontFamilyName = StringConvert::UTF8ToT(fontName.c_str());
        ASSERT(!fontFamilyName.empty());
        if (fontFamilyName.empty()) {
            return false;
        }
        size_t nCount = m_fontFamilies.size();
        size_t nNewIndex = nCount;
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            FontFromFile& fontFromFile = m_fontFamilies[nIndex];
            if (fontFromFile.m_fontFamilyName == fontFamilyName) {
                nNewIndex = nIndex;
                break;
            }
        }

        if (nNewIndex >= m_fontFamilies.size()) {
            //Add
            FontFromFile fontFromFile;
            fontFromFile.m_fontFamilyName = fontFamilyName;
            fontFromFile.m_fontTypefaceList.push_back(spTypeface);
            m_fontFamilies.push_back(fontFromFile);
        }
        else {
            //Update
            bool bFoundSame = false;
            FontFromFile& fontFromFile = m_fontFamilies[nNewIndex];
            for (const sk_sp<SkTypeface>& typeface : fontFromFile.m_fontTypefaceList) {
                if (typeface->fontStyle() == spTypeface->fontStyle()) {
                    //Do not add duplicates
                    bFoundSame = true;
                    break;
                }
            }
            if (!bFoundSame) {
                fontFromFile.m_fontTypefaceList.push_back(spTypeface);
            }
        }
        return true;
    }

    /** Create a font
    */
    sk_sp<SkTypeface> MakeTypeface(const std::string& fontName, SkFontStyle style)
    {
        sk_sp<SkTypeface> skTypeface;
        if (m_fontFamilies.empty()) {
            return skTypeface;
        }
        for (const FontFromFile& fontFromFile : m_fontFamilies) {
            if (fontName == fontFromFile.m_fontFamilyName) {
                for (const sk_sp<SkTypeface>& typeface : fontFromFile.m_fontTypefaceList) {
                    if (typeface->fontStyle() == style) {
                        //Found a matching font
                        skTypeface = typeface;
                        break;
                    }
                }
            }
        }
        return skTypeface;
    }

    /** Get the font count
    */
    uint32_t GetFontCont() const
    {
        return (uint32_t)m_fontFamilies.size();
    }

    /** Get the font name
    */
    std::string GetFontName(uint32_t nIndex) const
    {
        std::string fontName;
        if (nIndex < m_fontFamilies.size()) {
            const FontFromFile& fontFromFile = m_fontFamilies[nIndex];
            fontName = fontFromFile.m_fontFamilyName;
        }
        return fontName;
    }

    /** Whether the font is included
    */
    bool HasFontName(const std::string& fontName) const
    {
        for (const FontFromFile& fontFromFile : m_fontFamilies) {
            if (fontName == fontFromFile.m_fontFamilyName) {
                return true;
            }
        }
        return false;
    }

    /** Clear loaded font data
    */
    void Clear()
    {
        m_fontFamilies.clear();
    }

private:
    /** Font name -> font data
    */
    std::vector<FontFromFile> m_fontFamilies;
};

class FontMgr_Skia::TImpl
{
public:
    /** Skia font manager
    */
    sk_sp<SkFontMgr> m_pSkFontMgr;

    /** List of fonts loaded from files
    */
    FontFileManager m_fontFileMgr;

    /** Default font name
    */
    std::string m_defaultFontName;

    /** FontStyleSet cache by font name (on some Linux systems font creation is very slow, taking tens of milliseconds per call, so caching is necessary)
    */
    std::unordered_map<std::string, sk_sp<SkFontStyleSet>> m_fontStyleSetMap;

    /** Font name cache
    */
    std::unordered_map<std::string, bool> m_fontNameMap;

    /** Fallback font manager (its lifetime is managed by the setter)
    */
    IFallbackFontMgr* m_pFallbackFontMgr;
};

FontMgr_Skia::FontMgr_Skia()
{
    m_impl = new TImpl;
    m_impl->m_pFallbackFontMgr = nullptr;

    //Create the Skia font manager object; unique per process
#if defined(SK_BUILD_FOR_WIN)
    //Windows systems
    m_impl->m_pSkFontMgr = SkFontMgr_New_DirectWrite();
#elif defined(SK_BUILD_FOR_MAC) 
    // macOS/iOS systems
    m_impl->m_pSkFontMgr = SkFontMgr_New_CoreText(nullptr);  // nullptr means the system default font set
#else
    //Linux systems, FreeBSD systems
    m_impl->m_pSkFontMgr = SkFontMgr_New_FontConfig(nullptr, SkFontScanner_Make_FreeType());
#endif

    ASSERT(m_impl->m_pSkFontMgr != nullptr);
}

FontMgr_Skia::~FontMgr_Skia()
{
    if (m_impl != nullptr) {
        delete m_impl;
        m_impl = nullptr;
    }
}

uint32_t FontMgr_Skia::GetFontCount() const
{
    uint32_t nFontCount = 0;
    if (m_impl->m_pSkFontMgr != nullptr) {
        nFontCount = (uint32_t)m_impl->m_pSkFontMgr->countFamilies();
    }
    nFontCount += m_impl->m_fontFileMgr.GetFontCont();
    return nFontCount;
}

std::string FontMgr_Skia::GetFontName(uint32_t nIndex) const
{
    ASSERT(m_impl->m_pSkFontMgr != nullptr);
    if (m_impl->m_pSkFontMgr == nullptr) {
        return std::string();
    }

    uint32_t nFontCount = GetFontCount();
    ASSERT(nIndex < nFontCount);
    if (nIndex >= nFontCount) {
        return std::string();
    }
    if (nIndex < (uint32_t)m_impl->m_pSkFontMgr->countFamilies()) {
        SkString fontFamilyName;
        m_impl->m_pSkFontMgr->getFamilyName((int)nIndex, &fontFamilyName);
        return StringConvert::UTF8ToT(fontFamilyName.c_str());
    }
    else {
        uint32_t nFontFileIndex = nIndex - (uint32_t)m_impl->m_pSkFontMgr->countFamilies();
        return m_impl->m_fontFileMgr.GetFontName(nFontFileIndex);
    }
}

bool FontMgr_Skia::HasFontName(const std::string& fontName) const
{
    if (fontName.empty()) {
        return false;
    }
    auto iterFontName = m_impl->m_fontNameMap.find(fontName);
    if (iterFontName != m_impl->m_fontNameMap.end()) {
        //Prefer matching from the cache
        return iterFontName->second;
    }

    ASSERT(m_impl->m_pSkFontMgr != nullptr);
    if (m_impl->m_pSkFontMgr == nullptr) {
        return false;
    }
    bool bFound = false;
    const std::string dstFontFamily = StringConvert::TToUTF8(fontName); //Convert to UTF8 format
    const int nCountFamilies = m_impl->m_pSkFontMgr->countFamilies();
    for (int nIndex = 0; nIndex < nCountFamilies; ++nIndex) {
        SkString fontFamilyName;//Font name; this name is in the system language, e.g. it returns the localized Chinese font name on Chinese systems and "Microsoft YaHei" on English systems, so the configured font may not match
        m_impl->m_pSkFontMgr->getFamilyName((int)nIndex, &fontFamilyName);
        if (!fontFamilyName.isEmpty() && (dstFontFamily == fontFamilyName.c_str())) {
            bFound = true;
            break;
        }
    }
    if (!bFound) {
        bFound = m_impl->m_fontFileMgr.HasFontName(fontName);
    }
    if (!bFound) {
        //Use the font's own name (one name per language) for exact font name matching
        for (int nIndex = 0; nIndex < nCountFamilies; ++nIndex) {
            SkString fontFamilyName;
            m_impl->m_pSkFontMgr->getFamilyName((int)nIndex, &fontFamilyName);
            if (!fontFamilyName.isEmpty()) {
                auto skTypeFace = m_impl->m_pSkFontMgr->legacyMakeTypeface(fontFamilyName.c_str(), SkFontStyle::Normal());
                if (skTypeFace != nullptr) {
                    SkTypeface::LocalizedStrings* iter = skTypeFace->createFamilyNameIterator();
                    if (iter != nullptr) {
                        SkTypeface::LocalizedString ls;
                        while (iter->next(&ls)) {
                            if (!ls.fString.isEmpty() && (dstFontFamily == ls.fString.c_str())) {
                                bFound = true;
                                break;
                            }
                        }
                        iter->unref();
                    }
                }                        
            }
            if (bFound) {
                break;
            }
        }
    }
    m_impl->m_fontNameMap[fontName] = bFound;
    return bFound;
}

void FontMgr_Skia::SetDefaultFontName(const std::string& fontName)
{
    if (HasFontName(fontName)) {
        //The font must exist
        m_impl->m_defaultFontName = fontName;
    }
    else {
        ASSERT(0);
    }
}

bool FontMgr_Skia::LoadFontFile(const std::string& fontFilePath)
{
    ASSERT(!fontFilePath.empty());
    if (fontFilePath.empty()) {
        return false;
    }

    ASSERT(m_impl->m_pSkFontMgr != nullptr);
    if (m_impl->m_pSkFontMgr == nullptr) {
        return false;
    }

    //Note: SkFontMgr::makeFromFile() must not be used to load font files:
    //that interface uses narrow-character file operations internally (fopen), while the path passed to it is UTF-8 encoded (std::string itself is UTF-8 in non-Unicode builds,
    //and is also converted to UTF-8 in Unicode builds), so paths containing Chinese characters cannot be opened on Windows.
    //Therefore read the file data using the local path and then create the font from the in-memory data, ensuring paths in any encoding load correctly.
    //Font files may be large (Chinese fonts can be tens of MB); read the data directly into SkData's own buffer here,
    //avoiding the double memory usage during loading caused by "intermediate buffer + copy"
    const FilePath filePath(fontFilePath);
    const uint64_t nFileSize = filePath.GetFileSize();
    if ((nFileSize == 0) || ((uint64_t)(size_t)nFileSize != nFileSize)) {
        //The file does not exist, is empty, or its length exceeds the current platform's size_t range
        return false;
    }
    sk_sp<SkData> skData = SkData::MakeUninitialized((size_t)nFileSize);
    ASSERT(skData != nullptr);
    if (skData == nullptr) {
        return false;
    }
    size_t nReadSize = 0;
    if (!FileUtil::ReadFileDataToBuffer(filePath, skData->writable_data(), (size_t)nFileSize, nReadSize) ||
        (nReadSize != (size_t)nFileSize)) {
        //Do not assert on load failure
        return false;
    }
    sk_sp<SkTypeface> spTypeface = m_impl->m_pSkFontMgr->makeFromData(skData);
    m_impl->m_fontNameMap.clear();
    return m_impl->m_fontFileMgr.AddFontTypeface(spTypeface);
}

bool FontMgr_Skia::LoadFontFileData(const void* data, size_t length)
{
    ASSERT(data != nullptr);
    ASSERT(length > 0);
    if ((data == nullptr) || (length == 0)) {
        return false;
    }
    sk_sp<SkData> skData = SkData::MakeWithCopy(data, length);
    ASSERT(skData != nullptr);
    if (skData == nullptr) {
        return false;
    }
    ASSERT(m_impl->m_pSkFontMgr != nullptr);
    if (m_impl->m_pSkFontMgr == nullptr) {
        return false;
    }
    sk_sp<SkTypeface> spTypeface = m_impl->m_pSkFontMgr->makeFromData(skData);
    m_impl->m_fontNameMap.clear();
    return m_impl->m_fontFileMgr.AddFontTypeface(spTypeface);
}

void FontMgr_Skia::ClearFontFiles()
{
    m_impl->m_fontNameMap.clear();
    m_impl->m_fontFileMgr.Clear();
}

void FontMgr_Skia::ClearFontCache()
{
    m_impl->m_fontNameMap.clear();
    m_impl->m_fontStyleSetMap.clear();
}

SkFont* FontMgr_Skia::CreateSkFont(const UiFont& fontInfo)
{
    ASSERT(!fontInfo.m_fontName.empty());
    if (fontInfo.m_fontName.empty()) {
        return nullptr;
    }

    ASSERT(fontInfo.m_fontSize != 0);
    if (fontInfo.m_fontSize == 0) {
        return nullptr;
    }

    SkFontStyle fontStyle = SkFontStyle::Normal();
    if (fontInfo.m_bBold && fontInfo.m_bItalic) {
        fontStyle = SkFontStyle::BoldItalic();
    }
    else if (fontInfo.m_bBold) {
        fontStyle = SkFontStyle::Bold();
    }
    else if (fontInfo.m_bItalic) {
        fontStyle = SkFontStyle::Italic();
    }
    sk_sp<SkFontMgr> pSkFontMgr = m_impl->m_pSkFontMgr;
    ASSERT(pSkFontMgr != nullptr);
    if (pSkFontMgr == nullptr) {
        return nullptr;
    }

    //Font list to create (including the default font)
    std::vector<std::string> fontNameList;
    if (!fontInfo.m_fontName.empty() && HasFontName(fontInfo.m_fontName.c_str())) {
        fontNameList.push_back(fontInfo.m_fontName.c_str());
    }
    if (!m_impl->m_defaultFontName.empty() && (m_impl->m_defaultFontName != fontInfo.m_fontName) && HasFontName(m_impl->m_defaultFontName)) {
        fontNameList.push_back(m_impl->m_defaultFontName);
    }

    sk_sp<SkTypeface> spTypeface;
    for (const std::string& inFontName : fontNameList) {
        //Prefer checking whether externally loaded fonts satisfy the requirement; if no match, create from system fonts
        spTypeface = m_impl->m_fontFileMgr.MakeTypeface(inFontName.c_str(), fontStyle);
        if (spTypeface != nullptr) {
            break;
        }

        //Use the FontMgr interface to create the font
        std::string fontName = StringConvert::TToUTF8(inFontName);
        ASSERT(!fontName.empty());
        if (fontName.empty()) {
            continue;
        }
        sk_sp<SkFontStyleSet> skFontStyleSet;
        auto iter = m_impl->m_fontStyleSetMap.find(fontName.c_str());
        if (iter != m_impl->m_fontStyleSetMap.end()) {
            skFontStyleSet = iter->second;
        }
        if (skFontStyleSet == nullptr) {
            skFontStyleSet = pSkFontMgr->matchFamily(fontName.c_str());
            if (skFontStyleSet != nullptr) {
                m_impl->m_fontStyleSetMap[fontName] = skFontStyleSet;
            }
        }
        if (skFontStyleSet != nullptr) {
            spTypeface = skFontStyleSet->matchStyle(fontStyle);
        }
        if (spTypeface != nullptr) {
            break;
        }
    }

    if (spTypeface == nullptr) {
        //Use the system default font (but correctness is not guaranteed; for example on Windows the font created by this interface cannot display Chinese)
        spTypeface = pSkFontMgr->legacyMakeTypeface(nullptr, fontStyle);
    }
    ASSERT(spTypeface != nullptr);
    if (spTypeface == nullptr) {
        return nullptr;
    }
    SkFont* skFont = new SkFont();
    skFont->setTypeface(spTypeface);
    skFont->setSize(SkIntToScalar(std::abs(fontInfo.m_fontSize)));
    skFont->setEdging(SkFont::Edging::kSubpixelAntiAlias);
    skFont->setSubpixel(true);
    return skFont;
}

void FontMgr_Skia::DeleteSkFont(SkFont* pSkFont)
{
    if (pSkFont != nullptr) {
        delete pSkFont;
    }
}

void* FontMgr_Skia::GetSkiaFontMgrPtr() const
{
    return &(m_impl->m_pSkFontMgr);
}

void FontMgr_Skia::SetFallbackFontMgr(IFallbackFontMgr* pFallbackFontMgr)
{
    m_impl->m_pFallbackFontMgr = pFallbackFontMgr;
}

IFallbackFontMgr* FontMgr_Skia::GetFallbackFontMgr() const
{
    return m_impl->m_pFallbackFontMgr;
}

} // namespace ui
