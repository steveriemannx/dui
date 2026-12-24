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

    /// 重写父类方法，提供个性化功能，请参考父类声明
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
        //wParam 指向控件成员 URL 的缓冲区，仅在本次同步事件派发期间有效
        //（不再指向局部副本，避免事件返回后指针悬空）
        SendEvent(kEventLinkClick, (WPARAM)m_url.c_str());
    }

public:
    /** 设置URL
    */
    void SetUrl(const std::string& url)
    {
        m_url = url;
        if (IsShowUrlTooltip()) {
            //更新Tooltip
            SetShowUrlTooltip(IsShowUrlTooltip());
        }
    }

    /** 获取URL
    */
    std::string GetUrl() const
    {
        return m_url.c_str();
    }

    /** 是否设置URL为tooltip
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

    /** 是否显示URL为tootip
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
