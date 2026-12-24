#ifndef UI_CORE_CONTROL_FINDER_H_
#define UI_CORE_CONTROL_FINDER_H_

#include "dui/Core/UiPoint.h"
#include "dui/Core/ControlPtrT.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace ui 
{
// Flags for Control::GetControlFlags()
#define UIFLAG_DEFAULT       0x00000000        // Default state
#define UIFLAG_TABSTOP       0x00000001        // Whether the control is allowed to get focus when TAB switches focus

// FindControl() 的查找标志位
#define UIFIND_ALL           0x00000000
#define UIFIND_VISIBLE       0x00000001
#define UIFIND_ENABLED       0x00000002
#define UIFIND_HITTEST       0x00000004
#define UIFIND_TOP_FIRST     0x00000008
#define UIFIND_DRAG_DROP     0x00000010
#define UIFIND_TOOLTIP       0x00000020
#define UIFIND_ME_FIRST      0x80000000

class Control;
class Box;

/** TAB 键切换焦点时使用的查找信息
*/
typedef struct tagFINDTABINFO
{
    //当前拥有焦点的控件
    Control* pFocus;
    //遍历过程中上一个可接受 TAB 焦点的控件
    Control* pLast;
    //是否向前(向后)查找
    bool bForward;
    //是否已经找到下一个控件
    bool bNextIsIt;
} FINDTABINFO;

/** Wrapper of the Window helper functionality for finding Controls
*/
class DUI_API ControlFinder
{
public:
    ControlFinder();
    ~ControlFinder();
    
public:
    /** Set the Box root node
    */
    void SetRoot(Box* pRoot);

    /** Get the associated Box root node
    */
    Box* GetRoot() const;

    /** Find the specified control by coordinates
     * @param[in] pt The specified coordinates
     * @return Returns the control pointer
     */
    Control* FindControl(const UiPoint& pt) const;

    /** Find the control that supports ToolTip by coordinates (a separate function is needed because when the control's mouse_enabled="false" or the container's mouse_child="false", the FindControl function cannot find this control)
     * @param[in] pt The specified coordinates
     * @return Returns the control pointer
     */
    Control* FindToolTipControl(const UiPoint& pt) const;

    /** Find the control that can respond to WM_CONTEXTMENU by coordinates
     * @param[in] pt The specified coordinates
     * @return Returns the control pointer
     */
    Control* FindContextMenuControl(const UiPoint* pt) const;

    /** Find the Box container that supports drag and drop
    * @param [in] pt The specified coordinates
    * @param [in] nDropInId The drag and drop ID value (each control can set an ID to receive drag and drop; 0 means cannot drop in, non-zero means can drop in)
    */
    Box* FindDroppableBox(const UiPoint& pt, uint8_t nDropInId) const;

    /** Find a control by the control name
     * @param [in] pAncestor A control at the ancestor level
     * @param [in] strName The control name
     * @return Returns the control pointer
     */
    Control* FindControlInCache(Control* pAncestor, const std::string& strName) const;

    /** Find a child control by coordinates
     * @param [in] pParent The control to search
     * @param [in] pt The coordinates to search for
     * @return Returns the control pointer
     */
    Control* FindSubControlByPoint(Control* pParent, const UiPoint& pt) const;

    /** Find a child control by name
     * @param [in] pParent The control to search
     * @param [in] strName The name to search for
     * @return Returns the control pointer
     */
    Control* FindSubControlByName(Control* pParent, const std::string& strName) const;

    /** Add a control and index it by the control name
    */
    void AddControl(Control* pControl);

    /**@brief Recycle the control (a control added through the AddControl function)
     * @param[in] pControl The control pointer
     */
    void RemoveControl(Control* pControl);

    /** Clear the state
    */
    void Clear();

public:
    /** 查找控件的匹配函数：判断坐标点是否落在控件内
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数，类型为 UiPoint*（客户区坐标）
    * @return 返回命中的控件，未命中返回nullptr
    */
    static Control* FindControlFromPoint(Control* pThis, void* pData);

    /** 查找控件的匹配函数：按 TAB 键顺序查找下一个可获得焦点的控件
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数，类型为 FINDTABINFO*
    * @return 返回命中的控件，未命中返回nullptr
    */
    static Control* FindControlFromTab(Control* pThis, void* pData);

    /** 查找控件的匹配函数：查找已完成布局的控件
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数（未使用）
    * @return 如果控件已完成布局则返回该控件，否则返回nullptr
    */
    static Control* FindControlFromUpdate(Control* pThis, void* pData);

    /** 查找控件的匹配函数：按名称查找控件（区分大小写）
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数，类型为 const std::string::value_type*（控件名称）
    * @return 返回名称匹配的控件，未命中返回nullptr
    */
    static Control* FindControlFromName(Control* pThis, void* pData);

    /** 查找控件的匹配函数：查找响应上下文菜单的控件
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数（未使用）
    * @return 如果控件响应上下文菜单则返回该控件，否则返回nullptr
    */
    static Control* FindContextMenuControl(Control* pThis, void* pData);

    /** 查找控件的匹配函数：查找可接收指定拖放 ID 的控件
    * @param [in] pThis 当前遍历到的控件
    * @param [in] pData 查找参数，值为拖放的 ID（按 uint8_t 解释）
    * @return 返回拖放 ID 匹配的控件，未命中返回nullptr
    */
    static Control* FindControlFromDroppableBox(Control* pThis, void* pData);

private:
    /** The root node
    */
    Box* m_pRoot;

    /** The mapping between the control name and the control, used for fast control lookup
    */
    std::unordered_map<std::string, std::vector<ControlPtr>> m_controlNameMap;
};

} // namespace ui

#endif // UI_CORE_CONTROL_FINDER_H_
