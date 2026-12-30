#include "dui/Control/ColorPickerStandard.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{

ColorPickerStandard::ColorPickerStandard(Window* pWindow):
    Control(pWindow),
    m_radius(0)
{
    InitColorMap();
}

std::string ColorPickerStandard::GetType() const { return DUI_CTR_COLOR_PICKER_STANDARD; }

void ColorPickerStandard::SelectColor(const UiColor& color)
{
    m_selectedColor = color;
    Invalidate();
}

void ColorPickerStandard::Paint(IRender* pRender, const UiRect& rcPaint)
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

void ColorPickerStandard::DrawColorMap(IRender* pRender, const UiRect& rect)
{
    int32_t rectSize = std::min(rect.Width(), rect.Height());
    const int32_t radius = static_cast<int32_t>(rectSize / 13 / 2 / std::cos(30 / 57.2957795f)); //Radius
    m_radius = radius;
    const float distance = radius * std::cos(30 / 57.2957795f); //Perpendicular distance from center to edge

    UiPointF firstCenterPt = UiPointF((float)rect.CenterX(), (float)rect.CenterY()); //Coordinates of the rect center
    firstCenterPt.x = firstCenterPt.x - distance * 2 * 6 * std::sin(30 / 57.2957795f); //X coordinate of the first hexagon center
    firstCenterPt.y = firstCenterPt.y - distance * 2 * 6 * std::cos(30 / 57.2957795f); //Y coordinate of the first hexagon center

    //Drawing parameters for the currently selected image
    const UiColor penColor = UiColor(UiColors::Orange);
    const float penWidth = Dpi().GetScaleFloat(2);
    UiPointF selectCenterPt;
    UiColor selectBrushColor;

    // 13 rows of hexagons in total; maximum colors = 7+8+9+10+11+12+13+12+11+10+9+8+7 = 127
    // m_colorMap should match the actual number of hexagons
    const size_t totalHexagons = 127;
    if (m_colorMap.size() != totalHexagons) {
        // Color map size is incorrect; reinitialize
        InitColorMap();
    }

    size_t colorIndex = 0;
    for (int32_t y = 0; y < 13; ++y) { //13 rows in total
        int32_t count = 0;
        if (y < 7) {
            count = 7 + y;
        }
        else {
            count = 7 + (13 - y - 1);
        }
        for (int32_t x = 0; x < count; ++x) {
            UiPointF centerPt = firstCenterPt;
            if (y < 7) {
                centerPt.x += distance * 2 * x - distance * y;
            }
            else {
                centerPt.x += distance * 2 * x - distance * (13 - y - 1);
            }
            centerPt.y += radius * 1.5f * y;
            
            bool bSelected = false;
            UiColor brushColor = UiColor(UiColors::Salmon);
            if (colorIndex < m_colorMap.size()) {
                brushColor = m_colorMap[colorIndex].color;
            }
            // Always update centerPt (regardless of whether m_colorMap has a corresponding entry)
            if (colorIndex < m_colorMap.size()) {
                m_colorMap[colorIndex].centerPt = centerPt;
                if (m_selectedColor == brushColor) {
                    //Currently selected color; draw with a thicker border
                    bSelected = true;
                    selectCenterPt = centerPt;
                    selectBrushColor = brushColor;
                }
            }
            if (!bSelected) {
                DrawRegularHexagon(pRender, centerPt, radius, UiColor(), 0.0f, brushColor);
            }            
            ++colorIndex;
        }
    }

    //Draw the selected hexagon (to prevent the selection border from being covered by later drawing, which hurts appearance)
    if (!selectBrushColor.IsEmpty()) {
        DrawRegularHexagon(pRender, selectCenterPt, radius, penColor, penWidth, selectBrushColor);
    }
}

bool ColorPickerStandard::DrawRegularHexagon(IRender* pRender, const UiPointF& centerPt, int32_t radius,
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
    //Any vertex of a regular polygon has coordinates: x = r * cos(θ) y = r * sin(θ)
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

bool ColorPickerStandard::MouseMove(const EventArgs& msg)
{
    //Update ToolTip information
    if (GetRect().ContainsPt(msg.ptMouse)) {
        UiColor color;
        std::string colorNameId;
        if (GetColorInfo(msg.ptMouse, color, colorNameId)) {
            std::string colorStringTip = GlobalManager::GetTextById(colorNameId) ;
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

bool ColorPickerStandard::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    if (GetRect().ContainsPt(msg.ptMouse)) {
        UiColor color;
        std::string colorNameId;
        if (GetColorInfo(msg.ptMouse, color, colorNameId)) {
            //Current color selected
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

bool ColorPickerStandard::GetColorInfo(const UiPoint& ptMouse, UiColor& ptColor, std::string& colorNameId) const
{
    struct ColorPt
    {
        //Color value
        UiColor color;

        //Color name ID
        std::string colorNameId;

        //Distance between the hexagon center for this color and ptMouse
        float distance;

        //Comparison function: nearest first
        bool operator < (const ColorPt& r) const
        {
            return distance < r.distance;
        }
    };

    std::vector<ColorPt> maybeColors;
    for (const ColorInfo& colorInfo : m_colorMap) {
        float distance = GetPointsDistance(colorInfo.centerPt,
                                            UiPointF((float)ptMouse.x, (float)ptMouse.y));
        if (distance <= m_radius) {
            maybeColors.push_back({ colorInfo.color, colorInfo.colorNameId.c_str(), distance});
        }
    }

    if (maybeColors.empty()) {
        return false;
    }
    else {
        std::sort(maybeColors.begin(), maybeColors.end()); //Select the color whose hexagon center is nearest to the mouse point
        ptColor = maybeColors.front().color;
        colorNameId = maybeColors.front().colorNameId;
        return true;
    }        
}

float ColorPickerStandard::GetPointsDistance(const UiPointF& pt1, const UiPointF& pt2) const
{
    float a = std::abs(pt1.x - pt2.x);
    float b = std::abs(pt1.y - pt2.y);
    float c = sqrtf(a * a + b * b);
    return c;
}

void ColorPickerStandard::InitColorMap()
{
    m_colorMap = {
        {UiColor(0xFF003366), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_BLUE_1", UiPointF()},          // Deep Blue 1
        {UiColor(0xFF336699), "STRID_PUBLIC_COLORPICKER_TIP3_BLUE_GRAY_1", UiPointF()},          // Blue Gray 1
        {UiColor(0xFF3366CC), "STRID_PUBLIC_COLORPICKER_TIP3_MID_BLUE_1", UiPointF()},           // Medium Blue 1
        {UiColor(0xFF003399), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_BLUE_2", UiPointF()},          // Deep Blue 2
        {UiColor(0xFF000099), "STRID_PUBLIC_COLORPICKER_TIP3_NAVY_BLUE_1", UiPointF()},          // Navy Blue 1
        {UiColor(0xFF0000CC), "STRID_PUBLIC_COLORPICKER_TIP3_NAVY_BLUE_2", UiPointF()},          // Navy Blue 2
        {UiColor(0xFF000066), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_NAVY", UiPointF()},            // Dark Navy Blue
        {UiColor(0xFF006666), "STRID_PUBLIC_COLORPICKER_TIP3_TEAL_1", UiPointF()},               // Teal Green 1
        {UiColor(0xFF006699), "STRID_PUBLIC_COLORPICKER_TIP3_CYAN_BLUE_1", UiPointF()},          // Cyan Blue 1
        {UiColor(0xFF0099CC), "STRID_PUBLIC_COLORPICKER_TIP3_SKY_BLUE_1", UiPointF()},           // Sky Blue 1
        {UiColor(0xFF0066CC), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_BLUE_1", UiPointF()},        // Bright Blue 1
        {UiColor(0xFF0033CC), "STRID_PUBLIC_COLORPICKER_TIP3_VIVID_BLUE_1", UiPointF()},         // Vivid Blue 1
        {UiColor(0xFF0000FF), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_BLUE", UiPointF()},             // Pure Blue
        {UiColor(0xFF3333FF), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_BLUE_1", UiPointF()},         // Light Blue 1
        {UiColor(0xFF333399), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_LAVENDER_1", UiPointF()},      // Dark Lavender 1
        {UiColor(0xFF669999), "STRID_PUBLIC_COLORPICKER_TIP3_GRAY_TEAL", UiPointF()},            // Gray Teal
        {UiColor(0xFF009999), "STRID_PUBLIC_COLORPICKER_TIP3_TEAL_2", UiPointF()},               // Teal Green 2
        {UiColor(0xFF33CCCC), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_CYAN_1", UiPointF()},         // Light Cyan 1
        {UiColor(0xFF00CCFF), "STRID_PUBLIC_COLORPICKER_TIP3_CYAN_1", UiPointF()},               // Cyan 1
        {UiColor(0xFF0099FF), "STRID_PUBLIC_COLORPICKER_TIP3_SKY_BLUE_2", UiPointF()},           // Sky Blue 2
        {UiColor(0xFF0066FF), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_BLUE_2", UiPointF()},        // Bright Blue 2
        {UiColor(0xFF3366FF), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_BLUE_2", UiPointF()},         // Light Blue 2
        {UiColor(0xFF3333CC), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_LAVENDER_2", UiPointF()},      // Dark Lavender 2
        {UiColor(0xFF666699), "STRID_PUBLIC_COLORPICKER_TIP3_SLATE_GRAY", UiPointF()},           // Slate Gray
        {UiColor(0xFF339966), "STRID_PUBLIC_COLORPICKER_TIP3_MINT_GREEN_1", UiPointF()},         // Mint Green 1
        {UiColor(0xFF00CC99), "STRID_PUBLIC_COLORPICKER_TIP3_TURQUOISE_1", UiPointF()},          // Turquoise 1
        {UiColor(0xFF00FFCC), "STRID_PUBLIC_COLORPICKER_TIP3_TURQUOISE_2", UiPointF()},          // Turquoise 2
        {UiColor(0xFF00FFFF), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_CYAN", UiPointF()},            // Pure Cyan
        {UiColor(0xFF33CCFF), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_CYAN_2", UiPointF()},         // Light Cyan 2
        {UiColor(0xFF3399FF), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_BLUE_3", UiPointF()},         // Light Blue 3
        {UiColor(0xFF6699FF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_BLUE_1", UiPointF()},          // Pale Blue 1
        {UiColor(0xFF6666FF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_BLUE_2", UiPointF()},          // Pale Blue 2
        {UiColor(0xFF6600FF), "STRID_PUBLIC_COLORPICKER_TIP3_VIOLET_1", UiPointF()},             // Violet 1
        {UiColor(0xFF6600CC), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_VIOLET_1", UiPointF()},        // Dark Violet 1
        {UiColor(0xFF339933), "STRID_PUBLIC_COLORPICKER_TIP3_MID_GREEN_1", UiPointF()},          // Medium Green 1
        {UiColor(0xFF00CC66), "STRID_PUBLIC_COLORPICKER_TIP3_MINT_GREEN_2", UiPointF()},         // Mint Green 2
        {UiColor(0xFF00FF99), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_GREEN_1", UiPointF()},        // Light Green 1
        {UiColor(0xFF66FFCC), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_1", UiPointF()},         // Pale Green 1
        {UiColor(0xFF66FFFF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_CYAN", UiPointF()},            // Pale Cyan
        {UiColor(0xFF66CCFF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_BLUE_3", UiPointF()},          // Pale Blue 3
        {UiColor(0xFF99CCFF), "STRID_PUBLIC_COLORPICKER_TIP3_SKY_BLUE_3", UiPointF()},           // Sky Blue 3
        {UiColor(0xFF9999FF), "STRID_PUBLIC_COLORPICKER_TIP3_LAVENDER_1", UiPointF()},           // Lavender 1
        {UiColor(0xFF9966FF), "STRID_PUBLIC_COLORPICKER_TIP3_LILAC_1", UiPointF()},              // Lilac 1
        {UiColor(0xFF9933FF), "STRID_PUBLIC_COLORPICKER_TIP3_LILAC_2", UiPointF()},              // Lilac 2
        {UiColor(0xFF9900FF), "STRID_PUBLIC_COLORPICKER_TIP3_PURPLE_1", UiPointF()},             // Purple 1
        {UiColor(0xFF006600), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_GREEN_1", UiPointF()},         // Dark Green 1
        {UiColor(0xFF00CC00), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_GREEN_1", UiPointF()},       // Bright Green 1
        {UiColor(0xFF00FF00), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_GREEN", UiPointF()},           // Pure Green
        {UiColor(0xFF66FF99), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_2", UiPointF()},         // Pale Green 2
        {UiColor(0xFF99FFCC), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_3", UiPointF()},         // Pale Green 3
        {UiColor(0xFFCCFFFF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_CYAN_2", UiPointF()},          // Pale Cyan 2
        {UiColor(0xFFCCCCFF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_LAVENDER", UiPointF()},        // Pale Lavender
        {UiColor(0xFFCC99FF), "STRID_PUBLIC_COLORPICKER_TIP3_LILAC_3", UiPointF()},              // Lilac 3
        {UiColor(0xFFCC66FF), "STRID_PUBLIC_COLORPICKER_TIP3_LILAC_4", UiPointF()},              // Lilac 4
        {UiColor(0xFFCC33FF), "STRID_PUBLIC_COLORPICKER_TIP3_PURPLE_2", UiPointF()},             // Purple 2
        {UiColor(0xFFCC00FF), "STRID_PUBLIC_COLORPICKER_TIP3_MAGENTA_1", UiPointF()},            // Magenta 1
        {UiColor(0xFF9900CC), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_PURPLE_1", UiPointF()},        // Dark Purple 1
        {UiColor(0xFF003300), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_GREEN_2", UiPointF()},         // Dark Green 2
        {UiColor(0xFF009933), "STRID_PUBLIC_COLORPICKER_TIP3_MID_GREEN_2", UiPointF()},          // Medium Green 2
        {UiColor(0xFF33CC33), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_GREEN_2", UiPointF()},       // Bright Green 2
        {UiColor(0xFF66FF66), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_GREEN_2", UiPointF()},        // Light Green 2
        {UiColor(0xFF99FF99), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_4", UiPointF()},         // Pale Green 4
        {UiColor(0xFFCCFFCC), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_5", UiPointF()},         // Pale Green 5
        {UiColor(0xFFFFFFFF), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_WHITE", UiPointF()},           // Pure White
        {UiColor(0xFFFFCCFF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_PINK_1", UiPointF()},          // Pale Pink 1
        {UiColor(0xFFFF99FF), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_PINK_2", UiPointF()},          // Pale Pink 2
        {UiColor(0xFFFF66FF), "STRID_PUBLIC_COLORPICKER_TIP3_PINK_1", UiPointF()},               // Pink 1
        {UiColor(0xFFFF00FF), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_MAGENTA", UiPointF()},        // Pure Magenta
        {UiColor(0xFFCC00CC), "STRID_PUBLIC_COLORPICKER_TIP3_MAGENTA_2", UiPointF()},            // Magenta 2
        {UiColor(0xFF660066), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_MAGENTA", UiPointF()},         // Dark Magenta
        {UiColor(0xFF336600), "STRID_PUBLIC_COLORPICKER_TIP3_OLIVE_GREEN_1", UiPointF()},        // Olive Green 1
        {UiColor(0xFF009900), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_GREEN_3", UiPointF()},         // Dark Green 3
        {UiColor(0xFF66FF33), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_GREEN_3", UiPointF()},        // Light Green 3
        {UiColor(0xFF99FF66), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_6", UiPointF()},         // Pale Green 6
        {UiColor(0xFFCCFF99), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_7", UiPointF()},         // Pale Green 7
        {UiColor(0xFFFFFFCC), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_YELLOW_1", UiPointF()},        // Pale Yellow 1
        {UiColor(0xFFFFCCCC), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_PINK_3", UiPointF()},          // Pale Pink 3
        {UiColor(0xFFFF99CC), "STRID_PUBLIC_COLORPICKER_TIP3_PINK_2", UiPointF()},               // Pink 2
        {UiColor(0xFFFF66CC), "STRID_PUBLIC_COLORPICKER_TIP3_PINK_3", UiPointF()},               // Pink 3
        {UiColor(0xFFFF33CC), "STRID_PUBLIC_COLORPICKER_TIP3_HOT_PINK_1", UiPointF()},           // Hot Pink 1
        {UiColor(0xFFCC0099), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_PINK_1", UiPointF()},          // Dark Pink 1
        {UiColor(0xFF993399), "STRID_PUBLIC_COLORPICKER_TIP3_MAUVE_1", UiPointF()},              // Mauve 1
        {UiColor(0xFF333300), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_OLIVE", UiPointF()},           // Dark Olive
        {UiColor(0xFF669900), "STRID_PUBLIC_COLORPICKER_TIP3_OLIVE_GREEN_2", UiPointF()},        // Olive Green 2
        {UiColor(0xFF99FF33), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_GREEN_4", UiPointF()},        // Light Green 4
        {UiColor(0xFFCCFF66), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_GREEN_8", UiPointF()},         // Pale Green 8
        {UiColor(0xFFFFFF99), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_YELLOW_2", UiPointF()},        // Pale Yellow 2
        {UiColor(0xFFFFCC99), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_ORANGE_1", UiPointF()},        // Pale Orange 1
        {UiColor(0xFFFF9999), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_RED_1", UiPointF()},           // Pale Red 1
        {UiColor(0xFFFF6699), "STRID_PUBLIC_COLORPICKER_TIP3_PINK_4", UiPointF()},               // Pink 4
        {UiColor(0xFFFF3399), "STRID_PUBLIC_COLORPICKER_TIP3_HOT_PINK_2", UiPointF()},           // Hot Pink 2
        {UiColor(0xFFCC3399), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_PINK_2", UiPointF()},          // Dark Pink 2
        {UiColor(0xFF990099), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_MAUVE", UiPointF()},           // Dark Mauve
        {UiColor(0xFF666633), "STRID_PUBLIC_COLORPICKER_TIP3_OLIVE_GRAY", UiPointF()},           // Olive Gray
        {UiColor(0xFF99CC00), "STRID_PUBLIC_COLORPICKER_TIP3_YELLOW_GREEN_1", UiPointF()},       // Yellow Green 1
        {UiColor(0xFFCCFF33), "STRID_PUBLIC_COLORPICKER_TIP3_LIGHT_GREEN_5", UiPointF()},        // Light Green 5
        {UiColor(0xFFFFFF66), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_YELLOW_3", UiPointF()},        // Pale Yellow 3
        {UiColor(0xFFFFCC66), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_YELLOW_4", UiPointF()},        // Pale Yellow 4
        {UiColor(0xFFFF9966), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_ORANGE_2", UiPointF()},        // Pale Orange 2
        {UiColor(0xFFFF6666), "STRID_PUBLIC_COLORPICKER_TIP3_PALE_RED_2", UiPointF()},           // Pale Red 2
        {UiColor(0xFFFF0066), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_PINK", UiPointF()},          // Bright Pink
        {UiColor(0xFFCC6699), "STRID_PUBLIC_COLORPICKER_TIP3_MAUVE_2", UiPointF()},              // Mauve 2
        {UiColor(0xFF993366), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_MAUVE_2", UiPointF()},         // Dark Mauve 2
        {UiColor(0xFF999966), "STRID_PUBLIC_COLORPICKER_TIP3_YELLOW_GRAY", UiPointF()},          // Yellow Gray
        {UiColor(0xFFCCCC00), "STRID_PUBLIC_COLORPICKER_TIP3_YELLOW_GREEN_2", UiPointF()},       // Yellow Green 2
        {UiColor(0xFFFFFF00), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_YELLOW", UiPointF()},          // Pure Yellow
        {UiColor(0xFFFFCC00), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_YELLOW_1", UiPointF()},      // Bright Yellow 1
        {UiColor(0xFFFF9933), "STRID_PUBLIC_COLORPICKER_TIP3_ORANGE_1", UiPointF()},             // Orange 1
        {UiColor(0xFFFF6600), "STRID_PUBLIC_COLORPICKER_TIP3_ORANGE_2", UiPointF()},             // Orange 2
        {UiColor(0xFFFF5050), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_RED_1", UiPointF()},         // Bright Red 1
        {UiColor(0xFFCC0066), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_PINK_3", UiPointF()},          // Dark Pink 3
        {UiColor(0xFF660033), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_RED_PURPLE", UiPointF()},      // Dark Red Purple
        {UiColor(0xFF996633), "STRID_PUBLIC_COLORPICKER_TIP3_BROWN_1", UiPointF()},              // Brown 1
        {UiColor(0xFFCC9900), "STRID_PUBLIC_COLORPICKER_TIP3_GOLDEN_YELLOW", UiPointF()},        // Golden Yellow
        {UiColor(0xFFFF9900), "STRID_PUBLIC_COLORPICKER_TIP3_ORANGE_3", UiPointF()},             // Orange 3
        {UiColor(0xFFCC6600), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_ORANGE_1", UiPointF()},        // Dark Orange 1
        {UiColor(0xFFFF3300), "STRID_PUBLIC_COLORPICKER_TIP3_BRIGHT_ORANGE", UiPointF()},        // Bright Orange
        {UiColor(0xFFFF0000), "STRID_PUBLIC_COLORPICKER_TIP3_PURE_RED", UiPointF()},             // Pure Red
        {UiColor(0xFFCC0000), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_RED_1", UiPointF()},           // Dark Red 1
        {UiColor(0xFF990033), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_RED_2", UiPointF()},           // Dark Red 2
        {UiColor(0xFF663300), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_BROWN_1", UiPointF()},         // Dark Brown 1
        {UiColor(0xFF996600), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_YELLOW_1", UiPointF()},        // Dark Yellow 1
        {UiColor(0xFFCC3300), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_ORANGE_2", UiPointF()},        // Dark Orange 2
        {UiColor(0xFF993300), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_BROWN_2", UiPointF()},         // Dark Brown 2
        {UiColor(0xFF990000), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_RED_3", UiPointF()},           // Dark Red 3
        {UiColor(0xFF800000), "STRID_PUBLIC_COLORPICKER_TIP3_MAROON", UiPointF()},               // Maroon
        {UiColor(0xFF993333), "STRID_PUBLIC_COLORPICKER_TIP3_DARK_PINK_4", UiPointF()}           // Dark Pink 4
    };
    ASSERT(m_colorMap.size() == 127);
}

}//namespace ui
