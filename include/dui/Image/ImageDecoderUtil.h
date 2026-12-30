#ifndef UI_IMAGE_IMAGE_DECODER_UTIL_H_
#define UI_IMAGE_IMAGE_DECODER_UTIL_H_

#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"

namespace ui 
{
class DUI_API ImageDecoderUtil
{
public:
    /** Brief information about an icon entry in an ICO file (obtained by parsing only the file header, no pixel decoding)
    */
    struct IcoImageInfo
    {
        /** Icon width */
        uint32_t m_nWidth = 0;

        /** Icon height */
        uint32_t m_nHeight = 0;

        /** Number of colors (0 means 32-bit true color) */
        uint32_t m_nColorCount = 0;
    };

public:
    /** Queries which image types are supported (by file extension, without the '.' character, e.g. "BMP;JPG")
    */
    static std::string GetSupportedFileExtentions();

    /** Checks whether this decoder supports the given data stream
    * @param [in] data Start address of the data
    * @param [in] dataLen Length of the data
    */
    static bool CanDecode(const uint8_t* data, size_t dataLen);

    /** Gets the width and height of an image (parses only the file header, no pixel decoding; used for deferred decoding)
    * @param [in] filePath File path
    * @param [out] nWidth Returns the image width
    * @param [out] nHeight Returns the image height
    * @return Returns true on success, otherwise false
    */
    static bool GetImageSizeFromFile(const FilePath& filePath, uint32_t& nWidth, uint32_t& nHeight);

    /** Gets the width and height of an image (parses only the file header, no pixel decoding; used for deferred decoding)
    * @param [in] fileData File data
    * @param [out] nWidth Returns the image width
    * @param [out] nHeight Returns the image height
    * @return Returns true on success, otherwise false
    */
    static bool GetImageSizeFromMemory(const std::vector<uint8_t>& fileData, uint32_t& nWidth, uint32_t& nHeight);

    /** Parses the directory information of an ICO file (parses only the file header, no pixel decoding; used for deferred decoding)
    * @param [in] fileData ICO file data
    * @param [out] iconInfoList Returns information for each icon entry (in file order)
    * @return Returns true on success, otherwise false
    */
    static bool GetIcoImageInfo(const std::vector<uint8_t>& fileData, std::vector<IcoImageInfo>& iconInfoList);

    /** Selects an icon entry to load from the ICO file's directory information (same selection rules as after decoding)
    * @param [in] iconInfoList List of icon entry information
    * @param [in] iconSize Desired icon size to load
    * @return Returns the index of the selected icon entry in the list; -1 means selection failed
    */
    static int32_t SelectIcoImageInfo(const std::vector<IcoImageInfo>& iconInfoList, uint32_t iconSize);

    /** Loads an image (generic, supports multiple file formats, but does not support loading multiple frames)
    * @param [in] filePath File path
    * @param [out] imageData Returns the loaded bitmap data
    */
    static bool LoadImageFromFile(const FilePath& filePath,
                                  UiImageData& imageData);

    /** Loads an image (generic, supports multiple file formats, but does not support loading multiple frames)
    * @param [in] fileData File data
    * @param [out] imageData Returns the loaded bitmap data
    */
    static bool LoadImageFromMemory(const std::vector<uint8_t>& fileData,
                                    UiImageData& imageData);

public:
    /** Loads an ICO image (this function supports only ICO format)
    * @param [in] filePath ICO file path
    * @param [in] bLoadAllFrames For multi-frame images, whether to load all frames (true loads all frames, false loads only frame 1)
    * @param [in] iconSize Valid only when bLoadAllFrames is false; size of the ICO icon to load
    *                      Since an ICO file contains icons of various sizes, only one icon is loaded
    * @param [out] imageData Returns the loaded bitmap data
    */
    static bool LoadIcoFromFile(const FilePath& filePath,
                                bool bLoadAllFrames,
                                uint32_t iconSize /*Valid only when bLoadAllFrames is false*/,
                                std::vector<UiImageData>& imageData);

    /** Loads an ICO image (this function supports only ICO format)
    * @param [in] fileData ICO file data
    * @param [in] bLoadAllFrames For multi-frame images, whether to load all frames (true loads all frames, false loads only frame 1)
    * @param [in] iconSize Valid only when bLoadAllFrames is false; size of the ICO icon to load
    *                      Since an ICO file contains icons of various sizes, only one icon is loaded
    * @param [out] imageData Returns the loaded bitmap data
    */
    static bool LoadIcoFromMemory(const std::vector<uint8_t>& fileData,
                                  bool bLoadAllFrames,
                                  uint32_t iconSize /*Valid only when bLoadAllFrames is false*/,
                                  std::vector<UiImageData>& imageData);
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_DECODER_UTIL_H_
