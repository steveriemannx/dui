#ifndef UI_CONTROL_SPLIT_H_
#define UI_CONTROL_SPLIT_H_

#include "dui/Core/Control.h"
#include "dui/Core/Box.h"
#include "dui/Core/Window.h"
#include "dui/Control/Label.h"
#include "dui/Animation/AnimationPlayer.h"

#include <memory>

namespace ui
{

/** Splitter control: drag the splitter to change the width or height of the left/right or top/bottom controls
*   Usage: if placed in a horizontal layout (HLayout), drag left/right
*        if placed in a vertical layout (VLayout), drag up/down
*   Dragging adjusts the fixed width or fixed height of the two visible (non-float) controls before and after the splitter in the same parent container:
*    - When both controls have fixed sizes, the sum of their sizes remains unchanged;
*    - When one is a stretch type, only the other control is adjusted; the stretch-type control's size is allocated automatically by the parent container;
*    - When both controls are stretch type, pressing the mouse converts the left (top) control to a fixed size, after which dragging works normally.
*   If the parent container's layout is not HLayout or VLayout, dragging is not supported (no resize cursor is shown).
*   When the double_click_reset attribute is true, double-clicking the splitter restores the controls on both sides to their sizes before the first drag; the restore includes a short size transition animation,
*   whose duration is controlled by the reset_anim attribute (in milliseconds, default 150; 0 means no animation).
*   The drag_threshold attribute sets the drag threshold: resizing starts only after the mouse moves beyond that distance along the layout direction (unit is 96 DPI logical pixels, default 2; 0 disables the threshold).
*   The left_top_ctrl_name / right_bottom_ctrl_name attributes can explicitly specify the names of the two controls to adjust (looked up in the same window);
*   when not specified, the default is the two visible controls before and after the splitter in the same parent container; specifying target controls enables resizing across containers.
*   When the control has focus, keyboard operation is supported: use arrow keys along the layout direction to fine-tune size (Shift + arrow keys for larger steps), with the step controlled by the keyboard_step attribute.
*   When the drag_size_tip attribute is true, a current-size tooltip is shown near the splitter while dragging (not shown by default).
*   The kEventSplitDragBegin, kEventSplitDraged, and kEventSplitDragEnd events are triggered when dragging starts, while dragging, and when dragging ends, respectively.
*/
template<typename InheritType = Control>
class SplitTemplate : public InheritType
{
    typedef InheritType BaseClass;
public:
    explicit SplitTemplate(Window* pWindow);

    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Whether dragging is possible
    */
    bool IsSplitDragValid() const;

    /** Stop dragging
    */
    void StopSplitDrag();

    /** Set whether resizing is allowed when there is only one control
    */
    void SetEnableSplitSingle(bool bEnableSplitSingle);

    /** Get whether resizing is allowed when there is only one control
    */
    bool IsEnableSplitSingle() const;

    /** Set whether double-clicking the splitter restores the controls on both sides to their sizes before the first drag
    * @param [in] bDoubleClickReset true means double-click reset is allowed; false means double-click is ignored
    */
    void SetDoubleClickReset(bool bDoubleClickReset);

    /** Get whether double-clicking the splitter restores the controls on both sides to their sizes before the first drag
    */
    bool IsDoubleClickReset() const;

    /** Set the transition animation duration for double-click reset
    * @param [in] nMillSeconds Animation duration (milliseconds); 0 means no animation; default is 150
    */
    void SetResetAnimMillSeconds(int32_t nMillSeconds);

    /** Get the transition animation duration for double-click reset (milliseconds)
    */
    int32_t GetResetAnimMillSeconds() const;

    /** Set the drag threshold (control resizing starts only after the mouse moves beyond this distance, avoiding size changes from slight jitter)
    * @param [in] nDragThreshold Threshold in 96 DPI logical pixels; 0 disables the threshold; default is 2
    */
    void SetDragThreshold(int32_t nDragThreshold);

    /** Get the drag threshold (in 96 DPI logical pixels)
    */
    int32_t GetDragThreshold() const;

    /** Set the name of the left (top) target control
    * @param [in] strCtrlName Name of the target control, looked up in the same window; when empty, uses the previous visible control in the same parent container
    */
    void SetLeftTopCtrlName(const std::string& strCtrlName);

    /** Get the name of the left (top) target control
    */
    const std::string& GetLeftTopCtrlName() const;

    /** Set the name of the right (bottom) target control
    * @param [in] strCtrlName Name of the target control, looked up in the same window; when empty, uses the next visible control in the same parent container
    */
    void SetRightBottomCtrlName(const std::string& strCtrlName);

    /** Get the name of the right (bottom) target control
    */
    const std::string& GetRightBottomCtrlName() const;

    /** Set the size adjusted per arrow-key press during keyboard operation (in 96 DPI logical pixels)
    * @param [in] nKeyboardStep Adjustment step; 0 disables keyboard operation; default is 10; Shift + arrow keys uses 10x step
    */
    void SetKeyboardStep(int32_t nKeyboardStep);

    /** Get the size adjusted per arrow-key press during keyboard operation (in 96 DPI logical pixels)
    */
    int32_t GetKeyboardStep() const;

    /** Set whether to show a current-size tooltip near the splitter while dragging
    * @param [in] bDragSizeTip true means show the size tooltip; false means hide it; default is false
    */
    void SetDragSizeTip(bool bDragSizeTip);

    /** Get whether a current-size tooltip is shown near the splitter while dragging
    */
    bool IsDragSizeTip() const;

    /** Listen for the drag-start event (WPARAM is the left/top control, LPARAM is the right/bottom control; may be nullptr)
     * @param [in] callback Callback invoked when dragging starts
     * @param [in] callbackID ID associated with the callback (used to remove it)
     */
    void AttachSplitDragBegin(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventSplitDragBegin, callback, callbackID); }

    /** Listen for the drag-end event (WPARAM is the left/top control, LPARAM is the right/bottom control; may be nullptr)
     * @param [in] callback Callback invoked when dragging ends
     * @param [in] callbackID ID associated with the callback (used to remove it)
     */
    void AttachSplitDragEnd(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventSplitDragEnd, callback, callbackID); }

    /** Listen for the dragging event
     * @param [in] callback Callback invoked when selected
     * @param [in] callbackID ID associated with the callback (used to remove it)
     */
    void AttachSplitDragged(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventSplitDraged, callback, callbackID); }

    /** Listen for the dragging event (the function name is misspelled; kept for backward compatibility; AttachSplitDragged is recommended)
     * @param [in] callback Callback invoked when selected
     * @param [in] callbackID ID associated with the callback (used to remove it)
     */
    void AttachSplitDraged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachSplitDragged(callback, callbackID); }

protected:
    virtual bool MouseEnter(const EventArgs& msg) override;
    virtual bool ButtonDown(const EventArgs& msg) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual bool ButtonDoubleClick(const EventArgs& msg) override;
    virtual bool MouseMove(const EventArgs& msg) override;
    virtual bool OnWindowKillFocus(const EventArgs& msg) override;
    virtual bool OnKeyDown(const EventArgs& msg) override;

private:
    //Whether the container uses a vertical layout
    bool IsVLayout(Control* pControl) const;

    //Whether the container uses a horizontal layout
    bool IsHLayout(Control* pControl) const;

    /** Check whether the drag threshold has been reached (resizing starts once reached)
    * @param [in] nOffset Mouse offset along the layout direction (pixels)
    * @return true if the threshold has been reached and resizing can start; false if not yet reached
    */
    bool IsDragThresholdExceeded(int32_t nOffset);

    /** Find a target control by name (looked up in the same window and validated for availability)
    * @param [in] strCtrlName Control name
    * @return Returns the found control, or nullptr if not found or unavailable
    */
    Control* FindTargetControl(const std::string& strCtrlName) const;

    /** Prepare the target controls and initial sizes needed for resizing (called before mouse press or keyboard operation)
    * @return true if resizing is possible; false if resizing is currently unavailable
    */
    bool PrepareDragTargets();

    /** Adjust the sizes of the controls on both sides by an offset along the layout direction (shared by mouse dragging and keyboard operation)
    * @param [in] nOffset Offset (pixels); positive means moving the splitter right/down
    */
    void ApplyDragOffset(int32_t nOffset);

    /** With only one control, adjust its size by the offset (shared by mouse dragging and keyboard operation)
    * @param [in] nOffset Offset (pixels); positive means moving the splitter right/down
    */
    void ApplyDragOffsetSingle(int32_t nOffset);

    /** Show the drag size tooltip
    * @param [in] nSize Size of the currently adjusted control along the layout direction
    */
    void ShowDragSizeTip(int32_t nSize);

    /** Hide the drag size tooltip
    */
    void HideDragSizeTip();

    /** Compute the target size of the left (top) control along the layout direction for double-click reset
    * @param [in] pPrev Left (top) control
    * @param [in] pNext Right (bottom) control
    * @param [in] nTotal Current sum of the sizes of both controls
    * @return Returns the target size, or -1 if it cannot be computed
    */
    int32_t CalcResetTargetSize(const Control* pPrev, const Control* pNext, int32_t nTotal) const;

    /** Start the size animation for double-click reset
    * @param [in] pPrev Left (top) control
    * @param [in] pNext Right (bottom) control
    * @param [in] nFrom Animation start size (left/top control)
    * @param [in] nTo Animation end size (left/top control)
    * @param [in] nTotal Current sum of the sizes of both controls (0 if there is only one control)
    */
    void StartResetAnim(Control* pPrev, Control* pNext, int32_t nFrom, int32_t nTo, int32_t nTotal);

    /** Stop the double-click reset size animation (without changing the controls' current sizes)
    */
    void StopResetAnim();

    /** Each frame of the double-click reset animation: set the sizes of both controls (without restoring the original types)
    * @param [in] nValue Size of the left (top) control in the current frame
    */
    void OnResetAnimFrame(int32_t nValue);

    /** At the end of the double-click reset animation: restore the original size types of both controls
    */
    void OnResetAnimFinished();

    /** Immediately restore both controls to their sizes before the first drag (without animation)
    */
    void ApplyResetImmediately();

    /** Find adjacent sibling controls (the previous and next visible, non-float controls)
    *   If target controls are specified via left_top_ctrl_name / right_bottom_ctrl_name, the specified controls take precedence
    * @param [out] pPrev Returns the previous control, or nullptr if none
    * @param [out] pNext Returns the next control, or nullptr if none
    */
    void FindPrevNextControl(Control*& pPrev, Control*& pNext);

    /** Whether dragging is currently possible (determined by the parent container's layout direction and adjacent controls)
    */
    bool CanStartDrag();

    /** Update the mouse cursor: show the resize cursor only when dragging is possible; restore the default cursor otherwise
    */
    void UpdateCursor();

    /** Adjust the width or height of one of the two controls (pFirst)
    * @param [in] nTotal Total width or height of both controls
    * @param [in] nOffset Mouse offset in width or height
    * @param [in] pFirst First control interface; this function adjusts the width or height of the control it refers to
    * @param [in] nFirstFixedInt Original width or height value of the first control (recorded on mouse press)
    * @param [in] pSecond Second control interface; its minimum size is read to avoid leaving insufficient minimum space when adjusting the first control
    * @return Returns the width or height of the first control
    */
    int32_t CalculateControlPos(const int32_t nTotal, const int32_t nOffset,
                                Control* pFirst, const UiFixedInt& nFirstFixedInt,
                                const Control* pSecond) const;

    /** Adjust the size of only one control
    */
    void OnMouseMoveSingle(const EventArgs& msg);

    /** Get the control's current size along the main layout direction (width for horizontal, height for vertical)
    */
    int32_t GetAxisSize(const Control* pControl) const;

    /** Get the control's fixed size along the main layout direction
    */
    const UiFixedInt& GetAxisFixedSize(const Control* pControl) const;

    /** Set the control's fixed size along the main layout direction
    * @param [in] bArrange true means trigger layout immediately; false means only modify the value (layout is triggered uniformly by subsequent operations)
    */
    void SetAxisFixedSize(Control* pControl, int32_t nValue, bool bArrange);

    /** Restore the control's fixed size along the main layout direction (fixed/stretch/auto types are all restored to their original values)
    * @param [in] bArrange true means trigger layout immediately; false means only modify the value (layout is triggered uniformly by subsequent operations)
    * @return Returns true if the size changed
    */
    bool ResetAxisFixedSize(Control* pControl, const UiFixedInt& fixedSize, bool bArrange);

    /** Get the control's minimum size along the main layout direction
    */
    int32_t GetAxisMinSize(const Control* pControl) const;

    /** Get the control's maximum size along the main layout direction
    */
    int32_t GetAxisMaxSize(const Control* pControl) const;

    /** Get the available size of the parent container along the main layout direction (excluding space occupied by the splitter itself and other controls)
    * @param [in] pControl Control being adjusted (excluded when computing available space)
    */
    int32_t GetParentAvailableSize(const Control* pControl) const;

private:
    //Non-owning borrow of the left/top control being dragged; cleared by StopSplitDrag().
    Control* m_pLeftTop;

    //Non-owning borrow of the right/bottom control being dragged; cleared by StopSplitDrag().
    Control* m_pRightBottom;

    //Width (horizontal drag) or height (vertical drag) of the left (horizontal drag) or top (vertical drag) control
    UiFixedInt m_nLeftTopFixedValue;

    //Width (horizontal drag) or height (vertical drag) of the right (horizontal drag) or bottom (vertical drag) control
    UiFixedInt m_nRightBottomFixedValue;

    //Width (horizontal drag) or height (vertical drag) of the left (top) control before the first drag, used for double-click reset
    UiFixedInt m_nLeftTopInitFixedValue;

    //Width (horizontal drag) or height (vertical drag) of the right (bottom) control before the first drag, used for double-click reset
    UiFixedInt m_nRightBottomInitFixedValue;

    //Whether the sizes before the first drag have been recorded (for double-click reset)
    bool m_bInitSizeCaptured;

    //Mouse position when dragging starts
    UiPoint m_ptStart;

    //Layout direction: true means horizontal layout, false means vertical layout
    bool m_bHLayout;

    //Whether currently dragging (drag-start event sent, drag-end event not yet sent)
    bool m_bDragStarted;

    //Drag threshold: control resizing starts only after the mouse moves beyond this distance (in 96 DPI logical pixels)
    int32_t m_nDragThreshold;

    //Whether this drag has exceeded the drag threshold
    bool m_bDragThresholdExceeded;

    //Name of the left (top) target control (when empty, uses the previous visible control in the same parent container)
    std::string m_sLeftTopCtrlName;

    //Name of the right (bottom) target control (when empty, uses the next visible control in the same parent container)
    std::string m_sRightBottomCtrlName;

    //Size adjusted per arrow-key press during keyboard operation (in 96 DPI logical pixels; 0 disables keyboard operation)
    int32_t m_nKeyboardStep;

    //Whether to show a current-size tooltip near the splitter while dragging
    bool m_bDragSizeTip;

    //Control for the drag size tooltip (created dynamically while dragging and destroyed with the parent container)
    ControlPtr m_pDragSizeTip;

    /** Whether resizing is allowed when there is only one control
    */
    bool m_bEnableSplitSingle;

    /** Whether double-clicking the splitter restores the controls on both sides to their sizes before the first drag
    */
    bool m_bDoubleClickReset;

    /** Transition animation duration for double-click reset (milliseconds); 0 means no animation
    */
    int32_t m_nResetAnimMs;

    /** Double-click reset animation object
    */
    std::unique_ptr<AnimationPlayer> m_pResetAnimPlayer;

    /** Current size of the left (top) control in the double-click reset animation */
    ControlPtr m_pResetAnimPrev;

    /** Current size of the right (bottom) control in the double-click reset animation */
    ControlPtr m_pResetAnimNext;

    /** Current sum of both controls' sizes in the double-click reset animation (0 means only one control) */
    int32_t m_nResetAnimTotal;
};

template<typename InheritType>
SplitTemplate<InheritType>::SplitTemplate(Window* pWindow):
    InheritType(pWindow),
    m_pLeftTop(nullptr),
    m_pRightBottom(nullptr),
    m_bInitSizeCaptured(false),
    m_bHLayout(true),
    m_bDragStarted(false),
    m_nDragThreshold(2),
    m_bDragThresholdExceeded(false),
    m_nKeyboardStep(10),
    m_bDragSizeTip(false),
    m_bEnableSplitSingle(false),
    m_bDoubleClickReset(false),
    m_nResetAnimMs(150),
    m_nResetAnimTotal(0)
{
    this->SetMouseEnabled(true);
}

template<typename InheritType>
inline std::string SplitTemplate<InheritType>::GetType() const { return DUI_CTR_SPLIT; }

template<>
inline std::string SplitTemplate<Box>::GetType() const { return DUI_CTR_SPLITBOX; }

template<typename InheritType>
void SplitTemplate<InheritType>::SetAttribute(const std::string& strName, const std::string& strValue)
{
    std::string strNewValue = this->GetExpandVarStrings(strValue);
    if (strName == ("enable_split_single")) {
        SetEnableSplitSingle(StringUtil::IsValueTrue(strNewValue));
    }
    else if (strName == ("double_click_reset")) {
        SetDoubleClickReset(StringUtil::IsValueTrue(strNewValue));
    }
    else if (strName == ("reset_anim")) {
        //Transition animation duration for double-click reset (milliseconds; 0 means no animation)
        SetResetAnimMillSeconds(StringUtil::StringToInt32(strNewValue));
    }
    else if (strName == ("drag_threshold")) {
        SetDragThreshold(StringUtil::StringToInt32(strNewValue));
    }
    else if (strName == ("left_top_ctrl_name")) {
        SetLeftTopCtrlName(strNewValue);
    }
    else if (strName == ("right_bottom_ctrl_name")) {
        SetRightBottomCtrlName(strNewValue);
    }
    else if (strName == ("keyboard_step")) {
        SetKeyboardStep(StringUtil::StringToInt32(strNewValue));
    }
    else if (strName == ("drag_size_tip")) {
        SetDragSizeTip(StringUtil::IsValueTrue(strNewValue));
    }
    else {
        BaseClass::SetAttribute(strName, strNewValue);
    }
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetEnableSplitSingle(bool bEnableSplitSingle)
{
    m_bEnableSplitSingle = bEnableSplitSingle;
    UpdateCursor();
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsEnableSplitSingle() const
{
    return m_bEnableSplitSingle;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetDoubleClickReset(bool bDoubleClickReset)
{
    m_bDoubleClickReset = bDoubleClickReset;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsDoubleClickReset() const
{
    return m_bDoubleClickReset;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetResetAnimMillSeconds(int32_t nMillSeconds)
{
    if (nMillSeconds < 0) {
        nMillSeconds = 0;
    }
    m_nResetAnimMs = nMillSeconds;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetResetAnimMillSeconds() const
{
    return m_nResetAnimMs;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetDragThreshold(int32_t nDragThreshold)
{
    if (nDragThreshold < 0) {
        nDragThreshold = 0;
    }
    m_nDragThreshold = nDragThreshold;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetDragThreshold() const
{
    return m_nDragThreshold;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetLeftTopCtrlName(const std::string& strCtrlName)
{
    m_sLeftTopCtrlName = strCtrlName;
}

template<typename InheritType>
const std::string& SplitTemplate<InheritType>::GetLeftTopCtrlName() const
{
    return m_sLeftTopCtrlName;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetRightBottomCtrlName(const std::string& strCtrlName)
{
    m_sRightBottomCtrlName = strCtrlName;
}

template<typename InheritType>
const std::string& SplitTemplate<InheritType>::GetRightBottomCtrlName() const
{
    return m_sRightBottomCtrlName;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetKeyboardStep(int32_t nKeyboardStep)
{
    if (nKeyboardStep < 0) {
        nKeyboardStep = 0;
    }
    m_nKeyboardStep = nKeyboardStep;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetKeyboardStep() const
{
    return m_nKeyboardStep;
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetDragSizeTip(bool bDragSizeTip)
{
    m_bDragSizeTip = bDragSizeTip;
    if (!m_bDragSizeTip) {
        HideDragSizeTip();
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsDragSizeTip() const
{
    return m_bDragSizeTip;
}

template<typename InheritType>
void SplitTemplate<InheritType>::ShowDragSizeTip(int32_t nSize)
{
    if (!m_bDragSizeTip) {
        return;
    }
    Box* pParent = this->GetParent();
    if (pParent == nullptr) {
        return;
    }
    const DpiManager& dpi = this->Dpi();
    //Width and height of the tooltip (fixed size: avoid triggering parent re-layout when setting text, which would reset the float control's position)
    const int32_t nTipWidth = dpi.GetScaleInt(76);
    const int32_t nTipHeight = dpi.GetScaleInt(22);

    Label* pTip = dynamic_cast<Label*>(m_pDragSizeTip.get());
    if (pTip == nullptr) {
        //On first show, dynamically create the tooltip control (float control, not participating in parent layout)
        std::unique_ptr<Label> pOwnedTip = std::make_unique<Label>(this->GetWindow());
        pTip = pOwnedTip.get();
        pTip->SetFloat(true);
        //Keep externally set position: float control positions are not reset during parent layout
        pTip->SetKeepFloatPos(true);
        pTip->SetMouseEnabled(false);
        pTip->SetBkColor(("#E6323232"));
        const int32_t nRound = dpi.GetScaleInt(4);
        pTip->SetBorderRound(UiSize(nRound, nRound));
        pTip->SetTextStyle(TEXT_SINGLELINE | TEXT_HCENTER | TEXT_VCENTER, false);
        pTip->SetStateTextColor(kControlStateNormal, ("#FFFFFFFF"));
        //Use fixed values for width and height (instead of default auto); setting text only redraws without triggering layout reflow
        pTip->SetFixedWidth(UiFixedInt(nTipWidth), false, false);
        pTip->SetFixedHeight(UiFixedInt(nTipHeight), false, false);
        if (!pParent->AddOwnedItem(std::move(pOwnedTip))) {
            return;
        }
        m_pDragSizeTip = pTip;
        if (m_pDragSizeTip.get() == nullptr) {
            return;
        }
    }

    //Compute tooltip position: centered on the splitter, to the right in horizontal layout or below in vertical layout; if space is insufficient, place on the other side
    //Note: SetPos uses window coordinates (consistent with GetPos/GetRect)
    const UiRect rcSplit = this->GetPos();
    const UiRect rcParent = pParent->GetRect();
    const int32_t nMargin = dpi.GetScaleInt(6);
    int32_t nLeft = 0;
    int32_t nTop = 0;
    if (m_bHLayout) {
        nLeft = rcSplit.right + nMargin;
        if (nLeft + nTipWidth > rcParent.right) {
            nLeft = rcSplit.left - nTipWidth - nMargin;
        }
        nTop = rcSplit.top + (rcSplit.Height() - nTipHeight) / 2;
    }
    else {
        nTop = rcSplit.bottom + nMargin;
        if (nTop + nTipHeight > rcParent.bottom) {
            nTop = rcSplit.top - nTipHeight - nMargin;
        }
        nLeft = rcSplit.left + (rcSplit.Width() - nTipWidth) / 2;
    }
    //Clamp within the parent container (the tooltip is a child of the parent container and overflowing parts are clipped)
    if (nLeft + nTipWidth > rcParent.right) {
        nLeft = rcParent.right - nTipWidth;
    }
    if (nTop + nTipHeight > rcParent.bottom) {
        nTop = rcParent.bottom - nTipHeight;
    }
    if (nLeft < rcParent.left) {
        nLeft = rcParent.left;
    }
    if (nTop < rcParent.top) {
        nTop = rcParent.top;
    }
    pTip->SetPos(UiRect(nLeft, nTop, nLeft + nTipWidth, nTop + nTipHeight));
    //Displayed value uses 96 DPI logical pixels (consistent with the size units configured in XML)
    pTip->SetText(StringUtil::Printf(("%d px"), dpi.GetUnscaleInt(nSize)));
    pTip->SetVisible(true);
}

template<typename InheritType>
void SplitTemplate<InheritType>::HideDragSizeTip()
{
    Control* pTip = m_pDragSizeTip.get();
    if (pTip != nullptr) {
        pTip->SetVisible(false);
    }
}

template<typename InheritType>
Control* SplitTemplate<InheritType>::FindTargetControl(const std::string& strCtrlName) const
{
    if (strCtrlName.empty()) {
        return nullptr;
    }
    Window* pWindow = this->GetWindow();
    if (pWindow == nullptr) {
        return nullptr;
    }
    Control* pControl = pWindow->FindControl(strCtrlName);
    const Control* pThisControl = static_cast<const Control*>(this);
    if ((pControl == nullptr) || (pControl == pThisControl) || (!pControl->IsVisible()) || pControl->IsFloat()) {
        return nullptr;
    }
    return pControl;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsDragThresholdExceeded(int32_t nOffset)
{
    if (m_bDragThresholdExceeded) {
        return true;
    }
    if (m_nDragThreshold > 0) {
        //The threshold unit is 96 DPI logical pixels; scale by current DPI before comparing with the physical pixel offset
        const int32_t nThreshold = this->Dpi().GetScaleInt(m_nDragThreshold);
        const int32_t nAbsOffset = (nOffset >= 0) ? nOffset : -nOffset;
        if (nAbsOffset < nThreshold) {
            return false;
        }
    }
    m_bDragThresholdExceeded = true;
    return true;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsSplitDragValid() const
{
    bool bDragValid = false;
    if (IsEnableSplitSingle()) {
        bDragValid = (m_pLeftTop != nullptr) || (m_pRightBottom != nullptr);
    }
    else {
        bDragValid = (m_pLeftTop != nullptr) && (m_pRightBottom != nullptr);
    }
    return bDragValid;
}

template<typename InheritType>
void SplitTemplate<InheritType>::StopSplitDrag()
{
    Control* pLeftTop = m_pLeftTop;
    Control* pRightBottom = m_pRightBottom;
    bool bDragStarted = m_bDragStarted;

    //Clear the drag state first, then send the event (avoid ending the drag again during event handling)
    m_pLeftTop = nullptr;
    m_pRightBottom = nullptr;
    m_bDragStarted = false;
    HideDragSizeTip();

    if (bDragStarted) {
        this->SendEvent(kEventSplitDragEnd, (WPARAM)pLeftTop, (LPARAM)pRightBottom);
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsVLayout(Control* pControl) const
{
    const Box* pBox = dynamic_cast<Box*>(pControl);
    if (pBox == nullptr) {
        return false;
    }
    const Layout* pLayout = pBox->GetLayout();
    if (pLayout == nullptr) {
        return false;
    }
    return pLayout->IsVLayout();
}

template<typename InheritType>
bool SplitTemplate<InheritType>::IsHLayout(Control* pControl) const
{
    const Box* pBox = dynamic_cast<Box*>(pControl);
    if (pBox == nullptr) {
        return false;
    }
    const Layout* pLayout = pBox->GetLayout();
    if (pLayout == nullptr) {
        return false;
    }
    return pLayout->IsHLayout();
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetAxisSize(const Control* pControl) const
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return 0;
    }
    return m_bHLayout ? pControl->GetWidth() : pControl->GetHeight();
}

template<typename InheritType>
const UiFixedInt& SplitTemplate<InheritType>::GetAxisFixedSize(const Control* pControl) const
{
    ASSERT(pControl != nullptr);
    return m_bHLayout ? pControl->GetFixedWidth() : pControl->GetFixedHeight();
}

template<typename InheritType>
void SplitTemplate<InheritType>::SetAxisFixedSize(Control* pControl, int32_t nValue, bool bArrange)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    if (m_bHLayout) {
        pControl->SetFixedWidth(UiFixedInt(nValue), bArrange, false);
    }
    else {
        pControl->SetFixedHeight(UiFixedInt(nValue), bArrange, false);
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::ResetAxisFixedSize(Control* pControl, const UiFixedInt& fixedSize, bool bArrange)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return false;
    }
    if (GetAxisFixedSize(pControl) == fixedSize) {
        return false;
    }
    if (m_bHLayout) {
        pControl->SetFixedWidth(fixedSize, bArrange, false);
    }
    else {
        pControl->SetFixedHeight(fixedSize, bArrange, false);
    }
    return true;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetAxisMinSize(const Control* pControl) const
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return 0;
    }
    return m_bHLayout ? pControl->GetMinWidth() : pControl->GetMinHeight();
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetAxisMaxSize(const Control* pControl) const
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return 0;
    }
    return m_bHLayout ? pControl->GetMaxWidth() : pControl->GetMaxHeight();
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::GetParentAvailableSize(const Control* pControl) const
{
    Box* pParent = this->GetParent();
    ASSERT(pParent != nullptr);
    if (pParent == nullptr) {
        return 0;
    }
    //Target controls may be specified in other containers via left_top_ctrl_name / right_bottom_ctrl_name,
    //in which case available space should be computed from the target control's parent container
    Control* pTargetParent = (pControl != nullptr) ? pControl->GetParent() : nullptr;
    Box* pBox = dynamic_cast<Box*>(pTargetParent);
    const bool bSameParent = (pTargetParent == pParent);
    if (pBox != nullptr) {
        pParent = pBox;
    }

    UiRect rcParent = pParent->GetPosWithoutPadding();
    int32_t nAvailableSize = m_bHLayout ? rcParent.Width() : rcParent.Height();
    if (bSameParent) {
        //Subtract the space occupied by the splitter itself to ensure resizing does not push the splitter out of the parent container
        nAvailableSize -= (m_bHLayout ? this->GetWidth() : this->GetHeight());
    }

    //Subtract space occupied by other controls in the same container: fixed-size controls use their current size, stretch-type controls use their minimum size
    const Control* pThisControl = static_cast<const Control*>(this);
    const size_t nChildCount = pParent->GetItemCount();
    for (size_t i = 0; i < nChildCount; ++i) {
        Control* pChild = pParent->GetItemAt(i);
        if ((pChild == nullptr) || (pChild == pControl) || (pChild == pThisControl) ||
            !pChild->IsVisible() || pChild->IsFloat()) {
            continue;
        }
        if (GetAxisFixedSize(pChild).IsStretch()) {
            nAvailableSize -= GetAxisMinSize(pChild);
        }
        else {
            nAvailableSize -= GetAxisSize(pChild);
        }
    }
    if (nAvailableSize < 0) {
        nAvailableSize = 0;
    }
    return nAvailableSize;
}

template<typename InheritType>
void SplitTemplate<InheritType>::FindPrevNextControl(Control*& pPrev, Control*& pNext)
{
    pPrev = nullptr;
    pNext = nullptr;

    //First find adjacent controls before/after the splitter in the same parent container
    Control* pPrevSibling = nullptr;
    Control* pNextSibling = nullptr;
    Box* pParent = this->GetParent();
    if (pParent != nullptr) {
        size_t nChildCount = pParent->GetItemCount();
        bool bFoundThis = false;
        for (size_t i = 0; i < nChildCount; ++i) {
            Control* pControl = pParent->GetItemAt(i);
            if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
                continue;
            }
            if (bFoundThis) {
                pNextSibling = pControl;
                break;
            }
            const Control* pThisControl = static_cast<const Control*>(this);
            if (pControl == pThisControl) {
                bFoundThis = true;
            }
            else {
                pPrevSibling = pControl;
            }
        }
        if (!bFoundThis) {
            //The current control is not a direct child of the parent container, so adjacent controls cannot be determined
            pPrevSibling = nullptr;
            pNextSibling = nullptr;
        }
    }

    //If target control names are specified, use them first (supports cross-container resizing)
    if (m_sLeftTopCtrlName.empty()) {
        pPrev = pPrevSibling;
    }
    else {
        pPrev = FindTargetControl(m_sLeftTopCtrlName);
    }
    if (m_sRightBottomCtrlName.empty()) {
        pNext = pNextSibling;
    }
    else {
        pNext = FindTargetControl(m_sRightBottomCtrlName);
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::CanStartDrag()
{
    if (!this->IsEnabled()) {
        return false;
    }
    Box* pParent = this->GetParent();
    if ((pParent == nullptr) || (!IsHLayout(pParent) && !IsVLayout(pParent))) {
        return false;
    }
    Control* pPrev = nullptr;
    Control* pNext = nullptr;
    FindPrevNextControl(pPrev, pNext);
    if (IsEnableSplitSingle()) {
        return (pPrev != nullptr) || (pNext != nullptr);
    }
    return (pPrev != nullptr) && (pNext != nullptr);
}

template<typename InheritType>
void SplitTemplate<InheritType>::UpdateCursor()
{
    if ((this->IsEnabled()) && CanStartDrag()) {
        Box* pParent = this->GetParent();
        if (IsHLayout(pParent)) {
            //Horizontal layout: drag left/right
            if (this->GetCursorType() != CursorType::kCursorSizeWE) {
                this->SetCursorType(CursorType::kCursorSizeWE);
            }
            return;
        }
        else if (IsVLayout(pParent)) {
            //Vertical layout: drag up/down
            if (this->GetCursorType() != CursorType::kCursorSizeNS) {
                this->SetCursorType(CursorType::kCursorSizeNS);
            }
            return;
        }
    }
    //Currently not draggable: if the cursor is a resize cursor set by the splitter, restore the default cursor
    CursorType cursorType = this->GetCursorType();
    if ((cursorType == CursorType::kCursorSizeWE) || (cursorType == CursorType::kCursorSizeNS)) {
        this->SetCursorType(CursorType::kCursorArrow);
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::MouseEnter(const EventArgs& msg)
{
    //Show the resize cursor only when dragging is possible
    UpdateCursor();
    return BaseClass::MouseEnter(msg);
}

template<typename InheritType>
bool SplitTemplate<InheritType>::ButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    //Clear the previous drag state to avoid stale control pointers (e.g., if the control tree or parent layout changed between drags)
    StopSplitDrag();
    //Before a new drag starts, stop any unfinished reset animation to avoid competing over control sizes
    StopResetAnim();

    if (!this->IsEnabled()) {
        return bRet;
    }
    bool bStartDrag = false;
    if (PrepareDragTargets()) {
        m_ptStart = msg.ptMouse;
        m_bDragThresholdExceeded = false;
        //After gaining focus, keyboard operation is supported (arrow keys fine-tune size)
        this->SetFocus();

        //Enter drag state and send the drag-start event after redraw
        if (!m_bDragStarted) {
            m_bDragStarted = true;
            bStartDrag = true;
        }
    }
    this->Invalidate();
    if (bStartDrag) {
        this->SendEvent(kEventSplitDragBegin, (WPARAM)m_pLeftTop, (LPARAM)m_pRightBottom);
    }
    return bRet;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::PrepareDragTargets()
{
    Box* pParent = this->GetParent();
    if (pParent == nullptr) {
        return false;
    }
    Control* pPrev = nullptr;
    Control* pNext = nullptr;
    FindPrevNextControl(pPrev, pNext);
    bool bDragValid = false;
    if (IsEnableSplitSingle()) {
        bDragValid = (pPrev != nullptr) || (pNext != nullptr);
    }
    else {
        bDragValid = (pPrev != nullptr) && (pNext != nullptr);
    }
    bool bLayoutValid = false;
    if (bDragValid) {
        m_bHLayout = IsHLayout(pParent);
        bLayoutValid = m_bHLayout || IsVLayout(pParent);
    }
    if (!bLayoutValid) {
        return false;
    }

    m_pLeftTop = pPrev;
    m_pRightBottom = pNext;
    m_nLeftTopFixedValue = UiFixedInt(0);
    if (m_pLeftTop != nullptr) {
        m_nLeftTopFixedValue = GetAxisFixedSize(m_pLeftTop);
        if (!m_nLeftTopFixedValue.IsStretch()) {
            m_nLeftTopFixedValue.SetInt32(GetAxisSize(m_pLeftTop));
        }
    }

    m_nRightBottomFixedValue = UiFixedInt(0);
    if (m_pRightBottom != nullptr) {
        m_nRightBottomFixedValue = GetAxisFixedSize(m_pRightBottom);
        if (!m_nRightBottomFixedValue.IsStretch()) {
            m_nRightBottomFixedValue.SetInt32(GetAxisSize(m_pRightBottom));
        }
    }

    //Before the first drag starts, record both controls' fixed sizes (preserving fixed/stretch/auto types) for double-click reset
    if (!m_bInitSizeCaptured) {
        m_nLeftTopInitFixedValue = (m_pLeftTop != nullptr) ? GetAxisFixedSize(m_pLeftTop) : UiFixedInt(0);
        m_nRightBottomInitFixedValue = (m_pRightBottom != nullptr) ? GetAxisFixedSize(m_pRightBottom) : UiFixedInt(0);
        m_bInitSizeCaptured = true;
    }

    //If both controls are stretch type, make the left (top) one non-stretch to allow dragging
    if ((m_pLeftTop != nullptr) && (m_pRightBottom != nullptr) &&
        m_nLeftTopFixedValue.IsStretch() && m_nRightBottomFixedValue.IsStretch()) {
        m_nLeftTopFixedValue.SetInt32(GetAxisSize(m_pLeftTop));
    }
    return true;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::ButtonUp(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonUp(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    StopSplitDrag();
    return bRet;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::ButtonDoubleClick(const EventArgs& msg)
{
    bool bRet = BaseClass::ButtonDoubleClick(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    if (!m_bDoubleClickReset || !m_bInitSizeCaptured || !CanStartDrag()) {
        return bRet;
    }
    //Double-click reset: restore both controls to their sizes before the first drag
    Control* pPrev = nullptr;
    Control* pNext = nullptr;
    FindPrevNextControl(pPrev, pNext);
    m_bHLayout = IsHLayout(this->GetParent());

    //First stop any unfinished reset animation
    StopResetAnim();

    if ((m_nResetAnimMs <= 0) || ((pPrev == nullptr) && (pNext == nullptr))) {
        ApplyResetImmediately();
        return bRet;
    }

    //Compute the animation start and target sizes (the animation value represents the left/top control's size)
    const int32_t nFrom = (pPrev != nullptr) ? GetAxisSize(pPrev) : GetAxisSize(pNext);
    const int32_t nTotal = ((pPrev != nullptr) && (pNext != nullptr)) ? (GetAxisSize(pPrev) + GetAxisSize(pNext)) : 0;
    const int32_t nTo = CalcResetTargetSize(pPrev, pNext, nTotal);
    if (nTo < 0) {
        //Cannot estimate the animation target (e.g., only one control and restoring to stretch type); reset immediately
        ApplyResetImmediately();
        return bRet;
    }
    if (nFrom == nTo) {
        //Size unchanged; reset immediately (restoring the controls' original size types)
        ApplyResetImmediately();
        return bRet;
    }
    StartResetAnim(pPrev, pNext, nFrom, nTo, nTotal);
    return bRet;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::CalcResetTargetSize(const Control* pPrev, const Control* pNext, int32_t nTotal) const
{
    //Determine the animation target: prefer the left (top) control; use the right (bottom) control if it is the only one
    const Control* pFirst = (pPrev != nullptr) ? pPrev : pNext;
    if (pFirst == nullptr) {
        return -1;
    }
    const UiFixedInt& initFirst = (pPrev != nullptr) ? m_nLeftTopInitFixedValue : m_nRightBottomInitFixedValue;
    const UiFixedInt& initOther = (pPrev != nullptr) ? m_nRightBottomInitFixedValue : m_nLeftTopInitFixedValue;

    int32_t nTarget = -1;
    if (!initFirst.IsStretch()) {
        //Restoring to fixed size: directly use the value recorded before the first drag
        nTarget = initFirst.GetInt32();
    }
    else if ((pPrev != nullptr) && (pNext != nullptr) && !initOther.IsStretch()) {
        //Restoring to stretch type: subtract the other side's fixed size from the sum of both sizes
        nTarget = nTotal - initOther.GetInt32();
    }
    else if ((pPrev != nullptr) && (pNext != nullptr)) {
        //Both sides restore to stretch type: compute by equal division
        nTarget = nTotal / 2;
    }
    else {
        //Only one control and restoring to stretch type: the final size is decided by the parent container and cannot be estimated
        return -1;
    }
    //Clamp to the control's allowed minimum/maximum size range
    const int32_t nMinSize = GetAxisMinSize(pFirst);
    const int32_t nMaxSize = GetAxisMaxSize(pFirst);
    if (nTarget < nMinSize) {
        nTarget = nMinSize;
    }
    if (nTarget > nMaxSize) {
        nTarget = nMaxSize;
    }
    return nTarget;
}

template<typename InheritType>
void SplitTemplate<InheritType>::StartResetAnim(Control* pPrev, Control* pNext, int32_t nFrom, int32_t nTo, int32_t nTotal)
{
    //During the animation, convert both controls to fixed sizes to prevent parent auto-layout from interrupting the animation
    if (pPrev != nullptr) {
        SetAxisFixedSize(pPrev, nFrom, false);
    }
    if (pNext != nullptr) {
        const int32_t nNext = (nTotal > 0) ? (nTotal - nFrom) : GetAxisSize(pNext);
        SetAxisFixedSize(pNext, nNext, false);
    }
    //Trigger layout: prefer triggering via the target control to support target controls in other containers
    Control* pArrangeControl = (pNext != nullptr) ? pNext : pPrev;
    if (pArrangeControl != nullptr) {
        pArrangeControl->ArrangeAncestor();
    }
    else {
        this->ArrangeAncestor();
    }

    m_pResetAnimPrev = pPrev;
    m_pResetAnimNext = pNext;
    m_nResetAnimTotal = nTotal;

    m_pResetAnimPlayer = std::make_unique<AnimationPlayer>();
    m_pResetAnimPlayer->SetAnimationType(AnimationType::kAnimationNone);
    //Ease-out effect: the reset starts fast and slows down, matching the intuition of "returning to the default size"
    m_pResetAnimPlayer->SetEasingFunctionType(EaseOutCubic);
    m_pResetAnimPlayer->SetTotalMillSeconds(m_nResetAnimMs);
    m_pResetAnimPlayer->SetFrameIntervalMillSeconds(16);
    m_pResetAnimPlayer->SetStartValue(nFrom);
    m_pResetAnimPlayer->SetEndValue(nTo);

    ControlPtrT<SplitTemplate<InheritType>> pThis(this);
    m_pResetAnimPlayer->SetPlayCallback([pThis](int32_t nValue) {
        if (pThis == nullptr) {
            return;
        }
        pThis->OnResetAnimFrame(nValue);
    });
    m_pResetAnimPlayer->SetCompleteCallback([pThis]() {
        if (pThis == nullptr) {
            return;
        }
        pThis->OnResetAnimFinished();
    });
    m_pResetAnimPlayer->Start();
}

template<typename InheritType>
void SplitTemplate<InheritType>::StopResetAnim()
{
    if (m_pResetAnimPlayer != nullptr) {
        m_pResetAnimPlayer->SetPlayCallback(nullptr);
        m_pResetAnimPlayer->SetCompleteCallback(nullptr);
        m_pResetAnimPlayer->Stop();
        m_pResetAnimPlayer.reset();
    }
    m_pResetAnimPrev = nullptr;
    m_pResetAnimNext = nullptr;
    m_nResetAnimTotal = 0;
}

template<typename InheritType>
void SplitTemplate<InheritType>::OnResetAnimFrame(int32_t nValue)
{
    Control* pPrev = m_pResetAnimPrev.get();
    Control* pNext = m_pResetAnimNext.get();
    if ((pPrev == nullptr) && (pNext == nullptr)) {
        return;
    }
    if ((pPrev != nullptr) && (pNext != nullptr)) {
        //Animate both controls together: the sum of their sizes remains unchanged
        SetAxisFixedSize(pPrev, nValue, false);
        SetAxisFixedSize(pNext, m_nResetAnimTotal - nValue, true);
    }
    else if (pPrev != nullptr) {
        SetAxisFixedSize(pPrev, nValue, true);
    }
    else if (pNext != nullptr) {
        SetAxisFixedSize(pNext, nValue, true);
    }
}

template<typename InheritType>
void SplitTemplate<InheritType>::OnResetAnimFinished()
{
    m_pResetAnimPlayer.reset();

    //Animation ends: restore both controls' original size types (fixed/stretch/auto)
    bool bAdjusted = false;
    Control* pPrev = m_pResetAnimPrev.get();
    if ((pPrev != nullptr) && ResetAxisFixedSize(pPrev, m_nLeftTopInitFixedValue, false)) {
        bAdjusted = true;
    }
    Control* pNext = m_pResetAnimNext.get();
    if ((pNext != nullptr) && ResetAxisFixedSize(pNext, m_nRightBottomInitFixedValue, false)) {
        bAdjusted = true;
    }
    m_pResetAnimPrev = nullptr;
    m_pResetAnimNext = nullptr;
    m_nResetAnimTotal = 0;

    //Trigger layout uniformly to ensure final positions are correct after restoring stretch/auto types
    //(prefer triggering via the target control to support target controls in other containers)
    Control* pArrangeControl = (pPrev != nullptr) ? pPrev : pNext;
    if (pArrangeControl != nullptr) {
        pArrangeControl->ArrangeAncestor();
    }
    else {
        this->ArrangeAncestor();
    }
    if (bAdjusted) {
        this->Invalidate();
    }
}

template<typename InheritType>
void SplitTemplate<InheritType>::ApplyResetImmediately()
{
    Control* pPrev = nullptr;
    Control* pNext = nullptr;
    FindPrevNextControl(pPrev, pNext);

    bool bAdjusted = false;
    if ((pPrev != nullptr) && ResetAxisFixedSize(pPrev, m_nLeftTopInitFixedValue, false)) {
        bAdjusted = true;
    }
    if ((pNext != nullptr) && ResetAxisFixedSize(pNext, m_nRightBottomInitFixedValue, false)) {
        bAdjusted = true;
    }
    if (bAdjusted) {
        //After both controls' values are restored, trigger layout uniformly (prefer triggering via the target control to support target controls in other containers)
        Control* pArrangeControl = (pPrev != nullptr) ? pPrev : pNext;
        if (pArrangeControl != nullptr) {
            pArrangeControl->ArrangeAncestor();
        }
        else {
            this->ArrangeAncestor();
        }
        this->Invalidate();
    }
}

template<typename InheritType>
bool SplitTemplate<InheritType>::OnWindowKillFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnWindowKillFocus(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    //When the window loses focus, ButtonUp is not received, so dragging must end (avoid leaving stale drag state; redraw after drag state changes)
    this->Invalidate();
    StopSplitDrag();
    return bRet;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::OnKeyDown(const EventArgs& msg)
{
    bool bRet = BaseClass::OnKeyDown(msg);
    if (bRet || msg.IsSenderExpired()) {
        return bRet;
    }
    if ((msg.eventType != kEventKeyDown) || !this->IsEnabled() || !this->IsKeyboardEnabled() || (m_nKeyboardStep <= 0)) {
        return bRet;
    }
    Box* pParent = this->GetParent();
    if (pParent == nullptr) {
        return bRet;
    }
    const bool bHLayout = IsHLayout(pParent);
    if (!bHLayout && !IsVLayout(pParent)) {
        return bRet;
    }

    //Handle only arrow keys along the layout direction: left/right for horizontal layout, up/down for vertical layout
    int32_t nDirection = 0;
    if (bHLayout) {
        if (msg.vkCode == kVK_LEFT) {
            nDirection = -1;
        }
        else if (msg.vkCode == kVK_RIGHT) {
            nDirection = 1;
        }
    }
    else {
        if (msg.vkCode == kVK_UP) {
            nDirection = -1;
        }
        else if (msg.vkCode == kVK_DOWN) {
            nDirection = 1;
        }
    }
    if (nDirection == 0) {
        return bRet;
    }

    //Adjust by step by default; Shift + arrow keys uses a larger step (10x step)
    int32_t nStep = this->Dpi().GetScaleInt(m_nKeyboardStep);
    if ((msg.modifierKey & kShift) != 0) {
        nStep *= 10;
    }
    if (nStep <= 0) {
        nStep = 1;
    }
    //Before keyboard adjustment, stop any unfinished reset animation to avoid competing over control sizes
    StopResetAnim();
    if (!PrepareDragTargets()) {
        return bRet;
    }
    const int32_t nOffset = nDirection * nStep;
    if ((m_pLeftTop != nullptr) && (m_pRightBottom != nullptr)) {
        ApplyDragOffset(nOffset);
    }
    else {
        ApplyDragOffsetSingle(nOffset);
    }
    return true;
}

template<typename InheritType>
int32_t SplitTemplate<InheritType>::CalculateControlPos(const int32_t nTotal, const int32_t nOffset,
                                                       Control* pFirst, const UiFixedInt& nFirstFixedInt,
                                                       const Control* pSecond) const
{
    ASSERT((pFirst != nullptr) && (pSecond != nullptr));
    if ((pFirst == nullptr) || (pSecond == nullptr)) {
        return 0;
    }
    int32_t nMin = GetAxisMinSize(pFirst);          //Minimum value
    int32_t nMax = GetAxisMaxSize(pFirst);          //Maximum value
    int32_t nSecondMin = GetAxisMinSize(pSecond);   //Minimum value of the control on the other side

    //The maximum must leave minimum space for the other control (even if the other side's minimum is 0, it must not exceed the total size)
    int32_t nMaxBySecond = nTotal - nSecondMin;
    if (nMax > nMaxBySecond) {
        nMax = nMaxBySecond;
    }
    //The maximum cannot be less than the minimum (when configurations conflict, this control's minimum takes precedence)
    if (nMax < nMin) {
        nMax = nMin;
    }

    //New value, may be positive or negative (accumulated mouse offset from the value at mouse press)
    int32_t nNewValue = nFirstFixedInt.GetInt32() + nOffset;
    //Clamp to not less than the minimum
    if (nNewValue < nMin) {
        nNewValue = nMin;
    }
    //Clamp to not greater than the maximum
    if (nNewValue > nMax) {
        nNewValue = nMax;
    }
    return nNewValue;
}

template<typename InheritType>
bool SplitTemplate<InheritType>::MouseMove(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseMove(msg);
    if (!IsSplitDragValid() || !this->IsMouseFocused()) {
        return bRet;
    }

    if ((m_pLeftTop == nullptr) || (m_pRightBottom == nullptr)) {
        //Only one control needs resizing
        OnMouseMoveSingle(msg);
        return bRet;
    }

    int32_t nOffset = 0; //Drag range (width or height offset, may be positive or negative)
    if (m_bHLayout) {
        nOffset = msg.ptMouse.x - m_ptStart.x;
    }
    else {
        nOffset = msg.ptMouse.y - m_ptStart.y;
    }

    //Dragged in place; no adjustment needed
    if (nOffset == 0) {
        return bRet;
    }

    //Do not resize until the mouse movement exceeds the drag threshold (avoid size changes from slight jitter)
    if (!IsDragThresholdExceeded(nOffset)) {
        return bRet;
    }
    ApplyDragOffset(nOffset);
    //Show the current size tooltip (only while mouse-dragging)
    Control* pTipControl = (m_pLeftTop != nullptr) ? m_pLeftTop : m_pRightBottom;
    if (pTipControl != nullptr) {
        ShowDragSizeTip(GetAxisSize(pTipControl));
    }
    return bRet;
}

template<typename InheritType>
void SplitTemplate<InheritType>::ApplyDragOffset(int32_t nOffset)
{
    if ((m_pLeftTop == nullptr) || (m_pRightBottom == nullptr)) {
        return;
    }
    int32_t nTotal = 0; //Total width or total height
    bool bLeftTopFixed = !m_nLeftTopFixedValue.IsStretch();
    bool bRightBottomFixed = !m_nRightBottomFixedValue.IsStretch();
    if (bLeftTopFixed && bRightBottomFixed) {
        nTotal = m_nLeftTopFixedValue.GetInt32() + m_nRightBottomFixedValue.GetInt32();
    }
    else {
        nTotal = GetAxisSize(m_pLeftTop) + GetAxisSize(m_pRightBottom);
    }

    //Do not adjust stretch-type controls; let the parent container adjust them automatically
    Control* pControl1 = nullptr;
    Control* pControl2 = nullptr;
    int32_t nNewValue1 = -1;
    int32_t nNewValue2 = -1;
    if (bLeftTopFixed && bRightBottomFixed) {
        //Both controls have fixed sizes: first compute the first control's new value from the mouse offset, then compute the second control's new value from the total size,
        //ensuring the sum of both controls' sizes remains unchanged and neither control exceeds its allowed range
        const int32_t nFirstMin = GetAxisMinSize(m_pLeftTop);
        const int32_t nFirstMax = GetAxisMaxSize(m_pLeftTop);
        const int32_t nSecondMin = GetAxisMinSize(m_pRightBottom);
        const int32_t nSecondMax = GetAxisMaxSize(m_pRightBottom);
        //Allowed minimum and maximum for the first control (while leaving enough space for the second control)
        int32_t nValidMin = nFirstMin;
        int32_t nValidMax = nFirstMax;
        if (nValidMin < nTotal - nSecondMax) {
            nValidMin = nTotal - nSecondMax;
        }
        if (nValidMax > nTotal - nSecondMin) {
            nValidMax = nTotal - nSecondMin;
        }
        if (nValidMax < nValidMin) {
            //When configured minimum/maximum values conflict, prioritize satisfying both controls' minimums
            nValidMax = nValidMin;
        }
        int32_t nNewValue = m_nLeftTopFixedValue.GetInt32() + nOffset;
        if (nNewValue < nValidMin) {
            nNewValue = nValidMin;
        }
        if (nNewValue > nValidMax) {
            nNewValue = nValidMax;
        }
        pControl1 = m_pLeftTop;
        pControl2 = m_pRightBottom;
        nNewValue1 = nNewValue;
        nNewValue2 = nTotal - nNewValue;
    }
    else if (bLeftTopFixed) {
        pControl1 = m_pLeftTop;
        nNewValue1 = CalculateControlPos(nTotal, nOffset, m_pLeftTop, m_nLeftTopFixedValue, m_pRightBottom);
    }
    else if (bRightBottomFixed) {
        pControl2 = m_pRightBottom;
        nNewValue2 = CalculateControlPos(nTotal, -nOffset, m_pRightBottom, m_nRightBottomFixedValue, m_pLeftTop);
    }
    else {
        //Both controls are stretch type; do not adjust
        return;
    }

    //Set the new value only when the size changes, avoiding unnecessary layout and event notifications
    bool bAdjust1 = (pControl1 != nullptr) && (nNewValue1 >= 0) && (nNewValue1 != GetAxisSize(pControl1));
    bool bAdjust2 = (pControl2 != nullptr) && (nNewValue2 >= 0) && (nNewValue2 != GetAxisSize(pControl2));
    if (!bAdjust1 && !bAdjust2) {
        return;
    }
    if (bAdjust1) {
        //When both sides need adjustment, the first side only modifies its value and the second side triggers layout (avoiding two layouts per mouse move)
        SetAxisFixedSize(pControl1, nNewValue1, !bAdjust2);
    }
    if (bAdjust2) {
        SetAxisFixedSize(pControl2, nNewValue2, true);
    }
    this->SendEvent(kEventSplitDraged, (WPARAM)pControl1, (LPARAM)pControl2);
}

template<typename InheritType>
void SplitTemplate<InheritType>::OnMouseMoveSingle(const EventArgs& msg)
{
    //Resize the control only when an adjacent control exists on one side
    if ((m_pLeftTop == nullptr) == (m_pRightBottom == nullptr)) {
        return;
    }
    const UiFixedInt& nFixedInt = (m_pLeftTop != nullptr) ? m_nLeftTopFixedValue : m_nRightBottomFixedValue;
    if (nFixedInt.IsStretch()) {
        //The control is stretch type; do not adjust
        return;
    }

    int32_t nOffset = 0; //Drag range (width or height offset, may be positive or negative)
    if (m_bHLayout) {
        nOffset = msg.ptMouse.x - m_ptStart.x;
    }
    else {
        nOffset = msg.ptMouse.y - m_ptStart.y;
    }
    if (nOffset == 0) {
        return;
    }

    //Do not resize until the mouse movement exceeds the drag threshold (avoid size changes from slight jitter)
    if (!IsDragThresholdExceeded(nOffset)) {
        return;
    }
    ApplyDragOffsetSingle(nOffset);
    //Show the current size tooltip (only while mouse-dragging)
    Control* pTipControl = (m_pLeftTop != nullptr) ? m_pLeftTop : m_pRightBottom;
    if (pTipControl != nullptr) {
        ShowDragSizeTip(GetAxisSize(pTipControl));
    }
}

template<typename InheritType>
void SplitTemplate<InheritType>::ApplyDragOffsetSingle(int32_t nOffset)
{
    //Resize the control only when an adjacent control exists on one side
    if ((m_pLeftTop == nullptr) == (m_pRightBottom == nullptr)) {
        return;
    }
    Control* pControl = (m_pLeftTop != nullptr) ? m_pLeftTop : m_pRightBottom;
    const UiFixedInt& nFixedInt = (m_pLeftTop != nullptr) ? m_nLeftTopFixedValue : m_nRightBottomFixedValue;
    if (nFixedInt.IsStretch()) {
        //The control is stretch type; do not adjust
        return;
    }

    //New value: not less than minimum, not greater than maximum, and not exceeding the parent container's available space
    int32_t nNewValue = nFixedInt.GetInt32() + nOffset;
    int32_t nMin = GetAxisMinSize(pControl);
    int32_t nMax = GetAxisMaxSize(pControl);
    int32_t nParentMax = GetParentAvailableSize(pControl);
    if (nMax > nParentMax) {
        nMax = nParentMax;
    }
    if (nMax < nMin) {
        nMax = nMin;
    }
    if (nNewValue < nMin) {
        nNewValue = nMin;
    }
    if (nNewValue > nMax) {
        nNewValue = nMax;
    }
    if (nNewValue == GetAxisSize(pControl)) {
        //Size unchanged; no adjustment needed
        return;
    }
    SetAxisFixedSize(pControl, nNewValue, true);
    this->SendEvent(kEventSplitDraged, (WPARAM)pControl, (LPARAM)nullptr);
}

typedef SplitTemplate<Control> Split;
typedef SplitTemplate<Box> SplitBox;

}//name space ui

#endif // UI_CONTROL_SPLIT_H_
