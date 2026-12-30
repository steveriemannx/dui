#ifndef UI_CONTROL_COMBO_BUTTON_H_
#define UI_CONTROL_COMBO_BUTTON_H_

#include "dui/Core/Box.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Box/VBox.h"
#include "dui/Control/TreeView.h"
#include "dui/Control/RichEdit.h"
#include <memory>

namespace ui 
{
typedef ButtonTemplate<VBox> ButtonVBox;
class ComboButtonWnd;

/** A button with a drop-down combo box
*/
class DUI_API ComboButton : public Box
{
    typedef Box BaseClass;
    friend class ComboButtonWnd;
public:
    explicit ComboButton(Window* pWindow);
    ComboButton(const ComboButton& r) = delete;
    ComboButton& operator=(const ComboButton& r) = delete;
    virtual ~ComboButton() override;

    /// Overrides base-class methods to provide custom behavior; see the base-class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual bool CanPlaceCaptionBar() const override;
    virtual std::string GetBorderColor(ControlStateType stateType) const override;

    /** Called when DPI changes to update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, matching Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

public:

    /** Gets the drop-down list size (width and height)
    */
    const UiSize& GetDropBoxSize() const;

    /** Sets the drop-down list size (width and height)
     * @param [in] szDropBox Size to set
     * @param [in] bNeedScaleDpi Whether DPI scaling is applied
     */
    void SetDropBoxSize(UiSize szDropBox, bool bNeedScaleDpi);

    /** Sets whether the combo box pops up upward
     * @param[in] top true to pop up upward; false for the default downward popup
     */
    void SetPopupTop(bool top) { m_bPopupTop = top; }

    /** Checks whether the combo box pops up upward
     * @return Returns true if it pops up upward, otherwise false
     */
    bool IsPopupTop() const { return m_bPopupTop; }

    /** Sets the Class property of the left button control
    */
    void SetLeftButtonClass(const std::string& classValue);

    /** Sets the Class property of the Label control above the left button
    */
    void SetLeftButtonTopLabelClass(const std::string& classValue);

    /** Sets the Class property of the Label control below the left button
    */
    void SetLeftButtonBottomLabelClass(const std::string& classValue);

    /** Sets the Class property of the right button control
    */
    void SetRightButtonClass(const std::string& classValue);

    /** Sets the Class property of the drop-down list container
    */
    void SetComboBoxClass(const std::string& classValue);

public:
    /** Gets the drop-down list container interface
    */
    Box* GetComboBox() const;

    /** Gets the button control
    */
    ButtonVBox* GetLeftButtonBox() const;

    /** Gets the text control above the button control
    */
    Label* GetLabelTop() const;

    /** Gets the text control below the button control
    */
    Label* GetLabelBottom() const;

    /** Button control
    */
    Button* GetRightButton() const;

    /** Updates the position of the drop-down list window
    */
    void UpdateComboWndPos();

    /** Sets the shadow type of the drop-down window
    */
    void SetComboWndShadowType(ShadowType nShadowType);

    /** Gets the shadow type of the drop-down window
    */
    ShadowType GetComboWndShadowType() const;

public:
    /** Listens for child button click events (the left button is clicked)
     * @param [in] callback Callback function to invoke
     * @param [in] callbackID ID associated with this callback (used to remove it)
     */
    void AttachClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID);}

    /** Listens for drop-down window creation events
     * @param [in] callback Callback function invoked after the drop-down window is created
     * @param [in] callbackID ID associated with this callback (used to remove it)
     */
    void AttachWindowCreate(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowCreate, callback, callbackID); }

    /** Listens for drop-down window close events
     * @param [in] callback Callback function invoked after the drop-down window closes; wParam is 1 for cancel and 0 for normal close
     * @param [in] callbackID ID associated with this callback (used to remove it)
     */
    void AttachWindowClose(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowClose, callback, callbackID); }

protected:
    /** Shows the drop-down list
    */
    virtual void ShowComboList();

    /** Closes the drop-down list
    */
    virtual void HideComboList();

    /** Updates the drop-down list
    */
    virtual void UpdateComboList();

    /** Drop-down window closed
    * @param [in] bCanceled true for canceled, otherwise a normal close
    */
    virtual void OnComboWndClosed(bool bCanceled);

    /** Left button click event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    virtual bool OnLeftButtonClicked(const EventArgs& args);

    /** Right button mouse-down event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    virtual bool OnRightButtonDown(const EventArgs& args);

    /** Right button click event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    virtual bool OnRightButtonClicked(const EventArgs& args);

    /** Window loses focus
    * @param[in] args Event arguments
    * @return Always returns true
    */
    virtual bool OnWindowKillFocus(const EventArgs& args) override;

    /** Window moved
    * @param[in] args Event arguments
    * @return Always returns true
    */
    virtual bool OnWindowMove(const EventArgs& args);

protected:
    /** Initialization function
    */
    virtual void OnInit() override;

private:
    /** Sets the property list of the control
    */
    void SetAttributeList(Control* pControl, const std::string& classValue);

    /** Removes an initialized child button from its owning container and
     * destroys it through RAII instead of manual delete.
     */
    bool DestroyControl(Control* pControl);

    /** Ensures the left button exists and is attached when initialized. */
    ButtonVBox* EnsureLeftButton();

    /** Ensures the right button exists and is attached when initialized. */
    Button* EnsureRightButton();

    /** Configure and bind left/right button events. */
    void BindLeftButton(ButtonVBox* pLeft);
    void BindRightButton(Button* pRight);

    /** Attach pending labels to the left button (transfers ownership). */
    void AttachPendingLabels(ButtonVBox* pLeft);

    /** Configure label interaction flags. */
    void ConfigureLabel(Label* pLabel);

    /** Button state changed; synchronize state
    * @param[in] args Event arguments
    * @return Always returns true
    */
    bool OnButtonStateChanged(const EventArgs& args);

private:
    /** Drop-down list window interface (weak reference; invalidates automatically after the window is destroyed)
    */
    ControlPtrT<ComboButtonWnd> m_pWindow;

    /** Shadow type
    */
    ShadowType m_nShadowType;

    /** Size of the drop-down list (width and height)
    */
    UiSize m_szDropBox;

    /** Whether the drop-down list pops up upward
    */
    bool m_bPopupTop;

private:
    /** Drop-down list container (exclusive owner). */
    std::unique_ptr<Box> m_pComboBox;

    /** Pending button/label controls owned until OnInit transfers them into
     * the internal control tree.
     */
    std::unique_ptr<ButtonVBox> m_pLeftButtonPending;
    std::unique_ptr<Label> m_pLabelTopPending;
    std::unique_ptr<Label> m_pLabelBottomPending;
    std::unique_ptr<Button> m_pRightButtonPending;

    /** Non-owning checked views of controls owned by the internal tree after
     * OnInit; invalidated automatically when the tree destroys them.
     */
    ControlPtrT<ButtonVBox> m_pLeftButtonView;
    ControlPtrT<Label> m_pLabelTopView;
    ControlPtrT<Label> m_pLabelBottomView;
    ControlPtrT<Button> m_pRightButtonView;

    /** Whether the drop-down list is being shown while the mouse is pressed
    */
    bool m_bDropListShown;
};

} // namespace ui

#endif // UI_CONTROL_COMBO_BUTTON_H_
