#include "dui/Core/StateColorMap.h"
#include "dui/Core/Control.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Animation/AnimationManager.h"

namespace ui 
{
StateColorMap::StateColorMap(Control* pControl):
    m_pControl(pControl)
{
    ASSERT(kControlStateCount > 0);
}

void StateColorMap::SetStateColor(ControlStateType stateType, const std::string& color)
{
    size_t nIndex = (size_t)stateType;
    ASSERT(nIndex < kControlStateCount);
    if (nIndex < kControlStateCount) {
        m_stateColors[nIndex] = color;
    }
}

bool StateColorMap::HasHotColor() const
{
    return HasStateColor(kControlStateHot);
}

bool StateColorMap::HasStateColors() const
{
    for (const UiString& color : m_stateColors) {
        if (!color.empty()) {
            return true;
        }
    }
    return false;
}

bool StateColorMap::HasStateColor(ControlStateType stateType) const
{
    size_t nIndex = (size_t)stateType;
    if (nIndex < kControlStateCount) {
        return !m_stateColors[nIndex].empty();
    }
    return false;
}

bool StateColorMap::EqualsStateColor(ControlStateType stateType, const std::string& color) const
{
    size_t nIndex = (size_t)stateType;
    if (nIndex < kControlStateCount) {
        return StringUtil::StringCompare(m_stateColors[nIndex].c_str(), color.c_str()) == 0;
    }
    return false;
}

std::string StateColorMap::GetStateColor(ControlStateType stateType) const
{
    size_t nIndex = (size_t)stateType;
    if (nIndex < kControlStateCount) {
        return m_stateColors[nIndex].c_str();
    }
    return std::string();
}

void StateColorMap::PaintStateColor(IRender* pRender, const UiRect& rcPaint, ControlStateType stateType) const
{
    if (pRender == nullptr) {
        return;
    }
    if (m_pControl != nullptr) {        
        if (m_pControl->IsAnimationPlayerPlaying(AnimationType::kAnimationHot)) {
            if ((stateType == kControlStateNormal || stateType == kControlStateHot) && HasStateColor(kControlStateHot)) {
                const uint8_t nHotAlpha = m_pControl->GetHotAlpha();
                // Draw the default color first
                std::string strColor = GetStateColor(kControlStateNormal);
                if (!strColor.empty()) {
                    pRender->FillRect(UiRectF::MakeFromRect(rcPaint), m_pControl->GetUiColor(strColor), 255 - nHotAlpha);
                }
                // Draw the color of the Hot state (semi-transparent)
                pRender->FillRect(UiRectF::MakeFromRect(rcPaint), m_pControl->GetUiColor(GetStateColor(kControlStateHot)), nHotAlpha);
                return;
            }
        }
    }

    if (stateType == kControlStatePushed && !HasStateColor(kControlStatePushed)) {
        stateType = kControlStateHot;
    }
    if (stateType == kControlStateHot && !HasStateColor(kControlStateHot)) {
        stateType = kControlStateNormal;
    }
    if (stateType == kControlStateDisabled && !HasStateColor(kControlStateDisabled)) {
        stateType = kControlStateNormal;
    }
    std::string strColor = GetStateColor(stateType);
    if (!strColor.empty()) {
        UiColor color = m_pControl ? m_pControl->GetUiColor(strColor) :
                                     GlobalManager::Instance().Color().GetColor(strColor);
        pRender->FillRect(UiRectF::MakeFromRect(rcPaint), color);
    }
}
} // namespace ui
