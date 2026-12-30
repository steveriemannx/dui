#include "dui/Image/Image_GIF.h"
#include "dui/Image/FrameSequence_gif.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Render/IRender.h"

#include "third_party/giflib/gif_lib.h"
#include <atomic>
#include <climits>
#include <cstdint>

namespace ui
{
//In-memory data source structure: stores GIF data in memory, total size, and current read position
typedef struct {
    const unsigned char* data;  // Pointer to the raw GIF data in memory
    size_t size;                // Total number of data bytes
    size_t position;            // Current read offset (starting from 0)
} UiGifMemorySource;

/** Custom memory read function
* @param gif: Internal giflib file handle
* @param buf: Buffer receiving data
* @param len: Number of bytes requested
* @return: Number of bytes actually read (0 means end of data)
*/
static int UiGifMemoryReadFunc(GifFileType* gif, GifByteType* buf, int len)
{
    if (gif == nullptr || buf == nullptr || len <= 0) {
        return 0;
    }

    // Get the memory data source from UserData
    UiGifMemorySource* source = (UiGifMemorySource*)gif->UserData;
    if (source == nullptr || source->data == nullptr || source->position >= source->size) {
        return 0;  // Data exhausted
    }

    // Calculate the number of bytes actually readable (avoid out-of-bounds)
    // Prevent size_t -> int truncation (only theoretical extremely large GIFs would trigger this)
    size_t bytes_available = source->size - source->position;
    size_t bytes_to_read = (static_cast<size_t>(len) > bytes_available) ? bytes_available : static_cast<size_t>(len);
    // In practice GIFs do not exceed INT_MAX; cast once more here
    if (bytes_to_read > static_cast<size_t>(INT_MAX)) {
        bytes_to_read = static_cast<size_t>(INT_MAX);
    }

    // Copy data from memory to the buffer
    memcpy(buf, source->data + source->position, bytes_to_read);
    source->position += bytes_to_read;

    return static_cast<int>(bytes_to_read);
}

/** Initialize the decoder: create a GIF decode handle from memory data
* @param data: Raw GIF data in memory
* @param size: Total number of data bytes
* @param error_code: Output error code (see D_GIF_* constants)
* @return: Returns the GifFileType handle on success, or nullptr on failure
*/
static GifFileType* UiGifInitDecoder(const unsigned char* data, size_t size, int* error_code)
{
    // Validate input parameters
    if (data == nullptr || size == 0 || error_code == nullptr) {
        if (error_code != nullptr) {
            *error_code = D_GIF_ERR_OPEN_FAILED;
        }
        return nullptr;
    }

    // Initialize the memory data source
    UiGifMemorySource* source = (UiGifMemorySource*)malloc(sizeof(UiGifMemorySource));
    if (source == nullptr) {
        *error_code = D_GIF_ERR_NOT_ENOUGH_MEM;
        return nullptr;
    }
    source->data = data;
    source->size = size;
    source->position = 0;

    // Call DGifOpen to create the decode handle
    GifFileType* gif = DGifOpen(source, UiGifMemoryReadFunc, error_code);
    if (gif == nullptr) {
        free(source);
        return nullptr;
    }
    return gif;
}

/** Release decoder resources (including the memory data source and GIF handle)
 * @param gif: GifFileType handle to release
 * @param error_code: Output error code on close (may be nullptr)
 */
static void UiGifFreeDecoder(GifFileType* gif, int* error_code)
{
    if (gif == nullptr) {
        return;
    }

    // Release the memory data source (stored in UserData)
    if (gif->UserData != nullptr) {
        free(gif->UserData);
        gif->UserData = nullptr;
    }

    // Close the GIF handle
    DGifCloseFile(gif, error_code);
}

/** Pre-scan the GIF frame count (without allocating pixel memory, avoiding running out of memory when DGifSlurp decodes all frames at once)
* @param [in] fileData Image file data (if empty, open by file path)
* @param [in] imageFilePath Image file path
* @param [in] nMaxFrames Maximum frame count (stop scanning early when exceeded)
* @return Returns the frame count; 0 means scan failed (corrupted image data)
*/
static uint32_t UiGifGetFrameCount(const std::vector<uint8_t>& fileData,
                                   const FilePath& imageFilePath,
                                   uint32_t nMaxFrames)
{
    int nErrorCode = 0;
    GifFileType* dec = nullptr;
    if (!fileData.empty()) {
        dec = UiGifInitDecoder(fileData.data(), fileData.size(), &nErrorCode);
    }
    else {
        std::string gifFileName = imageFilePath.NativePathA();
        dec = DGifOpenFileName(gifFileName.c_str(), &nErrorCode);
    }
    if (dec == nullptr) {
        return 0;
    }

    uint32_t nFrameCount = 0;
    bool bOk = true;
    GifRecordType recordType = UNDEFINED_RECORD_TYPE;
    do {
        if (DGifGetRecordType(dec, &recordType) == GIF_ERROR) {
            bOk = false;
            break;
        }
        if (recordType == IMAGE_DESC_RECORD_TYPE) {
            ++nFrameCount;
            if (DGifGetImageHeader(dec) == GIF_ERROR) {
                bOk = false;
                break;
            }
            //Skip the pixel data of this frame
            int nCodeSize = 0;
            GifByteType* pCodeBlock = nullptr;
            if (DGifGetCode(dec, &nCodeSize, &pCodeBlock) == GIF_ERROR) {
                bOk = false;
                break;
            }
            while (pCodeBlock != nullptr) {
                if (DGifGetCodeNext(dec, &pCodeBlock) == GIF_ERROR) {
                    bOk = false;
                    break;
                }
            }
            if (!bOk) {
                break;
            }
            if (nFrameCount > nMaxFrames) {
                //Frame count limit exceeded; stop scanning
                break;
            }
        }
        else if (recordType == EXTENSION_RECORD_TYPE) {
            int nExtCode = 0;
            GifByteType* pExtension = nullptr;
            if (DGifGetExtension(dec, &nExtCode, &pExtension) == GIF_ERROR) {
                bOk = false;
                break;
            }
            while (pExtension != nullptr) {
                if (DGifGetExtensionNext(dec, &pExtension) == GIF_ERROR) {
                    bOk = false;
                    break;
                }
            }
            if (!bOk) {
                break;
            }
        }
    } while (recordType != TERMINATE_RECORD_TYPE);

    UiGifFreeDecoder(dec, &nErrorCode);
    return bOk ? nFrameCount : 0;
}

// RGBA pixel structure
struct UiGifRGBA {
    uint8_t r, g, b, a;
};

/** Parse a GIF file into frame-by-frame RGBA data
 * @param gif GIF image data decoder
 * @param nFrameIndex Which frame to load
 * @param fImageSizeScale Image scaling ratio
 * @param canvas Canvas
 * @param nPrevFrameIndex Index of the previous frame
 * @return Returns the created frame data
 */
static AnimationFramePtr UiGifToRgbaFrames(FrameSequence_gif& gif,
                                           int32_t nFrameIndex,
                                           float fImageSizeScale,
                                           std::vector<UiGifRGBA>& canvas,
                                           int32_t& nPrevFrameIndex)
{
    ASSERT((nFrameIndex >= 0) && (nFrameIndex < gif.GetFrameCount()));
    if ((nFrameIndex < 0) || (nFrameIndex >= gif.GetFrameCount())) {
        return nullptr;
    }

    ASSERT(nPrevFrameIndex == (nFrameIndex - 1));
    if (nPrevFrameIndex != (nFrameIndex - 1)) {
        return nullptr;
    }

    // Check whether the GIF width and height are valid
    ASSERT((gif.GetWidth() > 0) && (gif.GetHeight() > 0));
    if ((gif.GetWidth() <= 0) || (gif.GetHeight() <= 0)) {
        return nullptr;
    }

    // Get the render factory instance
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return nullptr;
    }

    const int32_t nImageWidth = gif.GetWidth();
    const int32_t nImageHeight = gif.GetHeight();
    // Safely calculate the total canvas pixel count: promote to size_t before multiplying to avoid int32_t overflow
    if (nImageWidth <= 0 || nImageHeight <= 0) {
        return nullptr;
    }
    if ((size_t)nImageWidth > (SIZE_MAX / (size_t)nImageHeight)) {
        // Overflow protection: image pixel count exceeds size_t capacity
        ASSERT(!"Image_GIF: canvas too large");
        return nullptr;
    }
    const size_t canvas_pixel_count = (size_t)nImageWidth * (size_t)nImageHeight;
    const int32_t outputPixelStride = nImageWidth;
    if (canvas.size() != canvas_pixel_count) {
        canvas.resize(canvas_pixel_count); // Initialize the canvas
    }

    // Pre-create the bitmap object for the current frame
    std::shared_ptr<IBitmap> pBitmap(pRenderFactory->CreateBitmap());
    if (pBitmap == nullptr) {
        return nullptr;
    }

    AnimationFramePtr pFrameData = std::make_shared<IAnimationImage::AnimationFrame>();
    pFrameData->m_nFrameIndex = nFrameIndex;
    pFrameData->m_nOffsetX = 0;
    pFrameData->m_nOffsetY = 0;
    pFrameData->m_bDataPending = false;
    pFrameData->m_pBitmap = pBitmap;

    // Get the data of the current frame
    if (!gif.DrawFrame(nFrameIndex, (Color8888*)canvas.data(), outputPixelStride, nPrevFrameIndex)) {
        return nullptr;
    }

    // Update the bitmap data
    bool bInitOk = false;
#ifdef DUI_BUILD_FOR_WIN
    //Windows uses BGRA format: swap R and B channels in place first, then swap back after generating the bitmap
    //(avoids copying the whole canvas every frame, reducing memory allocation and data copying)
    for (auto& pixelColor : canvas) {
        std::swap(pixelColor.b, pixelColor.r);
    }
    bInitOk = pFrameData->m_pBitmap->Init(nImageWidth, nImageHeight, canvas.data(), fImageSizeScale);
    for (auto& pixelColor : canvas) {
        std::swap(pixelColor.b, pixelColor.r);
    }
#else
    bInitOk = pFrameData->m_pBitmap->Init(nImageWidth, nImageHeight, canvas.data(), fImageSizeScale);
#endif
    if (!bInitOk) {
        //Bitmap initialization failed; treat as decode failure
        return nullptr;
    }

    nPrevFrameIndex = nFrameIndex;
    return pFrameData;
}

struct Image_GIF::TImpl
{
    //Image file path
    FilePath m_imageFilePath;

    //File data
    std::vector<uint8_t> m_fileData;

    //Image width
    uint32_t m_nWidth = 0;

    //Image height
    uint32_t m_nHeight = 0;

    //Total image frame count
    int32_t m_nFrameCount = 0;

    //Playback loop count
    int32_t m_nLoops = -1;

    //Whether to load all frames
    bool m_bLoadAllFrames = true;

    //Whether assertions are allowed on corrupted image data
    bool m_bAssertEnabled = true;

    //Whether there is an image data decode error
    bool m_bDecodeError = false;

    //Scaling ratio
    float m_fImageSizeScale = IMAGE_SIZE_SCALE_NONE;

    //Data of each image frame
    std::vector<AnimationFramePtr> m_frames;

    //Playback delay of each frame, milliseconds
    std::vector<int32_t> m_framesDelayMs;

public:
    //Data of each image frame (lazily decoded data)
    std::vector<AnimationFramePtr> m_delayFrames;

    //Whether asynchronous thread decoding of image data is supported
    bool m_bAsyncDecode = false;

    //Whether image data is being decoded
    std::atomic<bool> m_bAsyncDecoding = false;

    //Handle after loading
    GifFileType* m_gifDecoder = nullptr;

    //Implementation wrapper for GIF decoding
    FrameSequence_gif m_gifFrameSequence;

    //Canvas for drawing the GIF image
    std::vector<UiGifRGBA> m_gifCanvas;

    //Index of the previous frame
    int32_t m_nLastFrameIndex = -1;

public:
    //Initialize from an already opened file handle
    bool InitImageData(GifFileType* dec,
                       std::vector<uint8_t>& fileData,
                       bool bLoadAllFrames,
                       bool bAsyncDecode,
                       float fImageSizeScale,
                       const UiSize& rcMaxDestRectSize)
    {
        ASSERT(dec != nullptr);
        if (dec == nullptr) {
            return false;
        }
        if (!m_gifFrameSequence.Init(dec)) {
            m_gifFrameSequence.Clear();
            UiGifFreeDecoder(dec, nullptr);
            //On load failure, restore the original file data
            m_fileData.swap(fileData);
            return false;
        }

        m_fImageSizeScale = fImageSizeScale;
        m_bLoadAllFrames = bLoadAllFrames;
        m_bAsyncDecode = bAsyncDecode;

        m_nWidth = (uint32_t)m_gifFrameSequence.GetWidth();
        m_nHeight = (uint32_t)m_gifFrameSequence.GetHeight();
        m_nFrameCount = (int32_t)m_gifFrameSequence.GetFrameCount();

        if (m_bAssertEnabled) {
            ASSERT(m_nWidth > 0);
            ASSERT(m_nHeight > 0);
            ASSERT(m_nFrameCount > 0);
        }
        if ((m_nFrameCount <= 0) || ((int32_t)m_nWidth <= 0) || ((int32_t)m_nHeight <= 0)) {
            //Image format is valid but image data is corrupted (do not restore file data)
            m_bDecodeError = true;
            UiGifFreeDecoder(dec, nullptr);
            m_gifFrameSequence.Clear();
            return false;
        }
        

        float fScale = fImageSizeScale;
        if (ImageUtil::GetBestImageScale(rcMaxDestRectSize, m_nWidth, m_nHeight, fImageSizeScale, fScale)) {
            m_nWidth = ImageUtil::GetScaledImageSize(m_nWidth, fScale);
            m_nHeight = ImageUtil::GetScaledImageSize(m_nHeight, fScale);
            m_fImageSizeScale = fScale;
        }
        else {
            m_nWidth = ImageUtil::GetScaledImageSize(m_nWidth, fImageSizeScale);
            m_nHeight = ImageUtil::GetScaledImageSize(m_nHeight, fImageSizeScale);
        }
        ASSERT(m_nWidth > 0);
        ASSERT(m_nHeight > 0);
        ASSERT(m_nFrameCount > 0);

        if ((m_nFrameCount <= 0) || (m_nWidth == 0) || (m_nHeight == 0)) {
            //Load failed
            m_bDecodeError = true;
            UiGifFreeDecoder(dec, nullptr);
            m_gifFrameSequence.Clear();
            return false;
        }
        //Playback loop count
        m_nLoops = m_gifFrameSequence.GetDefaultLoopCount();
        if (m_nLoops < 1) {
            m_nLoops = -1;
        }

        //Extract the playback time of each frame
        m_framesDelayMs.clear();
        for (int frame_idx = 0; frame_idx < m_nFrameCount; ++frame_idx) {
            GraphicsControlBlock gcb;
            memset(&gcb, 0, sizeof(GraphicsControlBlock));
            DGifSavedExtensionToGCB(dec, frame_idx, &gcb);
            m_framesDelayMs.push_back(gcb.DelayTime * 10);
        }

        m_gifDecoder = dec;
        m_gifCanvas.clear();
        m_nLastFrameIndex = -1;
        return true;
    }

    //Clean up resources
    void ClearImageData()
    {
        if (m_gifDecoder != nullptr) {
            UiGifFreeDecoder(m_gifDecoder, nullptr);
            m_gifDecoder = nullptr;
        }
        m_gifFrameSequence.Clear();
        std::vector<uint8_t> fileData;
        m_fileData.swap(fileData);

        std::vector<UiGifRGBA> gifCanvas;
        m_gifCanvas.swap(gifCanvas);
    }

    //Whether decoding is complete
    bool IsDecodeFinished() const
    {
        if (((int32_t)m_frames.size() == m_nFrameCount) || m_bDecodeError) {
            return true;
        }
        return false;
    }
};

Image_GIF::Image_GIF()
{
    m_impl = std::make_unique<TImpl>();
}

Image_GIF::~Image_GIF()
{
    m_impl->ClearImageData();
}

bool Image_GIF::LoadImageFile(std::vector<uint8_t>& fileData,
                              const FilePath& imageFilePath,
                              bool bLoadAllFrames,
                              bool bAsyncDecode,
                              float fImageSizeScale,
                              const UiSize& rcMaxDestRectSize,
                              bool bAssertEnabled,
                              const ImageLoadLimits& loadLimits,
                              bool* bLimitExceeded)
{
    if (bLimitExceeded != nullptr) {
        *bLimitExceeded = false;
    }
    ASSERT(!fileData.empty() || !imageFilePath.IsEmpty());
    if (fileData.empty() && imageFilePath.IsEmpty()) {
        return false;
    }
    m_impl->m_bDecodeError = false;
    m_impl->m_bAssertEnabled = bAssertEnabled;
    m_impl->m_imageFilePath = imageFilePath;
    m_impl->m_fileData.clear();
    m_impl->m_fileData.swap(fileData);

    //Check whether canvas dimensions and frame count exceed limits (must be before DGifSlurp allocates pixel memory)
    auto CheckGifLimit = [&](GifFileType* dec, bool& bLimit) -> bool {
        bLimit = false;
        const uint32_t nCanvasWidth = (uint32_t)dec->SWidth;
        const uint32_t nCanvasHeight = (uint32_t)dec->SHeight;
        if (!CheckImageSizeLimit(loadLimits, nCanvasWidth, nCanvasHeight, 1,
                                 imageFilePath, "GIF")) {
            bLimit = true;
            return false;
        }
        const uint32_t nFrameCount = UiGifGetFrameCount(m_impl->m_fileData, imageFilePath,
                                                        loadLimits.m_nMaxFrames);
        if (nFrameCount == 0) {
            //Corrupted image data
            return false;
        }
        if (nFrameCount > loadLimits.m_nMaxFrames) {
            //Frame count exceeds limit (log output)
            CheckImageSizeLimit(loadLimits, nCanvasWidth, nCanvasHeight, nFrameCount,
                                imageFilePath, "GIF");
            bLimit = true;
            return false;
        }
        return true;
    };

    if (!m_impl->m_fileData.empty()) {
        int nErrorCode = 0;
        GifFileType* dec = UiGifInitDecoder(m_impl->m_fileData.data(), m_impl->m_fileData.size(), &nErrorCode);
        if (dec == nullptr) {
            //On load failure, restore the original file data
            m_impl->m_fileData.swap(fileData);
            return false;
        }
        bool bLimit = false;
        if (!CheckGifLimit(dec, bLimit)) {
            UiGifFreeDecoder(dec, nullptr);
            if (bLimit && (bLimitExceeded != nullptr)) {
                *bLimitExceeded = true;
            }
            m_impl->m_fileData.swap(fileData);
            m_impl->m_bDecodeError = true;
            return false;
        }
        return m_impl->InitImageData(dec, fileData, bLoadAllFrames, bAsyncDecode, fImageSizeScale, rcMaxDestRectSize);
    }
    else {
        std::string gifFileName = imageFilePath.NativePathA();
        ASSERT(!gifFileName.empty());
        int nErrorCode = 0;
        GifFileType* dec = DGifOpenFileName(gifFileName.c_str(), &nErrorCode);
        if (dec == nullptr) {
            return false;
        }
        bool bLimit = false;
        if (!CheckGifLimit(dec, bLimit)) {
            UiGifFreeDecoder(dec, nullptr);
            if (bLimit && (bLimitExceeded != nullptr)) {
                *bLimitExceeded = true;
            }
            m_impl->m_bDecodeError = true;
            return false;
        }
        std::vector<uint8_t> emptyFileData;
        return m_impl->InitImageData(dec, emptyFileData, bLoadAllFrames, bAsyncDecode, fImageSizeScale, rcMaxDestRectSize);
    }
}

bool Image_GIF::IsDelayDecodeEnabled() const
{
    if (m_impl->m_bAsyncDecode && (m_impl->m_gifDecoder != nullptr)) {
        return true;
    }
    return false;
}

bool Image_GIF::IsDelayDecodeFinished() const
{
    if (m_impl->m_bAsyncDecoding) {
        return false;
    }
    if (m_impl->m_bDecodeError || (m_impl->m_gifDecoder == nullptr)) {
        return true;
    }
    size_t totalSize = m_impl->m_frames.size() + m_impl->m_delayFrames.size();
    if (totalSize > (size_t)INT32_MAX) {
        return true;
    }
    return (int32_t)totalSize == m_impl->m_nFrameCount;
}

uint32_t Image_GIF::GetDecodedFrameIndex() const
{
    if (m_impl->m_frames.empty()) {
        //No decoded frames
        return (uint32_t)-1;
    }
    else {
        return (uint32_t)m_impl->m_frames.size() - 1;
    }
}

void Image_GIF::SetAsyncDecoding(bool bDecoding)
{
    m_impl->m_bAsyncDecoding = bDecoding;
}

bool Image_GIF::DelayDecode(uint32_t nMinFrameIndex, std::function<bool(void)> IsAborted, bool* bDecodeError)
{
    if (!IsDelayDecodeEnabled()) {
        return false;
    }
    ASSERT(m_impl->m_nFrameCount > 0);
    if (m_impl->m_nFrameCount <= 0) {
        m_impl->m_bDecodeError = true;
    }
    if (m_impl->m_bDecodeError) {
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        return false;
    }
    //Under normal scheduling this state is set by the UI thread before posting the task; setting it here supports direct DelayDecode calls
    m_impl->m_bAsyncDecoding = true;
    const size_t nFrameCount = (size_t)m_impl->m_nFrameCount;

    bool bRet = true;
    float fImageSizeScale = m_impl->m_fImageSizeScale;    
    while (((IsAborted == nullptr) || !IsAborted()) &&
           (nMinFrameIndex >= (m_impl->m_frames.size() + m_impl->m_delayFrames.size())) &&
           ((m_impl->m_frames.size() + m_impl->m_delayFrames.size()) < nFrameCount)) {        
        //Decode one frame at a time
        const int32_t nFrameIndex = (int32_t)(m_impl->m_delayFrames.size() + m_impl->m_frames.size());
        AnimationFramePtr pNewAnimationFrame;
        pNewAnimationFrame = UiGifToRgbaFrames(m_impl->m_gifFrameSequence,
                                               nFrameIndex,
                                               fImageSizeScale,
                                               m_impl->m_gifCanvas,
                                               m_impl->m_nLastFrameIndex);
        if (pNewAnimationFrame != nullptr) {
            //Note: Do not call GetFrameDelayMs() here; that function reads m_frames merged by the UI thread;
            //      the worker thread only reads m_framesDelayMs, which is written during loading and not modified afterwards
            int32_t nFrameDelayMs = IMAGE_ANIMATION_DELAY_MS;
            if ((size_t)nFrameIndex < m_impl->m_framesDelayMs.size()) {
                nFrameDelayMs = m_impl->m_framesDelayMs[(size_t)nFrameIndex];
            }
            pNewAnimationFrame->SetDelayMs(nFrameDelayMs);
            m_impl->m_delayFrames.push_back(pNewAnimationFrame);
        }
        else {
            bRet = false;
            m_impl->m_bDecodeError = true;
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
            break;
        }
    }

    m_impl->m_bAsyncDecoding = false;
    return bRet;
}

bool Image_GIF::MergeDelayDecodeData()
{
    GlobalManager::Instance().AssertUIThread();
    bool bRet = false;
    if (!m_impl->m_bAsyncDecoding && !m_impl->m_delayFrames.empty()) {
        //Merge data
        for (auto p : m_impl->m_delayFrames) {
            m_impl->m_frames.push_back(p);
        }
        m_impl->m_delayFrames.clear();
        bRet = true;
    }
    if (!m_impl->m_bAsyncDecoding) {
        //If decoding is complete, release image resources
        bool bDecodeFinished = (int32_t)m_impl->m_frames.size() == m_impl->m_nFrameCount;
        if (bDecodeFinished || m_impl->m_bDecodeError) {
            m_impl->ClearImageData();
        }
    }
    return bRet;
}

uint32_t Image_GIF::GetWidth() const
{
    return m_impl->m_nWidth;
}

uint32_t Image_GIF::GetHeight() const
{
    return m_impl->m_nHeight;
}

float Image_GIF::GetImageSizeScale() const
{
    return m_impl->m_fImageSizeScale;
}

int32_t Image_GIF::GetFrameCount() const
{
    return m_impl->m_nFrameCount;
}

int32_t Image_GIF::GetLoopCount() const
{
    return m_impl->m_nLoops;
}

bool Image_GIF::IsFrameDataReady(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_impl->m_bAsyncDecode) {
        if (nFrameIndex < m_impl->m_frames.size()) {
            return true;
        }
        return false;
    }
    else {
        return true;
    }
}

int32_t Image_GIF::GetFrameDelayMs(uint32_t nFrameIndex)
{
    if (nFrameIndex < m_impl->m_frames.size()) {
        auto pAnimationFrame = m_impl->m_frames[nFrameIndex];
        if (pAnimationFrame != nullptr) {
            return pAnimationFrame->GetDelayMs();
        }
    }
    if (nFrameIndex < m_impl->m_framesDelayMs.size()) {
        IAnimationImage::AnimationFrame frame;
        frame.SetDelayMs(m_impl->m_framesDelayMs[nFrameIndex]);
        return frame.GetDelayMs();
    }
    return IMAGE_ANIMATION_DELAY_MS;
}

bool Image_GIF::ReadFrameData(int32_t nFrameIndex, const UiSize& /*szDestRectSize*/, AnimationFrame* pAnimationFrame)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(pAnimationFrame != nullptr);
    if (pAnimationFrame == nullptr) {
        return false;
    }
    pAnimationFrame->m_bDataPending = true;
    pAnimationFrame->m_bDataError = false;
    ASSERT((nFrameIndex >= 0) && (nFrameIndex < m_impl->m_nFrameCount));
    if ((nFrameIndex < 0) || (nFrameIndex >= m_impl->m_nFrameCount)) {
        return false;
    }
    ASSERT(m_impl->m_nFrameCount > 0);
    if (m_impl->m_nFrameCount <= 0) {
        m_impl->m_bDecodeError = true;
        pAnimationFrame->m_bDataError = true;
        return false;
    }
    if (m_impl->m_bDecodeError) {
        pAnimationFrame->m_bDataError = true;
        return false;
    }

    if (!m_impl->m_bAsyncDecode) {
        //Synchronous decode case: decode the required frames
        while ((nFrameIndex >= (int32_t)m_impl->m_frames.size()) &&
               ((int32_t)m_impl->m_frames.size() < m_impl->m_nFrameCount)) {
            ASSERT(m_impl->m_delayFrames.empty());
            uint32_t nInitFrameIndex = (uint32_t)m_impl->m_frames.size();
            float fImageSizeScale = m_impl->m_fImageSizeScale;

            //Decode one frame at a time
            AnimationFramePtr pNewAnimationFrame;
            pNewAnimationFrame = UiGifToRgbaFrames(m_impl->m_gifFrameSequence,
                                                   nInitFrameIndex,
                                                   fImageSizeScale,
                                                   m_impl->m_gifCanvas,
                                                   m_impl->m_nLastFrameIndex);

            if (pNewAnimationFrame != nullptr) {
                //Note: The delay here is that of the frame currently being decoded (nInitFrameIndex), not the target frame's delay
                pNewAnimationFrame->SetDelayMs(GetFrameDelayMs(nInitFrameIndex));
                m_impl->m_frames.push_back(pNewAnimationFrame);
            }
            else {
                //Image decode error
                m_impl->m_bDecodeError = true;
                pAnimationFrame->m_bDataError = true;
                break;
            }
        }

        if (m_impl->IsDecodeFinished()) {
            m_impl->ClearImageData();
        }
        else if (!m_impl->m_bDecodeError) {
            ASSERT((nFrameIndex < (int32_t)m_impl->m_frames.size()));
            if ((nFrameIndex >= (int32_t)m_impl->m_frames.size())) {
                pAnimationFrame->m_bDataError = true;
                return false;
            }
        }
    }
    else {
        //Merge data
        MergeDelayDecodeData();
    }
    bool bRet = false;
    if (nFrameIndex < (int32_t)m_impl->m_frames.size()) {
        AnimationFramePtr pFrameData = m_impl->m_frames[nFrameIndex];
        if (pFrameData != nullptr) {
            ASSERT(pFrameData->m_nFrameIndex == nFrameIndex);
            *pAnimationFrame = *pFrameData;
            pAnimationFrame->m_bDataPending = false;
            ASSERT(pAnimationFrame->m_pBitmap != nullptr);
            bRet = true;
        }
        else {
            m_impl->m_bDecodeError = true;
            pAnimationFrame->m_bDataError = true;
        }
    }
    else if (m_impl->m_bAsyncDecode) {
        if ((int32_t)m_impl->m_frames.size() < m_impl->m_nFrameCount) {
            //Multi-frame decoding not yet complete
            pAnimationFrame->m_bDataPending = true;
            pAnimationFrame->m_pBitmap.reset();
            bRet = true;
        }
        else {
            m_impl->m_bDecodeError = true;
            pAnimationFrame->m_bDataError = true;
        }
    }
    else {
        m_impl->m_bDecodeError = true;
        pAnimationFrame->m_bDataError = true;
    }
    return bRet;
}

} //namespace ui
