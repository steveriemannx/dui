#ifndef UI_UTILS_STRING_CHARSET_H_
#define UI_UTILS_STRING_CHARSET_H_

#include "dui/dui_defs.h"
#include <string>

namespace ui
{
/** Definitions of supported character sets
 */
enum class DUI_API CharsetType
{
    // Unknown encoding (detection failed or not specified by the caller)
    UNKNOWN,
    // Native multibyte encoding (ANSI): on Windows treated as the current code page (MBCS), on other platforms as UTF8; pure ASCII data also falls into this type
    ANSI,
    // GBK encoding: on Windows treated as code page 936; conversion is not currently supported on other platforms (conversion APIs return false)
    GBK,
    // UTF-8 encoding, BOM is EF BB BF
    UTF8,
    // UTF-16 little-endian encoding, BOM is FF FE
    UTF16_LE,
    // UTF-16 big-endian encoding, BOM is FE FF
    UTF16_BE,
    // UTF-32 little-endian encoding, BOM is FF FE 00 00
    UTF32_LE,
    // UTF-32 big-endian encoding, BOM is 00 00 FE FF
    UTF32_BE
};

/** Encoding detection policy
 */
enum class DUI_API CharsetDetectPolicy
{
    // Default policy: prefer the BOM; without a BOM, detect by text characteristics and content validation, including UTF-16/UTF-32
    kDefault,
    // Strict policy: without a BOM, only recognize ASCII/GBK/UTF-8 and do not attempt UTF-16/UTF-32, avoiding misdetection of binary data
    kStrict
};

/** String charset helper class (all static functions). Key features:
 *  1. Detect the encoding type of a byte stream (BOM first, then data content);
 *  2. Validate whether a byte stream conforms to a specified encoding;
 *  3. Convert a byte stream to a Unicode string using the detected or specified encoding;
 *  4. Convert a Unicode string to a byte stream using the specified encoding (optionally writing a BOM).
 *  Note: all data-related interfaces require data/stream not to be nullptr and length not to be 0; otherwise they fail.
 */
class DUI_API StringCharset
{
public:
    /** Get the BOM length for the specified encoding
    * @param [in] charsetType Encoding type
    * @return Returns the BOM length (bytes): 3 for UTF8, 2 for UTF16_LE/UTF16_BE, 4 for UTF32_LE/UTF32_BE, 0 for other types
    */
    static uint32_t GetBOMSize(CharsetType charsetType);

    /** Determine whether the data begins with a BOM
    * @param [in] data Start address of the data, must not be nullptr
    * @param [in] length Data length (bytes)
    * @return Returns true if the data begins with a recognizable BOM, otherwise false
    */
    static bool HasBOM(const char* data, uint32_t length);

    /** Get the length of the BOM in the data
    * @param [in] data Start address of the data, must not be nullptr
    * @param [in] length Data length (bytes)
    * @return Returns the BOM length (bytes); returns 0 if there is no BOM or it is unrecognizable
    */
    static uint32_t SkipBOM(const char* data, uint32_t length);

    /** Detect the charset type of the data based only on its BOM
    * @param [in] data Start address of the data, must not be nullptr
    * @param [in] length Data length (bytes, at least 2 bytes required)
    * @return Returns the charset type; returns CharsetType::UNKNOWN if there is no BOM, the length is insufficient, or detection fails
    */
    static CharsetType GetDataCharsetByBOM(const char* data, uint32_t length);

    /** Detect the charset type of the data based on its content, without checking the BOM
    * @param [in] data Start address of the data, must not be nullptr
    * @param [in] length Data length (bytes, at least 1 byte required)
    * @param [in] policy Detection policy: kDefault attempts UTF-16/UTF-32 detection; kStrict only recognizes ASCII/GBK/UTF-8
    * @return Returns the charset type; pure ASCII data returns CharsetType::ANSI, detection failure returns CharsetType::UNKNOWN
    * Note: There is inherent ambiguity between GBK and UTF-8, and between UTF-16 and pure ASCII text; the result is a preferred guess;
    *       when the caller knows the encoding explicitly, it should specify it via the inCharsetType parameter.
    */
    static CharsetType GetDataCharset(const char* data, uint32_t length,
                                      CharsetDetectPolicy policy = CharsetDetectPolicy::kDefault);

    /** Convert stream data to a string, detecting the type by BOM first and falling back to stream content detection if that fails
    * @param [in] data Start address of the data; the data is of unknown encoding; must not be nullptr
    * @param [in] length Data length (bytes)
    * @param [out] result Returns the Unicode string value (cleared before conversion)
    * @return Returns true on success; returns false if data is nullptr, length is 0, the encoding is unrecognizable, or decoding fails
    */
    static bool GetDataAsString(const char* data, uint32_t length, std::wstring& result);

    /** Convert stream data to a string, detecting the type by BOM first and falling back to stream content detection if that fails
    * @param [in] data Start address of the data; the data is of unknown encoding; must not be nullptr
    * @param [in] length Data length (bytes)
    * @param [in] inCharsetType Encoding used to read the data; when UNKNOWN, the encoding type is detected automatically
    * @param [out] result Returns the Unicode string value (cleared before conversion)
    * @return Returns true on success; returns false if data is nullptr, length is 0, the encoding is unrecognizable, decoding fails,
    *         or the specified inCharsetType is inconsistent with the BOM, or the data does not follow the encoding rules
    */
    static bool GetDataAsString(const char* data, uint32_t length, CharsetType inCharsetType, std::wstring& result);

    /** Convert stream data to a string, detecting the type by BOM first and falling back to stream content detection if that fails
    * @param [in] data Start address of the data; the data is of unknown encoding; must not be nullptr
    * @param [in] length Data length (bytes)
    * @param [out] result Returns the Unicode string value (cleared before conversion)
    * @param [out] outCharsetType Returns the encoding type actually used
    * @param [out] bomSize Returns the detected BOM size (bytes; 0 if there is no BOM)
    * @return Returns true on success; returns false if data is nullptr, length is 0, the encoding is unrecognizable, or decoding fails
    */
    static bool GetDataAsString(const char* data, uint32_t length,
                                std::wstring& result, CharsetType& outCharsetType, uint32_t& bomSize);

    /** Convert stream data to a string, detecting the type by BOM first and falling back to stream content detection if that fails
    * @param [in] data Start address of the data; the data is of unknown encoding; must not be nullptr
    * @param [in] length Data length (bytes)
    * @param [in] inCharsetType Encoding used to read the data; when UNKNOWN, the encoding type is detected automatically
    * @param [out] result Returns the Unicode string value (cleared before conversion)
    * @param [out] outCharsetType Returns the encoding type actually used
    * @param [out] bomSize Returns the detected BOM size (bytes; 0 if there is no BOM)
    * @return Returns true on success; returns false if data is nullptr, length is 0, the encoding is unrecognizable, decoding fails,
    *         or the specified inCharsetType is inconsistent with the BOM, or the data does not follow the encoding rules
    */
    static bool GetDataAsString(const char* data, uint32_t length, CharsetType inCharsetType,
                                std::wstring& result, CharsetType& outCharsetType, uint32_t& bomSize);

    /** Convert a Unicode string to a byte stream in the specified encoding
    * @param [in] str Source Unicode string
    * @param [in] charsetType Target encoding type; must not be UNKNOWN
    * @param [out] data Returns the converted byte stream (cleared before conversion)
    * @param [in] bWithBOM Whether to write the BOM of the encoding before the byte stream (ANSI/GBK have no BOM)
    * @return Returns true on success; returns false if charsetType is UNKNOWN, the encoding is unsupported (such as GBK on non-Windows platforms), or encoding fails
    */
    static bool WStringToData(const std::wstring& str, CharsetType charsetType,
                              std::string& data, bool bWithBOM = false);

    /** Get the name of an encoding type
    * @param [in] charsetType Encoding type
    * @return Returns the encoding name (such as "UTF-8", "UTF-16LE"); returns "UNKNOWN" for unknown types
    */
    static const char* GetCharsetName(CharsetType charsetType);

public:
    /** Check whether the given byte stream is ASCII-encoded
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes)
    * @return Returns true if all bytes are ASCII characters; returns false if stream is nullptr, length is 0, or non-ASCII bytes are present
    */
    static bool IsValidateASCIIStream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is GBK-encoded (pure ASCII data is also considered valid GBK)
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes)
    * @return Returns true if it follows GBK encoding rules; returns false if stream is nullptr, length is 0, or the data is invalid
    */
    static bool IsValidateGBKStream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is UTF-8-encoded (pure ASCII data is also considered valid UTF-8)
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes)
    * @return Returns true if it follows UTF-8 encoding rules; returns false if stream is nullptr, length is 0, or the data is invalid
    *         (overlong encodings, surrogate encodings, or code points beyond U+10FFFF)
    */
    static bool IsValidateUTF8Stream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is UTF16-LE-encoded
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes, must be a multiple of 2)
    * @return Returns true if it follows UTF16-LE encoding rules; returns false if stream is nullptr, length is 0, the length is not a multiple of 2, or a surrogate pair is incomplete
    */
    static bool IsValidateUTF16LEStream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is UTF16-BE-encoded
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes, must be a multiple of 2)
    * @return Returns true if it follows UTF16-BE encoding rules; returns false if stream is nullptr, length is 0, the length is not a multiple of 2, or a surrogate pair is incomplete
    */
    static bool IsValidateUTF16BEStream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is UTF32-LE-encoded
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes, must be a multiple of 4)
    * @return Returns true if it follows UTF32-LE encoding rules; returns false if stream is nullptr, the length is less than 4 bytes, the length is not a multiple of 4,
    *         or it contains illegal code points (surrogates, beyond U+10FFFF)
    */
    static bool IsValidateUTF32LEStream(const char* stream, uint32_t length);

    /** Check whether the given byte stream is UTF32-BE-encoded
    * @param [in] stream Pointer to the byte stream, must not be nullptr
    * @param [in] length Length of the stream (bytes, must be a multiple of 4)
    * @return Returns true if it follows UTF32-BE encoding rules; returns false if stream is nullptr, the length is less than 4 bytes, the length is not a multiple of 4,
    *         or it contains illegal code points (surrogates, beyond U+10FFFF)
    */
    static bool IsValidateUTF32BEStream(const char* stream, uint32_t length);
};

}//namespace ui

#endif //UI_UTILS_STRING_CHARSET_H_
