#include "dui/Image/ImageDecoderUtil.h"
#include "dui/Image/Image.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Image/ImageUtil.h"

#pragma warning (push)
#pragma warning (disable: 4244 4505)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_TGA
#define STBI_NO_HDR
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_NO_GIF
#define STBI_NO_PNG
#if DUI_IMAGE_SUPPORT_JPEG_TURBO
    #define STBI_NO_JPEG
#endif
#include "third_party/stb_image/stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#define STBIR_DEFAULT_FILTER_UPSAMPLE STBIR_FILTER_TRIANGLE
#pragma warning (disable: 4505)
    #include "third_party/stb_image/stb_image_resize2.h"
#pragma warning (pop)

#pragma warning (push)
#pragma warning (disable: 4996)
    #include "third_party/cximage/ximage.h"
#pragma warning (pop)

#include <set>

namespace ui 
{

/** Load images using stb_image
*/
namespace STBImageLoader
{
    /** Load an image from memory data
    */
    static bool LoadImageFromMemoryOrFile(const std::vector<uint8_t>& fileData, const FilePath& filePath, UiImageData& imageData)
    {
#ifdef DUI_BUILD_FOR_WIN
        imageData.m_imageDataType = UiImageDataType::kBGRA;
#else
        imageData.m_imageDataType = UiImageDataType::kRGBA;
#endif
        int nWidth = 0;
        int nHeight = 0;
        std::vector<uint8_t>& argbData = imageData.m_imageData;
        argbData.clear();
        constexpr const int desired_channels = 4; // Returned image data format is fixed: RGBA, each image element is 4 bytes
        int channels_in_file = 4;
        uint8_t* rgbaData = nullptr;
        if (!fileData.empty()) {
            const uint8_t* buffer = fileData.data();
            int len = (int)fileData.size();
            rgbaData = stbi_load_from_memory(buffer, len, &nWidth, &nHeight, &channels_in_file, desired_channels);
        }
        else if (!filePath.IsEmpty()) {
            std::string filePathA = filePath.NativePathA();
            rgbaData = stbi_load(filePathA.c_str(), &nWidth, &nHeight, &channels_in_file, desired_channels);
        }
        else {
            ASSERT(0);
        }
        
        if (rgbaData == nullptr) {
            return false;
        }

        ASSERT( (channels_in_file == 3) || (channels_in_file == 4));
        //ASSERT((nWidth > 0) && (nHeight > 0));
        if (((channels_in_file == 3) || (channels_in_file == 4)) && 
            (nWidth > 0) && (nHeight > 0)) {
            argbData.resize((size_t)nHeight * nWidth * desired_channels);
            const size_t colorCount = (size_t)nHeight * nWidth;

            // Data format conversion: ABGR[alpha, blue, green, red] -> ARGB[alpha, red, green, blue]
            for (size_t i = 0; i < colorCount; ++i) {
                size_t colorIndex = i * 4;
                if (channels_in_file == 4) {
                    argbData[colorIndex + 3] = rgbaData[colorIndex + 3]; //A, alpha
                }
                else {
                    argbData[colorIndex + 3] = 255; //A, alpha
                }
#ifdef DUI_BUILD_FOR_WIN
                // Data format: BGRA on Windows, RGBA on other platforms
                argbData[colorIndex + 0] = rgbaData[colorIndex + 2]; //B, blue
                argbData[colorIndex + 1] = rgbaData[colorIndex + 1]; //G, green
                argbData[colorIndex + 2] = rgbaData[colorIndex + 0]; //R, red
#else
                argbData[colorIndex + 0] = rgbaData[colorIndex + 0]; //R, red
                argbData[colorIndex + 1] = rgbaData[colorIndex + 1]; //G, green
                argbData[colorIndex + 2] = rgbaData[colorIndex + 2]; //B, blue
#endif
            }

            imageData.m_imageWidth = nWidth;
            imageData.m_imageHeight = nHeight;
        }
        stbi_image_free(rgbaData);
        return !argbData.empty();
    }

    /** Get the image width and height (parses only the file header, without decoding pixels)
    */
    static bool GetImageSize(const std::vector<uint8_t>& fileData, const FilePath& filePath,
                             uint32_t& nWidth, uint32_t& nHeight)
    {
        int nImageWidth = 0;
        int nImageHeight = 0;
        int channels_in_file = 0;
        int ret = 0;
        if (!fileData.empty()) {
            ret = stbi_info_from_memory(fileData.data(), (int)fileData.size(),
                                        &nImageWidth, &nImageHeight, &channels_in_file);
        }
        else if (!filePath.IsEmpty()) {
            const std::string filePathA = filePath.NativePathA();
            ret = stbi_info(filePathA.c_str(), &nImageWidth, &nImageHeight, &channels_in_file);
        }
        if ((ret == 0) || (nImageWidth <= 0) || (nImageHeight <= 0)) {
            return false;
        }
        nWidth = (uint32_t)nImageWidth;
        nHeight = (uint32_t)nImageHeight;
        return true;
    }
}//STBImageLoader

/** Load images using cximage (only GIF and ICO formats are supported)
* @param [in] isIconFile True for an ICO file, false for a GIF file
* @param [in] iconSize Size of the ICO icon to load; since an ICO file contains icons of various sizes, only one icon is loaded
* @param [in] bLoadAllFrames For multi-frame images, whether to load all frames (true loads all frames, false loads only frame 1)
* @param [out] nFrameCount Returns the total number of frames in the image
*/
namespace CxImageLoader
{
    // Find the icon size in widthList that best matches nIconSize
    static uint32_t FindBestIconSize(const std::vector<uint32_t>& widthList, uint32_t nIconSize)
    {
        if (widthList.empty()) {
            // Handle the empty container case; return 0 as the default value
            return 0;
        }

        // Check whether there is an exact match
        auto exactMatch = std::find(widthList.begin(), widthList.end(), nIconSize);
        if (exactMatch != widthList.end()) {
            return *exactMatch;
        }

        // Find the first value greater than nIconSize
        auto greaterIt = std::upper_bound(widthList.begin(), widthList.end(), nIconSize);

        if (greaterIt != widthList.end()) {
            // If an element greater than the target exists, compare whether it or the previous element is closer
            if (greaterIt == widthList.begin()) {
                return *greaterIt;
            }

            uint32_t prev = *(greaterIt - 1);
            uint32_t curr = *greaterIt;

            // Prefer the larger value when both distances are equal
            if (nIconSize - prev < curr - nIconSize) {
                return prev;
            }
            else {
                return curr;
            }
        }
        else {
            // All elements are smaller than the target; return the largest element
            return widthList.back();
        }
    }

    /** Get the image data location of the specified directory entry in an ICO file
    * @param [in] fileData ICO/CUR file data
    * @param [in] index Index of the directory entry
    * @param [out] imageOffset Offset of the image data (measured from the file header)
    * @param [out] imageSize Size of the image data
    * @param [out] bIsPng Returns true if this directory entry's data is PNG-compressed, otherwise DIB format
    * @return Returns true on success, otherwise false
    */
    static bool GetIcoEntryInfo(const std::vector<uint8_t>& fileData,
                                int32_t index,
                                uint32_t& imageOffset,
                                uint32_t& imageSize,
                                bool& bIsPng)
    {
        imageOffset = 0;
        imageSize = 0;
        bIsPng = false;
        //ICONHEADER: idReserved(2) + idType(2) + idCount(2)
        constexpr size_t iconHeaderSize = 6;
        //ICONDIRENTRY: bWidth(1)+bHeight(1)+bColorCount(1)+bReserved(1)+wPlanes(2)+wBitCount(2)+dwBytesInRes(4)+dwImageOffset(4)
        constexpr size_t iconDirEntrySize = 16;
        if (fileData.size() < iconHeaderSize) {
            return false;
        }
        const uint16_t idCount = (uint16_t)(fileData[4] | (fileData[5] << 8));
        if ((index < 0) || (index >= (int32_t)idCount)) {
            return false;
        }
        const size_t entryOffset = iconHeaderSize + iconDirEntrySize * (size_t)index;
        if (fileData.size() < (entryOffset + iconDirEntrySize)) {
            return false;
        }
        imageSize = (uint32_t)fileData[entryOffset + 8] |
                    ((uint32_t)fileData[entryOffset + 9] << 8) |
                    ((uint32_t)fileData[entryOffset + 10] << 16) |
                    ((uint32_t)fileData[entryOffset + 11] << 24);
        imageOffset = (uint32_t)fileData[entryOffset + 12] |
                      ((uint32_t)fileData[entryOffset + 13] << 8) |
                      ((uint32_t)fileData[entryOffset + 14] << 16) |
                      ((uint32_t)fileData[entryOffset + 15] << 24);
        if ((imageSize < 8) || (imageOffset >= fileData.size()) ||
            ((size_t)imageSize > (fileData.size() - imageOffset))) {
            return false;
        }
        // Check for the PNG file signature: 89 50 4E 47 0D 0A 1A 0A
        static const uint8_t pngSignature[8] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };
        bIsPng = true;
        for (size_t i = 0; i < 8; ++i) {
            if (fileData[imageOffset + i] != pngSignature[i]) {
                bIsPng = false;
                break;
            }
        }
        return true;
    }

    /** Parse directory information of an ICO file (parses only the file header, without decoding pixels)
    */
    static bool GetIcoImageInfo(const std::vector<uint8_t>& fileData,
                                std::vector<ImageDecoderUtil::IcoImageInfo>& iconInfoList)
    {
        iconInfoList.clear();
        //ICONHEADER: idReserved(2) + idType(2) + idCount(2)
        constexpr size_t iconHeaderSize = 6;
        //ICONDIRENTRY: bWidth(1)+bHeight(1)+bColorCount(1)+bReserved(1)+wPlanes(2)+wBitCount(2)+dwBytesInRes(4)+dwImageOffset(4)
        constexpr size_t iconDirEntrySize = 16;
        if (fileData.size() < iconHeaderSize) {
            return false;
        }
        const uint16_t idCount = (uint16_t)(fileData[4] | (fileData[5] << 8));
        if (idCount == 0) {
            return false;
        }
        if (fileData.size() < (iconHeaderSize + iconDirEntrySize * (size_t)idCount)) {
            return false;
        }
        iconInfoList.reserve((size_t)idCount);
        for (uint16_t index = 0; index < idCount; ++index) {
            const size_t entryOffset = iconHeaderSize + iconDirEntrySize * (size_t)index;
            ImageDecoderUtil::IcoImageInfo iconInfo;
            // A width or height field of 0 means 256 pixels
            const uint32_t nWidth = fileData[entryOffset + 0];
            const uint32_t nHeight = fileData[entryOffset + 1];
            iconInfo.m_nWidth = (nWidth == 0) ? 256 : nWidth;
            iconInfo.m_nHeight = (nHeight == 0) ? 256 : nHeight;
            iconInfo.m_nColorCount = fileData[entryOffset + 2];
            iconInfoList.push_back(iconInfo);
        }
        return !iconInfoList.empty();
    }

    /** Select an icon entry to load from the directory information of an ICO file
    *   Selection rules match those after decoding: prefer the best matching size, then prioritize color counts 0/256/16/2
    */
    static int32_t SelectIcoImageInfo(const std::vector<ImageDecoderUtil::IcoImageInfo>& iconInfoList,
                                      uint32_t iconSize)
    {
        if (iconInfoList.empty()) {
            return -1;
        }
        std::set<uint32_t> widthSet;
        for (const ImageDecoderUtil::IcoImageInfo& iconInfo : iconInfoList) {
            widthSet.insert(iconInfo.m_nWidth);
        }
        std::vector<uint32_t> widthList;
        for (uint32_t nWidth : widthSet) {
            widthList.push_back(nWidth);
        }
        uint32_t nBestIconSize = FindBestIconSize(widthList, iconSize);
        if (nBestIconSize == 0) {
            nBestIconSize = iconSize;
        }
        bool isIconSizeValid = false;
        for (const ImageDecoderUtil::IcoImageInfo& iconInfo : iconInfoList) {
            if (iconInfo.m_nWidth == nBestIconSize) {
                isIconSizeValid = true;
                break;
            }
        }

        const std::vector<uint32_t> colors = { 0, 256, 16, 2 };
        for (uint32_t color : colors) {
            for (size_t index = 0; index < iconInfoList.size(); ++index) {
                const ImageDecoderUtil::IcoImageInfo& iconInfo = iconInfoList[index];
                if ((!isIconSizeValid || (iconInfo.m_nWidth == nBestIconSize)) &&
                    (iconInfo.m_nColorCount == color)) {
                    return (int32_t)index;
                }
            }
        }
        // When no exact matching icon entry is found, stay consistent with post-decode handling: take the first icon entry
        return 0;
    }

    static bool LoadImageFromMemory(const std::vector<uint8_t>& fileData,
                                    bool bLoadAllFrames,
                                    uint32_t iconSize,
                                    std::vector<UiImageData>& imageData)
    {
        ASSERT(!fileData.empty());
        if (fileData.empty()) {
            return false;
        }
        // Validate the ICO/CUR directory and every entry range before CxImage
        // decodes the payload; malformed/truncated headers must fail cleanly.
        std::vector<ImageDecoderUtil::IcoImageInfo> iconInfoList;
        if (!GetIcoImageInfo(fileData, iconInfoList)) {
            return false;
        }
        for (int32_t index = 0; index < static_cast<int32_t>(iconInfoList.size()); ++index) {
            uint32_t imageOffset = 0;
            uint32_t imageSize = 0;
            bool bIsPng = false;
            if (!GetIcoEntryInfo(fileData, index, imageOffset, imageSize, bIsPng)) {
                return false;
            }
        }
        uint32_t imagetype = CXIMAGE_FORMAT_ICO;
        CxMemFile stream((uint8_t*)fileData.data(), (uint32_t)fileData.size());
        CxImage cxImage(imagetype);
        cxImage.SetRetreiveAllFrames(true);
        bool isLoaded = cxImage.Decode(&stream, imagetype);
        int32_t frameCount = cxImage.GetNumFrames();
        //ASSERT(isLoaded && cxImage.IsValid() && (frameCount > 0));
        if (!isLoaded || !cxImage.IsValid() || (frameCount < 1)) {
            return false;
        }

        //ICO
        std::vector<uint32_t> frameNumColors;  // Records the color count of each frame in the ICO file
        std::unique_ptr<CxImage> cxIcoImage;   // ICO file extraction interface for each frame
        std::unique_ptr<CxMemFile> cxIcoStream;// ICO file data stream for each frame
        //
        imageData.clear();
        imageData.resize(frameCount);
        frameNumColors.resize(frameCount);
        for (int32_t index = 0; index < frameCount; ++index) {
            CxImage* cxFrame = nullptr;
            uint32_t pngOffset = 0;
            uint32_t pngSize = 0;
            bool bIsPng = false;
            if (GetIcoEntryInfo(fileData, index, pngOffset, pngSize, bIsPng) && bIsPng) {
                // In ICO files from Vista onward, some icon entries are stored using PNG-compressed data
                // CxImage's ICO decoder only supports 256x256 PNG icon entries; other sizes are parsed as DIB, producing corrupted decoded images
                // Here, PNG-compressed icon entries are decoded directly with the PNG decoder
                cxIcoStream = std::make_unique<CxMemFile>((uint8_t*)fileData.data() + pngOffset, pngSize);
                cxIcoImage = std::make_unique<CxImage>(CXIMAGE_FORMAT_PNG);
                if (cxIcoImage->Decode(cxIcoStream.get(), CXIMAGE_FORMAT_PNG) && cxIcoImage->IsValid()) {
                    cxFrame = cxIcoImage.get();
                }
            }
            else {
                cxIcoStream = std::make_unique<CxMemFile>((uint8_t*)fileData.data(), (uint32_t)fileData.size());
                cxIcoImage = std::make_unique<CxImage>(imagetype);
                cxIcoImage->SetFrame(index);
                if (cxIcoImage->Decode(cxIcoStream.get(), imagetype) && cxIcoImage->IsValid()) {
                    cxFrame = cxIcoImage.get();
                }
            }
            
            //ASSERT(cxFrame != nullptr);
            if (cxFrame == nullptr) {
                imageData.clear();
                return false;
            }
            frameNumColors[index] = cxFrame->GetNumColors();////2, 16, 256; 0 for RGB images.

            uint32_t nWidth = cxFrame->GetWidth();
            uint32_t nHeight = cxFrame->GetHeight();
            ASSERT((nWidth > 0) && (nHeight > 0));
            if ((nWidth == 0) || (nHeight == 0)) {
                imageData.clear();
                return false;
            }

            int32_t lPx = 0;
            int32_t lPy = 0;
            UiImageData& bitmapData = imageData[index];
            bitmapData.m_imageData.resize((size_t)nHeight * nWidth * 4);
            RGBQUAD* pBit = (RGBQUAD*)bitmapData.m_imageData.data();
            // These properties do not change during the pixel loop; fetch them upfront to avoid repeated calls per pixel
            const bool bAlphaIsValid = cxFrame->AlphaIsValid();
            const bool bIsTransparent = cxFrame->IsTransparent();
            const bool bAlphaPaletteEnabled = cxFrame->AlphaPaletteIsEnabled();
            const bool bHasTransColor = (cxFrame->GetTransIndex() >= 0) &&// Transparent color index; -1 means no transparency
                                        (cxFrame->GetBpp() < 24) &&//1, 4, 8, 24
                                        (cxFrame->GetNumColors() != 0) &&//2, 16, 256; 0 for RGB images.
                                        (cxFrame->GetDIB() != nullptr);
            RGBQUAD transColor{};
            if (bHasTransColor) {
                transColor = cxFrame->GetTransColor();
            }
            for (lPy = 0; lPy < (int32_t)nHeight; ++lPy) {
                for (lPx = 0; lPx < (int32_t)nWidth; ++lPx) {
                    *pBit = cxFrame->GetPixelColor(lPx, lPy, true);
                    if (!bAlphaIsValid && !bIsTransparent && !bAlphaPaletteEnabled) {
                        // If there is no alpha channel, fill A with a fixed value
                        pBit->rgbReserved = 255;
                    }
                    else {
                        // The image has an alpha channel
                        uint8_t a = pBit->rgbReserved;
                        if (!bAlphaIsValid) {
                            a = 255;
                        }

                        if (bHasTransColor) {
                            if ((transColor.rgbRed == pBit->rgbRed) &&
                                (transColor.rgbGreen == pBit->rgbGreen) &&
                                (transColor.rgbBlue == pBit->rgbBlue)) {
                                // Transparent color: mark the alpha channel as fully transparent
                                a = 0;
                            }
                        }
                        pBit->rgbReserved = a;

                        if ((a > 0) && (a < 255)) {
                            pBit->rgbRed = pBit->rgbRed * a / 255;
                            pBit->rgbGreen = pBit->rgbGreen * a / 255;
                            pBit->rgbBlue = pBit->rgbBlue * a / 255;
                        }
                    }
#ifndef DUI_BUILD_FOR_WIN
                    // On other platforms, swap R and B values (Windows data format is BGRA, no swap needed)
                    uint8_t r = pBit->rgbRed;
                    pBit->rgbRed = pBit->rgbBlue;
                    pBit->rgbBlue = r;
#endif
                    ++pBit;
                }
            }
#ifdef DUI_BUILD_FOR_WIN
            // Data format: BGRA on Windows, RGBA on other platforms
            bitmapData.m_imageDataType = UiImageDataType::kBGRA;
#else
            bitmapData.m_imageDataType = UiImageDataType::kRGBA;
#endif
            bitmapData.m_imageWidth = nWidth;
            bitmapData.m_imageHeight = nHeight;
        }

        if (!bLoadAllFrames && !imageData.empty()) {
            // Load only one ICO image; extend later based on actual application scenarios (prefer 32-bit true color, then 256-color, then 16-color)
            std::set<uint32_t> widthSet;
            const size_t imageCount = imageData.size();
            for (size_t i = 0; i < imageCount; ++i) {
                const UiImageData& icoData = imageData[i];
                widthSet.insert(icoData.m_imageWidth);
            }
            std::vector<uint32_t> widthList;
            for (auto v : widthSet) {
                widthList.push_back(v);
            }
            uint32_t nBestIconSize = FindBestIconSize(widthList, iconSize);
            if (nBestIconSize == 0) {
                nBestIconSize = iconSize;
            }
            bool isIconSizeValid = false;
            for (size_t i = 0; i < imageCount; ++i) {
                const UiImageData& icoData = imageData[i];
                if (icoData.m_imageWidth == nBestIconSize) {
                    isIconSizeValid = true;
                    break;
                }
            }

            std::vector<uint32_t> colors = {0, 256, 16, 2};
            bool isFound = false;
            for (auto color : colors) {
                for (size_t i = 0; i < imageCount; ++i) {
                    const UiImageData& icoData = imageData[i];
                    uint32_t numColors = frameNumColors[i];
                    if ((!isIconSizeValid || (icoData.m_imageWidth == nBestIconSize)) && (numColors == color)) {
                        UiImageData oneData = icoData;
                        imageData.resize(1);
                        imageData[0] = std::move(oneData);
                        isFound = true;
                        break;
                    }
                }
                if (isFound) {
                    break;
                }
            }
            if (imageData.size() > 1) {
                UiImageData oneData = imageData.front();
                imageData.resize(1);
                imageData[0] = std::move(oneData);
            }
        }

        for (UiImageData& bitmapData : imageData) {
            // Data loaded by CxImage must be flipped so the top-left corner of the screen is the origin
            if (!bitmapData.m_imageData.empty()) {
                ImageUtil::FlipPixelBits(bitmapData.m_imageData.data(), bitmapData.m_imageData.size(), bitmapData.m_imageWidth, bitmapData.m_imageHeight);
            }
        }
        return !imageData.empty();
    }
}//CxImageLoader

std::string ImageDecoderUtil::GetSupportedFileExtentions()
{
    // Bitmap format suffixes: BMP;DIB
    return std::string("BMP;DIB");
}

bool ImageDecoderUtil::CanDecode(const uint8_t* data, size_t dataLen)
{
    if ((data == nullptr) || (dataLen == 0)) {
        return false;
    }

    return true;
}

bool ImageDecoderUtil::LoadImageFromFile(const FilePath& filePath,
                                         UiImageData& imageData)
{
    std::vector<uint8_t> fileData;
    return STBImageLoader::LoadImageFromMemoryOrFile(fileData, filePath, imageData);
}

bool ImageDecoderUtil::GetImageSizeFromFile(const FilePath& filePath, uint32_t& nWidth, uint32_t& nHeight)
{
    std::vector<uint8_t> fileData;
    return STBImageLoader::GetImageSize(fileData, filePath, nWidth, nHeight);
}

bool ImageDecoderUtil::GetImageSizeFromMemory(const std::vector<uint8_t>& fileData, uint32_t& nWidth, uint32_t& nHeight)
{
    FilePath filePath;
    return STBImageLoader::GetImageSize(fileData, filePath, nWidth, nHeight);
}

bool ImageDecoderUtil::GetIcoImageInfo(const std::vector<uint8_t>& fileData, std::vector<IcoImageInfo>& iconInfoList)
{
    return CxImageLoader::GetIcoImageInfo(fileData, iconInfoList);
}

int32_t ImageDecoderUtil::SelectIcoImageInfo(const std::vector<IcoImageInfo>& iconInfoList, uint32_t iconSize)
{
    return CxImageLoader::SelectIcoImageInfo(iconInfoList, iconSize);
}

bool ImageDecoderUtil::LoadImageFromMemory(const std::vector<uint8_t>& fileData,
                                           UiImageData& imageData)
{
    FilePath filePath;
    return STBImageLoader::LoadImageFromMemoryOrFile(fileData, filePath, imageData);
}

bool ImageDecoderUtil::LoadIcoFromFile(const FilePath& filePath,
                                       bool bLoadAllFrames,
                                       uint32_t iconSize /* Only valid when bLoadAllFrames is false */,
                                       std::vector<UiImageData>& imageData)
{
    // The ICO format only supports loading from a memory stream
    std::vector<uint8_t> fileData;
    FileUtil::ReadFileData(filePath, fileData);
    return CxImageLoader::LoadImageFromMemory(fileData, bLoadAllFrames, iconSize, imageData);
}

bool ImageDecoderUtil::LoadIcoFromMemory(const std::vector<uint8_t>& fileData,
                                         bool bLoadAllFrames,
                                         uint32_t iconSize /* Only valid when bLoadAllFrames is false */,
                                         std::vector<UiImageData>& imageData)
{
    return CxImageLoader::LoadImageFromMemory(fileData, bLoadAllFrames, iconSize, imageData);
}

} // namespace ui

