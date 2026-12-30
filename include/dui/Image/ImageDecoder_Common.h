#ifndef UI_IMAGE_IMAGE_DECODER_COMMON_H_
#define UI_IMAGE_IMAGE_DECODER_COMMON_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** Generic image decoder interface supporting multiple image formats, such as BMP
*/
class ImageDecoder_Common: public IImageDecoder
{
public:
    ImageDecoder_Common();
    virtual ~ImageDecoder_Common() override;
        
/** Get the format name supported by this decoder
    */
    virtual std::string GetFormatName() const override;

/** Check whether this decoder supports the given file name
* @param [in] imageFilePath Physical file name (for example "File.jpg", optionally with a path), or virtual file name (for example "icon:1")
    */
    virtual bool CanDecode(const std::string& imageFilePath) const override;
         
/** Check whether this decoder supports the given data stream
* @param [in] data Start address of the data
* @param [in] dataLen Length of the data
    */
    virtual bool CanDecode(const uint8_t* data, size_t dataLen) const override;
   
/** Load and decode image data, returning the decoded image data
@param [in] decodeParam Image decoding parameters
    */
    virtual std::unique_ptr<IImage> LoadImageData(const ImageDecodeParam& decodeParam) override;

private:
/** Async decoding: the load stage only parses the image width and height; pixel decoding runs on a decode thread
@param [in] decodeParam Image decoding parameters
@return Returns nullptr if async decoding is unsupported or parsing image info failed, requiring a fallback to synchronous decoding
    */
    std::unique_ptr<IImage> LoadImageDataAsync(const ImageDecodeParam& decodeParam);
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DECODER_COMMON_H_
