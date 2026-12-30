#ifndef UI_CONTROL_HYPER_LINK_H_
#define UI_CONTROL_HYPER_LINK_H_

#include "dui/Control/Label.h"

namespace ui {

/** Text with a hyperlink; if the URL is empty, it can be used as a normal text button
*/
class DUI_API HyperLink : public Label
{
    typedef Label BaseClass;
public:
    explicit HyperLink(Window* pWindow):
        Label(pWindow)
    {
    }

    /// Overrides the base class methods to provide specialized behavior; see the base class declarations
    virtual std::string GetType() const override { return DUI_CTR_HYPER_LINK; }
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override
    {
        if (strName == "url") {
            m_url = strValue;
        }
        else {
            BaseClass::SetAttribute(strName, strValue);
        }
    }

    virtual void Activate(const EventArgs* /*pMsg*/) override
    {
        if (!IsActivatable()) {
            return;
        }
        // wParam points to the buffer of the control member URL and is valid only during this synchronous event dispatch
        // (it no longer points to a local copy, avoiding a dangling pointer after the event returns)
        SendEvent(kEventLinkClick, (WPARAM)m_url.c_str());
    }

public:
    /** Sets the URL
    */
    void SetUrl(const std::string& url)
    {
        m_url = url;
        if (IsShowUrlTooltip()) {
            // Update the tooltip
            SetShowUrlTooltip(IsShowUrlTooltip());
        }
    }

    /** Gets the URL
    */
    std::string GetUrl() const
    {
        return m_url.c_str();
    }

    /** Sets whether to show the URL as a tooltip
    */
    void SetShowUrlTooltip(bool bShowUrlTooltip)
    {
        m_bShowUrlTooltip = bShowUrlTooltip;
        if (bShowUrlTooltip) {
            SetToolTipText(GetUrl());
        }
        else {
            SetToolTipText("");
        }
    }

    /** Gets whether the URL is shown as a tooltip
    */
    bool IsShowUrlTooltip() const
    {
        return m_bShowUrlTooltip;
    }

public:
    /** Listen to the event of the hyperlink being clicked
     * @param [in] callback The callback function after the hyperlink is clicked
     * @param [in] callbackID The ID corresponding to this callback function (used to remove the callback function)
     */
    void AttachLinkClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLinkClick, callback, callbackID); }

private:
    /** URL
    */
    UiString m_url;
    bool m_bShowUrlTooltip = true;
};

}    // namespace ui

#endif // UI_CONTROL_HYPER_LINK_H_
