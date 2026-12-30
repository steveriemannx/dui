#ifndef UI_CORE_MULTILANG_H_
#define UI_CORE_MULTILANG_H_

#include "dui/Utils/FilePath.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace ui 
{

/** Multi-language support
 *
 * Escape rules for language file values (single-pass parsing; other escape sequences are preserved as-is):
 *  "\\" represents a single backslash: when displaying Windows paths, backslashes in the path must be doubled, for example "C:\\Program Files\\dui";
 *  "\r" represents a carriage return, "\n" represents a newline, and "\s" represents a space (leading and trailing spaces in strings are trimmed; use "\s" when spaces are needed).
 */
class DUI_API LangManager
{
public:
    LangManager();
    ~LangManager();
    LangManager(const LangManager&) = delete;
    LangManager& operator = (const LangManager&) = delete;

public:
    /** Load all language mapping tables from a local file
     * @param[in] strFilePath The full path of the language file
     */
    bool LoadStringTable(const FilePath& strFilePath);

    /** Load all language mapping tables from memory
     * @param[in] fileData The data of the language mapping table to load
     */
    bool LoadStringTable(const std::vector<uint8_t>& fileData);

    /** Clear the multi-language resources
    */
    void ClearStringTable();

public:
    /** Get the string of the specified language by ID
     * @param[in] id The ID of the specified string
     * @return Returns the language string corresponding to the ID
     */
    std::string GetStringViaID(const std::string& id);

    /** Compatibility alias for GetStringViaID() (new upstream name). */
    std::string GetStringByID(const std::string& id) { return GetStringViaID(id); }

    /** Returns true if a string with this ID exists in the current language table. */
    bool HasStringByID(const std::string& id) const;

private:
    /** Analyze the content of the language mapping table
     * @param[in] list The list of mapping table content read out
     */
    bool AnalyzeStringTable(const std::vector<std::string>& list);

private:
    /** Mapping table of the string ID and its value
    */
    std::unordered_map<std::string, std::string> m_stringTable;
};

}
#endif //UI_CORE_MULTILANG_H_
