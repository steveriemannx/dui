#ifndef UI_UTILS_FILEUTIL_H_
#define UI_UTILS_FILEUTIL_H_

#include "dui/Utils/FilePath.h"

namespace ui
{

/** File read/write utility class (all static functions)
 *  Provides reading an entire file or file header data in binary mode, and writing binary data, wide-string data, and narrow-string data;
 *  all functions do not throw exceptions and return true on success and false on failure.
 */
class DUI_API FileUtil
{
public:
    /** Reads the file contents (the entire file)
    * @param [in] filePath Local file path (absolute path)
    * @param [out] fileData Output parameter, file data read as binary; the buffer is cleared before reading
    * @return true on success (also true for an empty file, when fileData is empty); false if opening the file fails or the read length is incomplete
    */
    static bool ReadFileData(const FilePath& filePath, std::vector<uint8_t>& fileData);

    /** Reads the file header data (partial contents)
    * @param [in] filePath Local file path (absolute path)
    * @param [in] nReadSize Number of bytes to read (must be greater than 0; if greater than the actual file length, the actual file length is read)
    * @param [out] fileHeaderData Output parameter, file header data read as binary; the buffer is cleared before reading
    * @return true on success (also true for an empty file, when fileHeaderData is empty);
    *         false if nReadSize is 0, opening the file fails, or the read length is incomplete
    */
    static bool ReadFileHeaderData(const FilePath& filePath, uint32_t nReadSize, std::vector<uint8_t>& fileHeaderData);

    /** Reads the file contents (the entire file) into a caller-provided buffer, avoiding the extra memory copy of an intermediate buffer
    * @param [in] filePath Local file path (absolute path)
    * @param [in] buffer Buffer that receives the data (allocated by the caller)
    * @param [in] bufferSize Buffer size in bytes (must be greater than 0)
    * @param [out] nReadSize Actual number of bytes read
    * @return true if reading succeeds and fills bufferSize bytes; false if a parameter is invalid, opening the file fails, or the read length is incomplete
    */
    static bool ReadFileDataToBuffer(const FilePath& filePath, void* buffer, size_t bufferSize, size_t& nReadSize);

    /** Writes file contents (binary data)
    * @param [in] filePath Local file path (absolute path)
    * @param [in] fileData File data, written byte-for-byte as-is
    * @return true on success (also true when creating an empty file with empty fileData); false if opening the file fails or the written length is incomplete
    */
    static bool WriteFileData(const FilePath& filePath, const std::vector<uint8_t>& fileData);

    /** Writes file contents (wide-string data)
    * @param [in] filePath Local file path (absolute path)
    * @param [in] fileData File data, written as-is using the character type (UTF-16 on Windows, UTF-32 on other platforms),
    *                      with no encoding conversion and no BOM written
    * @return true on success (also true when creating an empty file with empty fileData); false if opening the file fails or the written length is incomplete
    */
    static bool WriteFileData(const FilePath& filePath, const std::wstring& fileData);

    /** Writes file contents (narrow-string data)
    * @param [in] filePath Local file path (absolute path)
    * @param [in] fileData File data, written byte-for-byte as-is, with no encoding conversion and no BOM written
    * @return true on success (also true when creating an empty file with empty fileData); false if opening the file fails or the written length is incomplete
    */
    static bool WriteFileData(const FilePath& filePath, const std::string& fileData);
};

}

#endif // UI_UTILS_FILEUTIL_H_
