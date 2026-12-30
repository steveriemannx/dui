#ifndef UI_IMAGE_IMAGE_DECODER_H_
#define UI_IMAGE_IMAGE_DECODER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/Callback.h"
#include "dui/Utils/FilePath.h"
#include "dui/Image/ImageLoadLimit.h"

namespace ui
{
/** Bitmap interface
*/
class IBitmap;

/** Interface supporting multithreaded decoding (used by underlying decoders; supports deferred decoding on worker threads to avoid UI thread stalls from image decoding)
*/
class DUI_API IImageDelayDecode
{
public:
    virtual ~IImageDelayDecode() = default;

    /** Whether deferred data decoding is supported
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsDelayDecodeEnabled() const = 0;

    /** Whether deferred image data decoding is complete
    * @return Whether the deferred image data decoding operation has completed
    */
    virtual bool IsDelayDecodeFinished() const = 0;

    /** Get the index of the image frame currently decoded by deferred decoding (numbered from 0)
    */
    virtual uint32_t GetDecodedFrameIndex() const = 0;

    /** Set the asynchronous decoding state
    *   Called by the UI thread before submitting a decoding task (set to true), and cleared by the worker thread when the decoding task ends (set to false),
    *   to isolate concurrent access to intermediate decoding data between worker and UI threads
    * @param [in] bDecoding true indicates asynchronous decoding is about to start; false indicates it has ended
    */
    virtual void SetAsyncDecoding(bool /*bDecoding*/) {}

    /** Decode image data with deferred decoding (may be called from worker threads)
    * @param [in] nMinFrameIndex Minimum frame to decode to (frame index, numbered from 0)
    * @param [in] IsAborted Abort test function; returns true to abort, otherwise normal operation continues
    * @param [out] bDecodeError Returns true when an image decoding error occurred
    * @return Returns true on success, false on decoding failure or external abort
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) = 0;

    /** Merge the results of deferred image data decoding
    */
    virtual bool MergeDelayDecodeData() = 0;
};

/** Interface supporting multithreaded decoding (used by the application layer; supports deferred decoding on worker threads to avoid UI thread stalls from image decoding)
*/
class DUI_API IImageAsyncDecode
{
public:
    virtual ~IImageAsyncDecode() = default;

    /** Whether asynchronous decoding of image data is needed
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsAsyncDecodeEnabled() const = 0;

    /** Whether asynchronous image data decoding is complete
    * @return Whether the asynchronous image data decoding operation has completed
    */
    virtual bool IsAsyncDecodeFinished() const = 0;

    /** Get the index of the image frame currently decoded by asynchronous decoding (numbered from 0)
    * @return Index of the last frame that has finished decoding; returns (uint32_t)-1 if no frame has been decoded yet
    */
    virtual uint32_t GetDecodedFrameIndex() const = 0;

    /** Set the asynchronous decoding state (called by the UI thread before submitting a decoding task)
    * @param [in] bDecoding true indicates asynchronous decoding is about to start; false indicates it has ended
    */
    virtual void SetAsyncDecoding(bool /*bDecoding*/) {}

    /** Set the task ID for asynchronous decoding
    * @param [in] nTaskId Task ID on the worker thread
    */
    virtual void SetAsyncDecodeTaskId(size_t nTaskId) = 0;

    /** Get the task ID for asynchronous decoding
    */
    virtual size_t GetAsyncDecodeTaskId() const = 0;

    /** Decode image data asynchronously (may be called from worker threads)
    * @param [in] nMinFrameIndex Minimum frame to decode to (frame index, numbered from 0)
    * @param [in] IsAborted Abort test function; returns true to abort, otherwise normal operation continues
    * @param [out] bDecodeError Returns true when an image decoding error occurred
    * @return Returns true on success, false on decoding failure or external abort
    */
    virtual bool AsyncDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) = 0;

    /** Merge the results of asynchronous image data decoding
    */
    virtual bool MergeAsyncDecodeData() = 0;
};

/** Callback function for replacing colors in SVG format
*/
typedef std::function<UiColor(const std::string& strColor)> SvgReplaceColorCallbackFunction;

/** SVG vector image interface
*/
class DUI_API ISvgImage
{
public:
    virtual ~ISvgImage() = default;

    /** Get image width
    */
    virtual uint32_t GetWidth() const = 0;

    /** Get image height
    */
    virtual uint32_t GetHeight() const = 0;

    /** Width and height scale factor applied when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const = 0;

    /** Get a bitmap of the specified size with vector scaling
    * @param [in] szImageSize Width (cx) and height (cy) of the requested image
    * @param [in] svgReplaceColorCallback Callback function for replacing colors in SVG format
    */
    virtual std::shared_ptr<IBitmap> GetBitmap(const UiSize& szImageSize, SvgReplaceColorCallbackFunction svgReplaceColorCallback) = 0;
};

/** Single-frame bitmap image interface
*/
class DUI_API IBitmapImage : public IImageDelayDecode
{
public:
    virtual ~IBitmapImage() = default;

    /** Get image width
    */
    virtual uint32_t GetWidth() const = 0;

    /** Get image height
    */
    virtual uint32_t GetHeight() const = 0;

    /** Width and height scale factor applied when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const = 0;

    /** Get the bitmap
    * @param [out] bDecodeError Returns whether an image decoding error occurred
    * @return Interface pointer to the bitmap. If nullptr is returned and bDecodeError is false, the image has not finished decoding (in multithreaded decoding)
    *                          If nullptr is returned and bDecodeError is true, an image decoding error occurred
    */
    virtual std::shared_ptr<IBitmap> GetBitmap(bool* bDecodeError) = 0;
};

/** Default playback interval for animated images (milliseconds)
*/
#define IMAGE_ANIMATION_DELAY_MS        (100)

/** Minimum default playback interval for animated images (milliseconds)
*/
#define IMAGE_ANIMATION_DELAY_MS_MIN    (20) 

/** Animated image interface
*/
class DUI_API IAnimationImage: public IImageDelayDecode
{
public:
    virtual ~IAnimationImage() = default;

    /** Image data for one frame of a multi-frame image
    */
    class DUI_API AnimationFrame
    {
    public:
        bool m_bDataPending = false;        //Whether the data is pending decoding: true means pending and it must wait for decoding to finish before use
        bool m_bDataError = false;          //Whether a decoding error occurred for the data
        int32_t m_nFrameIndex = -1;         //Image frame index
        int32_t m_nOffsetX = 0;             //X-axis offset of this frame in the drawing area, in pixels
        int32_t m_nOffsetY = 0;             //Y-axis offset of this frame in the drawing area, in pixels
        std::shared_ptr<IBitmap> m_pBitmap; //Bitmap data of this frame, used for drawing

        /** Set frame playback duration in milliseconds
        */
        void SetDelayMs(int32_t nDelayMs)
        {
            if (nDelayMs <= 0) {
                //If not set, use the default value
                nDelayMs = IMAGE_ANIMATION_DELAY_MS;
            }
            else if (nDelayMs < IMAGE_ANIMATION_DELAY_MS_MIN) {
                //If below the minimum, clamp to the minimum value
                nDelayMs = IMAGE_ANIMATION_DELAY_MS_MIN;
            }
            m_nDelayMs = nDelayMs;
        }

        /** Get frame playback duration in milliseconds
        */
        int32_t GetDelayMs() const
        {
            return m_nDelayMs;
        }

    private:
        int32_t m_nDelayMs = IMAGE_ANIMATION_DELAY_MS;  //Playback duration of the image frame, in milliseconds
    };
public:
    /** Get image width
    */
    virtual uint32_t GetWidth() const = 0;

    /** Get image height
    */
    virtual uint32_t GetHeight() const = 0;

    /** Width and height scale factor applied when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const = 0;

    /** Get the number of frames in the image
    */
    virtual int32_t GetFrameCount() const = 0;

    /** Get the number of playback loops
    * @return Number of loops; -1 means play continuously
    */
    virtual int32_t GetLoopCount() const = 0;

    /** Query whether the image data for a frame is ready (with multithreaded decoding, frame data is decoded on a background thread)
    * @param [in] nFrameIndex Frame index, zero-based, range: [0, GetFrameCount())
    */
    virtual bool IsFrameDataReady(uint32_t nFrameIndex) = 0;

    /** Get the playback duration of an image frame in milliseconds
    * @param [in] nFrameIndex Frame index, zero-based, range: [0, GetFrameCount())
    */
    virtual int32_t GetFrameDelayMs(uint32_t nFrameIndex) = 0;

    /** Read one frame of data
    * @param [in] nFrameIndex Frame index, zero-based, range: [0, GetFrameCount())
    * @param [in] szDestRectSize Size of the destination area, used for scaling vector images
    * @param [out] pAnimationFrame Returns the bitmap data for this frame
    * @return Returns true on success, false on failure
    */
    virtual bool ReadFrameData(int32_t nFrameIndex, const UiSize& szDestRectSize, AnimationFrame* pAnimationFrame) = 0;
};

/** Smart pointer to AnimationFrame
*/
typedef std::shared_ptr<IAnimationImage::AnimationFrame> AnimationFramePtr;

/** Image type
*/
enum class DUI_API ImageType
{
    kImageBitmap,       //Bitmap type, single frame; resizing is lossy and degrades display quality
    kImageSvg,          //SVG vector image, single frame; resizing is vector-based and displays better
    kImageAnimation     //Animated image, multiple frames
};

/** Width and height scale factor applied when loading the original image: no-scaling value
*/
#define IMAGE_SIZE_SCALE_NONE (1.0f) 

/** Image interface
*/
class DUI_API IImage: public IImageAsyncDecode
{
public:
    virtual ~IImage() = default;

public:
    /** Get image width
    */
    virtual int32_t GetWidth() const = 0;

    /** Get image height
    */
    virtual int32_t GetHeight() const = 0;

    /** Width and height scale factor applied when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const = 0;

    /** Get the image type
    */
    virtual ImageType GetImageType() const = 0;

    /** Get image data
    * @return Returns image data only when ImageType==ImageType::kImageBitmap
    */
    virtual std::shared_ptr<IBitmapImage> GetImageBitmap() const { return nullptr; }

    /** Get image data
    * @return Returns image data only when ImageType==ImageType::kImageSvg
    */
    virtual std::shared_ptr<ISvgImage> GetImageSvg() const { return nullptr; }

    /** Get image data
    * @return Returns image data only when ImageType==ImageType::kImageAnimation
    */
    virtual std::shared_ptr<IAnimationImage> GetImageAnimation() const { return nullptr; }
};

/** Input parameters for image decoding
*/
struct ImageDecodeParam
{
public:
    //File path
    FilePath m_imageFilePath;

    //File header data (1KB, used to select the image decoder)
    std::vector<uint8_t> m_fileHeaderData;

    //File data (if empty, file data has not been loaded and must be read from the file path)
    std::shared_ptr<std::vector<uint8_t>> m_pFileData;

    //Destination area size, used to optimize loading performance
    UiSize m_rcMaxDestRectSize;

    //Requested loading scale factor
    float m_fImageSizeScale = 1.0f;

    //Whether to support asynchronous worker-thread decoding of image data
    bool m_bAsyncDecode = false;

    //Setting for code assertions when image loading fails (enabled in debug builds, used to diagnose errors during image loading, especially failures caused by invalid image data)
    bool m_bAssertEnabled = true;

    //Image load limits (to prevent decompression bombs: tiny compressed files that decode to huge pixel memory)
    ImageLoadLimits m_loadLimits;

    //Whether rejected for exceeding image load limits (set by the decoder; the caller uses this to skip the image-load-failure assertion)
    mutable bool m_bLoadLimitExceeded = false;

public:
    //For multi-frame images, whether to load all frames (true loads all frames; false loads only frame 1 as a single-frame image)
    bool m_bLoadAllFrames = true;

    //For ICO format, whether to load multiple frames as an animation (by default ICO is displayed as a single frame)
    bool m_bIconAsAnimation = false;

    //For ICO format, icon size to load
    uint32_t m_nIconSize = 0;

    //For ICO format, per-frame playback interval in milliseconds (effective only when m_bIconAsAnimation && m_bLoadAllFrames are true)
    uint32_t m_nIconFrameDelayMs = 1000;

    //For PAG format, frame rate for decoding the animation
    float m_fPagMaxFrameRate = 30.0f;

    //Color replacement parameters for SVG format (supports replacing color A with color B, avoiding a separate SVG file for each color theme; now one SVG suffices)
    std::string m_svgReplaceColors;

    //Callback function for replacing color value parameters in SVG format
    SvgReplaceColorCallbackFunction m_svgReplaceColorCallback;
};

/** Image decoder interface
*/
class DUI_API IImageDecoder
{
public:
    virtual ~IImageDecoder() = default;
        
    /** Get the format name supported by this decoder
    */
    virtual std::string GetFormatName() const = 0;

    /** Check whether this decoder supports the given file name
    * @param [in] imageFilePath Real file name (e.g. "File.jpg", may include a path), or virtual file name (e.g. "icon:1")
    */
    virtual bool CanDecode(const std::string& imageFilePath) const = 0;
         
    /** Check whether this decoder supports the given data stream
    * @param [in] data Start address of the data
    * @param [in] dataLen Length of the data
    */
    virtual bool CanDecode(const uint8_t* data, size_t dataLen) const = 0;

    /** Load and decode image data, returning the decoded image data
    @param [in] decodeParam Parameters related to image decoding
    */
    virtual std::unique_ptr<IImage> LoadImageData(const ImageDecodeParam& decodeParam) = 0;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DECODER_H_
