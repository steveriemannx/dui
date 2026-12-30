#ifndef UI_CORE_IMAGEMANAGER_H_
#define UI_CORE_IMAGEMANAGER_H_

#include "dui/Core/Callback.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Image/ImageDecoder.h"
#include <string>
#include <vector>
#include <list>
#include <map>
#include <unordered_map>
#include <memory>
#include <chrono>

namespace ui 
{
class ImageInfo;
class ImageLoadParam;
class DpiManager;
class Window;
class Control;
class Image;

/** Callback type for deferred image release
 * @param [in] pImageData Image data interface of the original image
 * @param [in] imageFullPath Full path of the image
 * @return true allows putting it in the deferred release queue; false prevents putting it in the deferred release queue
 */
using ReleaseImageCallback = std::function<bool (const std::shared_ptr<ui::IImage>& pImageData,
                                                 const std::string& imageFullPath)>;

/** Image manager (image resource release is deferred; it maintains an internal queue of original images; to release an image immediately, use the ReleaseImageCallback callback to prevent it from entering the deferred release queue)
 */
class DUI_API ImageManager
{
public:
    ImageManager();
    ~ImageManager();
    ImageManager(const ImageManager&) = delete;
    ImageManager& operator = (const ImageManager&) = delete;

public:
    /** Load an image ImageInfo object
     * @param [in] loadParam Image loading attributes, including the image path and other information
     * @param [in] svgReplaceColorCallback Callback function for replacing color value parameters in SVG format
     * @param [out] bImageDataFromCache Returns true when the ImageData obtained from the cache shares the original image data; otherwise indicates it was reloaded
     * @return Smart pointer to the image ImageInfo object
     */
    std::shared_ptr<ImageInfo> GetImage(const ImageLoadParam& loadParam,
                                        SvgReplaceColorCallbackFunction svgReplaceColorCallback,
                                        bool& bImageDataFromCache);

    /** Remove all images from the cache
     */
    void RemoveAllImages();

    /** Release an original image from the cache (deferred release)
    * @param [in] pImageData Image data interface of the original image
    * @param [in] imageFullPath Full path of the image
    */
    void ReleaseImage(const std::shared_ptr<IImage>& pImageData, const std::string& imageFullPath);

    /** Cancel the release of the original image
    */
    void CancelReleaseImage(const std::shared_ptr<IImage>& pImageData);

    /** Process the deferred release queue: release image data whose timeout has elapsed and schedule the next processing (call only on the UI thread)
    */
    void ProcessDelayReleaseImage();

    /** Post a deferred release task: schedule one processing at the earliest timeout in the queue (call only on the UI thread)
    */
    void PostDelayReleaseImageTask();

    /** Set the callback for deferred image release; it can prevent image resources from entering the deferred release queue so they are released immediately
     *   Note: if the image resource is used in virtual list items, releasing the original image immediately reduces performance because the virtual list elements are refilled on every refresh
     * @param [in] callback Callback for deferred image release
     */
    void SetReleaseImageCallback(ReleaseImageCallback callback);

public:
    /** Set whether to intelligently match nearby scale-percentage images
    *   For example, when dpiScale is 120 and no exact image matches, an image with a scale percentage of 125 will be matched automatically
    *   This feature reduces the number of images needed for each DPI, lowering the effort of DPI adaptation
    */
    void SetAutoMatchScaleImage(bool bAutoMatchScaleImage);

    /** Get whether intelligent matching of nearby scale-percentage images is enabled
    */
    bool IsAutoMatchScaleImage() const;

    /** Set whether multithreaded asynchronous loading of image data is enabled by default
    */
    void SetImageAsyncLoad(bool bImageAsyncLoad);

    /** Get whether multithreaded asynchronous loading of image data is enabled by default
    */
    bool IsImageAsyncLoad() const;

public:
    /** Add to the deferred paint list
    * @param [in] pControl Control associated with the image
    * @param [in] pImage Image interface
    * @param [in] imageKey Key of the image resource
    */
    void AddDelayPaintData(Control* pControl, Image* pImage, const std::string& imageKey);

    /** Remove image-associated data from the deferred paint list
    * @param [in] pControl Control associated with the image
    * @param [in] pImage Image interface
    */
    void RemoveDelayPaintData(Control* pControl);
    void RemoveDelayPaintData(Image* pImage);

    /** Perform deferred painting (called when an image resource finishes loading on a worker thread)
    * @param [in] imageKey Key of the image resource
    */
    void DelayPaintImage(const std::string& imageKey);

private:
/** Callback when image information is destroyed, used to release image resources
    * @param[in] pImageInfo ImageInfo object corresponding to the image
    */
    static void CallImageInfoDestroy(ImageInfo* pImageInfo);

    /** Callback when image data is destroyed, used to release image resource data
    * @param[in] pImage Image data interface
    */
    static void CallImageDataDestroy(IImage* pImage);

private:
    /** Callback when image information is created
    * @param[in] pImageInfo ImageInfo object corresponding to the image
    */
    void OnImageInfoCreate(std::shared_ptr<ImageInfo>& pImageInfo);

    /** Callback when image information is destroyed, used to release image resources
     * @param[in] pImageInfo ImageInfo object corresponding to the image
     */
    void OnImageInfoDestroy(ImageInfo* pImageInfo);

    /** Callback when image data is created
     * @param[in] imageKey Key of the image
     * @param[in] pImage Image data interface
     * @param[in] fImageSizeScale Scale factor of the image
     */
    void OnImageDataCreate(const std::string& imageKey, std::shared_ptr<IImage>& pImage, float fImageSizeScale);

    /** Callback when image data is destroyed, used to release image resource data
     * @param[in] pImage Image data interface
     */
    void OnImageDataDestroy(IImage* pImage);

private:
    /** Find the image for the specified DPI scale percentage; one image can be provided per DPI to improve image quality at different DPIs
    *   Example: an image with a DPI scale percentage of 120 (i.e. scaled to 120%): "image.png" corresponds to "image@120.png"
    * @param [in] dpiScale DPI scale percentage to look up
    * @param [in] bIsMemoryArchive Whether to use memory-embedded resources
    * @param [in] imageFullPath Full path of the image resource
    * @param [out] dpiImageFullPath Returns the image resource path for the specified DPI, or an empty string if not found
    * @param [out] nImageFileDpiScale DPI scale percentage corresponding to the image
    */
    bool GetDpiScaleImageFullPath(uint32_t dpiScale, 
                                  bool bIsMemoryArchive,
                                  const std::string& imageFullPath,
                                  std::string& dpiImageFullPath,
                                  uint32_t& nImageFileDpiScale) const;

    /** Find the image for the specified DPI scale percentage; one image can be provided per DPI to improve image quality at different DPIs
    *   Example: an image with a DPI scale percentage of 120 (i.e. scaled to 120%): "image.png" corresponds to "image@120.png"
    * @param [in] dpiScale DPI scale percentage to look up
    * @param [in] bIsMemoryArchive Whether to use memory-embedded resources
    * @param [in] imageFullPath Full path of the image resource
    * @param [out] dpiImageFullPath Returns the image resource path for the specified DPI, or an empty string if not found
    */
    bool FindDpiScaleImageFullPath(uint32_t dpiScale, 
                                  bool bIsMemoryArchive,
                                  const std::string& imageFullPath,
                                  std::string& dpiImageFullPath) const;

    /** Get the image resource path for the specified DPI scale percentage
    *   Example: an image with a DPI scale percentage of 120 (i.e. scaled to 120%): "image.png" corresponds to "image@120.png"
    * @param [in] dpiScale DPI scale percentage to look up
    * @param [in] imageFullPath Full path of the image resource
    * @return Image resource path for the specified DPI, or an empty string on failure
    */
    std::string GetDpiScaledPath(uint32_t dpiScale, const std::string& imageFullPath) const;

    /** Generate an image key
    * @param [in] imageFullPath Full path of the image
    * @param [in] svgReplaceColors SVG image color replacement string
    */
    std::string CreateImageKey(const std::string& imageFullPath, const std::string& svgReplaceColors) const;

private:
    /** Whether to intelligently match nearby scale-percentage images
    */
    bool m_bAutoMatchScaleImage;

    /** Whether multithreaded asynchronous loading of image data is enabled by default
    */
    bool m_bImageAsyncLoad;

    /** Image resource cache entry: weak observer plus the identity of the
     * owned ImageInfo it referenced. The raw pointer is only compared during
     * destruction cleanup so an evicted stale owner cannot erase a newer cache
     * entry for the same load key.
     */
    struct TImageInfoCacheEntry
    {
        std::weak_ptr<ImageInfo> m_pImageInfo;
        ImageInfo* m_pImageInfoRaw = nullptr;
    };

    /** Image resource map (maps image load keys to image UI data)
    *   KEY: obtained from ImageLoadParam::GetLoadKey
    */
    std::unordered_map<std::string, TImageInfoCacheEntry> m_imageInfoMap;

    /** Original image data
    */
    struct TImageData
    {
        //Constructor
        TImageData() :
            m_fImageSizeScale(1.0f)
        {
        }
        TImageData(const std::shared_ptr<IImage>& pImage, float fImageSizeScale) :
            m_pImage(pImage),
            m_fImageSizeScale(fImageSizeScale)
        {
        }

        //Released image interface
        std::weak_ptr<IImage> m_pImage;

        //Image scale factor provided at load time
        float m_fImageSizeScale;
    };

    /** Image resource map (maps original image data keys to image data)
    *   KEY: obtained from ImageManager::GetDpiScaleImageFullPath, parameter: dpiImageFullPath
    */
    std::unordered_map<std::string, TImageData> m_imageDataMap;

    /** Original image data waiting to be released
    */
    struct TReleaseImageData
    {
        //Released image interface
        std::shared_ptr<IImage> m_pImage;

        //Data release time
        std::chrono::steady_clock::time_point m_releaseTime;
    };

    /** Index sorted by timeout (for efficiently finding timed-out data in time order)
    *   KEY: timeout time, VALUE: image data pointer
    */
    using TReleaseImageTimeMap = std::multimap<std::chrono::steady_clock::time_point, IImage*>;

    /** Original image data waiting to be released (KEY: image data pointer, supporting O(1) lookup and cancellation)
    */
    std::unordered_map<IImage*, TReleaseImageData> m_delayReleaseImageMap;

    /** Time index of original image data waiting to be released (sorted by timeout)
    */
    TReleaseImageTimeMap m_delayReleaseImageTimeMap;

    /** Whether the deferred release task has already been posted (avoids posting a timer task on every ReleaseImage)
    */
    bool m_bReleaseImageTaskPosted = false;

    /** Callback function for deferred image release
    */
    ReleaseImageCallback m_releaseImageCallback;

private:
    /** Data for deferred image painting (after an image resource finishes loading on a worker thread, the UI must be notified to repaint the image)
    */
    struct TImageDelayPaintData
    {
        ControlPtr m_pControl;          //Associated control interface
        ControlPtrT<Image> m_pImage;    //Associated image interface
        Image* m_pImageRaw;             //Raw pointer to the image interface (used as index KEY for the list node)
        std::string m_imageKey;             //Key of the image resource
    };
    std::list<TImageDelayPaintData> m_delayPaintImageList;

    /** Index of deferred paint data: KEY is the image interface pointer, used for O(1) deduplication and removal
    */
    std::unordered_map<Image*, std::list<TImageDelayPaintData>::iterator> m_delayPaintImageMap;

    /** Remove one entry from the deferred paint list (updating the index as well)
    */
    void EraseDelayPaintImage(std::list<TImageDelayPaintData>::iterator iter);
};

}
#endif //UI_CORE_IMAGEMANAGER_H_
