#ifndef UI_IMAGE_IMAGE_LOAD_LIMIT_H_
#define UI_IMAGE_IMAGE_LOAD_LIMIT_H_

#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"

namespace ui
{
/** Image loading limits: guards against image decompression bombs (a tiny compressed file that decodes to a huge pixel buffer)
*/
struct DUI_API ImageLoadLimits
{
    /** Maximum width per dimension (pixels)
    */
    uint32_t m_nMaxWidth = 16384;

    /** Maximum height per dimension (pixels)
    */
    uint32_t m_nMaxHeight = 16384;

    /** Maximum total pixels (width * height of a single frame), default 32MP, about 128MB in RGBA
    */
    uint64_t m_nMaxPixels = 32ull << 20;

    /** Upper limit on total pixels across all frames (width * height * frame count), default 256MP, about 1GB in RGBA
     *   Prevents total memory exhaustion when each frame is within limits but there are too many frames
     */
    uint64_t m_nMaxTotalPixels = 256ull << 20;

    /** Maximum number of frames for animated images
    */
    uint32_t m_nMaxFrames = 512;

    /** Maximum byte size of a local image file, default 128MB
    */
    uint64_t m_nMaxFileSize = 128ull << 20;
};

/** Checks whether the image dimensions and frame count exceed the limits
* @param [in] limits Image loading limits
* @param [in] nWidth Image width (pixels)
* @param [in] nHeight Image height (pixels)
* @param [in] nFrameCount Image frame count (pass 1 for single-frame images)
* @param [in] imageFilePath Image path (used for logging only)
* @param [in] formatName Image format name (used for logging only)
* @return true if within limits; false if a limit is exceeded (a log message is output)
*/
DUI_API bool CheckImageSizeLimit(const ImageLoadLimits& limits,
                                    uint32_t nWidth,
                                    uint32_t nHeight,
                                    uint32_t nFrameCount,
                                    const FilePath& imageFilePath,
                                    const std::string& formatName);

/** Checks whether the image file byte size exceeds the limit
* @param [in] limits Image loading limits
* @param [in] nFileSize Image file size in bytes
* @param [in] imageFilePath Image path (used for logging only)
* @param [in] formatName Image format name (used for logging only)
* @return true if within limits; false if a limit is exceeded (a log message is output)
*/
DUI_API bool CheckImageFileSizeLimit(const ImageLoadLimits& limits,
                                        uint64_t nFileSize,
                                        const FilePath& imageFilePath,
                                        const std::string& formatName);

/** Proportionally scales down the image dimensions to fit the limits (for SVG rasterization and similar cases where rejection is not possible and only downscaling is allowed)
* @param [in] limits Image loading limits
* @param [in,out] nWidth Image width (pixels)
* @param [in,out] nHeight Image height (pixels)
*/
DUI_API void ScaleImageSizeToLimit(const ImageLoadLimits& limits,
                                      uint32_t& nWidth,
                                      uint32_t& nHeight);

} //namespace ui

#endif //UI_IMAGE_IMAGE_LOAD_LIMIT_H_
