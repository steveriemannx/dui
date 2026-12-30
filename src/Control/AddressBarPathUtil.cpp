#include "dui/Control/AddressBarPathUtil.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include <algorithm>
#include <cstdlib>
#ifdef DUI_BUILD_FOR_WIN
    #include "dui/Utils/DiskUtils_Windows.h"
#endif

namespace ui
{

namespace
{
/** Whether the character is a directory separator (on Windows both '/' and '\\' are accepted)
*/
bool IsDirSeparator(std::string::value_type ch)
{
#ifdef DUI_BUILD_FOR_WIN
    return (ch == '\\') || (ch == '/');
#else
    return ch == '/';
#endif
}

#ifdef DUI_BUILD_FOR_WIN
/** Check whether a string starts with the specified prefix (case-insensitive)
*/
bool StartsWithNoCase(const std::string& text, const std::string& prefix)
{
    if (text.size() < prefix.size()) {
        return false;
    }
    const std::string head(text.c_str(), prefix.size());
    return StringUtil::MakeUpperString(head) == StringUtil::MakeUpperString(prefix);
}
#endif

/** Split path components by directory separators (skip empty components)
*/
std::vector<std::string> SplitPathComponents(const std::string& path, size_t nStartIndex)
{
    std::vector<std::string> parts;
    size_t i = nStartIndex;
    while (i < path.size()) {
        while ((i < path.size()) && IsDirSeparator(path[i])) {
            ++i;
        }
        if (i >= path.size()) {
            break;
        }
        size_t j = i;
        while ((j < path.size()) && !IsDirSeparator(path[j])) {
            ++j;
        }
        parts.push_back(path.substr(i, j - i));
        i = j;
    }
    return parts;
}
}//namespace

std::string ExpandAddressBarUserPath(const std::string& path)
{
    if (path.empty() || (path[0] != '~')) {
        return path;
    }
    // Only handle "~" or "~/...", "~\\..." forms; avoid treating ordinary names like "~abc" as home directory
    if ((path.size() > 1) && !IsDirSeparator(path[1])) {
        return path;
    }
#ifdef DUI_BUILD_FOR_WIN
    std::wstring home;
    const DWORD nLength = ::GetEnvironmentVariableW(L"USERPROFILE", nullptr, 0);
    if (nLength > 0) {
        home.resize(nLength + 1);
        const DWORD nCopied = ::GetEnvironmentVariableW(L"USERPROFILE", &home[0], nLength + 1);
        if (nCopied > 0) {
            home.resize(nCopied);
            return StringConvert::WStringToT(home) + path.substr(1);
        }
    }
    return path;
#else
    const char* home = std::getenv("HOME");
    if (home != nullptr) {
        return std::string(home) + path.substr(1);
    }
    return path;
#endif
}

std::string NormalizeAddressBarHistoryPath(const std::string& path)
{
    std::string result = path;
    StringUtil::Trim(result);
    if (result.empty()) {
        return result;
    }
    result = ExpandAddressBarUserPath(result);
#ifdef DUI_BUILD_FOR_WIN
    // Remove trailing redundant separators, keeping drive roots (e.g. "C:\")
    while ((result.size() >= 2) && IsDirSeparator(result.back())) {
        if ((result.size() == 3) && (result[1] == ':')) {
            break;
        }
        result.pop_back();
    }
    // When only a drive letter is entered, add the root separator (e.g. normalize "C:" to "C:\")
    if ((result.size() == 2) && (result[1] == ':')) {
        result += '\\';
    }
#else
    // Unix: keep the root "/"; otherwise remove trailing redundant '/'
    while ((result.size() > 1) && (result.back() == '/')) {
        result.pop_back();
    }
#endif
    return result;
}

void BuildAddressBarPathSegments(const std::string& addressPath,
                                 const std::string& emptyDisplayText,
                                 std::vector<AddressBarPathSegment>& segments)
{
    segments.clear();
    if (addressPath.empty()) {
        if (!emptyDisplayText.empty()) {
            AddressBarPathSegment segment;
            segment.m_displayName = emptyDisplayText;
            segment.m_bRoot = false;
            segment.m_bDrive = false;
            segment.m_bComputer = true;
            segments.push_back(segment);
        }
        return;
    }

    // Expand user home directory paths starting with "~"
    std::string pathText = ExpandAddressBarUserPath(addressPath);
    FilePath filePath(pathText);
    filePath.NormalizeFilePath();
    filePath.TrimRightPathSeparator();
    pathText = filePath.ToString();

#ifdef DUI_BUILD_FOR_WIN
    // Drive paths (C:, C:\\...) and UNC paths (\\\\server\\...) are treated as absolute paths
    const bool bAbsolutePath = ((pathText.size() >= 2) && (pathText[1] == ':')) ||
                               ((pathText.size() >= 2) && IsDirSeparator(pathText[0]) && IsDirSeparator(pathText[1]));
#else
    const bool bAbsolutePath = !pathText.empty() && (pathText[0] == '/');
#endif
    if (!bAbsolutePath) {
        // Relative path: split only by separators into normal segments; do not generate a root segment
        std::string fullPath;
        for (const std::string& part : SplitPathComponents(pathText, 0)) {
            if (fullPath.empty()) {
                fullPath = part;
            }
            else {
                fullPath += FilePath::GetPathSeparator();
                fullPath += part;
            }
            AddressBarPathSegment segment;
            segment.m_fullPath = fullPath;
            segment.m_displayName = part;
            segment.m_bRoot = false;
            segment.m_bDrive = false;
            segment.m_bComputer = false;
            segments.push_back(segment);
        }
        if (segments.empty()) {
            AddressBarPathSegment segment;
            segment.m_fullPath = pathText;
            segment.m_displayName = pathText;
            segment.m_bRoot = false;
            segment.m_bDrive = false;
            segment.m_bComputer = false;
            segments.push_back(segment);
        }
        return;
    }

#ifdef DUI_BUILD_FOR_WIN
    // Parse root path: supports drive letters, UNC (\\\\server\\share), extended-length paths (\\\\?\\, \\\\?\\UNC\\)
    std::string rootPath;
    std::string rootDisplay;
    size_t nRootEnd = 0;
    bool bDriveRoot = false;

    if (StartsWithNoCase(pathText, "\\\\?\\UNC\\")) {
        //\\\\?\\UNC\\server\\share\\...
        const size_t nPrefixLen = 8;
        size_t nServerEnd = pathText.find_first_of("\\/", nPrefixLen);
        if (nServerEnd == std::string::npos) {
            nRootEnd = pathText.size();
            rootPath = pathText;
            rootDisplay = pathText.substr(nPrefixLen);
        }
        else {
            size_t nShareEnd = pathText.find_first_of("\\/", nServerEnd + 1);
            if (nShareEnd == std::string::npos) {
                nShareEnd = pathText.size();
            }
            nRootEnd = nShareEnd;
            rootPath = pathText.substr(0, nShareEnd);
            // Display as a normal UNC root: \\\\server\\share
            rootDisplay = std::string("\\\\") + pathText.substr(nPrefixLen, nShareEnd - nPrefixLen);
        }
    }
    else if (StartsWithNoCase(pathText, "\\\\?\\")) {
        // \\\\?\\C:\\... or \\\\?\\Volume{GUID}\\...
        const size_t nPrefixLen = 4;
        size_t nNameEnd = pathText.find_first_of("\\/", nPrefixLen);
        if (nNameEnd == std::string::npos) {
            nNameEnd = pathText.size();
        }
        nRootEnd = nNameEnd;
        rootPath = pathText.substr(0, nNameEnd);
        rootDisplay = pathText.substr(nPrefixLen, nNameEnd - nPrefixLen);
        if ((rootDisplay.size() == 2) && (rootDisplay[1] == ':')) {
            bDriveRoot = true;
        }
    }
    else if (IsDirSeparator(pathText[0])) {
        //UNC: \\\\server\\share\\...
        size_t nServerEnd = pathText.find_first_of("\\/", 2);
        if (nServerEnd == std::string::npos) {
            nRootEnd = pathText.size();
            rootPath = pathText;
            rootDisplay = pathText;
        }
        else {
            size_t nShareEnd = pathText.find_first_of("\\/", nServerEnd + 1);
            if (nShareEnd == std::string::npos) {
                nShareEnd = pathText.size();
            }
            nRootEnd = nShareEnd;
            rootPath = pathText.substr(0, nShareEnd);
            rootDisplay = rootPath;
        }
    }
    else {
        // Drive root: C:\\...
        nRootEnd = 2;
        rootPath = pathText.substr(0, 2);
        rootDisplay = rootPath;
        bDriveRoot = true;
    }

    // Root segment
    AddressBarPathSegment rootSegment;
    rootSegment.m_fullPath = rootPath;
    if (!rootPath.empty() && !IsDirSeparator(rootPath.back())) {
        rootSegment.m_fullPath += FilePath::GetPathSeparator();
    }
    if (bDriveRoot) {
        // Query volume name (drive letters with the \\\\?\\ prefix use a normal path for the query)
        std::string diskPath = rootPath;
        if (StartsWithNoCase(diskPath, "\\\\?\\")) {
            diskPath = diskPath.substr(4);
        }
        if ((diskPath.size() == 2) && (diskPath[1] == ':')) {
            diskPath += FilePath::GetPathSeparator();
        }
        DiskUtils::DiskInfo diskInfo;
        DiskUtils::GetLogicalDriveInfo(diskPath, diskInfo);
        if (!diskInfo.m_volumeName.empty()) {
            // Volume names usually include the drive letter (e.g. "Local Disk (C:)"); prefer the volume name
            rootDisplay = diskInfo.m_volumeName;
        }
    }
    rootSegment.m_displayName = rootDisplay;
    rootSegment.m_bRoot = true;
    rootSegment.m_bDrive = bDriveRoot;
    rootSegment.m_bComputer = false;
    segments.push_back(rootSegment);

    // Subpaths under the root path
    std::string currentPath = rootSegment.m_fullPath;
    for (const std::string& part : SplitPathComponents(pathText, nRootEnd)) {
        currentPath += part;
        AddressBarPathSegment segment;
        segment.m_fullPath = currentPath;
        segment.m_displayName = part;
        segment.m_bRoot = false;
        segment.m_bDrive = false;
        segment.m_bComputer = false;
        segments.push_back(segment);
        currentPath += FilePath::GetPathSeparator();
    }
#else
    // Unix: root is "/"
    AddressBarPathSegment rootSegment;
    rootSegment.m_fullPath = "/";
    rootSegment.m_displayName = "/";
    rootSegment.m_bRoot = true;
    rootSegment.m_bDrive = false;
    rootSegment.m_bComputer = false;
    segments.push_back(rootSegment);

    std::string currentPath = "/";
    for (const std::string& part : SplitPathComponents(pathText, 0)) {
        currentPath += part;
        AddressBarPathSegment segment;
        segment.m_fullPath = currentPath;
        segment.m_displayName = part;
        segment.m_bRoot = false;
        segment.m_bDrive = false;
        segment.m_bComputer = false;
        segments.push_back(segment);
        currentPath += FilePath::GetPathSeparator();
    }
#endif
}

}//namespace ui
