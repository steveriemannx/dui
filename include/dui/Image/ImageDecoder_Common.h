#ifndef UI_IMAGE_IMAGE_DECODER_COMMON_H_
#define UI_IMAGE_IMAGE_DECODER_COMMON_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** General image decoder interface, supports decoding of multiple image formats, such as BMP format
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
    * @param [in] imageFilePath Physical file name (e.g.: "File.jpg", can include a path), or virtual file name (e.g.: "icon:1")
    */
    virtual bool CanDecode(const std::string& imageFilePath) const override;

    /** Check whether this decoder supports the given data stream
    * @param [in] data The start address of the data
    * @param [in] dataLen The length of the data
    */
    virtual bool CanDecode(const uint8_t* data, size_t dataLen) const override;

    /** Load and decode the image data, return the decoded image data
    @param [in] decodeParam The parameters related to image decoding
    */
    virtual std::unique_ptr<IImage> LoadImageData(const ImageDecodeParam& decodeParam) override;

private:
    /** 异步解码：加载阶段只解析图片的宽高，像素解码放到解码线程中执行
    @param [in] decodeParam 图片解码的相关参数
    @return 返回nullptr表示不支持异步解码或者解析图片信息失败，需要回退到同步解码
    */
    std::unique_ptr<IImage> LoadImageDataAsync(const ImageDecodeParam& decodeParam);
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DECODER_COMMON_H_
