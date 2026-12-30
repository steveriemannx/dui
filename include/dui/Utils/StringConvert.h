#ifndef UI_UTILS_STRING_CONVERT_H_
#define UI_UTILS_STRING_CONVERT_H_

#include "dui/dui_defs.h"

namespace ui
{
/** String encoding conversion helper class, with the following features:
*  1. Supports conversion among UTF8, UTF16, and UTF32 encodings;
*  2. Supports conversion between std::wstring (UTF16 on Windows, UTF32 on other platforms) and UTF8;
*  3. Supports conversion between std::string (the internal string type, determined by DUI_UNICODE) and UTF8 or wide strings;
*  4. On Windows, supports conversion between local ANSI encoding (or a specified code page) and Unicode;
*  5. Provides validation interfaces for UTF8/UTF16/UTF32.
*  Note: Conversion uses strict mode: returns an empty string when input is null or length is 0;
*        returns an empty string on invalid source bytes (including overlong encodings, surrogate-range code points, code points above U+10FFFF, and lone surrogates);
*        if the source string ends with an incomplete multibyte sequence, the valid converted prefix is preserved.
*/
class DUI_API StringConvert
{
public:
    /** Converts a UTF8 string to a UTF16 string
    * @param [in] utf8 Source string (UTF8 encoded), either std::string or a character pointer plus length
    * @param [in] length Source string length (UTF8 byte count, excluding the trailing '\0')
    * @return Returns the converted UTF16 string, or an empty string if input is empty or contains invalid bytes
    */
    static std::basic_string<DUTF16Char> UTF8ToUTF16(const DUTF8Char* utf8, size_t length);
    static std::basic_string<DUTF16Char> UTF8ToUTF16(const std::string& utf8);

    /** Converts a UTF8 string to std::wstring
    * @param [in] utf8 Source string (UTF8 encoded), either std::string or a character pointer plus length
    * @param [in] length Source string length (UTF8 byte count, excluding the trailing '\0')
    * @return Returns the converted wide string (UTF16 on Windows, UTF32 on other platforms),
    *         or an empty string if input is empty or contains invalid bytes
    */
    static std::wstring UTF8ToWString(const std::string& utf8);
    static std::wstring UTF8ToWString(const DUTF8Char* utf8, size_t length);

    /** Converts a UTF16 string to a UTF8 string
    * @param [in] utf16 Source string (UTF16 encoded), either std::basic_string or a character pointer plus length
    * @param [in] length Source string length (UTF16 character count, excluding the trailing '\0')
    * @return Returns the converted UTF8 string, or an empty string if input is empty or contains invalid surrogates
    */
    static std::string UTF16ToUTF8(const DUTF16Char* utf16, size_t length);
    static std::string UTF16ToUTF8(const std::basic_string<DUTF16Char>& utf16);

    /** Converts a UTF16 string to std::wstring
    * @param [in] utf16 Source string (UTF16 encoded), either std::basic_string or a character pointer plus length
    * @param [in] length Source string length (UTF16 character count, excluding the trailing '\0')
    * @return Returns the converted wide string (UTF16 on Windows, UTF32 on other platforms),
    *         or an empty string if input is empty or contains invalid surrogates
    */
    static std::wstring UTF16ToWString(const DUTF16Char* utf16, size_t length);
    static std::wstring UTF16ToWString(const std::basic_string<DUTF16Char>& utf16);

    /** Converts a std::wstring to a UTF8 string
    * @param [in] wstr Source string (UTF16 on Windows, UTF32 on other platforms)
    * @return Returns the converted UTF8 string, or an empty string if input is empty or contains invalid code points
    */
    static std::string WStringToUTF8(const std::wstring& wstr);

    /** Converts a std::wstring to a UTF16 string
    * @param [in] wstr Source string (UTF16 on Windows, UTF32 on other platforms)
    * @return Returns the converted UTF16 string, or an empty string if input is empty or contains invalid code points
    */
    static std::basic_string<DUTF16Char> WStringToUTF16(const std::wstring& wstr);

    /** Converts a std::string to a UTF8 string
    * @param [in] str Source string
    * @return When given std::wstring, returns the converted UTF8 string;
    *         when given std::string, returns it by reference without conversion (the caller must keep str valid while in use; do not pass temporaries)
    */
    static std::string TToUTF8(const std::wstring& str);
    static const std::string& TToUTF8(const std::string& str);

    /** Converts a UTF8 string to std::string
    * @param [in] utf8 Source string (UTF8 encoded), either std::string or a character pointer plus length
    * @param [in] length Source string length (UTF8 byte count, excluding the trailing '\0')
    * @return Returns the converted std::string (UTF16 in Unicode mode; in non-Unicode mode, returns the string as UTF8 without conversion);
    *         returns an empty string when input is null or length is 0
    */
    static std::string UTF8ToT(const std::string& utf8);
    static std::string UTF8ToT(const DUTF8Char* utf8, size_t length);

    /** Converts a std::string to std::wstring
    * @param [in] str Source string
    * @return When given std::wstring, returns it by reference without conversion (the caller must keep str valid while in use; do not pass temporaries);
    *         when given std::string, returns the converted wide string
    */
    static const std::wstring& TToWString(const std::wstring& str);
    static std::wstring TToWString(const std::string& str);

    /** Converts a std::wstring to std::string
    * @param [in] wstr Source wide string
    * @return In Unicode mode, returns it by reference without conversion (the caller must keep wstr valid while in use);
    *         in non-Unicode mode, returns the string converted to UTF8
    */
#ifdef DUI_UNICODE
    static const std::string& WStringToT(const std::wstring& wstr);
#else
    static std::string WStringToT(const std::wstring& wstr);
#endif

    /** Converts UTF8 to a UTF32 string
    * @param [in] utf8 Source string (UTF8 encoded), either std::string or a character pointer plus length
    * @param [in] length Source string length (UTF8 byte count, excluding the trailing '\0')
    * @return Returns the converted UTF32 string, or an empty string if input is empty or contains invalid bytes
    */
    static std::basic_string<DUTF32Char> UTF8ToUTF32(const DUTF8Char* utf8, size_t length);
    static std::basic_string<DUTF32Char> UTF8ToUTF32(const std::string& utf8);

    /** Converts UTF32 to a UTF8 string
    * @param [in] utf32 Source string (UTF32 encoded), either a character pointer plus length or std::basic_string
    * @param [in] length Source string length (UTF32 character count, excluding the trailing '\0')
    * @return Returns the converted UTF8 string, or an empty string if input is empty or contains invalid code points
    */
    static std::string UTF32ToUTF8(const DUTF32Char* utf32, size_t length);
    static std::string UTF32ToUTF8(const std::basic_string<DUTF32Char>& utf32);

    /** Converts UTF16 to a UTF32 string
    * @param [in] utf16 Source string (UTF16 encoded), either std::basic_string or a character pointer plus length
    * @param [in] length Source string length (UTF16 character count, excluding the trailing '\0')
    * @return Returns the converted UTF32 string, or an empty string if input is empty or contains invalid surrogates
    */
    static std::basic_string<DUTF32Char> UTF16ToUTF32(const DUTF16Char* utf16, size_t length);
    static std::basic_string<DUTF32Char> UTF16ToUTF32(const std::basic_string<DUTF16Char>& utf16);

    /** Converts UTF32 to a UTF16 string
    * @param [in] utf32 Source string (UTF32 encoded), either std::basic_string or a character pointer plus length
    * @param [in] length Source string length (UTF32 character count, excluding the trailing '\0')
    * @return Returns the converted UTF16 string, or an empty string if input is empty or contains invalid code points
    */
    static std::basic_string<DUTF16Char> UTF32ToUTF16(const DUTF32Char* utf32, size_t length);
    static std::basic_string<DUTF16Char> UTF32ToUTF16(const std::basic_string<DUTF32Char>& utf32);

    /** Converts a std::wstring to a UTF32 string
    * @param [in] wstr Source wide string
    * @return Returns the converted UTF32 string, or an empty string if input is empty or contains invalid code points
    */
    static std::basic_string<DUTF32Char> WStringToUTF32(const std::wstring& wstr);

    /** Converts a UTF32 string to std::wstring
    * @param [in] utf32 Source string (UTF32 encoded), either a character pointer plus length or std::basic_string
    * @param [in] length Source string length (UTF32 character count, excluding the trailing '\0')
    * @return Returns the converted wide string, or an empty string if input is empty or contains invalid code points
    */
    static std::wstring UTF32ToWString(const DUTF32Char* utf32, size_t length);
    static std::wstring UTF32ToWString(const std::basic_string<DUTF32Char>& utf32);

public:
    /** Validates whether a byte stream is valid UTF8
    * @param [in] data Data start address; must not be nullptr
    * @param [in] length Data length (bytes)
    * @return Returns true if valid; returns false if data is nullptr, length is 0, or the data contains overlong encodings / surrogate-range encodings / code points above U+10FFFF / truncated sequences
    */
    static bool IsValidUTF8(const DUTF8Char* data, size_t length);

    /** Validates whether a UTF16 string is valid
    * @param [in] data Data start address; must not be nullptr
    * @param [in] length Data length (UTF16 code units)
    * @return Returns true if valid; returns false if data is nullptr, length is 0, or the data contains lone surrogates
    */
    static bool IsValidUTF16(const DUTF16Char* data, size_t length);

    /** Validates whether a UTF32 string is valid
    * @param [in] data Data start address; must not be nullptr
    * @param [in] length Data length (UTF32 code units)
    * @return Returns true if valid; returns false if data is nullptr, length is 0, or the data contains surrogate-range code points or code points above U+10FFFF
    */
    static bool IsValidUTF32(const DUTF32Char* data, size_t length);

public:
#ifdef DUI_BUILD_FOR_WIN
    /** Converts local ANSI encoding, UTF8, etc. to Unicode encoding
    * @param [in] input Source string (multibyte encoding)
    * @param [in] code_page Code page of the source string, default CP_ACP (local ANSI encoding)
    * @param [in] bStrict Whether to strictly validate invalid characters: true returns an empty string on invalid bytes; false replaces them with replacement characters
    * @return Returns the converted Unicode (wide-character) string, or an empty string if conversion fails or input is empty
    */
    static std::wstring MBCSToUnicode(const std::string& input, int32_t code_page = CP_ACP, bool bStrict = false);

    /** Converts local ANSI encoding, UTF8, etc. to Unicode encoding (character pointer plus length version; the trailing 2 distinguishes the overload)
    * @param [in] input Source string (multibyte encoding)
    * @param [in] inputSize Source string length (bytes, excluding the trailing '\0')
    * @param [in] code_page Code page of the source string, default CP_ACP (local ANSI encoding)
    * @param [in] bStrict Whether to strictly validate invalid characters: true returns an empty string on invalid bytes; false replaces them with replacement characters
    * @return Returns the converted Unicode (wide-character) string, or an empty string if conversion fails or input is empty
    */
    static std::wstring MBCSToUnicode2(const char* input, size_t inputSize, int32_t code_page = CP_ACP, bool bStrict = false);

    /** Converts Unicode encoding to local ANSI encoding, UTF8, etc.
    * @param [in] input Source wide string
    * @param [in] code_page Target code page, default CP_ACP (local ANSI encoding)
    * @param [in] bStrict Whether to strictly validate invalid characters: true returns an empty string on invalid code points; false replaces them with replacement characters
    *                    Note: This parameter applies only to CP_UTF8(65001) and GB18030(54936); other code pages ignore it
    * @return Returns the converted multibyte string, or an empty string if conversion fails or input is empty
    */
    static std::string UnicodeToMBCS(const std::wstring& input, int32_t code_page = CP_ACP, bool bStrict = false);

    /** Converts a local ANSI-encoded string to std::string
    * @param [in] input Source string (local ANSI encoding)
    * @param [in] code_page Code page of the source string, default CP_ACP (local ANSI encoding)
    * @return Returns the converted std::string (UTF16 in Unicode mode, UTF8 in non-Unicode mode)
    */
    static std::string MBCSToT(const std::string& input, int32_t code_page = CP_ACP);

    /** Converts a std::string to a local ANSI-encoded string
    * @param [in] input Source string
    * @param [in] code_page Target code page, default CP_ACP (local ANSI encoding)
    * @return Returns the string encoded in the specified code page
    */
    static std::string TToMBCS(const std::string& input, int32_t code_page = CP_ACP);

    /** String type used by window-related Win32 APIs (SetWindowText/CreateWindowEx/MessageBox, etc.)
    * In Unicode builds: std::wstring (UTF16), matching Win32 W-suffixed APIs;
    * In non-Unicode builds: std::string (local ANSI encoding), matching Win32 A-suffixed APIs.
    * Used with Win32 API names without A/W suffixes (e.g. ::SetWindowText)
    * to guarantee that in any build mode the encoding passed to a Win32 API matches exactly what that API expects.
    */
#if defined(UNICODE) || defined(_UNICODE)
    typedef std::wstring DWindowText;
#else
    typedef std::string DWindowText;
#endif

    /** Converts std::string to the string type required by window-related Win32 APIs (encoding matches the API's A/W variant)
    * @param [in] input Source string (std::string; UTF8 encoded in non-Unicode mode)
    * @return Returns the converted string
    */
    static DWindowText ToWindowText(const std::string& input);

    /** Converts a string returned by window-related Win32 APIs (e.g. GetWindowText) to std::string
    * @param [in] input Source string (encoding matches the API's A/W variant); may be nullptr
    * @return Returns the converted UTF-8 std::string
    */
    static std::string FromWindowText(const DWindowText::value_type* input);
#endif //DUI_BUILD_FOR_WIN
};

} //namespace ui

#endif // UI_UTILS_STRING_CONVERT_H_
