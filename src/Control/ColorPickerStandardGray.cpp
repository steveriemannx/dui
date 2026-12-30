#include "dui/Control/ColorPickerStandardGray.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{

ColorPickerStandardGray::ColorPickerStandardGray(Window* pWindow):
    Control(pWindow)
{
    InitColorMap();
}

std::string ColorPickerStandardGray::GetType() const { return DUI_CTR_COLOR_PICKER_STANDARD_GRAY; }

void ColorPickerStandardGray::SelectColor(const UiColor& color)
{
    m_selectedColor = color;
    Invalidate();
}

void ColorPickerStandardGray::Paint(IRender* pRender, const UiRect& rcPaint)
{
    BaseClass::Paint(pRender, rcPaint);
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return;
    }
        
    UiRect rect = GetRect();
    UiPadding rcPadding = this->GetControlPadding(); //Padding
    rect.Deflate(rcPadding);
    DrawColorMap(pRender, rect);
}

UiEstSize ColorPickerStandardGray::EstimateSize(UiSize szAvailable)
{
    UiFixedSize fixedSize;
    UiEstSize returnEstSize;
    if (!PreEstimateSize(szAvailable, fixedSize, returnEstSize)) {
        return returnEstSize;
    }

    const UiPadding rcPadding = this->GetControlPadding(); //Padding
    szAvailable.cx -= (rcPadding.left + rcPadding.right);
        
    const float cosRadius = std::cos(30 / 57.2957795f);//Cosine length of the side at 30 degrees
    int32_t bigRadius = static_cast<int32_t>(szAvailable.cy / 2);
    int32_t smallRadius = bigRadius / 2;
    const int32_t marginX = Dpi().GetScaleInt(10);
    int32_t totalWidth = static_cast<int32_t>(smallRadius * 23 * cosRadius + marginX * 2);
    if (totalWidth > szAvailable.cx) {
        smallRadius = static_cast<int32_t>((szAvailable.cx - marginX * 2) / 23 / cosRadius);
        bigRadius = smallRadius * 2;
    }
    totalWidth = static_cast<int32_t>(smallRadius * 23 * cosRadius + marginX * 2);

    UiSize colorSize;
    colorSize.cx = totalWidth;
    colorSize.cy = bigRadius * 2;

    if (colorSize.cx > 0) {
        colorSize.cx += (rcPadding.left + rcPadding.right);
    }
    if (colorSize.cy > 0) {
        colorSize.cy += (rcPadding.top + rcPadding.bottom);
    }

    //Take the maximum of the image and text area height and width
    if (fixedSize.cx.IsAuto()) {
        fixedSize.cx.SetInt32(colorSize.cx);
    }
    if (fixedSize.cy.IsAuto()) {
        fixedSize.cy.SetInt32(colorSize.cy);
    }
    //Cache the result to avoid re-estimating each time
    UiEstSize estSize = MakeEstSize(fixedSize);
    SetEstimateSize(estSize, szAvailable);
    SetReEstimateSize(false);
    return estSize;
}

void ColorPickerStandardGray::DrawColorMap(IRender* pRender, const UiRect& rect)
{
    if (m_colorMap.size() != 16) {
        return;
    }
    const float cosRadius = std::cos(30 / 57.2957795f);//Cosine length of the side at 30 degrees
    int32_t bigRadius = static_cast<int32_t>(rect.Height() / 2);
    int32_t smallRadius = bigRadius / 2;
    const int32_t marginX = Dpi().GetScaleInt(10);
    int32_t totalWidth = static_cast<int32_t>(smallRadius * 23 * cosRadius + marginX * 2);
    if (totalWidth > rect.Width()) {
        smallRadius = static_cast<int32_t>((rect.Width() - marginX * 2) / 23 / cosRadius);
        bigRadius = smallRadius * 2;
    }
    totalWidth = static_cast<int32_t>(smallRadius * 23 * cosRadius + marginX * 2);

    UiPointF firstCenterPt((float)rect.left + bigRadius * cosRadius, (float)rect.top + bigRadius);
    if (rect.Width() > totalWidth) {
        firstCenterPt.x += ((rect.Width() - totalWidth) / 2);
    }
    if (rect.Height() > (bigRadius * 2)) {
        firstCenterPt.y += ((rect.Height() - bigRadius * 2) / 2);
    }

    //Drawing parameters for the currently selected image
    const UiColor penColor = UiColor(UiColors::Orange);
    const float penWidth = Dpi().GetScaleFloat(2);
    UiPointF selectCenterPt;
    UiColor selectBrushColor;
    int32_t selectedRadius = 0;
        
    //Draw the first large hexagon
    if (!m_colorMap.empty()) {
        UiPointF centerPt = firstCenterPt;
        ColorInfo& colorInfo = m_colorMap[0];
        UiColor brushColor = colorInfo.color;
        colorInfo.m_radius = bigRadius;
        colorInfo.centerPt = centerPt;
        if (m_selectedColor == brushColor) {
            //Currently selected color; draw with a thicker border
            selectCenterPt = centerPt;
            selectBrushColor = brushColor;
            selectedRadius = bigRadius;
        }
        else {
            DrawRegularHexagon(pRender, centerPt, bigRadius, UiColor(), 0, brushColor);
        }        
    }

    //Draw the small middle ones: first row
    UiPointF centerPt = firstCenterPt;
    centerPt.y -= smallRadius;
    centerPt.x += (bigRadius * cosRadius + marginX + smallRadius * 2 * cosRadius);
    size_t startIndex = 1;
    for (size_t index = startIndex; index < (startIndex + 7); ++index) {
        ColorInfo& colorInfo = m_colorMap[index];
        UiColor brushColor = colorInfo.color;
        colorInfo.m_radius = smallRadius;
        colorInfo.centerPt = centerPt;
        if (m_selectedColor == brushColor) {
            //Currently selected color; draw with a thicker border
            selectCenterPt = centerPt;
            selectBrushColor = brushColor;
            selectedRadius = smallRadius;
        }
        else {
            DrawRegularHexagon(pRender, centerPt, smallRadius, UiColor(), 0, brushColor);
        }
        //Center coordinates of the next regular hexagon
        centerPt.x += smallRadius * 2 * cosRadius;
    }

    //Second row
    centerPt = firstCenterPt;
    centerPt.y += (smallRadius * 0.5f);
    centerPt.x += (bigRadius * cosRadius + marginX + smallRadius * 1 * cosRadius);
    startIndex = 8;
    for (size_t index = startIndex; index < (startIndex + 7); ++index) {
        ColorInfo& colorInfo = m_colorMap[index];

        UiColor brushColor = colorInfo.color;
        colorInfo.m_radius = smallRadius;
        colorInfo.centerPt = centerPt;
        if (m_selectedColor == brushColor) {
            //Currently selected color; draw with a thicker border
            selectCenterPt = centerPt;
            selectBrushColor = brushColor;
            selectedRadius = smallRadius;
        }
        else {
            DrawRegularHexagon(pRender, centerPt, smallRadius, UiColor(), 0, brushColor);
        }
        //Center coordinates of the next regular hexagon
        centerPt.x += smallRadius * 2 * cosRadius;
    }

    //Draw the last large hexagon
    if (!m_colorMap.empty()) {
        centerPt = firstCenterPt;
        centerPt.x += (bigRadius * 2 * cosRadius + marginX * 2 + smallRadius * 15 * cosRadius);
        ColorInfo& colorInfo = m_colorMap[m_colorMap.size() - 1];
        UiColor brushColor = colorInfo.color;
        colorInfo.m_radius = bigRadius;
        colorInfo.centerPt = centerPt;
        if (m_selectedColor == brushColor) {
            //Currently selected color; draw with a thicker border
            selectCenterPt = centerPt;
            selectBrushColor = brushColor;
            selectedRadius = bigRadius;
        }
        else {
            DrawRegularHexagon(pRender, centerPt, bigRadius, UiColor(), 0, brushColor);
        }        
    }

    //Draw the selected hexagon (to prevent the selection border from being covered by subsequently drawn content and affecting appearance)
    if (!selectBrushColor.IsEmpty()) {
        DrawRegularHexagon(pRender, selectCenterPt, selectedRadius, penColor, penWidth, selectBrushColor);
    }
}

bool ColorPickerStandardGray::DrawRegularHexagon(IRender* pRender, const UiPointF& centerPt, int32_t radius,
                                                const UiColor& penColor, float penWidth, const UiColor& brushColor)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return false;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return false;
    }
    ASSERT(radius > 0); //Radius of the polygon
    if (radius <= 0) {
        return false;
    }

    constexpr const int32_t count = 6; //Number of polygon sides
    //The coordinates of any vertex on a regular polygon are: x = r * cos(θ) y = r * sin(θ)
    std::vector<UiPointF> polygonPoints;
    for (int32_t i = 0; i < count; ++i) {
        int32_t degree = i * 60 + 30;// +30 places a vertex directly above the center
        float radian = degree / 57.2957795f;
        float x = radius * std::cos(radian) + 0.5f;
        float y = radius * std::sin(radian) + 0.5f;
        polygonPoints.push_back(UiPointF(centerPt.x + x, centerPt.y + y));
    }

    std::unique_ptr<IPath> path(pRenderFactory->CreatePath());
    path->AddPolygon(polygonPoints.data(), (int32_t)polygonPoints.size());
    path->Close();

    bool bRet = false;
    if (!brushColor.IsEmpty()) {
        std::unique_ptr<IBrush> brush(pRenderFactory->CreateBrush(brushColor));
        pRender->FillPath(path.get(), brush.get());
        bRet = true;
    }
    if (!penColor.IsEmpty() && (penWidth > 0.1f)) {
        std::unique_ptr<IPen> pen(pRenderFactory->CreatePen(penColor, penWidth));
        pRender->DrawPath(path.get(), pen.get());
        bRet = true;
    }
    return bRet;
}

bool ColorPickerStandardGray::MouseMove(const EventArgs& msg)
{
    //Update ToolTip information
    if (GetRect().ContainsPt(msg.ptMouse)) {
        UiColor color;
        std::string colorNameId;
        if (GetColorInfo(msg.ptMouse, color, colorNameId)) {
            std::string colorStringTip = GlobalManager::GetTextById(colorNameId);
            colorStringTip += "(";
            colorStringTip += StringUtil::Printf("#%02X%02X%02X%02X", color.GetA(), color.GetR(), color.GetG(), color.GetB());
            colorStringTip += ")";
            SetToolTipText(colorStringTip);
        }
        else {
            SetToolTipText("");
        }
    }
    return BaseClass::MouseMove(msg);
}

bool ColorPickerStandardGray::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    if (GetRect().ContainsPt(msg.ptMouse)) {
        UiColor color;
        std::string colorNameId;
        if (GetColorInfo(msg.ptMouse, color, colorNameId)) {
            //The current color was selected
            m_selectedColor = color;
            Invalidate();
            SendEvent(kEventSelectColor, color.GetARGB());
        }
        else {
            Invalidate();
        }
    }
    return bRet;
}

bool ColorPickerStandardGray::GetColorInfo(const UiPoint& ptMouse, UiColor& ptColor, std::string& colorNameId) const
{
    struct ColorPt
    {
        //Color value
        UiColor color;
        //Color name resource ID
        std::string m_colorNameId;
        //Distance between ptMouse and the center of the hexagon for this color
        float distance;
        //Comparison function: nearest comes first
        bool operator < (const ColorPt& r) const
        {
            return distance < r.distance;
        }
    };

    std::vector<ColorPt> maybeColors;
    for (const ColorInfo& colorInfo : m_colorMap) {
        float distance = GetPointsDistance(colorInfo.centerPt,
                                            UiPointF((float)ptMouse.x, (float)ptMouse.y));
        if (distance <= colorInfo.m_radius) {
            maybeColors.push_back({ colorInfo.color, colorInfo.m_colorNameId.c_str(), distance});
        }
    }

    if (maybeColors.empty()) {
        return false;
    }
    else {
        std::sort(maybeColors.begin(), maybeColors.end()); //Pick the color whose hexagon center is nearest to the mouse point
        ptColor = maybeColors.front().color;
        colorNameId = maybeColors.front().m_colorNameId;
        return true;
    }        
}

float ColorPickerStandardGray::GetPointsDistance(const UiPointF& pt1, const UiPointF& pt2) const
{
    float a = std::abs(pt1.x - pt2.x);
    float b = std::abs(pt1.y - pt2.y);
    float c = sqrtf(a * a + b * b);
    return c;
}

void ColorPickerStandardGray::InitColorMap()
{
    m_colorMap = {
        {UiColor(0xFFFFFFFF), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_WHITE"},          // White
        {UiColor(0xFFDDDDDD), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_LIGHT_GRAY_1"},    // Light gray 1
        {UiColor(0xFFB2B2B2), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_GRAY_1"},          // Medium gray 1
        {UiColor(0xFF808080), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_MEDIUM_GRAY"},     // Medium gray
        {UiColor(0xFF5F5F5F), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_DARK_GRAY_1"},     // Dark gray 1
        {UiColor(0xFF333333), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_DARK_GRAY_2"},     // Dark gray 2
        {UiColor(0xFF1C1C1C), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_ALMOST_BLACK_1"},  // Almost black 1
        {UiColor(0xFF080808), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_ALMOST_BLACK_2"},  // Almost black 2
        {UiColor(0xFFEAEAEA), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_LIGHT_GRAY_2"},    // Light gray 2
        {UiColor(0xFFC0C0C0), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_GRAY_2"},          // Medium gray 2
        {UiColor(0xFF969696), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_GRAY_3"},          // Medium gray 3
        {UiColor(0xFF777777), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_GRAY_4"},          // Medium gray 4
        {UiColor(0xFF4D4D4D), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_DARK_GRAY_3"},     // Dark gray 3
        {UiColor(0xFF292929), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_DARK_GRAY_4"},     // Dark gray 4
        {UiColor(0xFF111111), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_ALMOST_BLACK_3"},  // Almost black 3
        {UiColor(0xFF000000), UiPointF(), 0, "STRID_PUBLIC_COLORPICKER_TIP4_BLACK"}            // Black
    };
    ASSERT(m_colorMap.size() == 16);
}

}//namespace ui
