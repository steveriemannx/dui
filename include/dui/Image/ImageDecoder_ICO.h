#ifndef UI_IMAGE_IMAGE_DECODER_ICO_H_
#define UI_IMAGE_IMAGE_DECODER_ICO_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** Image decoder interface for the ICO/CUR format
*/
class ImageDecoder_ICO: public IImageDecoder
{
public:
    ImageDecoder_ICO();
    virtual ~ImageDecoder_ICO() override;
        
    /** Get the format name supported by this decoder
    */
    virtual std::string GetFormatName() const override;

    /** Check whether this decoder supports the given file name
    * @param [in] imageFilePath Physical file name (e.g. "File.jpg", may include a path), or virtual file name (e.g. "icon:1")
    */
    virtual bool CanDecode(const std::string& imageFilePath) const override;
         
    /** Check whether this decoder supports the given data stream
    * @param [in] data Start address of the data
    * @param [in] dataLen Length of the data
    */
    virtual bool CanDecode(const uint8_t* data, size_t dataLen) const override;
   
    /** Load and decode image data, returning the decoded image data
    @param [in] decodeParam Parameters related to image decoding
    */
    virtual std::unique_ptr<IImage> LoadImageData(const ImageDecodeParam& decodeParam) override;

private:
    /** Asynchronous decoding: the loading phase only parses the ICO file directory information, while pixel decoding is performed on a decoding thread
    @param [in] decodeParam Parameters related to image decoding
    @param [in] nIconSizeScaled Desired icon size to load (already adjusted for scale)
    @return Returning nullptr indicates a parsing failure and a fallback to synchronous decoding is required
    */
    std::unique_ptr<IImage> LoadImageDataAsync(const ImageDecodeParam& decodeParam, uint32_t nIconSizeScaled);
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DECODER_ICO_H_
