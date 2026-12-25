#ifndef UI_CORE_THEME_MANAGER_H_
#define UI_CORE_THEME_MANAGER_H_

#include "dui/Utils/FilePath.h"
#include <string>

namespace ui
{
enum class ThemeStyle
{
    kUnknown,
    kBase,
    kLight,
    kDark
};

enum class ThemeType
{
    kUnknown,
    kColor,
    kIcon,
    kCombined
};

/** Minimal theme manager for the DUI fork (theme subsystem removed). */
class ThemeManager
{
public:
    const FilePath& GetThemeRootPath() const { static FilePath path; return path; }
    const std::string& GetGlobalXmlFileName() const { static std::string name; return name; }
    ThemeStyle GetCurrentThemeStyle() const { return ThemeStyle::kLight; }
    ThemeType GetThemeTypeValue(const std::string&) const { return ThemeType::kColor; }
    ThemeStyle GetThemeStyleValue(const std::string&) const { return ThemeStyle::kLight; }
    bool IsResFileExists(const FilePath&, const FilePath&) const { return false; }
    bool GetResFile(const FilePath&, const FilePath&, FilePath&, std::vector<uint8_t>&) const { return false; }

};
}

#endif // UI_CORE_THEME_MANAGER_H_
