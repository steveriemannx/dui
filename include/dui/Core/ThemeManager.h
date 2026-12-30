#ifndef UI_CORE_THEME_MANAGER_H_
#define UI_CORE_THEME_MANAGER_H_

#include "dui/Utils/FilePath.h"
#include "dui/Core/Callback.h"

namespace ui
{
/** Theme style
*/
enum class ThemeStyle
{
    kUnknown,  // Unknown theme
    kBase,     // Base theme
    kLight,    // Light theme
    kDark      // Dark theme
};

/** Theme type
*/
enum class ThemeType
{
    kUnknown,  // Unknown theme
    kColor,    // Color theme
    kIcon,     // Icon theme
    kCombined  // Combined theme (color + icon)
};

/** Theme metadata
*/
struct ThemeInfo
{
    /** Theme display name
    */
    std::string m_themeName;

    /** Theme color style
    */
    ThemeStyle m_themeStyle;

    /** Theme type
    */
    ThemeType m_themeType;

    /** Theme resource path
    */
    FilePath m_themePath;

    /** Whether it is the default theme
    */
    bool m_bDefaultTheme;

    /** Whether it is the selected theme
    */
    bool m_bSelectedTheme;
};

/** Theme change callback function
*/
typedef std::function<void(const ThemeInfo& themeInfo)> ThemeChangedCallback;

/** Theme manager
*/
class DUI_API ThemeManager
{
public:
    ThemeManager();

public:
    /** Initializes the theme manager
    * @param [in] themeRootFullPath Root path of the theme resources
    *                           When using a zip file, this is a relative path, e.g. resources/themes
    *                           When using local files, this is an absolute path, e.g. <absolute path of program directory>/resources/themes
    * @param [in] defaultThemePath Default resource path of the theme
    * @param [in] globalXmlFileName File name of the global resource description XML file; default: "global.xml"
    */
    bool InitTheme(const FilePath& themeRootFullPath,
                   const FilePath& defaultThemePath,
                   const std::string& globalXmlFileName);

    /** Gets the root directory of theme resources: returns an absolute path
    */
    const FilePath& GetThemeRootPath() const;

    /** Gets the default resource path; example return value: "default"
    */
    const FilePath& GetDefaultThemePath() const;

    /** Gets the default resource path; example return value: global.xml
    */
    const std::string& GetGlobalXmlFileName() const;

public:
    /** Sets a theme change callback (used by UI controls to refresh)
    * @param [in] callback Theme change callback function
    * @param [in] callbackId Callback ID, used to remove the callback
    */
    void AddThemeChangeCallback(ThemeChangedCallback callback, size_t callbackId = 0);

    /** Removes a theme change callback
    * @param [in] callback Theme change callback function
    * @param [in] callbackId Callback ID, used to remove the callback
    */
    void RemoveThemeChangeCallback(ThemeChangedCallback callback, size_t callbackId = 0);

    /** Gets the theme resource info list (retrieved themes, excluding the default theme)
    * @param [in] themePathList List of theme paths to retrieve (e.g. "color_dark"); if empty, retrieves all available themes under the theme root directory
    * @param [out] themeInfoList Returns the list of all theme resource information
    */
    bool GetAllThemes(const std::vector<FilePath>& themePathList,
                      std::vector<ThemeInfo>& themeInfoList) const;

    /** Switches the color theme (takes effect immediately); the theme type should be Color or Combined
    * @param [in] themePath Path of the theme resources, e.g. "color_light" for the default light theme and "color_dark" for the default dark theme
    */
    bool SwitchColorTheme(const FilePath& themePath);

    /** Switches the icon theme (takes effect immediately); the theme type should be Icon or Combined
    * @param [in] themePath Path of the theme resources; see the corresponding parameter of SwitchColorTheme for the format
    */
    bool SwitchIconTheme(const FilePath& themePath);

    /** Whether a theme switch is currently in progress
    */
    bool IsSwitchingTheme() const;

public:
    /** Gets the color style of the current theme
    */
    ThemeStyle GetCurrentThemeStyle() const;

    /** Current default theme information
    */
    const ThemeInfo& GetDefaultThemeInfo() const;

    /** Gets the currently selected color theme information
    */
    const ThemeInfo& GetCurrentColorThemeInfo() const;

    /** Gets the currently selected icon theme information
    */
    const ThemeInfo& GetCurrentIconThemeInfo() const;

public:
    /** Gets the resource file path or data (returns file data when using a zip resource archive)
    * @param [in] resFilePath Resource file path (configured path)
    * @param [in] windowResPath Window resource subdirectory, used to look up resources when no file path is specified
    * @param [out] resFileFullPath Returns the full file path of the resource
    * @param [out] resFileData Returns the resource file data
    */
    bool GetResFile(const FilePath& resFilePath,
                    const FilePath& windowResPath,
                    FilePath& resFileFullPath,
                    std::vector<uint8_t>& resFileData) const;

    /** Determines whether the resource file exists
    * @param [in] resFilePath File path of the resource (configured path)
    * @param [in] windowResPath Window resource subdirectory, used to look up resources when no file path is specified
    */
    bool IsResFileExists(const FilePath& resFilePath, const FilePath& windowResPath) const;

    /** Returns the corresponding resource path according to the resource loading mode
     * @param [in] windowResPath Relative resource directory of the window, e.g. "controls\\"
     * @param [in] windowXmlPath Relative directory where the window XML resides, e.g. "controls\\menu\\"
     * @param [in] resPath Resource file path, e.g. "public/button/btn_wnd_gray_min_hovered.png"
     * @param [out] bLocalPath Returns true if the file is a local path, false if it is a path inside the zip archive
     * @param [out] bResPath Returns true if the file is inside the program resource path, false if it is not
     * @return Returns the full available resource path; returns empty if the resource path does not exist
               Valid returned path formats are as follows:
              (1) If a ZIP archive is used, returns: "resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
              (2) If no ZIP archive is used, returns: "<program directory>\resources\themes\default\public\button\btn_wnd_gray_min_hovered.png"
     */
    FilePath FindExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath,
                                   const FilePath& resPath, bool& bLocalPath, bool& bResPath) const;

public:
    /** Determines whether a path is inside the public subdirectory
    */
    bool IsResInPublicPath(const FilePath& resPath) const;

    /** Gets the resource search paths
    * @param [in] windowResPath Resource path of the window, e.g. the window resource directory name is "basic" in the basic example
    * @param [out] resFileSearchPathList Returns the resource search paths, ordered by priority
    */
    void GetResFileSearchPath(const FilePath& windowResPath, std::vector<FilePath>& resFileSearchPathList) const;

    /** Gets the resource search paths
    * @param [in] windowResPath Resource path of the window, e.g. the window resource directory name is "controls" in the basic example
    * @param [in] windowXmlPath Relative directory where the window XML resides, e.g. "controls\\menu\\"
    * @param [in] bPublicFirst Searches the public directory first, with the window directory at lower priority
    * @param [out] resFileSearchPathList Returns the resource search paths, ordered by priority
    */
    void GetResFileSearchPathEx(const FilePath& windowResPath,
                                const FilePath& windowXmlPath,
                                bool bPublicFirst,
                                std::vector<FilePath>& resFileSearchPathList) const;

    /** Clears everything
    */
    void Clear();

public:
    /** Gets the theme path matching the system color scheme (dark theme or light theme)
    */
    FilePath GetSystemColorThemePath();

    /** Switches to the system color theme when the currently selected color theme is
    * one of the configured light/dark system theme paths (see SetLightColorPath and
    * SetDarkColorPath). Custom themes are left untouched.
    * @return Returns true when the current theme already matches the system appearance
    *         or the switch succeeded; false when no switch was applicable or it failed.
    */
    bool SyncWithSystemColorTheme();

    /** Sets the default light theme path; used only by GetSystemColorThemePath
     *  If not using the default value, this function must be called before GlobalManager::Startup for the startup theme color to follow the system
     */
    void SetLightColorPath(const std::string& lightColorPath);

    /** Sets the default dark theme path; used only by GetSystemColorThemePath
     *  If not using the default value, this function must be called before GlobalManager::Startup for the startup theme color to follow the system
     */
    void SetDarkColorPath(const std::string& darkColorPath);

public:
    /** Converts a string to a theme type
    */
    ThemeType GetThemeTypeValue(std::string themeType) const;

    /** Converts a string to a theme style
    */
    ThemeStyle GetThemeStyleValue(std::string themeStyle) const;

private:
    /** Checks whether the image file path exists
    * @param [in,out] imageFullPath Cleared if it does not exist, kept if it exists
    * @param [out] bLocalPath Returns true if the file is a local path, false if it is a path inside the zip archive
    */
    void CheckImagePath(FilePath& imageFullPath, bool& bLocalPath) const;

    /** Gets the resource file path or data (returns file data when using a zip resource archive)
    * @param [in] resFilePath File path of the resource (configured path)
    * @param [in] windowResPath Window resource subdirectory, used to look up resources when no file path is specified
    * @param [out] pResFileFullPath Returns the full file path of the resource
    * @param [out] pResFileData Returns the resource file data
    */
    bool GetResFileData(const FilePath& ResFilePath,
                        const FilePath& windowResPath,
                        FilePath* pResFileFullPath,
                        std::vector<uint8_t>* pResFileData) const;

    /** Switches the color theme or icon theme (takes effect immediately)
    * @param [in] themePath Path of the theme resources
    * @param [in] destThemeType Theme type
    */
    bool SwitchTheme(const FilePath& themePath, ThemeType destThemeType);

    /** Gets the subdirectories under the theme root directory in the local file system
    */
    bool GetLocalThemePathList(const FilePath& themeRootPath,
                               const std::vector<FilePath>& themePathList,
                               std::vector<FilePath>& localThemePathList) const;

    /** Gets the subdirectories under the theme root directory in the ZIP archive
    */
    bool GetZipThemePathList(const FilePath& themeRootPath,
                             const std::vector<FilePath>& themePathList,
                             std::vector<FilePath>& localThemePathList) const;

    /** Parses the theme information defined in XML
    */
    bool ParseXmlThemeInfo(const FilePath& configXmlFile,
                           const std::vector<uint8_t>& configXmlData,
                           const FilePath& themePath,
                           ThemeInfo& themeInfo) const;

    /** Checks the resource search paths to ensure the directories exist
    */
    void CheckResSearchPathList(std::vector<FilePath>& resFileSearchPathList) const;

private:
    /** Root directory of theme resources
     *  When using a zip file, this is a relative path, e.g. "resources/themes"
     *  When using local files, this is an absolute path, e.g. "<absolute path of program directory>/resources/themes"
     */
    FilePath m_themeRootPath;

    /** Default resource path, e.g. "default"
    */
    FilePath m_defaultThemePath;

    /** File name of the global resource description XML file; default: "global.xml"
    */
    std::string m_globalXmlFileName;

    // Callback associated data
    struct ThemeChangedEventData
    {
        ThemeChangedCallback m_callback;
        size_t m_callbackId;

        // Comparison operator
        bool operator == (const ThemeChangedEventData& r) const { return m_callbackId == r.m_callbackId; }
    };

    /** Theme change callback function
    */
    std::vector<ThemeChangedEventData> m_themeChangedCallbacks;

private:
    /** Current default theme information
    */
    ThemeInfo m_defaultThemeInfo;

    /** Currently selected color theme information
    */
    ThemeInfo m_colorThemeInfo;

    /** Currently selected icon theme information
    */
    ThemeInfo m_iconThemeInfo;

    /** Default light theme path
    */
    std::string m_lightColorPath;

    /** Default dark theme path
    */
    std::string m_darkColorPath;

    /** Whether a theme switch is currently in progress
    */
    bool m_bSwitchingTheme;
};

} // namespace ui

#endif // UI_CORE_THEME_MANAGER_H_
