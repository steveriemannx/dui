#ifndef UI_CONTROL_PROPERTY_GRID_H_
#define UI_CONTROL_PROPERTY_GRID_H_

#include "dui/Box/VBox.h"
#include "dui/Core/FontManager.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Control/Split.h"
#include "dui/Control/Label.h"
#include "dui/Control/RichText.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/TreeView.h"
#include "dui/Control/Combo.h"
#include "dui/Control/ComboButton.h"
#include "dui/Control/CheckBox.h"
#include "dui/Control/DateTime.h"
#include "dui/Control/IPAddress.h"
#include "dui/Control/HotKey.h"
#include "dui/Utils/FileDialog.h"
#include <memory>
#include <utility>
#include <functional>

namespace ui
{
/** Properties supported by the property grid control
*/
class PropertyGridGroup;
class PropertyGridProperty;
class PropertyGridTextProperty;         //Text and number
class PropertyGridComboProperty;        //Combo box
class PropertyGridFontProperty;         //Font name
class PropertyGridFontSizeProperty;     //Font size
class PropertyGridColorProperty;        //Color
class PropertyGridDateTimeProperty;     //Date and time
class PropertyGridIPAddressProperty;    //IP address
class PropertyGridHotKeyProperty;       //Hot key
class PropertyGridFileProperty;         //File path
class PropertyGridDirectoryProperty;    //Folder
class PropertyGridBoolProperty;         //Boolean value (checkbox)
class PropertyGridNumberProperty;       //Numeric value
class PropertyGridMultiLineTextProperty;//Multi-line text

/** Property parameters (multilingual supported)
*/
struct PropertyGridParam
{
    std::string m_propertyName;     //Property name
    std::string m_propertyNameId;   //Property name ID (multilingual supported)
    std::string m_propertyValue;    //Property value
    std::string m_propertyValueId;  //Property value ID (multilingual supported)
    std::string m_description;      //Property description
    std::string m_descriptionId;    //Property description ID (multilingual supported)
    size_t m_nPropertyData = 0; //User-defined data
};

/** Property grid control
*/
class DUI_API PropertyGrid : public VBox
{
    typedef VBox BaseClass;
public:
    explicit PropertyGrid(Window* pWindow);

    /** Get the control type
    */
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Called when DPI changes; update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, consistent with Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

public:
    /** Set whether to show the header
    * @param [in] bEnable true shows the header, false hides the header
    * @param [in] sLeftColumn Name of the left header column
    * @param [in] sRightColumn Name of the right header column
    * @param [in] bTextId true means the names above are text IDs (multilingual supported), false means plain text
    */
    void SetEnableHeaderCtrl(bool bEnable,
                             const std::string& sLeftColumn = "", 
                             const std::string& sRightColumn = "",
                             bool bTextId = false);
    /** Determine whether the header is currently shown
    */
    bool IsEnableHeaderCtrl() const { return m_bHeaderCtrl; }

    /** Get the Header interface
    */
    Control* GetHeaderCtrl() const { return m_pHeaderCtrl; }

    /** Get the left column in the Header
    */
    Label* GetHeaderLeft() const { return m_pHeaderLeft; }

    /** Get the right column in the Header
    */
    Label* GetHeaderRight() const { return m_pHeaderRight; }

    /** Get the splitter bar in the Header
    */
    Split* GetHeaderSplit() const { return m_pHeaderSplit; }

public:
    /** Add a group
    * @param [in] groupName Group name
    * @param [in] description Group description
    * @param [in] nGroupData User-defined data
    * @return Returns the group interface, which can be used to add properties
    */
    PropertyGridGroup* AddGroup(const std::string& groupName, 
                                const std::string& description = "",
                                size_t nGroupData = 0);

    /** Add a group (multilingual supported)
    * @param [in] groupNameId Group name ID
    * @param [in] descriptionId Group description ID
    * @param [in] nGroupData User-defined data
    * @return Returns the group interface, which can be used to add properties
    */
    PropertyGridGroup* AddGroupById(const std::string& groupNameId, 
                                    const std::string& descriptionId = "",
                                    size_t nGroupData = 0);

    /** Get all groups
    * @param [out] groups Returns the current list of all groups
    */
    void GetGroups(std::vector<PropertyGridGroup*>& groups) const;

    /** Remove a group
    * @param [in] pGroup The group to remove
    */
    bool RemoveGroup(PropertyGridGroup* pGroup);

    /** Remove all groups
    */
    void RemoveAllGroups();

    /** Add a property (created by the caller)
    * @param [in] pGroup The group the property belongs to
    * @param [in] pProperty Property interface
    */
    bool AddProperty(PropertyGridGroup* pGroup, PropertyGridProperty* pProperty);

    /** Add a property (text, number type)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridTextProperty* AddTextProperty(PropertyGridGroup* pGroup,
                                              const std::string& propertyName, 
                                              const std::string& propertyValue,
                                              const std::string& description = "",
                                              size_t nPropertyData = 0);

    /** Add a property (text, number type) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridTextProperty* AddTextPropertyById(PropertyGridGroup* pGroup,
                                                  const std::string& propertyNameId, 
                                                  const std::string& propertyValue,
                                                  const std::string& descriptionId = "",
                                                  size_t nPropertyData = 0,
                                                  bool bPropertyValueId = true);

    /** Add a property (text, number type) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value of this property
    */
    PropertyGridTextProperty* AddTextProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);
    

    /** Add a property (combo box)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridComboProperty* AddComboProperty(PropertyGridGroup* pGroup,
                                                const std::string& propertyName, 
                                                const std::string& propertyValue,
                                                const std::string& description = "",
                                                size_t nPropertyData = 0);

    /** Add a property (combo box) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridComboProperty* AddComboPropertyById(PropertyGridGroup* pGroup,
                                                    const std::string& propertyNameId, 
                                                    const std::string& propertyValue,
                                                    const std::string& descriptionId = "",
                                                    size_t nPropertyData = 0,
                                                    bool bPropertyValueId = true);

    /** Add a property (combo box) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridComboProperty* AddComboProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (font name)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (font name)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridFontProperty* AddFontProperty(PropertyGridGroup* pGroup,
                                              const std::string& propertyName, 
                                              const std::string& propertyValue,
                                              const std::string& description = "",
                                              size_t nPropertyData = 0);

    /** Add a property (font name) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value (font name) or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridFontProperty* AddFontPropertyById(PropertyGridGroup* pGroup,
                                                  const std::string& propertyNameId, 
                                                  const std::string& propertyValue,
                                                  const std::string& descriptionId = "",
                                                  size_t nPropertyData = 0,
                                                  bool bPropertyValueId = true);

    /** Add a property (font name) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridFontProperty* AddFontProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (font size)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (font size)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridFontSizeProperty* AddFontSizeProperty(PropertyGridGroup* pGroup,
                                                      const std::string& propertyName, 
                                                      const std::string& propertyValue,
                                                      const std::string& description = "",
                                                      size_t nPropertyData = 0);

    /** Add a property (font size) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value (font size) or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridFontSizeProperty* AddFontSizePropertyById(PropertyGridGroup* pGroup,
                                                          const std::string& propertyNameId, 
                                                          const std::string& propertyValue,
                                                          const std::string& descriptionId = "",
                                                          size_t nPropertyData = 0,
                                                          bool bPropertyValueId = true);

    /** Add a property (font size) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridFontSizeProperty* AddFontSizeProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (color)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (font size)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridColorProperty* AddColorProperty(PropertyGridGroup* pGroup,
                                                const std::string& propertyName, 
                                                const std::string& propertyValue,
                                                const std::string& description = "",
                                                size_t nPropertyData = 0);

    /** Add a property (color) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridColorProperty* AddColorPropertyById(PropertyGridGroup* pGroup,
                                                    const std::string& propertyNameId, 
                                                    const std::string& propertyValue,
                                                    const std::string& descriptionId = "",
                                                    size_t nPropertyData = 0,
                                                    bool bPropertyValueId = true);

    /** Add a property (color) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridColorProperty* AddColorProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (date and time)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] dateTimeValue Property value (date and time value)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @param [in] editFormat Editing format for the date
    * @return Returns the property interface
    */
    PropertyGridDateTimeProperty* AddDateTimeProperty(PropertyGridGroup* pGroup,
                                                      const std::string& propertyName, 
                                                      const std::string& dateTimeValue,
                                                      const std::string& description = "",
                                                      size_t nPropertyData = 0,
                                                      DateTime::EditFormat editFormat = DateTime::EditFormat::kDateCalendar);

    /** Add a property (date and time) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] dateTimeValue Property value (date and time value) or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] editFormat Editing format for the date
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridDateTimeProperty* AddDateTimePropertyById(PropertyGridGroup* pGroup,
                                                          const std::string& propertyNameId, 
                                                          const std::string& dateTimeValue,
                                                          const std::string& descriptionId = "",
                                                          size_t nPropertyData = 0,
                                                          bool bPropertyValueId = true,
                                                          ui::DateTime::EditFormat editFormat = ui::DateTime::EditFormat::kDateCalendar);

    /** Add a property (date and time) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridDateTimeProperty* AddDateTimeProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param,
                                                      ui::DateTime::EditFormat editFormat = ui::DateTime::EditFormat::kDateCalendar);
   
    /** Add a property (IP address)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridIPAddressProperty* AddIPAddressProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName, 
                                                        const std::string& propertyValue,
                                                        const std::string& description = "",
                                                        size_t nPropertyData = 0);

    /** Add a property (IP address) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridIPAddressProperty* AddIPAddressPropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId, 
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId = "",
                                                            size_t nPropertyData = 0,
                                                            bool bPropertyValueId = true);

    /** Add a property (IP address) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridIPAddressProperty* AddIPAddressProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (hot key)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridHotKeyProperty* AddHotKeyProperty(PropertyGridGroup* pGroup,
                                                  const std::string& propertyName, 
                                                  const std::string& propertyValue,
                                                  const std::string& description = "",
                                                  size_t nPropertyData = 0);

    /** Add a property (hot key) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridHotKeyProperty* AddHotKeyPropertyById(PropertyGridGroup* pGroup,
                                                      const std::string& propertyNameId, 
                                                      const std::string& propertyValue,
                                                      const std::string& descriptionId = "",
                                                      size_t nPropertyData = 0,
                                                      bool bPropertyValueId = true);

    /** Add a property (hot key) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridHotKeyProperty* AddHotKeyProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (file path)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (file path)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @param [in] bOpenFileDialog true opens a file, false saves a file
    * @param [in] fileTypes File types that can be opened or saved in the dialog
    * @param [in] nFileTypeIndex Selected file type, valid range: [0, fileTypes.size())
    * @param [in] defaultExt Default file type, e.g. "doc;docx"
    * @return Returns the property interface
    */
    PropertyGridFileProperty* AddFileProperty(PropertyGridGroup* pGroup,
                                              const std::string& propertyName, 
                                              const std::string& propertyValue,                                              
                                              const std::string& description = "",
                                              size_t nPropertyData = 0,
                                              bool bOpenFileDialog = true,
                                              const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                                              int32_t nFileTypeIndex = -1,
                                              const std::string& defaultExt = "");

    /** Add a property (file path) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value (file path) or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bOpenFileDialog true opens a file, false saves a file
    * @param [in] fileTypes File types that can be opened or saved in the dialog
    * @param [in] nFileTypeIndex Selected file type, valid range: [0, fileTypes.size())
    * @param [in] defaultExt Default file type, e.g. "doc;docx"
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridFileProperty* AddFilePropertyById(PropertyGridGroup* pGroup,
                                                  const std::string& propertyNameId, 
                                                  const std::string& propertyValue,
                                                  const std::string& descriptionId = "",
                                                  size_t nPropertyData = 0,
                                                  bool bPropertyValueId = true,
                                                  bool bOpenFileDialog = true,
                                                  const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                                                  int32_t nFileTypeIndex = -1,
                                                  const std::string& defaultExt = "");

    /** Add a property (file path) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridFileProperty* AddFileProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param,
                                              bool bOpenFileDialog = true,
                                              const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                                              int32_t nFileTypeIndex = -1,
                                              const std::string& defaultExt = "");

    /** Add a property (folder)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridDirectoryProperty* AddDirectoryProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName, 
                                                        const std::string& propertyValue,
                                                        const std::string& description = "",
                                                        size_t nPropertyData = 0);

    /** Add a property (folder) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyNameId Property name ID
    * @param [in] propertyValue Property value or property value ID; see bPropertyValueId
    * @param [in] descriptionId Property description ID
    * @param [in] nPropertyData User-defined data
    * @param [in] bPropertyValueId true means propertyValue is a resource ID for the property value (multilingual supported), false means a plain text value
    * @return Returns the property interface
    */
    PropertyGridDirectoryProperty* AddDirectoryPropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId,
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId = "",
                                                            size_t nPropertyData = 0,
                                                            bool bPropertyValueId = true);

    /** Add a property (folder) (multilingual supported)
    * @param [in] pGroup The group the property belongs to
    * @param [in] param Value setting parameters for this property
    */
    PropertyGridDirectoryProperty* AddDirectoryProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (boolean value, edited with a checkbox)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value ("true"/"false")
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridBoolProperty* AddBoolProperty(PropertyGridGroup* pGroup,
                                              const std::string& propertyName,
                                              const std::string& propertyValue,
                                              const std::string& description = "",
                                              size_t nPropertyData = 0);

    /** Add a property (boolean value) (multilingual supported)
    */
    PropertyGridBoolProperty* AddBoolPropertyById(PropertyGridGroup* pGroup,
                                                  const std::string& propertyNameId,
                                                  const std::string& propertyValue,
                                                  const std::string& descriptionId = "",
                                                  size_t nPropertyData = 0,
                                                  bool bPropertyValueId = false);

    /** Add a property (boolean value) (multilingual supported)
    */
    PropertyGridBoolProperty* AddBoolProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (numeric value)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridNumberProperty* AddNumberProperty(PropertyGridGroup* pGroup,
                                                  const std::string& propertyName,
                                                  const std::string& propertyValue,
                                                  const std::string& description = "",
                                                  size_t nPropertyData = 0);

    /** Add a property (numeric value) (multilingual supported)
    */
    PropertyGridNumberProperty* AddNumberPropertyById(PropertyGridGroup* pGroup,
                                                      const std::string& propertyNameId,
                                                      const std::string& propertyValue,
                                                      const std::string& descriptionId = "",
                                                      size_t nPropertyData = 0,
                                                      bool bPropertyValueId = false);

    /** Add a property (numeric value) (multilingual supported)
    */
    PropertyGridNumberProperty* AddNumberProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Add a property (multi-line text, submitted with Ctrl+Enter)
    * @param [in] pGroup The group the property belongs to
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @return Returns the property interface
    */
    PropertyGridMultiLineTextProperty* AddMultiLineTextProperty(PropertyGridGroup* pGroup,
                                                                const std::string& propertyName,
                                                                const std::string& propertyValue,
                                                                const std::string& description = "",
                                                                size_t nPropertyData = 0);

    /** Add a property (multi-line text) (multilingual supported)
    */
    PropertyGridMultiLineTextProperty* AddMultiLineTextPropertyById(PropertyGridGroup* pGroup,
                                                                    const std::string& propertyNameId,
                                                                    const std::string& propertyValue,
                                                                    const std::string& descriptionId = "",
                                                                    size_t nPropertyData = 0,
                                                                    bool bPropertyValueId = false);

    /** Add a property (multi-line text) (multilingual supported)
    */
    PropertyGridMultiLineTextProperty* AddMultiLineTextProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param);

    /** Set the width of the left column
    * @param [in] nLeftColumnWidth Width of the left column
    * @param [in] bNeedDpiScale Whether to DPI-scale the column width value
    */
    void SetLeftColumnWidth(int32_t nLeftColumnWidth, bool bNeedDpiScale);

    /** Get the width of the left column
    */
    int32_t GetLeftColumnWidth() const;

    /** Set the font ID of the property value (normal state)
    */
    void SetPropertyNormalFontId(const std::string& fontId);

    /** Get the font ID of the property value (normal state)
    */
    std::string GetPropertyNormalFontId() const;

    /** Set the font ID of the property value (modified state)
    */
    void SetPropertyModifiedFontId(const std::string& fontId);

    /** Get the font ID of the property value (modified state)
    */
    std::string GetPropertyModifiedFontId() const;

public:
    /** Set whether to show the description area
    */
    void SetEnableDescriptionArea(bool bEnable);

    /** Determine whether to show the description area
    */
    bool IsEnableDescriptionArea() const { return m_bDescriptionArea; }

    /** Set the height of the description area
    * @param [in] nHeight Height value
    * @param [in] bNeedDpiScale Whether to DPI-scale the column width value
    */
    void SetDescriptionAreaHeight(int32_t nHeight, bool bNeedDpiScale);

    /** Get the current height of the description area
    */
    int32_t GetDescriptionAreaHeight() const;

    /** Get the description control interface
    */
    RichText* GetDescriptionArea() const { return m_pDescriptionArea; }

    /** Splitter bar interface for the description control
    *   @return Returns the splitter bar pointer below the description area, or nullptr if the `dui_property_grid_description_area_split` child control is not declared in XML
    */
    Split* GetDescriptionAreaSplit() const { return m_pDescriptionAreaSplit; }

    /** Whether the description area is available (the dui_property_grid_description_area child control is declared in XML)
    */
    bool IsDescriptionArea() const { return m_bDescriptionArea; }

public:
    /** Get the tree control interface of the property grid (used to manage data)
    */
    TreeView* GetTreeView() const { return m_pTreeView; }

    /** Width of horizontal grid lines
    * @param [in] nLineWidth Width of grid lines; 0 means horizontal grid lines are not displayed
    * @param [in] bNeedDpiScale If true, the width needs DPI scaling
    */
    void SetRowGridLineWidth(float fLineWidth, bool bNeedDpiScale);
    float GetRowGridLineWidth() const;

    /** Color of horizontal grid lines
    * @param [in] color Color of horizontal grid lines
    */
    void SetRowGridLineColor(const std::string& color);
    std::string GetRowGridLineColor() const;

    /** Width of vertical grid lines
    * @param [in] nLineWidth Width of grid lines; 0 means vertical grid lines are not displayed
    * @param [in] bNeedDpiScale If true, the width needs DPI scaling
    */
    void SetColumnGridLineWidth(float nLineWidth, bool bNeedDpiScale);
    float GetColumnGridLineWidth() const;

    /** Color of vertical grid lines
    * @param [in] color Color of vertical grid lines
    */
    void SetColumnGridLineColor(const std::string& color);
    std::string GetColumnGridLineColor() const;

    /** Class of the header
    */
    void SetHeaderClass(const std::string& headerClass);
    std::string GetHeaderClass() const;

    /** Class of groups
    */
    void SetGroupClass(const std::string& groupClass);
    std::string GetGroupClass() const;

    /** Class of the group text control
    */
    void SetGroupLabelClass(const std::string& groupLabelClass);
    std::string GetGroupLabelClass() const;

    /** Class of properties
    */
    void SetPropertyClass(const std::string& propertyClass);
    std::string GetPropertyClass() const;

    /** Class of the property name text control
    */
    void SetPropertyNameLabelClass(const std::string& propertyNameLabelClass);
    std::string GetPropertyNameLabelClass() const;

    /** Class of the property value text control
    */
    void SetPropertyValueLabelClass(const std::string& propertyValueLabelClass);
    std::string GetPropertyValueLabelClass() const;

    /** Class of the property edit box (text-type properties)
    */
    void SetPropertyEditClass(const std::string& editClass);
    std::string GetPropertyEditClass() const;

    /** Class of the property combo box
    */
    void SetPropertyComboClass(const std::string& comboClass);
    std::string GetPropertyComboClass() const;

    /** Class of the color combo box button
    */
    void SetPropertyComboButtonClass(const std::string& comboButtonClass);
    std::string GetPropertyComboButtonClass() const;

    /** Class of the date and time control
    */
    void SetPropertyDateTimeClass(const std::string& dateTimeClass);
    std::string GetPropertyDateTimeClass() const;

    /** Class of the IP address control
    */
    void SetPropertyIPAddressClass(const std::string& ipAddressClass);
    std::string GetPropertyIPAddressClass() const;

    /** Class of the hot key control
    */
    void SetPropertyHotKeyClass(const std::string& hotKeyClass);
    std::string GetPropertyHotKeyClass() const;

    /** Class of buttons in property values (browse buttons for file/directory properties)
    */
    void SetPropertyButtonClass(const std::string& buttonClass);
    std::string GetPropertyButtonClass() const;

    /** Class of numeric spin buttons (in order: container, up button, down button, comma-separated)
    */
    void SetPropertySpinClass(const std::string& spinClass);
    std::string GetPropertySpinClass() const;

    /** Class of the checkbox used by boolean properties
    */
    void SetPropertyCheckBoxClass(const std::string& checkBoxClass);
    std::string GetPropertyCheckBoxClass() const;

    /** Class of the edit box used by multi-line text properties
    */
    void SetPropertyMultiLineEditClass(const std::string& editClass);
    std::string GetPropertyMultiLineEditClass() const;

    /** Listen to all property value change events (args.pSender is the property control that changed)
    * Note: Property value change events bubble up from property controls; implemented internally using AttachBubbledEvent
    */
    void AttachValueChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachBubbledEvent(kEventValueChanged, callback, callbackID); }

    /** Expand all groups
    */
    void ExpandAllGroups();

    /** Collapse all groups
    */
    void CollapseAllGroups();

    /** Set the expansion state of all groups
    * @param [in] bExpand true expands, false collapses
    */
    void SetExpandAllGroups(bool bExpand);

    /** Sort properties by property name (properties within the same group are sorted)
    * @param [in] bAscending true sorts ascending, false sorts descending
    */
    void SortProperties(bool bAscending = true);

    /** Set whether to show the property description when hovering over a property name
    */
    void SetShowDescriptionToolTip(bool bShow);
    bool IsShowDescriptionToolTip() const { return m_bShowDescriptionToolTip; }

    /** Set the filter keyword (filters by property name or group name; empty means no filtering)
    */
    void SetFilterText(const std::string& filterText);
    std::string GetFilterText() const { return m_filterText.c_str(); }

    /** Whether to enable the filter box (requires a search box control in the configuration file)
    */
    bool IsFilterEnabled() const { return m_pSearchBox != nullptr; }

    /** Show or hide the filter box (requires a search box control in the configuration file)
    * @param [in] bEnable true shows the filter box, false hides the filter box
    */
    void SetEnableFilterBox(bool bEnable);

    /** Whether the filter box is currently visible
    */
    bool IsFilterBoxVisible() const;

    /** Show a hint message in the description area (for example, an error message for failed property value validation)
    * @param [in] message Hint message; when empty, restores the description of the currently selected item
    */
    void ShowDescriptionMessage(const std::string& message);

    /** Reset all property values to their default values
    */
    void ResetAllValues();

    /** Whether any property has been modified
    */
    bool IsModified() const;

    /** Get all modified properties
    */
    void GetModifiedProperties(std::vector<PropertyGridProperty*>& properties) const;

    /** Save the current values of all properties to an XML file
    */
    bool SaveValuesToFile(const FilePath& filePath) const;

    /** Load property values from an XML file
    */
    bool LoadValuesFromFile(const FilePath& filePath);

    /** Automatically adjust the left column width according to the current language (using the widest text among all property names)
    * @param [in] nMinWidth Minimum column width (in pixels); values <= 0 mean no limit
    * @param [in] nMaxWidth Maximum column width (in pixels); values <= 0 mean no limit
    * @param [in] nExtraWidth Extra width added (in pixels), used for icons and right-side padding
    * @return Returns the adjusted left column width (in pixels)
    */
    int32_t AutoAdjustLeftColumnWidth(int32_t nMinWidth = 0, int32_t nMaxWidth = 0, int32_t nExtraWidth = 24);

protected:
    /** Initialization function
     */
    virtual void OnInit() override;

    /** Draw child controls
    */
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;

    /** Draw grid lines
    */
    void PaintGridLines(IRender* pRender);

    /** Called when the language changes; refresh content related to UI text display
    * @param [in] bRedraw true means the implementation should redraw internally; false means the control does not need to redraw internally and the caller will trigger redraw
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** Called when the scroll position of the tree control changes
    */
    void OnTreeViewScrollPosChanged();

public:
    /** Refresh the content displayed in the description area (based on the currently selected group or property)
    */
    void UpdateDescriptionArea();

protected:

    /** Event handler for dragging the list header to change column width
    */
    void OnHeaderColumnResized();

    /** Adjust the column width of a property node
    */
    void ResizePropertyColumn(TreeNode* pPropertyNode, int32_t nLeftColumnWidth);

    /** Update the hover tooltips of all property name controls (showing property descriptions)
    */
    void UpdateDescriptionToolTips();

    /** Get the currently selected property (returns nullptr when no property is selected)
    */
    PropertyGridProperty* GetSelectedProperty() const;

private:
    /** Get the left column width value
    */
    int32_t GetLeftColumnWidthValue() const;

    /** Add a property (internal implementation; centrally handles resource cleanup if adding fails after creation)
    */
    template<typename TProperty, typename... TArgs>
    TProperty* AddPropertyImpl(PropertyGridGroup* pGroup, const PropertyGridParam& param, TArgs&&... args)
    {
        // Keep ownership until the property tree adopts the new node; on rejection the unique_ptr destroys it
        std::unique_ptr<TProperty> pProperty = std::make_unique<TProperty>(GetWindow(), param, std::forward<TArgs>(args)...);
        if (!AddProperty(pGroup, pProperty.get())) {
            return nullptr;
        }
        return pProperty.release();
    }

private:
    /** Configuration XML file
    */
    UiString m_configXml;

private:
    /** Whether to show the Header
    */
    bool m_bHeaderCtrl;

    /** Header interface (non-owning; owned by the PropertyGrid XML child tree)
    */
    Control* m_pHeaderCtrl;

    /** Left column in the Header (non-owning; owned by the PropertyGrid XML child tree)
    */
    Label* m_pHeaderLeft;

    /** Right column in the Header (non-owning; owned by the PropertyGrid XML child tree)
    */
    Label* m_pHeaderRight;

    /** Splitter bar in the Header (non-owning; owned by the PropertyGrid XML child tree)
    */
    Split* m_pHeaderSplit;

    /** Width of the left column
    */
    int32_t m_nLeftColumnWidth;

private:
    /** Splitter bar of the description control (non-owning; owned by the PropertyGrid XML child tree)
    */
    Split* m_pDescriptionAreaSplit;

    /** Description control (non-owning; owned by the PropertyGrid XML child tree)
    */
    RichText* m_pDescriptionArea;

    /** Whether to show the description area
    */
    bool m_bDescriptionArea;

private:
    /** Tree control interface of the property grid (non-owning; owned by the PropertyGrid XML child tree)
    */
    TreeView* m_pTreeView;

    /** Index of the currently selected group or property (used to refresh the description area display)
    */
    size_t m_nSelectedItemIndex;

    /** Class of the header
    */
    UiString m_headerClass;

    /** Class of groups
    */
    UiString m_groupClass;

    /** Class of groups
    */
    UiString m_groupLabelClass;

    /** Class of properties
    */
    UiString m_propertyClass;

    /** Class of the property name text control
    */
    UiString m_propertyNameLabelClass;

    /** Class of the property value text control
    */
    UiString m_propertyValueLabelClass;

    /** Class of the property edit box (text-type properties)
    */
    UiString m_propertyEditClass;

    /** Class of the property combo box
    */
    UiString m_propertyComboClass;

    /** Class of the color combo box button
    */
    UiString m_propertyComboButtonClass;

    /** Class of the date and time control
    */
    UiString m_propertyDateTimeClass;

    /** Class of the IP address control
    */
    UiString m_propertyIPAddressClass;

    /** Class of the hot key control
    */
    UiString m_propertyHotKeyClass;

    /** Class of buttons in property values
    */
    UiString m_propertyButtonClass;

    /** Class of numeric spin buttons
    */
    UiString m_propertySpinClass;

    /** Class of the checkbox used by boolean properties
    */
    UiString m_propertyCheckBoxClass;

    /** Class of the edit box used by multi-line text properties
    */
    UiString m_propertyMultiLineEditClass;

    /** Whether to show the property description when hovering over a property name
    */
    bool m_bShowDescriptionToolTip;

    /** Whether to show the filter box
    */
    bool m_bEnableFilterBox;

    /** Whether the filter box visibility has been explicitly set (used to override the initial state in the configuration file)
    */
    bool m_bEnableFilterBoxSet;

    /** Filter keyword (empty means no filtering)
    */
    UiString m_filterText;

    /** Filter box control (effective when a search box control is declared in the configuration file)
    */
    ControlPtrT<RichEdit> m_pSearchBox;

private:
    /** Font ID of the property value (normal state)
    */
    UiString m_propertyNormalFontId;

    /** Font ID of the property value (modified state)
    */
    UiString m_propertyModifiedFontId;

private:
    /** Width of horizontal grid lines
    */
    float m_fRowGridLineWidth;

    /** Color of horizontal grid lines
    */
    UiString m_rowGridLineColor;

    /** Width of vertical grid lines
    */
    float m_fColumnGridLineWidth;

    /** Color of vertical grid lines
    */
    UiString m_columnGridLineColor;
};

/** Group of the property grid, basic structure
*   <PropertyGridGroup>
*        <HBox>
*            <LabelBox/>
*        </HBox>
*   </PropertyGridGroup>
*/
class DUI_API PropertyGridGroup : public TreeNode
{
    typedef TreeNode BaseClass;
public:
    /** Construct a group
    * @param [in] pWindow Associated window
    */
    explicit PropertyGridGroup(Window* pWindow);

    /** Construct a group (multilingual not supported)
    * @param [in] groupName Group name
    * @param [in] description Group description
    * @param [in] nGroupData User-defined data
    */
    PropertyGridGroup(Window* pWindow,
                      const std::string& groupName,
                      const std::string& description = "",
                      size_t nGroupData = 0);

    /** Construct a group (multilingual supported)
    * @param [in] bGroupNameId true means groupName is a language ID (multilingual supported), false means plain text
    * @param [in] groupName Group name
    * @param [in] bDescriptionId true means description is a language ID (multilingual supported), false means plain text
    * @param [in] description Group description
    * @param [in] nGroupData User-defined data
    */
    PropertyGridGroup(Window* pWindow,
                      bool bGroupNameId,
                      const std::string& groupName,
                      bool bDescriptionId,
                      const std::string& description,
                      size_t nGroupData = 0);

public:
    /** Get the property name
    */
    std::string GetGroupName() const;

    /** Set the property name text
    */
    void SetGroupName(const std::string& groupName);

    /** Get the property name ID
    */
    std::string GetGroupNameId() const;

    /** Set the property name text ID
    */
    void SetGroupNameId(const std::string& groupNameId);

    /** Get the group description
    */
    std::string GetDescription() const;

    /** Set the group description property
    */
    void SetDescription(const std::string& description);

    /** Get the group description ID
    */
    std::string GetDescriptionId() const;

    /** Set the group description property ID
    */
    void SetDescriptionId(const std::string& descriptionId);

    /** Get user-defined data
    */
    size_t GetGroupData() const { return m_nGroupData; }

    /** Set user-defined data
    */
    void SetGroupData(size_t nGroupData) { m_nGroupData = nGroupData; }

    /** Get the display control for the property name
    */
    LabelBox* GetLabelBox() const { return m_pLabelBox.get(); }

    /** Get all properties in the group
    * @param [out] properties Returns the current list of all groups
    */
    void GetProperties(std::vector<PropertyGridProperty*>& properties) const;

    /** Remove a property from this group
    * @param [in] pProperty Property interface to remove
    */
    bool RemoveProperty(PropertyGridProperty* pProperty);

    /** Remove all properties from this group
    */
    void RemoveAllProperties();

    /** Set the read-only state of all properties in this group (batch interface)
    * @param [in] bReadOnly true means read-only, false means editable
    */
    void SetReadOnly(bool bReadOnly);

    /** Whether this group is read-only
    */
    bool IsReadOnly() const { return m_bReadOnly; }

    /** Enable or disable all properties in this group (batch interface)
    * @param [in] bEnable true enables, false disables (disabled properties are not editable and are displayed in gray)
    */
    void SetEnableProperties(bool bEnable);

    /** Whether properties in this group are enabled
    */
    bool IsPropertiesEnabled() const { return m_bPropertiesEnabled; }

    /** Set the associated property page interface
    */
    void SetPropertyGrid(PropertyGrid* pPropertyGrid);

    /** Get the associated property page interface
    */
    PropertyGrid* GetPropertyGrid() const;

protected:
    /** Initialization function
     */
    virtual void OnInit() override;

private:
    /** Associated property page interface
    */
    ControlPtrT<PropertyGrid> m_pPropertyGrid;

    /** Group name
    */
    UiString m_groupName;

    /** Multilingual ID of the group name
    */
    UiString m_groupNameId;

    /** Group description
    */
    UiString m_description;

    /** Multilingual ID of the group description
    */
    UiString m_descriptionId;

    /** User-defined data
    */
    size_t m_nGroupData;

    /** Display control for the property name
    */
    ControlPtrT<LabelBox> m_pLabelBox;

    /** Whether this group is read-only
    */
    bool m_bReadOnly;

    //Whether properties in this group are enabled
    bool m_bPropertiesEnabled;
};

/** Property type
*/
enum class PropertyGridPropertyType
{
    kNone,        //No specific type; base class
    kText,        //Plain text
    kCombo,        //Combo box
    kFont,        //Font name
    kFontSize,  //Font size
    kColor,        //Color
    kDateTime,    //Date and time
    kIPAddress,    //IP address
    kHotKey,    //Hot key
    kFile,        //File path
    kDirectory,    //Folder
    kBool,          //Boolean value (edited with a checkbox)
    kNumber,        //Numeric value (integer or floating point)
    kMultiLineText, //Multi-line text
    kCustom        //User-defined type, for example a custom subclass
};

/** Property of the property grid, basic structure
*   <PropertyGridProperty>
*        <HBox>
*            <LabelBox/>
*            <LabelBox/>
*        </HBox>
*   </PropertyGridProperty>
*/
class DUI_API PropertyGridProperty: public TreeNode
{
    typedef TreeNode BaseClass;
    friend class PropertyGrid;
public:
    /** Construct a property
    * @param [in] pWindow Associated window
    */
    explicit PropertyGridProperty(Window* pWindow);

    /** Construct a property (multilingual not supported)
    * @param [in] pWindow Associated window
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridProperty(Window* pWindow, 
                         const std::string& propertyName,
                         const std::string& propertyValue,
                         const std::string& description = "",
                         size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridProperty(Window* pWindow,
                         bool bPropertyNameId,
                         const std::string& propertyName,
                         bool bPropertyValueId,
                         const std::string& propertyValue,
                         bool bDescriptionId,
                         const std::string& description,
                         size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const 
    { 
        return PropertyGridPropertyType::kNone; 
    }

    /** Get the property name
    */
    std::string GetPropertyName() const;

    /** Set the property name
    */
    void SetPropertyName(const std::string& propertyName);

    /** Get the property name ID (multilingual supported)
    */
    std::string GetPropertyNameId() const;

    /** Set the property name ID (multilingual supported)
    */
    void SetPropertyNameId(const std::string& propertyNameId);

    /** Get the property value (original value)
    */
    std::string GetPropertyValue() const;

    /** Set the property value (original value)
    */
    void SetPropertyValue(const std::string& propertyValue);

    /** Get the property value ID (original value) (multilingual supported)
    */
    std::string GetPropertyValueId() const;

    /** Set the property value ID (original value) (multilingual supported)
    */
    void SetPropertyValueId(const std::string& propertyValueId);

    /** Whether a property value ID is currently being used
    */
    bool UsingPropertyValueId() const;

    /** Set the property's default value (if not set, "Reset" restores the original value)
    */
    void SetDefaultValue(const std::string& defaultValue);
    std::string GetDefaultValue() const;

    /** Reset the property value to the default value (restores the original value if no default is set) and clear the "modified" display state
    */
    virtual void ResetPropertyValue();

    /** Whether the property value has been modified (current value differs from original value)
    */
    bool IsModified() const;

    /** Set the property value validation function
    * @param [in] validator Validation function: takes the new property value; an empty return value means validation passed, otherwise it returns an error message
    */
    void SetValueValidator(std::function<std::string(const std::string&)> validator);

    /** Get the message from the most recent validation failure (empty when validation passed)
    */
    std::string GetLastErrorText() const;

    /** Get the property description
    */
    std::string GetDescription() const;

    /** Set the property description
    */
    void SetDescription(const std::string& description);

    /** Get the property description ID (multilingual supported)
    */
    std::string GetDescriptionId() const;

    /** Set the property description ID (multilingual supported)
    */
    void SetDescriptionId(const std::string& descriptionId);

    /** Get user-defined data
    */
    size_t GetPropertyData() const { return m_nPropertyData; }

    /** Set user-defined data
    */
    void SetPropertyData(size_t nPropertyData) { m_nPropertyData = nPropertyData; }

    /** Get the container control holding the property name and value; can be used to set background color etc.
    */
    HBox* GetHBox() const { return m_pHBox.get(); }

    /** Get the display control for the property name; its parent control is GetHBox()
    */
    LabelBox* GetLabelBoxLeft() const { return m_pLabelBoxLeft.get(); }

    /** Get the display control for the property value; its parent control is GetHBox()
    */
    LabelBox* GetLabelBoxRight() const { return m_pLabelBoxRight.get(); }

    /** Set read-only mode
    */
    void SetReadOnly(bool bReadOnly);

    /** Whether read-only mode is enabled
    */
    bool IsReadOnly() const { return m_bReadOnly; }

    /** Get the new property value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const;

    /** Set the current property value (simulates an edit result; used for loading configuration etc.)
    * @param [in] newValue New property value
    * @return Returns true if set successfully, false if blocked by read-only state or the validation function
    */
    virtual bool SetPropertyNewValue(const std::string& newValue);

    /** Set the associated property page interface
    */
    void SetPropertyGrid(PropertyGrid* pPropertyGrid);

    /** Get the associated property page interface
    */
    PropertyGrid* GetPropertyGrid() const;

    /** Listen to property value change events (notifies property value changes as text)
    * @param [in] callback Callback to bind; wParam is (WPARAM)&oldText, lParam is (LPARAM)&newText, and oldText and newText are both std::string
    * @param [in] callbackID ID corresponding to the callback (used to remove the callback)
    */
    void AttachValueChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

protected:
    /** Initialization function
     */
    virtual void OnInit() override;

    /** Message handler (intercepts the Enter key to enter edit state)
    * @param [in] msg Message content
    */
    virtual void HandleEvent(const EventArgs& msg) override;

    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool /*bEnable*/) {}

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool /*bShow*/, bool /*bCancel*/) { return nullptr; }

    /** The old property value has changed
    */
    virtual void OnPropertyValueChanged() {}

    /** The property value has changed (triggered by editing)
    * @param [in] oldText Old text content
    * @param [in] newText New text content
    * @return Returns true to continue triggering property value change events, false to block them
    */
    virtual bool OnPropertyTextChanged(const std::string& /*oldText*/, const std::string& /*newText*/) { return true; }

    /** The scroll bar scrolled (used to handle positioning of popup child windows)
    */
    virtual void OnScrollPosChanged() {}

    /** Get Margin.right of the edit control (to avoid the scroll bar covering the edit control)
    */
    int32_t GetEditControlMarginRight() const;

    /** Get the style Class of the property value edit control (prefers the style configured in PropertyGrid)
    * @param [in] defaultClass Default Class used when none is configured
    */
    std::string GetValueEditorClass(const std::string& defaultClass) const;

    /** Get the style Class of buttons in property values (prefers the style configured in PropertyGrid)
    * @param [in] defaultClass Default Class used when none is configured
    */
    std::string GetValueButtonClass(const std::string& defaultClass) const;

    /** Get the style Class of numeric spin buttons (prefers the style configured in PropertyGrid)
    * @param [in] defaultClass Default Class used when none is configured
    */
    std::string GetValueSpinClass(const std::string& defaultClass) const;

protected:
    /** Set the property value text (display control); used to update the display control text after editing the property
    * @param [in] text Text content
    * @param [in] bChanged Whether to mark as changed
    * @param [in] bTriggerEvent Whether to trigger the change event (callback)
    * @return Returns true if set successfully, false if blocked by the validation function (display content has been restored to the original value)
    */
    bool SetPropertyText(const std::string& text, bool bChanged, bool bTriggerEvent = true);

    /** Get the property value text (display control)
    */
    std::string GetPropertyText() const;

    /** Set the text color of the property value (display control)
    * @param [in] text Text content
    */
    void SetPropertyTextColor(const std::string& textColor);

    /** Move focus to the property value text display control
    */
    void SetPropertyFocus();

    /** Enter edit state: show and focus the edit control (also handles the edit control's right margin)
    */
    void BeginEdit();

    /** End edit state
    * @param [in] bCancel true cancels editing (restores the original value), false applies the edit result
    * @param [in] bMoveFocus true moves focus back to the property value display control
    */
    void FinishEdit(bool bCancel, bool bMoveFocus = true);

    /** Update whether the property value display control participates in TAB key navigation
    * @param [in] bEditing true means editing is in progress (during editing this property does not participate in TAB navigation, to avoid TAB returning to this property)
    */
    void UpdateValueLabelTabStop(bool bEditing);

    /** Add a control to the property value's LabelBox
    */
    bool AddPropertySubItem(Control* pControl);

    /** Remove a control from the property value's LabelBox
    */
    bool RemovePropertySubItem(Control* pControl);

    /** Determine whether the property value's LabelBox contains a control
    */
    bool HasPropertySubItem(Control* pControl) const;

private:
    /** Update the property value's display text and font (does not trigger events or perform validation)
    * @param [in] text Text content to display
    * @param [in] bChanged true displays with the "modified" font, false displays with the normal font
    */
    void UpdatePropertyDisplayText(const std::string& text, bool bChanged);

private:
    /** Default value of the property
    */
    UiString m_defaultValue;

    /** Property value validation function
    */
    std::function<std::string(const std::string&)> m_valueValidator;

    /** Message from the most recent validation failure
    */
    UiString m_lastErrorText;

private:
    /** Associated property page interface
    */
    ControlPtrT<PropertyGrid> m_pPropertyGrid;

    /** Property name
    */
    UiString m_propertyName;

    /** Property name ID
    */
    UiString m_propertyNameId;

    /** Property value
    */
    UiString m_propertyValue;

    /** Property value ID
    */
    UiString m_propertyValueId;

    /** Property description
    */
    UiString m_description;

    /** Property description ID
    */
    UiString m_descriptionId;

    /** User-defined data
    */
    size_t m_nPropertyData;

    /** Container control holding the property name and value
    */
    ControlPtrT<HBox> m_pHBox;

    /** Display control for the property name
    */
    ControlPtrT<LabelBox> m_pLabelBoxLeft;

    /** Display control for the property value
    */
    ControlPtrT<LabelBox> m_pLabelBoxRight;

    /** Read-only mode
    */
    bool m_bReadOnly;
};

/** Text-type property: edited with RichEdit
*/
class DUI_API PropertyGridTextProperty : public PropertyGridProperty
{
    typedef PropertyGridProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridTextProperty(Window* pWindow,
                             const std::string& propertyName,
                             const std::string& propertyValue,
                             const std::string& description = "",
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridTextProperty(Window* pWindow,
                             bool bPropertyNameId,
                             const std::string& propertyName,
                             bool bPropertyValueId,
                             const std::string& propertyValue,
                             bool bDescriptionId,
                             const std::string& description,
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridTextProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kText;
    }

    /** Get the new property value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const override;

    /** Set the current value of the property (simulates an edit result)
    */
    virtual bool SetPropertyNewValue(const std::string& newValue) override;

    /** Reset the property value to the default value
    */
    virtual void ResetPropertyValue() override;

    /** Get the edit box control
    */
    RichEdit* GetRichEdit() const { return m_pRichEdit.get(); }

    /** Set new text
    * @param [in] newText New text content
    * @return Returns true if set successfully, false if blocked by read-only state or the validation function
    */
    bool SetNewTextValue(const std::string& newText);

    /** Set password mode (displays ***)
     * @param[in] bPasswordMode Set to true to display *** in the control, false to display normal content
     */
    void SetPasswordMode(bool bPasswordMode);

    /** Whether password mode is enabled
    */
    bool IsPasswordMode() const { return m_bPasswordMode; }

    /** Set whether Spin control is supported
    * @param [in] bEnable true supports the Spin control, false does not support the Spin control
    * @param [in] nMin Sets the minimum numeric value
    * @param [in] nMax Sets the maximum numeric value; if nMin and nMax are both 0, no minimum or maximum is set
    */
    void SetEnableSpin(bool bEnable, int64_t nMin = 0, int64_t nMax = 0);

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

    /** Called when the language changes; refresh content related to UI text display
    * @param [in] bRedraw true means the implementation should redraw internally; false means the control does not need to redraw internally and the caller will trigger redraw
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** The old property value has changed
    */
    virtual void OnPropertyValueChanged() override;

    /** Convert text in the edit box to text in the property value display control (returns it unchanged by default)
    * @param [in] editText Text in the edit box
    */
    virtual std::string ConvertToDisplayText(const std::string& editText) const;

private:
    /** Edit box control (used to modify the property)
    */
    ControlPtrT<RichEdit> m_pRichEdit;

    /** Old value before editing
    */
    UiString m_oldText;

    /** Password mode
    */
    bool m_bPasswordMode;

    /** Whether it has been edited
    */
    bool m_bTextEdited;

    /** Real text content of the property (displayed as a mask in password mode; stores the real value here)
    */
    UiString m_realText;

    /** Whether the Spin control is enabled
    */
    bool m_bSpinEnable;

    /** Minimum value of the Spin control
    */
    int64_t m_nSpinMin;

    /** Maximum value of the Spin control
    */
    int64_t m_nSpinMax;
};

/** Combo box-type property: edited with Combo
*/
class DUI_API PropertyGridComboProperty : public PropertyGridProperty
{
    typedef PropertyGridProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridComboProperty(Window* pWindow, 
                              const std::string& propertyName,
                              const std::string& propertyValue,
                              const std::string& description = "",
                              size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridComboProperty(Window* pWindow,
                              bool bPropertyNameId,
                              const std::string& propertyName,
                              bool bPropertyValueId,
                              const std::string& propertyValue,
                              bool bDescriptionId,
                              const std::string& description,
                              size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridComboProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kCombo;
    }

    /** Get the new property value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const override;

    /** Add a combo box option
    * @param [in] optionText Content of the combo box list item
    * @return Returns the index of the item
    */
    size_t AddOption(const std::string& optionText);

    /** Add a combo box option (multilingual supported)
    * @param [in] optionTextId Content ID of the combo box list item
    * @return Returns the index of the item
    */
    size_t AddOptionById(const std::string& optionTextId);

    /** Get the format of the combo box options
    */
    size_t GetOptionCount() const;

    /** Get the text of a combo box item
    * @param [in] nIndex Item index, valid range: [0, GetOptionCount())
    */
    std::string GetOption(size_t nIndex) const;

    /** Set data associated with an item
    * @param [in] nIndex Item index, valid range: [0, GetOptionCount())
    * @param [in] nOptionData Associated data
    */
    void SetOptionData(size_t nIndex, size_t nOptionData);

    /** Get data associated with an item
    * @param [in] nIndex Item index, valid range: [0, GetOptionCount())
    */
    size_t GetOptionData(size_t nIndex) const;

    /** Get whether items have associated data
    * @param [in] nIndex Item index, valid range: [0, GetOptionCount())
    */
    bool HasOptionData(size_t nIndex) const;

    /** Remove the specified item
    * @param [in] nIndex Item index, valid range: [0, GetOptionCount())
    */
    bool RemoveOption(size_t nIndex);

    /** Remove all items
    */
    void RemoveAllOptions();

    /** Get the currently selected item index
    * @return Returns the current selected item index (returns Box::InvalidIndex if no valid index exists)
     */
    size_t GetCurSel() const;

    /** Select an item and trigger the selection event
    * @param [in] nIndex Index of the item to select, valid range: [0, GetOptionCount())
    * @param [in] bTriggerEvent true triggers the change event, false does not trigger it
    * @return Returns true on success, otherwise false
     */
    bool SetCurSel(size_t nIndex, bool bTriggerEvent = true);

    /** Set to list mode
    * @param [in] bListMode true means text editing is not supported and only selection from the drop-down list is allowed; false means editing and selection are both allowed
    */
    void SetComboListMode(bool bListMode);

    /** Synchronize list option content to the display text (keep selection and display consistent)
    * @param [in] bTriggerEvent Whether to trigger property value change events when the property value differs from its original value
    */
    void UpdateEditText(bool bTriggerEvent);

    /** Whether currently in edit state
    */
    bool IsComboEditing() const;

    /** Get the combo box interface
    */
    Combo* GetCombo() const { return m_pCombo.get(); }

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

    /** The scroll bar scrolled (used to handle positioning of popup child windows)
    */
    virtual void OnScrollPosChanged() override;

    /** Called when the language changes; refresh content related to UI text display
    * @param [in] bRedraw true means the implementation should redraw internally; false means the control does not need to redraw internally and the caller will trigger redraw
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** The old property value has changed
    */
    virtual void OnPropertyValueChanged() override;

private:
    /** Combo box options (stored temporarily until the edit control is created, then replayed into the combo box)
    */
    struct ComboOption
    {
        UiString m_text;
        UiString m_textId;
        size_t m_nData = 0;
        bool m_bHasData = false;
    };

    /** Replay the temporarily stored options into the combo box control
    */
    void ApplyComboOptions();

    /** Combo box interface
    */
    ControlPtrT<Combo> m_pCombo;

    /** Original display text before editing (to support cancelling edits)
    */
    UiString m_oldText;

    /** Original selected list item before editing
    */
    size_t m_oldSelItem;

    /** Whether to trigger an edit operation
    */
    bool m_bComboEdited;

    /** Whether currently in edit state
    */
    bool m_bComboEditing;

    /** Combo box option list (kept in sync with options in the combo box control)
    */
    std::vector<ComboOption> m_optionList;

    /** Currently selected list item (stored temporarily until the edit control is created)
    */
    size_t m_curSel;

    /** Whether list mode is enabled
    */
    bool m_bListMode;
};

/** Font name property
*/
class DUI_API PropertyGridFontProperty : public PropertyGridComboProperty
{
    typedef PropertyGridComboProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (original font name)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridFontProperty(Window* pWindow,
                             const std::string& propertyName,
                             const std::string& propertyValue,
                             const std::string& description = "",
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridFontProperty(Window* pWindow,
                             bool bPropertyNameId,
                             const std::string& propertyName,
                             bool bPropertyValueId,
                             const std::string& propertyValue,
                             bool bDescriptionId,
                             const std::string& description,
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridFontProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kFont;
    }

    /** Get the new font value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const override;

    /** Whether to validate whether the font name is valid (font names in the list are valid, others are invalid)
    * @param [in] bValidation true checks whether the new value is valid (default), false does not check
    */
    void SetFontNameValidation(bool bValidation);

protected:

    /** Initialization function
     */
    virtual void OnInit() override;

    /** The property value has changed (triggered by editing)
    * @param [in] oldText Old text content
    * @param [in] newText New text content
    * @return Returns true to continue triggering property value change events, false to block them
    */
    virtual bool OnPropertyTextChanged(const std::string& oldText, const std::string& newText) override;

private:
    /** Font list
    */
    std::vector<std::string> m_fontNameList;

    /** Whether property value validity is currently being validated
    */
    bool m_bCheckingNewValue;

    /** Whether to check whether the font name is valid
    */
    bool m_bFontNameValidation;
};

/** Font size property
*/
class DUI_API PropertyGridFontSizeProperty : public PropertyGridComboProperty
{
    typedef PropertyGridComboProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (original font name)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridFontSizeProperty(Window* pWindow, 
                                 const std::string& propertyName,
                                 const std::string& propertyValue,
                                 const std::string& description = "",
                                 size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridFontSizeProperty(Window* pWindow,
                                 bool bPropertyNameId,
                                 const std::string& propertyName,
                                 bool bPropertyValueId,
                                 const std::string& propertyValue,
                                 bool bDescriptionId,
                                 const std::string& description,
                                 size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridFontSizeProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kFontSize;
    }

    /** Get the new font size value, display value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const override;

public:
    /** Set the font size list (can override the built-in default list); font size values are not DPI-scaled
    * @param [in] fontSizeList Font size list
    */
    void SetFontSizeList(const std::vector<FontSizeInfo>& fontSizeList);

    /** Get the font size list; font size values are not DPI-scaled
    * @param [out] fontSizeList Font size list
    */
    void GetFontSizeList(std::vector<FontSizeInfo>& fontSizeList) const;

    /** Get the font size list; font size values have been DPI-scaled
    * @param [out] fontSizeList Font size list
    */
    void GetDpiFontSizeList(std::vector<FontSizeInfo>& dpiFontSizeList) const;

    /** Repopulate the font list (remove existing values and fill in new values)
    */
    void UpdateFontSizeOptionList();

    /** Whether to validate whether the font size is valid (font sizes in the list are valid, others are invalid)
    * @param [in] bValidation true checks whether the new value is valid (default), false does not check
    */
    void SetFontSizeValidation(bool bValidation);

public:
    /** Get the font size value as a float without DPI adaptation
    * @return If selected from the list, returns a non-empty value; if not selected from the list, returns empty
    */
    std::string GetFontSize() const;

    /** Get the font size value as a float with DPI adaptation applied
    * @return If selected from the list, returns a non-empty value; if not selected from the list, returns empty
    */
    std::string GetDpiFontSize() const;

    /** Get the font size value corresponding to a font size display name, as a float without DPI adaptation
    * @param [in] fontSizeName For example: "Size 5"
    */
    std::string GetFontSize(const std::string& fontSizeName) const;

    /** Get the font size value corresponding to a font size display name, as a float without DPI adaptation
    * @param [in] fontSizeNameId Language ID of the font name
    */
    std::string GetFontSizeById(const std::string& fontSizeNameId) const;

    /** Get the font size value corresponding to a font size display name, as a float with DPI adaptation applied
    * @param [in] fontSizeName For example: "Size 5"
    */
    std::string GetDpiFontSize(const std::string& fontSizeName) const;

    /** Get the font size value corresponding to a font size display name, as a float with DPI adaptation applied
    * @param [in] fontSizeNameId Language ID of the font name
    */
    std::string GetDpiFontSizeById(const std::string& fontSizeNameId) const;

protected:

    /** Initialization function
     */
    virtual void OnInit() override;

    /** Called when the language changes; refresh content related to UI text display
    * @param [in] bRedraw true means the implementation should redraw internally; false means the control does not need to redraw internally and the caller will trigger redraw
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

    /** Called when DPI changes; update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, consistent with Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** The property value has changed (triggered by editing)
    * @param [in] oldText Old text content
    * @param [in] newText New text content
    * @return Returns true to continue triggering property value change events, false to block them
    */
    virtual bool OnPropertyTextChanged(const std::string& oldText, const std::string& newText) override;

private:
    /** Font size (populated into the List)
    */
    std::vector<FontSizeInfo> m_fillFontSizeList;

    /** Font size (externally set)
    */
    std::vector<FontSizeInfo> m_externfontSizeList;

    /** Whether property value validity is currently being validated
    */
    bool m_bCheckingNewValue;

    /** Whether to check whether the font size is valid
    */
    bool m_bFontSizeValidation;
};

/** Color property
*/
class DUI_API PropertyGridColorProperty : public PropertyGridProperty
{
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (original font name)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridColorProperty(Window* pWindow, 
                              const std::string& propertyName,
                              const std::string& propertyValue,
                              const std::string& description = "",
                              size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridColorProperty(Window* pWindow,
                              bool bPropertyNameId,
                              const std::string& propertyName,
                              bool bPropertyValueId,
                              const std::string& propertyValue,
                              bool bDescriptionId,
                              const std::string& description,
                              size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridColorProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kColor;
    }

    /** Get the color picker control interface
    */
    ComboButton* GetComboButton() const { return m_pComboButton.get(); }

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

    /** The scroll bar scrolled (used to handle positioning of popup child windows)
    */
    virtual void OnScrollPosChanged() override;

public:
    /** Reset the property value to the default value
    */
    virtual void ResetPropertyValue() override;

private:
    /** Initialize the color Combo button
    */
    void InitColorCombo();

    /** Show the color picker window
    */
    void ShowColorPicker();

    /** Set the selected color
    */
    void OnSelectColor(const std::string& color);

    /** Draw child controls (draws the current color swatch to the right of the property value)
    */
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;

private:
    /** Color picker control
    */
    ControlPtrT<ComboButton> m_pComboButton;

    /** Old value
    */
    UiString m_oldColor;
};

/** Date and time property (only available on Windows)
*/
class DUI_API PropertyGridDateTimeProperty : public PropertyGridProperty
{
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] dateTimeValue Date and time value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @param [in] editFormat Date and time format
    */
    PropertyGridDateTimeProperty(Window* pWindow, 
                                 const std::string& propertyName,
                                 const std::string& dateTimeValue,
                                 const std::string& description = "",
                                 size_t nPropertyData = 0,
                                 DateTime::EditFormat editFormat = DateTime::EditFormat::kDateCalendar);


    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bDateTimeValueId true means dateTimeValue is a text ID, false means plain text
    * @param [in] dateTimeValue Date and time value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    * @param [in] editFormat Date and time format
    */
    PropertyGridDateTimeProperty(Window* pWindow,
                                 bool bPropertyNameId,
                                 const std::string& propertyName,
                                 bool bDateTimeValueId,
                                 const std::string& dateTimeValue,
                                 bool bDescriptionId,
                                 const std::string& description,
                                 size_t nPropertyData = 0,
                                 DateTime::EditFormat editFormat = DateTime::EditFormat::kDateCalendar);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    * @param [in] editFormat Date and time format
    */
    PropertyGridDateTimeProperty(Window* pWindow, const PropertyGridParam& param,
                                 DateTime::EditFormat editFormat = DateTime::EditFormat::kDateCalendar);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kDateTime;
    }

    /** Get the date and time control interface
    */
    DateTime* GetDateTime() const { return m_pDateTime.get(); }

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

    /** The scroll bar scrolled (used to handle positioning of popup child windows)
    */
    virtual void OnScrollPosChanged() override;

private:
    /** Date and time control interface
    */
    ControlPtrT<DateTime> m_pDateTime;

    /** Date and time format
    */
    DateTime::EditFormat m_editFormat;

    /** Value before editing started (used to restore when cancelling editing)
    */
    UiString m_oldText;
};

/** IP address property
*/
class DUI_API PropertyGridIPAddressProperty : public PropertyGridProperty
{
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridIPAddressProperty(Window* pWindow, 
                                  const std::string& propertyName,
                                  const std::string& propertyValue,
                                  const std::string& description = "",
                                  size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridIPAddressProperty(Window* pWindow,
                                  bool bPropertyNameId,
                                  const std::string& propertyName,
                                  bool bPropertyValueId,
                                  const std::string& propertyValue,
                                  bool bDescriptionId,
                                  const std::string& description,
                                  size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridIPAddressProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kIPAddress;
    }

    /** Get the IP address control interface
    */
    IPAddress* GetIPAddress() const { return m_pIPAddress.get(); }

    /** Set a new IP address
    * @param [in] newIP New IP address
    */
    void SetNewIPAddressValue(const std::string& newIP);

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

private:
    /** IP address control
    */
    ControlPtrT<IPAddress> m_pIPAddress;

    /** Value before editing started (used to restore when cancelling editing)
    */
    UiString m_oldText;
};

/** Hot key property
*/
class DUI_API PropertyGridHotKeyProperty : public PropertyGridProperty
{
public:
    /** Construct a property
    @param [in] propertyName Property name
    @param [in] propertyValue Property value
    @param [in] description Property description
    @param [in] nPropertyData User-defined data
    */
    PropertyGridHotKeyProperty(Window* pWindow, 
                               const std::string& propertyName,
                               const std::string& propertyValue,
                               const std::string& description = "",
                               size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridHotKeyProperty(Window* pWindow,
                               bool bPropertyNameId,
                               const std::string& propertyName,
                               bool bPropertyValueId,
                               const std::string& propertyValue,
                               bool bDescriptionId,
                               const std::string& description,
                               size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridHotKeyProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kHotKey;
    }

    /** Get the hot key control interface
    */
    HotKey* GetHotKey() const { return m_pHotKey.get(); }

protected:
    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    * @param [in] bShow true shows the edit control, false hides the edit control
    * @param [in] bCancel true cancels editing, false applies editing
    * @return Returns the edit control interface
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

private:
    /** Hot key control
    */
    ControlPtrT<HotKey> m_pHotKey;

    /** Value before editing started (used to restore when cancelling editing)
    */
    UiString m_oldText;

    /** Hot key value before editing started [generated by MAKEWORD(wVirtualKeyCode, wModifiers)], used to determine whether the value changed
    */
    uint16_t m_nOldHotKeyValue = 0;
};

/** File path property
*/
class DUI_API PropertyGridFileProperty : public PropertyGridTextProperty
{
    typedef PropertyGridTextProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (file path)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    * @param [in] bOpenFileDialog true opens a file, false saves a file
    * @param [in] fileTypes File types that can be opened or saved in the dialog
    * @param [in] nFileTypeIndex Selected file type, valid range: [0, fileTypes.size())
    * @param [in] defaultExt Default file type, e.g. "doc;docx"
    */
    PropertyGridFileProperty(Window* pWindow, 
                             const std::string& propertyName,
                             const std::string& propertyValue,
                             const std::string& description = "",
                             size_t nPropertyData = 0,
                             bool bOpenFileDialog = true,
                             const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                             int32_t nFileTypeIndex = -1,
                             const std::string& defaultExt = "");


    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    * @param [in] bOpenFileDialog true opens a file, false saves a file
    * @param [in] fileTypes File types that can be opened or saved in the dialog
    * @param [in] nFileTypeIndex Selected file type, valid range: [0, fileTypes.size())
    * @param [in] defaultExt Default file type, e.g. "doc;docx"
    */
    PropertyGridFileProperty(Window* pWindow,
                            bool bPropertyNameId,
                            const std::string& propertyName,
                            bool bPropertyValueId,
                            const std::string& propertyValue,
                            bool bDescriptionId,
                            const std::string& description,
                            size_t nPropertyData = 0,
                            bool bOpenFileDialog = true,
                            const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                            int32_t nFileTypeIndex = -1,
                            const std::string& defaultExt = "");

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    * @param [in] bOpenFileDialog true opens a file, false saves a file
    * @param [in] fileTypes File types that can be opened or saved in the dialog
    * @param [in] nFileTypeIndex Selected file type, valid range: [0, fileTypes.size())
    * @param [in] defaultExt Default file type, e.g. "doc;docx"
    */
    PropertyGridFileProperty(Window* pWindow, const PropertyGridParam& param,
                             bool bOpenFileDialog = true,
                             const std::vector<FileDialog::FileType>& fileTypes = std::vector<FileDialog::FileType>(),
                             int32_t nFileTypeIndex = -1,
                             const std::string& defaultExt = "");

protected:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kFile;
    }

    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Browse button clicked
    */
    virtual void OnBrowseButtonClicked();

private:
    /** Browse button
    */
    ControlPtrT<Button> m_pBrowseBtn;

    /** true opens a file, false saves a file
    */
    bool m_bOpenFileDialog;

    /** File type filter
    */
    std::vector<FileDialog::FileType> m_fileTypes;

    /** Index of the selected file type
    */
    int32_t m_nFileTypeIndex;

    /** Default file type
    */
    std::string m_defaultExt;
};

/** Folder property
*/
class DUI_API PropertyGridDirectoryProperty : public PropertyGridTextProperty
{
    typedef PropertyGridTextProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value (folder path)
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridDirectoryProperty(Window* pWindow, 
                                  const std::string& propertyName,
                                  const std::string& propertyValue,
                                  const std::string& description = "",
                                  size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridDirectoryProperty(Window* pWindow,
                                  bool bPropertyNameId,
                                  const std::string& propertyName,
                                  bool bPropertyValueId,
                                  const std::string& propertyValue,
                                  bool bDescriptionId,
                                  const std::string& description,
                                  size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridDirectoryProperty(Window* pWindow, const PropertyGridParam& param);

protected:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kDirectory;
    }

    /** Set whether an edit box control is allowed
    * @param [in] bEnable true allows an edit box control, false disallows an edit box control
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Browse button clicked
    */
    virtual void OnBrowseButtonClicked();

private:
    /** Browse button
    */
    ControlPtrT<Button> m_pBrowseBtn;
};

/** Boolean-type property: edited with a checkbox
*/
class DUI_API PropertyGridBoolProperty : public PropertyGridProperty
{
    typedef PropertyGridProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value ("true" or "false")
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridBoolProperty(Window* pWindow,
                             const std::string& propertyName,
                             const std::string& propertyValue,
                             const std::string& description = "",
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridBoolProperty(Window* pWindow,
                             bool bPropertyNameId,
                             const std::string& propertyName,
                             bool bPropertyValueId,
                             const std::string& propertyValue,
                             bool bDescriptionId,
                             const std::string& description,
                             size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridBoolProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kBool;
    }

    /** Get the new property value (modified property value; returns original value if unmodified)
    */
    virtual std::string GetPropertyNewValue() const override;

    /** Set the current value of the property (simulates an edit result)
    */
    virtual bool SetPropertyNewValue(const std::string& newValue) override;

    /** Set the boolean value
    * @param [in] bValue Boolean value
    * @param [in] bTriggerEvent Whether to trigger property value change events
    * @return Returns true if set successfully, false if blocked by read-only state or the validation function
    */
    bool SetBoolValue(bool bValue, bool bTriggerEvent = true);

    /** Get the boolean value (parsed from the currently displayed value)
    */
    bool GetBoolValue() const;

    /** Get the checkbox control
    */
    CheckBox* GetCheckBox() const { return m_pCheckBox.get(); }

    /** Reset the property value to the default value
    */
    virtual void ResetPropertyValue() override;

protected:
    /** Set whether an edit box control is allowed
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

private:
    /** Checkbox control (used to modify the property)
    */
    ControlPtrT<CheckBox> m_pCheckBox;

    /** Old value before editing
    */
    bool m_bOldValue;
};

/** Numeric-type property: edited with RichEdit; supports configurable value range, precision and Spin step
*/
class DUI_API PropertyGridNumberProperty : public PropertyGridTextProperty
{
    typedef PropertyGridTextProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridNumberProperty(Window* pWindow,
                               const std::string& propertyName,
                               const std::string& propertyValue,
                               const std::string& description = "",
                               size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridNumberProperty(Window* pWindow,
                               bool bPropertyNameId,
                               const std::string& propertyName,
                               bool bPropertyValueId,
                               const std::string& propertyValue,
                               bool bDescriptionId,
                               const std::string& description,
                               size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridNumberProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kNumber;
    }

    /** Set the numeric value range and precision
    * @param [in] bInteger true means integer (default), false means floating point
    * @param [in] fMin Minimum value
    * @param [in] fMax Maximum value
    * @param [in] nPrecision Number of decimal places (effective for floating point; range [0,6])
    * @param [in] fStep Step size (effective for integer types when the Spin control is enabled)
    */
    void SetNumberRange(bool bInteger, double fMin, double fMax, int32_t nPrecision = 0, double fStep = 1.0);

    /** Whether it is an integer type
    */
    bool IsInteger() const { return m_bInteger; }

    /** Set the current value of the property (simulates an edit result; normalized by range and precision)
    */
    virtual bool SetPropertyNewValue(const std::string& newValue) override;

protected:
    /** Set whether an edit box control is allowed
    */
    virtual void EnableEditControl(bool bEnable) override;

    /** Show or hide the edit box control
    */
    virtual Control* ShowEditControl(bool bShow, bool bCancel) override;

private:
    /** Normalize numeric text by range and precision (returns an empty string for invalid input)
    */
    std::string FormatNumberText(const std::string& text) const;

private:
    /** Whether it is an integer type
    */
    bool m_bInteger;

    /** Whether the value range has been set (no range limit when not set)
    */
    bool m_bRangeSet;

    /** Minimum value
    */
    double m_fMin;

    /** Maximum value
    */
    double m_fMax;

    /** Number of decimal places (effective for floating point)
    */
    int32_t m_nPrecision;

    /** Step size (effective for integer types when the Spin control is enabled)
    */
    double m_fStep;
};

/** Multi-line text property: edited with a multi-line RichEdit (Enter inserts a newline, Ctrl+Enter submits)
*/
class DUI_API PropertyGridMultiLineTextProperty : public PropertyGridTextProperty
{
    typedef PropertyGridTextProperty BaseClass;
public:
    /** Construct a property
    * @param [in] propertyName Property name
    * @param [in] propertyValue Property value
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridMultiLineTextProperty(Window* pWindow,
                                      const std::string& propertyName,
                                      const std::string& propertyValue,
                                      const std::string& description = "",
                                      size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] bPropertyNameId true means propertyName is a text ID, false means plain text
    * @param [in] propertyName Property name
    * @param [in] bPropertyValueId true means propertyValue is a text ID, false means plain text
    * @param [in] propertyValue Property value
    * @param [in] bDescriptionId true means description is a text ID, false means plain text
    * @param [in] description Property description
    * @param [in] nPropertyData User-defined data
    */
    PropertyGridMultiLineTextProperty(Window* pWindow,
                                      bool bPropertyNameId,
                                      const std::string& propertyName,
                                      bool bPropertyValueId,
                                      const std::string& propertyValue,
                                      bool bDescriptionId,
                                      const std::string& description,
                                      size_t nPropertyData = 0);

    /** Construct a property (multilingual supported)
    * @param [in] pWindow Associated window
    * @param [in] param Associated parameters
    */
    PropertyGridMultiLineTextProperty(Window* pWindow, const PropertyGridParam& param);

public:
    /** Get the property type
    */
    virtual PropertyGridPropertyType GetPropertyType() const override
    {
        return PropertyGridPropertyType::kMultiLineText;
    }

protected:
    /** Initialization function
    */
    virtual void OnInit() override;

    /** Convert edited text to display text (multi-line text converted to a single-line preview)
    */
    virtual std::string ConvertToDisplayText(const std::string& editText) const override;
};

}//namespace ui

#endif //UI_CONTROL_PROPERTY_GRID_H_
