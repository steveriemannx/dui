#ifndef UI_CORE_WINDOWBUILDER_H_
#define UI_CORE_WINDOWBUILDER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"

#include <functional>
#include <memory>

namespace pugi
{
    //XML parser related declarations
    class xml_document;
    class xml_node;
}

namespace ui
{

class Box;
class Window;
class Control;
class RichTextSlice;
class RichTextImpl;
class WindowCreateAttributes;
class ColorManager;

/** Callback function for creating controls
 * Legacy compatibility contract: returns an owning raw pointer which is
 * adopted immediately by the caller; prefer OwnedCreateControlCallback for new
 * factories.
 */
typedef std::function<Control* (const std::string&)> CreateControlCallback;

/** Owning control factory callback: returns exclusive ownership by value.
 */
using OwnedCreateControlCallback = std::function<std::unique_ptr<Control>(const std::string&)>;

/** Attribute lists used to support XML preview; some attributes must be removed from the associated window object after previewing to restore the original state
*/
struct XmlPreviewAttributes
{
    /** Attribute list of the Window tag in XML
    */
    std::map<std::string, std::string> m_windowAttributes;

    /** List of Class attributes added under the window during this parsing
    */
    std::vector<std::string> m_windowClassList;

    /** List of ThemeColor attributes added under the window during this parsing
    */
    std::vector<std::string> m_windowThemeColorList;

    /** List of FontId attributes added to global attributes during this parsing
    */
    std::vector<std::string> m_globalFontIdList;
};

/** Parse an XML file and create controls and layout
*/
class DUI_API WindowBuilder
{
public:
    WindowBuilder();
    ~WindowBuilder();

    WindowBuilder(const WindowBuilder&) = delete;
    WindowBuilder& operator = (const WindowBuilder&) = delete;

public:
    /** Parse XML file content
    * @param [in] xmlFileData The file text content; the string must start with the character '<'
    * @param [in] xmlFilePath Optional parameter providing the XML file path; when the XML data contains Include tags, included XML files are looked up relative to this XML path
    * @return Returns true if parsing succeeds; otherwise false
    */
    bool ParseXmlData(const std::string& xmlFileData, const FilePath& xmlFilePath = FilePath());
    bool ParseXmlData(const std::vector<unsigned char>& xmlFileData, const FilePath& xmlFilePath = FilePath());

    /** Parse XML file content
    * @param [in] xmlFilePath Path to the XML file
    * @param [in] windowResPath Window resource subdirectory, used to locate the XML file (when no file path is specified)
    * @return Returns true if parsing succeeds; otherwise false
    */
    bool ParseXmlFile(const FilePath& xmlFilePath, const FilePath& windowResPath = FilePath());

    /** Create the window layout, etc. from a cached XML file or data that has already been parsed (i.e. the result of CreateFromXmlData and CreateFromXmlFile)
    * @param [in] pWindow The associated window; must not be nullptr, because DPI adaptation requires DPI scaling of control sizes, etc.
    * @param [in] pCallback Function that creates controls (or containers) by Class name; used for custom controls
    * @param [in] pParent Parent container; nodes parsed from this XML file become children of the pParent container
    * @param [in] pUserDefinedBox User-defined parent container; nodes parsed from this XML file become children of the pUserDefinedBox container
    * @return If pUserDefinedBox is not nullptr, returns pUserDefinedBox; otherwise returns the first node interface generated after parsing the XML (may be a Control or a Box)
    */
    Control* CreateControls(Window* pWindow,
                            CreateControlCallback pCallback = CreateControlCallback(),
                            Box* pParent = nullptr,
                            Box* pUserDefinedBox = nullptr);

    /** Owning variant of CreateControls for a detached top-level control.
    * @param [in] pWindow The associated window; must not be nullptr
    * @param [in] pCallback Legacy control factory callback; returned raw pointers are adopted immediately
    * @return Exclusive owner of the first top-level control, or nullptr on failure
    */
    std::unique_ptr<Control> CreateControlsOwned(Window* pWindow,
                                                 CreateControlCallback pCallback = CreateControlCallback());

    /** Owning variant of CreateControls for a detached top-level control using an owning factory callback.
    * @param [in] pWindow The associated window; must not be nullptr
    * @param [in] pCallback Control factory callback returning exclusive ownership
    * @return Exclusive owner of the first top-level control, or nullptr on failure
    */
    std::unique_ptr<Control> CreateControlsOwned(Window* pWindow,
                                                 OwnedCreateControlCallback pCallback);

    /** Convert a control into a container; performs internal assertions so that a failed conversion reports an error
    */
    Box* ToBox(Control* pControl) const;

    /** Convert an owned control into an owned container.
    * @param [in] pControl Control owner to convert
    * @return Owner of the converted container, or nullptr when pControl is null or is not a Box (the rejected control is destroyed)
    */
    std::unique_ptr<Box> ToBoxOwned(std::unique_ptr<Control> pControl) const;

    /** Parse window attributes
    *   (Only parses the subset of attributes required to create the window; some window attributes can only be specified at creation time and cannot be modified after the window is created, so they must be read first and passed in when creating the window)
    */
    bool ParseWindowCreateAttributes(Window* pWindow, WindowCreateAttributes& createAttributes);

    /** Parse theme-related data from the current XML
    * @param [out] themeName Theme name
    * @param [out] themeType Theme type
    * @param [out] themeStyle Theme style
    */
    bool ParseThemeInfo(std::string& themeName, std::string& themeType, std::string& themeStyle) const;

    /** Parse color theme data from the current XML and add it to the color manager
    */
    bool ParseThemeColor(ColorManager& colorManager) const;

    /** Read XML file content
    * @param [in] xmlFilePath Path to the XML file
    * @param [in] windowResPath Window resource subdirectory, used to locate the XML file (when no file path is specified)
    * @return Returns the XML file content if reading succeeds (usually UTF-8)
    */
    std::string ReadXmlFileData(const FilePath& xmlFilePath, const FilePath& windowResPath = FilePath()) const;

    /** Get the error message from the most recent parse failure (includes file path, line number, column number and failure reason)
    *  When parsing succeeds, this message is an empty string
    */
    const std::string& GetLastError() const;

public:
    /** Parse window attributes (attribute names are stored in the Map keys and attribute values in the Map values)
    */
    bool ParseWindowAttributes(std::map<std::string, std::string>& windowAttributes) const;

    /** Get the list of Class attributes added under the window during this parsing
    */
    const std::vector<std::string>& GetWindowClassList() const;

    /** Get the list of ThemeColor attributes added under the window during this parsing
    */
    const std::vector<std::string>& GetWindowThemeColorList() const;

    /** Get the list of FontId attributes added to global attributes during this parsing
    */
    const std::vector<std::string>& GetGlobalFontIdList() const;

public:
    /** Parse formatted text content and set it on the RichText Control object
    * @param [in] xmlText Formatted text content
    * @param [in] pControl Interface of the RichText control
    */
    static bool ParseRichTextXmlText(const std::string& xmlText, Control* pControl);

    /** Parse formatted text content and set it on the RichText Control object
    * @param [in] xmlNode XML node corresponding to the formatted text content
    * @param [in] pControl Interface of the RichText control
    * @param [in] pTextSlice Text-slice node interface; if pTextSlice is not nullptr, the parse result of the XML node fills pTextSlice; otherwise it fills pControl
    */
    static bool ParseRichTextXmlNode(const pugi::xml_node& xmlNode, Control* pControl, RichTextSlice* pTextSlice = nullptr);

private:
    /** Parse formatted text content and set it on the RichText Control object
    * @param [in] xmlNode XML node corresponding to the formatted text content
    * @param [in] pControl Interface of the RichText control
    * @param [in] pTextSlice Text-slice node interface; if pTextSlice is not nullptr, the parse result of the XML node fills pTextSlice; otherwise it fills pControl
    */
    static bool ParseRichTextXmlNode(const pugi::xml_node& xmlNode, RichTextImpl* pRichTextImpl, RichTextSlice* pTextSlice = nullptr);

    /** Parse an Include node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    * @return Returns the first created node, which may be a regular control or a container
    */
    Control* ParseIncludeXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow,
                                 std::unique_ptr<Control>* pOwnedReturn = nullptr) const;

    /** Parse a MenuBarItem node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    */
    void ParseMenuBarItemXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow) const;

    /** Parse a PropertyGridGroup node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    */
    void ParsePropertyGridGroupXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow) const;

    /** Parse a CheckComboText node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    */
    void ParseCheckComboTextXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow) const;

    /** Parse a ListCtrl data node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    */
    void ParseListCtrlXmlNode(const pugi::xml_node& node, Control* pParent, Window* pWindow) const;

private:
    /** Parse window attributes (root XML node name: "Window")
    */
    void ParseWindowAttributes(Window* pWindow, const pugi::xml_node& root) const;

    /** Parse shared resource attributes under the window (root XML node name: "Window"); these attributes can only be used by this window
    */
    void ParseWindowShareAttributes(Window* pWindow, const pugi::xml_node& root);

    /** Parse global resource attributes (root XML node name: "Global"); these attributes can be used by all windows
    */
    void ParseGlobalAttributes(const pugi::xml_node& root);

    /** Parse an Include node in global resources: references an XML file in the same directory and registers its global resources (Var/Font/Class/ThemeColor, etc.)
    * @param [in] node Include node in global resources
    */
    void ParseGlobalIncludeXmlNode(const pugi::xml_node& node);

    /** Parse the child nodes of an XML node
    * @param [in] xmlNode XML node
    * @param [in] pParent Parent control; may be a regular control (passed in but unused) or a container (converted to a container when used)
    * @param [in] pWindow The associated window
    * @return Returns the first created node, which may be a regular control or a container
    */
    Control* ParseXmlNodeChildren(const pugi::xml_node& xmlNode, Control* pParent = nullptr, Window* pWindow = nullptr,
                                  std::unique_ptr<Control>* pOwnedReturn = nullptr);

    /** Shared implementation for the raw and owning CreateControls entry points.
     * When pOwnedReturn is non-null, pParent and pUserDefinedBox must be null and
     * the detached top-level control is stored there instead of being released
     * to a raw caller.
     */
    Control* CreateControlsImpl(Window* pWindow,
                                OwnedCreateControlCallback pCallback,
                                Box* pParent,
                                Box* pUserDefinedBox,
                                std::unique_ptr<Control>* pOwnedReturn);

    /** Create a control (or container) based on its Class name.
     * Ownership is returned to the caller until the new control is adopted by a
     * container or tree node.
     */
    std::unique_ptr<Control> CreateControlByClass(const std::string& strControlClass, Window* pWindow);

    /** Create XML events (XML nodes are <Event> or <BubbledEvent>)
    *   Example:
    *   <Option text="Single choice" margin="8,0,0,0" border_round="2,2" valign="center">
    *       <Event type="buttonup" receiver="tree" apply_attribute="multi_select={false}" />
    *   </Option>
    */
    void AttachXmlEvent(bool bBubbled, const pugi::xml_node& node, Control* pParent);

    /** Parse font node
    */
    void ParseFontXmlNode(const pugi::xml_node& xmlNode);

    /** Determine whether the XML file exists
    */
    bool IsXmlFileExists(const FilePath& xmlFilePath, const FilePath& windowResPath = FilePath()) const;

    /** Determine whether a node name is ignored
    */
    bool IsIgnoreNodeName(const std::string& nodeName) const;

private:

    /** XML document object currently being parsed
    */
    std::unique_ptr<pugi::xml_document> m_xml;

    /** Owning callback interface for creating Controls
    */
    OwnedCreateControlCallback m_createControlCallback;

    /** Path of the XML file currently being parsed
    */
    FilePath m_xmlFilePath;

    /** Error message from the most recent parse failure (an empty string indicates successful parsing)
    */
    std::string m_lastError;

private:
    /** List of Class attributes added under the window during this parsing
    */
    std::vector<std::string> m_windowClassList;

    /** List of ThemeColor attributes added under the window during this parsing
    */
    std::vector<std::string> m_windowThemeColorList;

    /** List of FontId attributes added to global attributes during this parsing
    */
    std::vector<std::string> m_globalFontIdList;
};

} // namespace ui

#endif // UI_CORE_WINDOWBUILDER_H_
