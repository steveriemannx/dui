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
    /** 异步解码：加载阶段只解析ICO文件的目录信息，像素解码放到解码线程中执行
    @param [in] decodeParam 图片解码的相关参数
    @param [in] nIconSizeScaled 期望加载的图标大小（已经按缩放比例调整过）
    @return 返回nullptr表示解析失败，需要回退到同步解码
    */
    std::unique_ptr<IImage> LoadImageDataAsync(const ImageDecodeParam& decodeParam, uint32_t nIconSizeScaled);
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DECODER_ICO_H_
