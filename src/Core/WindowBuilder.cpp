#include "dui/Core/WindowBuilder.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/Box.h"
#include "dui/Core/Control.h"
#include "dui/Core/ControlDragable.h"
#include "dui/Core/ControlMovable.h"
#include "dui/Core/ControlResizable.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Core/WindowAttributes.h"
#include "dui/Utils/LogUtil.h"

#include "dui/Control/TreeView.h"
#include "dui/Control/DirectoryTree.h"
#include "dui/Control/Combo.h"
#include "dui/Control/ComboButton.h"
#include "dui/Control/FilterCombo.h"
#include "dui/Control/CheckCombo.h"
#include "dui/Control/Slider.h"
#include "dui/Control/RangeSlider.h"
#include "dui/Control/Progress.h"
#include "dui/Control/CircleProgress.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/RichEdit2.h"
#include "dui/Control/SpinBox.h"
#include "dui/Control/SearchBox.h"
#include "dui/Control/UrlBar.h"
#include "dui/Control/Switch.h"
#include "dui/Control/Option.h"
#include "dui/Control/RadioButton.h"
#include "dui/Control/Badge.h"
#include "dui/Control/Avatar.h"
#include "dui/Control/TagInput.h"
#include "dui/Control/AutoComplete.h"
#include "dui/Control/Mask.h"
#include "dui/Control/RichText.h"
#include "dui/Control/DateTime.h"
#include "dui/Control/Calendar.h"
#include "dui/Control/CalendarFlyout.h"
#include "dui/Control/NavigationView.h"
#include "dui/Control/Chart.h"
#include "dui/Control/Marquee.h"
#include "dui/Control/Timeline.h"
#include "dui/Control/ChatMessageList.h"
#include "dui/Control/Stepper.h"
#include "dui/Control/Rating.h"
#include "dui/Control/Carousel.h"
#include "dui/Control/Pagination.h"

#include <algorithm>
#include "dui/Control/Breadcrumb.h"
#include "dui/Control/CascadingSelect.h"
#include "dui/Control/Popover.h"
#include "dui/Control/Popconfirm.h"
#include "dui/Control/TreeGrid.h"
#include "dui/Control/Split.h"
#include "dui/Control/GroupBox.h"
#include "dui/Control/StatusBar.h"
#include "dui/Control/ToolBar.h"

#include "dui/Control/ColorControl.h"
#include "dui/Control/ColorSlider.h"
#include "dui/Control/ColorPickerRegular.h"
#include "dui/Control/ColorPickerStandard.h"
#include "dui/Control/ColorPickerStandardGray.h"
#include "dui/Control/ColorPickerCustom.h"
#include "dui/Control/Line.h"
#include "dui/Control/IPAddress.h"
#include "dui/Control/HotKey.h"
#include "dui/Control/HyperLink.h"
#include "dui/Control/ListCtrl.h"
#include "dui/Control/PropertyGrid.h"
#include "dui/Control/TabCtrl.h"
#include "dui/Control/IconControl.h"
#include "dui/Control/BitmapControl.h"
#include "dui/Control/AddressBar.h"
#include "dui/Control/MenuListBox.h"
#include "dui/Control/MenuBar.h"
#include "dui/Control/ChildWindow.h"

#include "dui/Box/HBox.h"
#include "dui/Box/VBox.h"
#include "dui/Box/XmlBox.h"
#include "dui/Box/TabBox.h"
#include "dui/Box/GridBox.h"
#include "dui/Box/TileBox.h"
#include "dui/Box/ScrollBox.h"
#include "dui/Box/ListBox.h"
#include "dui/Box/VirtualListBox.h"
#include "dui/Box/Panel.h"

#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/LogUtil.h"

#include "third_party/xml/pugixml.hpp"

namespace ui
{

namespace
{
    /** Computes the line and column numbers corresponding to a byte offset in XML data (line and column both start at 1)
    * @param [in] data XML data (UTF-8 or UTF-16 encoded)
    * @param [in] dataSize Size of the XML data in bytes
    * @param [in] offsetBytes Byte offset of the parse failure position
    * @param [out] nLine Line number
    * @param [out] nColumn Column number
    */
    template<typename CharType>
    void CalcXmlParseErrorPosition(const CharType* data, size_t dataSize, size_t offsetBytes, uint32_t& nLine, uint32_t& nColumn)
    {
        nLine = 1;
        nColumn = 1;
        if ((data == nullptr) || (dataSize == 0)) {
            return;
        }
        const size_t charCount = dataSize / sizeof(CharType);
        size_t nIndex = offsetBytes / sizeof(CharType);
        if (nIndex > charCount) {
            nIndex = charCount;
        }
        for (size_t i = 0; i < nIndex; ++i) {
            const CharType ch = data[i];
            if (ch == static_cast<CharType>('\n')) {
                ++nLine;
                nColumn = 1;
            }
            else if (ch == static_cast<CharType>('\r')) {
                // The '\r' in a (\r\n) line break is not counted separately
            }
            else if constexpr (sizeof(CharType) == 1) {
                if ((static_cast<unsigned char>(ch) & 0xC0) == 0x80) {
                    // Continuation bytes in UTF-8 encoding are not counted separately
                    continue;
                }
                ++nColumn;
            }
            else {
                ++nColumn;
            }
        }
    }

    /** Generates an error message for an XML parse failure (including file path, line number, column number, and failure reason)
    */
    std::string MakeXmlParseError(const FilePath& xmlFilePath, const pugi::xml_parse_result& result, uint32_t nLine, uint32_t nColumn)
    {
        const std::string strDescription = StringConvert::UTF8ToT(std::string(result.description()));
        return StringUtil::Printf(("XML parse failed: %s, line %u, column %u: %s"),
                                  xmlFilePath.ToString().c_str(), nLine, nColumn, strDescription.c_str());
    }
}


WindowBuilder::WindowBuilder()
{
    m_xml = std::make_unique<pugi::xml_document>();
}

WindowBuilder::~WindowBuilder()
{
    m_xml.reset();
}

std::unique_ptr<Control> WindowBuilder::CreateControlByClass(const std::string& strControlClass, Window* pWindow)
{
    typedef std::function<std::unique_ptr<Control> (Window* pWindow)> CreateControlFunction;
    static std::map<std::string, CreateControlFunction> createControlMap =
    {
        {DUI_CTR_BOX,  [](Window* pWindow) { return std::make_unique<Box>(pWindow); }},
        {DUI_CTR_HBOX, [](Window* pWindow) { return std::make_unique<HBox>(pWindow); }},
        {DUI_CTR_VBOX, [](Window* pWindow) { return std::make_unique<VBox>(pWindow); }},
        {DUI_CTR_HFLOWBOX, [](Window* pWindow) { return std::make_unique<HFlowBox>(pWindow); }},
        {DUI_CTR_VFLOWBOX, [](Window* pWindow) { return std::make_unique<VFlowBox>(pWindow); }},
        {DUI_CTR_XMLBOX,  [](Window* pWindow) { return std::make_unique<XmlBox>(pWindow); }},
        {DUI_CTR_VTILE_BOX, [](Window* pWindow) { return std::make_unique<VTileBox>(pWindow); }},
        {DUI_CTR_HTILE_BOX, [](Window* pWindow) { return std::make_unique<HTileBox>(pWindow); }},
        {DUI_CTR_TABBOX, [](Window* pWindow) { return std::make_unique<TabBox>(pWindow); }},
        {DUI_CTR_GRIDBOX, [](Window* pWindow) { return std::make_unique<GridBox>(pWindow); }},
        {DUI_CTR_GRID_SCROLLBOX, [](Window* pWindow) { return std::make_unique<GridScrollBox>(pWindow); }},

        {DUI_CTR_SCROLLBOX, [](Window* pWindow) { return std::make_unique<ScrollBox>(pWindow); }},
        {DUI_CTR_HSCROLLBOX, [](Window* pWindow) { return std::make_unique<HScrollBox>(pWindow); }},
        {DUI_CTR_VSCROLLBOX, [](Window* pWindow) { return std::make_unique<VScrollBox>(pWindow); }},
        {DUI_CTR_HFLOW_SCROLLBOX, [](Window* pWindow) { return std::make_unique<HFlowScrollBox>(pWindow); }},
        {DUI_CTR_VFLOW_SCROLLBOX, [](Window* pWindow) { return std::make_unique<VFlowScrollBox>(pWindow); }},
        {DUI_CTR_HTILE_SCROLLBOX, [](Window* pWindow) { return std::make_unique<HTileScrollBox>(pWindow); }},
        {DUI_CTR_VTILE_SCROLLBOX, [](Window* pWindow) { return std::make_unique<VTileScrollBox>(pWindow); }},

        {DUI_CTR_LISTBOX_ITEM, [](Window* pWindow) { return std::make_unique<ListBoxItem>(pWindow); }},
        {DUI_CTR_LISTBOX_ITEM_HBOX, [](Window* pWindow) { return std::make_unique<ListBoxItemH>(pWindow); }},
        {DUI_CTR_LISTBOX_ITEM_VBOX, [](Window* pWindow) { return std::make_unique<ListBoxItemV>(pWindow); }},
        {DUI_CTR_HLISTBOX, [](Window* pWindow) { return std::make_unique<HListBox>(pWindow); }},
        {DUI_CTR_VLISTBOX, [](Window* pWindow) { return std::make_unique<VListBox>(pWindow); }},
        {DUI_CTR_HTILE_LISTBOX, [](Window* pWindow) { return std::make_unique<HTileListBox>(pWindow); }},
        {DUI_CTR_VTILE_LISTBOX, [](Window* pWindow) { return std::make_unique<VTileListBox>(pWindow); }},
        {DUI_CTR_LISTCTRL, [](Window* pWindow) { return std::make_unique<ListCtrl>(pWindow); }},
        {DUI_CTR_PROPERTY_GRID, [](Window* pWindow) { return std::make_unique<PropertyGrid>(pWindow); }},

        {DUI_CTR_VIRTUAL_HTILE_LISTBOX, [](Window* pWindow) { return std::make_unique<VirtualHTileListBox>(pWindow); }},
        {DUI_CTR_VIRTUAL_VTILE_LISTBOX, [](Window* pWindow) { return std::make_unique<VirtualVTileListBox>(pWindow); }},
        {DUI_CTR_VIRTUAL_VLISTBOX, [](Window* pWindow) { return std::make_unique<VirtualVListBox>(pWindow); }},
        {DUI_CTR_VIRTUAL_HLISTBOX, [](Window* pWindow) { return std::make_unique<VirtualHListBox>(pWindow); }},

        {DUI_CTR_CONTROL, [](Window* pWindow) { return std::make_unique<Control>(pWindow); }},
        {DUI_CTR_CONTROL_DRAGABLE, [](Window* pWindow) { return std::make_unique<ControlDragable>(pWindow); }},
        {DUI_CTR_CONTROL_MOVABLE, [](Window* pWindow) { return std::make_unique<ControlMovable>(pWindow); }},
        {DUI_CTR_CONTROL_RESIZABLE, [](Window* pWindow) { return std::make_unique<ControlResizable>(pWindow); }},
        {DUI_CTR_SCROLLBAR, [](Window* pWindow) { return std::make_unique<ScrollBar>(pWindow); }},
        {DUI_CTR_LABEL, [](Window* pWindow) { return std::make_unique<Label>(pWindow); }},
        {DUI_CTR_LABELBOX, [](Window* pWindow) { return std::make_unique<LabelBox>(pWindow); }},
        {DUI_CTR_LABELHBOX, [](Window* pWindow) { return std::make_unique<LabelHBox>(pWindow); } },
        {DUI_CTR_LABELVBOX, [](Window* pWindow) { return std::make_unique<LabelVBox>(pWindow); }},
        {DUI_CTR_BUTTON, [](Window* pWindow) { return std::make_unique<Button>(pWindow); }},
        {DUI_CTR_BUTTONBOX, [](Window* pWindow) { return std::make_unique<ButtonBox>(pWindow); }},
        {DUI_CTR_BUTTONHBOX, [](Window* pWindow) { return std::make_unique<ButtonHBox>(pWindow); }},
        {DUI_CTR_BUTTONVBOX, [](Window* pWindow) { return std::make_unique<ButtonVBox>(pWindow); }},
        {DUI_CTR_OPTION, [](Window* pWindow) { return std::make_unique<Option>(pWindow); }},
        {DUI_CTR_OPTIONBOX, [](Window* pWindow) { return std::make_unique<OptionBox>(pWindow); }},
        {DUI_CTR_OPTIONHBOX, [](Window* pWindow) { return std::make_unique<OptionHBox>(pWindow); }},
        {DUI_CTR_OPTIONVBOX, [](Window* pWindow) { return std::make_unique<OptionVBox>(pWindow); }},
        {DUI_CTR_RADIOBUTTON, [](Window* pWindow) { return std::make_unique<RadioButton>(pWindow); }},
        {DUI_CTR_RADIOBUTTONBOX, [](Window* pWindow) { return std::make_unique<RadioButtonBox>(pWindow); }},
        {DUI_CTR_RADIOBUTTONHBOX, [](Window* pWindow) { return std::make_unique<RadioButtonHBox>(pWindow); }},
        {DUI_CTR_RADIOBUTTONVBOX, [](Window* pWindow) { return std::make_unique<RadioButtonVBox>(pWindow); }},
        {DUI_CTR_CHECKBOX, [](Window* pWindow) { return std::make_unique<CheckBox>(pWindow); }},
        {DUI_CTR_CHECKBOXBOX, [](Window* pWindow) { return std::make_unique<CheckBoxBox>(pWindow); }},
        {DUI_CTR_CHECKBOXHBOX, [](Window* pWindow) { return std::make_unique<CheckBoxHBox>(pWindow); }},
        {DUI_CTR_CHECKBOXVBOX, [](Window* pWindow) { return std::make_unique<CheckBoxVBox>(pWindow); }},
        {DUI_CTR_TREEVIEW, [](Window* pWindow) { return std::make_unique<TreeView>(pWindow); }},
        {DUI_CTR_DIRECTORY_TREE, [](Window* pWindow) { return std::make_unique<DirectoryTree>(pWindow); }},
        {DUI_CTR_TREENODE, [](Window* pWindow) { return std::make_unique<TreeNode>(pWindow); }},
        {DUI_CTR_COMBO, [](Window* pWindow) { return std::make_unique<Combo>(pWindow); }},
        {DUI_CTR_COMBO_BUTTON, [](Window* pWindow) { return std::make_unique<ComboButton>(pWindow); }},
        {DUI_CTR_FILTER_COMBO, [](Window* pWindow) { return std::make_unique<FilterCombo>(pWindow); }},
        {DUI_CTR_CHECK_COMBO, [](Window* pWindow) { return std::make_unique<CheckCombo>(pWindow); }},
        {DUI_CTR_SLIDER, [](Window* pWindow) { return std::make_unique<Slider>(pWindow); }},
        {DUI_CTR_RANGE_SLIDER, [](Window* pWindow) { return std::make_unique<RangeSlider>(pWindow); }},
        {DUI_CTR_PROGRESS, [](Window* pWindow) { return std::make_unique<Progress>(pWindow); }},
        {DUI_CTR_CIRCLEPROGRESS, [](Window* pWindow) { return std::make_unique<CircleProgress>(pWindow); }},
        {DUI_CTR_RICHTEXT, [](Window* pWindow) { return std::make_unique<RichText>(pWindow); }},
        {DUI_CTR_RICHTEXT_BOX, [](Window* pWindow) { return std::make_unique<RichTextBox>(pWindow); }},
        {DUI_CTR_RICHTEXT_HBOX, [](Window* pWindow) { return std::make_unique<RichTextHBox>(pWindow); }},
        {DUI_CTR_RICHTEXT_VBOX, [](Window* pWindow) { return std::make_unique<RichTextVBox>(pWindow); }},
        {DUI_CTR_RICHEDIT, [](Window* pWindow) { return std::make_unique<RichEdit>(pWindow); }},
        {DUI_CTR_RICHEDIT2, [](Window* pWindow) { return std::make_unique<RichEdit2>(pWindow); }},
        {DUI_CTR_SPIN_BOX, [](Window* pWindow) { return std::make_unique<SpinBox>(pWindow); }},
        {DUI_CTR_SEARCH_BOX, [](Window* pWindow) { return std::make_unique<SearchBox>(pWindow); }},
        {DUI_CTR_URL_BAR, [](Window* pWindow) { return std::make_unique<UrlBar>(pWindow); }},
        {DUI_CTR_SWITCH, [](Window* pWindow) { return std::make_unique<Switch>(pWindow); }},
        {DUI_CTR_BADGE, [](Window* pWindow) { return std::make_unique<Badge>(pWindow); }},
        {DUI_CTR_AVATAR, [](Window* pWindow) { return std::make_unique<Avatar>(pWindow); }},
        {DUI_CTR_TAG_INPUT, [](Window* pWindow) { return std::make_unique<TagInput>(pWindow); }},
        {DUI_CTR_AUTO_COMPLETE, [](Window* pWindow) { return std::make_unique<AutoComplete>(pWindow); }},
        {DUI_CTR_MASK, [](Window* pWindow) { return std::make_unique<Mask>(pWindow); }},
        {DUI_CTR_DATETIME, [](Window* pWindow) { return std::make_unique<DateTime>(pWindow); }},
        {DUI_CTR_CALENDAR, [](Window* pWindow) { return std::make_unique<Calendar>(pWindow); }},
        {DUI_CTR_NAVIGATIONVIEW, [](Window* pWindow) { return std::make_unique<NavigationView>(pWindow); }},
        {DUI_CTR_NAVIGATION_VIEW_ITEM, [](Window* pWindow) { return std::make_unique<NavigationViewItem>(pWindow); }},
        {DUI_CTR_CHART, [](Window* pWindow) { return std::make_unique<Chart>(pWindow); }},
        {DUI_CTR_MARQUEE, [](Window* pWindow) { return std::make_unique<Marquee>(pWindow); }},
        {DUI_CTR_TIMELINE, [](Window* pWindow) { return std::make_unique<Timeline>(pWindow); }},
        {DUI_CTR_CHATMESSAGELIST, [](Window* pWindow) { return std::make_unique<ChatMessageList>(pWindow); }},
        {DUI_CTR_STEPPER, [](Window* pWindow) { return std::make_unique<Stepper>(pWindow); }},
        {DUI_CTR_RATING, [](Window* pWindow) { return std::make_unique<Rating>(pWindow); }},
        {DUI_CTR_CAROUSEL, [](Window* pWindow) { return std::make_unique<Carousel>(pWindow); }},
        {DUI_CTR_PAGINATION, [](Window* pWindow) { return std::make_unique<Pagination>(pWindow); }},
        {DUI_CTR_BREADCRUMB, [](Window* pWindow) { return std::make_unique<Breadcrumb>(pWindow); }},
        {DUI_CTR_CASCADING_SELECT, [](Window* pWindow) { return std::make_unique<CascadingSelect>(pWindow); }},
        {DUI_CTR_POPOVER, [](Window* pWindow) { return std::make_unique<Popover>(pWindow); }},
        {DUI_CTR_POPCONFIRM, [](Window* pWindow) { return std::make_unique<Popconfirm>(pWindow); }},
        {DUI_CTR_TREE_GRID, [](Window* pWindow) { return std::make_unique<TreeGrid>(pWindow); }},
        {DUI_CTR_COLOR_CONTROL, [](Window* pWindow) { return std::make_unique<ColorControl>(pWindow); }},
        {DUI_CTR_COLOR_SLIDER, [](Window* pWindow) { return std::make_unique<ColorSlider>(pWindow); }},
        {DUI_CTR_COLOR_PICKER_REGULAR, [](Window* pWindow) { return std::make_unique<ColorPickerRegular>(pWindow); }},
        {DUI_CTR_COLOR_PICKER_STANDARD, [](Window* pWindow) { return std::make_unique<ColorPickerStandard>(pWindow); }},
        {DUI_CTR_COLOR_PICKER_STANDARD_GRAY, [](Window* pWindow) { return std::make_unique<ColorPickerStandardGray>(pWindow); }},
        {DUI_CTR_COLOR_PICKER_CUSTOM, [](Window* pWindow) { return std::make_unique<ColorPickerCustom>(pWindow); }},
        {DUI_CTR_LINE, [](Window* pWindow) { return std::make_unique<Line>(pWindow); }},
        {DUI_CTR_IPADDRESS, [](Window* pWindow) { return std::make_unique<IPAddress>(pWindow); }},
        {DUI_CTR_HOTKEY, [](Window* pWindow) { return std::make_unique<HotKey>(pWindow); }},
        {DUI_CTR_HYPER_LINK, [](Window* pWindow) { return std::make_unique<HyperLink>(pWindow); }},
        {DUI_CTR_TAB_CTRL, [](Window* pWindow) { return std::make_unique<TabCtrl>(pWindow); }},
        {DUI_CTR_TAB_CTRL_ITEM, [](Window* pWindow) { return std::make_unique<TabCtrlItem>(pWindow); }},
        {DUI_CTR_ICON_CONTROL, [](Window* pWindow) { return std::make_unique<IconControl>(pWindow); }},
        {DUI_CTR_BITMAP_CONTROL, [](Window* pWindow) { return std::make_unique<BitmapControl>(pWindow); }},
        {DUI_CTR_ADDRESS_BAR, [](Window* pWindow) { return std::make_unique<AddressBar>(pWindow); }},
        {DUI_CTR_MENU_BAR, [](Window* pWindow) { return std::make_unique<MenuBar>(pWindow); }},
        {DUI_CTR_STATUS_BAR, [](Window* pWindow) { return std::make_unique<StatusBar>(pWindow); }},
        {DUI_CTR_TOOL_BAR, [](Window* pWindow) { return std::make_unique<ToolBar>(pWindow); }},
        {DUI_CTR_CHILD_WINDOW, [](Window* pWindow) { return std::make_unique<ChildWindow>(pWindow); }},

        {DUI_CTR_SPLIT, [](Window* pWindow) { return std::make_unique<Split>(pWindow); }},
        {DUI_CTR_SPLITBOX, [](Window* pWindow) { return std::make_unique<SplitBox>(pWindow); }},
        {DUI_CTR_GROUP_BOX, [](Window* pWindow) { return std::make_unique<GroupBox>(pWindow); }},
        {DUI_CTR_GROUP_HBOX, [](Window* pWindow) { return std::make_unique<GroupHBox>(pWindow); }},
        {DUI_CTR_GROUP_VBOX, [](Window* pWindow) { return std::make_unique<GroupVBox>(pWindow); }},

        {DUI_CTR_PANEL, [](Window* pWindow) { return std::make_unique<Panel>(pWindow); }},
        {DUI_CTR_PANEL_HBOX, [](Window* pWindow) { return std::make_unique<PanelHBox>(pWindow); }},
        {DUI_CTR_PANEL_VBOX, [](Window* pWindow) { return std::make_unique<PanelVBox>(pWindow); }},

        {DUI_CTR_BOX_DRAGABLE, [](Window* pWindow) { return std::make_unique<BoxDragable>(pWindow); }},
        {DUI_CTR_HBOX_DRAGABLE, [](Window* pWindow) { return std::make_unique<HBoxDragable>(pWindow); }},
        {DUI_CTR_VBOX_DRAGABLE, [](Window* pWindow) { return std::make_unique<VBoxDragable>(pWindow); }},

        {DUI_CTR_BOX_MOVABLE, [](Window* pWindow) { return std::make_unique<BoxMovable>(pWindow); }},
        {DUI_CTR_HBOX_MOVABLE, [](Window* pWindow) { return std::make_unique<HBoxMovable>(pWindow); }},
        {DUI_CTR_VBOX_MOVABLE, [](Window* pWindow) { return std::make_unique<VBoxMovable>(pWindow); }},

        {DUI_CTR_BOX_RESIZABLE, [](Window* pWindow) { return std::make_unique<BoxResizable>(pWindow); }},
        {DUI_CTR_HBOX_RESIZABLE, [](Window* pWindow) { return std::make_unique<HBoxResizable>(pWindow); }},
        {DUI_CTR_VBOX_RESIZABLE, [](Window* pWindow) { return std::make_unique<VBoxResizable>(pWindow); }},
    };
    std::unique_ptr<Control> pControl;
    auto iter = createControlMap.find(strControlClass);
    if (iter != createControlMap.end()) {
        pControl = iter->second(pWindow);
    }
    return pControl;
}

bool WindowBuilder::ParseXmlData(const std::string& xmlFileData, const FilePath& xmlFilePath)
{
    m_lastError.clear();
    ASSERT(!xmlFileData.empty() && ("xmlFileData is empty!"));
    if (xmlFileData.empty()) {
        m_lastError = StringUtil::Printf(("XML data is empty, file: %s"), xmlFilePath.ToString().c_str());
        LogUtil::OutputLine(m_lastError, false);
        return false;
    }
    bool isLoaded = false;
    // A string starting with < is treated as an XML string; otherwise it is treated as an XML file
    // If a zip archive is used, it is read from memory
    if (xmlFileData.front() == ('<')) {
#ifdef DUI_UNICODE
        // Automatically adapt to the wchar_t encoding: UTF-16 on Windows, UTF-32 on Linux/macOS
        pugi::xml_encoding encoding = pugi::xml_encoding::encoding_wchar;
#else
        pugi::xml_encoding encoding = pugi::xml_encoding::encoding_utf8;
#endif
        pugi::xml_parse_result result = m_xml->load_buffer(xmlFileData.c_str(),
                                                           xmlFileData.size() * sizeof(std::string::value_type),
                                                           pugi::parse_default, encoding);
        isLoaded = result.status == pugi::status_ok;
        if (!isLoaded) {
            uint32_t nLine = 1;
            uint32_t nColumn = 1;
            CalcXmlParseErrorPosition(xmlFileData.data(), xmlFileData.size() * sizeof(std::string::value_type),
                                      (size_t)result.offset, nLine, nColumn);
            m_lastError = MakeXmlParseError(xmlFilePath, result, nLine, nColumn);
            LogUtil::OutputLine(m_lastError, false);
        }
    }
    else {
        m_lastError = StringUtil::Printf(("XML data does not start with '<', file: %s"), xmlFilePath.ToString().c_str());
        LogUtil::OutputLine(m_lastError, false);
    }
    if (!isLoaded) {
        // A load failure is an expected parse error handled by the caller checking the return value; do not assert here
        // (otherwise Debug unit tests would be disturbed by assertion output, or even show a dialog)
        return false;
    }
    m_xmlFilePath = xmlFilePath;
    return true;
}

bool WindowBuilder::ParseXmlData(const std::vector<unsigned char>& xmlFileData, const FilePath& xmlFilePath)
{
    m_lastError.clear();
    ASSERT(!xmlFileData.empty() && ("xmlFileData is empty!"));
    if (xmlFileData.empty()) {
        m_lastError = StringUtil::Printf(("XML data is empty, file: %s"), xmlFilePath.ToString().c_str());
        LogUtil::OutputLine(m_lastError, false);
        return false;
    }
    pugi::xml_encoding encoding = pugi::xml_encoding::encoding_auto;
    pugi::xml_parse_result result = m_xml->load_buffer(xmlFileData.data(),
                                                       xmlFileData.size(),
                                                       pugi::parse_default, encoding);
    bool isLoaded = result.status == pugi::status_ok;
    if (!isLoaded) {
        uint32_t nLine = 1;
        uint32_t nColumn = 1;
        CalcXmlParseErrorPosition(xmlFileData.data(), xmlFileData.size(), (size_t)result.offset, nLine, nColumn);
        m_lastError = MakeXmlParseError(xmlFilePath, result, nLine, nColumn);
        LogUtil::OutputLine(m_lastError, false);
        ASSERT(!("WindowBuilder::ParseXmlData load xmlFileData failed!"));
        return false;
    }
    m_xmlFilePath = xmlFilePath;
    return true;
}

bool WindowBuilder::ParseXmlFile(const FilePath& xmlFilePath, const FilePath& windowResPath)
{
    m_lastError.clear();
    ASSERT(!xmlFilePath.IsEmpty() && ("xmlFilePath is empty!"));
    if (xmlFilePath.IsEmpty()) {
        m_lastError = ("XML file path is empty");
        LogUtil::OutputLine(m_lastError, false);
        return false;
    }

    bool isLoaded = false;
    //Overlay theme roots to search in order: the active theme root, then the default theme root
    std::vector<FilePath> resRoots;
    resRoots.push_back(GlobalManager::Instance().GetResourcePath());
    const FilePath themeDefaultPath = GlobalManager::Instance().GetThemeDefaultPath();
    if (!themeDefaultPath.IsEmpty() && themeDefaultPath != resRoots[0]) {
        resRoots.push_back(themeDefaultPath);
    }
    if (GlobalManager::Instance().MemoryResources().IsOpen()) {
        std::vector<unsigned char> fileData;
        for (const FilePath& root : resRoots) {
            FilePath sFile = FilePathUtil::JoinFilePath(root, xmlFilePath);
            if (!windowResPath.IsEmpty() && !GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                //Searches in the window directory
                sFile = FilePathUtil::JoinFilePath(root, windowResPath);
                sFile = FilePathUtil::JoinFilePath(sFile, xmlFilePath);
            }
            if (!GlobalManager::Instance().MemoryResources().IsDataExist(sFile) &&
                GlobalManager::Instance().MemoryResources().IsDataExist(xmlFilePath)) {
                //ThemeManager passes a path already relative to the resource root.
                sFile = xmlFilePath;
            }
            if (GlobalManager::Instance().MemoryResources().GetData(sFile, fileData)) {
                pugi::xml_parse_result result = m_xml->load_buffer(fileData.data(), fileData.size());
                if (result.status != pugi::status_ok) {
                    uint32_t nLine = 1;
                    uint32_t nColumn = 1;
                    CalcXmlParseErrorPosition(fileData.data(), fileData.size(), (size_t)result.offset, nLine, nColumn);
                    m_lastError = MakeXmlParseError(sFile, result, nLine, nColumn);
                    LogUtil::OutputLine(m_lastError, false);
                    return false;
                }
                isLoaded = true;
                break;
            }
        }
    }
    else {
        FilePath xmlFileFullPath;
        if (xmlFilePath.IsRelativePath()) {
            for (const FilePath& root : resRoots) {
                xmlFileFullPath = FilePathUtil::JoinFilePath(root, xmlFilePath);
                if (!windowResPath.IsEmpty() && !xmlFileFullPath.IsExistsFile()) {
                    //Look it up in the window directory
                    xmlFileFullPath = FilePathUtil::JoinFilePath(root, windowResPath);
                    xmlFileFullPath = FilePathUtil::JoinFilePath(xmlFileFullPath, xmlFilePath);
                }
                if (xmlFileFullPath.IsExistsFile()) {
                    break;
                }
            }
        }
        else {
            xmlFileFullPath = xmlFilePath;
        }
        pugi::xml_parse_result result = m_xml->load_file(xmlFileFullPath.NativePathA().c_str());
        if (result.status != pugi::status_ok) {
            uint32_t nLine = 1;
            uint32_t nColumn = 1;
            std::vector<uint8_t> fileData;
            if (FileUtil::ReadFileData(xmlFileFullPath, fileData) && !fileData.empty()) {
                CalcXmlParseErrorPosition(fileData.data(), fileData.size(), (size_t)result.offset, nLine, nColumn);
            }
            m_lastError = MakeXmlParseError(xmlFileFullPath, result, nLine, nColumn);
            LogUtil::OutputLine(m_lastError, false);
            return false;
        }
        isLoaded = true;
    }
    if (!isLoaded) {
        m_lastError = StringUtil::Printf(("XML file not found: %s, windowResPath: %s"),
                                         xmlFilePath.ToString().c_str(), windowResPath.ToString().c_str());
        LogUtil::OutputLine(m_lastError, false);
        return false;
    }
    m_xmlFilePath = xmlFilePath;
    return true;
}

bool WindowBuilder::IsXmlFileExists(const FilePath& xmlFilePath, const FilePath& windowResPath) const
{
    if (xmlFilePath.IsEmpty()) {
        return false;
    }
    std::vector<FilePath> resRoots;
    resRoots.push_back(GlobalManager::Instance().GetResourcePath());
    const FilePath themeDefaultPath = GlobalManager::Instance().GetThemeDefaultPath();
    if (!themeDefaultPath.IsEmpty() && themeDefaultPath != resRoots[0]) {
        resRoots.push_back(themeDefaultPath);
    }

    if (GlobalManager::Instance().MemoryResources().IsOpen()) {
        if (GlobalManager::Instance().MemoryResources().IsDataExist(xmlFilePath)) {
            return true;
        }
        for (const FilePath& root : resRoots) {
            FilePath sFile = FilePathUtil::JoinFilePath(root, xmlFilePath);
            if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                return true;
            }
            if (!windowResPath.IsEmpty()) {
                sFile = FilePathUtil::JoinFilePath(root, windowResPath);
                sFile = FilePathUtil::JoinFilePath(sFile, xmlFilePath);
                if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                    return true;
                }
            }
        }
        return false;
    }
    if (xmlFilePath.IsAbsolutePath()) {
        return xmlFilePath.IsExistsFile();
    }
    for (const FilePath& root : resRoots) {
        FilePath filePath = FilePathUtil::JoinFilePath(root, xmlFilePath);
        if (filePath.IsExistsFile()) {
            return true;
        }
        if (!windowResPath.IsEmpty()) {
            filePath = FilePathUtil::JoinFilePath(root, windowResPath);
            filePath = FilePathUtil::JoinFilePath(filePath, xmlFilePath);
            if (filePath.IsExistsFile()) {
                return true;
            }
        }
    }
    return false;
}

const std::string& WindowBuilder::GetLastError() const
{
    return m_lastError;
}


std::string WindowBuilder::ReadXmlFileData(const FilePath& xmlFilePath, const FilePath& windowResPath) const
{
    ASSERT(!xmlFilePath.IsEmpty() && ("xmlFilePath is empty!"));
    if (xmlFilePath.IsEmpty()) {
        return std::string();
    }

    std::string xmlFileString;
    FilePath xmlFileFullPath;
    std::vector<uint8_t> xmlFileData;
    const ThemeManager& themeMgr = GlobalManager::Instance().Theme();
    if (themeMgr.GetResFile(xmlFilePath, windowResPath, xmlFileFullPath, xmlFileData)) {
        if (xmlFileData.empty() && !xmlFileFullPath.IsEmpty()) {
            FileUtil::ReadFileData(xmlFileFullPath, xmlFileData);

        }
        if (!xmlFileData.empty()) {
            xmlFileString = std::string((const char*)xmlFileData.data(), xmlFileData.size());
        }
    }
    return xmlFileString;
}

namespace
{
    OwnedCreateControlCallback MakeOwnedControlCallback(CreateControlCallback pCallback)
    {
        if (pCallback == nullptr) {
            return OwnedCreateControlCallback();
        }
        return [pCallback = std::move(pCallback)](const std::string& strClass) -> std::unique_ptr<Control> {
            return std::unique_ptr<Control>(pCallback(strClass));
        };
    }
}

Control* WindowBuilder::CreateControls(Window* pWindow, CreateControlCallback pCallback, Box* pParent, Box* pUserDefinedBox)
{
    return CreateControlsImpl(pWindow, MakeOwnedControlCallback(std::move(pCallback)), pParent, pUserDefinedBox, nullptr);
}

std::unique_ptr<Control> WindowBuilder::CreateControlsOwned(Window* pWindow, CreateControlCallback pCallback)
{
    return CreateControlsOwned(pWindow, MakeOwnedControlCallback(std::move(pCallback)));
}

std::unique_ptr<Control> WindowBuilder::CreateControlsOwned(Window* pWindow, OwnedCreateControlCallback pCallback)
{
    std::unique_ptr<Control> pOwnedControl;
    CreateControlsImpl(pWindow, std::move(pCallback), nullptr, nullptr, &pOwnedControl);
    return pOwnedControl;
}

Control* WindowBuilder::CreateControlsImpl(Window* pWindow,
                                           OwnedCreateControlCallback pCallback,
                                           Box* pParent,
                                           Box* pUserDefinedBox,
                                           std::unique_ptr<Control>* pOwnedReturn)
{
    ASSERT((pOwnedReturn == nullptr) || ((pParent == nullptr) && (pUserDefinedBox == nullptr)));
    // Validate the window: it must exist, otherwise DPI scaling and other features fail and the UI layout becomes incorrect
    ASSERT(pWindow != nullptr);
    if (pWindow == nullptr) {
        return nullptr;
    }
    if ((pParent != nullptr) && (pParent->GetWindow() == nullptr)) {
        pParent->SetWindow(pWindow);
    }
    if ((pUserDefinedBox != nullptr) && (pUserDefinedBox->GetWindow() == nullptr)) {
        pUserDefinedBox->SetWindow(pWindow);
    }

    m_createControlCallback = std::move(pCallback);
    pugi::xml_node root = m_xml->root().first_child();
    ASSERT(!root.empty());
    if (root.empty()) {
        return nullptr;
    }

    if( pWindow != nullptr) {
        std::string strClass;
        std::string strName;
        std::string strValue;
        strClass = root.name();
        if( strClass == ("Window") ) {
            if (!pWindow->IsWindowAttributesApplied()) {
                // Window attributes are set only once, to avoid included XML files (Include tags) setting window attributes again and causing confusion
                ParseWindowAttributes(pWindow, root);
                pWindow->SetWindowAttributesApplied(true);
            }
            ParseWindowShareAttributes(pWindow, root);
        }
        else if( strClass == ("Global") ) {
            ParseGlobalAttributes(root);
        }
    }

    for (pugi::xml_node node : root.children()) {
        std::string strClass = node.name();
        if (IsIgnoreNodeName(strClass)) {
            // Ignore these attributes
        }
        else if ((strClass == ("Include")) && (StringUtil::StringCompare(root.name(), ("Global")) == 0)) {
            // Include nodes in global resources are already handled in ParseGlobalAttributes; skip them here
            continue;
        }
        else {
            if (pUserDefinedBox == nullptr) {
                return ParseXmlNodeChildren(root, pParent, pWindow, pOwnedReturn);
            }
            else {
                ParseXmlNodeChildren(node, pUserDefinedBox, pWindow);
                int i = 0;
                for (pugi::xml_attribute attr : node.attributes()) {
                    if (StringUtil::StringCompare(attr.name(), ("class")) == 0) {
                        // class must be the first attribute
                        ASSERT_UNUSED_VARIABLE(i == 0);
                    }
                    ++i;
                    pUserDefinedBox->SetAttribute(attr.name(), attr.value());
                }
                return pUserDefinedBox;
            }
        }
    }
    return nullptr;
}

namespace
{
    /** Outputs window configuration warnings (explanations of corrections for invalid attribute values or conflicting configuration) and clears the list afterward
    */
    void OutputWindowConfigWarnings(std::vector<std::string>& warnings)
    {
        for (const std::string& warning : warnings) {
            LogUtil::OutputLine(StringUtil::Printf(("WindowBuilder: %s"), warning.c_str()));
        }
        warnings.clear();
    }

    /** Builds the default configuration for the render backend (window's current configuration and global configuration, with the latter taking priority as defaults)
    */
    RenderBackendResolveParam MakeRenderBackendResolveParam(Window* pWindow)
    {
        RenderBackendResolveParam renderParam;
        if (pWindow != nullptr) {
            renderParam.m_defaultBackendType = pWindow->GetRenderBackendType();
            renderParam.m_nDefaultMsaaSampleCount = pWindow->GetRenderMsaaSampleCount();
            renderParam.m_bDefaultDisableVsync = pWindow->IsRenderDisableVsync();
        }
        const GlobalManager& globalManager = GlobalManager::Instance();
        if (globalManager.IsGlobalRenderBackendTypeEnabled()) {
            renderParam.m_defaultBackendType = globalManager.GetGlobalRenderBackendType();
            renderParam.m_nDefaultMsaaSampleCount = globalManager.GetGlobalMsaaSampleCount();
            renderParam.m_bDefaultDisableVsync = globalManager.IsGlobalDisableVsync();
        }
        return renderParam;
    }

    /** Builds platform parameters for shadow/layered-window resolution
    */
    ShadowResolveParam MakeShadowResolveParam(Window* pWindow, bool bLayeredWindow)
    {
        ShadowResolveParam param;
        if (pWindow != nullptr) {
            param.m_bSystemShadowSupported = pWindow->NativeWnd()->IsSystemShadowSupported();
        }
        param.m_bLayeredWindow = bLayeredWindow;
        return param;
    }
}

bool WindowBuilder::ParseWindowCreateAttributes(Window* pWindow, WindowCreateAttributes& createAttributes)
{
    // This function should be called before the window is created
    if (pWindow != nullptr) {
        ASSERT(!pWindow->IsWindow());
    }
    pugi::xml_node root = m_xml->root().first_child();
    ASSERT(!root.empty());
    if (root.empty()) {
        return false;
    }
    // The root node must be Window: otherwise treat the XML as invalid and return false (validated centrally by ParseWindowAttributeValues).
    // ASSERT cannot be used here; otherwise passing an invalid root node in Debug would show an assertion dialog and block unit tests.
    // Parse all window attributes in a single pass (attribute order does not affect the result)
    WindowAttributeValues values;
    if (!ParseWindowAttributeValues(root, values, nullptr)) {
        return false;
    }

    // Attributes that window creation depends on: map directly from the parse result
    createAttributes.m_bUseSystemCaption = values.m_bUseSystemCaption;
    createAttributes.m_bUseSystemCaptionDefined = values.m_bUseSystemCaptionDefined;

    createAttributes.m_rcSizeBox = values.m_rcSizeBox;
    createAttributes.m_bSizeBoxDefined = values.m_bSizeBoxDefined;

    createAttributes.m_rcCaption = values.m_rcCaption;
    createAttributes.m_bCaptionDefined = values.m_bCaptionDefined;

    // Unified Resolve before creation: use the same rules as after creation, to avoid inconsistent results between the two paths
    const RenderBackendResolveParam renderParam = MakeRenderBackendResolveParam(pWindow);
    std::vector<std::string> warnings = values.m_warnings;
    const ShadowResolveParam resolveParam = MakeShadowResolveParam(pWindow, false);
    const ResolvedWindowAttributes resolved = ResolveWindowAttributes(values, renderParam, resolveParam, &warnings);
    OutputWindowConfigWarnings(warnings);

    createAttributes.m_bShadowAttached = resolved.m_shadow.m_bShadowAttached;
    createAttributes.m_bShadowAttachedDefined = values.m_bShadowAttachedDefined;

    createAttributes.m_bIsLayeredWindow = resolved.m_layered.m_bIsLayeredWindow;
    createAttributes.m_bIsLayeredWindowDefined = resolved.m_layered.m_bIsLayeredWindowDefined;
    createAttributes.m_nLayeredWindowAlpha = (uint8_t)resolved.m_layered.m_nAlpha;
    createAttributes.m_bLayeredWindowAlphaDefined = resolved.m_layered.m_bAlphaDefined;
    createAttributes.m_nLayeredWindowOpacity = (uint8_t)resolved.m_layered.m_nOpacity;
    createAttributes.m_bLayeredWindowOpacityDefined = resolved.m_layered.m_bOpacityDefined;
    createAttributes.m_rcShadowCorner = resolved.m_shadow.m_rcShadowCorner;

    // Evaluate the window's initial size (must be based on the final shadow nine-slice and min/max attributes)
    if (values.m_bSizeDefined) {
        WindowInitSizeResolveParam sizeParam;
        sizeParam.m_szMinSize = values.m_szMinSize;
        sizeParam.m_szMaxSize = values.m_szMaxSize;
        sizeParam.m_rcShadowCorner = resolved.m_shadow.m_rcShadowCorner;
        sizeParam.m_bShadowAttached = resolved.m_shadow.m_bShadowAttached;
        sizeParam.m_bSizeContainShadow = values.m_bSizeContainShadow;
        sizeParam.m_pWindow = nullptr;
        createAttributes.m_szInitSize = ResolveWindowInitSize(values, sizeParam, GlobalManager::Instance().Dpi());
        createAttributes.m_bInitSizeDefined = true;
    }
    return true;
}

namespace
{
    /** Applies the parsed window attributes to the window
    *   Executed in fixed phases, with each attribute appearing in only one place, independent of attribute order in the XML:
    *   1. Render backend (subsequent attribute setup depends on the Render object);
    *   2. Structural attributes (min/max size, system caption, caption area, etc.);
    *   3. Shadow (shadow type first, then explicit configuration, then whether shadow is enabled);
    *   4. Layered window and opacity;
    *   5. Attributes with no dependencies;
    *   6. Window initial size (set last).
    */
    void ApplyWindowAttributes(Window* pWindow, const WindowAttributeValues& values)
    {
        ASSERT(pWindow != nullptr);
        if (pWindow == nullptr) {
            return;
        }

        // Unified Resolve: render backend -> shadow -> layered window (same rules as before creation)
        const RenderBackendResolveParam renderParam = MakeRenderBackendResolveParam(pWindow);
        const ShadowResolveParam resolveParam = MakeShadowResolveParam(pWindow, pWindow->IsLayeredWindow());
        std::vector<std::string> warnings = values.m_warnings;
        const ResolvedWindowAttributes resolved = ResolveWindowAttributes(values, renderParam, resolveParam, &warnings);
        OutputWindowConfigWarnings(warnings);

        // [Phase 1] Render backend: must be set first; subsequent attributes depend on the Render object
        pWindow->SetRenderBackendType(resolved.m_render.m_backendType,
                                      resolved.m_render.m_nMsaaSampleCount,
                                      resolved.m_render.m_bDisableVsync);

        // [Phase 2] Structural attributes: other attributes depend on these (especially use_system_caption)
        if (values.m_bMinSizeDefined) {
            pWindow->SetWindowMinimumSize(values.m_szMinSize, true);
        }
        if (values.m_bMaxSizeDefined) {
            pWindow->SetWindowMaximumSize(values.m_szMaxSize, true);
        }
        if (values.m_bUseSystemCaptionDefined) {
            pWindow->SetUseSystemCaption(values.m_bUseSystemCaption);
        }
        if (values.m_bSizeBoxDefined) {
            pWindow->SetSizeBox(values.m_rcSizeBox, true);
        }
        if (values.m_bCaptionDefined) {
            pWindow->SetCaptionRect(values.m_rcCaption, true);
        }
        if (values.m_bEnableSnapLayoutMenuDefined) {
            pWindow->SetEnableSnapLayoutMenu(values.m_bEnableSnapLayoutMenu);
        }
        if (values.m_bEnableSysMenuDefined) {
            pWindow->SetEnableSysMenu(values.m_bEnableSysMenu);
        }
        if (values.m_bSysMenuRectDefined) {
            pWindow->SetSysMenuRect(values.m_rcSysMenuRect, true);
        }
        if (values.m_bWindowIconDefined && !values.m_windowIcon.empty()) {
            pWindow->SetWindowIcon(values.m_windowIcon);
        }
        if (values.m_bWindowTextDefined) {
            pWindow->SetText(values.m_windowText);
        }
        if (values.m_bWindowTextIdDefined) {
            pWindow->SetTextId(values.m_windowTextId);
        }
        if (values.m_bRoundCornerDefined) {
            pWindow->SetRoundCorner(values.m_szRoundCorner.cx, values.m_szRoundCorner.cy);
        }

        // [Phase 3] Shadow: use the resolved effective type, then apply explicit configuration, and finally apply the effective enable switch
        pWindow->SetShadowType(resolved.m_shadow.m_nShadowType);
        if (values.m_bShadowImageDefined) {
            pWindow->SetShadowImage(values.m_shadowImage);
        }
        if (values.m_bShadowCornerDefined) {
            pWindow->SetShadowCorner(values.m_rcShadowCorner);
        }
        if (values.m_bShadowBorderRoundDefined) {
            pWindow->SetShadowBorderRound(values.m_szShadowBorderRound);
        }
        if (values.m_bShadowBorderSizeDefined) {
            pWindow->SetShadowBorderSize(values.m_nShadowBorderSize);
        }
        if (values.m_bShadowBorderColorDefined) {
            pWindow->SetShadowBorderColor(values.m_shadowBorderColor);
        }
        if (values.m_bEnableShadowSnapDefined) {
            pWindow->SetEnableShadowSnap(values.m_bEnableShadowSnap);
        }
        // Set last, to avoid being affected by "shadow_type" automatically enabling shadow
        if (pWindow->IsShadowAttached() != resolved.m_shadow.m_bShadowAttached) {
            pWindow->SetShadowAttached(resolved.m_shadow.m_bShadowAttached);
        }

        // [Phase 4] Layered window and opacity (mutual exclusion and fallback rules are handled in the unified Resolve)
        if (!pWindow->IsLayeredWindowSetByUser() &&
            resolved.m_layered.m_bIsLayeredWindowDefined &&
            (resolved.m_layered.m_bIsLayeredWindow != pWindow->IsLayeredWindow())) {
            // Only set when the resolved result differs from the window's current state (already set by the same rules at window creation)
            LogUtil::OutputLine(StringUtil::Printf(("WindowBuilder: apply layered window: %s, current: %s"),
                                                   resolved.m_layered.m_bIsLayeredWindow ? ("true") : ("false"),
                                                   pWindow->IsLayeredWindow() ? ("true") : ("false")));
            // Applying window configuration is not marked as an "external setting", so internal logic can still adjust it automatically for shadow, system caption, etc.
            pWindow->SetLayeredWindowForConfig(resolved.m_layered.m_bIsLayeredWindow, false);
        }
        if (resolved.m_layered.m_bAlphaDefined) {
            pWindow->SetLayeredWindowAlpha(resolved.m_layered.m_nAlpha);
        }
        if (resolved.m_layered.m_bOpacityDefined) {
            // Resolve guarantees Defined is set only when layered windows are valid
            pWindow->SetLayeredWindowOpacity(resolved.m_layered.m_nOpacity);
        }

        // [Phase 5] Attributes with no dependencies
        if (values.m_bEnableDragDropDefined) {
            pWindow->SetEnableDragDrop(values.m_bEnableDragDrop);
        }

        // [Phase 6] Window initial size: set last, because it depends on shadow and min/max size
        if (values.m_bSizeDefined) {
            WindowInitSizeResolveParam sizeParam;
            sizeParam.m_szMinSize = pWindow->GetWindowMinimumSize();
            sizeParam.m_szMaxSize = pWindow->GetWindowMaximumSize();
            sizeParam.m_bMinMaxScaled = true;// The window's min/max are already DPI-scaled values
            sizeParam.m_rcShadowCorner = pWindow->GetShadowCorner();
            sizeParam.m_bShadowAttached = pWindow->IsShadowAttached();
            sizeParam.m_bSizeContainShadow = values.m_bSizeContainShadow;
            sizeParam.m_bWindowMaximized = pWindow->IsWindowMaximized();
            sizeParam.m_pWindow = pWindow;
            const UiSize initSize = ResolveWindowInitSize(values, sizeParam, pWindow->Dpi(), &warnings);
            OutputWindowConfigWarnings(warnings);
            pWindow->SetInitSize(initSize.cx, initSize.cy);
        }
    }
}

void WindowBuilder::ParseWindowAttributes(Window* pWindow, const pugi::xml_node& root) const
{
    ASSERT(pWindow != nullptr);
    // CreateBox/CreateBoxWithCache may create controls for a Window that has not
    // been created yet; window attributes are only applied to live native windows.
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return;
    }

    // 1. Parse window attributes from the XML in a single pass (no side effects)
    WindowAttributeValues values;
    if (!ParseWindowAttributeValues(root, values, pWindow)) {
        return;
    }

    // 2. Warn about unknown attributes (to reduce configuration errors)
#ifdef _DEBUG
    ASSERT_UNUSED_VARIABLE(values.m_unknownAttributes.empty() && "Found unknown window attributes in xml!");
#endif
    for (const std::string& unknownName : values.m_unknownAttributes) {
        LogUtil::OutputLine(StringUtil::Printf(("WindowBuilder: unknown window attribute: %s"), unknownName.c_str()));
    }

    // 3. Output correction messages for invalid attribute values or conflicting configuration
    OutputWindowConfigWarnings(values.m_warnings);

    // 4. Apply to the window in fixed phases
    ApplyWindowAttributes(pWindow, values);

    // 5. Save requested values: dynamic switching (GL<->CPU, caption toggle, etc.) needs to re-Resolve from the requested values and restore conflicting attributes
    pWindow->SetRequestedWindowAttributes(values);
}

void WindowBuilder::ParseWindowShareAttributes(Window* pWindow, const pugi::xml_node& root)
{
    ASSERT(pWindow != nullptr);
    // Window-scoped resources only apply to a live native window; CreateBox can
    // parse a Window-rooted template before its host window has been created.
    if ((pWindow == nullptr) || !pWindow->IsWindow()) {
        return;
    }

    std::string strName;
    std::string strValue;
    std::string strClass;

    // Parse shared resources under this window
    for (pugi::xml_node node : root.children()) {
        strClass = node.name();
        if (strClass == ("Class")) {
            std::string strClassName;
            std::string strAttribute;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == ("name")) {
                    strClassName = strValue;
                }
                else {
                    GlobalManager::Instance().ExpandVarStrings(strValue);
                    strAttribute.append(StringUtil::Printf((" %s=\"%s\""), strName.c_str(), strValue.c_str()));
                }
            }
            if (!strClassName.empty()) {
                // A Class in a window cannot have the same name as a global one; otherwise that Class is invalid
                ASSERT(GlobalManager::Instance().GetClassAttributes(strClassName).empty());
                StringUtil::TrimLeft(strAttribute);
                pWindow->AddClass(strClassName, strAttribute);
                m_windowClassList.push_back(strClassName);
            }
        }
        else if ((strClass == ("ThemeColor")) || (strClass == ("TextColor"))) {
            std::string strColorName;
            std::string strColor;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == ("name")) {
                    strColorName = strValue;
                }
                else if (strName == ("value")) {
                    GlobalManager::Instance().ExpandVarStrings(strValue);
                    strColor = strValue;
                }
            }
            if (!strColorName.empty()) {
                pWindow->AddThemeColor(strColorName, strColor);
                m_windowThemeColorList.push_back(strColorName);
            }
        }
        else if (strClass == ("Font")) {
            // Font definitions are allowed under the Window node
            ParseFontXmlNode(node);
        }
    }
}

/** Gets the font property name for the operating system platform
*/
static std::string GetPlatformFontPropName()
{
#ifdef DUI_BUILD_FOR_WIN
    return ("windows");
#elif defined DUI_BUILD_FOR_MACOS
    return ("macos");
#elif defined DUI_BUILD_FOR_LINUX
    return ("linux");
#elif defined DUI_BUILD_FOR_FREEBSD
    return ("freebsd");
#else
    return ("value");
#endif
}

void WindowBuilder::ParseGlobalAttributes(const pugi::xml_node& root)
{
    // Global render configuration (optional): after setting render_backend_type on the Global node, newly created windows use this configuration by default
    // Supported attributes: render_backend_type ("CPU"/"GL"/"GPU"), vsync ("true"/"false"), msaa (integer)
    // Note: "GL"/"GPU" are supported only on Windows; other cases automatically fall back to CPU rendering
    {
        std::string renderBackendType;
        int32_t nMsaaSampleCount = 0;
        bool bDisableVsync = kDefaultDisableVsync;
        for (pugi::xml_attribute attr : root.attributes()) {
            const std::string strAttrName = attr.name();
            const std::string strAttrValue = attr.value();
            if (strAttrName == ("render_backend_type")) {
                renderBackendType = strAttrValue;
            }
            else if (strAttrName == ("vsync")) {
                bDisableVsync = !StringUtil::IsValueTrue(strAttrValue);
            }
            else if (strAttrName == ("msaa")) {
                nMsaaSampleCount = StringUtil::StringToInt32(strAttrValue);
                if (nMsaaSampleCount < 0) {
                    nMsaaSampleCount = 0;
                }
            }
        }
        if (!renderBackendType.empty()) {
            RenderBackendType backendType = RenderBackendType::kRaster_BackendType;
            if (StringUtil::IsEqualNoCase(renderBackendType, ("GL")) ||
                StringUtil::IsEqualNoCase(renderBackendType, ("GPU"))) {
                backendType = RenderBackendType::kNativeGL_BackendType;
            }
            else if (!StringUtil::IsEqualNoCase(renderBackendType, ("CPU"))) {
                ASSERT(0);
            }
            // Enable the global switch (used only as defaults for subsequently created windows; existing windows are not modified)
            GlobalManager::Instance().SetGlobalRenderBackendType(backendType, nMsaaSampleCount, bDisableVsync, true);
        }
    }

    const std::string fontPropName = GetPlatformFontPropName();
    std::string strClass;
    std::string strName;
    std::string strValue;
    for (pugi::xml_node node : root.children()) {
        strClass = node.name();
        if (strClass == ("DefaultFontFamilyNames")) {
            std::string defaultFontFamilyNames;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == fontPropName) {
                    // Explicitly accept the return value of ExpandVarStrings to express the intent of "use the expanded string"
                    defaultFontFamilyNames = GlobalManager::Instance().ExpandVarStrings(strValue);
                    break;
                }
            }
            if (!defaultFontFamilyNames.empty()) {
                GlobalManager::Instance().Font().SetDefaultFontFamilyNames(defaultFontFamilyNames);
            }
        }
        else if (strClass == ("FallbackFontFamilyNames")) {
            std::string fallbackFontFamilyNames;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == fontPropName) {
                    fallbackFontFamilyNames = GlobalManager::Instance().ExpandVarStrings(strValue);
                    break;
                }
            }
            if (!fallbackFontFamilyNames.empty()) {
                GlobalManager::Instance().Font().SetFallbackFontFamilyNames(fallbackFontFamilyNames);
            }
        }
        else if (strClass == ("FontFile")) {
            // Font file
            std::string strFontFile;
            std::string strFontDesc;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == ("file")) {
                    strFontFile = strValue;
                }
                else if (strName == ("desc")) {
                    strFontDesc = strValue;
                }
            }
            if (!strFontFile.empty()) {
                strFontFile = GlobalManager::Instance().ExpandVarStrings(strFontFile);
                GlobalManager::Instance().Font().AddFontFile(strFontFile, strFontDesc);
            }
        }
        else if (strClass == ("Font")) {
            ParseFontXmlNode(node);
        }
        else if (strClass == ("Class")) {
            std::string strClassName;
            std::string strAttribute;
            for (pugi::xml_attribute attr : node.attributes()) {
                strName = attr.name();
                strValue = attr.value();
                if (strName == ("name")) {
                    strClassName = strValue;
                }
                else {
                    GlobalManager::Instance().ExpandVarStrings(strValue);
                    strAttribute.append(StringUtil::Printf((" %s=\"%s\""), strName.c_str(), strValue.c_str()));
                }
            }
            if (!strClassName.empty()) {
                StringUtil::TrimLeft(strAttribute);
                GlobalManager::Instance().AddClass(strClassName, strAttribute);
            }
        }
        else if ((strClass == ("ThemeColor")) || (strClass == ("TextColor"))) {
            std::string colorName = node.attribute(("name")).as_string();
            std::string colorValue = node.attribute(("value")).as_string();
            if (!colorName.empty() && !colorValue.empty()) {
                GlobalManager::Instance().ExpandVarStrings(colorValue);
                ColorManager& colorManager = GlobalManager::Instance().Color();
                colorManager.AddColor(colorName, colorValue);
                if ((colorName == ("text_default")) || (colorName == ("default_font_color"))) {
                    colorManager.SetDefaultTextColor(colorName);
                }
                else if ((colorName == ("text_disabled")) || (colorName == ("disabled_font_color"))) {
                    colorManager.SetDefaultDisabledTextColor(colorName);
                }
            }
        }
        else if (strClass == ("Alias")) {
            std::string aliasName = node.attribute(("name")).as_string();
            std::string aliasValue = node.attribute(("value")).as_string();
            GlobalManager::Instance().AddAlias(aliasName, aliasValue);
        }
        else if (strClass == ("Var")) {
            std::string defineName = node.attribute(("name")).as_string();
            std::string defineValue = node.attribute(("value")).as_string();
            GlobalManager::Instance().AddVar(defineName, defineValue);
        }
        else if (strClass == ("Theme")) {
            // Skip (theme name; parsed elsewhere)
        }
        else if (strClass == ("Include")) {
            // Include node: references an XML file in the same directory and registers its global resources
            ParseGlobalIncludeXmlNode(node);
        }
    }
}

void WindowBuilder::ParseGlobalIncludeXmlNode(const pugi::xml_node& node)
{
    if (node.attributes().empty()) {
        return;
    }
    pugi::xml_attribute sourceAttr = node.attribute(("src"));
    std::string sourceValue = sourceAttr.as_string();
    if (sourceValue.empty()) {
        sourceAttr = node.attribute(("source"));
        sourceValue = sourceAttr.as_string();
    }
    if (sourceValue.empty()) {
        return;
    }

    // Normalize path separators
    StringUtil::ReplaceAll(("/"), m_xmlFilePath.GetPathSeparatorStr(), sourceValue);
    StringUtil::ReplaceAll(("\\"), m_xmlFilePath.GetPathSeparatorStr(), sourceValue);

    FilePath sourceXmlFilePath(sourceValue);
    if (!m_xmlFilePath.IsEmpty()) {
        // Prefer loading the referenced XML file from the same directory as the original XML file
        std::string xmlFilePath = m_xmlFilePath.ToString();
        size_t pos = xmlFilePath.find_last_of(("\\/"));
        if (pos != std::string::npos) {
            FilePath srcFilePath(xmlFilePath.substr(0, pos));
            srcFilePath.JoinFilePath(FilePath(sourceValue));
            if (IsXmlFileExists(srcFilePath, FilePath())) {
                sourceXmlFilePath = srcFilePath;
            }
        }
    }

    // Use an independent WindowBuilder to parse the referenced XML file, avoiding overwriting the document currently being traversed
    WindowBuilder builder;
    if (builder.ParseXmlFile(sourceXmlFilePath, FilePath())) {
        pugi::xml_node root = builder.m_xml->root().first_child();
        if (!root.empty() && (StringUtil::StringCompare(root.name(), ("Global")) == 0)) {
            // The referenced file's root node is "Global"; recursively parse its global resource declarations
            builder.ParseGlobalAttributes(root);
        }
        else {
            ASSERT(!"ParseGlobalIncludeXmlNode: the included file root node must be 'Global'");
        }
    }
}

bool WindowBuilder::IsIgnoreNodeName(const std::string& nodeName) const
{
    // These are tag names of common resources; some are old (deprecated) names
    if ((nodeName == ("DefaultFontFamilyNames")) ||
        (nodeName == ("FallbackFontFamilyNames")) ||
        (nodeName == ("Font")) ||
        (nodeName == ("FontFile")) ||
        (nodeName == ("FontResource")) ||
        (nodeName == ("Class")) ||
        (nodeName == ("TextColor")) ||
        (nodeName == ("ThemeColor")) ||
        (nodeName == ("ThemeMeta")) ||
        (nodeName == ("Theme")) ||
        (nodeName == ("Alias")) ||
        (nodeName == ("Var"))) {
        return true;
    }
    return false;
}

bool WindowBuilder::ParseThemeInfo(std::string& themeName, std::string& themeType, std::string& themeStyle) const
{
    pugi::xml_node root = m_xml->root().first_child();
    if (root.empty()) {
        return false;
    }
    std::string strClass = root.name();
    if (strClass != ("Global")) {
        return false;
    }
    for (pugi::xml_node node : root.children()) {
        strClass = node.name();
        if (strClass == ("Theme")) {
            themeName = node.attribute(("name")).as_string();
            themeType = node.attribute(("type")).as_string();
            themeStyle = node.attribute(("style")).as_string();
            return true;
        }
    }
    return false;
}

bool WindowBuilder::ParseThemeColor(ColorManager& colorManager) const
{
    pugi::xml_node root = m_xml->root().first_child();
    if (root.empty()) {
        return false;
    }
    std::string strClass = root.name();
    if (strClass != ("Global")) {
        return false;
    }
    bool bRet = false;
    for (pugi::xml_node node : root.children()) {
        strClass = node.name();
        if (strClass == ("ThemeColor")) {
            std::string colorName = node.attribute(("name")).as_string();
            std::string colorValue = node.attribute(("value")).as_string();
            if (!colorName.empty() && !colorValue.empty()) {
                GlobalManager::Instance().ExpandVarStrings(colorValue);
                colorManager.AddColor(colorName, colorValue);
                if ((colorName == ("text_default")) || (colorName == ("default_font_color"))) {
                    colorManager.SetDefaultTextColor(colorName);
                }
                else if ((colorName == ("text_disabled")) || (colorName == ("disabled_font_color"))) {
                    colorManager.SetDefaultDisabledTextColor(colorName);
                }
                bRet = true;
            }
        }
    }
    return bRet;
}

void WindowBuilder::ParseFontXmlNode(const pugi::xml_node& xmlNode)
{
    std::string strName;
    std::string strValue;

    std::string strFontId;
    std::string strFontName;
    int size = 12;
    bool bold = false;
    bool underline = false;
    bool strikeout = false;
    bool italic = false;
    bool isDefault = false;
    for (pugi::xml_attribute attr : xmlNode.attributes()) {
        strName = attr.name();
        strValue = attr.value();
        if (strName == ("id")) {
            strFontId = strValue;
        }
        else if (strName == ("name")) {
            strFontName = strValue;
        }
        else if (strName == ("size")) {
            size = StringUtil::StringToInt32(strValue);
        }
        else if (strName == ("bold")) {
            bold = (StringUtil::IsValueTrue(strValue));
        }
        else if (strName == ("underline")) {
            underline = (StringUtil::IsValueTrue(strValue));
        }
        else if (strName == ("strikeout")) {
            strikeout = (StringUtil::IsValueTrue(strValue));
        }
        else if (strName == ("italic")) {
            italic = (StringUtil::IsValueTrue(strValue));
        }
        else if (strName == ("default")) {
            isDefault = (StringUtil::IsValueTrue(strValue));
        }
    }
    if (!strFontName.empty() && !strFontId.empty()) {
        UiFont fontInfo;
        fontInfo.m_fontName = strFontName;
        fontInfo.m_fontSize = size;
        fontInfo.m_bBold = bold;
        fontInfo.m_bItalic = italic;
        fontInfo.m_bUnderline = underline;
        fontInfo.m_bStrikeOut = strikeout;
        if (GlobalManager::Instance().Font().AddFont(strFontId, fontInfo, isDefault)) {
            m_globalFontIdList.push_back(strFontId);
        }
    }
}

Control* WindowBuilder::ParseXmlNodeChildren(const pugi::xml_node& xmlNode, Control* pParent, Window* pWindow,
                                             std::unique_ptr<Control>* pOwnedReturn)
{
    if (xmlNode.empty()) {
        return nullptr;
    }
    Control* pReturn = nullptr;
    for (pugi::xml_node node : xmlNode.children()) {
        std::string strClass = node.name();
        if(IsIgnoreNodeName(strClass)) {
            // Node names to ignore (some global attributes, etc.)
            continue;
        }
        else if (strClass == ("Include")) {
            // Include node
            Control* pNewControl = ParseIncludeXmlNode(node, pParent, pWindow, pOwnedReturn);
            if ((pNewControl != nullptr) && (pReturn == nullptr)) {
                pReturn = pNewControl;
            }
            continue;
        }
        else if (strClass == DUI_CTR_MENU_BAR_ITEM) {
            // MenuBarItem node
            ParseMenuBarItemXmlNode(node, pParent, pWindow);
            continue;
        }
        else if (strClass == ("PropertyGridGroup")) {
            // PropertyGridGroup node
            ParsePropertyGridGroupXmlNode(node, pParent, pWindow);
            continue;
        }
        else if (strClass == ("CheckComboText")) {
            // CheckComboText node
            ParseCheckComboTextXmlNode(node, pParent, pWindow);
            continue;
        }
        else if ((strClass == ("ListCtrlHeaderItem")) || (strClass == ("ListCtrlItem")) || (strClass == ("ListCtrlSubItem"))) {
            // ListCtrlHeaderItem/ListCtrlItem/ListCtrlSubItem node
            ParseListCtrlXmlNode(node, pParent, pWindow);
            continue;
        }

        // Create standard window controls directly by class name.
        // Ownership stays in pControl until a container or tree node adopts it,
        // or until an unattached root control is returned to the caller.
        std::unique_ptr<Control> pControl = CreateControlByClass(strClass, pWindow);
        if (pControl == nullptr) {
            if ((strClass == ("Event")) ||
                (strClass == ("BubbledEvent"))) {
                // Attach XML events
                bool bBubbled = (strClass == ("BubbledEvent"));
                AttachXmlEvent(bBubbled, node, pParent);
                continue;
            }
        }
        if (pControl == nullptr) {
            // Create the control through a registered control factory
            pControl = GlobalManager::Instance().CreateControlOwned(strClass);
            if (pControl != nullptr) {
                pControl->SetWindow(pWindow);
            }
        }

        if ((pControl == nullptr) && m_createControlCallback) {
            // Create the control through an external callback; the callback
            // returns exclusive ownership by value.
            pControl = m_createControlCallback(strClass);
            if (pControl != nullptr) {
                pControl->SetWindow(pWindow);
            }
        }

        if ((pControl == nullptr) && (strClass == DUI_CTR_MENU)) {
            // Menu container
            pControl = std::make_unique<MenuListBox>(pWindow);
        }

        if (pControl == nullptr) {
            std::string nodeName = strClass;
            ASSERT(!"Found unknown node name, can't create control!");
            continue;
        }

        Control* pRawControl = pControl.get();

        // TreeView-related controls must be added to the container before parsing child nodes
        bool bAddedToParentBox = false;
        auto adoptTreeChild = [&pControl, &bAddedToParentBox](bool added) {
            bAddedToParentBox = added;
            if (added) {
                pControl.release();
            }
        };
        if (strClass == DUI_CTR_TREENODE) {
            TreeNode* pNode = dynamic_cast<TreeNode*>(pRawControl);
            ASSERT(pNode != nullptr);
            TreeView* pTreeView = dynamic_cast<TreeView*>(pParent);
            if (pTreeView != nullptr) {
                // First-level child node
                adoptTreeChild(pTreeView->GetRootNode()->AddChildNode(pNode));
            }
            else {
                // Nested child node
                TreeNode* pTreeNode = dynamic_cast<TreeNode*>(pParent);
                if (pTreeNode != nullptr) {
                    adoptTreeChild(pTreeNode->AddChildNode(pNode));
                }
            }
            if (!bAddedToParentBox) {
                // Try Combo control
                Combo* pCombo = dynamic_cast<Combo*>(pParent);
                if (pCombo != nullptr) {
                    adoptTreeChild(pCombo->GetTreeView()->GetRootNode()->AddChildNode(pNode));
                }
            }
            ASSERT(bAddedToParentBox);
        }
        else if ((strClass == DUI_CTR_PROPERTY_GRID) || (strClass == DUI_CTR_LISTCTRL)) {
            // PropertyGrid/ListCtrl controls must be added to the container before parsing child nodes
            if (pParent != nullptr) {
                Box* pContainer = dynamic_cast<Box*>(pParent);
                ASSERT(pContainer != nullptr);
                if ((pContainer != nullptr) && pContainer->AddItem(pRawControl)) {
                    bAddedToParentBox = true;
                    pControl.release();
                }
            }
        }
        pRawControl->SetWindow(pWindow);

        // Process attributes
        if (!node.attributes().empty()) {
            // Read node attributes and set control attributes
#ifdef _DEBUG
            int32_t i = 0;
#endif
            for (pugi::xml_attribute attr : node.attributes()) {
#ifdef _DEBUG
                // Require class to be the first attribute; otherwise attribute values may be overridden by same-name attributes in class
                // Checked only in Debug builds
                if ((StringUtil::StringCompare(attr.name(), ("class")) == 0) && (i != 0)) {
                    ASSERT((i == 0) && "The class attribute ‌must be the first attribute‌ in the element.");
                }
                ++i;
#endif
                pRawControl->SetAttribute(attr.name(), attr.value());
            }
        }
        if (strClass == DUI_CTR_RICHTEXT) {
            // Node is <RichText></RichText>; parse its child nodes as RichText content
            ParseRichTextXmlNode(node, pRawControl);
        }
        else if (!node.children().empty()) {
            // Recursively parse all child nodes of this node and continue adding
            ParseXmlNodeChildren(node, pRawControl, pWindow);
        }
        // Ordinary controls or containers must be added to the container at the end (they cannot be added first, otherwise some controls' implementations have issues, such as containers with select functionality like TabBox)
        if ((pParent != nullptr) && !bAddedToParentBox) {
            Box* pContainer = dynamic_cast<Box*>(pParent);
            ASSERT(pContainer != nullptr);
            if ((pContainer == nullptr) || !pContainer->AddItem(pRawControl)) {
                ASSERT(0);
                continue;
            }
            pControl.release();
            if ((strClass == DUI_CTR_LISTBOX_ITEM) ||
                (strClass == DUI_CTR_LISTBOX_ITEM_HBOX) ||
                (strClass == DUI_CTR_LISTBOX_ITEM_VBOX)) {
                // Check ListBoxItem
                if (!node.attributes().empty() && StringUtil::IsValueTrue(node.attribute(("selected")).as_string())) {
                    // This list item has the selected attribute set
                    ListBox* pListBox = dynamic_cast<ListBox*>(pContainer);
                    if (pListBox != nullptr) {
                        size_t nItemIndex = pListBox->GetItemIndex(pRawControl);
                        if (nItemIndex != Box::InvalidIndex) {
                            pListBox->SelectItem(nItemIndex, false, false);
                        }
                    }
                }
            }
        }
        if (pReturn == nullptr) {
            if (pParent == nullptr) {
                if (pOwnedReturn != nullptr) {
                    // Top-level node: hand the owner to the owning caller.
                    pReturn = pControl.get();
                    *pOwnedReturn = std::move(pControl);
                }
                else {
                    // Top-level node: hand ownership to a legacy raw caller.
                    pReturn = pControl.release();
                }
            }
            else {
                // The node has been adopted by a container or tree node.
                pReturn = pRawControl;
            }
        }
        // When pParent == nullptr and pReturn is already set, any additional
        // top-level node is unreachable to the caller and is released by pControl.
    }
    return pReturn;
}

Control* WindowBuilder::ParseIncludeXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow,
                                             std::unique_ptr<Control>* pOwnedReturn) const
{
    if (node.attributes().empty()) {
        return nullptr;
    }
    pugi::xml_attribute countAttr = node.attribute(("count"));
    int32_t nCount = countAttr.as_int();
    if (nCount <= 0) {
        // Default value is 1; the count attribute is optional
        nCount = 1;
    }
    pugi::xml_attribute sourceAttr = node.attribute(("src"));
    std::string sourceValue = sourceAttr.as_string();
    if (sourceValue.empty()) {
        sourceAttr = node.attribute(("source"));
        sourceValue = sourceAttr.as_string();
    }
    const FilePath windowResPath = (pWindow != nullptr) ? pWindow->GetResourcePath() : FilePath();
    FilePath sourceXmlFilePath(sourceValue);
    if (!sourceValue.empty()) {
        StringUtil::ReplaceAll(("/"), m_xmlFilePath.GetPathSeparatorStr(), sourceValue);
        StringUtil::ReplaceAll(("\\"), m_xmlFilePath.GetPathSeparatorStr(), sourceValue);
        if (!m_xmlFilePath.IsEmpty()) {
            // Prefer loading from the same directory as the original XML file
            std::string xmlFilePath = m_xmlFilePath.ToString();
            size_t pos = xmlFilePath.find_last_of(("\\/"));
            if (pos != std::string::npos) {
                FilePath srcFilePath(xmlFilePath.substr(0, pos));
                srcFilePath.JoinFilePath(FilePath(sourceValue));
                if (IsXmlFileExists(srcFilePath, windowResPath)) {
                    sourceXmlFilePath = srcFilePath;
                }
            }
        }
    }
    ASSERT(!sourceXmlFilePath.IsEmpty());
    if (sourceXmlFilePath.IsEmpty()) {
        LogUtil::OutputLine(StringUtil::Printf(("Include node has no 'src' attribute, included from: %s"),
                                               m_xmlFilePath.ToString().c_str()), false);
        return nullptr;
    }
    Control* pReturn = nullptr;
    Box* pParentBox = ToBox(pParent);
    for (int32_t i = 0; i < nCount; i++) {
        WindowBuilder builder;
        if (builder.ParseXmlFile(sourceXmlFilePath, windowResPath)) {
            if (pParentBox != nullptr) {
                Control* pControl = builder.CreateControlsImpl(pWindow, m_createControlCallback, pParentBox, nullptr, nullptr);
                if (pControl != nullptr) {
                    ASSERT(pParentBox->GetItemIndex(pControl) != Box::InvalidIndex);
                }
                if (pReturn == nullptr) {
                    pReturn = pControl;
                }
            }
            else {
                std::unique_ptr<Control> pControlOwned;
                Control* pControl = builder.CreateControlsImpl(pWindow, m_createControlCallback, nullptr, nullptr, &pControlOwned);
                if ((pControl != nullptr) && (pReturn == nullptr)) {
                    if (pOwnedReturn != nullptr) {
                        if (*pOwnedReturn == nullptr) {
                            pReturn = pControl;
                            *pOwnedReturn = std::move(pControlOwned);
                        }
                    }
                    else {
                        pReturn = pControl;
                        pControlOwned.release();
                    }
                }
                // Additional included roots are unreachable to the caller and
                // are released by pControlOwned at the end of this iteration.
            }
        }
        else {
            LogUtil::OutputLine(StringUtil::Printf(("Include XML load failed: %s, included from: %s"),
                                                   sourceXmlFilePath.ToString().c_str(),
                                                   m_xmlFilePath.ToString().c_str()), false);
        }
    }
    return pReturn;
}

void WindowBuilder::ParseMenuBarItemXmlNode(const pugi::xml_node& node, Control* pParent, Window* /*pWindow*/) const
{
    MenuBar* pMenuBar = dynamic_cast<MenuBar*>(pParent);
    ASSERT((pMenuBar != nullptr) && !node.attributes().empty());
    if ((pMenuBar == nullptr) || node.attributes().empty()) {
        return;
    }

    std::string menuItemId = node.attribute(("id")).as_string();
    std::string menuText = node.attribute(("text")).as_string();
    std::string menuTextId = node.attribute(("text_id")).as_string();
    std::string menuXmlPath = node.attribute(("xml_path")).as_string();
    std::string menuTextButtonClass = node.attribute(("class")).as_string();
    std::string menuTextButtonAttributes = node.attribute(("attributes")).as_string();
    ASSERT(!menuText.empty() || !menuTextId.empty());
    if (menuText.empty() && menuTextId.empty()) {
        return;
    }

    if (menuXmlPath.empty()) {
        pugi::xml_node menuNode = node.child(("Menu"));
        if (!menuNode.empty()) {
            struct xml_string_writer : pugi::xml_writer {
                std::string result;
                virtual void write(const void* data, size_t size) override {
                    std::string utf8(static_cast<const char*>(data), size);
                    result.append(StringConvert::UTF8ToT(utf8));
                }
            };
            xml_string_writer writer;
            menuNode.print(writer, ("    "), pugi::format_default);
            menuXmlPath = ("<Window class = \"menu_window\">");
            menuXmlPath += writer.result;
            menuXmlPath += ("</Window>");
        }
    }
    pMenuBar->AddTopMenu(menuItemId, menuText, menuTextId, menuXmlPath, menuTextButtonClass, menuTextButtonAttributes);
}

void WindowBuilder::ParsePropertyGridGroupXmlNode(const pugi::xml_node& node, Control* pParent, Window* /*pWindow*/) const
{
    PropertyGrid* pPropertyGrid = dynamic_cast<PropertyGrid*>(pParent);
    ASSERT((pPropertyGrid != nullptr) && !node.attributes().empty());
    if ((pPropertyGrid == nullptr) || node.attributes().empty()) {
        return;
    }
    PropertyGridGroup* pPropertyGridGroup = nullptr;
    std::string name = node.attribute(("name")).as_string();
    std::string groupName = node.attribute(("group_name")).as_string();
    std::string groupNameId = node.attribute(("group_name_id")).as_string();
    std::string groupDescription = node.attribute(("description")).as_string();
    if (!groupNameId.empty()) {
        pPropertyGridGroup = pPropertyGrid->AddGroupById(groupNameId, groupDescription);
    }
    else {
        pPropertyGridGroup = pPropertyGrid->AddGroup(groupName, groupDescription);
    }
    ASSERT(pPropertyGridGroup != nullptr);
    if (pPropertyGridGroup == nullptr) {
        return;
    }
    if (!name.empty()) {
        pPropertyGridGroup->SetName(name);
    }

    for (pugi::xml_node childNode : node.children()) {
        std::string strClass = childNode.name();
        std::string propName = childNode.attribute(("name")).as_string();
        std::string propNameId = childNode.attribute(("name_id")).as_string();
        std::string propValue = childNode.attribute(("value")).as_string();
        std::string propValueId = childNode.attribute(("value_id")).as_string();
        std::string propDescription = childNode.attribute(("description")).as_string();
        std::string propMargin = childNode.attribute(("margin")).as_string();
        std::string propPadding = childNode.attribute(("padding")).as_string();
        PropertyGridProperty* pProperty = nullptr;
        if (strClass == ("PropertyGridTextProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddTextPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddTextProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridComboProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddComboPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddComboProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridFontProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddFontPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddFontProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridFontSizeProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddFontSizePropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddFontSizeProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridColorProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddColorPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddColorProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridDateTimeProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddDateTimePropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddDateTimeProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridIPAddressProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddIPAddressPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddIPAddressProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridHotKeyProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddHotKeyPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddHotKeyProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridFileProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddFilePropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddFileProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        else if (strClass == ("PropertyGridDirectoryProperty")) {
            if (!propNameId.empty()) {
                pProperty = pPropertyGrid->AddDirectoryPropertyById(pPropertyGridGroup, propNameId, propValueId.empty() ? propValue : propValueId, propDescription, 0, !propValueId.empty());
            }
            else {
                pProperty = pPropertyGrid->AddDirectoryProperty(pPropertyGridGroup, propName, propValue, propDescription);
            }
        }
        if (pProperty != nullptr) {
            if (!propName.empty()) {
                pProperty->SetName(propName);
            }
            if (!propMargin.empty()) {
                pProperty->SetAttribute(("margin"), propMargin);
            }
            if (!propPadding.empty()) {
                pProperty->SetAttribute(("padding"), propPadding);
            }
        }
    }
}

void WindowBuilder::ParseCheckComboTextXmlNode(const pugi::xml_node& node, Control* pParent, Window* /*pWindow*/) const
{
    CheckCombo* pCheckCombo = dynamic_cast<CheckCombo*>(pParent);
    ASSERT((pCheckCombo != nullptr) && !node.attributes().empty());
    if ((pCheckCombo == nullptr) || node.attributes().empty()) {
        return;
    }

    std::string text = node.attribute(("text")).as_string();
    std::string textId = node.attribute(("text_id")).as_string();
    std::string selected = node.attribute(("selected")).as_string();
    if (text.empty() && textId.empty()) {
        return;
    }
    if (!textId.empty()) {
        pCheckCombo->AddTextIdItem(textId);
        if (StringUtil::IsValueTrue(selected)) {
            pCheckCombo->SelectTextIdItem(textId, true);
        }
    }
    else {
        pCheckCombo->AddTextItem(text);
        if (StringUtil::IsValueTrue(selected)) {
            pCheckCombo->SelectTextItem(text, true);
        }
    }
}

void WindowBuilder::ParseListCtrlXmlNode(const pugi::xml_node& node, Control* pParent, Window* /*pWindow*/) const
{
    ListCtrl* pListCtrl = dynamic_cast<ListCtrl*>(pParent);
    ASSERT((pListCtrl != nullptr) && !node.attributes().empty());
    if ((pListCtrl == nullptr) || node.attributes().empty()) {
        return;
    }

    std::string strClass = node.name();
    if (strClass == ("ListCtrlHeaderItem"))  {
        // ListCtrlHeaderItem node
        ListCtrlColumn column;
        column.text = node.attribute(("text")).as_string();
        column.nColumnWidth = node.attribute(("width")).as_int();
        if (column.nColumnWidth <= 0) {
            column.nColumnWidth = 100;
        }
        pListCtrl->InsertColumn(-1, column);
    }
    else if (strClass == ("ListCtrlItem")) {
        // ListCtrlItem node: add a row
        ListCtrlSubItemData dataItem;
        dataItem.text = node.attribute(("text")).as_string();
        pListCtrl->AddDataItem(dataItem);
    }
    else if (strClass == ("ListCtrlSubItem")) {
        // ListCtrlSubItem node
        int32_t nItemIndex = node.attribute(("item_index")).as_int();
        int32_t nColumnIndex = node.attribute(("column_index")).as_int();
        ListCtrlSubItemData subItem;
        subItem.text = node.attribute(("text")).as_string();
        pListCtrl->SetSubItemData((size_t)nItemIndex, (size_t)nColumnIndex, subItem);
    }
}

bool WindowBuilder::ParseRichTextXmlText(const std::string& xmlText, Control* pControl)
{
#ifdef DUI_UNICODE
    // Automatically adapt to the wchar_t encoding: UTF-16 on Windows, UTF-32 on Linux/macOS
    pugi::xml_encoding encoding = pugi::xml_encoding::encoding_wchar;
#else
    pugi::xml_encoding encoding = pugi::xml_encoding::encoding_utf8;
#endif
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_buffer(xmlText.c_str(),
                                                    xmlText.size() * sizeof(std::string::value_type),
                                                    pugi::parse_default | pugi::parse_ws_pcdata,
                                                    encoding);
    if (result.status != pugi::status_ok) {
        ASSERT(!("WindowBuilder::ParseRichTextXmlText load xml text failed!"));
        return false;
    }
    pugi::xml_node root = doc.root();
    std::string rootName = root.name();
    std::string rootValue = root.value();
    if (rootName.empty() && rootValue.empty()) {
        root = doc.root().first_child();
    }
    rootName = root.name();
    // Root tag names are case-insensitive (compatible with <RichText>, <richtext>, etc.)
    const std::string richtextTagName = StringUtil::MakeLowerString(std::string(DUI_CTR_RICHTEXT));
    const std::string rootNameLower = StringUtil::MakeLowerString(rootName);
    ASSERT(rootNameLower == richtextTagName);
    if (rootNameLower != richtextTagName) {
        return false;
    }
    return ParseRichTextXmlNode(root, pControl, nullptr);
}

bool WindowBuilder::ParseRichTextXmlNode(const pugi::xml_node& xmlNode, Control* pControl, RichTextSlice* pTextSlice)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return false;
    }
    // Get the implementation interface
    RichTextImpl* pRichTextImpl = nullptr;
    RichText* pRichText = dynamic_cast<RichText*>(pControl);
    if (pRichText != nullptr) {
        pRichTextImpl = pRichText->GetRichTextImpl();
    }
    if (pRichTextImpl == nullptr) {
        RichTextBox* pRichTextBox = dynamic_cast<RichTextBox*>(pControl);
        if (pRichTextBox != nullptr) {
            pRichTextImpl = pRichTextBox->GetRichTextImpl();
        }
    }
    if (pRichTextImpl == nullptr) {
        RichTextHBox* pRichTextBox = dynamic_cast<RichTextHBox*>(pControl);
        if (pRichTextBox != nullptr) {
            pRichTextImpl = pRichTextBox->GetRichTextImpl();
        }
    }
    if (pRichTextImpl == nullptr) {
        RichTextVBox* pRichTextBox = dynamic_cast<RichTextVBox*>(pControl);
        if (pRichTextBox != nullptr) {
            pRichTextImpl = pRichTextBox->GetRichTextImpl();
        }
    }
    ASSERT(pRichTextImpl != nullptr);
    return ParseRichTextXmlNode(xmlNode, pRichTextImpl, pTextSlice);
}

bool WindowBuilder::ParseRichTextXmlNode(const pugi::xml_node& xmlNode, RichTextImpl* pRichTextImpl, RichTextSlice* pTextSlice)
{
    ASSERT(pRichTextImpl != nullptr);
    if (pRichTextImpl == nullptr) {
        return false;
    }

    std::string nodeName;
    bool bFirstNode = true;
    // Whether the previous node was a block node: after a block node ends, following inline content must also start a new paragraph
    bool bPrevBlockNode = false;
    for (pugi::xml_node node : xmlNode.children()) {
        RichTextSlice textSlice;
        textSlice.m_nodeName = node.name();
        nodeName = textSlice.m_nodeName.c_str();
        // Tag names are case-insensitive (compatible with HTML-style names such as <B>, <Font>)
        const std::string lowerNodeName = StringUtil::MakeLowerString(nodeName);

        const bool bBlockNode = IsRichTextBlockTagName(lowerNodeName);
        // A text node participates in paragraph decisions only when it contains visible content, avoiding blank lines from formatted-text newlines/indentation
        const bool bHasVisibleText = !nodeName.empty() || HasRichTextVisibleText(node.value());
        if (!bFirstNode && (bBlockNode ||
                            (bPrevBlockNode && bHasVisibleText && (lowerNodeName != ("br"))))) {
            // Block node: insert a line break first to ensure a new paragraph (paragraph spacing is attached to the first element of the new line)
            RichTextSlice blockBreakSlice;
            blockBreakSlice.m_text = L"\n";
            blockBreakSlice.m_fRowSpacingAdd = (float)pRichTextImpl->GetParagraphSpacing();
            if (pTextSlice != nullptr) {
                pTextSlice->m_children.emplace_back(std::move(blockBreakSlice));
            }
            else {
                pRichTextImpl->AppendTextSlice(std::move(blockBreakSlice), false);
            }
        }
        if (!nodeName.empty() || bHasVisibleText) {
            bFirstNode = false;
        }
        bPrevBlockNode = bBlockNode;

        bool bParseChildren = true;
        if (nodeName.empty()) {
            // No node name: only read the text content, no need to recursively traverse child nodes
#ifdef DUI_UNICODE
            textSlice.m_text = pRichTextImpl->TrimText(node.value());
#else
            textSlice.m_text = StringConvert::UTF8ToWString(pRichTextImpl->TrimText(node.value()));
#endif
            bParseChildren = false;
        }
        else if (lowerNodeName == ("a")) {
            // Hyperlink node: the href attribute applies to all child nodes, which may contain formatting (e.g. bold, italic)
            textSlice.m_linkUrl = StringUtil::Trim(node.attribute(("href")).as_string());
            // Custom link tooltip text (when empty, the URL is used as the tooltip)
            textSlice.m_linkTitle = StringUtil::Trim(node.attribute(("title")).as_string());
        }
        else if (lowerNodeName == ("span")) {
            // Inline style container (alias): carries only the color attribute; text formatting is determined by child nodes
            textSlice.m_textColor = StringUtil::Trim(node.attribute(("color")).as_string());
        }
        else if (lowerNodeName == ("p")) {
            // Paragraph: supports the align attribute (left/center/right/justify)
            textSlice.m_nHAlign = ParseRichTextHAlignValue(node.attribute(("align")).as_string());
        }
        else if ((lowerNodeName == ("h1")) || (lowerNodeName == ("h2")) || (lowerNodeName == ("h3")) ||
                 (lowerNodeName == ("h4")) || (lowerNodeName == ("h5")) || (lowerNodeName == ("h6"))) {
            // Heading: set the font size scale by level and use bold
            const std::string::value_type chLevel = lowerNodeName[1];
            static const float kHeadingScale[] = { 2.0f, 1.6f, 1.3f, 1.1f, 1.0f, 0.9f };
            const int32_t nLevelIndex = (int32_t)(chLevel - ('1'));
            if ((nLevelIndex >= 0) && (nLevelIndex < (int32_t)(sizeof(kHeadingScale) / sizeof(kHeadingScale[0])))) {
                textSlice.m_fFontScale = kHeadingScale[nLevelIndex];
            }
            textSlice.m_fontInfo.m_bBold = true;
            textSlice.m_nHAlign = ParseRichTextHAlignValue(node.attribute(("align")).as_string());
        }
        else if ((lowerNodeName == ("ul")) || (lowerNodeName == ("ol"))) {
            // List container: serves only as a block container and produces no extra visible content
        }
        else if (lowerNodeName == ("li")) {
            // List item: prepend a bullet before the content (solid dot for unordered lists)
            textSlice.m_text = L"\u2022 ";
        }
        else if (lowerNodeName == ("sup")) {
            // Superscript: reduce font size and shift the baseline upward relative to the parent font size
            textSlice.m_fFontScale = 0.8f;
            textSlice.m_fBaselineScale = -0.15f;
        }
        else if (lowerNodeName == ("sub")) {
            // Subscript: reduce font size and shift the baseline downward relative to the parent font size (compensating for the baseline rise caused by the smaller font)
            textSlice.m_fFontScale = 0.8f;
            textSlice.m_fBaselineScale = 0.45f;
        }
        else if (lowerNodeName == ("hr")) {
            // Horizontal rule: has no text content and is drawn on its own line
            textSlice.m_bHorizontalRule = true;
            textSlice.m_textColor = StringUtil::Trim(node.attribute(("color")).as_string());
            bParseChildren = false;
        }
        else if (lowerNodeName == ("img")) {
            // Inline image: the image bottom aligns with the current text baseline
            textSlice.m_imageSrc = StringUtil::Trim(node.attribute(("src")).as_string());
            // Display size (96 DPI); use the image's original size when unspecified; clamp to the valid range to avoid outlier values
            const int32_t nImageWidth = node.attribute(("width")).as_int();
            const int32_t nImageHeight = node.attribute(("height")).as_int();
            if (nImageWidth > 0) {
                textSlice.m_nImageWidth = std::min(nImageWidth, 10000);
            }
            if (nImageHeight > 0) {
                textSlice.m_nImageHeight = std::min(nImageHeight, 10000);
            }
            bParseChildren = false;
        }
        else if (lowerNodeName == ("b")) {
            // Bold text
            textSlice.m_fontInfo.m_bBold = true;
        }
        else if (lowerNodeName == ("i")) {
            // Italic text
            textSlice.m_fontInfo.m_bItalic = true;
        }
        else if ((lowerNodeName == ("del")) || (lowerNodeName == ("s")) || (lowerNodeName == ("strike"))) {
            // Strikethrough text
            textSlice.m_fontInfo.m_bStrikeOut = true;
        }
        else if ( (lowerNodeName == ("ins")) || (lowerNodeName == ("u")) ){
            // Underline
            textSlice.m_fontInfo.m_bUnderline = true;
        }
        else if (lowerNodeName == ("bgcolor")) {
            // Background color
            textSlice.m_bgColor = StringUtil::Trim(node.attribute(("color")).as_string());
        }
        else if (lowerNodeName == ("font")) {
            // Font settings: text color
            textSlice.m_textColor = node.attribute(("color")).as_string();
            textSlice.m_fontInfo.m_fontName = node.attribute(("face")).as_string();
            // Font size is DPI-scaled during parsing (see RichTextImpl::ParseTextSlice); clamp to the valid range here to avoid outlier values
            int32_t nFontSize = node.attribute(("size")).as_int();
            if (nFontSize > 0) {
                textSlice.m_fontInfo.m_fontSize = std::clamp(nFontSize, 1, 512);
            }
        }
        else if (lowerNodeName == ("br")) {
            textSlice.m_text = L"\n";
            // Line break node; no need to recursively traverse child nodes
            bParseChildren = false;
        }
        else {
            // Unknown node: ignore the tag itself but keep its child content, to avoid losing text
            ASSERT(!"Found unknown xml node name!");
            ParseRichTextXmlNode(node, pRichTextImpl, pTextSlice);
            continue;
        }
        if (bParseChildren) {
            // Recurse into child nodes
            ParseRichTextXmlNode(node, pRichTextImpl, &textSlice);
        }
        // Add child nodes to the Control or parent node (note: after std::move, the textSlice object is invalid)
        if (pTextSlice != nullptr) {
            pTextSlice->m_children.emplace_back(std::move(textSlice));
        }
        else {
            // Do not trigger redraws during parsing; SetText performs a unified redraw after parsing to avoid per-node redraws
            pRichTextImpl->AppendTextSlice(std::move(textSlice), false);
        }
    }
    return true;
}

void WindowBuilder::AttachXmlEvent(bool bBubbled, const pugi::xml_node& node, Control* pParent)
{
    ASSERT(pParent != nullptr);
    if (pParent == nullptr) {
        return;
    }
    std::string strType;
    std::string strReceiver;
    std::string strApplyAttribute;
    std::string strName;
    std::string strValue;
    int i = 0;
    for (pugi::xml_attribute attr : node.attributes()) {
        strName = attr.name();
        strValue = attr.value();
        ASSERT_UNUSED_VARIABLE(i != 0 || strName == ("type"));
        ASSERT_UNUSED_VARIABLE(i != 1 || strName == ("receiver"));
        ASSERT_UNUSED_VARIABLE(i != 2 || ((strName == ("applyattribute")) || (strName == ("apply_attribute"))));
        ++i;
        if (strName == ("type") ) {
            strType = strValue;
        }
        else if (strName == ("receiver") ) {
            strReceiver = strValue;
        }
        else if ((strName == ("apply_attribute")) || (strName == ("applyattribute"))) {
            strApplyAttribute = strValue;
        }
    }

    auto typeList = StringUtil::Split(strType, (" "));
    auto receiverList = StringUtil::Split(strReceiver, (" "));
    for (auto itType = typeList.begin(); itType != typeList.end(); itType++) {
        if (receiverList.empty()) {
            receiverList.push_back((""));
        }
        for (auto itReceiver = receiverList.begin(); itReceiver != receiverList.end(); itReceiver++) {
            EventType eventType = EventUtils::StringToEventType(*itType);
            ASSERT(eventType != EventType::kEventNone);// If this assert fires, the event name configured in the XML is incorrect
            if (eventType == EventType::kEventNone) {
                continue;
            }
            auto callback = UiBind(&Control::OnApplyAttributeList, pParent, *itReceiver, strApplyAttribute, std::placeholders::_1);
            if (!bBubbled) {
                pParent->AttachXmlEvent(eventType, callback, 0);
            }
            else {
                pParent->AttachXmlBubbledEvent(eventType, callback, 0);
            }
        }
    }
}

Box* WindowBuilder::ToBox(Control* pControl) const
{
    if (pControl == nullptr) {
        return nullptr;
    }
    Box* pBox = dynamic_cast<Box*>(pControl);
    ASSERT(pBox != nullptr);
    return pBox;
}

std::unique_ptr<Box> WindowBuilder::ToBoxOwned(std::unique_ptr<Control> pControl) const
{
    if (pControl == nullptr) {
        return nullptr;
    }
    Box* pBox = dynamic_cast<Box*>(pControl.get());
    if (pBox == nullptr) {
        return nullptr;
    }
    pControl.release();
    return std::unique_ptr<Box>(pBox);
}

bool WindowBuilder::ParseWindowAttributes(std::map<std::string, std::string>& windowAttributes) const
{
    if (m_xml == nullptr) {
        return false;
    }
    pugi::xml_node root = m_xml->root().first_child();
    ASSERT(!root.empty());
    if (root.empty()) {
        return false;
    }

    std::string strClass = root.name();
    if (strClass == ("Window")) {
        for (pugi::xml_attribute attr : root.attributes()) {
            windowAttributes[attr.name()] = attr.value();
        }
        return true;
    }
    return false;
}

const std::vector<std::string>& WindowBuilder::GetWindowClassList() const
{
    return m_windowClassList;
}

const std::vector<std::string>& WindowBuilder::GetWindowThemeColorList() const
{
    return m_windowThemeColorList;
}

const std::vector<std::string>& WindowBuilder::GetGlobalFontIdList() const
{
    return m_globalFontIdList;
}

} // namespace ui
