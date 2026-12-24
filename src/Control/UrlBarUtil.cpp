#include "dui/Control/UrlBarUtil.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

namespace
{
/** 是否为ASCII字母
*/
bool IsAsciiAlpha(std::string::value_type ch)
{
    return ((ch >= 'a') && (ch <= 'z')) || ((ch >= 'A') && (ch <= 'Z'));
}

/** 是否为ASCII数字
*/
bool IsAsciiDigit(std::string::value_type ch)
{
    return (ch >= '0') && (ch <= '9');
}

/** 判断文本是否以明确的URL协议开头（用于地址栏输入归一化）
*   带"://"的协议，或者已知的无"//"协议（mailto、about、data等）才视为明确协议；
*   避免把"localhost:8080"这类"主机:端口"误判为协议。
*/
bool HasExplicitProtocol(const std::string& text)
{
    const std::string scheme = UrlGetScheme(text);
    if (scheme.empty()) {
        return false;
    }
    //带"://"的协议：如 https://、file:///
    if (text.find("://") == scheme.size()) {
        return true;
    }
    //已知的无"//"协议
    return (scheme == "about") || (scheme == "mailto") || (scheme == "data") ||
           (scheme == "tel") || (scheme == "javascript") || (scheme == "blob") ||
           (scheme == "view-source") || (scheme == "file") || (scheme == "ftp") ||
           (scheme == "ws") || (scheme == "wss");
}

/** 是否为IPv4地址（仅由数字和点组成，且包含3个点）
*/
bool IsIpv4Host(const std::string& host)
{
    int32_t nDotCount = 0;
    for (std::string::value_type ch : host) {
        if (ch == '.') {
            ++nDotCount;
        }
        else if (!IsAsciiDigit(ch)) {
            return false;
        }
    }
    return nDotCount == 3;
}
}//namespace

std::string UrlGetScheme(const std::string& text)
{
    const std::string t = StringUtil::Trim(text.c_str());
    const size_t nColon = t.find(':');
    if ((nColon == std::string::npos) || (nColon < 2)) {
        //协议名至少2个字符，避免将Windows盘符（"C:"）识别为协议
        return std::string();
    }
    for (size_t i = 0; i < nColon; ++i) {
        const std::string::value_type ch = t[i];
        if (i == 0) {
            if (!IsAsciiAlpha(ch)) {
                return std::string();
            }
        }
        else {
            if (!IsAsciiAlpha(ch) && !IsAsciiDigit(ch) &&
                (ch != '+') && (ch != '-') && (ch != '.')) {
                return std::string();
            }
        }
    }
    return StringUtil::MakeLowerString(t.substr(0, nColon));
}

bool UrlHasScheme(const std::string& text)
{
    return !UrlGetScheme(text).empty();
}

std::string UrlGetHost(const std::string& text)
{
    const std::string t = StringUtil::Trim(text.c_str());
    const size_t nSchemeEnd = t.find("://");
    if (nSchemeEnd == std::string::npos) {
        return std::string();
    }
    size_t nStart = nSchemeEnd + 3;
    if (nStart >= t.size()) {
        return std::string();
    }
    size_t nEnd = t.find_first_of("/?#", nStart);
    std::string authority = (nEnd == std::string::npos) ? t.substr(nStart) : t.substr(nStart, nEnd - nStart);

    //去掉用户信息（user:password@host）
    const size_t nAt = authority.rfind('@');
    if (nAt != std::string::npos) {
        authority = authority.substr(nAt + 1);
    }
    if (authority.empty()) {
        return std::string();
    }
    //IPv6地址：[::1]:8080
    if (authority[0] == '[') {
        const size_t nBracketEnd = authority.find(']');
        if (nBracketEnd != std::string::npos) {
            return StringUtil::MakeLowerString(authority.substr(0, nBracketEnd + 1));
        }
        return StringUtil::MakeLowerString(authority);
    }
    //去掉端口
    const size_t nColon = authority.find(':');
    if (nColon != std::string::npos) {
        authority = authority.substr(0, nColon);
    }
    return StringUtil::MakeLowerString(authority);
}

bool UrlIsLikelyUrl(const std::string& text)
{
    std::string t = StringUtil::Trim(text.c_str());
    if (t.empty()) {
        return false;
    }
    if (t.find_first_of(" \t\r\n") != std::string::npos) {
        return false;
    }
    //包含反斜杠的文本是本地路径，不是网址
    if (t.find('\\') != std::string::npos) {
        return false;
    }
    //以单个"/"开头的是本地路径，不是网址
    if ((t.size() >= 1) && (t[0] == '/') &&
        ((t.size() == 1) || (t[1] != '/'))) {
        return false;
    }
    //协议相对地址："//example.com/path"
    if ((t.size() >= 2) && (t[0] == '/') && (t[1] == '/')) {
        t = t.substr(2);
    }

    size_t nHostEnd = t.find_first_of("/?#");
    std::string host = (nHostEnd == std::string::npos) ? t : t.substr(0, nHostEnd);
    const size_t nAt = host.rfind('@');
    if (nAt != std::string::npos) {
        host = host.substr(nAt + 1);
    }
    if (host.empty()) {
        return false;
    }
    //IPv6地址
    if (host[0] == '[') {
        return true;
    }
    bool bHasPort = false;
    const size_t nColon = host.find(':');
    if (nColon != std::string::npos) {
        bHasPort = true;
        host = host.substr(0, nColon);
    }
    if (host.empty()) {
        return false;
    }
    const std::string lowerHost = StringUtil::MakeLowerString(host);
    if (lowerHost == "localhost") {
        return true;
    }
    if (IsIpv4Host(lowerHost)) {
        return true;
    }
    //域名：包含"."且不在首尾位置
    if ((lowerHost.find('.') != std::string::npos) &&
        (lowerHost.front() != '.') && (lowerHost.back() != '.')) {
        return true;
    }
    //单标签主机名带端口（如 "server:8080"）
    return bHasPort;
}

std::string UrlMakeFileUrl(const std::string& filePath)
{
    const std::string normalizedPath = FilePathUtil::NormalizeFilePath(filePath);
    std::string path = normalizedPath.empty() ? filePath : normalizedPath;
    //URL中使用正斜杠
    for (std::string::value_type& ch : path) {
        if (ch == '\\') {
            ch = '/';
        }
    }
    if (path.empty()) {
        return std::string();
    }
    if ((path.size() >= 2) && (path[0] == '/') && (path[1] == '/')) {
        //UNC路径："\\server\share" → "file://server/share"
        return std::string("file:") + path;
    }
    if (path[0] == '/') {
        //Unix绝对路径："/home/user" → "file:///home/user"
        return std::string("file://") + path;
    }
    //Windows盘符路径："C:/dir/file" → "file:///C:/dir/file"
    return std::string("file:///") + path;
}

std::string UrlPercentEncode(const std::string& text)
{
    static const char kHexChars[] = "0123456789ABCDEF";
    const std::string utf8Text = StringConvert::TToUTF8(text);
    std::string encoded;
    encoded.reserve(utf8Text.size() * 3);
    for (const char ch : utf8Text) {
        const unsigned char byte = static_cast<unsigned char>(ch);
        const bool bUnreserved = ((byte >= 'A') && (byte <= 'Z')) ||
                                 ((byte >= 'a') && (byte <= 'z')) ||
                                 ((byte >= '0') && (byte <= '9')) ||
                                 (byte == '-') || (byte == '_') || (byte == '.') || (byte == '~');
        if (bUnreserved) {
            encoded.push_back(ch);
        }
        else {
            encoded.push_back('%');
            encoded.push_back(kHexChars[(byte >> 4) & 0x0F]);
            encoded.push_back(kHexChars[byte & 0x0F]);
        }
    }
    return StringConvert::UTF8ToT(encoded);
}

std::string UrlNormalizeInput(const std::string& input, const std::string& searchUrlTemplate)
{
    const std::string text = StringUtil::Trim(input.c_str());
    if (text.empty()) {
        return std::string();
    }
    //已包含明确的协议：原样返回
    if (HasExplicitProtocol(text)) {
        return text;
    }
    //协议相对地址
    if ((text.size() >= 2) && (text[0] == '/') && (text[1] == '/')) {
        return std::string("https:") + text;
    }
    //本地绝对路径：转换为file:// URL
    FilePath localPath(text.c_str());
    if (localPath.IsAbsolutePath()) {
        return UrlMakeFileUrl(text);
    }
    //形如网址：补全https协议
    if (UrlIsLikelyUrl(text)) {
        return std::string("https://") + text;
    }
    //使用搜索模板
    const std::string urlTemplate = StringUtil::Trim(searchUrlTemplate.c_str());
    const size_t nPlaceholder = urlTemplate.find("%s");
    if (!urlTemplate.empty() && (nPlaceholder != std::string::npos)) {
        std::string result = urlTemplate;
        result.replace(nPlaceholder, 2, UrlPercentEncode(text));
        return result;
    }
    //无法识别且含空白：原样返回；否则按域名补全https
    if (text.find_first_of(" \t\r\n") != std::string::npos) {
        return text;
    }
    return std::string("https://") + text;
}

}//namespace ui
