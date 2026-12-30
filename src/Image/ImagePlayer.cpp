#include "dui/Image/ImagePlayer.h"
#include "dui/Core/Control.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image.h"
#include "dui/Render/AutoClip.h"
#include "dui/Render/IRender.h"

namespace ui 
{
ImagePlayer::ImagePlayer():
    m_pControl(nullptr),
    m_pImage(nullptr),
    m_bAnimationPlaying(false),
    m_bAutoPlay(true),
    m_bWaitingFrameData(false),
    m_nCycledCount(0),
    m_nMaxPlayCount(-1)
{
}

ImagePlayer::~ImagePlayer()
{
}

void ImagePlayer::SetControl(Control* pControl)
{
    m_pControl = pControl;
}

void ImagePlayer::SetImage(Image* pImage)
{
    // When reinitializing the image, reset playback state and cancel the old timer first, avoiding the timer still running with the old image state
    m_animWeakFlag.Cancel();
    m_bAnimationPlaying = false;
    m_bWaitingFrameData = false;
    m_nCycledCount = 0;

    m_pImage = pImage;
    if (m_pImage != nullptr) {
        // Note: the image is not required to be multi-frame here: when switching to a single-frame image, the player object may be reused,
        // and playback-related interfaces return directly for non-multi-frame images without starting animation
        // Initialize the loop count
        m_nMaxPlayCount = m_pImage->GetImageAttribute().m_nPlayCount;
        if (m_nMaxPlayCount == 0) {
            m_nMaxPlayCount = m_pImage->GetLoopCount();
        }
        if (m_nMaxPlayCount <= 0) {
            m_nMaxPlayCount = -1;
        }

        // Initialize whether to auto-play
        m_bAutoPlay = m_pImage->GetImageAttribute().m_bAutoPlay;
    }
}

void ImagePlayer::SetImageAnimationRect(const UiRect& rcImageRect)
{
    m_rcImageAnimationRect = rcImageRect;
}

void ImagePlayer::GetImageAnimationStatus(ImageAnimationStatus& animStatus)
{
    if ((m_pImage != nullptr) && (m_pControl != nullptr) && (m_pImage->GetImageInfo() != nullptr)) {
        animStatus.m_name = m_pImage->GetImageAttribute().m_sImageName.c_str();
        animStatus.m_bBkImage = m_pControl->GetBkImage() == m_pImage->GetImageString();
        animStatus.m_nFrameCount = m_pImage->GetFrameCount();
        animStatus.m_nFrameIndex = m_pImage->GetCurrentFrameIndex();
        animStatus.m_nFrameDelayMs = m_pImage->GetImageInfo()->GetFrameDelayMs(animStatus.m_nFrameIndex);
        animStatus.m_nLoopCount = m_pImage->GetImageInfo()->GetLoopCount();
    }
    else {
        animStatus.m_name.clear();
        animStatus.m_bBkImage = false;
        animStatus.m_nFrameCount = 0;
        animStatus.m_nFrameIndex = 0;
        animStatus.m_nFrameDelayMs = 0;
        animStatus.m_nLoopCount = 0;
    }
}

void ImagePlayer::CheckStartImageAnimation()
{
    if (!m_bAutoPlay) {
        return;
    }
    if (IsMultiFrameImage()) {
        if (IsAnimationPlaying()) {
            return;
        }
        else {
            int32_t nPlayCount = m_pImage->GetImageAttribute().m_nPlayCount;
            bool bRet = StartImageAnimation(AnimationImagePos::kFrameCurrent, nPlayCount);
            ASSERT_UNUSED_VARIABLE(bRet);
        }
    }
    else {
        m_bAnimationPlaying = false;
        m_animWeakFlag.Cancel();
        return;
    }
}

bool ImagePlayer::StartImageAnimation(AnimationImagePos nStartFrame, int32_t nPlayCount)
{
    m_animWeakFlag.Cancel();
    if (!IsMultiFrameImage()) {
        m_bAnimationPlaying = false;
        return false;
    }
    if (nPlayCount != 0) {
        m_nMaxPlayCount = nPlayCount;
    }
    if (m_nMaxPlayCount <= 0) {
        // Loop indefinitely
        m_nMaxPlayCount = -1;
    }
    ASSERT((m_pImage != nullptr) && (m_pControl != nullptr) && (m_pImage->GetImageInfo() != nullptr));
    if ((m_pImage == nullptr) || (m_pControl == nullptr) || (m_pImage->GetImageInfo() == nullptr)) {
        m_bAnimationPlaying = false;
        return false;
    }

    // Determine which frame to start playing from
    uint32_t nFrameIndex = GetImageFrameIndex(nStartFrame);
    m_pImage->SetCurrentFrameIndex(nFrameIndex);
    nFrameIndex = m_pImage->GetCurrentFrameIndex();
    int32_t nTimerInterval = m_pImage->GetImageInfo()->GetFrameDelayMs(nFrameIndex);
    ASSERT(nTimerInterval > 0);
    if (nTimerInterval <= 0) {
        m_bAnimationPlaying = false;
        return false;
    }
    m_nCycledCount = 0;
    m_bAnimationPlaying = true;
    m_bWaitingFrameData = false;
    RedrawImage();
    auto animationPlayCallback = UiBind(&ImagePlayer::PlayingImageAnimation, this);
    bool bRet = GlobalManager::Instance().Timer().AddTimer(m_animWeakFlag.GetWeakFlag(),
                                                           animationPlayCallback,
                                                           nTimerInterval) != 0;
    if (!bRet) {
        // Failed to start the timer; restore the non-playing state to avoid mismatch between state and reality
        m_bAnimationPlaying = false;
    }
    if (bRet && (m_pControl != nullptr) && (m_pImage != nullptr)) {
        if (m_pControl->HasEventCallback(kEventImageAnimationStart)) {
            // Trigger an animation start event once
            ImageAnimationStatus animStatus;
            GetImageAnimationStatus(animStatus);
            m_pControl->SendEvent(kEventImageAnimationStart, (WPARAM)&animStatus);
        }
    }
    return bRet;
}

void ImagePlayer::PlayingImageAnimation()
{
    // Timer fired; play the next frame
    if (!IsAnimationPlaying() || !IsMultiFrameImage()) {
        m_animWeakFlag.Cancel();
        m_bAnimationPlaying = false;
        return;
    }
    if ((m_pImage == nullptr) || (m_pControl == nullptr)) {
        m_animWeakFlag.Cancel();
        m_bAnimationPlaying = false;
        return;
    }
    std::shared_ptr<ImageInfo> pImageInfo = m_pImage->GetImageInfo();
    if (pImageInfo == nullptr) {
        m_animWeakFlag.Cancel();
        m_bAnimationPlaying = false;
        return;
    }
    uint32_t nFrameIndex = m_pImage->GetCurrentFrameIndex();
    if (!pImageInfo->IsFrameDataReady(nFrameIndex)) {
        // Data for the current frame has not finished decoding; if not decoded, it likely has not been drawn yet: skip one frame interval
        // Note: the timer here fires periodically; returning directly will retry at the next timer tick,
        //       so there is no need to re-add the timer
        // Request continued asynchronous decoding: multi-frame images keep only a pre-decode window ahead of the playback position,
        // and when the window closes an explicit request is needed to continue decoding subsequent frames
        m_bWaitingFrameData = true;
        m_pControl->RequestAsyncDecodeImage(m_pImage);
        return;
    }    
    else {
        // Check whether the next frame image has finished decoding: next frame
        uint32_t nNextFrameIndex = nFrameIndex + 1;
        if (nNextFrameIndex >= pImageInfo->GetFrameCount()) {
            nNextFrameIndex = 0;
        }
        if (!pImageInfo->IsFrameDataReady(nNextFrameIndex)) {
            // Next frame image data has not finished decoding: do not switch to the next frame
            // Request continued asynchronous decoding to avoid stopping decoding when the pre-decode window closes
            m_bWaitingFrameData = true;
            m_pControl->RequestAsyncDecodeImage(m_pImage);
            return;
        }
    }
    // Frame data is ready; playback can advance
    m_bWaitingFrameData = false;

    // Play the next frame
    int32_t nPreTimerInterval = pImageInfo->GetFrameDelayMs(nFrameIndex);
    ASSERT(nPreTimerInterval > 0);
    nFrameIndex++;
    if (nFrameIndex >= pImageInfo->GetFrameCount()) {
        // Completed one playback cycle
        nFrameIndex = 0;
        m_nCycledCount += 1;
        if ((m_nMaxPlayCount > 0) && (m_nCycledCount >= m_nMaxPlayCount)) {
            // Reached the maximum play count; stop playback
            StopImageAnimation(AnimationImagePos::kFrameLast, true);
            return;
        }
    }
    int32_t nNowTimerInterval = pImageInfo->GetFrameDelayMs(nFrameIndex);
    ASSERT(nNowTimerInterval > 0);
    bool bRet = true;
    if (nPreTimerInterval != nNowTimerInterval) {
        // Playback time between frames changed; restart the timer with the new frame interval
        m_animWeakFlag.Cancel();
        auto animationPlayCallback = UiBind(&ImagePlayer::PlayingImageAnimation, this);
        bRet = GlobalManager::Instance().Timer().AddTimer(m_animWeakFlag.GetWeakFlag(),
                                                          animationPlayCallback,
                                                          nNowTimerInterval) != 0;
        ASSERT(bRet);
    }
    if (bRet) {
        // Switch to the next frame and repaint the image
        m_pImage->SetCurrentFrameIndex(nFrameIndex);
        RedrawImage();

        // Trigger playback progress
        if (m_pControl->HasEventCallback(kEventImageAnimationPlayFrame)) {
            // Trigger an animation start event once
            ImageAnimationStatus animStatus;
            GetImageAnimationStatus(animStatus);
            m_pControl->SendEvent(kEventImageAnimationPlayFrame, (WPARAM)&animStatus);
        }
    }
    else {
        // Failed to start the timer
        StopImageAnimation(AnimationImagePos::kFrameCurrent, true);
    }
}

void ImagePlayer::StopImageAnimation(AnimationImagePos nStopFrame, bool bTriggerEvent)
{
    m_bAnimationPlaying = false;
    m_bWaitingFrameData = false;
    m_animWeakFlag.Cancel();
    if (IsMultiFrameImage() && (m_pImage != nullptr)) {
        uint32_t index = GetImageFrameIndex(nStopFrame);
        m_pImage->SetCurrentFrameIndex(index);
        RedrawImage();
    }
    // Do not auto-play after stopping: the control calls CheckStartImageAnimation on every paint,
    // so if auto-play is not disabled, stopped animations (including those whose play count is exhausted) would restart on the next repaint
    m_bAutoPlay = false;
    if (bTriggerEvent && (m_pControl != nullptr) && (m_pImage != nullptr)) {
        if (m_pControl->HasEventCallback(kEventImageAnimationStop)) {
            // Trigger an animation stop event once
            ImageAnimationStatus animStatus;
            GetImageAnimationStatus(animStatus);
            m_pControl->SendEvent(kEventImageAnimationStop, (WPARAM)&animStatus);
        }
    }
}

bool ImagePlayer::IsAnimationPlaying() const
{
    return m_bAnimationPlaying;
}

void ImagePlayer::SetAutoPlay(bool bAutoPlay)
{
    m_bAutoPlay = bAutoPlay;
}

bool ImagePlayer::IsAutoPlay() const
{
    return m_bAutoPlay;
}

void ImagePlayer::OnImageFrameDataReady()
{
    if (!m_bWaitingFrameData) {
        // Playback was not paused due to missing frames: keep the existing timer cadence to avoid advancing early
        return;
    }
    if (!IsAnimationPlaying() || !IsMultiFrameImage()) {
        m_bWaitingFrameData = false;
        return;
    }
    // Frame data is ready: immediately advance to the next frame according to playback logic without waiting for the next timer tick
    PlayingImageAnimation();
}

uint32_t ImagePlayer::GetImageFrameIndex(AnimationImagePos frame) const
{
    if (!IsMultiFrameImage()) {
        return 0;
    }
    uint32_t ret = 0;
    switch (frame)
    {
    case AnimationImagePos::kFrameCurrent:
        ret = m_pImage->GetCurrentFrameIndex();
        break;
    case AnimationImagePos::kFrameFirst:
        ret = 0;
        break;
    case AnimationImagePos::kFrameLast:
        if (m_pImage->GetImageInfo() != nullptr) {
            uint32_t nFrameCount = m_pImage->GetImageInfo()->GetFrameCount();
            ret = nFrameCount > 0 ? nFrameCount - 1 : 0;
        }
        break;
    default:
        break;
    }
    return ret;
}

void ImagePlayer::RedrawImage()
{
    if (m_pControl != nullptr) {
        // Repaint the image
        if (m_rcImageAnimationRect.IsEmpty()) {
            // First playback, area is empty, invalidate the whole control
            m_pControl->Invalidate();
        }
        else {
            m_pControl->InvalidateRect(m_rcImageAnimationRect);
        }
    }
}

bool ImagePlayer::IsMultiFrameImage() const
{
    if ((m_pControl != nullptr) && 
        (m_pImage != nullptr) &&
        (m_pImage->IsImagePaintEnabled()) &&
        (m_pImage->GetImageInfo() != nullptr) &&
        (m_pImage->GetImageInfo()->IsMultiFrameImage())) {
        return true;
    }
    return false;
}

}
