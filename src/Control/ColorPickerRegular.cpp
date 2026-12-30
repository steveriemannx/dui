#include "dui/Control/ColorPickerRegular.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{
/** Color picker: common colors
*/
class ColorPickerRegularProvider : public ui::VirtualListBoxElement
{
public:
    ColorPickerRegularProvider();

    /** Set color data
    * @param [in] uiColors Externally provided color data; the first is the color name, the second is the color value
    */
    void SetColors(const std::vector<std::pair<std::string, int32_t>>& uiColors);

    /** Create a data item
    * @param [in] pVirtualListBox Interface of the associated virtual list
    * @return Returns the pointer to the created data item
    */
    virtual ui::Control* CreateElement(ui::VirtualListBox* pVirtualListBox) override;

    /** Fill the specified data item
    * @param [in] pControl Data item control pointer
    * @param [in] nElementIndex Index ID of the data element, range: [0, GetElementCount())
    */
    virtual bool FillElement(ui::Control* pControl, size_t nElementIndex) override;

    /** Get the total number of data items
    * @return Returns the total number of data items
    */
    virtual size_t GetElementCount() const override;

    /** Set the selection state
    * @param [in] nElementIndex Index ID of the data element, range: [0, GetElementCount())
    * @param [in] bSelected true means selected, false means not selected
    */
    virtual void SetElementSelected(size_t nElementIndex, bool bSelected) override;

    /** Get the selection state
    * @param [in] nElementIndex Index ID of the data element, range: [0, GetElementCount())
    * @return true means selected, false means not selected
    */
    virtual bool IsElementSelected(size_t nElementIndex) const override;

    /** Get the list of selected elements
    * @param [in] selectedIndexs Returns the list of currently selected elements, valid range: [0, GetElementCount())
    */
    virtual void GetSelectedElements(std::vector<size_t>& selectedIndexs) const override;

    /** Whether multi-select is supported
    */
    virtual bool IsMultiSelect() const override;

    /** Set whether multi-select is supported; called by the UI layer to stay consistent with the UI control
    * @return bMultiSelect true means multi-select is supported, false means it is not
    */
    virtual void SetMultiSelect(bool bMultiSelect) override;

    /** Select a color
    */
    size_t SelectColor(const UiColor& color);

    /** Get the currently selected color
    */
    UiColor GetSelectedColor() const;

public:
    /** Common color values and their corresponding string constants
    */
    void GetDefaultColors(std::vector<std::pair<std::string, int32_t>>& uiColors);

    /** Basic color values and their corresponding string constants
    */
    void GetBasicColors(std::vector<std::pair<std::string, int32_t>>& uiColors);

private:
    /** Color structure
    */
    struct RegularColor
    {
        //Display name language of the color
        UiString colorNameId;
        //Color value
        UiColor colorValue;
        //Whether selected
        bool m_bSelected = false;

        //Comparison function
        bool operator < (const RegularColor& r) const
        {
            //Sort by the grayscale value of the color
            double v1 = colorValue.GetR() * 0.299 + colorValue.GetG() * 0.587 + colorValue.GetB() * 0.114;
            double v2 = r.colorValue.GetR() * 0.299 + r.colorValue.GetG() * 0.587 + r.colorValue.GetB() * 0.114;
            return v1 < v2;
        }
    };

    /** Color list
    */
    std::vector<RegularColor> m_colors;
};

ColorPickerRegular::ColorPickerRegular(Window* pWindow):
    VirtualVTileListBox(pWindow)
{
    m_regularColors = std::make_unique<ColorPickerRegularProvider>();
    SetDataProvider(m_regularColors.get());
    AttachSelect([this](const ui::EventArgs& args) {
        Control* pControl = GetItemAt(args.wParam);
        if (pControl != nullptr) {
            std::string colorString = pControl->GetBkColor();
            if (!colorString.empty()) {
                UiColor newColor = pControl->GetUiColor(colorString);
                SendEvent(kEventSelectColor, newColor.GetARGB());
            }
        }
        return true;
        });
}

ColorPickerRegular::~ColorPickerRegular()
{
}

std::string ColorPickerRegular::GetType() const { return DUI_CTR_COLOR_PICKER_REGULAR; }

void ColorPickerRegular::SelectColor(const UiColor& color)
{
    size_t nCurSel = m_regularColors->SelectColor(color);
    size_t nOldSel = GetCurSel();
    if (nCurSel != nOldSel) {
        Control* pControl = GetItemAt(nOldSel);
        if (pControl != nullptr) {
            ListBoxItem* pListItem = dynamic_cast<ListBoxItem*>(pControl);
            if ((pListItem != nullptr) && (pListItem->IsSelected())) {
                pListItem->SetSelected(false);
            }
        }
        if (nCurSel < GetItemCount()) {
            SetCurSel(nCurSel);
        }        
    }
    Refresh();
    Invalidate();
}

UiColor ColorPickerRegular::GetSelectedColor() const
{
    return m_regularColors->GetSelectedColor();
}

void ColorPickerRegular::SetPos(UiRect rc)
{
    UiRect rect = rc;
    rect.Deflate(GetPadding());
    //Automatically compute the size of each color block, adapting to stretching
    int32_t elementCount = 0;
    VirtualListBoxElement* pListBoxElement = GetDataProvider();
    if (pListBoxElement != nullptr) {
        elementCount = (int32_t)pListBoxElement->GetElementCount();
    }
    VirtualVTileLayout* pVirtualLayout = dynamic_cast<VirtualVTileLayout*>(GetLayout());
    if ((pVirtualLayout != nullptr) && (elementCount > 0)) {
        if ((m_szItem.cx == 0) && (m_szItem.cy == 0)) {
            m_szItem = pVirtualLayout->GetItemSize();
        }
        int32_t columns = pVirtualLayout->GetColumns();
        if (columns > 0) {
            int32_t rows = elementCount / columns;
            if ((elementCount % columns) != 0) {
                rows += 1;
            }
            if (rows <= 0) {
                rows += 1;
            }
            //Automatically compute item size
            int32_t childMarginX = pVirtualLayout->GetChildMarginX();
            int32_t childMarginY = pVirtualLayout->GetChildMarginY();
            UiSize szItem;
            szItem.cx = (rect.Width() - childMarginX * (columns - 1)) / columns;
            szItem.cy = (rect.Height() - childMarginY * (rows - 1)) / rows;
            if ((szItem.cx > 0) && (szItem.cy > 0)) {
                pVirtualLayout->SetItemSize(szItem);
            }
            else if ((m_szItem.cx > 0) && (m_szItem.cy > 0)) {
                pVirtualLayout->SetItemSize(m_szItem);
            }
        }
    }
    BaseClass::SetPos(rc);
}

void ColorPickerRegular::SetColumns(int32_t nColumns)
{
    ASSERT(nColumns > 0);
    if (nColumns <= 0) {
        return;
    }
    VirtualVTileLayout* pVirtualLayout = dynamic_cast<VirtualVTileLayout*>(GetLayout());
    if (pVirtualLayout != nullptr) {
        pVirtualLayout->SetColumns(nColumns);
    }
}

void ColorPickerRegular::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "color_type") {
        if (strValue == "basic") {
            //Use basic colors
            std::vector<std::pair<std::string, int32_t>> uiColors;
            m_regularColors->GetBasicColors(uiColors);
            m_regularColors->SetColors(uiColors);
        }
        else {
            //Use default colors
            std::vector<std::pair<std::string, int32_t>> uiColors;
            m_regularColors->GetDefaultColors(uiColors);
            m_regularColors->SetColors(uiColors);
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

////////////////////////////////////////////////////////////
//
ColorPickerRegularProvider::ColorPickerRegularProvider()
{
    std::vector<std::pair<std::string, int32_t>> uiColors;
    GetDefaultColors(uiColors);
    SetColors(uiColors);
}

void ColorPickerRegularProvider::SetColors(const std::vector<std::pair<std::string, int32_t>>& uiColors)
{
    m_colors.clear();
    RegularColor regularColor;
    regularColor.m_bSelected = false;
    for (const auto& color : uiColors) {
        regularColor.colorValue = UiColor(color.second);
        regularColor.colorNameId = color.first;
        if (regularColor.colorValue.GetARGB() != UiColors::Transparent) {
            m_colors.push_back(regularColor);
        }
    }
    std::sort(m_colors.begin(), m_colors.end());
}

Control* ColorPickerRegularProvider::CreateElement(VirtualListBox* pVirtualListBox)
{
    ASSERT(pVirtualListBox != nullptr);
    if (pVirtualListBox == nullptr) {
        return nullptr;
    }
    ASSERT(pVirtualListBox->GetWindow() != nullptr);
    if (pVirtualListBox->GetWindow() == nullptr) {
        return nullptr;
    }
    ListBoxItem* pControl = new ListBoxItem(pVirtualListBox->GetWindow());
    float fBorderSize = 2.0f;//TODO
    UiRectF borderSize(fBorderSize, fBorderSize, fBorderSize, fBorderSize);
    pControl->SetBorderSize(borderSize, true);
    pControl->SetBorderColor(kControlStatePressed, "blue");
    return pControl;
}

bool ColorPickerRegularProvider::FillElement(ui::Control* pControl, size_t nElementIndex)
{
    if ((pControl != nullptr) && (nElementIndex < m_colors.size())) {
        const RegularColor& regularColor = m_colors[nElementIndex];
        pControl->SetBkColor(regularColor.colorValue);

        std::string colorString = StringUtil::Printf("#%02X%02X%02X%02X",
                                                 regularColor.colorValue.GetA(),
                                                 regularColor.colorValue.GetR(),
                                                 regularColor.colorValue.GetG(),
                                                 regularColor.colorValue.GetB());
        std::string colorInfo = GlobalManager::Instance().GetTextById(regularColor.colorNameId.c_str());
        colorInfo += "(";
        colorInfo += colorString;
        colorInfo += ")";
        pControl->SetToolTipText(colorInfo);
        pControl->SetUserDataID(nElementIndex);
        return true;
    }
    return false;
}

size_t ColorPickerRegularProvider::GetElementCount() const
{
    return m_colors.size();
}

void ColorPickerRegularProvider::SetElementSelected(size_t nElementIndex, bool bSelected)
{
    if (nElementIndex < m_colors.size()) {
        RegularColor& regularColor = m_colors[nElementIndex];
        regularColor.m_bSelected = bSelected;
    }
}

bool ColorPickerRegularProvider::IsElementSelected(size_t nElementIndex) const
{
    if (nElementIndex < m_colors.size()) {
        const RegularColor& regularColor = m_colors[nElementIndex];
        return regularColor.m_bSelected;
    }
    return false;
}

void ColorPickerRegularProvider::GetSelectedElements(std::vector<size_t>& selectedIndexs) const
{
    selectedIndexs.clear();
    size_t nCount = m_colors.size();
    for (size_t nElementIndex = 0; nElementIndex < nCount; ++nElementIndex) {
        const RegularColor& regularColor = m_colors[nElementIndex];
        if (regularColor.m_bSelected) {
            selectedIndexs.push_back(nElementIndex);
        }
    }
}

bool ColorPickerRegularProvider::IsMultiSelect() const
{
    return false;
}

void ColorPickerRegularProvider::SetMultiSelect(bool /*bMultiSelect*/)
{
}

size_t ColorPickerRegularProvider::SelectColor(const UiColor& color)
{
    size_t selectIndex = Box::InvalidIndex;
    for (size_t index = 0; index < m_colors.size(); ++index) {
        RegularColor& regularColor = m_colors[index];
        if (regularColor.colorValue == color) {
            regularColor.m_bSelected = true;
            selectIndex = index;
        }
        else {
            regularColor.m_bSelected = false;
        }
    }
    return selectIndex;
}

UiColor ColorPickerRegularProvider::GetSelectedColor() const
{
    for (const RegularColor& regularColor : m_colors) {
        if (regularColor.m_bSelected) {
            return regularColor.colorValue;
        }
    }
    return UiColor();
}

void ColorPickerRegularProvider::GetDefaultColors(std::vector<std::pair<std::string, int32_t>>& uiColors)
{
    // Multi-language string ID mapping (Chinese version)
    uiColors = {
        {"STRID_PUBLIC_COLORPICKER_TIP1_AliceBlue", UiColors::AliceBlue},            // AliceBlue, Alice blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_AntiqueWhite", UiColors::AntiqueWhite},      // AntiqueWhite, antique white
        {"STRID_PUBLIC_COLORPICKER_TIP1_Aqua", UiColors::Aqua},                      // Aqua, light green
        {"STRID_PUBLIC_COLORPICKER_TIP1_Aquamarine", UiColors::Aquamarine},          // Aquamarine, aquamarine
        {"STRID_PUBLIC_COLORPICKER_TIP1_Azure", UiColors::Azure},                    // Azure, azure
        {"STRID_PUBLIC_COLORPICKER_TIP1_Beige", UiColors::Beige},                    // Beige, beige
        {"STRID_PUBLIC_COLORPICKER_TIP1_Bisque", UiColors::Bisque},                  // Bisque, orange-yellow
        {"STRID_PUBLIC_COLORPICKER_TIP1_Black", UiColors::Black},                    // Black, black
        {"STRID_PUBLIC_COLORPICKER_TIP1_BlanchedAlmond", UiColors::BlanchedAlmond},  // BlanchedAlmond, blanched almond
        {"STRID_PUBLIC_COLORPICKER_TIP1_Blue", UiColors::Blue},                      // Blue, blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_BlueViolet", UiColors::BlueViolet},          // BlueViolet, blue violet
        {"STRID_PUBLIC_COLORPICKER_TIP1_Brown", UiColors::Brown},                    // Brown, brown, tan
        {"STRID_PUBLIC_COLORPICKER_TIP1_BurlyWood", UiColors::BurlyWood},            // BurlyWood, burlywood
        {"STRID_PUBLIC_COLORPICKER_TIP1_CadetBlue", UiColors::CadetBlue},            // CadetBlue, cadet blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_Chartreuse", UiColors::Chartreuse},          // Chartreuse, yellow green
        {"STRID_PUBLIC_COLORPICKER_TIP1_Chocolate", UiColors::Chocolate},            // Chocolate, chocolate
        {"STRID_PUBLIC_COLORPICKER_TIP1_Coral", UiColors::Coral},                    // Coral, coral
        {"STRID_PUBLIC_COLORPICKER_TIP1_CornflowerBlue", UiColors::CornflowerBlue},  // CornflowerBlue, cornflower blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_Cornsilk", UiColors::Cornsilk},              // Cornsilk, cornsilk
        {"STRID_PUBLIC_COLORPICKER_TIP1_Crimson", UiColors::Crimson},                // Crimson, crimson
        {"STRID_PUBLIC_COLORPICKER_TIP1_Cyan", UiColors::Cyan},                      // Cyan, cyan
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkBlue", UiColors::DarkBlue},              // DarkBlue, dark blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkCyan", UiColors::DarkCyan},              // DarkCyan, dark cyan
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkGoldenrod", UiColors::DarkGoldenrod},    // DarkGoldenrod, dark goldenrod
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkGray", UiColors::DarkGray},              // DarkGray, dark gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkGreen", UiColors::DarkGreen},            // DarkGreen, dark green
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkKhaki", UiColors::DarkKhaki},            // DarkKhaki, dark khaki, dark yellowish brown
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkMagenta", UiColors::DarkMagenta},        // DarkMagenta, dark magenta, deep magenta
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkOliveGreen", UiColors::DarkOliveGreen},  // DarkOliveGreen, dark olive green
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkOrange", UiColors::DarkOrange},          // DarkOrange, dark orange
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkOrchid", UiColors::DarkOrchid},          // DarkOrchid, dark orchid
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkRed", UiColors::DarkRed},                // DarkRed, dark red
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkSalmon", UiColors::DarkSalmon},          // DarkSalmon, dark salmon
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkSeaGreen", UiColors::DarkSeaGreen},      // DarkSeaGreen, dark sea green
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkSlateBlue", UiColors::DarkSlateBlue},    // DarkSlateBlue, dark slate blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkSlateGray", UiColors::DarkSlateGray},    // DarkSlateGray, dark slate gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkTurquoise", UiColors::DarkTurquoise},    // DarkTurquoise, dark turquoise
        {"STRID_PUBLIC_COLORPICKER_TIP1_DarkViolet", UiColors::DarkViolet},          // DarkViolet, dark violet
        {"STRID_PUBLIC_COLORPICKER_TIP1_DeepPink", UiColors::DeepPink},              // DeepPink, deep pink
        {"STRID_PUBLIC_COLORPICKER_TIP1_DeepSkyBlue", UiColors::DeepSkyBlue},        // DeepSkyBlue, deep sky blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_DimGray", UiColors::DimGray},                // DimGray, dim gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_DodgerBlue", UiColors::DodgerBlue},          // DodgerBlue, dodger blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_Firebrick", UiColors::Firebrick},            // Firebrick, firebrick
        {"STRID_PUBLIC_COLORPICKER_TIP1_FloralWhite", UiColors::FloralWhite},        // FloralWhite, floral white
        {"STRID_PUBLIC_COLORPICKER_TIP1_ForestGreen", UiColors::ForestGreen},        // ForestGreen, forest green
        {"STRID_PUBLIC_COLORPICKER_TIP1_Fuchsia", UiColors::Fuchsia},                // Fuchsia, fuchsia
        {"STRID_PUBLIC_COLORPICKER_TIP1_Gainsboro", UiColors::Gainsboro},            // Gainsboro, gainsboro
        {"STRID_PUBLIC_COLORPICKER_TIP1_GhostWhite", UiColors::GhostWhite},          // GhostWhite, ghost white
        {"STRID_PUBLIC_COLORPICKER_TIP1_Gold", UiColors::Gold},                      // Gold, gold
        {"STRID_PUBLIC_COLORPICKER_TIP1_Goldenrod", UiColors::Goldenrod},            // Goldenrod, goldenrod
        {"STRID_PUBLIC_COLORPICKER_TIP1_Gray", UiColors::Gray},                      // Gray, gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_Green", UiColors::Green},                    // Green, green
        {"STRID_PUBLIC_COLORPICKER_TIP1_GreenYellow", UiColors::GreenYellow},        // GreenYellow, yellow green
        {"STRID_PUBLIC_COLORPICKER_TIP1_Honeydew", UiColors::Honeydew},              // Honeydew, honeydew
        {"STRID_PUBLIC_COLORPICKER_TIP1_HotPink", UiColors::HotPink},                // HotPink, hot pink
        {"STRID_PUBLIC_COLORPICKER_TIP1_IndianRed", UiColors::IndianRed},            // IndianRed, indian red
        {"STRID_PUBLIC_COLORPICKER_TIP1_Indigo", UiColors::Indigo},                  // Indigo, indigo
        {"STRID_PUBLIC_COLORPICKER_TIP1_Ivory", UiColors::Ivory},                    // Ivory, ivory
        {"STRID_PUBLIC_COLORPICKER_TIP1_Khaki", UiColors::Khaki},                    // Khaki, khaki
        {"STRID_PUBLIC_COLORPICKER_TIP1_Lavender", UiColors::Lavender},              // Lavender, lavender, light purple
        {"STRID_PUBLIC_COLORPICKER_TIP1_LavenderBlush", UiColors::LavenderBlush},    // LavenderBlush, lavender blush
        {"STRID_PUBLIC_COLORPICKER_TIP1_LawnGreen", UiColors::LawnGreen},            // LawnGreen, lawn green
        {"STRID_PUBLIC_COLORPICKER_TIP1_LemonChiffon", UiColors::LemonChiffon},      // LemonChiffon, lemon chiffon
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightBlue", UiColors::LightBlue},            // LightBlue, light blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightCoral", UiColors::LightCoral},          // LightCoral, light coral
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightCyan", UiColors::LightCyan},            // LightCyan, light cyan
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightGoldenrodYellow", UiColors::LightGoldenrodYellow}, // LightGoldenrodYellow, light goldenrod yellow
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightGray", UiColors::LightGray},            // LightGray, light gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightGreen", UiColors::LightGreen},          // LightGreen, light green
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightPink", UiColors::LightPink},            // LightPink, light pink
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightSalmon", UiColors::LightSalmon},        // LightSalmon, light salmon
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightSeaGreen", UiColors::LightSeaGreen},    // LightSeaGreen, light sea green
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightSkyBlue", UiColors::LightSkyBlue},      // LightSkyBlue, light sky blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightSlateGray", UiColors::LightSlateGray},  // LightSlateGray, light slate gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightSteelBlue", UiColors::LightSteelBlue},  // LightSteelBlue, light steel blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_LightYellow", UiColors::LightYellow},        // LightYellow, light yellow
        {"STRID_PUBLIC_COLORPICKER_TIP1_Lime", UiColors::Lime},                      // Lime, lime
        {"STRID_PUBLIC_COLORPICKER_TIP1_LimeGreen", UiColors::LimeGreen},            // LimeGreen, lime green
        {"STRID_PUBLIC_COLORPICKER_TIP1_Linen", UiColors::Linen},                    // Linen, linen
        {"STRID_PUBLIC_COLORPICKER_TIP1_Magenta", UiColors::Magenta},                // Magenta, magenta
        {"STRID_PUBLIC_COLORPICKER_TIP1_Maroon", UiColors::Maroon},                  // Maroon, maroon
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumAquamarine", UiColors::MediumAquamarine}, // MediumAquamarine, medium aquamarine
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumBlue", UiColors::MediumBlue},          // MediumBlue, medium blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumOrchid", UiColors::MediumOrchid},      // MediumOrchid, medium orchid
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumPurple", UiColors::MediumPurple},      // MediumPurple, medium purple
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumSeaGreen", UiColors::MediumSeaGreen},  // MediumSeaGreen, medium sea green
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumSlateBlue", UiColors::MediumSlateBlue}, // MediumSlateBlue, medium slate blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumSpringGreen", UiColors::MediumSpringGreen}, // MediumSpringGreen, medium spring green
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumTurquoise", UiColors::MediumTurquoise}, // MediumTurquoise, medium turquoise
        {"STRID_PUBLIC_COLORPICKER_TIP1_MediumVioletRed", UiColors::MediumVioletRed}, // MediumVioletRed, medium violet red
        {"STRID_PUBLIC_COLORPICKER_TIP1_MidnightBlue", UiColors::MidnightBlue},      // MidnightBlue, midnight blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_MintCream", UiColors::MintCream},            // MintCream, mint cream
        {"STRID_PUBLIC_COLORPICKER_TIP1_MistyRose", UiColors::MistyRose},            // MistyRose, misty rose
        {"STRID_PUBLIC_COLORPICKER_TIP1_Moccasin", UiColors::Moccasin},              // Moccasin, moccasin
        {"STRID_PUBLIC_COLORPICKER_TIP1_NavajoWhite", UiColors::NavajoWhite},        // NavajoWhite, navajo white
        {"STRID_PUBLIC_COLORPICKER_TIP1_Navy", UiColors::Navy},                      // Navy, navy
        {"STRID_PUBLIC_COLORPICKER_TIP1_OldLace", UiColors::OldLace},                // OldLace, old lace
        {"STRID_PUBLIC_COLORPICKER_TIP1_Olive", UiColors::Olive},                    // Olive, olive
        {"STRID_PUBLIC_COLORPICKER_TIP1_OliveDrab", UiColors::OliveDrab},            // OliveDrab, olive drab
        {"STRID_PUBLIC_COLORPICKER_TIP1_Orange", UiColors::Orange},                  // Orange, orange
        {"STRID_PUBLIC_COLORPICKER_TIP1_OrangeRed", UiColors::OrangeRed},            // OrangeRed, orange red
        {"STRID_PUBLIC_COLORPICKER_TIP1_Orchid", UiColors::Orchid},                  // Orchid, orchid
        {"STRID_PUBLIC_COLORPICKER_TIP1_PaleGoldenrod", UiColors::PaleGoldenrod},    // PaleGoldenrod, pale goldenrod
        {"STRID_PUBLIC_COLORPICKER_TIP1_PaleGreen", UiColors::PaleGreen},            // PaleGreen, light green
        {"STRID_PUBLIC_COLORPICKER_TIP1_PaleTurquoise", UiColors::PaleTurquoise},    // PaleTurquoise, pale turquoise
        {"STRID_PUBLIC_COLORPICKER_TIP1_PaleVioletRed", UiColors::PaleVioletRed},    // PaleVioletRed, pale violet red
        {"STRID_PUBLIC_COLORPICKER_TIP1_PapayaWhip", UiColors::PapayaWhip},          // PapayaWhip, papaya whip
        {"STRID_PUBLIC_COLORPICKER_TIP1_PeachPuff", UiColors::PeachPuff},            // PeachPuff, peach puff
        {"STRID_PUBLIC_COLORPICKER_TIP1_Peru", UiColors::Peru},                      // Peru, peru
        {"STRID_PUBLIC_COLORPICKER_TIP1_Pink", UiColors::Pink},                      // Pink, pink
        {"STRID_PUBLIC_COLORPICKER_TIP1_Plum", UiColors::Plum},                      // Plum, plum
        {"STRID_PUBLIC_COLORPICKER_TIP1_PowderBlue", UiColors::PowderBlue},          // PowderBlue, powder blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_Purple", UiColors::Purple},                  // Purple, purple
        {"STRID_PUBLIC_COLORPICKER_TIP1_Red", UiColors::Red},                        // Red, red
        {"STRID_PUBLIC_COLORPICKER_TIP1_RosyBrown", UiColors::RosyBrown},            // RosyBrown, rosy brown
        {"STRID_PUBLIC_COLORPICKER_TIP1_RoyalBlue", UiColors::RoyalBlue},            // RoyalBlue, royal blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_SaddleBrown", UiColors::SaddleBrown},        // SaddleBrown, saddle brown
        {"STRID_PUBLIC_COLORPICKER_TIP1_Salmon", UiColors::Salmon},                  // Salmon, salmon
        {"STRID_PUBLIC_COLORPICKER_TIP1_SandyBrown", UiColors::SandyBrown},          // SandyBrown, sandy brown
        {"STRID_PUBLIC_COLORPICKER_TIP1_SeaGreen", UiColors::SeaGreen},              // SeaGreen, sea green
        {"STRID_PUBLIC_COLORPICKER_TIP1_SeaShell", UiColors::SeaShell},              // SeaShell, sea shell
        {"STRID_PUBLIC_COLORPICKER_TIP1_Sienna", UiColors::Sienna},                  // Sienna, sienna
        {"STRID_PUBLIC_COLORPICKER_TIP1_Silver", UiColors::Silver},                  // Silver, silver
        {"STRID_PUBLIC_COLORPICKER_TIP1_SkyBlue", UiColors::SkyBlue},                // SkyBlue, sky blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_SlateBlue", UiColors::SlateBlue},            // SlateBlue, slate blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_SlateGray", UiColors::SlateGray},            // SlateGray, slate gray
        {"STRID_PUBLIC_COLORPICKER_TIP1_Snow", UiColors::Snow},                      // Snow, snow
        {"STRID_PUBLIC_COLORPICKER_TIP1_SpringGreen", UiColors::SpringGreen},        // SpringGreen, spring green
        {"STRID_PUBLIC_COLORPICKER_TIP1_SteelBlue", UiColors::SteelBlue},            // SteelBlue, steel blue
        {"STRID_PUBLIC_COLORPICKER_TIP1_Tan", UiColors::Tan},                        // Tan, tan
        {"STRID_PUBLIC_COLORPICKER_TIP1_Teal", UiColors::Teal},                      // Teal, cyan
        {"STRID_PUBLIC_COLORPICKER_TIP1_Thistle", UiColors::Thistle},                // Thistle, thistle, a shade of purple
        {"STRID_PUBLIC_COLORPICKER_TIP1_Tomato", UiColors::Tomato},                  // Tomato, tomato
        {"STRID_PUBLIC_COLORPICKER_TIP1_Transparent", UiColors::Transparent},        // Transparent, transparent
        {"STRID_PUBLIC_COLORPICKER_TIP1_Turquoise", UiColors::Turquoise},            // Turquoise, turquoise
        {"STRID_PUBLIC_COLORPICKER_TIP1_Violet", UiColors::Violet},                  // Violet, violet
        {"STRID_PUBLIC_COLORPICKER_TIP1_Wheat", UiColors::Wheat},                    // Wheat, wheat, light yellow
        {"STRID_PUBLIC_COLORPICKER_TIP1_White", UiColors::White},                    // White, white
        {"STRID_PUBLIC_COLORPICKER_TIP1_WhiteSmoke", UiColors::WhiteSmoke},          // WhiteSmoke, white smoke
        {"STRID_PUBLIC_COLORPICKER_TIP1_Yellow", UiColors::Yellow},                  // Yellow, yellow
        {"STRID_PUBLIC_COLORPICKER_TIP1_YellowGreen", UiColors::YellowGreen}         // YellowGreen, yellow green
    };
}

void ColorPickerRegularProvider::GetBasicColors(std::vector<std::pair<std::string, int32_t>>& uiColors)
{
    uiColors = {
        {"STRID_PUBLIC_COLORPICKER_TIP2_ROSE_RED",0xFFF08784},          // rose red
        {"STRID_PUBLIC_COLORPICKER_TIP2_ROSE_RED",0xFFEB3324},          // rose red
        {"STRID_PUBLIC_COLORPICKER_TIP2_BROWN",0xFF774342},            // brown
        {"STRID_PUBLIC_COLORPICKER_TIP2_RED",0xFF8E403A},              // red
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_RED",0xFF3A0603},          // dark red
        {"STRID_PUBLIC_COLORPICKER_TIP2_SKY_BLUE",0xFF9FFCFD},          // sky blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_SKY_BLUE",0xFF73FBFD},          // sky blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_BLUE",0xFF3282F6},              // blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_BLUE",0xFF0023F5},              // blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_BLUE",0xFF00129A},         // dark blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_BLUE",0xFF16417C},         // dark blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_BLUE",0xFF000C7B},         // dark blue

        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_YELLOW",0xFFFFFE91},      // light yellow
        {"STRID_PUBLIC_COLORPICKER_TIP2_YELLOW",0xFFFFFD55},            // yellow
        {"STRID_PUBLIC_COLORPICKER_TIP2_ORANGE",0xFFF09B59},            // orange
        {"STRID_PUBLIC_COLORPICKER_TIP2_ORANGE",0xFFF08650},            // orange
        {"STRID_PUBLIC_COLORPICKER_TIP2_BROWN",0xFF784315},             // brown
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_YELLOW",0xFF817F26},       // dark yellow
        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_BLUE",0xFF7E84F7},        // light blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_PURPLE",0xFF732BF5},            // purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_BLUE",0xFF3580BB},              // blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_BLUE",0xFF00023D},         // dark blue
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_PURPLE",0xFF58135E},       // dark purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_PURPLE",0xFF3A083E},       // dark purple

        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_GREEN",0xFFA1FB8E},       // light green
        {"STRID_PUBLIC_COLORPICKER_TIP2_GREEN",0xFFA1FA4F},             // green
        {"STRID_PUBLIC_COLORPICKER_TIP2_GREEN",0xFF75F94D},             // green
        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_GREEN",0xFF75FA61},       // light green
        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_GREEN",0xFF75FA8D},       // light green
        {"STRID_PUBLIC_COLORPICKER_TIP2_BROWN",0xFF818049},             // brown
        {"STRID_PUBLIC_COLORPICKER_TIP2_PINK",0xFFEF88BE},              // pink
        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_PURPLE",0xFFEE8AF8},      // light purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_PALE_PURPLE",0xFFEA3FF7},       // pale purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_PINK",0xFFEA3680},              // pink
        {"STRID_PUBLIC_COLORPICKER_TIP2_PALE_PURPLE",0xFF7F82BB},       // pale purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_MAGENTA",0xFF75163F},           // fuchsia

        {"STRID_PUBLIC_COLORPICKER_TIP2_PALE_GREEN",0xFF377D22},        // light green
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_GREEN",0xFF377E47},        // dark green
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_CYAN",0xFF367E7F},         // dark cyan
        {"STRID_PUBLIC_COLORPICKER_TIP2_CYAN",0xFF507F80},              // cyan
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_GREEN",0xFF183E0C},        // dark green
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_CYAN",0xFF173F3F},         // dark cyan
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_PURPLE",0xFF741B7C},       // dark purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_DARK_PURPLE",0xFF39107B},       // dark purple
        {"STRID_PUBLIC_COLORPICKER_TIP2_BLACK",0xFF000000},             // black
        {"STRID_PUBLIC_COLORPICKER_TIP2_GRAY",0xFF808080},              // gray
        {"STRID_PUBLIC_COLORPICKER_TIP2_LIGHT_GRAY",0xFFC0C0C0},        // light gray
        {"STRID_PUBLIC_COLORPICKER_TIP2_WHITE",0xFFFFFFFF}              // white
    };
}

}//namespace ui
