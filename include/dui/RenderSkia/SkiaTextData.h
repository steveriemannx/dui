#ifndef UI_RENDER_SKIA_SKIA_TEXT_DATA_H_
#define UI_RENDER_SKIA_SKIA_TEXT_DATA_H_

#include "dui/Render/IRender.h"

#include "SkiaHeaderBegin.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkFont.h"
#include "SkiaHeaderEnd.h"

#include <functional>

class SkFont;

namespace ui
{

/** Callback function for enumerating a string
* @return Return true to continue enumeration, false to stop
*/
typedef std::function<bool (SkUnichar unicodeChar, size_t charByteLength)> EnumTextCallback;

/** Text data wrapper class
* @note Wraps the three core text parameters: (const void* text, size_t byteLength, SkTextEncoding textEncoding)
*       Provides convenient text enumeration and conversion functionality
*/
class SkiaTextData
{
public:
    /** Default constructor
    */
    SkiaTextData();

    /** Constructor
    * @param [in] text Text data
    * @param [in] byteLength Text length (in bytes)
    * @param [in] textEncoding Text encoding format
    */
    SkiaTextData(const void* text, size_t byteLength, SkTextEncoding textEncoding);

    /** Set text data
    * @param [in] text Text data
    * @param [in] byteLength Text length (in bytes)
    * @param [in] textEncoding Text encoding format
    */
    void SetText(const void* text, size_t byteLength, SkTextEncoding textEncoding);

    /** Get the text data pointer
    * @return Text data pointer
    */
    const void* GetText() const { return m_text; }

    /** Get the text length (in bytes)
    * @return Text length (in bytes)
    */
    size_t GetByteLength() const { return m_byteLength; }

    /** Get the text encoding format
    * @return Text encoding format
    */
    SkTextEncoding GetTextEncoding() const { return m_textEncoding; }

    /** Determine whether the text is empty
    * @return true: text is empty; false: text is not empty
    */
    bool IsEmpty() const;

    /** Enumerate each character in the text
    * @param [in] callback Callback function with parameters in order: (SkUnichar unicodeChar, size_t charByteLength)
    *                      return true to continue enumeration, false to stop
    * @return Whether enumeration succeeded (returns true even if interrupted by the callback; returns false only on data errors)
    */
    bool EnumChars(EnumTextCallback callback) const;

    /** Convert to a UTF32-encoded string
    * @return UTF32-encoded string
    */
    UTF32String ToUTF32String() const;

    /** Get the byte length of the single character at the current string start address
    * @param [in] text Start position of the text
    * @return Byte length of a single character (applies only to UTF8/UTF16 encodings; UTF32 always returns 4)
    */
    static size_t GetCharByteLength(const void* text, SkTextEncoding textEncoding);

private:
    /** Text data pointer
    */
    const void* m_text;

    /** Text length (in bytes)
    */
    size_t m_byteLength;

    /** Text encoding format
    */
    SkTextEncoding m_textEncoding;
};

} // namespace ui

#endif // UI_RENDER_SKIA_SKIA_TEXT_DATA_H_
