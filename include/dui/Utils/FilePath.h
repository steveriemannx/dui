#ifndef UI_UTILS_FILE_PATH_H_
#define UI_UTILS_FILE_PATH_H_

#include "dui/dui_defs.h"
#include <filesystem>
#include <string>
#include <vector>

namespace ui
{
/** File path (wraps std::filesystem::path; none of the functions throw exceptions)
 *  Main features:
 *  1. Construct paths from UTF8 or UTF16 strings, and convert between UTF8, UTF16 and native encoding;
 *  2. Determine whether a path is relative/absolute, check whether a file or directory exists, and get file size;
 *  3. Normalize paths, append/remove trailing path separators, and join and compare paths.
 *  Note: On Windows the path separator is backslash "\\"; on other platforms it is forward slash "/"; string-based path joining does not add a separator automatically.
 */
class DUI_API FilePath
{
public:
    FilePath();
    FilePath(const FilePath&);
    FilePath(FilePath&&);
    ~FilePath();
    FilePath& operator=(const FilePath&);
    FilePath& operator=(FilePath&&) noexcept;

    /** Construct a path from a string (the path is not treated as normalized)
    * @param [in] filePath Path string, UTF8 encoding (may be an empty string for an empty path)
    */
    explicit FilePath(const std::string& filePath);

    /** Construct a path from a string (the path is not treated as normalized)
    * @param [in] filePath Path string, UTF16 encoding (may be an empty string for an empty path)
    */
    explicit FilePath(const std::wstring& filePath);

    /** Construct a path from a string
    * @param [in] filePath Path string, UTF8 encoding (may be an empty string for an empty path)
    * @param [in] bLexicallyNormal true if the path is already normalized (for example, after calling lexically_normal),
    *                              false if not normalized; this flag is only used for state propagation and Debug assertions, and does not affect the constructed path
    */
    FilePath(const std::string& filePath, bool bLexicallyNormal);

    /** Construct a path from a string
    * @param [in] filePath Path string, UTF16 encoding (may be an empty string for an empty path)
    * @param [in] bLexicallyNormal true if the path is already normalized (for example, after calling lexically_normal),
    *                              false if not normalized; this flag is only used for state propagation and Debug assertions, and does not affect the constructed path
    */
    FilePath(const std::wstring& filePath, bool bLexicallyNormal);

    /** Swap data with another object
    * @param [in,out] r The other path object to swap with
    */
    void Swap(FilePath& r);

public:
    /** Whether the path is empty
    * @return Returns true if the path is empty (not set)
    */
    bool IsEmpty() const noexcept;

    /** Whether the path is a relative path
    * @return Returns true if the path is relative
    */
    bool IsRelativePath() const noexcept;

    /** Whether the path is an absolute path
    * @return Returns true if the path is absolute
    */
    bool IsAbsolutePath() const noexcept;

    /** Whether the path corresponds to an existing file or directory in the local file system
    * @return Returns true if the file or directory exists; returns false if it does not exist, access is denied, or status cannot be obtained
    */
    bool IsExistsPath() const noexcept;

    /** Whether the path corresponds to an existing file in the local file system (excluding directories)
    * @return Returns true if a regular file exists; returns false if it does not exist, is a directory, or status cannot be obtained
    */
    bool IsExistsFile() const noexcept;

    /** Whether the path corresponds to an existing directory in the local file system (excluding files)
    * @return Returns true if the directory exists; returns false if it does not exist, is a file, or status cannot be obtained
    */
    bool IsExistsDirectory() const noexcept;

    /** Get the file size
    * @return Returns the file size (unit: bytes); returns 0 if the path does not exist, is a directory, or cannot be queried
    */
    uint64_t GetFileSize() const noexcept;

    /** Get the path separator (character)
    * @return Returns the native path separator: '\\' on Windows, '/' on other platforms
    */
    static std::string::value_type GetPathSeparator();

    /** Get the path separator (string)
    * @return Returns the native path separator string: "\\" on Windows, "/" on other platforms
    */
    static std::string GetPathSeparatorStr();

    /** Get the path as an Ansi-encoded (MBCS) string
    * @return On Windows returns an Ansi-encoded (MBCS) string; on other platforms returns a UTF8-encoded string;
    *         returns an empty string if the path is empty
    * @note This interface is only for third-party libraries or system calls that require narrow-character paths. On Windows,
    *       if the path contains characters that cannot be represented by the system Ansi code page, the converted content is lost (possibly resulting in an empty string),
    *       so apart from the above scenarios, prefer ToStringW()/ToString() with wide-character interfaces.
    */
    std::string NativePathA() const;

    /** Compatibility alias for NativePathA() (the pre-d93c1a97 name). */
    std::string NativePath() const { return NativePathA(); }

#ifdef DUI_UNICODE
    /** Convert to a string (UTF16 encoding)
    * @return Returns a reference to the UTF16-encoded string (directly references internal path data, no temporary string is created)
    */
    const std::string& ToString() const;
#else
#ifdef DUI_BUILD_FOR_WIN
    /** Convert to a string (UTF8 encoding)
    * @return Returns a UTF8-encoded string (converted from the internal UTF16 path); returns an empty string if the path is empty
    */
    std::string ToString() const;
#else
    /** Convert to a string (UTF8 encoding)
    * @return Returns a reference to the UTF8-encoded string (directly references internal path data, no temporary string is created)
    */
    const std::string& ToString() const;
#endif
#endif

    /** Convert to a string (UTF16 encoding)
    * @return Returns a UTF16-encoded string (UTF8 paths on other platforms are converted to UTF16); returns an empty string if the path is empty
    */
    std::wstring ToStringW() const;

    /** Convert to a string (UTF8 encoding)
    * @return Returns a UTF8-encoded string (UTF16 paths on Windows are converted to UTF8); returns an empty string if the path is empty
    */
    std::string ToStringA() const;

    /** Get the file name part of the current path (UTF16 encoding/UTF8 encoding)
    * @return Returns the file name (without the directory part); returns an empty string if the path is empty or ends with a path separator
    */
    std::string GetFileName() const;

    /** Get the file extension part of the current path (UTF16 encoding/UTF8 encoding)
    * @return Returns the extension including the leading "." (for example ".txt", case preserved); returns an empty string if there is no extension or the path is empty
    */
    std::string GetFileExtension() const;

    /** Get the parent path
    * @return Returns the parent path; returns an empty path if the current path is empty or has no parent
    */
    FilePath GetParentPath() const;

public:
    /** Ensure the path ends with a separator (backslash "\\" on Windows, forward slash "/" on other platforms)
    *   For example, on Windows: "C:\\abc" becomes "C:\\abc\\"; an empty path is left unchanged
    */
    void FormatPathAsDirectory();

    /** Remove the trailing path separator
    *   For example, on Windows: "C:\\abc\\" becomes "C:\\abc"
    *   If removing it leaves only a drive letter (such as "C:") or root directory (such as "\\"), the original path is kept unchanged to avoid changing its meaning
    */
    void TrimRightPathSeparator();

    /** Normalize the path by normalizing separator ("/\\.") characters, ensuring the directory ends with a separator (for directories, absolute paths only)
     *  On Windows the path ends with backslash "\\"; on other platforms it ends with forward slash "/"
     *  On Windows, forward slashes "/" are replaced with backslashes "\\"; on other platforms, backslashes "\\" are replaced with forward slashes "/"
     *  Relative path segments ("." and "..") in the path are also normalized and removed to form an absolute path
     *  Note: relative paths are not normalized as above; only separators are converted to the platform preferred form; an empty path is left unchanged
     */
    void NormalizeDirectoryPath();

    /** Normalize separator ("/\\.") characters in the path (for files and directories, absolute paths only)
     *  On Windows, forward slashes "/" are replaced with backslashes "\\"; on other platforms, backslashes "\\" are replaced with forward slashes "/"
     *  Relative path segments ("." and "..") in the path are also normalized and removed to form an absolute path
     *  Note: relative paths are not normalized as above; only separators are converted to the platform preferred form; an empty path is left unchanged
     */
    void NormalizeFilePath();

    /** Remove the file name, keeping only the containing directory (an empty path is left unchanged)
    */
    void RemoveFileName() noexcept;

    /** Whether the current directory is a subdirectory of another directory
    * @param [in] parentPath Parent directory (the path is normalized and ensured to end with a path separator before comparison)
    * @return Returns true if it is a subdirectory; returns false if either path is empty or it is not a subdirectory of parentPath after normalization;
    *         comparison is case-insensitive on Windows/macOS and case-sensitive on Linux/FreeBSD
    */
    bool IsSubDirectory(const FilePath& parentPath) const;

    /** Get the list of parent directories
    * @param [out] parentPathList Output parameter; parent directories are appended to the end of the list (existing content is not cleared);
    *                              elements are full paths ordered from the root directory to the immediate parent, excluding the current path itself; an empty path is left unchanged
    */
    void GetParentPathList(std::vector<FilePath>& parentPathList) const;

    /** Assign a path
    * @param [in] rightPath Right-hand path string; encoding follows std::string type: UTF8 or UTF16
    * @return Returns a reference to this object; the path is marked as not normalized after assignment
    */
    FilePath& operator = (const std::string& rightPath);

    /** Join paths: combine the current path with the right-hand path to produce a new path
    * @param [in] rightPath Right-hand path; if it is an absolute path, the current path is replaced by it
    * @return Returns a reference to this object; the joined path is marked as not normalized
    */
    FilePath& JoinFilePath(const FilePath& rightPath);

    /** Join paths: combine the current path with the right-hand path to produce a new path (same as JoinFilePath)
    * @param [in] rightPath Right-hand path; if it is an absolute path, the current path is replaced by it
    * @return Returns a reference to this object; the joined path is marked as not normalized
    */
    FilePath& operator /= (const FilePath& rightPath);

    /** Concatenate two paths into one (as strings; no path separator is inserted between them)
    * @param [in] rightPath Right-hand path
    * @return Returns a reference to this object; the concatenated path is marked as not normalized
    */
    FilePath& operator += (const FilePath& rightPath);

    /** Concatenate two paths into one (as strings; no path separator is inserted between them)
    * @param [in] rightPath Right-hand path string; encoding follows std::string type: UTF8 or UTF16
    * @return Returns a reference to this object; the concatenated path is marked as not normalized
    */
    FilePath& operator += (const std::string& rightPath);

    /** Comparison operators (compare character by character using std::filesystem::path comparison rules; absolute paths should be normalized first, with an assertion check in Debug mode)
    * @param [in] otherPath The other path to compare with
    * @return operator != returns whether the paths differ; operator == returns whether the paths are equal;
    *         operator < returns whether the current path is lexicographically less than otherPath
    */
    bool operator != (const FilePath& otherPath) const noexcept;
    bool operator == (const FilePath& otherPath) const noexcept;
    bool operator < (const FilePath& otherPath) const noexcept;

    /** Compute the hash value of the path
    * @return Returns the hash value of the path; returns 0 if the path is empty
    */
    size_t HashValue() const noexcept;

    /** Clear the path data
    */
    void Clear() noexcept;

private:
    /** File path (wide UTF16 string on Windows, narrow UTF8 string on other platforms)
    */
    std::filesystem::path m_filePath;

    /** Whether the file path has been normalized
    */
    bool m_bLexicallyNormal = false;
};

}

// Define a hash algorithm for FilePath so it can be used as a key in hash-table-based containers
namespace std {
    template <> struct hash<ui::FilePath> {
        size_t operator()(const ui::FilePath& p) const {
            return p.HashValue();
        }
    };
}

#endif // UI_UTILS_FILE_PATH_H_
