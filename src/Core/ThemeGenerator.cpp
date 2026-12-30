#include "dui/Core/ThemeGenerator.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/FilePath.h"

#include "third_party/xml/pugixml.hpp"

#include <sstream>
#include <iomanip>
#include <functional>
#include <set>
#include <vector>

namespace ui
{

ThemeGenerator::ThemeGenerator()
    : m_hue(143.24)
    , m_base(0.0143)
    , m_isDark(false)
    // Background color parameters
    , m_bgLightL(0.97)
    , m_bgLightLScale(-0.95)
    , m_bgDarkL(0.17)
    , m_bgDarkLScale(0.78)
    , m_bgBaseChroma(1.0)
    // Foreground color parameters
    , m_fgLightL(0.22)
    , m_fgLightLScale(0.72)
    , m_fgDarkL(0.92)
    , m_fgDarkLScale(-0.75)
    , m_fgBaseChroma(0.15)
    // Surface layer parameters
    , m_surfaceLightOffset(0.025)
    , m_surfaceDarkOffset(0.07)
    , m_surfaceBaseChroma(1.0)
    // Accent parameters
    , m_accentLightL(0.6204)
    , m_accentDarkL(0.68)
    , m_accentC(0.195)
    // Chromatic color options (all true by default)
    , m_bgColored(true)
    , m_fgColored(true)
    , m_surfaceColored(true)
{
}

ThemeGenerator::~ThemeGenerator()
{
}

void ThemeGenerator::SetBgParams(double bgLightL, double bgDarkL, double bgBaseChroma)
{
    m_bgLightL = bgLightL;
    m_bgDarkL = bgDarkL;
    m_bgBaseChroma = bgBaseChroma;
}

void ThemeGenerator::SetFgParams(double fgLightL, double fgDarkL, double fgBaseChroma)
{
    m_fgLightL = fgLightL;
    m_fgDarkL = fgDarkL;
    m_fgBaseChroma = fgBaseChroma;
}

void ThemeGenerator::SetSurfaceParams(double surfaceLightOffset, double surfaceDarkOffset, double surfaceBaseChroma)
{
    m_surfaceLightOffset = surfaceLightOffset;
    m_surfaceDarkOffset = surfaceDarkOffset;
    m_surfaceBaseChroma = surfaceBaseChroma;
}

void ThemeGenerator::SetAccentParams(double accentLightL, double accentDarkL, double accentC)
{
    m_accentLightL = accentLightL;
    m_accentDarkL = accentDarkL;
    m_accentC = accentC;
}

void ThemeGenerator::GetBgParams(double& bgLightL, double& bgDarkL, double& bgBaseChroma) const
{
    bgLightL = m_bgLightL;
    bgDarkL = m_bgDarkL;
    bgBaseChroma = m_bgBaseChroma;
}

void ThemeGenerator::GetFgParams(double& fgLightL, double& fgDarkL, double& fgBaseChroma) const
{
    fgLightL = m_fgLightL;
    fgDarkL = m_fgDarkL;
    fgBaseChroma = m_fgBaseChroma;
}

void ThemeGenerator::GetSurfaceParams(double& surfaceLightOffset, double& surfaceDarkOffset, double& surfaceBaseChroma) const
{
    surfaceLightOffset = m_surfaceLightOffset;
    surfaceDarkOffset = m_surfaceDarkOffset;
    surfaceBaseChroma = m_surfaceBaseChroma;
}

void ThemeGenerator::GetAccentParams(double& accentLightL, double& accentDarkL, double& accentC) const
{
    accentLightL = m_accentLightL;
    accentDarkL = m_accentDarkL;
    accentC = m_accentC;
}

void ThemeGenerator::SetBgColored(bool colored)
{
    m_bgColored = colored;
}

bool ThemeGenerator::IsBgColored() const
{
    return m_bgColored;
}

void ThemeGenerator::SetFgColored(bool colored)
{
    m_fgColored = colored;
}

bool ThemeGenerator::IsFgColored() const
{
    return m_fgColored;
}

void ThemeGenerator::SetSurfaceColored(bool colored)
{
    m_surfaceColored = colored;
}

bool ThemeGenerator::IsSurfaceColored() const
{
    return m_surfaceColored;
}

void ThemeGenerator::ResetParams()
{
    // Reset all parameters to defaults
    SetBgParams(0.97, 0.17, 1.0);
    SetFgParams(0.22, 0.92, 0.15);
    SetSurfaceParams(0.025, 0.07, 1.0);
    SetAccentParams(0.6204, 0.68, 0.195);
    // Reset chromatic color options to defaults
    m_bgColored = true;
    m_fgColored = true;
    m_surfaceColored = true;
}

std::string ThemeGenerator::GetBackgroundColor(double hue, double base, bool isDark)
{
    // Compute the background color from member variables
    double baseChroma = m_bgColored ? (base * m_bgBaseChroma) : 0.0;
    // Actual hue used; for achromatic colors the hue does not affect the result
    double effectiveHue = m_bgColored ? hue : 0.0;

    double bgL;
    if (isDark) {
        bgL = m_bgDarkL + base * m_bgDarkLScale;
    }
    else {
        bgL = m_bgLightL + base * m_bgLightLScale;
    }

    return ColorConverter::OKLCHToARGB(bgL, baseChroma, effectiveHue, 255);
}

std::string ThemeGenerator::GetForegroundColor(double hue, double base, bool isDark)
{
    // Compute the foreground color from member variables
    double fgChroma = m_fgColored ? (base * m_fgBaseChroma) : 0.0;
    double effectiveHue = m_fgColored ? hue : 0.0;

    double fgL;
    if (isDark) {
        fgL = m_fgDarkL + base * m_fgDarkLScale;
    }
    else {
        fgL = m_fgLightL + base * m_fgLightLScale;
    }

    return ColorConverter::OKLCHToARGB(fgL, fgChroma, effectiveHue, 255);
}

std::string ThemeGenerator::GetSurfaceColor(double hue, double base, bool isDark, int surfaceLevel)
{
    // Compute the Surface color from member variables
    double surfaceChroma = m_surfaceColored ? (base * m_surfaceBaseChroma) : 0.0;
    double effectiveHue = m_surfaceColored ? hue : 0.0;

    double bgL;
    if (isDark) {
        bgL = m_bgDarkL + base * m_bgDarkLScale;
    }
    else {
        bgL = m_bgLightL + base * m_bgLightLScale;
    }

    // Light mode: negative offset; surface colors get darker as the level increases
    // Dark mode: positive offset; surface colors get lighter as the level increases
    double offset = isDark ? m_surfaceDarkOffset : -m_surfaceLightOffset;
    double sfL = bgL + offset * surfaceLevel;

    return ColorConverter::OKLCHToARGB(sfL, surfaceChroma, effectiveHue, 255);
}

std::string ThemeGenerator::GetStateColor(const std::string& baseColor, const std::string& state, bool isDark) const
{
    if (baseColor.empty()) {
        return baseColor;
    }

    uint8_t alpha, r, g, b;
    if (!ColorConverter::ParseHexColor(baseColor, alpha, r, g, b)) {
        return baseColor;
    }

    double L, C, H;
    if (!ColorConverter::RGBToOKLCH(r, g, b, L, C, H)) {
        return baseColor;
    }

    if (state == "hovered") {
        if (!isDark) {
            L = std::max(0.0, std::min(1.0, L - 0.06));
        }
        else {
            L = std::max(0.0, std::min(1.0, L + 0.06));
        }
    }
    else if (state == "pressed") {
        if (!isDark) {
            L = std::max(0.0, std::min(1.0, L - 0.10));
        }
        else {
            L = std::max(0.0, std::min(1.0, L + 0.10));
        }
    }
    else if (state == "selected") {
        if (!isDark) {
            L = std::max(0.0, std::min(1.0, L - 0.09));
        }
        else {
            L = std::max(0.0, std::min(1.0, L + 0.09));
        }
    }
    else if ((state == "disabled") || (state == "prompt")) {
        if (!isDark) {
            L = std::max(0.0, std::min(1.0, L + 0.05));
            C = std::max(0.0, C - 0.4);
        }
        else {
            L = std::max(0.0, std::min(1.0, L - 0.05));
            C = std::max(0.0, C - 0.2);
        }
    }
    else if (state == "focused") {
        //Accent color
        return GetGeneratedColor("--accent");
    }
    else {
        return baseColor;
    }

    return ColorConverter::OKLCHToARGB(L, C, H, alpha);
}

std::string ThemeGenerator::ApplyAdjustments(const std::string& baseColor, const std::string& adjustStr,
                                             const std::string& originColor) const
{
    // Return the original color directly if the color is invalid or the formula is empty
    if (baseColor.empty() || adjustStr.empty()) {
        return baseColor;
    }

    // Parse ARGB format
    uint8_t alpha, r, g, b;
    if (!ColorConverter::ParseHexColor(baseColor, alpha, r, g, b)) {
        return baseColor;
    }

    // Parse alpha into the 0~1 range
    double currentAlpha = alpha / 255.0;

    // Convert RGB to HSL (note: uses HSL rather than OKLCH, consistent with the JS algorithm)
    double h, s, l;
    ColorConverter::RGBToHSL(r, g, b, h, s, l);

    // Determine the baseline for hue adjustment:
    // Derivation formulas are written based on the input theme; if the base color in the input theme is achromatic (such as a grayscale color),
    // the hue adjustment in the formula effectively means "absolute hue"; otherwise reusing it on a colored theme produces the wrong hue.
    double hueBase = h;
    if (!originColor.empty()) {
        uint8_t originAlpha, originR, originG, originB;
        double originH, originS, originL;
        if (ColorConverter::ParseHexColor(originColor, originAlpha, originR, originG, originB)) {
            ColorConverter::RGBToHSL(originR, originG, originB, originH, originS, originL);
            if (originS < 0.02) {
                hueBase = originH;
            }
        }
    }

    // Current RGB values (used for the invert operation)
    uint8_t currentR = r, currentG = g, currentB = b;

    // Parse the formula, splitting by commas into multiple operations
    std::istringstream adjustStream(adjustStr);
    std::string adjustment;
    while (std::getline(adjustStream, adjustment, ',')) {
        // Trim leading and trailing whitespace
        size_t start = adjustment.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        size_t end = adjustment.find_last_not_of(" \t");
        adjustment = adjustment.substr(start, end - start + 1);

        if (adjustment.empty()) continue;

        // Parse the property name (lightness / saturation / hue / alpha / invert)
        // and operator (+ / - / * / =) and percentage value
        char op = '+';
        std::string property;
        std::string valueStr;

        size_t colonPos = adjustment.find(':');
        if (colonPos != std::string::npos) {
            // Format: "property:opvalue" or "property: value"
            property = adjustment.substr(0, colonPos);
            valueStr = adjustment.substr(colonPos + 1);

            // Trim whitespace around the property name
            size_t pStart = property.find_first_not_of(" \t");
            size_t pEnd = property.find_last_not_of(" \t");
            if (pStart != std::string::npos) {
                property = property.substr(pStart, pEnd - pStart + 1);
            }

            // Trim whitespace around the value
            size_t vStart = valueStr.find_first_not_of(" \t");
            size_t vEnd = valueStr.find_last_not_of(" \t");
            if (vStart != std::string::npos) {
                valueStr = valueStr.substr(vStart, vEnd - vStart + 1);
            }

            // Extract the operator
            if (!valueStr.empty()) {
                op = valueStr[0];
                if (op == '+' || op == '-' || op == '*' || op == '=') {
                    valueStr = valueStr.substr(1);
                    // Trim whitespace before the value
                    size_t vvStart = valueStr.find_first_not_of(" \t");
                    if (vvStart != std::string::npos) {
                        valueStr = valueStr.substr(vvStart);
                    }
                }
            }
        }
        else {
            // No colon; may be a valueless property such as "invert"
            property = adjustment;
        }

        if (property.empty()) continue;

        // invert is a parameterless operation that directly inverts the three RGB channels
        if (property == "invert") {
            currentR = 255 - currentR;
            currentG = 255 - currentG;
            currentB = 255 - currentB;
            // Recompute HSL
            ColorConverter::RGBToHSL(currentR, currentG, currentB, h, s, l);
            continue;
        }

        // Other properties require a value
        double percent = 0.0;
        if (!valueStr.empty()) {
            try {
                percent = std::stod(valueStr);
            }
            catch (...) {
                continue;
            }
        }

        // Normalize to the 0~1 range
        double delta = percent / 100.0;

        // Apply the operation (+ - * =)
        if (property == "lightness") {
            // Lightness: 0~100% → internal 0~1
            double newValue = l;
            switch (op) {
                case '+': newValue = l + delta; break;
                case '-': newValue = l - delta; break;
                case '*': newValue = l * delta; break;
                case '=': newValue = delta; break;
            }
            l = std::max(0.0, std::min(1.0, newValue));
        }
        else if (property == "saturation") {
            // Saturation: 0~100% → internal 0~1
            double newValue = s;
            switch (op) {
                case '+': newValue = s + delta; break;
                case '-': newValue = s - delta; break;
                case '*': newValue = s * delta; break;
                case '=': newValue = delta; break;
            }
            s = std::max(0.0, std::min(1.0, newValue));
        }
        else if (property == "alpha") {
            // Opacity: 0~100% → internal 0~1
            double newValue = currentAlpha;
            switch (op) {
                case '+': newValue = currentAlpha + delta; break;
                case '-': newValue = currentAlpha - delta; break;
                case '*': newValue = currentAlpha * delta; break;
                case '=': newValue = delta; break;
            }
            currentAlpha = std::max(0.0, std::min(1.0, newValue));
        }
        else if (property == "hue") {
            // Hue: 0~100% → internal 0~360
            // Formula 0~100% → internally mapped to 0~360° (relative to the input theme base color's hue)
            double hueNormalized = hueBase / 360.0;
            double newValue = hueNormalized;
            switch (op) {
                case '+': newValue = hueNormalized + delta; break;
                case '-': newValue = hueNormalized - delta; break;
                case '*': newValue = hueNormalized * delta; break;
                case '=': newValue = delta; break;
            }
            // Force clamp to [0, 1)
            newValue = std::max(0.0, std::min(0.999999, newValue));
            h = newValue * 360.0;
        }
    }

    // Convert back to RGB
    uint8_t finalR, finalG, finalB;
    ColorConverter::HSLToRGB(h, s, l, finalR, finalG, finalB);

    // Clamp Alpha to 0~1 (corresponding to 0~255)
    currentAlpha = std::max(0.0, std::min(1.0, currentAlpha));
    uint8_t finalAlpha = static_cast<uint8_t>(std::round(currentAlpha * 255.0));

    return ColorConverter::RGBToHex(finalAlpha, finalR, finalG, finalB);
}

std::pair<std::string, std::string> ThemeGenerator::DetectColorState(const std::string& colorName) const
{
    //Note: order matters; longer suffixes must come before their prefixes (for example, "_hovered" before "_hover")
    std::vector<std::string> states = {"_default", "_normal", "_disabled", "_pressed", "_hovered",
                                      "_selected", "_prompt", "_focused", "_inactive", "_hover"};
    for (const auto& state : states) {
        size_t pos = colorName.rfind(state);
        if (pos != std::string::npos) {
            std::string baseName = colorName.substr(0, pos);
            std::string actualState = state.substr(1);
            return std::make_pair(actualState, baseName);
        }
    }
    return std::make_pair("", colorName);
}

std::string ThemeGenerator::EnsureContrast(const std::string& textColor, const std::string& bgColor, double minContrast) const
{
    uint8_t alpha, r, g, b;
    if (!ColorConverter::ParseHexColor(textColor, alpha, r, g, b)) {
        return textColor;
    }

    double L, C, H;
    if (!ColorConverter::RGBToOKLCH(r, g, b, L, C, H)) {
        return textColor;
    }

    uint8_t bgAlpha, bgR, bgG, bgB;
    if (!ColorConverter::ParseHexColor(bgColor, bgAlpha, bgR, bgG, bgB)) {
        return textColor;
    }

    double bgLuminance = ColorConverter::GetRelativeLuminance(bgR, bgG, bgB);

    double contrast = ColorConverter::CalculateContrastRatio(textColor, bgColor);
    if (contrast < 0.01) {
        return textColor;
    }

    if (contrast >= minContrast) {
        return textColor;
    }

    // Determine the adjustment direction from background luminance:
    // Light background (bgLuminance > 0.5): make text darker (decrease L)
    // Dark background (bgLuminance <= 0.5): make text lighter (increase L)
    const bool bgIsLight = (bgLuminance > 0.5);
    const double LStep = bgIsLight ? -0.05 : 0.05;

    const int maxIterations = 50;
    int iteration = 0;

    while (iteration < maxIterations) {
        // Adjust the L value
        L = L + LStep;

        // Clamp to the [0, 1] range
        if (L < 0.0) L = 0.0;
        if (L > 1.0) L = 1.0;

        // Stop iterating if the extreme value in the target direction has already been reached
        if (bgIsLight && L <= 0.0) break;
        if (!bgIsLight && L >= 1.0) break;

        std::string testColor = ColorConverter::OKLCHToARGB(L, C, H, alpha);
        contrast = ColorConverter::CalculateContrastRatio(testColor, bgColor);

        if (contrast >= minContrast) {
            return testColor;
        }

        // Stop if no further adjustment is possible (limit reached)
        if ((bgIsLight && L <= 0.0) || (!bgIsLight && L >= 1.0)) {
            break;
        }

        iteration++;
    }

    std::string finalColor = ColorConverter::OKLCHToARGB(L, C, H, alpha);
    return finalColor;
}

void ThemeGenerator::GenerateThemeColors(double hue, double base, bool isDark)
{
    m_hue = hue;
    m_base = base;
    m_isDark = isDark;
    m_generatedColors.clear();

    // =========================================================================
    // Core color computation
    // =========================================================================
    // Follows the "UI Theme Color Generation Specification":
    //   1) The theme uses 7 background color levels; light theme runs from lightest (#FFFFFF) to darkest (#D6D9DD) [opposite for dark theme]
    //   2) Smaller numbers mean lighter colors; larger numbers mean darker colors
    //   3) All controls/areas within the same level use exactly the same background color
    //   4) Edit boxes are lightest, title bars are darkest
    //   5) Dark themes use the same levels with the depth direction reversed (larger numbers are lighter)
    // =========================================================================

    // Surface layer (7 background color levels)
    // Light mode: larger level means darker; dark mode: larger level means lighter
    std::string surface1 = GetSurfaceColor(hue, base, isDark, -3); //Lighter than the window color
    std::string surface2 = GetSurfaceColor(hue, base, isDark, -1); //Lighter than the window color
    std::string surface3 = GetBackgroundColor(hue, base, isDark);  //Window background, the standard color
    std::string surface4 = GetSurfaceColor(hue, base, isDark, 1);
    std::string surface5 = GetSurfaceColor(hue, base, isDark, 2);
    std::string surface6 = GetSurfaceColor(hue, base, isDark, 3);
    std::string surface7 = GetSurfaceColor(hue, base, isDark, 4);

    // Level 3 (main window/dialog client area background, Tab page content area)
    std::string windowBg = surface3;

    // Foreground color: text color contrasting with the darkest background color
    std::string foregroundColor = GetForegroundColor(hue, base, isDark);

    // Accent color: used for key elements such as buttons and links
    double accentL = isDark ? m_accentDarkL : m_accentLightL;
    std::string accentColor = ColorConverter::OKLCHToARGB(accentL, m_accentC, hue, 255);

    // Accent foreground: near white in light mode, near black in dark mode
    double accentFgL = isDark ? 0.14 : 0.99;
    std::string accentForeground = ColorConverter::OKLCHToARGB(accentFgL, 0, hue, 255);

    // =========================================================================
    // Write colors into m_generatedColors
    // =========================================================================

    // 7 background color levels
    m_generatedColors["--surface_1"] = surface1;
    m_generatedColors["--surface_2"] = surface2;
    m_generatedColors["--surface_3"] = surface3;
    m_generatedColors["--surface_4"] = surface4;
    m_generatedColors["--surface_5"] = surface5;
    m_generatedColors["--surface_6"] = surface6;
    m_generatedColors["--surface_7"] = surface7;
    m_generatedColors["--background"] = windowBg;                //Window background color
    m_generatedColors["--foreground"] = foregroundColor;         //Window foreground color
    m_generatedColors["--accent"] = accentColor;                 //Accent color
    m_generatedColors["--accent_foreground"] = accentForeground; //Accent foreground color
    m_generatedColors["--success"] = ColorConverter::OKLCHToARGB(0.65, 0.16, 152, 255);  // Success color
    m_generatedColors["--warning"] = ColorConverter::OKLCHToARGB(0.68, 0.18, 80, 255);   // Warning color
    m_generatedColors["--error"] = ColorConverter::OKLCHToARGB(0.65, 0.18, 25, 255);     // Failure/error/danger color

    // =========================================================================
    // Base colors (basic_color)
    // Fixed colors remain unchanged; derived colors are handled by the derivation step; remaining chromatic base colors in the target theme and input
    // theme modes that differ have their lightness migrated; otherwise colors derived from base colors stay at the input theme's lightness.
    // Neutral colors (grayscale) usually keep the same value in light/dark themes and are not adjusted.
    // =========================================================================
    //Collect colors referenced as base colors by other colors (only these colors need lightness migration with the theme mode)
    std::set<std::string> referencedBaseNames;
    for (const auto& pair : m_loadedConfigs) {
        if (!pair.second.derived_from.empty()) {
            referencedBaseNames.insert(pair.second.derived_from);
        }
    }
    const bool inputDark = (m_themeMeta.properties.find("theme_style") != m_themeMeta.properties.end()) &&
                           (m_themeMeta.properties.at("theme_style") == "dark");
    for (const auto& pair : m_loadedConfigs) {
        const ThemeColorConfig& attrs = pair.second;
        if ((attrs.category != "basic_color") || attrs.fixed || !attrs.derived_from.empty()) {
            continue;
        }
        std::string value = attrs.value;
        const bool isNeutral = attrs.role.find("neutral") != std::string::npos;
        if (!isNeutral && (isDark != inputDark) &&
            (referencedBaseNames.find(pair.first) != referencedBaseNames.end())) {
            uint8_t alpha = 255, r = 0, g = 0, b = 0;
            double L = 0.0, C = 0.0, H = 0.0;
            if (ColorConverter::ParseHexColor(value, alpha, r, g, b) &&
                ColorConverter::RGBToOKLCH(r, g, b, L, C, H)) {
                double newL = L;
                if (isDark) {
                    //Dark theme: increase the lightness of chromatic base colors
                    if (L < 0.72) {
                        newL = std::min(0.88, L + 0.10);
                    }
                }
                else {
                    //Light theme: decrease the lightness of chromatic base colors
                    if (L > 0.40) {
                        newL = std::max(0.30, L - 0.10);
                    }
                }
                if (newL != L) {
                    value = ColorConverter::OKLCHToARGB(newL, C, H, alpha);
                }
            }
        }
        m_generatedColors[pair.first] = value;
    }

    // =========================================================================
    // Filter colors to process (exclude base/derived/fixed colors)
    // =========================================================================
    std::map<std::string, ThemeColorConfig> generatedConfigs;
    for (const auto& pair : m_loadedConfigs) {
        const std::string& colorName = pair.first;
        const ThemeColorConfig& attrs = pair.second;
        if (attrs.fixed) {
            //Fixed attributes; no color generation needed
            continue;
        }
        if (attrs.category == "basic_color") {
            //Base colors; no color generation needed
            continue;
        }
        if (!attrs.derived_from.empty()) {
            //Colors inherited from other colors; no color generation needed
            continue;
        }
        if (!attrs.m_state.empty()) {
            //Stateful colors are generated by BaseName
            generatedConfigs[attrs.m_baseName] = attrs;
            if ((attrs.m_state == "normal") || (attrs.m_state == "default")) {
                generatedConfigs[colorName] = attrs; //Keep only normal-state color values
            }
        }
        else {
            generatedConfigs[colorName] = attrs;
        }
    }

    // Generate colors according to rules (for stateful colors, generate only the BaseName color value)
    for (const auto& pair : generatedConfigs) {
        const std::string& colorName = pair.first;
        const ThemeColorConfig& attrs = pair.second;
        std::string colorValue;
        if (attrs.support_accent) {
            //If accent color is supported, use the accent color
            colorValue = accentColor;
        }
        else if (attrs.category == "bg_color") {
            //Unclassified background colors default to the main window background
            colorValue = windowBg;
        }
        else if (attrs.category == "border_color") {
            //Unclassified border colors use level 4
            colorValue = surface4;
        }
        else if (attrs.category == "text_color") {
            //Text colors use the foreground color
            colorValue = foregroundColor;
        }
        if (!colorValue.empty()) {
            if (!attrs.m_state.empty()) {
                m_generatedColors[attrs.m_baseName] = colorValue;
            }
            else {
                m_generatedColors[colorName] = colorValue;
            }
        }
    }

    // =========================================================================
    // Assign background colors to specific controls per the 7-level specification (for stateful colors, generate only the BaseName color value)
    // =========================================================================
    // Spec level    Color variable   Typical value   Controls/areas
    // ----------------------------------------------------------------
    // Level 1 (lightest) surface0    #FFFFFF     Edit box Edit/LineEdit, RichEdit, ComboBox edit area, CheckBox box, RadioButton circle
    // Level 2       surface1    #F8F9FA     List ListCtrl/ListView, Tree TreeView, ListBox, Grid/DataGrid
    // Level 3       surface2    #F0F0F0     Main window/dialog client area background, Tab page content area
    // Level 4       surface3    #EDEFF2     Generic container panels Panel/Widget, GroupBox interior area
    // Level 5       surface4    #E5E7EB     Button normal state, Switch, Progress background, Slider track, ComboBox background, StatusBar
    // Level 6       surface5    #DFE1E5     MenuBar, ToolBar, Tab strip background
    // Level 7 (darkest) surface6    #D6D9DD     Window title bar TitleBar/Caption
    // ----------------------------------------------------------------

    // Level 1: Edit box areas (lightest, #FFFFFF)
    m_generatedColors["bg_richedit"] = surface1;

    // Level 2: Lists/trees/tables
    m_generatedColors["bg_list"] = surface2;
    m_generatedColors["bg_list_item"] = surface2;

    m_generatedColors["bg_list_ctrl"] = surface2;
    m_generatedColors["bg_list_ctrl_view"] = surface2;
    m_generatedColors["bg_list_ctrl_item"] = surface2;

    m_generatedColors["bg_tree_view"] = surface2;
    m_generatedColors["bg_tree_view_node"] = surface2;

    // Level 3: Main window/dialog client area background, Tab page content area
    m_generatedColors["bg_window_main"] = windowBg;
    m_generatedColors["bg_window_card"] = surface2; //Lighter than the standard window color

    m_generatedColors["bg_container"] = surface3;
    m_generatedColors["bg_content"] = surface3;
    m_generatedColors["bg_overlay"] = surface3;
    m_generatedColors["bg_address_bar"] = surface3;

    // Level 4: Generic container panels Panel/Widget, GroupBox interior area
    m_generatedColors["bg_header"] = surface4;


    // Level 5: Buttons, Switch, Progress, Slider, ComboBox as a whole, StatusBar
    m_generatedColors["bg_btn_window"] = surface5;
    m_generatedColors["bg_btn"] = surface5;
    m_generatedColors["border_btn"] = surface7; //Button border color
    m_generatedColors["bg_combo"] = surface5;
    m_generatedColors["bg_progress_track"] = surface5;

    // Level 6: MenuBar, ToolBar, Tab strip background
    m_generatedColors["bg_menu_bar"] = surface6;
    m_generatedColors["bg_tab_ctrl"] = surface6;
    m_generatedColors["bg_property_grid"] = surface6;

    // Level 7 (darkest): Window title bar / window border
    m_generatedColors["bg_titlebar"] = surface7;
    m_generatedColors["border_window"] = surface7;

    // Border colors: usually one level darker than the background color
    m_generatedColors["border_control"] = surface4;
    m_generatedColors["border_group_box"] = surface4;

    // Dividers: slightly darker than border lines
    m_generatedColors["bg_split"] = surface6;
    m_generatedColors["border_split_level1"] = surface6;
    m_generatedColors["border_split_level2"] = surface7;

    // Window close button - use the error color
    m_generatedColors["bg_btn_window_close"] = m_generatedColors["--error"];

    //Synchronize base-name colors to their normal-state colors:
    //Actual color names in themes usually have state suffixes (such as bg_btn_normal, bg_list_item_normal),
    //whereas the surface level assignment above uses base names (such as bg_btn, bg_list_item); keep them consistent here.
    for (const auto& pair : m_loadedConfigs) {
        const ThemeColorConfig& attrs = pair.second;
        if ((attrs.m_state != "normal") && (attrs.m_state != "default")) {
            continue;
        }
        if (attrs.m_baseName.empty()) {
            continue;
        }
        auto itBase = m_generatedColors.find(attrs.m_baseName);
        if (itBase != m_generatedColors.end()) {
            m_generatedColors[pair.first] = itBase->second;
        }
    }

    //Note: generation additionally records semantic intermediate variables starting with "--" (such as --background/--surface_1),
    //      as well as some color names used only for internal lookup; they are not written to the theme XML,
    //      so the check "generated color count unchanged" is no longer performed here.
}

std::string ThemeGenerator::GetGeneratedColor(const std::string& colorName) const
{
    auto iter = m_generatedColors.find(colorName);
    if (iter != m_generatedColors.end()) {
        return iter->second;
    }
    return std::string();
}

bool ThemeGenerator::LoadConfigFromXml(const std::string& inputXml)
{
    ASSERT(!inputXml.empty());
    if (inputXml.empty()) {
        return false;
    }
    pugi::xml_document doc;
    pugi::xml_parse_result result;

    if (inputXml.front() == ('<')) {
        //Load from file data
        m_originalXmlContent = inputXml; // Save the original XML content for precise value replacement later
        result = doc.load_buffer(inputXml.c_str(), inputXml.size());
    }
    else {
        //Load from file path
        //Note: inputXml is a UTF-8 encoded path and cannot be opened directly with std::ifstream/pugi file APIs (on Windows, narrow-character file APIs
        //interpret paths as local ANSI encoding, so paths containing Chinese or other non-ANSI characters fail to open); read file data through FileUtil uniformly here
        std::vector<uint8_t> fileData;
        if (!FileUtil::ReadFileData(FilePath(inputXml), fileData) || fileData.empty()) {
            return false;
        }
        // Save the original XML content for precise value replacement later
        m_originalXmlContent.assign((const char*)fileData.data(), fileData.size());
        result = doc.load_buffer(m_originalXmlContent.c_str(), m_originalXmlContent.size());
    }

    ASSERT(result);
    if (!result) {
        return false;
    }

    m_loadedConfigs.clear();
    m_themeMeta.properties.clear();

    pugi::xml_node root = doc.root().first_child();
    if (std::string(root.name()) != ("Global")) {
        return false;
    }

    int orderIndex = 0;
    for (pugi::xml_node child : root.children()) {
        std::string nodeName = child.name();

        if (nodeName == ("Theme")) {
            m_themeMeta.properties["theme_name"] = StringConvert::TToUTF8(child.attribute(("name")).as_string());
            m_themeMeta.properties["theme_type"] = StringConvert::TToUTF8(child.attribute(("type")).as_string());
            m_themeMeta.properties["theme_style"] = StringConvert::TToUTF8(child.attribute(("style")).as_string());
        }
        else if (nodeName == ("ThemeMeta")) {
            for (pugi::xml_node prop : child.children()) {
                if (std::string(prop.name()) == ("Property")) {
                    std::string propName = StringConvert::TToUTF8(prop.attribute(("name")).as_string());
                    std::string propValue = StringConvert::TToUTF8(prop.attribute(("value")).as_string());
                    m_themeMeta.properties[propName] = propValue;
                }
            }
        }
        else if (nodeName == ("ThemeColor")) {
            ThemeColorConfig config;
            config.name = StringConvert::TToUTF8(child.attribute(("name")).as_string());
            config.value = StringConvert::TToUTF8(child.attribute(("value")).as_string());
            config.type = StringConvert::TToUTF8(child.attribute(("type")).as_string());
            config.category = StringConvert::TToUTF8(child.attribute(("category")).as_string());
            config.role = StringConvert::TToUTF8(child.attribute(("role")).as_string());
            config.derived_from = StringConvert::TToUTF8(child.attribute(("derived_from")).as_string());
            config.adjust = StringConvert::TToUTF8(child.attribute(("adjust")).as_string());
            config.fixed = (std::string(child.attribute(("fixed")).as_string(("false"))) == ("true"));
            config.support_accent = (std::string(child.attribute(("support_accent")).as_string(("false"))) == ("true"));
            config.contrast_bg = StringConvert::TToUTF8(child.attribute(("contrast_bg")).as_string());
            config.comment_cn = StringConvert::TToUTF8(child.attribute(("comment_cn")).as_string());
            config.comment_en = StringConvert::TToUTF8(child.attribute(("comment_en")).as_string());
            config.node_order = orderIndex++;

            std::pair<std::string, std::string> statePair = DetectColorState(config.name);
            if (!statePair.first.empty()) {
                config.m_state = statePair.first;
                config.m_baseName = statePair.second;
            }

            if (!config.name.empty()) {
                m_loadedConfigs[config.name] = config;
            }
        }
    }
    return true;
}

std::string ThemeGenerator::GenerateTheme(double hue, double base, bool isDark)
{
    if (m_loadedConfigs.empty()) {
        return std::string();
    }
    GenerateThemeColors(hue, base, isDark);
    return GenerateThemeXml(isDark);
}

std::string ThemeGenerator::GenerateThemeXml(bool isDark) const
{
    std::map<std::string, std::string> processedColors;
    std::set<std::string> resolvingColors;

    //When the target theme mode is opposite to the input theme mode, the lightness adjustment direction for state colors must be mirrored:
    //In light themes, states such as hover/pressed usually darken, while in dark themes they lighten (and vice versa)
    const bool inputDark = (m_themeMeta.properties.find("theme_style") != m_themeMeta.properties.end()) &&
                           (m_themeMeta.properties.at("theme_style") == "dark");
    const bool mirrorStateAdjust = (isDark != inputDark);
    auto mirrorLightness = [](const std::string& adjust) -> std::string {
        std::string result;
        std::istringstream stream(adjust);
        std::string item;
        bool first = true;
        while (std::getline(stream, item, ',')) {
            size_t begin = item.find_first_not_of(" \t");
            size_t end = item.find_last_not_of(" \t");
            std::string token = (begin == std::string::npos) ? std::string() : item.substr(begin, end - begin + 1);
            size_t colonPos = token.find(':');
            if ((colonPos != std::string::npos) && (token.compare(0, colonPos, "lightness") == 0)) {
                size_t valuePos = token.find_first_not_of(" \t", colonPos + 1);
                if ((valuePos != std::string::npos) && (valuePos < token.size())) {
                    if (token[valuePos] == '-') {
                        token[valuePos] = '+';
                    }
                    else if (token[valuePos] == '+') {
                        token[valuePos] = '-';
                    }
                }
            }
            if (!first) {
                result += ',';
            }
            result += token;
            first = false;
        }
        return result;
    };

    //Color resolution function: computes colors with priority "fixed color → derived color → explicitly generated color → state variant → original value"
    std::function<std::string(const std::string&)> resolveColor;

    //Look up base colors: prefer already resolved colors, then recursively resolve colors from config, and finally use the generated core color set
    auto lookupBaseColor = [&](const std::string& colorName) -> std::string {
        auto itProcessed = processedColors.find(colorName);
        if (itProcessed != processedColors.end()) {
            return itProcessed->second;
        }
        if (m_loadedConfigs.find(colorName) != m_loadedConfigs.end()) {
            return resolveColor(colorName);
        }
        auto itGenerated = m_generatedColors.find(colorName);
        if (itGenerated != m_generatedColors.end()) {
            return itGenerated->second;
        }
        return std::string();
    };

    resolveColor = [&](const std::string& colorName) -> std::string {
        auto itProcessed = processedColors.find(colorName);
        if (itProcessed != processedColors.end()) {
            return itProcessed->second;
        }
        auto itConfig = m_loadedConfigs.find(colorName);
        if (itConfig == m_loadedConfigs.end()) {
            return std::string();
        }
        const ThemeColorConfig& attrs = itConfig->second;

        //Step 1: Fixed colors always keep their original values and do not participate in theme generation
        if (attrs.fixed) {
            processedColors[colorName] = attrs.value;
            return attrs.value;
        }

        //Prevent cyclic references in the derivation chain
        if (resolvingColors.find(colorName) != resolvingColors.end()) {
            return attrs.value;
        }
        resolvingColors.insert(colorName);

        std::string value;
        //Step 2: Derived colors: recursively resolve the base color, then apply the adjustment formula (derived definitions take precedence over state suffixes in names)
        if (!attrs.derived_from.empty()) {
            std::string baseColor = lookupBaseColor(attrs.derived_from);
            if (baseColor.empty()) {
                //When a base color has a state suffix, try using the color of its base name
                auto [baseState, baseName] = DetectColorState(attrs.derived_from);
                if (!baseState.empty() && !baseName.empty() && (baseName != attrs.derived_from)) {
                    baseColor = lookupBaseColor(baseName);
                }
            }
            if (!baseColor.empty()) {
                std::string adjust = attrs.adjust;
                if (!adjust.empty() && mirrorStateAdjust && !attrs.m_state.empty()) {
                    adjust = mirrorLightness(adjust);
                }
                //Take the original base color value from the input theme as the hue adjustment baseline
                std::string originColor;
                auto itOrigin = m_loadedConfigs.find(attrs.derived_from);
                if (itOrigin != m_loadedConfigs.end()) {
                    originColor = itOrigin->second.value;
                }
                value = adjust.empty() ? baseColor : ApplyAdjustments(baseColor, adjust, originColor);
            }
        }
        //Step 3: Directly generated colors (core colors, category-generated colors, normal-state colors)
        if (value.empty()) {
            auto itGenerated = m_generatedColors.find(colorName);
            if (itGenerated != m_generatedColors.end()) {
                value = itGenerated->second;
            }
        }
        //Step 4: State variants, computed from the base color
        if (value.empty()) {
            auto [state, baseName] = DetectColorState(colorName);
            if (!state.empty() && !baseName.empty() && (baseName != colorName)) {
                std::string baseColor = lookupBaseColor(baseName);
                if (!baseColor.empty()) {
                    value = GetStateColor(baseColor, state, isDark);
                }
            }
        }
        //Step 5: Fallback: keep the original color value from the input theme
        if (value.empty()) {
            value = attrs.value;
        }
        resolvingColors.erase(colorName);
        processedColors[colorName] = value;
        return value;
    };

    //Resolve all colors one by one (derivation chains are resolved recursively in dependency order)
    for (const auto& pair : m_loadedConfigs) {
        resolveColor(pair.first);
    }

    // Step 6: Preserve the original color's alpha (fixed colors excluded)
    for (const auto& pair : m_loadedConfigs) {
        const std::string& colorName = pair.first;
        if (pair.second.fixed) {
            continue;
        }
        auto iter = processedColors.find(colorName);
        if (iter != processedColors.end()) {
            std::string oldColor = pair.second.value;
            std::string newColor = iter->second;
            uint8_t alpha, r, g, b;
            if (ColorConverter::ParseHexColor(newColor, alpha, r, g, b)) {
                if (alpha == 255) {
                    uint8_t alpha0, r0, g0, b0;
                    if (ColorConverter::ParseHexColor(oldColor, alpha0, r0, g0, b0)) {
                        if (alpha0 != alpha) {
                            iter->second = ColorConverter::RGBToHex(alpha0, r, g, b);
                        }
                    }
                }
            }
        }
    }

    // Step 7: Contrast checking and correction (fixed colors excluded)
    for (const auto& pair : processedColors) {
        const std::string& colorName = pair.first;

        auto itLoaded = m_loadedConfigs.find(colorName);
        if (itLoaded == m_loadedConfigs.end()) {
            continue;
        }

        const ThemeColorConfig& attrs = itLoaded->second;
        if (attrs.fixed || attrs.contrast_bg.empty()) {
            continue;
        }

        std::vector<std::string> contrastBgList = StringUtil::Split(attrs.contrast_bg, ",");
        for (std::string& contrastBg : contrastBgList) {
            StringUtil::Trim(contrastBg);
            if (!contrastBg.empty()) {
                auto itBg = processedColors.find(contrastBg);
                auto itColor = processedColors.find(colorName);
                if (itBg != processedColors.end() && itColor != processedColors.end()) {
                    std::string textColor = itColor->second;
                    std::string bgColor = itBg->second;
                    std::string corrected = EnsureContrast(textColor, bgColor, 4.5);
                    if (!corrected.empty()) {
                        processedColors[colorName] = corrected;
                    }
                }
            }
        }
    }

    // Step 8: Precisely replace value entries in the original XML (preserving original format and order)
    std::string result = m_originalXmlContent;

    for (const auto& pair : processedColors) {
        const std::string& colorName = pair.first;
        const std::string& newValue = pair.second;

        if (colorName.empty() || newValue.empty()) {
            continue;
        }

        size_t namePos = result.find("name=\"" + colorName + "\"");
        if (namePos == std::string::npos) {
            continue;
        }

        size_t valuePos = result.find("value=\"", namePos);
        if (valuePos == std::string::npos) {
            continue;
        }

        size_t valueStart = valuePos + 7;
        size_t valueEnd = result.find("\"", valueStart);
        if (valueEnd == std::string::npos) {
            continue;
        }

        result = result.substr(0, valueStart) + newValue + result.substr(valueEnd);
    }

    //Step 9: Correct the theme's light/dark properties
    //The generated XML is based on the original theme file (usually a light theme); the Theme node's style and name must be corrected to match the actual result,
    //otherwise, after loading the generated theme, the window cannot recognize a dark theme (affecting control painting logic related to IsColorThemeDarkMode)
    const std::string newStyle = isDark ? "dark" : "light";
    const std::string newThemeName = isDark ? "Dark" : "Light";
    size_t themePos = result.find("<Theme ");
    if (themePos != std::string::npos) {
        size_t themeEnd = result.find('>', themePos);
        if (themeEnd != std::string::npos) {
            std::string themeTag = result.substr(themePos, themeEnd - themePos);
            auto replaceAttribute = [](std::string& tag, const std::string& attrName, const std::string& attrValue) {
                const std::string key = " " + attrName + "=\"";
                size_t pos = tag.find(key);
                if (pos == std::string::npos) {
                    return;
                }
                size_t valueStart = pos + key.size();
                size_t valueEnd = tag.find('"', valueStart);
                if (valueEnd == std::string::npos) {
                    return;
                }
                tag = tag.substr(0, valueStart) + attrValue + tag.substr(valueEnd);
            };
            replaceAttribute(themeTag, "style", newStyle);
            replaceAttribute(themeTag, "name", newThemeName);
            result.replace(themePos, themeEnd - themePos, themeTag);
        }
    }
    //Synchronize base brightness information in ThemeMeta
    const std::string oldLuminance = isDark ? "name=\"base_luminance\" value=\"light\"" : "name=\"base_luminance\" value=\"dark\"";
    const std::string newLuminance = isDark ? "name=\"base_luminance\" value=\"dark\"" : "name=\"base_luminance\" value=\"light\"";
    size_t luminancePos = result.find(oldLuminance);
    if (luminancePos != std::string::npos) {
        result.replace(luminancePos, oldLuminance.size(), newLuminance);
    }

    //Synchronize base color and accent color in ThemeMeta
    auto replaceMetaValue = [&result](const std::string& propertyName, const std::string& newValue) {
        if (newValue.empty()) {
            return;
        }
        const std::string key = "name=\"" + propertyName + "\" value=\"";
        size_t pos = result.find(key);
        if (pos == std::string::npos) {
            return;
        }
        size_t valueStart = pos + key.size();
        size_t valueEnd = result.find('"', valueStart);
        if (valueEnd == std::string::npos) {
            return;
        }
        result = result.substr(0, valueStart) + newValue + result.substr(valueEnd);
    };
    replaceMetaValue("base_color", GetGeneratedColor("--background"));
    replaceMetaValue("accent_color", GetGeneratedColor("--accent"));
    //Synchronize the theme description in ThemeMeta so dark themes do not still show the light theme description
    replaceMetaValue("description", isDark ?
                     "Dark theme with base control styles for nim-dui framework" :
                     "Light theme with base control styles for nim-dui framework");

    //Synchronize the theme mode description in the file header comment
    const std::string oldModeText = isDark ? "light theme" : "dark theme";
    const std::string newModeText = isDark ? "dark theme" : "light theme";
    size_t modePos = result.find(oldModeText);
    while (modePos != std::string::npos) {
        result.replace(modePos, oldModeText.size(), newModeText);
        modePos = result.find(oldModeText, modePos + newModeText.size());
    }

    return result;
}

}
