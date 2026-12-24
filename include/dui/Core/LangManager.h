#ifndef UI_CORE_MULTILANG_H_
#define UI_CORE_MULTILANG_H_

#include "dui/Utils/FilePath.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace ui 
{

/** 多语言的支持
 *
 * 语言文件取值的转义规则（单次扫描解析，其他转义序列保持原样）：
 *  "\\" 表示一个反斜杠：显示Windows路径时，路径中的反斜杠需要双写，例如"C:\\Program Files\\dui"；
 *  "\r" 表示回车符、"\n" 表示换行符、"\s" 表示空格（字符串两端的空格会被裁剪，需要空格时使用"\s"）。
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
