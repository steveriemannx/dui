#include "dui/Control/Avatar.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/UiColors.h"
#include "dui/Image/Image.h"
#include "dui/Render/AutoClip.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>

namespace ui
{

namespace
{
/** Default avatar size (raw pixels)
*/
const int32_t kDefaultAvatarSize = 32;

/** Default square corner radius (raw pixels)
*/
const int32_t kDefaultAvatarCorner = 8;

/** Default icon side length as a percentage of the control's shorter side
*/
const int32_t kDefaultIconScale = 50;

/** Default font size as a percentage of the control's shorter side
*/
const int32_t kDefaultTextScale = 50;

/** Lower limit for automatic font-size shrinking (percentage of the initial font size)
*/
const int32_t kMinFontZoomPercent = 30;

/** Number of colors in the automatic palette (bg_avatar_1 ~ bg_avatar_6)
*/
const size_t kPaletteColorCount = 6;

/** Parse avatar shape (case-insensitive; ignores '_' / '-')
*/
AvatarShape ParseAvatarShape(const std::string& strValue)
{
    std::string strShape = StringUtil::MakeLowerString(strValue);
    StringUtil::ReplaceAll("_", "", strShape);
    StringUtil::ReplaceAll("-", "", strShape);
    StringUtil::Trim(strShape);
    if ((strShape == "square") || (strShape == "rect") || (strShape == "rounded")) {
        return AvatarShape::kSquare;
    }
    return AvatarShape::kCircle;
}

/** Parse avatar size: supports small/default/medium/large presets and numeric values
*/
int32_t ParseAvatarSize(const std::string& strValue)
{
    std::string strSize = StringUtil::MakeLowerString(strValue);
    StringUtil::Trim(strSize);
    if (strSize == "small") {
        return 24;
    }
    if ((strSize == "default") || (strSize == "medium")) {
        return kDefaultAvatarSize;
    }
    if (strSize == "large") {
        return 40;
    }
    return StringUtil::StringToInt32(strSize);
}
} // namespace

Avatar::Avatar(Window* pWindow) :
    BaseClass(pWindow),
    m_nSize(kDefaultAvatarSize),
    m_shape(AvatarShape::kCircle),
    m_nCorner(kDefaultAvatarCorner),
    m_strImageString(),
    m_pImage(),
    m_strIconString(),
    m_pIcon(),
    m_nIconScale(kDefaultIconScale),
    m_strText(),
    m_strTextId(),
    m_strFontId("system_regular_14"),
    m_strTextColor("text_avatar"),
    m_nTextScale(kDefaultTextScale),
    m_strColor(),
    m_bAutoPalette(true)
{
    //Use a fixed size by default to avoid the parent container stretching the avatar into a non-square shape
    UpdateFixedSize(false);
    SetBorderRound(UiSize(m_nCorner, m_nCorner));
}

Avatar::~Avatar() = default;

std::string Avatar::GetType() const
{
    return DUI_CTR_AVATAR;
}

void Avatar::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "size") {
        SetSize(ParseAvatarSize(strValue));
    }
    else if (strName == "shape") {
        SetShape(ParseAvatarShape(strValue));
    }
    else if (strName == "corner") {
        SetCorner(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "image") {
        SetImage(strValue);
    }
    else if (strName == "icon") {
        SetIcon(strValue);
    }
    else if ((strName == "icon_scale") || (strName == "iconscale")) {
        SetIconScale(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "text") {
        SetText(strValue);
    }
    else if ((strName == "text_id") || (strName == "textid")) {
        SetTextId(strValue);
    }
    else if ((strName == "font") || (strName == "font_id") || (strName == "fontid")) {
        SetFontId(strValue);
    }
    else if ((strName == "text_color") || (strName == "textcolor")) {
        SetTextColor(strValue);
    }
    else if ((strName == "text_scale") || (strName == "textscale")) {
        SetTextScale(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "color") || (strName == "avatar_color")) {
        SetColor(strValue);
    }
    else if (strName == "palette") {
        SetAutoPalette(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

Image* Avatar::GetEstimateImage()
{
    if ((m_pImage != nullptr) && !m_pImage->GetImagePath().empty()) {
        return m_pImage.get();
    }
    if ((m_pIcon != nullptr) && !m_pIcon->GetImagePath().empty()) {
        return m_pIcon.get();
    }
    return BaseClass::GetEstimateImage();
}

void Avatar::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pImage != nullptr) {
        m_pImage->ClearImageCache();
    }
    if (m_pIcon != nullptr) {
        m_pIcon->ClearImageCache();
    }
}

void Avatar::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    if (!m_strTextId.empty() && bRedraw) {
        //Text content changes with the language, so a redraw is required
        Invalidate();
    }
}

void Avatar::SetSize(int32_t nSize)
{
    if (nSize <= 0) {
        return;
    }
    if (m_nSize == nSize) {
        return;
    }
    m_nSize = nSize;
    UpdateFixedSize(true);
}

void Avatar::SetShape(AvatarShape shape)
{
    if (m_shape == shape) {
        return;
    }
    m_shape = shape;
    Invalidate();
}

void Avatar::SetCorner(int32_t nCorner)
{
    if (nCorner < 0) {
        nCorner = 0;
    }
    if (m_nCorner == nCorner) {
        return;
    }
    m_nCorner = nCorner;
    SetBorderRound(UiSize(m_nCorner, m_nCorner));
    Invalidate();
}

void Avatar::SetImage(const std::string& strImage)
{
    if (m_strImageString == strImage) {
        return;
    }
    m_strImageString = strImage;
    if (m_pImage == nullptr) {
        m_pImage = std::make_unique<Image>();
    }
    m_pImage->ClearImageCache();
    m_pImage->SetImageString(strImage, Dpi());
    Invalidate();
}

void Avatar::SetIcon(const std::string& strIcon)
{
    if (m_strIconString == strIcon) {
        return;
    }
    m_strIconString = strIcon;
    if (m_pIcon == nullptr) {
        m_pIcon = std::make_unique<Image>();
    }
    m_pIcon->ClearImageCache();
    m_pIcon->SetImageString(strIcon, Dpi());
    Invalidate();
}

void Avatar::SetIconScale(int32_t nIconScale)
{
    if (nIconScale < 1) {
        nIconScale = 1;
    }
    if (nIconScale > 100) {
        nIconScale = 100;
    }
    if (m_nIconScale == nIconScale) {
        return;
    }
    m_nIconScale = nIconScale;
    Invalidate();
}

void Avatar::SetText(const std::string& strText)
{
    if (m_strText == strText) {
        return;
    }
    m_strText = strText;
    Invalidate();
}

std::string Avatar::GetText() const
{
    if (!m_strText.empty()) {
        return m_strText;
    }
    if (!m_strTextId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strTextId);
    }
    return std::string();
}

void Avatar::SetTextId(const std::string& strTextId)
{
    if (m_strTextId == strTextId) {
        return;
    }
    m_strTextId = strTextId;
    Invalidate();
}

void Avatar::SetFontId(const std::string& strFontId)
{
    if (m_strFontId == strFontId) {
        return;
    }
    m_strFontId = strFontId;
    Invalidate();
}

void Avatar::SetTextColor(const std::string& strTextColor)
{
    if (m_strTextColor == strTextColor) {
        return;
    }
    m_strTextColor = strTextColor;
    Invalidate();
}

void Avatar::SetTextScale(int32_t nTextScale)
{
    if (nTextScale < 1) {
        nTextScale = 1;
    }
    if (nTextScale > 100) {
        nTextScale = 100;
    }
    if (m_nTextScale == nTextScale) {
        return;
    }
    m_nTextScale = nTextScale;
    Invalidate();
}

void Avatar::SetColor(const std::string& strColor)
{
    if (m_strColor == strColor) {
        return;
    }
    m_strColor = strColor;
    Invalidate();
}

void Avatar::SetAutoPalette(bool bAutoPalette)
{
    if (m_bAutoPalette == bAutoPalette) {
        return;
    }
    m_bAutoPalette = bAutoPalette;
    Invalidate();
}

void Avatar::UpdateFixedSize(bool bArrange)
{
    SetFixedWidth(UiFixedInt(m_nSize), bArrange, true);
    SetFixedHeight(UiFixedInt(m_nSize), bArrange, true);
}

void Avatar::GetShapeRound(const UiRect& rc, float& fRoundWidth, float& fRoundHeight) const
{
    fRoundWidth = 0.0f;
    fRoundHeight = 0.0f;
    if (rc.IsEmpty()) {
        return;
    }
    if (m_shape == AvatarShape::kCircle) {
        //Circle: radius is calculated in real time from the control rectangle (naturally becomes an ellipse for non-square areas) and is unaffected by DPI scaling timing
        fRoundWidth = (float)rc.Width() / 2.0f;
        fRoundHeight = (float)rc.Height() / 2.0f;
    }
    else {
        float fRound = 0.0f;
        float fRoundY = 0.0f;
        GetBorderRound(fRound, fRoundY);
        fRoundWidth = std::min(fRound, (float)rc.Width() / 2.0f);
        fRoundHeight = std::min(fRoundY, (float)rc.Height() / 2.0f);
        if ((fRoundWidth < 0.5f) || (fRoundHeight < 0.5f)) {
            fRoundWidth = 0.0f;
            fRoundHeight = 0.0f;
        }
    }
}

std::string Avatar::GetPaletteColorName() const
{
    if (!m_bAutoPalette) {
        return std::string();
    }
    std::string strText = GetText();
    if (strText.empty()) {
        return std::string();
    }
    size_t nIndex = std::hash<std::string>{}(strText) % kPaletteColorCount;
    return StringUtil::Printf("bg_avatar_%d", (int32_t)(nIndex + 1));
}

UiColor Avatar::GetAvatarBkColor() const
{
    if (!m_strColor.empty()) {
        UiColor color = GetUiColor(m_strColor);
        if (color.GetARGB() != 0) {
            return color;
        }
    }
    std::string strBkColor = GetBkColor();
    if (!strBkColor.empty()) {
        UiColor color = GetUiColor(strBkColor);
        if (color.GetARGB() != 0) {
            return color;
        }
    }
    std::string strPalette = GetPaletteColorName();
    if (!strPalette.empty()) {
        UiColor color = GetUiColor(strPalette);
        if (color.GetARGB() != 0) {
            return color;
        }
    }
    return GetUiColor("bg_avatar");
}

std::string Avatar::GetStateColorName(ControlStateType stateType) const
{
    //Fallback order matches StateColorMap::PaintStateColor
    if ((stateType == kControlStatePressed) && GetStateColor(kControlStatePressed).empty()) {
        stateType = kControlStateHovered;
    }
    if ((stateType == kControlStateHovered) && GetStateColor(kControlStateHovered).empty()) {
        stateType = kControlStateNormal;
    }
    if ((stateType == kControlStateDisabled) && GetStateColor(kControlStateDisabled).empty()) {
        stateType = kControlStateNormal;
    }
    return GetStateColor(stateType);
}

void Avatar::PaintBkColor(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    UiColor bkColor = GetAvatarBkColor();
    if (bkColor.GetARGB() == 0) {
        return;
    }
    float fRoundWidth = 0.0f;
    float fRoundHeight = 0.0f;
    GetShapeRound(rc, fRoundWidth, fRoundHeight);
    //Fill with a gradient when bkcolor2 is set; otherwise fill with a solid color
    UiColor bkColor2;
    std::string strBkColor2 = GetBkColor2();
    if (!strBkColor2.empty()) {
        bkColor2 = GetUiColor(strBkColor2);
    }
    if (!bkColor2.IsEmpty()) {
        int8_t nColor2Direction = (int8_t)StringUtil::StringToInt32(GetBkColor2Direction());
        if ((nColor2Direction < 1) || (nColor2Direction > 4)) {
            nColor2Direction = 1;
        }
        pRender->FillRoundRect(UiRectF::MakeFromRect(rc), fRoundWidth, fRoundHeight,
                               bkColor, bkColor2, nColor2Direction, GetAlpha());
    }
    else {
        pRender->FillRoundRect(UiRectF::MakeFromRect(rc), fRoundWidth, fRoundHeight, bkColor, GetAlpha());
    }
}

void Avatar::PaintStateColors(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    if (GetStateColor(kControlStateNormal).empty() &&
        GetStateColor(kControlStateHovered).empty() &&
        GetStateColor(kControlStatePressed).empty() &&
        GetStateColor(kControlStateDisabled).empty()) {
        return;
    }
    std::string strColor = GetStateColorName(GetState());
    if (strColor.empty()) {
        return;
    }
    UiColor stateColor = GetUiColor(strColor);
    if (stateColor.GetARGB() == 0) {
        return;
    }
    float fRoundWidth = 0.0f;
    float fRoundHeight = 0.0f;
    GetShapeRound(rc, fRoundWidth, fRoundHeight);
    pRender->FillRoundRect(UiRectF::MakeFromRect(rc), fRoundWidth, fRoundHeight, stateColor, GetAlpha());
}

void Avatar::PaintText(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if (rc.IsEmpty()) {
        return;
    }
    //Clip content according to the avatar shape to prevent square image corners from overflowing
    float fRoundWidth = 0.0f;
    float fRoundHeight = 0.0f;
    GetShapeRound(GetRect(), fRoundWidth, fRoundHeight);
    AutoClip shapeClip(pRender, GetRect(), fRoundWidth, fRoundHeight, true);

    if ((m_pImage != nullptr) && !m_pImage->GetImagePath().empty()) {
        PaintCoverImage(pRender, m_pImage.get(), rc);
    }
    else if ((m_pIcon != nullptr) && !m_pIcon->GetImagePath().empty()) {
        PaintContainImage(pRender, m_pIcon.get(), rc);
    }
    else {
        PaintAvatarText(pRender, rc);
    }
}

void Avatar::PaintCoverImage(IRender* pRender, Image* pImage, const UiRect& rcContent)
{
    if ((pRender == nullptr) || (pImage == nullptr) || rcContent.IsEmpty()) {
        return;
    }
    LoadImageInfo(*pImage);
    const std::shared_ptr<ImageInfo>& imageInfo = pImage->GetImageInfo();
    if ((imageInfo == nullptr) || (imageInfo->GetWidth() <= 0) || (imageInfo->GetHeight() <= 0)) {
        //Image not loaded successfully (asynchronous loading/decoding failed): let PaintImage handle the error marker and deferred painting
        PaintImage(pRender, pImage, "", DUI_NOSET_VALUE, nullptr, &rcContent, nullptr);
        return;
    }
    const float fImageWidth = (float)imageInfo->GetWidth();
    const float fImageHeight = (float)imageInfo->GetHeight();
    //cover: scale proportionally up to cover the entire content rectangle and center-crop the overflow
    const float fScale = std::max((float)rcContent.Width() / fImageWidth,
                                  (float)rcContent.Height() / fImageHeight);
    const int32_t nDestWidth = std::max<int32_t>(1, static_cast<int32_t>(fImageWidth * fScale + 0.5f));
    const int32_t nDestHeight = std::max<int32_t>(1, static_cast<int32_t>(fImageHeight * fScale + 0.5f));
    UiRect rcDest(0, 0, nDestWidth, nDestHeight);
    rcDest.Offset(rcContent.left + (rcContent.Width() - nDestWidth) / 2,
                  rcContent.top + (rcContent.Height() - nDestHeight) / 2);
    PaintImage(pRender, pImage, "", DUI_NOSET_VALUE, nullptr, &rcDest, nullptr);
}

void Avatar::PaintContainImage(IRender* pRender, Image* pImage, const UiRect& rcContent)
{
    if ((pRender == nullptr) || (pImage == nullptr) || rcContent.IsEmpty()) {
        return;
    }
    LoadImageInfo(*pImage);
    const std::shared_ptr<ImageInfo>& imageInfo = pImage->GetImageInfo();
    if ((imageInfo == nullptr) || (imageInfo->GetWidth() <= 0) || (imageInfo->GetHeight() <= 0)) {
        PaintImage(pRender, pImage, "", DUI_NOSET_VALUE, nullptr, &rcContent, nullptr);
        return;
    }
    const float fImageWidth = (float)imageInfo->GetWidth();
    const float fImageHeight = (float)imageInfo->GetHeight();
    const int32_t nMaxSide = std::max<int32_t>(1, std::min(rcContent.Width(), rcContent.Height()) * m_nIconScale / 100);
    //contain: scale proportionally down to fit completely inside the icon box
    const float fScale = std::min((float)nMaxSide / fImageWidth, (float)nMaxSide / fImageHeight);
    const int32_t nDestWidth = std::max<int32_t>(1, static_cast<int32_t>(fImageWidth * fScale + 0.5f));
    const int32_t nDestHeight = std::max<int32_t>(1, static_cast<int32_t>(fImageHeight * fScale + 0.5f));
    UiRect rcDest(0, 0, nDestWidth, nDestHeight);
    rcDest.Offset(rcContent.left + (rcContent.Width() - nDestWidth) / 2,
                  rcContent.top + (rcContent.Height() - nDestHeight) / 2);
    PaintImage(pRender, pImage, "", DUI_NOSET_VALUE, nullptr, &rcDest, nullptr);
}

void Avatar::PaintAvatarText(IRender* pRender, const UiRect& rcContent)
{
    if ((pRender == nullptr) || rcContent.IsEmpty()) {
        return;
    }
    std::string strText = GetText();
    if (strText.empty()) {
        return;
    }
    const int32_t nShortSide = std::min(rcContent.Width(), rcContent.Height());
    const int32_t nTargetFontSize = std::max<int32_t>(1, nShortSide * m_nTextScale / 100);

    FontManager& fontManager = GlobalManager::Instance().Font();
    IFont* pBaseFont = fontManager.GetIFont(m_strFontId, 100);
    if (pBaseFont == nullptr) {
        return;
    }
    const int32_t nBaseFontSize = std::max<int32_t>(1, pBaseFont->FontSize());
    //Convert the target font size into a font zoom percentage, reusing the same fontId (no new global font ID is added, and it is not limited by the theme font-size cap)
    uint32_t nZoom = static_cast<uint32_t>(std::max<int32_t>(1, static_cast<int32_t>(
        static_cast<int64_t>(nTargetFontSize) * 100 / nBaseFontSize)));
    const uint32_t nInitialZoom = nZoom;
    IFont* pFont = fontManager.GetIFont(m_strFontId, nZoom);
    if (pFont == nullptr) {
        return;
    }

    //After measuring, scale the font size down proportionally to fit the available area (lower limit is 30% of the initial font size); if it still overflows, truncate with an ellipsis
    MeasureStringParam measureParam;
    measureParam.pFont = pFont;
    measureParam.uFormat = TEXT_SINGLELINE | TEXT_HCENTER | TEXT_VCENTER;
    UiRect rcMeasure = pRender->MeasureString(strText, measureParam);
    if ((rcMeasure.Width() > rcContent.Width()) || (rcMeasure.Height() > rcContent.Height())) {
        double fScale = 1.0;
        if ((rcMeasure.Width() > rcContent.Width()) && (rcMeasure.Width() > 0)) {
            fScale = (double)rcContent.Width() / (double)rcMeasure.Width();
        }
        if ((rcMeasure.Height() > rcContent.Height()) && (rcMeasure.Height() > 0)) {
            fScale = std::min(fScale, (double)rcContent.Height() / (double)rcMeasure.Height());
        }
        uint32_t nNewZoom = static_cast<uint32_t>(std::max<int32_t>(1, static_cast<int32_t>(nZoom * fScale)));
        const uint32_t nMinZoom = std::max<uint32_t>(1, static_cast<uint32_t>(
            static_cast<uint64_t>(nInitialZoom) * kMinFontZoomPercent / 100));
        if (nNewZoom < nMinZoom) {
            nNewZoom = nMinZoom;
        }
        if (nNewZoom < nZoom) {
            nZoom = nNewZoom;
            pFont = fontManager.GetIFont(m_strFontId, nZoom);
            if (pFont == nullptr) {
                return;
            }
        }
    }

    UiColor textColor = GetUiColor(m_strTextColor);
    if (textColor.GetARGB() == 0) {
        //Fallback color when the semantic color is missing, to avoid text being completely invisible
        textColor = UiColor(UiColors::Black);
    }
    DrawStringParam drawParam;
    drawParam.textRect = rcContent;
    drawParam.dwTextColor = textColor;
    drawParam.pFont = pFont;
    drawParam.uFormat = TEXT_SINGLELINE | TEXT_HCENTER | TEXT_VCENTER | TEXT_END_ELLIPSIS;
    pRender->DrawString(strText, drawParam);
}

void Avatar::PaintBorder(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    if (m_shape != AvatarShape::kCircle) {
        //Square: let the base class handle border_round corner strokes and border_dash_style
        BaseClass::PaintBorder(pRender);
        return;
    }

    UiColor borderColor;
    if (IsFocused()) {
        std::string strFocusedColor = GetFocusedBorderColor();
        if (!strFocusedColor.empty()) {
            borderColor = GetUiColor(strFocusedColor);
        }
    }
    if (borderColor.GetARGB() == 0) {
        std::string strBorderColor = GetBorderColor(GetState());
        if (!strBorderColor.empty()) {
            borderColor = GetUiColor(strBorderColor);
        }
    }
    if (borderColor.GetARGB() == 0) {
        return;
    }

    UiRectF borderSize = GetBorderSize();
    const float fWidth = borderSize.left;
    if ((fWidth < 0.1f) ||
        !IsFloatEqual(borderSize.left, borderSize.right) ||
        !IsFloatEqual(borderSize.left, borderSize.top) ||
        !IsFloatEqual(borderSize.left, borderSize.bottom)) {
        //Circular avatars only support borders with equal width on all four sides; do not draw otherwise to avoid square edges
        return;
    }

    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    const float fHalf = fWidth / 2.0f;
    UiRectF rcDraw((float)rc.left + fHalf, (float)rc.top + fHalf,
                   (float)rc.right - fHalf, (float)rc.bottom - fHalf);
    if (rcDraw.IsEmpty()) {
        return;
    }
    const float fRoundWidth = rcDraw.Width() / 2.0f;
    const float fRoundHeight = rcDraw.Height() / 2.0f;
    const int8_t nDashStyle = GetBorderDashStyle();
    if (nDashStyle == IPen::DashStyle::kDashStyleSolid) {
        pRender->DrawRoundRect(rcDraw, fRoundWidth, fRoundHeight, borderColor, fWidth);
    }
    else {
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        if (pRenderFactory != nullptr) {
            std::unique_ptr<IPen> pPen(pRenderFactory->CreatePen(borderColor, fWidth));
            pPen->SetDashStyle((IPen::DashStyle)nDashStyle);
            pRender->DrawRoundRect(rcDraw, fRoundWidth, fRoundHeight, pPen.get());
        }
        else {
            pRender->DrawRoundRect(rcDraw, fRoundWidth, fRoundHeight, borderColor, fWidth);
        }
    }
}

} // namespace ui
