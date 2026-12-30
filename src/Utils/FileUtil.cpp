#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringConvert.h"
#include <stdio.h>
#include <cstring>

namespace ui
{

/** Open a file (uses the wide-character API on Windows and the native-encoding API on other platforms)
* The narrow-character file API on Windows can only handle paths in the local ANSI code page. When a path contains characters
* that cannot be represented by the ANSI code page (for example, when the program is installed in a Chinese directory and the system code page is not Chinese),
* the path obtained from NativePathA() may be empty or have lost content, causing file opening to fail;
* whereas FilePath internally stores the path in UTF-16, so using the wide-character API directly handles any path correctly.
* @param [in] filePath File path
* @param [in] mode Open mode, e.g. "rb", "w+b"
* @return Returns the file pointer on success, or nullptr on failure
*/
static FILE* OpenFileForPath(const FilePath& filePath, const char* mode)
{
    ASSERT(!filePath.IsEmpty());
    if (filePath.IsEmpty()) {
        return nullptr;
    }
    FILE* f = nullptr;
#ifdef DUI_BUILD_FOR_WIN
    // Windows platform: use the wide-character API to avoid opening failures caused by non-ANSI characters in the path
    const std::wstring modeW(mode, mode + strlen(mode));
    ::_wfopen_s(&f, filePath.ToStringW().c_str(), modeW.c_str());
#else
    f = ::fopen(filePath.ToString().c_str(), mode);
#endif
    return f;
}

bool FileUtil::ReadFileData(const FilePath& filePath, std::vector<uint8_t>& fileData)
{
    // Clear the output data first so that an empty file does not return true while retaining the caller's stale data from a previous call
    fileData.clear();
    bool isReadOk = false;
    FILE* f = OpenFileForPath(filePath, "rb");

    if (f != nullptr) {
        isReadOk = true;
        // Use the 64-bit file length API to avoid failures obtaining sizes of files larger than 2GB with 32-bit ftell
#ifdef DUI_BUILD_FOR_WIN
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = ::_ftelli64(f);
        ::fseek(f, 0, SEEK_SET);
#else
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = (int64_t)::ftello(f);
        ::fseek(f, 0, SEEK_SET);
#endif
        if (fileSize > 0) {
            fileData.resize((size_t)fileSize);
            size_t readLen = ::fread(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(readLen == fileData.size());
            if (readLen != fileData.size()) {
                fileData.clear();
                isReadOk = false;
            }
        }
        ::fclose(f);
    }
    return isReadOk;
}

bool FileUtil::ReadFileHeaderData(const FilePath& filePath, uint32_t nReadSize, std::vector<uint8_t>& fileHeaderData)
{
    ASSERT(nReadSize > 0);
    if (nReadSize == 0) {
        return false;
    }
    // Clear the output data first so that an empty file does not return true while retaining the caller's stale data from a previous call
    fileHeaderData.clear();
    bool isReadOk = false;
    FILE* f = OpenFileForPath(filePath, "rb");

    if (f != nullptr) {
        isReadOk = true;
        // Use the 64-bit file length API to avoid failures obtaining sizes of files larger than 2GB with 32-bit ftell
#ifdef DUI_BUILD_FOR_WIN
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = ::_ftelli64(f);
        ::fseek(f, 0, SEEK_SET);
#else
        ::fseek(f, 0, SEEK_END);
        const int64_t fileSize = (int64_t)::ftello(f);
        ::fseek(f, 0, SEEK_SET);
#endif
        if (fileSize > 0) {
            if ((uint64_t)nReadSize > (uint64_t)fileSize) {
                nReadSize = (uint32_t)fileSize;
            }
            fileHeaderData.resize((size_t)nReadSize);
            size_t readLen = ::fread(fileHeaderData.data(), 1, fileHeaderData.size(), f);
            ASSERT_UNUSED_VARIABLE(readLen == fileHeaderData.size());
            if (readLen != fileHeaderData.size()) {
                fileHeaderData.clear();
                isReadOk = false;
            }
        }
        ::fclose(f);
    }
    return isReadOk;
}

bool FileUtil::ReadFileDataToBuffer(const FilePath& filePath, void* buffer, size_t bufferSize, size_t& nReadSize)
{
    nReadSize = 0;
    ASSERT(buffer != nullptr);
    if ((buffer == nullptr) || (bufferSize == 0)) {
        return false;
    }
    FILE* f = OpenFileForPath(filePath, "rb");
    if (f == nullptr) {
        return false;
    }
    const size_t readLen = ::fread(buffer, 1, bufferSize, f);
    ::fclose(f);
    nReadSize = readLen;
    return readLen == bufferSize;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const std::vector<uint8_t>& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        // For empty content, the file has been successfully created (or truncated to empty), so writing should be considered successful
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            size_t nWriteLen = ::fwrite(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const std::wstring& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        // For empty content, the file has been successfully created (or truncated to empty), so writing should be considered successful
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            // Write according to the actual size of the character type to avoid data truncation on non-Windows platforms (where wchar_t is 4 bytes)
            size_t nWriteLen = ::fwrite(fileData.data(), sizeof(std::wstring::value_type), fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

bool FileUtil::WriteFileData(const FilePath& filePath, const std::string& fileData)
{
    bool isWriteOk = false;
    FILE* f = OpenFileForPath(filePath, "w+b");

    if (f != nullptr) {
        // For empty content, the file has been successfully created (or truncated to empty), so writing should be considered successful
        isWriteOk = fileData.empty();
        if (!fileData.empty()) {
            size_t nWriteLen = ::fwrite(fileData.data(), 1, fileData.size(), f);
            ASSERT_UNUSED_VARIABLE(nWriteLen == fileData.size());
            if (nWriteLen == fileData.size()) {
                isWriteOk = true;
            }
        }
        ::fclose(f);
    }
    return isWriteOk;
}

}//namespace ui
