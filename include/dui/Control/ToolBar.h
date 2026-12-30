#ifndef UI_CONTROL_TOOL_BAR_H_
#define UI_CONTROL_TOOL_BAR_H_

#include "dui/Box/HBox.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Control/Button.h"
#include "dui/Control/CheckBox.h"
#include "dui/Control/Line.h"
#include <functional>
#include <vector>

namespace ui
{

/** Toolbar control
*   It is derived from HBox and hosts a row of tool buttons, separator lines and similar elements; it is a common
*   shell element of editors / IDEs / office software.
*
*   Main capabilities:
*   1. Child controls are arranged horizontally, retaining all layout capabilities of HBox;
*   2. Tool item management: dynamically create tool items via AddToolButton / AddToolCheckBox / AddToolSeparator,
*      supporting removal and lookup by name and setting checked/enabled/visible state, without requiring the application layer to manually new + AddItem;
*   3. Tool item events: AttachToolItemClick / AttachToolItemCheckedChanged receive click and checked-state changes in a unified way;
*   4. Overflow collection (overflow): when the available width is insufficient and trailing child controls do not fit, those child controls are automatically hidden,
*      and a "More" button is shown at the right end; clicking that button pops up a flyout listing the collected items,
*      and when the user clicks an item in the flyout, the same tool item callback is invoked as for a direct click;
*      the application layer is also notified via the OverflowItemActivatedEvent callback (compatible with legacy usage).
*
*   The XML node name is "ToolBar" and it inherits all attributes of HBox.
*/
class DUI_API ToolBar : public HBox
{
    typedef HBox BaseClass;
public:
    explicit ToolBar(Window* pWindow);
    virtual ~ToolBar() override;

public:
    /// Overrides of the base class interface for custom behavior; see the Control / Box documentation for the details
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void SetPos(UiRect rc) override;

    /** Overrides the child-adding interface: Button/CheckBox added statically in XML are also automatically bound to tool item events
    */
    virtual bool AddItem(Control* pControl) override;
    virtual bool AddItemAt(Control* pControl, size_t iIndex) override;

public:
    /** Prototype of the callback invoked when an overflow item is activated (clicked with the mouse)
    * @param [in] itemName Name of the clicked control (that is, the name attribute of the child control)
    */
    typedef std::function<void(const std::string& itemName)> OverflowItemActivatedEvent;

    /** Registers the callback invoked when an overflow item is activated
    * @param [in] callback Callback function
    */
    void AttachOverflowItemActivated(OverflowItemActivatedEvent callback);

    /** Clears all callback functions
    */
    void ClearOverflowItemActivated();

    /** Prototype of the callback invoked when a tool item is clicked (mouse click / keyboard activation / overflow flyout activation)
     * @param [in] itemName Control name of the tool item (name attribute)
    */
    typedef std::function<void(const std::string& itemName)> ToolItemClickEvent;

    /** Registers the callback for tool item clicks
     * @param [in] callback Callback function
    */
    void AttachToolItemClick(ToolItemClickEvent callback);

    /** Clears the callback for tool item clicks
    */
    void ClearToolItemClick();

    /** Prototype of the callback invoked when a tool item's checked state changes (CheckBox type only)
     * @param [in] itemName Control name of the tool item (name attribute)
     * @param [in] bChecked Checked state after the change
    */
    typedef std::function<void(const std::string& itemName, bool bChecked)> ToolItemCheckedChangedEvent;

    /** Registers the callback for tool item checked-state changes
     * @param [in] callback Callback function
    */
    void AttachToolItemCheckedChanged(ToolItemCheckedChangedEvent callback);

    /** Clears the callback for tool item checked-state changes
    */
    void ClearToolItemCheckedChanged();

public:
    /** Sets the default style Class used when dynamically creating tool buttons (empty means no style)
    */
    void SetToolClass(const std::string& strClass);
    std::string GetToolClass() const;

    /** Sets the default style Class used when dynamically creating checkable tool items (empty uses GetToolClass())
    */
    void SetToolCheckBoxClass(const std::string& strClass);
    std::string GetToolCheckBoxClass() const;

    /** Sets the default style Class used when dynamically creating separators (empty means no style)
    */
    void SetToolSeparatorClass(const std::string& strClass);
    std::string GetToolSeparatorClass() const;

public:
    /** Adds a tool button
     * @param [in] strName Control name; generated automatically if empty (tool_1, tool_2, ...); adding fails if it duplicates an existing tool item name
     * @param [in] strText Button text; when bTextId is true, this is a multi-language ID
     * @param [in] strClass Style Class; empty uses GetToolClass()
     * @param [in] bTextId Whether to resolve strText as a multi-language ID
     * @return Returns the pointer to the created button (can be used to further set icon/size etc.); returns nullptr on failure
    */
    Button* AddToolButton(const std::string& strName, const std::string& strText,
                          const std::string& strClass = std::string(), bool bTextId = false);

    /** Adds a checkable tool item (CheckBox, using the selected state to represent checked)
     * @param [in] strName Control name; generated automatically if empty; adding fails if it duplicates an existing tool item name
     * @param [in] strText Text; when bTextId is true, this is a multi-language ID
     * @param [in] bChecked Whether initially checked
     * @param [in] strClass Style Class; empty uses GetToolCheckBoxClass(), and if still empty falls back to GetToolClass()
     * @param [in] bTextId Whether to resolve strText as a multi-language ID
     * @return Returns the pointer to the created check control; returns nullptr on failure
    */
    CheckBox* AddToolCheckBox(const std::string& strName, const std::string& strText,
                              bool bChecked = false, const std::string& strClass = std::string(),
                              bool bTextId = false);

    /** Adds a vertical separator
     * @param [in] strName Control name; generated automatically if empty; adding fails if it duplicates an existing tool item name
     * @param [in] strClass Style Class; empty uses GetToolSeparatorClass()
     * @return Returns the pointer to the created separator control; returns nullptr on failure
    */
    Line* AddToolSeparator(const std::string& strName = std::string(), const std::string& strClass = std::string());

    /** Adds any control as a tool item
     *   If the control is a Button (including CheckBox), tool item click/checked events are automatically bound
     * @param [in] pControl Control pointer (on success, ToolBar manages its lifetime)
     * @param [in] strName Control name; generated automatically if empty; adding fails if it duplicates an existing tool item name
     * @return Returns true on success, false on failure (on failure the caller still owns the control)
    */
    bool AddTool(Control* pControl, const std::string& strName = std::string());

    /** Inserts any control as a tool item at the specified position
     * @param [in] nIndex Tool item index (excluding the internal "More" button); appended to the end if out of range
     * @param [in] pControl Control pointer (on success, ToolBar manages its lifetime)
     * @param [in] strName Control name; generated automatically if empty
    */
    bool InsertTool(size_t nIndex, Control* pControl, const std::string& strName = std::string());

public:
    /** Number of tool items (excluding the internal "More" button)
    */
    size_t GetToolCount() const;

    /** Gets the tool item at the specified index (excluding the internal "More" button); returns nullptr if out of range
    */
    Control* GetToolAt(size_t nIndex) const;

    /** Finds a tool item by name; returns nullptr if not found
    */
    Control* FindTool(const std::string& strName) const;

    /** Gets the tool item index (excluding the internal "More" button); returns Box::InvalidIndex if not found
    */
    size_t GetToolIndex(const std::string& strName) const;

    /** Whether a tool item with the specified name exists
    */
    bool HasTool(const std::string& strName) const;

public:
    /** Removes a tool item by name (the control is destroyed)
    */
    bool RemoveTool(const std::string& strName);

    /** Removes a tool item by index (the control is destroyed); the index excludes the internal "More" button
    */
    bool RemoveToolAt(size_t nIndex);

    /** Removes all tool items (retaining the internal "More" button)
    */
    void RemoveAllTools();

public:
    /** Sets the checked state of a tool item (effective for CheckBox type only)
     * @param [in] strName Tool item name
     * @param [in] bChecked Whether checked
     * @param [in] bTriggerEvent Whether to trigger the ToolItemCheckedChanged callback (does not trigger the click callback)
     * @return Returns true if found and set successfully
    */
    bool SetToolChecked(const std::string& strName, bool bChecked, bool bTriggerEvent = false);

    /** Gets the checked state of a tool item (effective for CheckBox type only); returns false for non-checkable types
    */
    bool IsToolChecked(const std::string& strName) const;

    /** Sets whether a tool item is enabled
    */
    bool SetToolEnabled(const std::string& strName, bool bEnabled);

    /** Gets whether a tool item is enabled
    */
    bool IsToolEnabled(const std::string& strName) const;

    /** Sets whether a tool item is visible (hidden items do not participate in overflow collection)
    */
    bool SetToolVisible(const std::string& strName, bool bVisible);

    /** Gets whether a tool item is visible
    */
    bool IsToolVisible(const std::string& strName) const;

public:
    /** Sets whether overflow collection is enabled (enabled by default)
    */
    void SetOverflowEnabled(bool bEnabled);
    bool IsOverflowEnabled() const;

    /** Sets the style Class name of the "more" button (a style from global.xml; an empty string means no style)
    */
    void SetOverflowButtonClass(const std::string& strClass);
    std::string GetOverflowButtonClass() const;

    /** Sets the width of the "more" button (pixels; 0 means the width follows the content)
    */
    void SetOverflowButtonWidth(int32_t nWidth);
    int32_t GetOverflowButtonWidth() const;

    /** Sets the text shown by the "more" button (">>" by default)
    */
    void SetOverflowButtonText(const std::string& strText);
    std::string GetOverflowButtonText() const;

    /** Whether child controls are currently collected (hidden) automatically
    */
    bool IsOverflowing() const;

private:
    /** Creates the "more" button (idempotent: it is not created twice)
    */
    void CreateOverflowButton();

    /** Computes and applies the overflow handling (called while laying out)
    * @param [in] rc Layout area of this control
    */
    void UpdateOverflow(const UiRect& rc);

    /** Pops up the flyout list of the collected items
    */
    void ShowOverflowFlyout();

    /** Fires the overflow item activated callbacks
    */
    void FireOverflowItemActivated(const std::string& itemName);

    /** Fires the callback for tool item clicks
    */
    void FireToolItemClick(const std::string& itemName);

    /** Fires the callback for tool item checked-state changes
    */
    void FireToolItemCheckedChanged(const std::string& itemName, bool bChecked);

    /** Activates a tool item (click / keyboard / overflow flyout)
     *   Button dispatches the click callback directly; CheckBox first toggles the checked state, then dispatches click and checked callbacks
    */
    void ActivateTool(Control* pControl);

    /** Binds tool item events for Button / CheckBox (does not bind twice)
    */
    void BindToolEvents(Control* pControl);

    /** Generates an unused tool item name
    */
    std::string MakeToolName() const;

    /** Validates whether a name is available (empty or unused)
    */
    bool IsToolNameAvailable(const std::string& strName) const;

    /** Removes the specified control from the automatically collected list (to avoid dangling pointers)
    */
    void ForgetHiddenItem(Control* pControl);

    /** Determines whether a control is a child control of the current container (excluding the internal "More" button)
    */
    bool IsChildControl(Control* pControl) const;

    /** Decides whether a collection contains a control
    */
    static bool ContainsItem(const std::vector<Control*>& items, Control* pControl);

private:
    //Whether the overflow handling is enabled
    bool m_bOverflowEnabled;

    //"More" button
    ControlPtr m_pOverflowButton;

    //Style Class name of the "more" button
    UiString m_overflowButtonClass;

    //Width of the "more" button (0 means the width follows the content)
    int32_t m_nOverflowButtonWidth;

    //Text shown by the "more" button
    UiString m_overflowButtonText;

    //Default Class for dynamically created tool buttons
    UiString m_toolClass;

    //Default Class for dynamically created checkable tool items
    UiString m_toolCheckBoxClass;

    //Default Class for dynamically created separators
    UiString m_toolSeparatorClass;

    //Child controls currently collected (hidden) automatically
    std::vector<Control*> m_hiddenItems;

    //Callbacks invoked when an overflow item is activated
    std::vector<OverflowItemActivatedEvent> m_callbackList;

    //Callbacks for tool item clicks
    std::vector<ToolItemClickEvent> m_toolClickCallbacks;

    //Callbacks for tool item checked-state changes
    std::vector<ToolItemCheckedChangedEvent> m_toolCheckedCallbacks;

    //Set of addresses of tool items already bound to events (to avoid duplicate binding)
    std::vector<Control*> m_boundToolItems;

    //Layout reentrancy guard flag
    bool m_bInLayout;
};

} // namespace ui

#endif // UI_CONTROL_TOOL_BAR_H_
