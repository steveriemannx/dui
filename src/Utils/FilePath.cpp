#include "dui/Utils/FilePath.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>

namespace ui
{
FilePath::FilePath() = default;

FilePath::FilePath(const std::string& filePath) :
#ifdef DUI_BUILD_FOR_WIN
    m_filePath(StringConvert::UTF8ToWString(filePath)),
#else
    m_filePath(filePath),
#endif
    m_bLexicallyNormal(false)
{
}

FilePath::FilePath(const FilePath&) = default;
FilePath::FilePath(FilePath&&) = default;
FilePath::~FilePath() = default;
FilePath& FilePath::operator=(const FilePath&) = default;
FilePath& FilePath::operator=(FilePath&&) noexcept = default;

FilePath::FilePath(const std::wstring& filePath) :
#ifdef DUI_BUILD_FOR_WIN
    m_filePath(filePath),
#else
    m_filePath(StringConvert::WStringToUTF8(filePath)),
#endif
    m_bLexicallyNormal(false)
{
}

FilePath::FilePath(const std::string& filePath, bool bLexicallyNormal):
#ifdef DUI_BUILD_FOR_WIN
    m_filePath(StringConvert::UTF8ToWString(filePath)),
#else
    m_filePath(filePath),
#endif
    m_bLexicallyNormal(bLexicallyNormal)
{
}

FilePath::FilePath(const std::wstring& filePath, bool bLexicallyNormal) :
#ifdef DUI_BUILD_FOR_WIN
    m_filePath(filePath),
#else
    m_filePath(StringConvert::WStringToUTF8(filePath)),
#endif
    m_bLexicallyNormal(bLexicallyNormal)
{
}

void FilePath::Swap(FilePath& r)
{
    m_filePath.swap(r.m_filePath);
    std::swap(m_bLexicallyNormal, r.m_bLexicallyNormal);
}

bool FilePath::IsEmpty() const noexcept
{
    return m_filePath.empty();
}

bool FilePath::IsRelativePath() const noexcept
{
    return m_filePath.is_relative();
}

bool FilePath::IsAbsolutePath() const noexcept
{
    return m_filePath.is_absolute();
}

bool FilePath::IsExistsPath() const noexcept
{
    std::error_code errorCode;
    std::filesystem::file_status fileStatus = std::filesystem::status(m_filePath, errorCode);
    if (errorCode.value() != 0) {
        return false;
    }
    return std::filesystem::is_regular_file(fileStatus) || std::filesystem::is_directory(fileStatus);
}

bool FilePath::IsExistsFile() const noexcept
{
    std::error_code errorCode;
    std::filesystem::file_status fileStatus = std::filesystem::status(m_filePath, errorCode);
    if (errorCode.value() != 0) {
        return false;
    }
    return std::filesystem::is_regular_file(fileStatus);
}

bool FilePath::IsExistsDirectory() const noexcept
{
    std::error_code errorCode;
    std::filesystem::file_status fileStatus = std::filesystem::status(m_filePath, errorCode);
    if (errorCode.value() != 0) {
        return false;
    }
    return std::filesystem::is_directory(fileStatus);
}

uint64_t FilePath::GetFileSize() const noexcept
{
    std::error_code errorCode;
    uintmax_t fileSize = std::filesystem::file_size(m_filePath, errorCode);
    if (errorCode.value() != 0) {
        return 0;
    }
    return (uint64_t)fileSize;
}

std::string::value_type FilePath::GetPathSeparator()
{
#ifdef DUI_BUILD_FOR_WIN
    return '\\';
#else
    return '/';
#endif
}

std::string FilePath::GetPathSeparatorStr()
{
#ifdef DUI_BUILD_FOR_WIN
    return "\\";
#else
    return "/";
#endif
}

std::string FilePath::NativePathA() const
{
    if (m_filePath.empty()) {
        return std::string();
    }
#ifdef DUI_BUILD_FOR_WIN
    // Convert to a string in the native encoding type
    return StringConvert::UnicodeToMBCS(m_filePath.native());
#else
    return m_filePath.native();
#endif
}

#ifdef DUI_UNICODE
const std::string& FilePath::ToString() const
{
    return m_filePath.native();
}
#else
#ifdef DUI_BUILD_FOR_WIN
std::string FilePath::ToString() const
{
    if (m_filePath.empty()) {
        return std::string();
    }
    return StringConvert::WStringToUTF8(m_filePath.native());
}
#else
const std::string& FilePath::ToString() const
{
    return m_filePath.native();
}
#endif
#endif

std::wstring FilePath::ToStringW() const
{
#ifdef DUI_BUILD_FOR_WIN
    return m_filePath.native();
#else
    return StringConvert::UTF8ToWString(m_filePath.native());
#endif
}
 
std::string FilePath::ToStringA() const
{
    if (m_filePath.empty()) {
        return std::string();
    }
#ifdef DUI_BUILD_FOR_WIN
    return StringConvert::WStringToUTF8(m_filePath.native());
#else
    return m_filePath.native();
#endif
}

std::string FilePath::GetFileName() const
{
    if (m_filePath.empty()) {
        return std::string();
    }
#ifdef DUI_UNICODE
    return m_filePath.filename().native();
#else
    #ifdef DUI_BUILD_FOR_WIN
        return StringConvert::WStringToUTF8(m_filePath.filename().native());
    #else
        return m_filePath.filename().native();
    #endif
#endif
}

std::string FilePath::GetFileExtension() const
{
    if (m_filePath.empty()) {
        return std::string();
    }
#ifdef DUI_UNICODE
    return m_filePath.extension().native();
#else
    #ifdef DUI_BUILD_FOR_WIN
        return StringConvert::WStringToUTF8(m_filePath.extension().native());
    #else
        return m_filePath.extension().native();
    #endif
#endif
}

FilePath FilePath::GetParentPath() const
{
    FilePath filePath;
    if (m_filePath.empty()) {
        return filePath;
    }
    filePath.m_filePath = m_filePath.parent_path();
    filePath.m_bLexicallyNormal = m_bLexicallyNormal;
    return filePath;
}

void FilePath::FormatPathAsDirectory()
{
    // Ensure the last character of the path is a separator character
    const std::filesystem::path::string_type& filePath = m_filePath.native();
    if (!filePath.empty()) {
        if (filePath.back() != GetPathSeparator()) {
            // If the end is not a path separator, append a path separator
            m_filePath += GetPathSeparatorStr();
        }
    }    
}

void FilePath::TrimRightPathSeparator()
{
    if (m_filePath.empty()) {
        return;
    }
    const std::filesystem::path::string_type& str = m_filePath.native();
#ifdef DUI_BUILD_FOR_WIN
    if (str == L"/") {
#else
    if (str == "/") {
#endif
        return;
    }
    if (!str.empty() && str[str.size() - 1] == FilePath::GetPathSeparator()) {
        std::filesystem::path::string_type filePath = str.substr(0, str.size() - 1);
        // Avoid trimming a root directory (such as "C:\\" or a UNC share root) into a drive-relative path ("C:"), which would change path semantics
        if (filePath == m_filePath.root_name().native()) {
            return;
        }
        m_filePath = filePath;
    }
}

void FilePath::NormalizeDirectoryPath()
{
    if (!m_filePath.empty()) {
        // Path normalization
        NormalizeFilePath();

        // Ensure the last character of the path is a separator character
        FormatPathAsDirectory();
    }
}

void FilePath::NormalizeFilePath()
{
    try {
        // Only normalize absolute paths; normalizing relative paths produces incorrect results
        if (m_filePath.is_absolute()) {
#ifndef DUI_BUILD_FOR_WIN
            if (m_filePath.native().find('\\') != std::filesystem::path::string_type::npos) {
                std::filesystem::path::string_type oldValue = m_filePath.native();
                StringUtil::ReplaceAll("\\", "/", oldValue);
                m_filePath = oldValue;
            }
#endif
            m_filePath = m_filePath.lexically_normal();
            m_bLexicallyNormal = true;
        }
        else {
            // Replace "/" with "\\"
            m_filePath.make_preferred();
            m_bLexicallyNormal = false;
        }
    }
    catch (...) {
    }
}

void FilePath::RemoveFileName() noexcept
{
    m_filePath.remove_filename();
}

bool FilePath::IsSubDirectory(const FilePath& parentPath) const
{
    if (IsEmpty() || parentPath.IsEmpty()) {
        return false;
    }
    FilePath parent(parentPath);
    parent.NormalizeDirectoryPath();

    FilePath child(*this);
    child.NormalizeDirectoryPath();

    std::filesystem::path::string_type parentStr = parent.m_filePath.native();
    std::filesystem::path::string_type childStr = child.m_filePath.native();
    if (childStr.size() <= parentStr.size()) {
        return false;
    }
#if !defined (DUI_BUILD_FOR_LINUX_LIKE)
    // Windows/macOS file names are case-insensitive, while Linux/FreeBSD are case-sensitive
    parentStr = StringUtil::MakeLowerString(parentStr);
    childStr = StringUtil::MakeLowerString(childStr);
#endif
    return childStr.find(parentStr) == 0;
}

void FilePath::GetParentPathList(std::vector<FilePath>& parentPathList) const
{
    const std::filesystem::path& path = m_filePath;
    if (path.empty()) {
        return;
    }
    std::vector<std::filesystem::path> path_list;
    auto p = path.parent_path();
    auto rootPath = path.root_path();
    while (!p.empty()) {
        path_list.push_back(p);
        if (p == rootPath) {
            break;
        }
        p = p.parent_path();
        if (p == path_list.back()) {
            break;
        }
    }
    std::reverse(path_list.begin(), path_list.end());
    for (const auto& pathP : path_list) {
        FilePath parentPath;
        parentPath.m_filePath = pathP;
        parentPath.m_bLexicallyNormal = m_bLexicallyNormal;
        parentPathList.emplace_back(std::move(parentPath));
    }
}

FilePath& FilePath::operator = (const std::string& rightPath)
{
#ifdef DUI_UNICODE
    m_filePath = rightPath;
#else
#ifdef DUI_BUILD_FOR_WIN
    std::wstring rightPathW = StringConvert::UTF8ToWString(rightPath);
    m_filePath = rightPathW;
#else
    m_filePath = rightPath;
#endif
#endif
    m_bLexicallyNormal = false;
    return *this;
}

FilePath& FilePath::JoinFilePath(const FilePath& rightPath)
{
    if (&rightPath == this) {
        return *this;
    }
    m_filePath /= rightPath.m_filePath;
    m_bLexicallyNormal = false;
    return *this;
}

FilePath& FilePath::operator /= (const FilePath& rightPath)
{
    if (&rightPath == this) {
        return *this;
    }
    m_filePath /= rightPath.m_filePath;
    m_bLexicallyNormal = false;
    return *this;
}

FilePath& FilePath::operator += (const FilePath& rightPath)
{
    if (&rightPath == this) {
        // When concatenating with itself, the right path is the same object; copy it first before concatenating to avoid reading the same object during modification
        const std::filesystem::path rightPathCopy(rightPath.m_filePath);
        m_filePath += rightPathCopy;
    }
    else {
        m_filePath += rightPath.m_filePath;
    }
    m_bLexicallyNormal = false;
    return *this;
}

FilePath& FilePath::operator += (const std::string& rightPath)
{
#ifdef DUI_UNICODE
    m_filePath += rightPath;
#else
#ifdef DUI_BUILD_FOR_WIN
    std::wstring rightPathW = StringConvert::UTF8ToWString(rightPath);
    m_filePath += rightPathW;
#else
    m_filePath += rightPath;
#endif
#endif
    m_bLexicallyNormal = false;
    return *this;
}

bool FilePath::operator != (const FilePath& otherPath) const noexcept
{
    return m_filePath != otherPath.m_filePath;
}

bool FilePath::operator == (const FilePath& otherPath) const noexcept
{
    return m_filePath == otherPath.m_filePath;
}

bool FilePath::operator < (const FilePath& otherPath) const noexcept
{
#ifdef _DEBUG
    // For absolute paths, the normalized path should be used to avoid inconsistency
    if (m_filePath.is_absolute()) {
        ASSERT(m_bLexicallyNormal);
    }
    if (otherPath.m_filePath.is_absolute()) {
        ASSERT(otherPath.m_bLexicallyNormal);
    }
#endif
    return m_filePath < otherPath.m_filePath;
}

size_t FilePath::HashValue() const noexcept
{
    if (m_filePath.empty()) {
        return 0;
    }
    else {
        return std::filesystem::hash_value(m_filePath);
    }
}

void FilePath::Clear() noexcept
{
    m_filePath.clear();
    m_bLexicallyNormal = false;
}

}
