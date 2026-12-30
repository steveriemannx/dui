#ifndef UI_CORE_THEME_GENERATOR_H_
#define UI_CORE_THEME_GENERATOR_H_

#include "dui/Core/ColorConverter.h"
#include <string>
#include <map>
#include <vector>

namespace ui
{

/** @struct ThemeColorConfig
 *  @brief Theme color configuration structure
 *  @details Stores all configuration information for a single color item, including name, value, type, category and other attributes
 */
struct ThemeColorConfig
{
    std::string name;           ///< Color name, e.g. "bg_window_main"
    std::string value;          ///< Color value in "#AARRGGBB" format
    std::string type;           ///< Color type, e.g. "bg_color", "border_color"
    std::string category;       ///< Color category, e.g. "bg_color", "text_color"
    std::string role;           ///< Color role description
    std::string derived_from;   ///< Derivation source; specifies which color this is derived from
    std::string adjust;         ///< Adjustment parameters, e.g. "lightness:-10,saturation:20"
    bool fixed;                 ///< Whether this is a fixed color; fixed colors are not modified by the theme generator
    bool support_accent;        ///< Whether accent color is supported
    std::string contrast_bg;    ///< Background color name used for contrast checking
    std::string comment_cn;     ///< Chinese comment
    std::string comment_en;     ///< English comment
    int node_order;             ///< Node order index (used to keep output order consistent with input)

    std::string m_baseName;     ///< Base name of the color name, e.g. the base name of "bg_btn_disabled" is "bg_btn"
    std::string m_state;        ///< State name of the color name, e.g. the state name of "bg_btn_disabled" is "disabled"
};

/** @struct ThemeMetaInfo
 *  @brief Theme metadata structure
 *  @details Stores basic metadata about the theme
 */
struct ThemeMetaInfo
{
    std::map<std::string, std::string> properties;  ///< Metadata attribute key-value pairs
};

/** @class ThemeGenerator
 *  @brief Theme color generator
 *  @details Theme color generator based on the OKLCH color space, supporting:
 *          - Dynamically reading color configurations from input XML
 *          - Generating theme colors that meet WCAG 2.1 contrast standards
 *          - Supporting both Light and Dark modes
 *          - Automatically handling color state variants (hovered, pressed, selected, disabled)
 *          - Preserving the order and comments of the input XML in the output XML
 *          - Customising color algorithm parameters via the SetXXXParams family of functions
 */
class DUI_API ThemeGenerator
{
public:
    /** @brief Constructor */
    ThemeGenerator();

    /** @brief Destructor */
    ~ThemeGenerator();

    /** @brief Loads color configurations from an XML file
     *  @param inputXml Input XML file path
     *  @return Returns true on success, otherwise false
     *  @details Parses the XML file, extracts all ThemeColor node configurations, and saves the original XML content
     */
    bool LoadConfigFromXml(const std::string& inputXml);

    /** @brief Generates theme colors
     *  @param hue Hue value (0-360)
     *  @param base Base lightness value (0-1)
     *  @param isDark Whether this is a dark theme
     *  @return Generated theme XML string
     *  @details Generates a complete theme color configuration from the specified hue and lightness,
     *          modifying only color values while preserving the original XML format, order and comments
     */
    std::string GenerateTheme(double hue, double base, bool isDark);

public:
    // ==================== Color algorithm parameter setter functions ====================
    // Note: all L values (lightness) range from 0.0-1.0; C values (chroma) range from 0.0-0.4+
    //       The base parameter ranges from 0.0-1.0 and controls color vividness

    /** @brief Sets background color parameters (colored)
     *  @param bgLightL Light mode background lightness baseline (range: 0.0-1.0, typical: 0.97)
     *  @param bgDarkL Dark mode background lightness baseline (range: 0.0-1.0, typical: 0.17)
     *  @param bgBaseChroma Background base chroma factor (range: 0.0-2.0, typical: 1.5)
     *  @note Larger baseChroma makes the background more vivid; 1.0 is recommended when base=0.02 and 3.0 when base=1.0
     */
    void SetBgParams(double bgLightL, double bgDarkL, double bgBaseChroma);

    /** @brief Sets foreground color parameters
     *  @param fgLightL Light mode foreground lightness baseline (range: 0.0-1.0, typical: 0.22)
     *  @param fgDarkL Dark mode foreground lightness baseline (range: 0.0-1.0, typical: 0.92)
     *  @param fgBaseChroma Foreground base chroma factor (range: 0.0-1.0, typical: 0.15)
     *  @note Foreground chroma is usually lower than background chroma to ensure text readability
     */
    void SetFgParams(double fgLightL, double fgDarkL, double fgBaseChroma);

    /** @brief Sets Surface layer parameters
     *  @param surfaceLightOffset Surface offset in light mode (range: 0.0-0.2, typical: 0.025; darkens the surface)
     *  @param surfaceDarkOffset Surface offset in dark mode (range: 0.0-0.2, typical: 0.07; lightens the surface)
     *  @param surfaceBaseChroma Surface base chroma factor (range: 0.0-2.0, typical: 1.0)
     *  @note Surface is used as the background for cards, buttons and similar elements. In light mode, offset darkens the surface (decreases L),
     *       while in dark mode offset lightens the surface (increases L), creating visual hierarchy
     */
    void SetSurfaceParams(double surfaceLightOffset, double surfaceDarkOffset, double surfaceBaseChroma);

    /** @brief Sets Accent color parameters
     *  @param accentLightL Accent lightness in light mode (range: 0.0-1.0, typical: 0.6204)
     *  @param accentDarkL Accent lightness in dark mode (range: 0.0-1.0, typical: 0.68)
     *  @param accentC Chroma value (range: 0.0-0.4, typical: 0.195)
     *  @note Accent is the theme's emphasis color, used for key elements such as buttons and links
     */
    void SetAccentParams(double accentLightL, double accentDarkL, double accentC);

    // ==================== Color algorithm parameter getter functions ====================

    /** @brief Gets background color parameters
     *  @param bgLightL Outputs the light mode background lightness baseline
     *  @param bgDarkL Outputs the dark mode background lightness baseline
     *  @param bgBaseChroma Outputs the background base chroma factor
     */
    void GetBgParams(double& bgLightL, double& bgDarkL, double& bgBaseChroma) const;

    /** @brief Gets foreground color parameters
     *  @param fgLightL Outputs the light mode foreground lightness baseline
     *  @param fgDarkL Outputs the dark mode foreground lightness baseline
     *  @param fgBaseChroma Outputs the foreground base chroma factor
     */
    void GetFgParams(double& fgLightL, double& fgDarkL, double& fgBaseChroma) const;

    /** @brief Gets Surface layer parameters
     *  @param surfaceLightOffset Outputs the light mode Surface offset
     *  @param surfaceDarkOffset Outputs the dark mode Surface offset
     *  @param surfaceBaseChroma Outputs the Surface base chroma factor
     */
    void GetSurfaceParams(double& surfaceLightOffset, double& surfaceDarkOffset, double& surfaceBaseChroma) const;

    /** @brief Gets Accent color parameters
     *  @param accentLightL Outputs the light mode Accent lightness
     *  @param accentDarkL Outputs the dark mode Accent lightness
     *  @param accentC Outputs the Accent chroma value
     */
    void GetAccentParams(double& accentLightL, double& accentDarkL, double& accentC) const;

    // ==================== Colored / non-colored options ====================

    /** @brief Sets whether the background color is colored
     *  @param colored true=colored (apply hue), false=achromatic (grayscale)
     *  @note Default is true. When set to false, the background color degrades to grayscale
     */
    void SetBgColored(bool colored);

    /** @brief Gets whether the background color is colored */
    bool IsBgColored() const;

    /** @brief Sets whether the foreground color is colored
     *  @param colored true=colored (apply hue), false=achromatic (grayscale)
     *  @note Default is true. Keeping the foreground colored is usually recommended for better readability
     */
    void SetFgColored(bool colored);

    /** @brief Gets whether the foreground color is colored */
    bool IsFgColored() const;

    /** @brief Sets whether the Surface layer is colored
     *  @param colored true=colored (apply hue), false=achromatic (grayscale)
     *  @note Default is true
     */
    void SetSurfaceColored(bool colored);

    /** @brief Gets whether the Surface layer is colored */
    bool IsSurfaceColored() const;

    /** @brief Resets all parameters to defaults */
    void ResetParams();

public:
    /** @brief Gets the specified generated color
     *  @param colorName Color name
     *  @return ARGB color string, e.g. "#FF123456"
     */
    std::string GetGeneratedColor(const std::string& colorName) const;

    /** @brief Gets the loaded color configurations
     *  @return Color configuration map
     */
    std::map<std::string, ThemeColorConfig> GetLoadedConfigs() const { return m_loadedConfigs; }

private:

    /** @brief Gets the base background color for a hue
     *  @param hue Hue value (0-360)
     *  @param base Base lightness value (0-1)
     *  @param isDark Whether this is a dark theme
     *  @return ARGB string of the base background color
     */
    std::string GetBackgroundColor(double hue, double base, bool isDark);

    /** @brief Gets the foreground color (complementary to the background color)
     *  @param hue Hue value (0-360)
     *  @param base Base lightness value (0-1)
     *  @param isDark Whether this is a dark theme
     *  @return ARGB string of the foreground color
     */
    std::string GetForegroundColor(double hue, double base, bool isDark);

    /** @brief Gets the surface layer color
     *  @param hue Hue value (0-360)
     *  @param base Base lightness value (0-1)
     *  @param isDark Whether this is a dark theme
     *  @param surfaceLevel Surface level (0-3)
     *  @return ARGB string of the surface layer color
     *  @details Recursively adjusts color lightness by level: light themes darken per level, dark themes lighten per level
     */
    std::string GetSurfaceColor(double hue, double base, bool isDark, int surfaceLevel);

    /** @brief Gets the color for a state variant
     *  @param baseColor Base color
     *  @param state State type: "hovered", "pressed", "selected", "disabled"
     *  @param isDark Whether this is a dark theme
     *  @return ARGB string of the state variant color
     *  @details Adjusts lightness and saturation by state:
     *          - hovered: light mode darkens (+0.06L), dark mode lightens (-0.06L)
     *          - pressed: light mode darkens (+0.10L), dark mode lightens (-0.10L)
     *          - selected: light mode darkens (+0.09L), dark mode lightens (-0.09L)
     *          - disabled: reduces saturation and sets semi-transparency
     */
    std::string GetStateColor(const std::string& baseColor, const std::string& state, bool isDark) const;

    /** @brief Applies color adjustment parameters
     *  @param baseColor Base color
     *  @param adjustStr Adjustment parameter string, format: "lightness:10,saturation:-5,hue:30"
     *  @param originColor Original value of the base color in the input theme (used as the baseline for hue adjustment; may be empty)
     *  @return The adjusted color
     *  @details Supported adjustment types:
     *          - lightness: lightness adjustment (percentage)
     *          - saturation: saturation adjustment (percentage)
     *          - hue: hue adjustment (degrees)
     *          - alpha: opacity adjustment (absolute or relative value)
     */
    std::string ApplyAdjustments(const std::string& baseColor, const std::string& adjustStr,
                                 const std::string& originColor = std::string()) const;

    /** @brief Detects state markers in a color name
     *  @param colorName Color name
     *  @return pair<state, base name>
     *  @details Extracts the state suffix from a color name, e.g. "bg_btn_hovered" returns ("hovered", "bg_btn")
     */
    std::pair<std::string, std::string> DetectColorState(const std::string& colorName) const;

    /** @brief Generates the core theme color set
     *  @param hue Hue value (0-360)
     *  @param base Base lightness value (0-1)
     *  @param isDark Whether this is a dark theme
     *  @details Generates all core theme colors, including:
     *          - Background, foreground, and surface layer colors
     *          - Accent color and its foreground color
     *          - Link colors and their state variants
     *          - Neutral color gradient
     */
    void GenerateThemeColors(double hue, double base, bool isDark);

    /** @brief Ensures text color contrast against the background meets the requirement
     *  @param textColor Text color
     *  @param bgColor Background color
     *  @param minContrast Minimum contrast requirement, default 4.5 (WCAG AA)
     *  @return Adjusted text color
     *  @details If contrast is insufficient, iteratively adjusts the lightness component until the target contrast is reached
     */
    std::string EnsureContrast(const std::string& textColor, const std::string& bgColor, double minContrast = 4.5) const;

    /** @brief Generates theme colors
     *  @param isDark Whether this is a dark theme
     *  @return Generated theme XML string
     *  @details Generates a complete theme color configuration from the specified hue and lightness,
     *          modifying only color values while preserving the original XML format, order and comments
     */
    std::string GenerateThemeXml(bool isDark) const;

private:
    double m_hue;                                            ///< Current hue value (0-360)
    double m_base;                                           ///< Current base lightness (0.0-1.0, controls color vividness)
    bool m_isDark;                                           ///< Whether the current theme is dark
    std::map<std::string, std::string> m_generatedColors;    ///< Generated core color set
    std::map<std::string, ThemeColorConfig> m_loadedConfigs; ///< Color configurations loaded from XML
    std::string m_originalXmlContent;                        ///< Full original XML content
    ThemeMetaInfo m_themeMeta;                               ///< Theme metadata

    // ============================================================================
    // Color algorithm parameters (all L values range 0.0-1.0; ranges of Offset/C factors depend on the specific parameter)
    // ============================================================================

    // Background color parameters
    double m_bgLightL;          ///< Light mode background lightness baseline (range: 0.0-1.0, default: 0.97)
    double m_bgLightLScale;     ///< Coefficient of light mode background lightness variation with base (range: -2.0 to 0, default: -0.95)
    double m_bgDarkL;           ///< Dark mode background lightness baseline (range: 0.0-1.0, default: 0.17)
    double m_bgDarkLScale;      ///< Coefficient of dark mode background lightness variation with base (range: 0 to 2.0, default: 0.78)
    double m_bgBaseChroma;      ///< Background chroma factor (range: 0.0-3.0, default: 1.0)

    // Foreground color parameters
    double m_fgLightL;          ///< Light mode foreground lightness baseline (range: 0.0-1.0, default: 0.22)
    double m_fgLightLScale;     ///< Coefficient of light mode foreground lightness variation with base (range: 0 to 2.0, default: 0.72)
    double m_fgDarkL;           ///< Dark mode foreground lightness baseline (range: 0.0-1.0, default: 0.92)
    double m_fgDarkLScale;      ///< Coefficient of dark mode foreground lightness variation with base (range: -2.0 to 0, default: -0.75)
    double m_fgBaseChroma;      ///< Foreground chroma factor (range: 0.0-1.0, default: 0.15)

    // Surface layer parameters
    double m_surfaceLightOffset; ///< Light mode Surface offset (range: 0.0-0.2, default: 0.025, darkens the surface)
    double m_surfaceDarkOffset;  ///< Dark mode Surface offset (range: 0.0-0.2, default: 0.07, lightens the surface)
    double m_surfaceBaseChroma;  ///< Surface chroma factor (range: 0.0-3.0, default: 1.5)

    // Accent parameters
    double m_accentLightL;      ///< Light mode Accent lightness (range: 0.0-1.0, default: 0.6204)
    double m_accentDarkL;       ///< Dark mode Accent lightness (range: 0.0-1.0, default: 0.68)
    double m_accentC;           ///< Accent chroma (range: 0.0-0.4, default: 0.195)

    // Colored/achromatic options (all default to true, i.e. colored)
    bool m_bgColored;           ///< Whether background color is colored (true=colored, false=achromatic)
    bool m_fgColored;           ///< Whether foreground color is colored (true=colored, false=achromatic)
    bool m_surfaceColored;      ///< Whether Surface layer is colored (true=colored, false=achromatic)
};

}

#endif //UI_CORE_THEME_GENERATOR_H_
