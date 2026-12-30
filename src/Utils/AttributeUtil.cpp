#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{

void AttributeUtil::SkipSepChar(wchar_t*& pPtr)
{
    if ((pPtr != nullptr) && (*pPtr != L'\0')) {
        //Skip the separator character, but do not skip the terminating NUL to prevent reading past the string
        ++pPtr;
    }
}

void AttributeUtil::SkipSepChar(char*& pPtr)
{
    if ((pPtr != nullptr) && (*pPtr != '\0')) {
        //Skip the separator character, but do not skip the terminating NUL to prevent reading past the string
        ++pPtr;
    }
}

void AttributeUtil::ParseSizeValue(const wchar_t* strValue, UiSize& size)
{
    size.Clear();
    if ((strValue == nullptr) || (*strValue == L'\0')) {
        return;
    }
    wchar_t* pstr = nullptr;
    int32_t cx = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    int32_t cy = StringUtil::StringToInt32(pstr, &pstr, 10);
    size.cx = cx;
    size.cy = cy;
}

void AttributeUtil::ParseSizeValue(const char* strValue, UiSize& size)
{
    size.Clear();
    if ((strValue == nullptr) || (*strValue == '\0')) {
        return;
    }
    char* pstr = nullptr;
    int32_t cx = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    int32_t cy = StringUtil::StringToInt32(pstr, &pstr, 10);
    size.cx = cx;
    size.cy = cy;
}

void AttributeUtil::ParsePointValue(const wchar_t* strValue, UiPoint& pt)
{
    UiSize size;
    AttributeUtil::ParseSizeValue(strValue, size);
    pt.x = size.cx;
    pt.y = size.cy;
}

void AttributeUtil::ParsePointValue(const char* strValue, UiPoint& pt)
{
    UiSize size;
    AttributeUtil::ParseSizeValue(strValue, size);
    pt.x = size.cx;
    pt.y = size.cy;
}

void AttributeUtil::ParsePaddingValue(const wchar_t* strValue, UiPadding& padding)
{
    padding.Clear();
    if ((strValue == nullptr) || (*strValue == L'\0')) {
        return;
    }
    wchar_t* pstr = nullptr;
    padding.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    padding.Validate();
}

void AttributeUtil::ParsePaddingValue(const char* strValue, UiPadding& padding)
{
    padding.Clear();
    if ((strValue == nullptr) || (*strValue == '\0')) {
        return;
    }
    char* pstr = nullptr;
    padding.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    padding.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    padding.Validate();
}

void AttributeUtil::ParseMarginValue(const wchar_t* strValue, UiMargin& margin)
{
    margin.Clear();
    if ((strValue == nullptr) || (*strValue == L'\0')) {
        return;
    }
    wchar_t* pstr = nullptr;
    margin.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    ASSERT((margin.left >= 0) && (margin.top >= 0) && (margin.right >= 0) && (margin.bottom >= 0));
    margin.Validate();
}

void AttributeUtil::ParseMarginValue(const char* strValue, UiMargin& margin)
{
    margin.Clear();
    if ((strValue == nullptr) || (*strValue == '\0')) {
        return;
    }
    char* pstr = nullptr;
    margin.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    margin.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    ASSERT((margin.left >= 0) && (margin.top >= 0) && (margin.right >= 0) && (margin.bottom >= 0));
    margin.Validate();
}

void AttributeUtil::ParseRectValue(const wchar_t* strValue, UiRect& rect, bool bCheckSize)
{
    rect.Clear();
    if ((strValue == nullptr) || (*strValue == L'\0')) {
        return;
    }
    wchar_t* pstr = nullptr;
    rect.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    if (bCheckSize) {
        ASSERT((rect.Width() >= 0) && (rect.Height() >= 0));
    }    
}

void AttributeUtil::ParseRectValue(const char* strValue, UiRect& rect, bool bCheckSize)
{
    rect.Clear();
    if ((strValue == nullptr) || (*strValue == '\0')) {
        return;
    }
    char* pstr = nullptr;
    rect.left = StringUtil::StringToInt32(strValue, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.top = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.right = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    SkipSepChar(pstr);
    rect.bottom = StringUtil::StringToInt32(pstr, &pstr, 10); ASSERT(pstr);
    if (bCheckSize) {
        ASSERT((rect.Width() >= 0) && (rect.Height() >= 0));
    }
}

// Helper function: find the position of a character in a string and return its index (-1 if not found)
static int32_t FindCharIndexInString(std::string::value_type ch, const std::string& str)
{
    std::string::size_type pos = str.find(ch);
    return (pos != std::string::npos) ? static_cast<int>(pos) : -1;
}

bool AttributeUtil::ParseAttributeList(const std::string& strList, std::vector<std::pair<std::string, std::string>>& attributeList,
                                       const std::string& seperateStartChars,
                                       const std::string& seperateEndChars)
{
    // Clear the output list to avoid stale data
    attributeList.clear();

    // Example: normal_image={file='public/button/window-minimize.svg' width='24'} hovered_color="AliceBlue" pressed_color='Lavender'
    std::string sName;
    std::string sValue;
    const std::string::value_type* pstrList = strList.c_str();

    // Failure case 1: null pointer / empty string
    if (pstrList == nullptr || *pstrList == '\0') {
        return false;
    }

    // Failure case 2: start delimiter is empty
    ASSERT(!seperateStartChars.empty());
    if (seperateStartChars.empty()) {
        return false;
    }

    // Failure case 3: start and end delimiter lengths do not match
    ASSERT(!seperateEndChars.empty() && (seperateStartChars.size() == seperateEndChars.size()));
    if (seperateEndChars.empty() || seperateStartChars.size() != seperateEndChars.size()) {
        return false;
    }

    // Track whether at least one valid attribute was parsed (so empty parses do not return true)
    bool hasValidAttribute = false;

    while (*pstrList != '\0') {
        sName.clear();
        sValue.clear();

        // 1. Read the content before the equals sign as the attribute name
        while (*pstrList != '\0' && *pstrList != '=') {
            sName += *pstrList++;
        }

        // Failure case 4: reached the end without finding an equals sign (no equals sign after the attribute name)
        if (*pstrList != '=') {
            // Return true if a valid attribute has been parsed; otherwise return false
            return hasValidAttribute;
        }

        // 2. Advance past the equals sign and check the start delimiter
        pstrList++; // Skip the equals sign
        // Failure case 5: no content after the equals sign
        if (*pstrList == '\0') {
            return hasValidAttribute;
        }

        // 3. Check whether the current character is a supported start delimiter and get the matching end delimiter
        int32_t sepIndex = FindCharIndexInString(*pstrList, seperateStartChars);
        ASSERT(sepIndex != -1);
        // Failure case 6: not a valid start delimiter
        if (sepIndex == -1) {
            return hasValidAttribute;
        }
        std::string::value_type endSepChar = seperateEndChars[sepIndex];

        // 4. Advance past the start delimiter and read the attribute value (until the matching end delimiter)
        pstrList++; // Skip the start delimiter
        while (*pstrList != '\0' && *pstrList != endSepChar) {
            sValue += *pstrList++;
        }

        // Failure case 7: end delimiter not found
        ASSERT(*pstrList == endSepChar);
        if (*pstrList != endSepChar) {
            return hasValidAttribute;
        }

        // 5. Process the attribute name (trim leading/trailing whitespace) and add it to the result list
        sName = StringUtil::Trim(sName);
        if (!sName.empty()) { // Filter out empty attribute names
            attributeList.push_back(std::make_pair(sName, sValue));
            hasValidAttribute = true; // Mark that a valid attribute exists
        }

        // 6. Advance past the end delimiter and process subsequent characters
        pstrList++; // Skip the end delimiter

        // 7. Skip all following whitespace characters (supports multiple spaces)
        while (*pstrList != '\0' && *pstrList == ' ') {
            pstrList++;
        }
    }

    // Traversal completed normally: return true if valid attributes exist, otherwise false
    return hasValidAttribute;
}

std::tuple<int32_t, float> AttributeUtil::ParseString(const wchar_t* strValue, wchar_t** pEndPtr)
{
    wchar_t* pstr = nullptr;
    if ((strValue == nullptr) || (*strValue == L'\0')) {
        if (pEndPtr != nullptr) {
            *pEndPtr = pstr;
        }
        return std::tuple<int32_t, float>(0, 0.0f);
    }
    int32_t xValue = 0;
    float xPercent = StringUtil::StringToFloat(strValue, &pstr);
    ASSERT(pstr != nullptr);
    if ((pstr != nullptr) && (*pstr == L'%')) {
        //The value is a percentage; skip the '%' character
        pstr++;
    }
    else {
        //Not a percentage, but an integer value
        xPercent = 0.0f;
        xValue = StringUtil::StringToInt32(strValue, &pstr, 10);
        ASSERT(pstr != nullptr);
    }
    if (pEndPtr != nullptr) {
        *pEndPtr = pstr;
    }
    return std::tuple<int32_t, float>(xValue, xPercent);
}

std::tuple<int32_t, float> AttributeUtil::ParseString(const char* strValue, char** pEndPtr)
{
    char* pstr = nullptr;
    if ((strValue == nullptr) || (*strValue == '\0')) {
        if (pEndPtr != nullptr) {
            *pEndPtr = pstr;
        }
        return std::tuple<int32_t, float>(0, 0.0f);
    }
    int32_t xValue = 0;
    float xPercent = StringUtil::StringToFloat(strValue, &pstr);
    ASSERT(pstr != nullptr);
    if ((pstr != nullptr) && (*pstr == '%')) {
        //The value is a percentage; skip the '%' character
        pstr++;
    }
    else {
        //Not a percentage, but an integer value
        xPercent = 0.0f;
        xValue = StringUtil::StringToInt32(strValue, &pstr, 10);
        ASSERT(pstr != nullptr);
    }
    if (pEndPtr != nullptr) {
        *pEndPtr = pstr;
    }
    return std::tuple<int32_t, float>(xValue, xPercent);
}

void AttributeUtil::ParseWindowSize(const Window* pWindow, const std::string::value_type* strValue,
                                    UiSize& size,
                                    bool* pScaledCX, bool* pScaledCY,
                                    bool* pPercentCX, bool* pPercentCY)
{
    //Supported formats: size="1200,800", or size="50%,50%", or size="1200,50%", size="50%,800"
    //Percentages refer to a percentage of the screen width or height
    UiRect rcWork;
    if (pWindow != nullptr) {
        pWindow->GetMonitorWorkRect(rcWork);
    }
    else {
        WindowBase::GetPrimaryMonitorWorkRect(rcWork);
    }
    
    std::string::value_type* pstr = nullptr;
    std::tuple<int32_t, float> x = ParseString(strValue, &pstr);
    AttributeUtil::SkipSepChar(pstr);
    std::tuple<int32_t, float> y = ParseString(pstr, &pstr);

    //Get a valid percentage value
    auto GetValidPercent = [](const std::tuple<int32_t, float>& xy) -> float {
        float fPercent = std::get<1>(xy);
        fPercent /= 100.0f;
        ASSERT((fPercent >= 0.0001f) && (fPercent < 1.0001f));
        if ((fPercent < 0.0001f) || (fPercent > 1.0001f)) {
            //If an invalid percentage is encountered, default to 75% of the window size
            fPercent = 0.75f;
        }
        return fPercent;
    };
    if (pPercentCX) {
        *pPercentCX = false;
    }
    if (pPercentCY) {
        *pPercentCY = false;
    }

    bool needScaleCX = true;
    bool needScaleCY = true;
    int cx = std::get<0>(x);
    if (cx <= 0) {
        float fPercent = GetValidPercent(x);
        cx = (int)(rcWork.Width() * fPercent);
        needScaleCX = false;
        if (pPercentCX) {
            *pPercentCX = true;
        }
    }
    int cy = std::get<0>(y);
    if (cy <= 0) {
        float fPercent = GetValidPercent(y);
        cy = (int)(rcWork.Height() * fPercent);
        needScaleCY = false;
        if (pPercentCY) {
            *pPercentCY = true;
        }
    }

    ASSERT((cx > 0) && (cy > 0));
    if (cx < 0) {
        cx = 0;
    }
    if (cy < 0) {
        cy = 0;
    }
    if (needScaleCX && (pWindow != nullptr)) {
        pWindow->Dpi().ScaleWindowSize(cx);
    }
    if (needScaleCY && (pWindow != nullptr)) {
        pWindow->Dpi().ScaleWindowSize(cy);
    }
    if (!rcWork.IsEmpty()) {
        if (cx > rcWork.Width()) {
            cx = rcWork.Width();
        }
        if (cy > rcWork.Height()) {
            cy = rcWork.Height();
        }
    }
    size.cx = cx;
    size.cy = cy;
    if (pScaledCX) {
        *pScaledCX = (pWindow != nullptr) ? true : !needScaleCX;
    }
    if (pScaledCY) {
        *pScaledCY = (pWindow != nullptr) ? true : !needScaleCY;
    }
}

void AttributeUtil::ValidateWindowSize(const Window* pWindow, int32_t& nWindowWidth, int32_t& nWindowHeight)
{
    UiRect rcWork;
    if (pWindow != nullptr) {
        pWindow->GetMonitorWorkRect(rcWork);
    }
    else {
        WindowBase::GetPrimaryMonitorWorkRect(rcWork);
    }
    //Do not clamp when the work area is empty (monitor information retrieval failed); otherwise the window size would be squeezed to 0
    if (!rcWork.IsEmpty()) {
        //If it exceeds the width, size it to 95% of the screen (to avoid filling the entire screen and making this state indistinguishable from maximized)
        if (nWindowWidth > rcWork.Width()) {
            nWindowWidth = (int32_t)(rcWork.Width() * 0.95);
        }
        if (nWindowHeight > rcWork.Height()) {
            nWindowHeight = (int32_t)(rcWork.Height() * 0.95);
        }
    }
}

void AttributeUtil::ParseAttributeList(const std::string& strList,
                                       std::string::value_type seperateChar,
                                       std::vector<std::pair<std::string, std::string>>& attributeList)
{
    const std::string separators(1, seperateChar);
    ParseAttributeList(strList, attributeList, separators, separators);
}

}//namespace ui
