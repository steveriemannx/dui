#ifndef UI_CORE_DRAG_WINDOW_H_
#define UI_CORE_DRAG_WINDOW_H_

#include "dui/Core/Control.h"
#include "dui/Core/Box.h"
#include "dui/Utils/WinImplBase.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** The window displayed during dragging
*/
class DUI_API DragWindow : public WindowImplBase
{
public:
    DragWindow();

protected:
    //The destructor must not be called externally, because there is a delete this operation in the OnFinalMessage function
    virtual ~DragWindow() override;

public:
    /**   Called when the window is created, implemented by the subclass to obtain the window skin folder
    * @return The subclass needs to implement and return the window skin folder
    */
    virtual std::string GetSkinFolder() override;

    /**   Called when the window is created, implemented by the subclass to obtain the window skin XML description file
    * @return The subclass needs to implement and return the window skin XML description file
    *         The returned content can be the XML file content (a string starting with the character '<'),
    *         or a file path (a string not starting with the character '<'); the file must be findable under the GetSkinFolder() path
    */
    virtual std::string GetSkinFile() override;

    /** Called when the window receives the WM_NCDESTROY message
    * @param [in] hWnd The handle of the window to be destroyed
    */
    virtual void OnFinalMessage() override;

public:
    /** Set the image to be displayed
    * @param [in] pBitmap The interface of the image resource
    */
    virtual void SetDragImage(const std::shared_ptr<IBitmap>& pBitmap);

    /** Adjust the window position to follow the mouse
    */
    virtual void AdjustPos();

    /** 计算拖拽窗口的位置和大小（屏幕坐标，包含阴影区域）
    *   用于创建窗口时直接指定位置和大小，避免窗口显示瞬间先出现在创建位置再跳转
    * @param [in] pBitmap 拖拽时显示的位图（可以为空，为空时使用XML中配置的初始大小）
    * @param [in] ptCursor 鼠标位置（屏幕坐标）
    * @param [in] dpi 窗口使用的DPI管理器（用于像素密度换算）
    * @return 窗口的位置和大小（屏幕坐标）
    */
    UiRect CalcWindowRect(const IBitmap* pBitmap, const UiPoint& ptCursor, const DpiManager& dpi);

public:
    /** Increase the reference count
    */
    void AddRef();

    /** Decrease the reference count
    */
    void Release();

private:
    /** The reference count
    */
    int32_t m_nRefCount;
};
}

#endif // UI_CORE_DRAG_WINDOW_H_
