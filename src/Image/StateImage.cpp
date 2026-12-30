#include "dui/Image/StateImage.h"
#include "dui/Image/Image.h"
#include "dui/Core/Control.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Render/IRender.h"
#include "dui/Animation/AnimationManager.h"

namespace ui 
{
StateImage::StateImage() :
    m_pControl(nullptr),
    m_stateImageMap()
{
}

StateImage::~StateImage()
{
    for (auto iter : m_stateImageMap) {
        Image* pImage = iter.second;
        if (pImage != nullptr) {
            delete pImage;
        }
    }
    m_stateImageMap.clear();
}

void StateImage::SetControl(Control* pControl)
{ 
    m_pControl = pControl;
    for (auto iter : m_stateImageMap) {
        Image* pImage = iter.second;
        if (pImage != nullptr) {
            pImage->SetControl(pControl);
        }
    }
}

void StateImage::SetImageString(ControlStateType stateType, 
                                const std::string& strImageString,
                                const DpiManager& dpi)
{
    Image* pImage = nullptr;
    auto iter = m_stateImageMap.find(stateType);
    if (iter != m_stateImageMap.end()) {
        pImage = iter->second;
        if (strImageString.empty()) {
            //If set to empty, release the resource
            delete pImage;
            m_stateImageMap.erase(iter);
            return;
        }
    }
    if (pImage == nullptr) {
        pImage = new Image;
        pImage->SetControl(m_pControl);
        m_stateImageMap[stateType] = pImage;
    }
    pImage->SetImageString(strImageString, dpi);
}

std::string StateImage::GetImageString(ControlStateType stateType) const
{
    std::string imageString;
    auto iter = m_stateImageMap.find(stateType);
    if (iter != m_stateImageMap.end()) {
        imageString = iter->second->GetImageString();
    }
    return imageString;
}

std::string StateImage::GetImagePath(ControlStateType stateType) const
{
    std::string imageFilePath;
    auto iter = m_stateImageMap.find(stateType);
    if (iter != m_stateImageMap.end()) {
        imageFilePath = iter->second->GetImagePath();
    }
    return imageFilePath;
}

bool StateImage::AreImageSourceRectsEqual(ControlStateType stateType1, ControlStateType stateType2) const
{
    auto iter1 = m_stateImageMap.find(stateType1);
    auto iter2 = m_stateImageMap.find(stateType2);
    if ((iter1 != m_stateImageMap.end()) && (iter2 != m_stateImageMap.end())) {
        UiRect rcSource1 = iter1->second->GetImageAttribute().GetImageSourceRect();
        UiRect rcSource2 = iter2->second->GetImageAttribute().GetImageSourceRect();
        return rcSource1.Equals(rcSource2);
    }
    return false;
}

int32_t StateImage::GetImageFade(ControlStateType stateType) const
{
    int32_t nFade = 0xFF;
    auto iter = m_stateImageMap.find(stateType);
    if (iter != m_stateImageMap.end()) {
        nFade = iter->second->GetImageAttribute().m_nAlpha;
    }
    return nFade;
}

Image* StateImage::GetStateImage(ControlStateType stateType) const
{
    Image* pImage = nullptr;
    auto iter = m_stateImageMap.find(stateType);
    if (iter != m_stateImageMap.end()) {
        pImage = iter->second;
    }
    return pImage;
}

bool StateImage::HasHotImage() const
{
    return !GetImageString(kControlStateHot).empty();
}

bool StateImage::HasImage() const
{
    return !GetImageString(kControlStateNormal).empty() ||
           !GetImageString(kControlStateHot).empty()    ||
           !GetImageString(kControlStatePushed).empty() ||
           !GetImageString(kControlStateDisabled).empty();
}

bool StateImage::PaintStateImage(IRender* pRender, ControlStateType stateType, 
                                 const std::string& sImageModify, UiRect* pDestRect)
{
    if (m_pControl != nullptr) {        
        if (((stateType == kControlStateNormal) || (stateType == kControlStateHot)) &&
            m_pControl->IsAnimationPlayerPlaying(AnimationType::kAnimationHot)) {
            //Playing the Hovered state animation
            uint8_t nHoveredAlpha = m_pControl->GetHotAlpha();
            Image* pNormalImage = GetStateImage(kControlStateNormal);
            Image* pHoveredImage = GetStateImage(kControlStateHot);
            for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
                ASSERT(iter->second != nullptr);
                bool bNeedPause = true;
                if ((pNormalImage != nullptr) && (iter->second == pNormalImage)) {
                    bNeedPause = false;
                }
                if ((pHoveredImage != nullptr) && (iter->second == pHoveredImage)) {
                    bNeedPause = false;
                }
                if (bNeedPause) {
                    //Pause animations of images in other states
                    iter->second->PauseImageAnimation();
                }
            }
            bool bNormalPaintd = false;
            bool bHoveredPaintd = false;

            //Draw the Normal image first
            if (pNormalImage != nullptr) {
                int32_t nNormalFade = GetImageFade(kControlStateNormal);
                nNormalFade = int32_t(nNormalFade * (double)(255 - nHoveredAlpha) / 255);
                if (pHoveredImage == nullptr) {
                    nNormalFade = -1;
                }
                bNormalPaintd = m_pControl->PaintImage(pRender, pNormalImage, sImageModify, nNormalFade, nullptr, nullptr, pDestRect);
            }

            //Draw the Hovered image
            if (pHoveredImage != nullptr) {
                int32_t nHoveredFade = GetImageFade(kControlStateHot);
                nHoveredFade = int32_t(nHoveredFade * (double)nHoveredAlpha / 255);
                bHoveredPaintd = m_pControl->PaintImage(pRender, pHoveredImage, sImageModify, nHoveredFade);                
            }

            if (bNormalPaintd || bHoveredPaintd) {
                return true;
            }
        }
    }

    if (stateType == kControlStatePushed && GetImageString(kControlStatePushed).empty()) {
        stateType = kControlStateHot;
        auto iter = m_stateImageMap.find(kControlStateHot);
        if (iter != m_stateImageMap.end()) {
            iter->second->SetImageFade(255);
        }
    }
    if (stateType == kControlStateHot && GetImageString(kControlStateHot).empty()) {
        stateType = kControlStateNormal;
    }
    if (stateType == kControlStateDisabled && GetImageString(kControlStateDisabled).empty()) {
        stateType = kControlStateNormal;
    }
    Image* pImage = GetStateImage(stateType);
    if ((pImage == nullptr) && (stateType != kControlStateNormal)) {
        //Normal-state image, used as the fallback image
        stateType = kControlStateNormal;
        pImage = GetStateImage(stateType);
    }
    if (pImage == nullptr) {
        return false;
    }
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        ASSERT(iter->second != nullptr);
        if (iter->second != pImage) {
            //Pause animations of images in other states
            iter->second->PauseImageAnimation();
        }
    }
    if (m_pControl != nullptr) {
        return m_pControl->PaintImage(pRender, pImage, sImageModify, -1, nullptr, nullptr, pDestRect);
    }
    return false;
}

Image* StateImage::GetEstimateImage() const
{
    Image* pEstimateImage = nullptr;
    auto iter = m_stateImageMap.find(kControlStateNormal);
    if (iter != m_stateImageMap.end()) {
        if (!iter->second->GetImagePath().empty()) {
            pEstimateImage = iter->second;
        }        
    }
    if(pEstimateImage == nullptr) {
        iter = m_stateImageMap.find(kControlStateHot);
        if (iter != m_stateImageMap.end()) {
            if (!iter->second->GetImagePath().empty()) {
                pEstimateImage = iter->second;
            }
        }
    }
    if (pEstimateImage == nullptr) {
        iter = m_stateImageMap.find(kControlStatePushed);
        if (iter != m_stateImageMap.end()) {
            if (!iter->second->GetImagePath().empty()) {
                pEstimateImage = iter->second;
            }
        }
    }
    if (pEstimateImage == nullptr) {
        iter = m_stateImageMap.find(kControlStateDisabled);
        if (iter != m_stateImageMap.end()) {
            if (!iter->second->GetImagePath().empty()) {
                pEstimateImage = iter->second;
            }
        }
    }
    return pEstimateImage;
}

void StateImage::GetAllImages(std::vector<Image*>& allImages) const
{
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        ASSERT(iter->second != nullptr);
        allImages.push_back(iter->second);
    }
}

void StateImage::ClearImageCache()
{    
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        ASSERT(iter->second != nullptr);
        iter->second->ClearImageCache();
    }
}

void StateImage::StopImageAnimation()
{
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        ASSERT(iter->second != nullptr);
        iter->second->StopImageAnimation();
    }
}

void StateImage::PauseImageAnimation()
{
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        ASSERT(iter->second != nullptr);
        iter->second->PauseImageAnimation();
    }
}

Image* StateImage::FindImageByName(const std::string& imageName) const
{
    if (imageName.empty()) {
        return nullptr;
    }
    for (auto iter = m_stateImageMap.begin(); iter != m_stateImageMap.end(); ++iter) {
        Image* pImage = iter->second;
        ASSERT(pImage != nullptr);
        if (pImage != nullptr) {
            if (pImage->GetImageAttribute().m_sImageName == imageName) {
                return pImage;
            }
        }
    }
    return nullptr;
}

}
