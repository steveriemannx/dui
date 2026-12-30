#ifndef UI_CONTROL_IPADDRESS_H_
#define UI_CONTROL_IPADDRESS_H_

#include "dui/Box/HBox.h"

namespace ui
{
/** IP address control
*/
class RichEdit;
class DUI_API IPAddress: public HBox
{
    typedef HBox BaseClass;
public:
    explicit IPAddress(Window* pWindow);

    /** Get the control type
    */
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Let the control get focus
     */
    virtual void SetFocus() override;

    /** Set the IP address
    */
    void SetIPAddress(const std::string& ipAddress);

    /** Get the IP address
    */
    std::string GetIPAddress() const;

    /** Whether all four segments have been filled in (without validating the value range)
     */
    bool IsComplete() const;

    /** Whether this is a complete and valid IP address (all four segments are filled in, and each segment is a pure number from 0 to 255)
     */
    bool IsValid() const;

    /** Clear the IP address
     */
    void ClearIPAddress();

    /** Whether the control is focused (focused when any segment edit box has focus)
     */
    virtual bool IsFocused() const override;

protected:

    /** Initialize interface
    */
    virtual void OnInit() override;

    /** Dispatch the message to the message handler
     * @param[in] msg The message content
     */
    virtual void SendEventMsg(const EventArgs& msg) override;

    /** Focus change event of the edit controls
    */
    void OnKillFocusEvent(RichEdit* pRichEdit, Control* pNewFocus);

    /** Text change event of an edit box
    */
    void OnSegmentTextChanged(size_t index);

    /** Key event of an edit box
     * @return Returning true means the key was not consumed by this control and continues to the edit box's default handling;
     *         returning false means the key has been consumed and the edit box will not process it further
     */
    bool OnSegmentKeyDown(size_t index, const EventArgs& msg);

    /** Focus gained event of an edit box
    */
    void OnSegmentSetFocus(size_t index);

private:
    /** Give the edit box of the specified segment focus
     * @param[in] bSelectAll Whether to select all content of that segment
     * @param[in] bCaretAtStart When not selecting all, whether to place the caret at the start of the segment (at the end when false)
     */
    void FocusSegment(size_t index, bool bSelectAll, bool bCaretAtStart = false);

    /** Silently apply the values of the four segments (without triggering text change events)
     * @param[in] values Values of the four segments (already clamped to 0~255)
     */
    void ApplyIPAddress(const int32_t values[4]);

    /** Get the raw text of the four segment edit boxes (joined with '.', e.g. "1..0.1"), used to determine whether the value actually changed
    */
    std::string GetSegmentText() const;

    /** Refresh the background color of each segment edit box (the currently focused segment is highlighted)
    */
    void UpdateSegmentBkColor();

    /** Send a text change event externally when the current IP address changes
    */
    void NotifyValueChanged();

    /** Get the value of the specified segment
    */
    int32_t GetSegmentNumber(size_t index) const;

    /** Set the value of the specified segment
    */
    void SetSegmentNumber(size_t index, int32_t nValue);

private:
    /** Edit box list (created and owned by this control; external calls to RemoveAllItems are not supported)
    */
    std::vector<RichEdit*> m_editList;

    /** The control that last had focus
    */
    RichEdit* m_pLastFocus;

    /** Initial value cache of the IP address (only used for values set before initialization; after initialization the text of each segment edit box takes precedence)
    */
    UiString m_ipAddress;

    /** Raw text of the four segments last notified externally (used to determine whether the value actually changed)
    */
    UiString m_lastIPAddress;

    /** Index of the currently focused segment; -1 means no segment is focused
    */
    int32_t m_nFocusIndex;

    /** Whether empty values are allowed (when true, if all four segments are empty, GetIPAddress returns an empty string)
    */
    bool m_bAllowEmpty;

    /** Width of each segment edit box (logical pixels)
    */
    int32_t m_nSegmentWidth;
};

}//namespace ui

#endif //UI_CONTROL_IPADDRESS_H_
