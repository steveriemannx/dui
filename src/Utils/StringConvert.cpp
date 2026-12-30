#include "dui/Utils/StringConvert.h"
#include "third_party/convert_utf/ConvertUTF.h"
#include <vector>
#include <cstring>
#include <climits>
#include <limits>

namespace ui
{
namespace
{
/** Check whether size * unitSize would overflow the length calculation
*/
bool IsSizeOverflow(size_t size, size_t unitSize)
{
    return size > (std::numeric_limits<size_t>::max() / unitSize);
}

/** Copy UTF16 code units into a DUTF16Char string (avoids type punning)
*/
std::basic_string<DUTF16Char> MakeUTF16String(const std::vector<llvm::UTF16>& buffer, size_t count)
{
    std::basic_string<DUTF16Char> result;
    result.resize(count);
    if (count > 0) {
        static_assert(sizeof(DUTF16Char) == sizeof(llvm::UTF16), "DUTF16Char size mismatch");
        memcpy(&result[0], buffer.data(), count * sizeof(DUTF16Char));
    }
    return result;
}

/** Copy UTF32 code units into a DUTF32Char string (avoids type punning)
*/
std::basic_string<DUTF32Char> MakeUTF32String(const std::vector<llvm::UTF32>& buffer, size_t count)
{
    std::basic_string<DUTF32Char> result;
    result.resize(count);
    if (count > 0) {
        static_assert(sizeof(DUTF32Char) == sizeof(llvm::UTF32), "DUTF32Char size mismatch");
        memcpy(&result[0], buffer.data(), count * sizeof(DUTF32Char));
    }
    return result;
}

/** Copy UTF8 code units into a std::string
*/
std::string MakeUTF8String(const std::vector<llvm::UTF8>& buffer, size_t count)
{
    std::string result;
    result.resize(count);
    if (count > 0) {
        memcpy(&result[0], buffer.data(), count);
    }
    return result;
}

/** Copy DUTF16Char input into UTF16 code units (avoids type punning)
*/
std::vector<llvm::UTF16> CopyToUTF16(const DUTF16Char* data, size_t length)
{
    std::vector<llvm::UTF16> units(length);
    if (length > 0) {
        static_assert(sizeof(DUTF16Char) == sizeof(llvm::UTF16), "DUTF16Char size mismatch");
        memcpy(units.data(), data, length * sizeof(llvm::UTF16));
    }
    return units;
}

/** Copy DUTF32Char input into UTF32 code units (avoids type punning)
*/
std::vector<llvm::UTF32> CopyToUTF32(const DUTF32Char* data, size_t length)
{
    std::vector<llvm::UTF32> units(length);
    if (length > 0) {
        static_assert(sizeof(DUTF32Char) == sizeof(llvm::UTF32), "DUTF32Char size mismatch");
        memcpy(units.data(), data, length * sizeof(llvm::UTF32));
    }
    return units;
}

}//namespace

std::basic_string<DUTF16Char> StringConvert::UTF8ToUTF16(const DUTF8Char* utf8, size_t length)
{
    if ((utf8 == nullptr) || (length == 0)) {
        return std::basic_string<DUTF16Char>();
    }
    if (IsSizeOverflow(length, sizeof(llvm::UTF16))) {
        return std::basic_string<DUTF16Char>();
    }
    // Each UTF-8 byte converts to at most one UTF-16 code unit, so length is a sufficient upper bound for the output buffer
    std::vector<llvm::UTF16> buffer(length);
    const llvm::UTF8* srcBegin = reinterpret_cast<const llvm::UTF8*>(utf8);
    const llvm::UTF8* srcEnd = srcBegin + length;
    llvm::UTF16* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF8toUTF16(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::basic_string<DUTF16Char>();
    }
    // On conversionOK or sourceExhausted (incomplete sequence at the end), keep the valid converted portion
    return MakeUTF16String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::basic_string<DUTF16Char> StringConvert::UTF8ToUTF16(const std::string& utf8)
{
    return UTF8ToUTF16(utf8.c_str(), utf8.length());
}

std::wstring StringConvert::UTF8ToWString(const std::string& utf8)
{
    return UTF8ToWString(utf8.c_str(), utf8.length());
}

std::wstring StringConvert::UTF8ToWString(const DUTF8Char* utf8, size_t length)
{
#if defined(WCHAR_T_IS_UTF16)
    return UTF8ToUTF16(utf8, length);
#else
    return UTF8ToUTF32(utf8, length);
#endif
}

std::string StringConvert::UTF16ToUTF8(const DUTF16Char* utf16, size_t length)
{
    if ((utf16 == nullptr) || (length == 0)) {
        return std::string();
    }
    // Each UTF-16 code unit converts to at most 3 bytes of UTF-8 (a surrogate pair of 2 units converts to 4 bytes), so 3 * length is an upper bound for the output buffer
    if (IsSizeOverflow(length, 3)) {
        return std::string();
    }
    const std::vector<llvm::UTF16> src = CopyToUTF16(utf16, length);
    std::vector<llvm::UTF8> buffer(length * 3);
    const llvm::UTF16* srcBegin = src.data();
    const llvm::UTF16* srcEnd = srcBegin + src.size();
    llvm::UTF8* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF16toUTF8(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::string();
    }
    return MakeUTF8String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::string StringConvert::UTF16ToUTF8(const std::basic_string<DUTF16Char>& utf16)
{
    return UTF16ToUTF8(utf16.c_str(), utf16.length());
}

std::wstring StringConvert::UTF16ToWString(const DUTF16Char* utf16, size_t length)
{
    if ((utf16 == nullptr) || (length == 0)) {
        return std::wstring();
    }
#if defined(WCHAR_T_IS_UTF16)
    static_assert(sizeof(DUTF16Char) == sizeof(std::wstring::value_type), "DUTF16Char size mismatch");
    // Lone surrogates have no corresponding Unicode code point and are treated as invalid input
    if (!IsValidUTF16(utf16, length)) {
        return std::wstring();
    }
    return std::wstring(utf16, length);
#else
    // Non-Windows platforms: wchar_t is 32-bit; convert to UTF32 first
    return UTF32ToWString(UTF16ToUTF32(utf16, length));
#endif
}

std::wstring StringConvert::UTF16ToWString(const std::basic_string<DUTF16Char>& utf16)
{
    return UTF16ToWString(utf16.c_str(), utf16.length());
}

std::string StringConvert::WStringToUTF8(const std::wstring& wstr)
{
#if defined(WCHAR_T_IS_UTF16)
    static_assert(sizeof(DUTF16Char) == sizeof(std::wstring::value_type), "DUTF16Char size mismatch");
    return UTF16ToUTF8(wstr.c_str(), wstr.length());
#else
    static_assert(sizeof(DUTF32Char) == sizeof(std::wstring::value_type), "DUTF32Char size mismatch");
    return UTF32ToUTF8(wstr.c_str(), wstr.length());
#endif
}

std::basic_string<DUTF16Char> StringConvert::WStringToUTF16(const std::wstring& wstr)
{
#if defined(WCHAR_T_IS_UTF16)
    static_assert(sizeof(DUTF16Char) == sizeof(std::wstring::value_type), "DUTF16Char size mismatch");
    return std::basic_string<DUTF16Char>(wstr);
#else
    static_assert(sizeof(DUTF32Char) == sizeof(std::wstring::value_type), "DUTF32Char size mismatch");
    return UTF32ToUTF16(wstr.c_str(), wstr.length());
#endif
}

std::string StringConvert::TToUTF8(const std::wstring& str)
{
    return StringConvert::WStringToUTF8(str);
}

const std::string& StringConvert::TToUTF8(const std::string& str)
{
    return str;
}

std::string StringConvert::UTF8ToT(const DUTF8Char* utf8, size_t length)
{
    if ((utf8 == nullptr) || (length == 0)) {
        return std::string();
    }
#ifdef DUI_UNICODE
    return StringConvert::UTF8ToUTF16(utf8, length);
#else
    return std::string(utf8, length);
#endif
}

std::string StringConvert::UTF8ToT(const std::string& utf8)
{
#ifdef DUI_UNICODE
    return StringConvert::UTF8ToWString(utf8);
#else
    return utf8;
#endif
}

const std::wstring& StringConvert::TToWString(const std::wstring& str)
{
    return str;
}

std::wstring StringConvert::TToWString(const std::string& str)
{
    return StringConvert::UTF8ToWString(str);
}

#ifdef DUI_UNICODE
const std::string& StringConvert::WStringToT(const std::wstring& wstr)
{
    return wstr;
}
#else
std::string StringConvert::WStringToT(const std::wstring& wstr)
{
    return StringConvert::WStringToUTF8(wstr);
}
#endif

std::basic_string<DUTF32Char> StringConvert::UTF8ToUTF32(const DUTF8Char* utf8, size_t length)
{
    if ((utf8 == nullptr) || (length == 0)) {
        return std::basic_string<DUTF32Char>();
    }
    // Each UTF-8 byte converts to at most one UTF-32 code unit, so length is a sufficient upper bound for the output buffer
    if (IsSizeOverflow(length, sizeof(llvm::UTF32))) {
        return std::basic_string<DUTF32Char>();
    }
    std::vector<llvm::UTF32> buffer(length);
    const llvm::UTF8* srcBegin = reinterpret_cast<const llvm::UTF8*>(utf8);
    const llvm::UTF8* srcEnd = srcBegin + length;
    llvm::UTF32* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF8toUTF32(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::basic_string<DUTF32Char>();
    }
    return MakeUTF32String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::basic_string<DUTF32Char> StringConvert::UTF8ToUTF32(const std::string& utf8)
{
    return UTF8ToUTF32(utf8.c_str(), utf8.length());
}

std::string StringConvert::UTF32ToUTF8(const DUTF32Char* utf32, size_t length)
{
    if ((utf32 == nullptr) || (length == 0)) {
        return std::string();
    }
    // Each UTF-32 code unit converts to at most 4 bytes of UTF-8, so 4 * length is an upper bound for the output buffer
    if (IsSizeOverflow(length, 4)) {
        return std::string();
    }
    const std::vector<llvm::UTF32> src = CopyToUTF32(utf32, length);
    std::vector<llvm::UTF8> buffer(length * 4);
    const llvm::UTF32* srcBegin = src.data();
    const llvm::UTF32* srcEnd = srcBegin + src.size();
    llvm::UTF8* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF32toUTF8(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::string();
    }
    return MakeUTF8String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::string StringConvert::UTF32ToUTF8(const std::basic_string<DUTF32Char>& utf32)
{
    return UTF32ToUTF8(utf32.c_str(), utf32.length());
}

std::basic_string<DUTF32Char> StringConvert::UTF16ToUTF32(const DUTF16Char* utf16, size_t length)
{
    if ((utf16 == nullptr) || (length == 0)) {
        return std::basic_string<DUTF32Char>();
    }
    // Each UTF-16 code unit converts to at most one UTF-32 code unit (a surrogate pair of 2 units converts to 1), so length is an upper bound for the output buffer
    if (IsSizeOverflow(length, sizeof(llvm::UTF32))) {
        return std::basic_string<DUTF32Char>();
    }
    const std::vector<llvm::UTF16> src = CopyToUTF16(utf16, length);
    std::vector<llvm::UTF32> buffer(length);
    const llvm::UTF16* srcBegin = src.data();
    const llvm::UTF16* srcEnd = srcBegin + src.size();
    llvm::UTF32* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF16toUTF32(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::basic_string<DUTF32Char>();
    }
    return MakeUTF32String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::basic_string<DUTF32Char> StringConvert::UTF16ToUTF32(const std::basic_string<DUTF16Char>& utf16)
{
    return UTF16ToUTF32(utf16.c_str(), utf16.length());
}

std::basic_string<DUTF16Char> StringConvert::UTF32ToUTF16(const DUTF32Char* utf32, size_t length)
{
    if ((utf32 == nullptr) || (length == 0)) {
        return std::basic_string<DUTF16Char>();
    }
    // Each UTF-32 code unit converts to at most 2 UTF-16 code units (a surrogate pair), so 2 * length is an upper bound for the output buffer
    if (IsSizeOverflow(length, 2 * sizeof(llvm::UTF16))) {
        return std::basic_string<DUTF16Char>();
    }
    const std::vector<llvm::UTF32> src = CopyToUTF32(utf32, length);
    std::vector<llvm::UTF16> buffer(length * 2);
    const llvm::UTF32* srcBegin = src.data();
    const llvm::UTF32* srcEnd = srcBegin + src.size();
    llvm::UTF16* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF32toUTF16(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::basic_string<DUTF16Char>();
    }
    return MakeUTF16String(buffer, static_cast<size_t>(dstBegin - buffer.data()));
}

std::basic_string<DUTF16Char> StringConvert::UTF32ToUTF16(const std::basic_string<DUTF32Char>& utf32)
{
    return UTF32ToUTF16(utf32.c_str(), utf32.length());
}

std::basic_string<DUTF32Char> StringConvert::WStringToUTF32(const std::wstring& wstr)
{
#if defined(WCHAR_T_IS_UTF16)
    static_assert(sizeof(DUTF16Char) == sizeof(std::wstring::value_type), "DUTF16Char size mismatch");
    return UTF16ToUTF32(wstr.c_str(), wstr.length());
#else
    static_assert(sizeof(DUTF32Char) == sizeof(std::wstring::value_type), "DUTF32Char size mismatch");
    return std::basic_string<DUTF32Char>(wstr);
#endif
}

std::wstring StringConvert::UTF32ToWString(const DUTF32Char* utf32, size_t length)
{
    if ((utf32 == nullptr) || (length == 0)) {
        return std::wstring();
    }
#if defined(WCHAR_T_IS_UTF16)
    // Each UTF-32 code unit converts to at most 2 UTF-16 code units (a surrogate pair), so 2 * length is an upper bound for the output buffer
    if (IsSizeOverflow(length, 2 * sizeof(llvm::UTF16))) {
        return std::wstring();
    }
    const std::vector<llvm::UTF32> src = CopyToUTF32(utf32, length);
    std::vector<llvm::UTF16> buffer(length * 2);
    const llvm::UTF32* srcBegin = src.data();
    const llvm::UTF32* srcEnd = srcBegin + src.size();
    llvm::UTF16* dstBegin = buffer.data();
    const llvm::ConversionResult result = llvm::ConvertUTF32toUTF16(&srcBegin,
                                                                   srcEnd,
                                                                   &dstBegin,
                                                                   buffer.data() + buffer.size(),
                                                                   llvm::strictConversion);
    if ((result == llvm::sourceIllegal) || (result == llvm::targetExhausted)) {
        return std::wstring();
    }
    static_assert(sizeof(DUTF16Char) == sizeof(std::wstring::value_type), "DUTF16Char size mismatch");
    std::wstring utf16;
    const size_t count = static_cast<size_t>(dstBegin - buffer.data());
    utf16.resize(count);
    if (count > 0) {
        memcpy(&utf16[0], buffer.data(), count * sizeof(DUTF16Char));
    }
    return utf16;
#else
    // Non-Windows platforms: wchar_t is 32-bit UTF32 encoding; validate code points first, then copy directly
    for (size_t i = 0; i < length; ++i) {
        const uint32_t codePoint = static_cast<uint32_t>(utf32[i]);
        if ((codePoint > 0x10FFFF) || ((codePoint >= 0xD800) && (codePoint <= 0xDFFF))) {
            return std::wstring();
        }
    }
    static_assert(sizeof(DUTF32Char) == sizeof(std::wstring::value_type), "DUTF32Char size mismatch");
    return std::wstring(utf32, length);
#endif
}

std::wstring StringConvert::UTF32ToWString(const std::basic_string<DUTF32Char>& utf32)
{
    return UTF32ToWString(utf32.c_str(), utf32.length());
}

bool StringConvert::IsValidUTF8(const DUTF8Char* data, size_t length)
{
    if ((data == nullptr) || (length == 0)) {
        return false;
    }
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(data);
    size_t i = 0;
    while (i < length) {
        const uint32_t lead = bytes[i];
        if ((lead & 0x80) == 0) {
            ++i;
            continue;
        }
        uint32_t codePoint = 0;
        size_t followCount = 0;
        if ((lead & 0xE0) == 0xC0) {
            codePoint = lead & 0x1F;
            followCount = 1;
        }
        else if ((lead & 0xF0) == 0xE0) {
            codePoint = lead & 0x0F;
            followCount = 2;
        }
        else if ((lead & 0xF8) == 0xF0) {
            codePoint = lead & 0x07;
            followCount = 3;
        }
        else {
            return false;
        }
        if ((i + followCount) >= length) {
            return false;
        }
        for (size_t j = 1; j <= followCount; ++j) {
            const uint32_t next = bytes[i + j];
            if ((next & 0xC0) != 0x80) {
                return false;
            }
            codePoint = (codePoint << 6) | (next & 0x3F);
        }
        if ((followCount == 1) && (codePoint < 0x80)) {
            return false;
        }
        if ((followCount == 2) && (codePoint < 0x800)) {
            return false;
        }
        if ((followCount == 3) && (codePoint < 0x10000)) {
            return false;
        }
        if ((codePoint >= 0xD800) && (codePoint <= 0xDFFF)) {
            return false;
        }
        if (codePoint > 0x10FFFF) {
            return false;
        }
        i += followCount + 1;
    }
    return true;
}

bool StringConvert::IsValidUTF16(const DUTF16Char* data, size_t length)
{
    if ((data == nullptr) || (length == 0)) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        const uint32_t value = static_cast<uint16_t>(data[i]);
        if ((value >= 0xD800) && (value <= 0xDBFF)) {
            // High surrogate: must be followed by a low surrogate
            if ((i + 1) >= length) {
                return false;
            }
            const uint32_t next = static_cast<uint16_t>(data[i + 1]);
            if ((next < 0xDC00) || (next > 0xDFFF)) {
                return false;
            }
            ++i;
        }
        else if ((value >= 0xDC00) && (value <= 0xDFFF)) {
            // A low surrogate cannot appear alone
            return false;
        }
    }
    return true;
}

bool StringConvert::IsValidUTF32(const DUTF32Char* data, size_t length)
{
    if ((data == nullptr) || (length == 0)) {
        return false;
    }
    for (size_t i = 0; i < length; ++i) {
        const uint32_t codePoint = static_cast<uint32_t>(data[i]);
        if ((codePoint > 0x10FFFF) || ((codePoint >= 0xD800) && (codePoint <= 0xDFFF))) {
            return false;
        }
    }
    return true;
}

#ifdef DUI_BUILD_FOR_WIN
std::wstring StringConvert::MBCSToUnicode(const std::string& input, int32_t code_page, bool bStrict)
{
    return MBCSToUnicode2(input.c_str(), input.size(), code_page, bStrict);
}

std::wstring StringConvert::MBCSToUnicode2(const char* input, size_t inputSize, int32_t code_page, bool bStrict)
{
    std::wstring output;
    if ((input == nullptr) || (inputSize == 0)) {
        return output;
    }
    // Avoid truncation when the length exceeds the maximum int value
    if (inputSize > static_cast<size_t>(INT_MAX)) {
        return output;
    }
    const UINT flags = bStrict ? MB_ERR_INVALID_CHARS : 0;
    // MultiByteToWideChar returns 0 on failure (never a negative value)
    const int length = ::MultiByteToWideChar(code_page, flags, input, static_cast<int>(inputSize), nullptr, 0);
    if (length <= 0) {
        return output;
    }
    output.resize(length);
    const int written = ::MultiByteToWideChar(code_page, flags, input, static_cast<int>(inputSize),
                                              &output[0], static_cast<int>(output.size()));
    if (written <= 0) {
        output.clear();
    }
    return output;
}

std::string StringConvert::MBCSToT(const std::string& input, int32_t code_page)
{
    std::string output;
#ifdef DUI_UNICODE
    output = MBCSToUnicode(input, code_page);
#else
    std::wstring temp = MBCSToUnicode(input, code_page);
    output = WStringToUTF8(temp);
#endif
    return output;
}

std::string StringConvert::UnicodeToMBCS(const std::wstring& input, int32_t code_page, bool bStrict)
{
    std::string output;
    if (input.empty()) {
        return output;
    }
    if (input.size() > static_cast<size_t>(INT_MAX)) {
        return output;
    }
    // WC_ERR_INVALID_CHARS is only valid for UTF-8 (65001) and GB18030 (54936); ignore this flag for other code pages
    const bool useStrictFlag = bStrict && ((code_page == CP_UTF8) || (code_page == 54936));
    const UINT flags = useStrictFlag ? WC_ERR_INVALID_CHARS : 0;
    // WideCharToMultiByte returns 0 on failure (never a negative value)
    const int length = ::WideCharToMultiByte(code_page, flags, input.c_str(), static_cast<int>(input.size()),
                                             nullptr, 0, nullptr, nullptr);
    if (length <= 0) {
        return output;
    }
    output.resize(length);
    const int written = ::WideCharToMultiByte(code_page, flags, input.c_str(), static_cast<int>(input.size()),
                                              &output[0], static_cast<int>(output.size()), nullptr, nullptr);
    if (written <= 0) {
        output.clear();
    }
    return output;
}

std::string StringConvert::TToMBCS(const std::string& input, int32_t code_page)
{
    std::string output;
#ifdef DUI_UNICODE
    output = UnicodeToMBCS(input, code_page);
#else
    std::wstring temp = UTF8ToWString(input);
    output = UnicodeToMBCS(temp, code_page);
#endif
    return output;
}

StringConvert::DWindowText StringConvert::ToWindowText(const std::string& input)
{
#if defined(UNICODE) || defined(_UNICODE)
    // Unicode builds use the W Win32 APIs, which take UTF-16.
    return UTF8ToWString(input);
#else
    // Non-Unicode builds use the A Win32 APIs, which take local ANSI text.
    return TToMBCS(input);
#endif
}

std::string StringConvert::FromWindowText(const DWindowText::value_type* input)
{
    if (input == nullptr) {
        return std::string();
    }
#if defined(UNICODE) || defined(_UNICODE)
    // Unicode builds receive UTF-16 from the W Win32 APIs; strings stay UTF-8.
    return WStringToUTF8(input);
#else
    // Non-Unicode builds receive local ANSI text; convert it back to UTF-8.
    return MBCSToT(DWindowText(input));
#endif
}

#endif //DUI_BUILD_FOR_WIN

} //namespace ui
