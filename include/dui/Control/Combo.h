#ifndef UI_CONTROL_COMBO_H_
#define UI_CONTROL_COMBO_H_

#include "dui/Core/Box.h"
#include "dui/Control/TreeView.h"
#include "dui/Control/RichEdit.h"
#include <memory>

namespace ui 
{
class RichEdit;
class CComboWnd;

/** Combo box control
*/
class DUI_API Combo : public Box
{
    typedef Box BaseClass;
    friend class CComboWnd;
public:
    explicit Combo(Window* pWindow);
    Combo(const Combo& r) = delete;
    Combo& operator=(const Combo& r) = delete;
    virtual ~Combo() override;

    /// Overrides parent class methods to provide customized functionality; see the parent class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual bool CanPlaceCaptionBar() const override;
    virtual std::string GetBorderColor(ControlStateType stateType) const override;

public:
    /** Combo type
    */
    enum ComboType
    {
        // Drop-down list, not editable
        kCombo_DropList = 0,

        // Editable drop-down list
        kCombo_DropDown = 1
    };

    /** Sets the combo type
    */
    void SetComboType(ComboType comboType);

    /** Gets the combo type
    */
    ComboType GetComboType() const;

    /** Gets the drop-down list size (width and height)
    */
    const UiSize& GetDropBoxSize() const;

    /** Sets the drop-down list size (width and height)
     * @param [in] szDropBox Size information to set
     * @param [in] bNeedScaleDpi Whether DPI scaling is needed
     */
    void SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi);

    /** Sets whether the ComboBox pops up upward
     * @param[in] top true to pop up upward, false to use the default downward popup
     */
    void SetPopupTop(bool top) { m_bPopupTop = top; }

    /** Determines whether the ComboBox popup mode is upward
     * @return true if it pops up upward, false otherwise
     */
    bool IsPopupTop() const { return m_bPopupTop; }

    /** Sets the Class property of the drop-down TreeView
    */
    void SetComboTreeClass(const std::string& classValue);

    /** Sets the node Class property of the drop-down TreeView
    */
    void SetComboTreeNodeClass(const std::string& classValue);

    /** Sets the Class property of the icon display control
    */
    void SetIconControlClass(const std::string& classValue);

    /** Sets the Class property of the edit control
    */
    void SetEditControlClass(const std::string& classValue);

    /** Sets the Class property of the button control
    */
    void SetButtonControlClass(const std::string& classValue);

public:
    /** Gets the number of items in the combo list
    */
    size_t GetCount() const;

    /** Gets the index of the currently selected item
     * @return The current selection index (returns Box::InvalidIndex if there is no valid index)
     */
    size_t GetCurSel() const;

    /** Selects an item and triggers the selection changed event
     * @param [in] iIndex Index of the item to select
     * @param [in] bTriggerEvent true to trigger the change event, false not to
     * @return true on success, false otherwise
     */
    bool SetCurSel(size_t iIndex, bool bTriggerEvent = true);

    /** Gets the data associated with an item
    * @param [in] iIndex Item index
    * @return The data associated with that index
    */
    size_t GetItemData(size_t iIndex) const;

    /** Checks whether the item has associated data
    * @param [in] iIndex Item index
    */
    bool HasItemData(size_t iIndex) const;

    /** Sets the data associated with an item
    * @param [in] iIndex Item index
    * @param [in] itemData Data to store
    */
    bool SetItemData(size_t iIndex, size_t itemData);

    /** Gets the item text
    * @param [in] iIndex Item index
    */
    std::string GetItemText(size_t iIndex) const;

    /** Gets the item text ID (supports multi-language)
    * @param [in] iIndex Item index
    */
    std::string GetItemTextId(size_t iIndex) const;

    /** Sets the item text
    * @param [in] iIndex Item index
    * @param [in] itemText Item text content
    */
    bool SetItemText(size_t iIndex, const std::string& itemText);

    /** Sets the item text ID (supports multi-language)
    * @param [in] iIndex Item index
    * @param [in] itemTextId Item text content ID
    */
    bool SetItemTextId(size_t iIndex, const std::string& itemTextId);

    /** Adds a text item
    * @param [in] itemText Item text content
    * @return Index of the newly added item
    */
    size_t AddTextItem(const std::string& itemText);

    /** Adds a text ID item
    * @param [in] itemTextId Item text content (supports multi-language)
    * @return Index of the newly added item
    */
    size_t AddTextIdItem(const std::string& itemTextId);

    /** Inserts a text item at the specified index and returns the index of the newly added item
    * @param [in] iIndex Item index
    * @param [in] itemText Item text content
    */
    size_t InsertTextItem(size_t iIndex, const std::string& itemText);

    /** Inserts a text item at the specified index and returns the index of the newly added item
    * @param [in] iIndex Item index
    * @param [in] itemText Item text content ID (supports multi-language)
    */
    size_t InsertTextIdItem(size_t iIndex, const std::string& itemTextId);

    /** Deletes an item
    * @param [in] iIndex Item index
    */
    bool DeleteItem(size_t iIndex);

    /** Removes all child items
     */
    void DeleteAllItems();

    /** Selects the matching text item
    * @param [in] itemText Item text content
    * @param [in] bTriggerEvent Whether to trigger the selection event; if true, a kEventSelect event is triggered
    * @return Index of the selected item, or Box::InvalidIndex if it could not be selected
    */
    size_t SelectTextItem(const std::string& itemText, bool bTriggerEvent = true);

public:
    /** Gets the text in the edit box
     */
    std::string GetText() const;

    /** Sets the text in the edit box
    */
    void SetText(const std::string& text);

    /** Gives focus to the control
     */
    virtual void SetFocus() override;

public:
    /** Gets the tree interface of the drop-down list
    */
    TreeView* GetTreeView();

    /** Gets the icon control
    */
    Control* GetIconControl() const;

    /** Edit box control
    */
    RichEdit* GetEditControl() const;

    /** Button control
    */
    Button* GetButtonContrl() const;

    /** Updates the position of the drop-down list window
    */
    void UpdateComboWndPos();

    /** Drop-down window interface (available only while shown; invalid once hidden)
    */
    Window* GetComboWnd() const;

    /** Sets the shadow type of the drop-down window
    */
    void SetComboWndShadowType(ShadowType nShadowType);

    /** Gets the shadow type of the drop-down window
    */
    ShadowType GetComboWndShadowType() const;

    /** Handles arrow keys when the drop-down list window has focus (used when the drop-down window forwards keyboard messages)
     * @param[in] vkCode The function key pressed
     * @return Always returns true
     */
    bool ProcessDropListKeyDown(VirtualKeyCode vkCode);

public:
    /** Listens for item selection events
     * @param [in] callback Callback invoked after an item is selected
     * @param [in] callbackID The ID corresponding to this callback (used to remove the callback)
     */
    void AttachSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelect, callback, callbackID);}

    /** Listens for drop-down window create events
     * @param [in] callback Callback invoked after the drop-down window is closed
     * @param [in] callbackID The ID corresponding to this callback (used to remove the callback)
     */
    void AttachWindowCreate(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowCreate, callback, callbackID); }

    /** Listens for drop-down window close events
     * @param [in] callback Callback invoked after the drop-down window is closed
     * @param [in] callbackID The ID corresponding to this callback (used to remove the callback)
     */
    void AttachWindowClose(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowClose, callback, callbackID); }

protected:
    /** Control initialization
    */
    virtual void OnInit() override;

    /** Updates control sizes and layout when DPI changes
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, consistent with Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Refreshes UI text display when the language changes
    * @param [in] bRedraw true means internal repainting is required; otherwise the control does not repaint internally and the caller repaints it
    */
    using Control::OnLanguageChanged;
    virtual void OnLanguageChanged(bool bRedraw) override;

protected:
    /** Shows the drop-down list
    */
    virtual void ShowComboList();

    /** Hides the drop-down list
    */
    virtual void HideComboList();

    /** Updates the drop-down list
    */
    virtual void UpdateComboList();

    /** Default item selected handler
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnSelectItem(const EventArgs& args);

    /** Drop-down window closed
    * @param [in] bCanceled true means canceled, otherwise a normal close
    * @param [in] needUpdateSelItem true means the selected item needs updating, otherwise not
    * @param [in] oldEditText Text content of the edit box when the drop-down was shown
    */
    virtual void OnComboWndClosed(bool bCanceled, 
                                  bool needUpdateSelItem,
                                  const std::string& oldEditText);

    /** Mouse button pressed
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnButtonDown(const EventArgs& args);

    /** Button clicked
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnButtonClicked(const EventArgs& args);

    /** Mouse button pressed on the Edit control
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnEditButtonDown(const EventArgs& args);

    /** Mouse button released on the Edit control
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnEditButtonUp(const EventArgs& args);

    /** Key pressed on the Edit control
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnEditKeyDown(const EventArgs& args);

    /** Edit control gains focus
    * @param[in] args Argument list
    * @return Always returns true
    */
    virtual bool OnEditSetFocus(const EventArgs& args);

    /** Edit control loses focus
    * @param[in] args Argument list
    * @return Always returns true
    */
    virtual bool OnEditKillFocus(const EventArgs& args);

    /** Window loses focus
    * @param[in] args Argument list
    * @return Always returns true
    */
    virtual bool OnWindowKillFocus(const EventArgs& args) override;

    /** Delays hiding the drop-down list after focus is lost
    * While the drop-down window is shown/activated, focus briefly switches; closing immediately would
    * close the drop-down right after it expands; confirm focus state after a delay to avoid accidental closing.
    */
    void HideComboListOnFocusLost();

    /** Window moved
    * @param[in] args Argument list
    * @return Always returns true
    */
    virtual bool OnWindowMove(const EventArgs& args);

    /** Selected item changed; syncs the Edit control text
    */
    virtual void OnSelectedItemChanged();

    /** Edit text content changed
     * @param[in] args Argument list
     * @return Always returns true
     */
    virtual bool OnEditTextChanged(const ui::EventArgs& args);

private:
    /** Sets the control's attribute list
    */
    void SetAttributeList(Control* pControl, const std::string& classValue);

    /** Removes a control
    */
    void RemoveControl(Control* pControl);

    /** Creates a new tree node
    * @param [in] itemText Item text content
    * @param [in] bTextId Whether itemText is a text ID (supports multi-language)
    */
    TreeNode* CreateTreeNode(const std::string& itemText, bool bTextId);

    /** Attaches mouse events for the control and sets focus
    */
    void AttachMouseEvents(Control* pControl);

    /** Gets the internal HBox that holds the icon, edit and button controls
    */
    HBox* GetContentBox() const;

    /** Applies the combo behavior to an icon control
    */
    void ConfigureIconControl(Control* pControl);

    /** Applies the combo behavior to an edit control
    */
    void ConfigureEditControl(RichEdit* pControl);

    /** Applies the combo behavior to a button control
    */
    void ConfigureButtonControl(Button* pControl);

    /** Inserts a text item at the specified index and returns the index of the newly added item
    * @param [in] iIndex Item index
    * @param [in] itemText Item text content
    * @param [in] bTextId Whether itemText is a text ID (supports multi-language)
    */
    size_t PrivateInsertTextItem(size_t iIndex, const std::string& itemText, bool bTextId);

private:
    /** Combo type
    */
    uint8_t m_comboType;

    /** Tree view interface
    */
    TreeView m_treeView;

    /** Drop-down list window interface
    */
    CComboWnd* m_pWindow;

    /** Shadow type
    */
    ShadowType m_nShadowType;

    /** Drop-down list size (width and height)
    */
    UiSize m_szDropBox;

    /** Whether the drop-down list pops up upward
    */
    bool m_bPopupTop;

    /** Node Class property of the drop-down TreeView
    */
    UiString m_treeNodeClass;

private:
    /** Icon control (exclusive owner until OnInit transfers it to the child HBox)
    */
    std::unique_ptr<Control> m_pIconControlOwner;

    /** Icon control (checked observer; non-owning once the child HBox owns it)
    */
    ControlPtr m_pIconControl;

    /** Edit box control (exclusive owner until OnInit transfers it to the child HBox)
    */
    std::unique_ptr<RichEdit> m_pEditControlOwner;

    /** Edit box control (checked observer; non-owning once the child HBox owns it)
    */
    ControlPtrT<RichEdit> m_pEditControl;

    /** Button control (exclusive owner until OnInit transfers it to the child HBox)
    */
    std::unique_ptr<Button> m_pButtonControlOwner;

    /** Button control (checked observer; non-owning once the child HBox owns it)
    */
    ControlPtrT<Button> m_pButtonControl;

    /** Current selected item index
    */
    size_t m_iCurSel;

    /** Whether the drop-down list is being shown when the mouse button is pressed
    */
    bool m_bDropListShown;

    /** Timer ID for delayed hiding of the drop-down list after focus loss (0 means none)
    */
    size_t m_nFocusLostTimerId = 0;
};

} // namespace ui

#endif // UI_CONTROL_COMBO_H_
