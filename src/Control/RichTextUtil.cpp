#include "dui/Control/RichTextUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"

#include <algorithm>

namespace ui
{

std::string EscapeRichTextXmlText(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (std::string::value_type ch : text) {
        switch (ch) {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        default: result += ch; break;
        }
    }
    return result;
}

std::string EscapeRichTextXmlAttribute(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (std::string::value_type ch : text) {
        switch (ch) {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '\"': result += "&quot;"; break;
        default: result += ch; break;
        }
    }
    return result;
}

bool ContainsRichTextAlignValue(const std::string& text, const std::string::value_type* value)
{
    if (value == nullptr) {
        return false;
    }
    size_t nStart = 0;
    while (nStart <= text.size()) {
        size_t nEnd = text.find(',', nStart);
        if (nEnd == std::string::npos) {
            nEnd = text.size();
        }
        std::string item = text.substr(nStart, nEnd - nStart);
        StringUtil::Trim(item);
        if (item == value) {
            return true;
        }
        if (nEnd == text.size()) {
            break;
        }
        nStart = nEnd + 1;
    }
    return false;
}

RichTextTextAlign ParseRichTextTextAlign(const std::string& text)
{
    RichTextTextAlign alignValue;
    // Horizontal direction: "center" is an alias for "hcenter"
    if (ContainsRichTextAlignValue(text, "left")) {
        alignValue.m_nHAlign = 0;
    }
    else if (ContainsRichTextAlignValue(text, "hcenter") ||
             ContainsRichTextAlignValue(text, "center")) {
        alignValue.m_nHAlign = 1;
    }
    else if (ContainsRichTextAlignValue(text, "right")) {
        alignValue.m_nHAlign = 2;
    }

    // Vertical direction
    if (ContainsRichTextAlignValue(text, "top")) {
        alignValue.m_nVAlign = 0;
    }
    else if (ContainsRichTextAlignValue(text, "vcenter")) {
        alignValue.m_nVAlign = 1;
    }
    else if (ContainsRichTextAlignValue(text, "bottom")) {
        alignValue.m_nVAlign = 2;
    }

    // Justify: not part of the horizontal alignment enum values; recorded separately
    alignValue.m_bJustify = ContainsRichTextAlignValue(text, "justify");
    return alignValue;
}

bool IsSupportedRichTextTagName(const std::string& tagName)
{
    std::string name = StringUtil::MakeLowerString(tagName);
    return (name == "a") || (name == "b") || (name == "i") ||
           (name == "u") || (name == "s") || (name == "del") ||
           (name == "strike") || (name == "ins") || (name == "bgcolor") ||
           (name == "font") || (name == "br") || (name == "img") ||
           (name == "span") || (name == "p") || (name == "ul") ||
           (name == "ol") || (name == "li") || (name == "sup") ||
           (name == "sub") || (name == "hr") ||
           (name == "h1") || (name == "h2") || (name == "h3") ||
           (name == "h4") || (name == "h5") || (name == "h6");
}

bool IsSupportedRichTextTags(const std::string& text)
{
    size_t nPos = 0;
    while ((nPos = text.find('<', nPos)) != std::string::npos) {
        size_t nEnd = text.find('>', nPos + 1);
        if (nEnd == std::string::npos) {
            return false;
        }
        size_t nNameBegin = nPos + 1;
        if ((nNameBegin < nEnd) && (text[nNameBegin] == '/')) {
            ++nNameBegin;
        }
        size_t nNameEnd = nNameBegin;
        while (nNameEnd < nEnd) {
            const std::string::value_type ch = text[nNameEnd];
            if (((ch >= 'a') && (ch <= 'z')) ||
                ((ch >= 'A') && (ch <= 'Z')) ||
                ((ch >= '0') && (ch <= '9'))) {
                ++nNameEnd;
            }
            else {
                break;
            }
        }
        if ((nNameEnd == nNameBegin) || !IsSupportedRichTextTagName(text.substr(nNameBegin, nNameEnd - nNameBegin))) {
            return false;
        }
        nPos = nEnd + 1;
    }
    return true;
}

bool IsRichTextBlockTagName(const std::string& tagName)
{
    // Tag names are case-insensitive
    const std::string lowerTagName = StringUtil::MakeLowerString(tagName);
    return (lowerTagName == "p") ||
           (lowerTagName == "h1") || (lowerTagName == "h2") || (lowerTagName == "h3") ||
           (lowerTagName == "h4") || (lowerTagName == "h5") || (lowerTagName == "h6") ||
           (lowerTagName == "ul") || (lowerTagName == "ol") || (lowerTagName == "li") ||
           (lowerTagName == "hr");
}

bool HasRichTextVisibleText(const std::string& text)
{
    for (std::string::value_type ch : text) {
        if ((ch != ' ') && (ch != '\t') && (ch != '\r') && (ch != '\n')) {
            return true;
        }
    }
    return false;
}

int8_t ParseRichTextHAlignValue(const std::string& alignValue)
{
    std::string align = alignValue;
    StringUtil::Trim(align);
    // Values are case-insensitive (compatible with forms such as align="Center")
    StringUtil::LowerString(align);
    if (align == "center") {
        return 1;
    }
    if ((align == "right") || (align == "end")) {
        return 2;
    }
    if (align == "justify") {
        return 3;
    }
    if ((align == "left") || (align == "start")) {
        return 0;
    }
    return -1;
}

std::string NormalizeRichTextLinkUrl(const std::string& url)
{
    std::string text = url;
    StringUtil::Trim(text);
    StringUtil::LowerString(text);
    for (;;) {
        if (text.rfind("https://", 0) == 0) {
            text = text.substr(8);
        }
        else if (text.rfind("http://", 0) == 0) {
            text = text.substr(7);
        }
        else if (text.rfind("www.", 0) == 0) {
            text = text.substr(4);
        }
        else {
            break;
        }
    }
    while (!text.empty() && (text.back() == '/')) {
        text.pop_back();
    }
    return text;
}

bool IsRichTextLinkUrlDifferentFromText(const std::wstring_view& linkText, const std::string& linkUrl)
{
    if (linkUrl.empty() || linkText.empty()) {
        return false;
    }
    const std::wstring linkTextW(linkText.data(), linkText.size());
    return NormalizeRichTextLinkUrl(StringConvert::WStringToT(linkTextW)) !=
           NormalizeRichTextLinkUrl(std::string(linkUrl.c_str()));
}

std::string TrimRichText(const std::string& text, RichTextTrimPolicy policy)
{
    if (policy == RichTextTrimPolicy::kNone) {
        // No processing
        return text;
    }

    // Carriage return/newline: replaced with a single space (TAB is preserved for drawing tab stops)
    std::string tempText = text;
    for (std::string::value_type& ch : tempText) {
        if ((ch == '\r') || (ch == '\n')) {
            ch = ' ';
        }
    }

    if (policy == RichTextTrimPolicy::kKeepOne) {
        // Collapse consecutive whitespace into a single space
        std::string result;
        result.reserve(tempText.size());
        for (std::string::value_type ch : tempText) {
            if (ch == ' ') {
                if (result.empty() || (result.back() != ' ')) {
                    result += ch;
                }
            }
            else {
                result += ch;
            }
        }
        tempText.swap(result);
    }
    else {
        // Trim leading and trailing spaces, but preserve inter-word spaces across text nodes
        const bool bFirstSpace = !tempText.empty() && (tempText.front() == ' ');
        const bool bLastSpace = !tempText.empty() && (tempText.back() == ' ');
        StringUtil::Trim(tempText);
        if (tempText.empty()) {
            if (bFirstSpace || bLastSpace) {
                tempText = std::string(" ");
            }
        }
        else {
            if (bFirstSpace) {
                tempText = std::string(" ") + tempText;
            }
            if (bLastSpace) {
                tempText += std::string(" ");
            }
        }
    }
    return tempText;
}

void TrimRichTextSlices(std::vector<std::wstring_view>& textViews)
{
    // Whitespace handling across text nodes: keep one space between words and remove leading/trailing spaces of the whole text
    bool bPrevSpace = true;
    for (std::wstring_view& textView : textViews) {
        if (textView.empty()) {
            continue;
        }
        if ((textView.size() == 1) && (textView[0] == L'\n')) {
            // After a newline, leading spaces of the next line must be removed
            bPrevSpace = true;
            continue;
        }
        if (bPrevSpace) {
            // The previous text slice already ends with a space; remove all leading spaces of this slice
            size_t nCount = 0;
            while ((nCount < textView.size()) && (textView[nCount] == L' ')) {
                ++nCount;
            }
            textView.remove_prefix(nCount);
        }
        else {
            // Keep at most one leading consecutive space in this slice
            size_t nCount = 0;
            while ((nCount < textView.size()) && (textView[nCount] == L' ')) {
                ++nCount;
            }
            if (nCount > 1) {
                textView.remove_prefix(nCount - 1);
            }
        }
        // Keep at most one trailing consecutive space in this slice
        if (textView.size() > 1) {
            size_t nCount = 0;
            while ((nCount + 1 < textView.size()) &&
                   (textView[textView.size() - 1 - nCount] == L' ') &&
                   (textView[textView.size() - 2 - nCount] == L' ')) {
                ++nCount;
            }
            if (nCount > 0) {
                textView.remove_suffix(nCount);
            }
        }
        if (!textView.empty()) {
            bPrevSpace = (textView.back() == L' ');
        }
    }

    bool bNextSpace = true;
    for (auto it = textViews.rbegin(); it != textViews.rend(); ++it) {
        std::wstring_view& textView = *it;
        if (textView.empty()) {
            continue;
        }
        if ((textView.size() == 1) && (textView[0] == L'\n')) {
            bNextSpace = true;
            continue;
        }
        if (bNextSpace) {
            size_t nCount = 0;
            while ((nCount < textView.size()) && (textView[textView.size() - 1 - nCount] == L' ')) {
                ++nCount;
            }
            textView.remove_suffix(nCount);
        }
        if (!textView.empty()) {
            bNextSpace = (textView.front() == L' ');
        }
    }
}

std::wstring NormalizeRichTextSelectedText(const std::wstring_view& text)
{
    std::wstring selectedText;
    selectedText.reserve(text.size() + 8);
    for (wchar_t ch : text) {
        if (ch == L'\r') {
            continue;
        }
        if (ch == L'\n') {
            selectedText += L"\r\n";
            continue;
        }
        selectedText += ch;
    }
    return selectedText;
}

}//namespace ui
