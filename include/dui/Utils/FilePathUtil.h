#ifndef UI_UTILS_FILE_PATH_UTIL_H_
#define UI_UTILS_FILE_PATH_UTIL_H_

#include "dui/Utils/FilePath.h"

namespace ui
{
/** Helper class for path operations (all static functions)
 *  Provides common path operations such as path joining, path normalization, directory creation, file extension retrieval, and program directory retrieval;
 *  No function throws exceptions; on failure they return an empty path or false.
 */
class DUI_API FilePathUtil
{
public:
    /** Join two paths to generate a new path, used for path concatenation
    * @param [in] path1 First path (base path)
    * @param [in] path2 Second path; if it is an absolute path, the result uses path2 directly, otherwise it is appended after path1
    * @return Returns the new joined path (when path2 has no root path, the necessary path separator is added automatically)
    */
    static FilePath JoinFilePath(const FilePath& path1, const FilePath& path2);

    /** Normalize separators and "."/".." in a path (for files; supports absolute and relative paths)
    * @param [in] filePath Path to normalize
    * @return Returns the new normalized path; returns an empty path on exception
    */
    static FilePath NormalizeFilePath(const FilePath& filePath);

    /** Normalize separators and "."/".." in a path (for files; supports absolute and relative paths)
    * @param [in] filePath Path string to normalize; encoding follows the std::string type: UTF-8 or UTF-16 encoding
    * @return Returns the new normalized string (encoding matches the input argument); returns an empty string on exception
    */
    static std::string NormalizeFilePath(const std::string& filePath);

    /** Create a directory (does not include multiple levels)
    * @param [in] filePath Directory to create (the parent directory must already exist)
    * @return Returns true on success; returns false when the directory already exists, filePath is empty, or an exception occurs
    */
    static bool CreateOneDirectory(const std::string& filePath);

    /** Create a directory (including multiple levels of subdirectories)
    * @param [in] filePath Directory to create; intermediate directories are created level by level when missing from the path
    * @return Returns true on success; returns false when the directory already exists, filePath is empty, or an exception occurs
    */
    static bool CreateDirectories(const std::string& filePath);

    /** Get the extension portion of the file name in the file path (UTF-16 / UTF-8 encoding)
    * @param [in] filePath File path
    * @return Returns the file extension, without ".", converted to uppercase; returns an empty string when there is no extension or the path ends with a separator
    */
    static std::string GetFileExtension(const std::string& filePath);

    /** Get the directory containing the current process's program
    * @return Returns the obtained directory; returns an empty path when retrieval fails on Windows, and falls back to the current working directory on other platforms
    */
    static FilePath GetCurrentModuleDirectory();

#ifdef DUI_BUILD_FOR_MACOS
    /** Get the directory containing the current process's app bundle resources (macOS only)
    * @return Returns the obtained directory; returns an empty path when retrieval fails
    */
    static FilePath GetBundleResourcesPath();
#endif
};

} // namespace ui

#endif // UI_UTILS_FILE_PATH_UTIL_H_
