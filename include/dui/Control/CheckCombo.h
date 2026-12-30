#ifndef UI_CONTROL_CHECKCOMBO_H_
#define UI_CONTROL_CHECKCOMBO_H_

#include "dui/Box/ScrollBox.h"
#include "dui/Core/Window.h"
#include "dui/Control/Label.h"

namespace ui
{

class CCheckComboWnd;
class DUI_API CheckCombo : public Box
{
    typedef Box BaseClass;
    friend class CCheckComboWnd;
public:
    explicit CheckCombo(Window* pWindow);
    CheckCombo(const CheckCombo& r) = delete;
    CheckCombo& operator=(const CheckCombo& r) = delete;
    virtual ~CheckCombo() override;

public:
    /// Override the base class methods to provide custom behavior; see the base class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void SetPos(UiRect rc) override;
    virtual uint32_t GetControlFlags() const override;
    virtual bool OnKeyDown(const EventArgs& msg) override;

    /** Called when the DPI changes; updates the control size and layout
    * @param [in] nOldDpiScale Previous DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

public:
    /// Override the base class methods to provide custom behavior; see the base class declarations
    virtual bool AddItem(Control* pControl) override;
    virtual bool AddItemAt(Control* pControl, size_t iIndex) override;
    virtual bool RemoveItem(Control* pControl) override;
    virtual bool RemoveItemAt(size_t iIndex) override;
    virtual void RemoveAllItems() override;
    virtual Control* GetItemAt(size_t iIndex) const override;
    virtual size_t GetItemIndex(Control* pControl) const override;
    virtual bool SetItemIndex(Control* pControl, size_t iIndex) override;
    virtual size_t GetItemCount() const override;

    /** Adds a drop-down list item
    * @param [in] itemText Text content
    */
    bool AddTextItem(const std::string& itemText);

    /** Adds a drop-down list item
    * @param [in] itemTextId Text content ID (supports multilingual versions)
    */
    bool AddTextIdItem(const std::string& itemTextId);

    /** Selects a list item
    * @param [in] itemText Text content
    * @param [in] bSelect true to select, false to deselect
    */
    bool SelectTextItem(const std::string& itemText, bool bSelect);

    /** Selects a list item
    * @param [in] itemTextId Text content ID (supports multilingual versions)
    * @param [in] bSelect true to select, false to deselect
    */
    bool SelectTextIdItem(const std::string& itemTextId, bool bSelect);

    /** Gets the list of selected texts
    */
    void GetSelectedText(std::vector<std::string>& selectedText) const;

    /** Clears all list items and selections
    */
    void ClearAll();

public:
    /** Sets the prompt text (shown when no item is selected, to guide the user)
    * @param [in] promptText Prompt text content
    */
    void SetPromptText(const std::string& promptText);

    /** Sets the prompt text ID (supports multilingual text, shown when no item is selected)
    * @param [in] promptTextId ID of the prompt text
    */
    void SetPromptTextId(const std::string& promptTextId);

    /** Sets the prompt text color
    * @param [in] promptColor Color value of the prompt text
    */
    void SetPromptTextColor(const std::string& promptColor);

public:
    /** Gets the current List object
    */
    ScrollBox* GetListBox() { return m_pDropList.get(); }

    /** Sets the drop-down attribute information
    * @param [in] pstrList Escaped attribute list in XML format
    */
    void SetDropBoxAttributeList(const std::string& pstrList);

    /** Gets the size of the drop-down container
    */
    const UiSize& GetDropBoxSize() const;

    /** Sets the drop-down list size (width and height)
     * @param [in] szDropBox Size to set
     * @param [in] bNeedScaleDpi Whether to apply DPI scaling
     */
    void SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi);

    /** Sets whether the ComboBox pops up upward
    * @param [in] top true to pop up upward, false to pop down
    */
    void SetPopupTop(bool top) { m_bPopupTop = top; };

    /** Returns whether the ComboBox pop-up mode is upward
    */
    bool IsPopupTop() const { return m_bPopupTop; };

    /** Sets the attributes of each item in the drop-down list
    */
    void SetDropboxItemClass(const std::string& classValue);

    /** Sets the attributes of each child item in the selected items
    */
    void SetSelectedItemClass(const std::string& classValue);

    /** Updates the position of the drop-down list window
    */
    void UpdateComboWndPos();

    /** Drop-down window interface (available only while shown; invalid once hidden)
    */
    Window* GetCheckComboWnd() const;

    /** Sets the shadow type of the drop-down window
    */
    void SetComboWndShadowType(ShadowType nShadowType);

    /** Gets the shadow type of the drop-down window
    */
    ShadowType GetComboWndShadowType() const;

public:
    /** Listens for the drop-down window creation event
     * @param [in] callback Callback invoked after the drop-down window closes
     * @param [in] callbackID ID of the callback (used to remove the callback)
     */
    void AttachWindowCreate(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowCreate, callback, callbackID); }

    /** Listens for the drop-down window close event
    * @param [in] callback Callback invoked after the drop-down window closes
    * @param [in] callbackID ID of the callback (used to remove the callback)
    */
    void AttachWindowClose(const ui::EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(ui::kEventWindowClose, callback, callbackID); }

private:
    /** Default handler for an item being selected
    * @param[in] args Argument list
    * @return Always returns true
    */
    bool OnSelectItem(const ui::EventArgs& args);
    bool OnUnSelectItem(const ui::EventArgs& args);

    /** Mouse button down message
    */
    virtual bool ButtonDown(const EventArgs& msg) override;

private:
    /** Sets the attribute list of the control
    */
    void SetAttributeList(Control* pControl, const std::string& classValue);

    /** Updates the height of the selected list
    */
    void UpdateSelectedListHeight();

    /** Updates the visibility of the prompt: shown when no item is selected
    */
    void UpdatePromptVisible();

private:
    /** Drop-down window interface (weak reference; becomes invalid automatically when the window is destroyed)
    */
    ControlPtrT<CCheckComboWnd> m_pCheckComboWnd;

    /** Shadow type
    */
    ShadowType m_nShadowType;

    /** Drop-down list container
    */
    std::unique_ptr<ui::ScrollBox> m_pDropList;

    /** Container for selected list items
    */
    std::unique_ptr<ui::ScrollBox> m_pList;
    
    /** Width and height of the drop-down box
    */
    ui::UiSize m_szDropBox;

    /** Whether the drop-down pops up upward
    */
    bool m_bPopupTop;

    /** Height of the container
    */
    int32_t m_iOrgHeight;

    /** Text of the selected items
    */
    std::vector<std::string> m_vecDate;

    /** Prompt text control (shown when no item is selected, to guide the user)
    */
    std::unique_ptr<ui::Label> m_pPrompt;

    /** Attributes of each item in the drop-down list
    */
    UiString m_dropboxItemClass;

    /** Attributes of each child item in the selected items
    */
    UiString m_selectedItemClass;
};

} //namespace ui

#endif //UI_CONTROL_CHECKCOMBO_H_
