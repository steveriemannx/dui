/*
 * Copyright (C) 2013 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef UI_IMAGE_FRAMESQUENCE_GIF_H
#define UI_IMAGE_FRAMESQUENCE_GIF_H

#include "third_party/giflib/gif_lib.h"
#include <cstdint>
#include <memory>

namespace ui
{

/** 32-bit color value in 0xAARRGGBB format (A is Alpha, R/G/B are color components)
 */
typedef uint32_t Color8888;

/** Helper class for decoding and drawing GIF animation frame sequences. Key features:
 *  1. Parses GIF data during initialization and caches each frame's disposal method and loop count
 *  2. Supports drawing a specified frame into an externally provided pixel buffer, including transparency handling and inter-frame content restoration
 *  3. Provides basic information such as image width, height, total frame count, and loop count
 *  Note: This class is not responsible for freeing the externally passed GifFileType object
 */
class FrameSequence_gif{
public:
    FrameSequence_gif();
    ~FrameSequence_gif();

    /** Initialize: parse the given GIF data and cache per-frame information
    * @param [in] gif Already opened GIF file object; this class is not responsible for freeing it
    * @return Returns true if parsing succeeds, otherwise false
    */
    bool Init(GifFileType* gif);

    /** Clear the parsed frame cache and internal state (does not free the passed GifFileType object)
    */
    void Clear();

    /** Get GIF image width (pixels)
    * @return Returns image width, or 0 if not initialized
    */
    int GetWidth() const {
        return mGif ? mGif->SWidth : 0;
    }

    /** Get GIF image height (pixels)
    * @return Returns image height, or 0 if not initialized
    */
    int GetHeight() const {
        return mGif ? mGif->SHeight : 0;
    }

    /** Check whether the GIF background color is fully opaque
    * @return Returns true if the background is fully opaque, otherwise false
    */
    bool IsOpaque() const;

    /** Get the total number of frames in the GIF
    * @return Returns total frame count, or 0 if not initialized
    */
    int GetFrameCount() const {
        return mGif ? mGif->ImageCount : 0;
    }

    /** Get the loop count configured in the GIF
    * @return Returns loop count; -1 means no loop count is specified in the GIF
    */
    int GetDefaultLoopCount() const {
        return mLoopCount;
    }

    /** Draw the specified frame into the pixel buffer
    * @param [in] frameNr Frame index to draw, range: [0, GetFrameCount())
    * @param [out] outputPtr Output pixel buffer; size must be able to hold width * height pixels
    * @param [in] outputPixelStride Pixel stride per row in the output buffer (pixel distance between the starts of adjacent rows)
    * @param [in] previousFrameNr Index of the previously drawn frame, -1 means first draw (used for incremental drawing and frame restoration)
    * @return Returns true if drawing succeeds, otherwise false
    */
    bool DrawFrame(int frameNr, Color8888* outputPtr, int outputPixelStride, int previousFrameNr);

private:
    /** Get the associated GIF file object
    */
    GifFileType* getGif() const { return mGif; }

    /** Get the GIF background color
    */
    Color8888 getBackgroundColor() const { return mBgColor; }

    /** Check whether the specified frame's data needs to be retained (for restoration by later frames)
    */
    bool getPreservedFrame(int frameIndex) const { return mPreservedFrames[frameIndex]; }

    /** Get the retained frame index that the specified frame needs to restore; -1 means no restoration is needed
    */
    int getRestoringFrame(int frameIndex) const { return mRestoringFrames[frameIndex]; }

private:
    /** Save the current output buffer contents to the internal retained buffer
    * @param [in] outputPtr Output pixel buffer
    * @param [in] outputPixelStride Pixel stride per row in the output buffer
    * @param [in] frameNr Current frame index
    */
    void savePreserveBuffer(Color8888* outputPtr, int outputPixelStride, int frameNr);

    /** Restore the internal retained buffer contents to the output buffer
    * @param [out] outputPtr Output pixel buffer
    * @param [in] outputPixelStride Pixel stride per row in the output buffer
    */
    void restorePreserveBuffer(Color8888* outputPtr, int outputPixelStride);

private:
    GifFileType* mGif;
    int mLoopCount;
    Color8888 mBgColor;

    // One bool per frame: true means the frame data will be used by a later DISPOSE_PREVIOUS frame (must be retained)
    std::unique_ptr<bool[]> mPreservedFrames;

    // One int per frame: a value >= 0 is the retained frame index that the frame needs to restore
    std::unique_ptr<int[]> mRestoringFrames;

private:
    std::unique_ptr<Color8888[]> mPreserveBuffer;
    int mPreserveBufferFrame;
};

} //namespace ui

#endif //UI_IMAGE_FRAMESQUENCE_GIF_H
