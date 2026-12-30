#include "dui/Control/UrlBarUtil.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

namespace
{
/** Whether it is an ASCII letter
*/
bool IsAsciiAlpha(std::string::value_type ch)
{
    return ((ch >= 'a') && (ch <= 'z')) || ((ch >= 'A') && (ch <= 'Z'));
}

/** Whether it is an ASCII digit
*/
bool IsAsciiDigit(std::string::value_type ch)
{
    return (ch >= '0') && (ch <= '9');
}

/** Determines whether text starts with an explicit URL scheme (used for address bar input normalization)
*   Only schemes with "://", or known schemes without "//" (mailto, about, data, etc.), are treated as explicit schemes;
*   this avoids misidentifying "host:port" forms such as "localhost:8080" as schemes.
*/
bool HasExplicitProtocol(const std::string& text)
{
    const std::string scheme = UrlGetScheme(text);
    if (scheme.empty()) {
        return false;
    }
    // Scheme with "://": e.g. https://, file:///
    if (text.find("://") == scheme.size()) {
        return true;
    }
    // Known schemes without "//"
    return (scheme == "about") || (scheme == "mailto") || (scheme == "data") ||
           (scheme == "tel") || (scheme == "javascript") || (scheme == "blob") ||
           (scheme == "view-source") || (scheme == "file") || (scheme == "ftp") ||
           (scheme == "ws") || (scheme == "wss");
}

/** Whether it is an IPv4 address (composed only of digits and dots, and containing 3 dots)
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
        // Scheme names are at least 2 characters, avoiding identifying Windows drive letters ("C:") as schemes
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

    // Strip user info (user:password@host)
    const size_t nAt = authority.rfind('@');
    if (nAt != std::string::npos) {
        authority = authority.substr(nAt + 1);
    }
    if (authority.empty()) {
        return std::string();
    }
    // IPv6 address: [::1]:8080
    if (authority[0] == '[') {
        const size_t nBracketEnd = authority.find(']');
        if (nBracketEnd != std::string::npos) {
            return StringUtil::MakeLowerString(authority.substr(0, nBracketEnd + 1));
        }
        return StringUtil::MakeLowerString(authority);
    }
    // Strip the port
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
    // Text containing a backslash is a local path, not a URL
    if (t.find('\\') != std::string::npos) {
        return false;
    }
    // Text starting with a single "/" is a local path, not a URL
    if ((t.size() >= 1) && (t[0] == '/') &&
        ((t.size() == 1) || (t[1] != '/'))) {
        return false;
    }
    // Protocol-relative address: "//example.com/path"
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
    // IPv6 address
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
    // Domain name: contains "." and not at the start or end
    if ((lowerHost.find('.') != std::string::npos) &&
        (lowerHost.front() != '.') && (lowerHost.back() != '.')) {
        return true;
    }
    // Single-label hostname with port (e.g. "server:8080")
    return bHasPort;
}

std::string UrlMakeFileUrl(const std::string& filePath)
{
    const std::string normalizedPath = FilePathUtil::NormalizeFilePath(filePath);
    std::string path = normalizedPath.empty() ? filePath : normalizedPath;
    // Use forward slashes in URLs
    for (std::string::value_type& ch : path) {
        if (ch == '\\') {
            ch = '/';
        }
    }
    if (path.empty()) {
        return std::string();
    }
    if ((path.size() >= 2) && (path[0] == '/') && (path[1] == '/')) {
        // UNC path: "\\server\share" -> "file://server/share"
        return std::string("file:") + path;
    }
    if (path[0] == '/') {
        // Unix absolute path: "/home/user" -> "file:///home/user"
        return std::string("file://") + path;
    }
    // Windows drive path: "C:/dir/file" -> "file:///C:/dir/file"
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
    // Already contains an explicit scheme: return as-is
    if (HasExplicitProtocol(text)) {
        return text;
    }
    // Protocol-relative address
    if ((text.size() >= 2) && (text[0] == '/') && (text[1] == '/')) {
        return std::string("https:") + text;
    }
    // Local absolute path: convert to a file:// URL
    FilePath localPath(text.c_str());
    if (localPath.IsAbsolutePath()) {
        return UrlMakeFileUrl(text);
    }
    // Looks like a URL: prepend the https scheme
    if (UrlIsLikelyUrl(text)) {
        return std::string("https://") + text;
    }
    // Use the search template
    const std::string urlTemplate = StringUtil::Trim(searchUrlTemplate.c_str());
    const size_t nPlaceholder = urlTemplate.find("%s");
    if (!urlTemplate.empty() && (nPlaceholder != std::string::npos)) {
        std::string result = urlTemplate;
        result.replace(nPlaceholder, 2, UrlPercentEncode(text));
        return result;
    }
    // Unrecognized and contains whitespace: return as-is; otherwise prepend https treating it as a domain
    if (text.find_first_of(" \t\r\n") != std::string::npos) {
        return text;
    }
    return std::string("https://") + text;
}

}//namespace ui
