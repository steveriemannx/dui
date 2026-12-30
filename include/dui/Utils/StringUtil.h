#ifndef UI_UTILS_STRINGUTIL_H_
#define UI_UTILS_STRINGUTIL_H_

#include "dui/dui_defs.h"
#include <string>
#include <list>
#include <vector>

namespace ui
{
/** Helper class for string operations, mainly providing the following functionality:
 *  1. String formatting and replacement;
 *  2. Case conversion, trimming, splitting and joining;
 *  3. String comparison, and prefix, suffix and substring checks;
 *  4. Conversion between numeric values, booleans and strings.
 *  Note: Whitespace characters include ASCII space and ASCII control characters; wide-character versions also include the ideographic space (U+3000) and no-break space (U+00A0).
 */
class DUI_API StringUtil
{
public:
    /** Format a string (similar to C printf)
    * @param [in] format Format string, which may contain format specifiers such as %d and %s
    * @param [in] ... Variadic arguments corresponding one-to-one with the format specifiers in format
    * @return Returns the formatted string (the std::wstring version handles wide characters, the std::string version handles narrow characters)
    */
    static std::wstring Printf(const wchar_t *format, ...);
    static std::string Printf(const char* format, ...);

    /** Replace all occurrences of find in the string output with replace
    * @param [in] find String to be replaced; no replacement is performed when empty
    * @param [in] replace New string to replace it with
    * @param [in,out] output On input the original string, on output the string after replacement
    * @return Returns the actual number of replacements performed (the std::wstring version handles wide characters, the std::string version handles narrow characters)
    */
    static size_t ReplaceAll(const std::wstring& find, const std::wstring& replace, std::wstring& output);
    static size_t ReplaceAll(const std::string& find, const std::string& replace, std::string& output);

    /** Return a new string after replacement (does not modify the original string)
    * @param [in] input Original string
    * @param [in] find String to be replaced; returns input unchanged when empty
    * @param [in] replace New string to replace it with
    * @return Returns the new string after replacement
    */
    static std::wstring MakeReplaceAll(const std::wstring& input, const std::wstring& find, const std::wstring& replace);
    static std::string MakeReplaceAll(const std::string& input, const std::string& find, const std::string& replace);

    /** Return a new string after case-insensitive replacement (does not modify the original string)
    * @param [in] input Original string
    * @param [in] find String to be replaced; returns input unchanged when empty
    * @param [in] replace New string to replace it with
    * @return Returns the new string after replacement
    */
    static std::wstring MakeReplaceAllNoCase(const std::wstring& input, const std::wstring& find, const std::wstring& replace);
    static std::string MakeReplaceAllNoCase(const std::string& input, const std::string& find, const std::string& replace);

    /** Convert English letters in the string to lowercase (in-place modification)
    * @param [in,out] str String to convert (the std::string version handles narrow characters, the std::wstring version handles wide characters)
    */
    static void LowerString(std::string& str);
    static void LowerString(std::wstring& str);

    /** Convert English letters in the string to uppercase (in-place modification)
    * @param [in,out] str String to convert (the std::string version handles narrow characters, the std::wstring version handles wide characters)
    */
    static void UpperString(std::string& str);
    static void UpperString(std::wstring& str);

    /** Return a string with English letters converted to lowercase (does not modify the original string)
    * @param [in] str String to convert
    * @return Returns the converted new string (the std::wstring version handles wide characters, the std::string version handles narrow characters)
    */
    static std::wstring MakeLowerString(const std::wstring& str);
    static std::string MakeLowerString(const std::string& str);

    /** Return a string with English letters converted to uppercase (does not modify the original string)
    * @param [in] str String to convert
    * @return Returns the converted new string (the std::wstring version handles wide characters, the std::string version handles narrow characters)
    */
    static std::wstring MakeUpperString(const std::wstring& str);
    static std::string MakeUpperString(const std::string& str);

    /** Remove whitespace characters from the left side of the string
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with leading whitespace removed
    */
    static std::string TrimLeft(const char *input);

    /** Remove whitespace characters from the right side of the string
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with trailing whitespace removed
    */
    static std::string TrimRight(const char* input);

    /** Remove whitespace characters from both sides of the string
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with whitespace on both sides removed
    */
    static std::string Trim(const char* input);

    /** Remove whitespace characters from the left side of the string (in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::string& TrimLeft(std::string& input);

    /** Remove whitespace characters from the right side of the string (in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::string& TrimRight(std::string& input);

    /** Remove whitespace characters from both sides of the string (in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::string& Trim(std::string& input);

    /** Remove whitespace characters from the left side of the string (wide-character version)
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with leading whitespace removed
    */
    static std::wstring TrimLeft(const wchar_t* input);

    /** Remove whitespace characters from the right side of the string (wide-character version)
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with trailing whitespace removed
    */
    static std::wstring TrimRight(const wchar_t* input);

    /** Remove whitespace characters from both sides of the string (wide-character version)
    * @param [in] input String to process; may be nullptr (returns an empty string in that case)
    * @return Returns a new string with whitespace on both sides removed
    */
    static std::wstring Trim(const wchar_t* input);

    /** Remove whitespace characters from the left side of the string (wide-character version, in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::wstring& TrimLeft(std::wstring& input);

    /** Remove whitespace characters from the right side of the string (wide-character version, in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::wstring& TrimRight(std::wstring& input);

    /** Remove whitespace characters from both sides of the string (wide-character version, in-place modification)
    * @param [in,out] input String to process
    * @return Returns a reference to the processed string (i.e. input itself)
    */
    static std::wstring& Trim(std::wstring& input);

    /** Determine whether the string is empty (a nullptr pointer or a pointer to an empty string is considered empty)
    * @param [in] str String to check
    * @return Returns true if empty, otherwise false
    */
    static bool IsNullOrEmpty(const wchar_t* str);
    static bool IsNullOrEmpty(const char* str);
    static bool IsNullOrEmpty(const std::wstring& str);
    static bool IsNullOrEmpty(const std::string& str);

    /** Determine whether the string is empty or consists entirely of whitespace characters
    *      Whitespace character rules match Trim: ASCII space and ASCII control characters; for wide characters also the ideographic space and no-break space
    * @param [in] str String to check
    * @return Returns true if empty or all whitespace, otherwise false
    */
    static bool IsNullOrWhiteSpace(const wchar_t* str);
    static bool IsNullOrWhiteSpace(const char* str);
    static bool IsNullOrWhiteSpace(const std::wstring& str);
    static bool IsNullOrWhiteSpace(const std::string& str);

    /** Split the string by a set of delimiters; any character in delimitor is treated as a delimiter
    * @param [in] input String to split
    * @param [in] delimitor Delimiter set; each character is treated as a delimiter; when empty no split is performed and a list containing only input is returned
    * @param [in] keepEmpty Whether to keep empty substrings: when true, empty entries produced by consecutive delimiters and leading/trailing delimiters are kept;
    *                       when false, empty entries are discarded, fully consistent with the original implementation's behavior
    * @return Returns the list of substrings after splitting (the std::string version handles narrow characters, the std::wstring version handles wide characters)
    * Note: When keepEmpty is false, an empty input returns an empty list; when true, an empty input returns a list containing one empty string
    */
    static std::vector<std::string> Split(const std::string& input, const std::string& delimitor, bool keepEmpty = false);
    static std::vector<std::wstring> Split(const std::wstring& input, const std::wstring& delimitor, bool keepEmpty = false);

    /** Split the string by a delimiter string (unlike Split by a delimiter character set, here delimiter is matched as a whole, supporting multi-character delimiters)
    * @param [in] input String to split
    * @param [in] delimiter Delimiter string; when empty returns a list containing only input
    * @param [in] keepEmpty Whether to keep empty substrings: when true, empty entries produced by consecutive delimiters are kept; when false, empty entries are discarded
    * @return Returns the list of substrings after splitting
    */
    static std::vector<std::string> SplitByString(const std::string& input, const std::string& delimiter, bool keepEmpty);
    static std::vector<std::wstring> SplitByString(const std::wstring& input, const std::wstring& delimiter, bool keepEmpty);

    /** Split the string into lines (supports "\r\n", "\n" and "\r" line breaks)
    * @param [in] input String to split
    * @return Returns the list of lines: an empty line produced by a trailing newline is not kept, while empty lines in the middle are kept
    */
    static std::vector<std::string> SplitLines(const std::string& input);
    static std::vector<std::wstring> SplitLines(const std::wstring& input);

    /** Join multiple strings into one string
    * @param [in] parts List of strings to join
    * @param [in] separator Separator string placed between strings; may be empty
    * @return Returns the joined string; returns an empty string when parts is empty
    */
    static std::string Join(const std::vector<std::string>& parts, const std::string& separator);
    static std::wstring Join(const std::vector<std::wstring>& parts, const std::wstring& separator);

    /** Compare two strings for equality, ignoring case
    * @param [in] lhs Left-hand string
    * @param [in] rhs Right-hand string
    * @return Returns true if equal ignoring case, otherwise false
    *         (Overloads support std::wstring, std::string and their corresponding character pointers)
    */
    static bool IsEqualNoCase(const std::wstring& lhs, const std::wstring& rhs);
    static bool IsEqualNoCase(const wchar_t* lhs, const std::wstring& rhs);
    static bool IsEqualNoCase(const char* lhs, const std::string& rhs);
    static bool IsEqualNoCase(const std::wstring& lhs, const wchar_t* rhs);
    static bool IsEqualNoCase(const std::string& lhs, const std::string& rhs);
    static bool IsEqualNoCase(const std::string& lhs, const char* rhs);
    static bool IsEqualNoCase(const wchar_t* lhs, const wchar_t* rhs);
    static bool IsEqualNoCase(const char* lhs, const char* rhs);

    /** Determine whether the string starts with the specified prefix (case-sensitive)
    * @param [in] str String to check
    * @param [in] prefix Prefix string; returns true when empty
    * @return Returns true if it starts with the prefix, otherwise false
    */
    static bool StartsWith(const std::wstring& str, const std::wstring& prefix);
    static bool StartsWith(const std::string& str, const std::string& prefix);

    /** Determine whether the string starts with the specified prefix (case-insensitive)
    * @param [in] str String to check
    * @param [in] prefix Prefix string; returns true when empty
    * @return Returns true if it starts with the prefix, otherwise false
    */
    static bool StartsWithNoCase(const std::wstring& str, const std::wstring& prefix);
    static bool StartsWithNoCase(const std::string& str, const std::string& prefix);

    /** Determine whether the string ends with the specified suffix (case-sensitive)
    * @param [in] str String to check
    * @param [in] suffix Suffix string; returns true when empty
    * @return Returns true if it ends with the suffix, otherwise false
    */
    static bool EndsWith(const std::wstring& str, const std::wstring& suffix);
    static bool EndsWith(const std::string& str, const std::string& suffix);

    /** Determine whether the string ends with the specified suffix (case-insensitive)
    * @param [in] str String to check
    * @param [in] suffix Suffix string; returns true when empty
    * @return Returns true if it ends with the suffix, otherwise false
    */
    static bool EndsWithNoCase(const std::wstring& str, const std::wstring& suffix);
    static bool EndsWithNoCase(const std::string& str, const std::string& suffix);

    /** Determine whether the string contains the specified substring (case-insensitive)
    * @param [in] str String to check
    * @param [in] sub Substring to search for; returns true when empty
    * @return Returns true if it contains the substring, otherwise false
    */
    static bool ContainsNoCase(const std::wstring& str, const std::wstring& sub);
    static bool ContainsNoCase(const std::string& str, const std::string& sub);

    /** Compare strings, case-sensitive
    * @param [in] lhs Left-hand string; may be nullptr (treated as less than a non-empty string)
    * @param [in] rhs Right-hand string; may be nullptr (treated as less than a non-empty string)
    * @return Returns the comparison result: 0 means equal; greater than 0 means lhs > rhs; less than 0 means lhs < rhs
    */
    static int32_t StringCompare(const std::wstring& lhs, const std::wstring& rhs);
    static int32_t StringCompare(const wchar_t* lhs, const wchar_t* rhs);
    static int32_t StringCompare(const std::string& lhs, const std::string& rhs);
    static int32_t StringCompare(const char* lhs, const char* rhs);

    /** Compare strings, case-insensitive
    * @param [in] lhs Left-hand string; may be nullptr (treated as less than a non-empty string)
    * @param [in] rhs Right-hand string; may be nullptr (treated as less than a non-empty string)
    * @return Returns the comparison result: 0 means equal; greater than 0 means lhs > rhs; less than 0 means lhs < rhs
    */
    static int32_t StringICompare(const std::wstring& lhs, const std::wstring& rhs);
    static int32_t StringICompare(const wchar_t* lhs, const wchar_t* rhs);
    static int32_t StringICompare(const std::string& lhs, const std::string& rhs);
    static int32_t StringICompare(const char* lhs, const char* rhs);

    /** Convert an unsigned integer value to a string (decimal)
    * @param [in] value Integer value to convert
    * @return Returns the converted string: the W suffix returns std::wstring (wide characters), the A suffix returns std::string (narrow characters)
    */
    static std::wstring UInt64ToStringW(uint64_t value);
    static std::wstring UInt32ToStringW(uint32_t value);
    static std::string UInt64ToStringA(uint64_t value);
    static std::string UInt32ToStringA(uint32_t value);

    /** Convert a signed integer value to a string
    * @param [in] value Integer value to convert
    * @return Returns the converted string: the W suffix returns std::wstring (wide characters), the A suffix returns std::string (narrow characters)
    */
    static std::wstring Int64ToStringW(int64_t value);
    static std::wstring Int32ToStringW(int32_t value);
    static std::string Int64ToStringA(int64_t value);
    static std::string Int32ToStringA(int32_t value);

    /** Convert an integer value to a string (return type varies with encoding mode)
    * @param [in] value Integer value to convert
    * @return Returns the converted string: std::wstring when DUI_UNICODE is defined, otherwise std::string
    */
#ifdef DUI_UNICODE
    static std::wstring UInt64ToString(uint64_t value);
    static std::wstring UInt32ToString(uint32_t value);
    static std::wstring Int64ToString(int64_t value);
    static std::wstring Int32ToString(int32_t value);
#else
    static std::string UInt64ToString(uint64_t value);
    static std::string UInt32ToString(uint32_t value);
    static std::string Int64ToString(int64_t value);
    static std::string Int32ToString(int32_t value);
#endif

    /** Convert a boolean value to a string
    * @param [in] value Boolean value to convert
    * @return Returns "true" for true and "false" for false (return type varies with encoding mode)
    */
    static std::string BoolToString(bool value);

    /** Convert a floating-point number to a string (formatted with the specified number of decimal places)
    * @param [in] value Floating-point number to convert
    * @param [in] nPrecision Number of decimal places to keep, range 0~17; values outside the range are clamped to the boundary
    * @return Returns the formatted string (return type varies with encoding mode)
    */
    static std::string DoubleToString(double value, int32_t nPrecision);

    /** Convert a string to a 32-bit integer (decimal)
    * @param [in] str String to convert (std::wstring/std::string and their corresponding character pointers)
    * @return Returns the converted 32-bit integer; returns 0 when conversion fails
    * Note: Parse failure cannot be distinguished from a valid 0; use the overload with the pbOk parameter when a distinction is needed
    */
    static int32_t StringToInt32(const std::wstring& str);
    static int32_t StringToInt32(const std::wstring::value_type* str);
    static int32_t StringToInt32(const std::string& str);
    static int32_t StringToInt32(const std::string::value_type* str);

    /** Convert a string to a 32-bit signed integer (radix can be specified)
    * @param [in] str String to convert
    * @param [out] pEndPtr Returns a character pointer to the end of the parse; may be nullptr (when not needed)
    * @param [in] nRadix Radix, typically 2~36; 10 means decimal and 16 means hexadecimal
    * @return Returns the converted 32-bit signed integer; returns 0 when conversion fails
    */
    static int32_t StringToInt32(const wchar_t* str, wchar_t** pEndPtr, int32_t nRadix);
    static int32_t StringToInt32(const char* str, char** pEndPtr, int32_t nRadix);

    /** Convert a string to a 32-bit unsigned integer (radix can be specified)
    * @param [in] str String to convert
    * @param [out] pEndPtr Returns a character pointer to the end of the parse; may be nullptr (when not needed)
    * @param [in] nRadix Radix, typically 2~36; 10 means decimal and 16 means hexadecimal
    * @return Returns the converted 32-bit unsigned integer; returns 0 when conversion fails
    */
    static uint32_t StringToUInt32(const wchar_t* str, wchar_t** pEndPtr, int32_t nRadix);
    static uint32_t StringToUInt32(const char* str, char** pEndPtr, int32_t nRadix);

    /** Convert a string to a 64-bit integer (decimal)
    * @param [in] str String to convert (std::wstring/std::string and their corresponding character pointers)
    * @return Returns the converted 64-bit integer; returns 0 when conversion fails
    * Note: Parse failure cannot be distinguished from a valid 0; use the overload with the pbOk parameter when a distinction is needed
    */
    static int64_t StringToInt64(const std::wstring& str);
    static int64_t StringToInt64(const std::wstring::value_type* str);
    static int64_t StringToInt64(const std::string& str);
    static int64_t StringToInt64(const std::string::value_type* str);

    /** Convert a string to a 32-bit integer (decimal) and report whether parsing succeeded
    * @param [in] str String to convert (leading/trailing whitespace allowed)
    * @param [out] pbOk Parse result: true on success, false on failure; may be nullptr (when not needed)
    * @return Returns the converted 32-bit integer; returns 0 on parse failure or numeric overflow
    * Note: Parsing succeeds only when the entire string (after trimming whitespace) is a valid decimal integer
    */
    static int32_t StringToInt32(const std::wstring& str, bool* pbOk);
    static int32_t StringToInt32(const std::string& str, bool* pbOk);

    /** Convert a string to a 64-bit integer (decimal) and report whether parsing succeeded
    * @param [in] str String to convert (leading/trailing whitespace allowed)
    * @param [out] pbOk Parse result: true on success, false on failure; may be nullptr (when not needed)
    * @return Returns the converted 64-bit integer; returns 0 on parse failure or numeric overflow
    * Note: Parsing succeeds only when the entire string (after trimming whitespace) is a valid decimal integer
    */
    static int64_t StringToInt64(const std::wstring& str, bool* pbOk);
    static int64_t StringToInt64(const std::string& str, bool* pbOk);

    /** Convert a string to a floating-point value (decimal, double)
    * @param [in] str String to convert (std::wstring/std::string and their corresponding character pointers)
    * @return Returns the converted double-precision floating-point number; returns 0 when conversion fails
    * Note: Parse failure cannot be distinguished from a valid 0; use the overload with the pbOk parameter when a distinction is needed
    */
    static double StringToDouble(const std::wstring& str);
    static double StringToDouble(const std::wstring::value_type* str);
    static double StringToDouble(const std::string& str);
    static double StringToDouble(const std::string::value_type* str);

    /** Convert a string to a floating-point value (decimal, double, with end-of-parse position)
    * @param [in] str String to convert
    * @param [out] pEndPtr Returns a character pointer to the end of the parse; may be nullptr (when not needed)
    * @return Returns the converted double-precision floating-point number; returns 0 when conversion fails
    */
    static double StringToDouble(const wchar_t* str, wchar_t** pEndPtr);
    static double StringToDouble(const char* str, char** pEndPtr);

    /** Convert a string to a floating-point value (decimal, double) and report whether parsing succeeded
    * @param [in] str String to convert (leading/trailing whitespace allowed)
    * @param [out] pbOk Parse result: true on success, false on failure; may be nullptr (when not needed)
    * @return Returns the converted double-precision floating-point number; returns 0 on parse failure or numeric overflow
    * Note: Parsing succeeds only when the entire string (after trimming whitespace) is a valid floating-point number
    */
    static double StringToDouble(const std::wstring& str, bool* pbOk);
    static double StringToDouble(const std::string& str, bool* pbOk);

    /** Convert a string to a floating-point value (decimal, float)
    * @param [in] str String to convert
    * @param [out] pEndPtr Returns a character pointer to the end of the parse; may be nullptr (when not needed);
    *                      the overload without pEndPtr is equivalent to passing nullptr
    * @return Returns the converted single-precision floating-point number; returns 0 when conversion fails
    */
    static float StringToFloat(const wchar_t* str, wchar_t** pEndPtr);
    static float StringToFloat(const char* str, char** pEndPtr);
    static float StringToFloat(const wchar_t* str);
    static float StringToFloat(const char* str);

    /** Copy a string (the source string is truncated if too long, and the destination buffer is guaranteed to be '\0'-terminated)
    * @param [in,out] dest Destination buffer (the array version automatically passes destSize according to the array length)
    * @param [in] destSize Size of the destination buffer (number of characters, including the trailing '\0')
    * @param [in] src Source string
    * @return The return value is a placeholder only and is always 0
    */
    template <size_t _Size>
    static inline int32_t StringCopy(wchar_t(&dest)[_Size], const wchar_t* src)
    {
        return StringCopy(dest, _Size, src);
    }

    /** Copy a string (wide-character version, copies at most destSize - 1 characters)
    * @param [in,out] dest Destination buffer
    * @param [in] destSize Size of the destination buffer (number of characters, including the trailing '\0')
    * @param [in] src Source string
    * @return The return value is a placeholder only and is always 0
    */
    static int32_t StringCopy(wchar_t* dest, size_t destSize, const wchar_t* src);

    /** Copy a specified length of a string (wide-character version, copies at most destSize - 1 characters)
    * @param [in,out] dest Destination buffer
    * @param [in] destSize Size of the destination buffer (number of characters, including the trailing '\0')
    * @param [in] src Source string
    * @param [in] srcSize Maximum number of characters to read from the source string
    * @return The return value is a placeholder only and is always 0
    */
    static int32_t StringNCopy(wchar_t* dest, size_t destSize, const wchar_t* src, size_t srcSize);

    template <size_t _Size>
    static inline int32_t StringCopy(char(&dest)[_Size], const char* src)
    {
        return StringCopy(dest, _Size, src);
    }

    /** Copy a string (narrow-character version, copies at most destSize - 1 characters)
    * @param [in,out] dest Destination buffer
    * @param [in] destSize Size of the destination buffer (number of bytes, including the trailing '\0')
    * @param [in] src Source string
    * @return The return value is a placeholder only and is always 0
    */
    static int32_t StringCopy(char* dest, size_t destSize, const char* src);

    /** Copy a specified length of a string (narrow-character version, copies at most destSize - 1 characters)
    * @param [in,out] dest Destination buffer
    * @param [in] destSize Size of the destination buffer (number of bytes, including the trailing '\0')
    * @param [in] src Source string
    * @param [in] srcSize Maximum number of bytes to read from the source string
    * @return The return value is a placeholder only and is always 0
    */
    static int32_t StringNCopy(char* dest, size_t destSize, const char* src, size_t srcSize);

    /** Calculate the length of the string (excluding the trailing '\0')
    * @param [in] str String to measure; returns 0 when nullptr
    * @return Returns the string length: wide-character version gives the number of wide characters, narrow-character version gives the number of bytes
    */
    static size_t StringLen(const wchar_t* str);
    static size_t StringLen(const char* str);

    /** Determine whether the boolean value represented by the string is true
    * @param [in] value String to check (ignores leading/trailing whitespace and case)
    * @return Returns true for "true", "1", "yes" and "on"; otherwise false
    */
    static bool IsValueTrue(const std::string& value);

    /** Convert a string to a boolean value (ignores leading/trailing whitespace and case)
    * @param [in] value String to convert
    * @param [in] defaultValue Default value returned when unrecognized
    * @return Returns true for "true", "1", "yes" and "on";
    *         returns false for "false", "0", "no" and "off";
    *         other values (including the empty string) return defaultValue
    */
    static bool StringToBool(const std::wstring& value, bool defaultValue = false);
    static bool StringToBool(const std::string& value, bool defaultValue = false);
};

}

#endif // UI_UTILS_STRINGUTIL_H_
