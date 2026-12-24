#ifndef UI_CONTROL_TEXT_DRAWER_H_
#define UI_CONTROL_TEXT_DRAWER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Control/RichText.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Implementation class for text drawing, supports plain text drawing and RichText text drawing
*/
class DUI_API TextDrawer
{
public:
    TextDrawer();
    ~TextDrawer();

public:
    /** Calculate the width and height of the specified text string
     * @param [in] pRender Rendering engine object
     * @param [in] strText Text content
     * @param [in] measureParam Parameters related to measurement
     * @param [in] fontId Default font ID
     * @param [in] bRichText true means the text content is RichText, false means the text content is plain text
     * @param [in] pOwner Associated control interface
     * @return Returns the width and height of the text string, with the result expressed as a rectangle
     */
    UiRect MeasureString(IRender* pRender,
                         const std::string& strText,
                         const MeasureStringParam& measureParam,
                         const std::string& fontId,
                         bool bRichText,
                         Control* pOwner);

    /** Draw text
     * @param [in] pRender Rendering engine object
     * @param [in] strText Text content
     * @param [in] drawParam Parameters related to text drawing
     * @param [in] fontId Default font ID
     * @param [in] bRichText true means the text content is RichText, false means the text content is plain text
     * @param [in] pOwner Associated control interface
     */
    void DrawString(IRender* pRender,
                    const std::string& strText,
                    const DrawStringParam& drawParam,
                    const std::string& fontId,
                    bool bRichText,
                    Control* pOwner);

    /** Set that the original text content has changed (when the text content changes, it needs to be re-parsed)
    */
    void SetTextChanged();

    /** 关联控件的窗口发生变化（同步RichText关联的窗口，避免每次测量/绘制都切换窗口）
    * @param [in] pOwner 关联的控件接口
    */
    void OnWindowChanged(Control* pOwner);

    /** 去除富文本标记，返回纯文本
     *  用于纵向文本的降级绘制，以及富文本模式的ToolTip显示
     */
    static std::string ToPlainText(const std::string& strRichText);

private:
    /** 同步RichText关联的窗口（仅在窗口真正变化时才切换，避免重复解析文本）
    * @param [in] pOwner 关联的控件接口
    */
    void SyncWindow(Control* pOwner);

    /** 获取纵向文本降级显示时使用的纯文本（带缓存，避免每帧解析）
    */
    const std::string& GetPlainText(const std::string& strText);

    /** 同步文字绘制属性
    * @param [in] uFormat 文字的格式，参见 enum DrawStringFormat 类型定义
    * @param [in] fSpacingMul 行间距倍数: 字体大小的倍数比例（默认值通常为 1.0，即 100% 字体大小）
    * @param [in] fSpacingAdd 行间距附加量: 是固定的附加像素值（默认值通常为 0）
    * @param [in] fLetterSpacing 两个相邻字符之间的间隔（像素，已经完成DPI缩放）
    * @param [in] fontId 默认的字体ID
    */
    void UpdateTextDrawProps(uint32_t uFormat, float fSpacingMul, float fSpacingAdd, float fLetterSpacing, const std::string& fontId);

private:
    /** RichText模式使用的实现与缓存（仅在需要时创建，普通文本模式不占用这部分内存）
    */
    struct RichTextState;

    /** 获取RichText状态，首次使用时创建
    */
    RichTextState& EnsureRichTextState();

    /** RichText相关状态（延迟创建，普通文本模式为空指针）
    */
    std::unique_ptr<RichTextState> m_pRichTextState;
};

}//namespace ui

#endif //UI_CONTROL_TEXT_DRAWER_H_
