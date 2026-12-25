#ifndef UI_CORE_CONTROL_H_
#define UI_CORE_CONTROL_H_

#include "dui/Core/PlaceHolder.h"
#include "dui/Core/BoxShadow.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/EventArgs.h"
#include "dui/Animation/EasingFunctions.h"

namespace ui 
{
    class Control;
    class ControlLoading;
    class Image;
    class ImageInfo;
    class IMatrix;
    class StateColorMap;
    class StateColorMap2;
    class StateImageMap;
    class AnimationManager;
    class AnimationPlayer;
    class IRender;
    class IBitmap;
    class IPath;
    class IFont;
    class AutoClip;
    class ControlDropTarget_Windows;
    class ControlDropTarget_Wayland;
    class ControlDropTargetImpl_Windows;
    class Menu;

    typedef Control* (* FINDCONTROLPROC)(Control*, void*);

/** The callback prototype for a context menu item being activated (used by the
*  convenience binding interface Control::AttachPopupMenu)
* @param [in] itemName The name of the menu item (the "name" attribute in the menu XML, acting as the command ID)
* @param [in] nItemIndex The index of the menu item (a zero-based index)
*/
typedef std::function<void (const std::string& itemName, size_t nItemIndex)> ContextMenuActionEvent;

/** The callback prototype invoked after the context menu has been created (used by the
*  convenience binding interface Control::AttachPopupMenu)
*  It is called after the menu has been loaded and popped up, and is used to dynamically add or
*  remove menu items, to set the checked/disabled state of menu items, and so on
* @param [in] pMenu The menu interface (valid only during the callback, do not store it)
* @param [in] pSender The control that triggered the menu (the control that called Control::AttachPopupMenu)
*/
typedef std::function<void (Menu* pMenu, Control* pSender)> ContextMenuCreatingEvent;

/** Control base class (equivalent to Widget)
*/
class DUI_API Control: public PlaceHolder
{
    typedef PlaceHolder BaseClass;
public:
    explicit Control(Window* pWindow);
    Control(const Control& r) = delete;
    Control& operator=(const Control& r) = delete;
    virtual ~Control() override;

    /** Get the control type
    */
    virtual std::string GetType() const override;

    /// Graphics related
    /** Get the background color
     * @return Returns the background color string, defined in global.xml
     */
    std::string GetBkColor() const;

    /** Set the background color
     * @param [in] strColor The background color value to set, must exist in global.xml
     */
    void SetBkColor(const std::string& strColor);

    /** Set the background color
     * @param [in] color The background color value to set
     */
    void SetBkColor(const UiColor& color);

    /** Set the second background color (to implement the gradient background color)
     * @param [in] strColor The background color value to set, must exist in global.xml
     */
    void SetBkColor2(const std::string& strColor);

    /** Set the second background color (to implement the gradient background color)
     * @param [in] color The background color value to set
     */
    void SetBkColor2(const UiColor& color);

    /** Get the second background color (to implement the gradient background color)
     */
    std::string GetBkColor2() const;

    /** Set the direction of the second background color
     * @param [in] direction The direction of the second background color: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
     */
    void SetBkColor2Direction(const std::string& direction);

    /** Get the direction of the second background color
    * @return Returns the direction of the second background color: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
     */
    std::string GetBkColor2Direction() const;

    /** 窗口是否处于激活状态（前台活动窗口）
    * @return 返回true表示窗口处于激活状态；未关联窗口时返回true
    */
    bool IsWindowActive() const;

    /** 是否配置了非激活状态的外观数据
    */
    bool HasInactiveState() const;

    /** 获取非激活状态下配置的状态颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    std::string GetInactiveStateColor(ControlStateType stateType) const;

    /** 是否配置了指定状态的非激活状态颜色（性能敏感场景使用，不构造字符串）
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    bool HasInactiveStateColor(ControlStateType stateType) const;

    /** 获取非激活状态下配置的文字颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    std::string GetInactiveTextColor(ControlStateType stateType) const;

    /** 获取非激活状态下配置的边框颜色
    * @return 返回已配置的非激活颜色（该状态未配置时回退到非激活normal颜色）；都未配置时返回空字符串
    * @note 该接口只读取配置值，不判断窗口是否激活；绘制时请先判断 IsWindowActive()
    */
    std::string GetInactiveBorderColor(ControlStateType stateType) const;

    /** 获取前景颜色(前景色一般设置半透明的颜色)
     * @return 返回前景颜色的字符串，该值在 global.xml 中定义
     */
    std::string GetForeColor() const;

    /** Set the foreground color (the foreground color is generally set to a semi-transparent color)
     * @param [in] strColor The foreground color value to set, must exist in global.xml
     */
    void SetForeColor(const std::string& strColor);

    /** Set the foreground color (the foreground color is generally set to a semi-transparent color)
     * @param [in] color The foreground color value to set
     */
    void SetForeColor(const UiColor& color);

    /** Get the control color in a specified state
     * @param [in] stateType The state to get the color for, refer to the ControlStateType enum
     * @return The color string set for the specified state, corresponding to the color value in global.xml
     */
    std::string GetStateColor(ControlStateType stateType) const;

    /** Get the color rectangle outer margin of the control in a specified state
     * @param [in] stateType The state to get the color for, refer to the ControlStateType enum
     * @return The color rectangle outer margin set for the specified state (already DPI scaled)
     */
    UiMargin GetStateColorMargin(ControlStateType stateType) const;

    /** Get the color rectangle corner radius of the control in a specified state
     * @param [in] stateType The state to get the color for, refer to the ControlStateType enum
     * @return The color rectangle corner radius set for the specified state (already DPI scaled)
     */
    UiSize GetStateColorRound(ControlStateType stateType) const;

    /** 设置某个状态下的控件颜色
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] strColor 要设置的颜色值，该值必须在 global.xml 中存在
     */
    void SetStateColor(ControlStateType stateType, const std::string& strColor);

    /** 设置某个状态下的颜色矩形外边距
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] colorMargin 要设置的颜色矩形外边距，如果不设置，则颜色矩形与控件矩形重合
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetStateColorMargin(ControlStateType stateType, UiMargin colorMargin, bool bNeedDpiScale);

    /** 设置某个状态下的颜色矩形圆角大小
     * @param [in] stateType 要设置何种状态下的颜色值，参考 ControlStateType 枚举
     * @param [in] colorRound 要设置的颜色矩形圆角大小，如果不设置，则颜色矩形跟随控件矩形的形状
     * @param [in] bNeedDpiScale 是否需要做DPI自适应
     */
    void SetStateColorRound(ControlStateType stateType, UiSize colorRound, bool bNeedDpiScale);

    /** 设置状态颜色区域的最小宽度（解决DPI缩放后的运算精度损失导致线条宽度失真问题）
    * @param [in] fMinWidth 设置状态颜色区域的最小宽度，未经DPI缩放
    */
    void SetStateColorMinWidth(float fMinWidth);

    /** 设置状态颜色区域的最小高度（解决DPI缩放后的运算精度损失导致线条宽度失真问题）
    * @param [in] fMinHeight 设置状态颜色区域的最小高度，未经DPI缩放
    */
    void SetStateColorMinHeight(float fMinHeight);

    /** 获取状态颜色区域的最小宽度或者最小高度（未经DPI缩放）
    */
    float GetStateColorMinWidth() const;
    float GetStateColorMinHeight() const;

    /**
     * @brief Get the background image path
     * @return The background image path
     */
    std::string GetBkImage() const;

    /**
     * @brief Get the background image path in UTF8 format
     * @return The background image path
     */
    std::string GetUTF8BkImage() const;

    /**
     * @brief 设置背景图片
     * @param[in] strImage 要设置的图片路径
     */
    void SetBkImage(const std::string& strImage);

    /**
     * @brief 设置背景图片（UTF8 格式字符串）
     * @param[in] strImage 要设置的图片路径
     */
    void SetUTF8BkImage(const std::string& strImage);

public:
    /**
     * @brief 获取指定状态下的图片位置
     * @param[in] stateType 要获取何种状态下的图片，参考 ControlStateType 枚举
     * @return 指定状态下的图片位置
     */
    std::string GetStateImage(ControlStateType stateType) const;

    /**
     * @brief 设置某个状态下的图片
     * @param[in] stateType 要设置何种状态下的图片，参考 ControlStateType 枚举
     * @param[in] strImage 要设置的图片路径
     */
    void SetStateImage(ControlStateType stateType, const std::string& strImage);

    /**
     * @brief 获取指定状态下的前景图片
     * @param[in] stateType 要获取何种状态下的图片，参考 `ControlStateType` 枚举
     * @return 指定状态下前景图片位置
     */
    std::string GetForeStateImage(ControlStateType stateType) const;

    /**
     * @brief 设置某个状态下前景图片
     * @param[in] stateType 要设置何种状态下的图片，参考 `ControlStateType` 枚举
     * @param[in] strImage 要设置的前景图片路径
     */
    void SetForeStateImage(ControlStateType stateType, const std::string& strImage);

    /**@brief Get the control state
     * @return The state of the control, please refer to the `ControlStateType` enum
     */
    ControlStateType GetState() const;

    /**@brief Set the control state
     * @param[in] controlState The control state to set, please refer to the `ControlStateType` enum
     */
    void SetState(ControlStateType controlState);

    /** Whether currently in the Hot state (this state has more business logic)
    */
    bool IsHotState() const;

    /** Whether the control has hover-state color/image resources (compatibility helper). */
    virtual bool HasHoveredState();

    /** Compatibility alias for IsHotState(). */
    bool IsHoveredState() const { return IsHotState(); }
    void SetAnimationMode(bool bAnimationMode) { m_bAnimationMode = bAnimationMode; }
    bool IsAnimationMode() const { return m_bAnimationMode; }
    bool IsShowFocusedRect() const { return IsShowFocusRect(); }

    /** Get the image interface used to estimate the control size (width and height)
     */
    virtual Image* GetEstimateImage();

    /// Border related
    /** Get the border color in a specified state
     * @param [in] stateType The control state
     * @return The border color string, corresponding to the concrete color value in global.xml
     */
    virtual std::string GetBorderColor(ControlStateType stateType) const;

    /** Set the border color, applied to all states
     * @param [in] strBorderColor The border color string value to set, must exist in global.xml
     */
    void SetBorderColor(const std::string& strBorderColor);

    /** Set the border color in a specified state
     * @param [in] stateType The control state
     * @param [in] strBorderColor The border color string value to set, must exist in global.xml
     */
    void SetBorderColor(ControlStateType stateType, const std::string& strBorderColor);

    /** Set the border color in the focus state
    */
    void SetFocusBorderColor(const std::string& strBorderColor);

    /** Get the border color in the focus state
    */
    std::string GetFocusBorderColor() const;
    /** Compatibility alias for GetFocusBorderColor(). */
    std::string GetFocusedBorderColor() const { return GetFocusBorderColor(); }

    /** Set the border size (left, top, right, bottom correspond to the left, top, right, and bottom border sizes respectively)
     * @param [in] rc A set of border sizes in a `UiRectF` structure
     * @param [in] bNeedDpiScale Whether DPI adaptation is needed
     */
    void SetBorderSize(UiRectF rc, bool bNeedDpiScale);

    /** Get the border size
    */
    UiRectF GetBorderSize() const;

    /** Get the left border size
     * @return The size of the left border
     */
    float GetLeftBorderSize() const;

    /** Set the left border size
     * @param [in] fSize The left border size to set
     * @param [in] bNeedDpiScale Whether DPI adaptation is needed
     */
    void SetLeftBorderSize(float fSize, bool bNeedDpiScale);

    /** Get the top border size
     */
    float GetTopBorderSize() const;

    /** Set the top border size
     * @param [in] fSize The top border size to set
     * @param [in] bNeedDpiScale Whether DPI adaptation is needed
     */
    void SetTopBorderSize(float fSize, bool bNeedDpiScale);

    /** Get the right border size
     * @return The size of the right border
     */
    float GetRightBorderSize() const;

    /** Set the right border size
     * @param [in] fSize The right border size to set
     * @param [in] bNeedDpiScale Whether DPI adaptation is needed
     */
    void SetRightBorderSize(float fSize, bool bNeedDpiScale);

    /** Get the bottom border size
     * @return The size of the bottom border
     */
    float GetBottomBorderSize() const;

    /** Set the bottom border size
     * @param [in] fSize The bottom border size to set
     * @param [in] bNeedDpiScale Whether DPI adaptation is needed
     */
    void SetBottomBorderSize(float fSize, bool bNeedDpiScale);

    /** Set the line style of the four borders of the control (the line styles of the four borders must be the same, setting them separately is not supported)
    * @param [in] borderDashStyle The line style, see the IPen::DashStyle enum definition for the value range
    */
    void SetBorderDashStyle(int8_t borderDashStyle);

    /** The line style of the four borders of the control, see the IPen::DashStyle enum definition for the value range
    */
    int8_t GetBorderDashStyle() const;

    /** Set whether the border is on top
    * @param [in] bBordersOnTop true means the border is on top, i.e. child controls are drawn first and the border afterwards, so the border is not covered by child controls
    */
    void SetBordersOnTop(bool bBordersOnTop);

    /** Get whether the border is on top, the default value is true
    */
    bool IsBordersOnTop() const;

    /** Get the corner radius
     * @param [out] fRoundWidth The corner width, the result after DPI scaling
     * @param [out] fRoundHeight The corner height, the result after DPI scaling
     * @return Returns false if the corner radius is not set, returns true if the corner radius is set
     */
    bool GetBorderRound(float& fRoundWidth, float& fRoundHeight) const;

    /** Whether the corner radius is set
     */
    bool HasBorderRound() const;

    /** Set the border corner radius (the original value, not DPI scaled)
     * @param [in] borderRound A UiSize structure representing the corner radius
     */
    void SetBorderRound(UiSize borderRound);

    /** 设置边框阴影
     * @param[in] strShadow 要设置的阴影属性
     */
    void SetBoxShadow(const std::string& strShadow);

    /// Mouse related
    /**
     * @brief Get the mouse cursor type
     */
    virtual CursorType GetCursorType() const;

    /**@brief 设置当前鼠标指针类型
     * @param[in] cursorType 要设置的鼠标类型，参考 CursorType 枚举
     * @note 只设置控件的光标类型属性，鼠标移动到控件上时由OnSetCursor应用；
     *       如果需要立即修改系统光标，请使用SetCursor()
     */
    void SetCursorType(CursorType cursorType);

    /**
     * @brief Get the tooltip text of the control in the mouse hover state
     * @return Returns the tooltip text in the current mouse hover state
     */
    virtual std::string GetToolTipText() const;

    /**
     * @brief Get the tooltip text of the control in the mouse hover state (UTF8 format)
     * @return Returns the tooltip text in the current mouse hover state
     */
    virtual std::string GetUTF8ToolTipText() const;

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本
     * @param[in] strText 要设置的文本
     */
    virtual void SetToolTipText(const std::string& strText);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本（UTF8 格式）
     * @param[in] strText 要设置的文本
     */
    virtual void SetUTF8ToolTipText(const std::string& strText);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本在语言文件中对应的文字
     * @param[in] strTextId 在语言文件中对应的提示文字 ID
     */
    virtual void SetToolTipTextId(const std::string& strTextId);

    /**
     * @brief 设置鼠标悬浮到控件显示的提示文本在语言文件中对应的文字（UTF8 格式）
     * @param[in] strTextId 在语言文件中对应的提示文字 ID
     */
    virtual void SetUTF8ToolTipTextId(const std::string& strTextId);

    /** 设置鼠标悬浮到控件上提示的文本单行最大宽度
     * @param [in] nWidth 要设置的宽度值（小于0按0处理；0表示不限制宽度）
     * @param [in] bNeedDpiScale 是否支持DPI缩放（XML属性按逻辑像素解析并自动缩放）
     */
    virtual void SetToolTipWidth(int32_t nWidth, bool bNeedDpiScale);

    /**
     * @brief 获取鼠标悬浮到控件上提示的文本单行最大宽度
     * @return 当前提示文本最大宽度（物理像素；0表示不限制宽度）
     */
    virtual int32_t GetToolTipWidth(void) const;

    /// Menu
    /**
     * @brief Whether the control responds to context menu messages
     * @return The result indicates whether the context menu messages are responded to; true responds to context menu messages, false does not
     */
    virtual bool IsContextMenuUsed() const { return m_bContextMenuUsed; };

    /**
     * @brief 设置控件响应上下文菜单消息
     * @param[in] bMenuUsed 是否响应上下文菜单消息，true 为是，false 为否
     */
    virtual void SetContextMenuUsed(bool bMenuUsed);

    /// User data, helper functions, for user use

    /** Get the data string bound to the control by the user
     * @return Returns the concrete data string
     */
    std::string GetDataID() const;

    /** Get the data string bound to the control by the user (UTF8 format)
     * @return Returns the concrete data string
     */
    std::string GetUTF8DataID() const;

    /** Bind a string data to the control
     * @param[in] strText The string data to bind
     */
    void SetDataID(const std::string& strText);

    /** Bind a string data to the control (UTF8 format)
     * @param[in] strText The string data to bind
     */
    void SetUTF8DataID(const std::string& strText);

    /** Bind an integer value data to the control
     * @param[in] dataID The integer data to bind
     */
    void SetUserDataID(size_t dataID);

    /** Get the integer value data bound to the control
    */
    size_t GetUserDataID() const;

    /// Some important attributes
    /** Set whether the control is visible with animations such as fade in/out; the result is the same as SetVisible, except the process includes animation effects.
        After calling SetFadeVisible, there is no need to call SetVisible to modify the visibility.
        This function internally calls SetVisible.
     * @param[in] bVisible When true the control is visible, when false the control is hidden
     */
    virtual void SetFadeVisible(bool bVisible);

    /** Check whether the control has focus
     * @return Returns whether the control has focus; true means it currently has focus, false means the control has no focus
     */
    virtual bool IsFocused() const;

    /** Let the control get focus
     */
    virtual void SetFocus();

    /** Return the flags of the control, used to determine whether it can respond to TAB switching events
     * @return Returns the flag type of the control
     */
    virtual uint32_t GetControlFlags() const;

    /** Make the control never able to get focus
     */
    void SetNoFocus(); // 控件永远不要焦点，与KillFocus不一样（同时禁止该控件参与TAB键切换）

    /** Whether the control does not get focus
    */
    bool IsNoFocus() const { return m_bNoFocus; }

    /** 设置是否显示焦点状态（获得键盘焦点时绘制焦点框，默认由DoPaintFocusRect绘制强调色圆角描边，
     *  与Windows原生的焦点指示器风格一致；派生类可重写DoPaintFocusRect自定义焦点框的绘制样式）
    */
    void SetShowFocusRect(bool bShowFocusRect);

    /** Compatibility alias for SetShowFocusRect(). */
    void SetShowFocusedRect(bool bShowFocusedRect) { SetShowFocusRect(bShowFocusedRect); }

    /** 是否显示焦点状态
    */
    bool IsShowFocusRect() const;

    /** 设置焦点框的颜色（焦点框线条的颜色）
    */
    void SetFocusRectColor(const std::string& focusRectColor);

    /** 获取焦点框的颜色（焦点框线条的颜色）
    */
    std::string GetFocusRectColor() const;
    /** Compatibility alias for GetFocusRectColor(). */
    std::string GetFocusedRectColor() const { return GetFocusRectColor(); }

    /** 判断鼠标是否位于控件上（与键盘焦点无关，键盘焦点请使用IsFocused()）
     * @return 返回鼠标是否位于控件上，true 鼠标位于控件上，false 鼠标不在控件上
     */
    virtual bool IsMouseFocused() const { return m_bMouseFocused;}

    /**
     * @brief 设置是否将鼠标焦点到控件上
     * @param[in] bMouseFocused 为 true 时设置鼠标焦点到控件上，为 false 时让控件失去鼠标焦点
     */
    virtual void SetMouseFocused(bool bMouseFocused) { m_bMouseFocused = bMouseFocused; }

    /**
     * @brief Determine whether the control is currently activatable
     * @return Returns the control state; true means the control is currently activatable, visible and usable; false means it is not activatable, possibly invisible or disabled
     */
    virtual bool IsActivatable() const;

    /** Activate the control, such as clicking, selecting, expanding, etc.
     * @param [in] pMsg The message corresponding to the activation, may be nullptr
     */
    virtual void Activate(const EventArgs* pMsg);

    /** Find the specified control by coordinates
     * @param [in] Proc The matching function for the search
     * @param [in] pProcData The custom data of the search function
     * @param [in] ptMouse The mouse coordinates, valid only when UIFIND_HITTEST is included
     * @param [in] uFlags The search flags, e.g. UIFIND_ENABLED, etc.
     * @param [in] scrollPos The scroll position of the scroll bar
     * @return Returns the pointer of the control
     */
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                 const UiPoint& ptMouse = UiPoint(),
                                 const UiPoint& scrollPos = UiPoint());

    /** Find the control by name; search scope: the current control/container; if it is itself a container, search within the container and its child controls
    * @param [in] name The name of the control (case-sensitive)
    */
    Control* FindControl(const std::string& name);

    /// Position related
    /** Get the control position (subclasses can change the behavior)
    * @return Returns the rectangle area of the control, including the padding but not the margin
     */
    virtual UiRect GetPos() const override;

    /** Set the control position (subclasses can change the behavior)
     * @param [in] rc The rectangle area info to set, including the padding but not the margin
     */
    virtual void SetPos(UiRect rc) override;

    /** Get the drawing expanded area of this control including box-shadow
    * @return Returns the total area of rc + the box-shadow expansion; if there is no box-shadow, returns rc
    */
    virtual UiRect GetBoxShadowExpandedRect(const UiRect& rc) const override;

    /** Calculate the control size (width and height)
        If an image is set and either width or height is set to auto, the final size is calculated based on the image size and text size
     *  @param [in] szAvailable The available size, not including the padding or the margin
     *  @return The estimated size of the control, including the padding (Box), not including the margin
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable);

    /** Calculate the text area size (width and height)
     *  @param [in] szAvailable The available size, not including the padding or the margin
     *  @return The estimated text size of the control, including the padding (Box), not including the margin
     */
    virtual UiSize EstimateText(UiSize szAvailable);

    /** Calculate the image area size (width and height)
     *  @param [in] szAvailable The available size, not including the padding or the margin
     *  @param [in] estImageType The type of image estimation
     *  @return The estimated image size of the control, including the padding (Box), not including the margin
     */
    virtual UiSize EstimateImage(UiSize szAvailable, EstimateImageType estImageType);

    /**
     * @brief Check whether the specified coordinate is within the range of the current scroll position of the scroll bar
     * @param[in] point The concrete coordinate
     * @return Returns whether it is in the range; true means it is within the current scroll position range of the scroll bar, false means it is not
     */
    virtual bool IsPointInWithScrollOffset(const UiPoint& point) const;

    /** The message processing entry of the control, converting messages into custom format messages
     * @param [in] eventType The message type
     * @param [in] wParam Parameter 1 when the event is generated
     * @param [in] lParam Parameter 2 when the event is generated
     */
    void SendEvent(EventType eventType, WPARAM wParam = 0, LPARAM lParam = 0);

    /** The message processing entry of the control, converting messages into custom format messages
     * @param [in] eventType The message type
     * @param [in] wParam Parameter 1 when the event is generated
     * @param [in] lParam Parameter 2 when the event is generated
     * @param [in] pEventData The pointer parameter when the event is generated
     */
    void SendEvent(EventType eventType, WPARAM wParam, LPARAM lParam, void* pEventData);

    /** The message processing entry of the control, converting messages into custom format messages
     * @param [in] eventType The message type
     * @param [in] msg The message content, eventType does not need to be set
     */
    void SendEvent(EventType eventType, EventArgs msg);

    /** Dispatch the message to the message processing function
     * @param [in] msg The message content
     */
    virtual void SendEventMsg(const EventArgs& msg);

    /**
     * @brief Determine whether the control has a HOT state
     * @return Returns true if there is a HOT state, otherwise false
     */
    virtual bool HasHotState();

    // Attribute setting
    /**
     * @brief 设置控件指定属性
     * @param[in] strName 要设置的属性名称（如 width）
     * @param[in] strValue 要设置的属性值（如 100）
     */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue);

    /**
     * @brief 设置控件的 class 全局属性
     * @param[in] strClass 要设置的 class 名称，该名称必须在 global.xml 中存在
     */
    void SetClass(const std::string& strClass);

    /**
     * @brief 应用一套属性列表
     * @param[in] strList 属性列表的字符串表示，如 `width="100" height="30"`
     */
    void ApplyAttributeList(const std::string& strList);

    /**
     * @brief 处理XML中<Event或<BubbledEvent标签的响应事件：解析接收者并应用属性列表
     * @param[in] strReceiver 接收属性的控件名称（空字符串表示当前控件；"#window#"表示关联窗口；
     *                        "./name"或".\\name"表示在当前控件的子控件中查找；其他值表示在窗口内按名称查找）
     * @param[in] strList 要应用的属性列表，编写时使用花括号{}替代双引号（如 {width="100"}）
     * @param[in] eventArgs 触发事件时的参数（当前实现未使用）
     * @return 成功应用属性返回true；找不到接收者时返回false（Debug下断言）
     * @note 该函数由WindowBuilder解析XML事件时绑定为回调，业务代码一般不需要直接调用
     */
    bool OnApplyAttributeList(const std::string& strReceiver, const std::string& strList, const EventArgs& eventArgs);

    /// Draw operations
    /** Draw an image
     * @param [in] pRender The draw context
     * @param [in] pImage The interface of the image object
     * @param [in] strModify The additional attributes of the image
     * @param [in] nFade The transparency of the control; if the animation effect is enabled, this value changes continuously during drawing
     * @param [in] pMatrix The transformation matrix used when drawing the image
     * @param [in] pDestRect The target area for drawing the image passed in externally; if nullptr, the area returned by GetRect() is used internally
     * @param [out] pPaintedRect Returns the final target rectangle area of the image drawing
     * @return Returns true on success, false on failure
     */
    bool PaintImage(IRender* pRender,
                    Image* pImage,
                    const std::string& strModify = "",
                    int32_t nFade = DUI_NOSET_VALUE,
                    IMatrix* pMatrix = nullptr,
                    const UiRect* pDestRect = nullptr,
                    UiRect* pPaintedRect = nullptr) const;

    /** Draw the control itself and its child controls
     * @param[in] pRender The render interface
     * @param[in] rcPaint The specified draw area
     */
    virtual void AlphaPaint(IRender* pRender, const UiRect& rcPaint);

    /** Draw the control itself
    * @param[in] pRender The render interface
    * @param[in] rcPaint The specified draw area
    */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint);

    /** Draw the child controls of the control
    * @param[in] pRender The render interface
    * @param[in] rcPaint The specified draw area
    */
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) { (void)pRender; (void)rcPaint; };

    /** 创建控件的快照图片（将控件绘制到离屏画布，不依赖窗口刷新）
    * @param [in] bIncludeChild 是否包含子控件（容器类控件有效）
    * @return 返回快照位图，由调用方管理；控件为空或创建失败时返回nullptr
    */
    std::shared_ptr<IBitmap> CreateSnapshot(bool bIncludeChild = true);

    /** 设置控件透明度
     * @param [in] nAlpha 0 ~ 255 的透明度值，255 为不透明
     */
    void SetAlpha(uint8_t nAlpha);

    /** Get the transparency of the control
     * @return Returns the transparency of the control
     */
    uint8_t GetAlpha() const { return m_nAlpha; }

    /** Check whether the control has a transparency attribute
     * @return Returns whether the control is transparent; true means the control currently has a transparency attribute, false means it does not
     */
    bool IsAlpha() const { return m_nAlpha != 255; }

    /** 设置鼠标悬浮状态下的淡入淡出进度
     * @param [in] nHoveredAlpha 0 ~ 255，0 表示完全处于正常状态，255 表示完全处于悬浮状态；
     *                           该值由悬浮动画在状态切换时自动设置，业务代码一般不需要调用
     */
    void SetHotAlpha(uint8_t nHotAlpha);

    /** 获取鼠标悬浮状态下的淡入淡出进度
     * @return 返回 0 ~ 255 的悬浮进度值，0 表示完全正常状态，255 表示完全悬浮状态
     */
    uint8_t GetHotAlpha() const { return m_nHoveredAlpha; }
    uint8_t GetHoveredAlpha() const { return GetHotAlpha(); }

    /**
     * @brief 设置是否接受TAB键切换焦点
     * @param[in] enable true 表示允许通过TAB键切换到此控件
     * @note 默认值为false（避免Label等非交互控件成为不可见的焦点停靠点）；
     *       Button/Slider/RichEdit等交互控件已在构造函数中默认开启，
     *       自定义的可聚焦控件需要自行调用本接口开启。
     */
    void SetTabStop(bool enable);

    /**
     * @brief Check whether TAB key focus switching is accepted
     * @return Returns whether the control accepts TAB key focus switching
     */
    bool IsAllowTabStop() const { return m_bAllowTabstop; }

    /** Get the draw offset of the control (the value has been DPI scaled)
     * @return Returns the current draw offset of the control
     */
    UiPoint GetRenderOffset() const;

    /** Set the draw offset of the control
     * @param [in] renderOffset The control offset data
     * @param [in] bNeedDpiScale Whether DPI scaling is supported
     */
    void SetRenderOffset(UiPoint renderOffset, bool bNeedDpiScale);

    /** Set the X coordinate of the control offset
     * @param [in] renderOffsetX The X coordinate value (the value has been DPI scaled)
     */
    void SetRenderOffsetX(int32_t renderOffsetX);

    /** Set the Y coordinate of the control offset
     * @param [in] renderOffsetY The Y coordinate value (the value has been DPI scaled)
     */
    void SetRenderOffsetY(int32_t renderOffsetY);

public:
    /// Loading status management
    /** Set the loading attributes, create the display UI according to the XML file specified in the attributes, and set the UI attributes
    * @param [in] loadingAttribute The attribute string of loading
    */
    bool SetLoadingAttribute(const std::string& loadingAttribute);

    /** Start the loading status
    * @param [in] nIntervalMs The callback interval (milliseconds), minimum 10 milliseconds
    * @param [in] nMaxCount Set the maximum number of callbacks, loading stops automatically when exceeded, the total loading time is nMaxCount * nIntervalMs milliseconds; -1 means loading continuously until manually stopped
    */
    bool StartLoading(int32_t nIntervalMs, int32_t nMaxCount);

    /** Close the loading status
    */
    void StopLoading();

    /** Whether it is currently loading
    */
    bool IsLoading() const;

    /** Get the root container interface of the loading UI (available only after StartLoading succeeds, and unavailable after StopLoading ends)
    */
    Box* GetLoadingUiRootBox() const;

    /** Listen for the notification of loading start
     * @param [in] callback The callback function listening to the event
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachLoadingStart(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoadingStart, callback, callbackID); }

    /** Listen for the notification of loading callbacks
     * @param[in] callback The callback function listening to the event
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachLoading(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoading, callback, callbackID); }

    /** Listen for the notification of loading end
     * @param [in] callback The callback function listening to the event
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachLoadingStop(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventLoadingStop, callback, callbackID); }

public:
    /// Animated images
    /** Play the animation
     * @param [in] imageName The image resource name, i.e. the name field configured for the image resource in XML; an empty string means the background image
     * @param [in] nStartFrame Which frame to start playing from; the first frame, current frame, and last frame can be set. Refer to the AnimationImagePos enum
     * @param [in] nPlayCount The number of times to play
                   -1: play indefinitely
                    0: no valid play count, use the default value of the image (or a preset value)
                   >0: a concrete play count, stop playing after reaching the count
     */
    bool StartImageAnimation(const std::string& imageName = "",
                             AnimationImagePos nStartFrame = AnimationImagePos::kFrameCurrent,
                             int32_t nPlayCount = 0);

    /** Stop playing the animation
     * @param [in] imageName The image resource name, i.e. the name field configured for the image resource in XML; an empty string means the background image
     * @param [in] nStopFrame Which frame to stop at when the playback ends; the first frame, current frame, and last frame can be set. Refer to the AnimationImagePos enum
     * @param [in] bTriggerEvent Whether to notify subscribers of the stop event, refer to the AttachImageAnimationStop method
     */
    bool StopImageAnimation(const std::string& imageName = "",
                            AnimationImagePos nStopFrame = AnimationImagePos::kFrameCurrent,
                            bool bTriggerEvent = true);

    /** 设置背景图片动画的当前帧
     * @param [in] nFrameIndex 从0开始的图片帧索引号
     */
    bool SetImageAnimationFrame(int32_t nFrameIndex);//背景图片

    /** 设置指定图片动画的当前帧
     * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
     * @param [in] nFrameIndex 从0开始的图片帧索引号
     */
    bool SetImageAnimationFrame(const std::string& imageName, int32_t nFrameIndex);

    /** 获取背景图片动画的当前帧的索引号
    */
    uint32_t GetImageAnimationFrameIndex() const;//背景图片

    /** 获取指定图片动画的当前帧的索引号
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    uint32_t GetImageAnimationFrameIndex(const std::string& imageName) const;

    /** 获取背景图片动画的总帧数
    */
    uint32_t GetImageAnimationFrameCount();//背景图片

    /** 获取指定图片动画的总帧数
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    uint32_t GetImageAnimationFrameCount(const std::string& imageName);

    /** 背景图片动画是否已经完成加载
    */
    bool IsImageAnimationLoaded() const;//背景图片

    /** 指定图片动画是否已经完成加载
    * @param [in] imageName 图片资源名称，即XML中配置图片资源中的name字段名称
    */
    bool IsImageAnimationLoaded(const std::string& imageName) const;

    /** 请求继续异步解码指定的图片数据
    *   说明：多帧图片采用预解码窗口机制，只保持播放位置前方若干帧的预解码数据；
    *         当播放推进到窗口边缘、需要新的帧数据时，由图片播放模块调用本函数请求继续解码
    * @param [in] pImage 需要继续解码的图片接口
    */

    /** 监听动画播放开始通知(所有图片动画)
     * @param [in] callback 要监听动画停止播放的回调函数
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     */
    void AttachImageAnimationStart(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationStart, callback, callbackID); }

    /** Listen for the notification of animation image frame playback (all image animations)
     * @param [in] callback The callback function listening to the animation stop playback
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachImageAnimationPlayFrame(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationPlayFrame, callback, callbackID); }

    /** Listen for the notification of animation playback stop (all image animations)
     * @param [in] callback The callback function listening to the animation stop playback
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachImageAnimationStop(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageAnimationStop, callback, callbackID); }

public:
    /// Control animation related interfaces

    /** Set or clear the Hot state playback animation (corresponding animation type: kAnimationHot)
    * @param [in] bFadeHot true means set the animation, false means clear the animation
    */
    void SetFadeHot(bool bFadeHot);

    void SetFadeHovered(bool bFadeHovered) { SetFadeHot(bFadeHovered); }
    void SetFadeHoveredFrameIntervalMillSeconds(int32_t v) { SetFadeHotFrameIntervalMillSeconds(v); }
    void SetFadeHoveredTotalMillSeconds(int32_t v) { SetFadeHotTotalMillSeconds(v); }
    void SetFadeHoveredEasingFunctionType(EasingFunctionType v) { SetFadeHotEasingFunctionType(v); }

    /** Set the timer interval of the Hot state animation playback (milliseconds) (corresponding animation type: kAnimationHot)
    * @param [in] frameIntervalMillSeconds The timer interval of the animation playback (milliseconds)
    */
    void SetFadeHotFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds);

    /** Get the timer interval of the Hot state animation playback (milliseconds) (corresponding animation type: kAnimationHot)
    */
    int32_t GetFadeHotFrameIntervalMillSeconds() const;

    /** Set the total playback time of the Hot state animation (milliseconds) (corresponding animation type: kAnimationHot)
    * @param [in] totalMillSeconds The total playback time of the animation (milliseconds)
    */
    void SetFadeHotTotalMillSeconds(int32_t totalMillSeconds);

    /** Get the total playback time of the Hot state animation (milliseconds) (corresponding animation type: kAnimationHot)
    */
    int32_t GetFadeHotTotalMillSeconds() const;

    /** Set the easing function type of the Hot state animation (corresponding animation type: kAnimationHot)
    */
    void SetFadeHotEasingFunctionType(EasingFunctionType easingFunctionType);

    /** Get the easing function type of the Hot state animation (corresponding animation type: kAnimationHot)
    */
    EasingFunctionType GetFadeHotEasingFunctionType() const;

    /** Determine whether the animation player of the specified type is present
    */
    bool HasAnimationPlayer(AnimationType animationType) const;

    /** Determine whether the control animation of the specified type is playing
    */
    bool IsAnimationPlayerPlaying(AnimationType animationType) const;

    /** Get the control animation manager interface (control animations)
     */
    AnimationManager& GetAnimationManager();

public:
    /// Image resources
    /** Load the image info into the cache according to the image attribute setting
     * @param [in,out] duiImage Marks the path info of the image on input; on success, the image is cached and recorded into the members of this parameter
     * @param [out] bPaintImage true means the image is loaded during drawing, false means the image is loaded in other cases
     */
    bool LoadImageInfo(Image& duiImage, bool bPaintImage = false) const;

    /** Get the image resource interface with the specified name
    */
    Image* FindImageByName(const std::string& imageName) const;

    /** Clear the image cache; after clearing, the images will be reloaded when used
     */
    virtual void ClearImageCache();

public:
    /** Calculate the relative position of the mouse on a control (relative to the top-left corner of the control)
     * @param [in] ptMouse The current mouse position, client area coordinates
     * @param [out] ptLayoutPos Returns the relative coordinates of the mouse in the client area, relative to the top-left corner of the current control
     * @return true means the mouse is within the control range, false means it is not
     */
    bool MousePosToLayoutPos(const UiPoint& ptMouse, UiPoint& ptLayoutPos);

    /** Convert screen coordinates to client area coordinates
    */
    virtual bool ScreenToClient(UiPoint& pt);

    /** Convert client area coordinates to screen coordinates
    */
    virtual bool ClientToScreen(UiPoint& pt);

    /** DPI has changed, update the control size and layout
    * @param [in] nOldDpiScale The old DPI scale percentage
    * @param [in] nNewDpiScale The new DPI scale percentage, consistent with the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale);

    /** The language has changed, refresh the UI text display related content
    */
    virtual void OnLanguageChanged();

    /** Called after a language change; bRedraw requests a repaint. */
    /** Whether this control is a native child window (used by CEF native embedding). */

    virtual void OnLanguageChanged(bool bRedraw);

    /** Called after a theme change; bRedraw requests a repaint. */
    virtual void OnThemeChanged(bool bRedraw);

public:
    /** Listen for all events of the control
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachAllEvents(const EventCallback& callback, EventCallbackID callbackID = 0)    { AttachEvent(kEventAll, callback, callbackID); }

    /** Listen for the mouse enter event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachMouseEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseEnter, callback, callbackID); }

    /** Listen for the mouse leave event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachMouseLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseLeave, callback, callbackID); }

    /** Listen for the mouse hover event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachMouseHover(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseHover, callback, callbackID); }

    /** Listen for the mouse move event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachMouseMove(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseMove, callback, callbackID); }

    /** Listen for the mouse button down event (left button)
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachButtonDown(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseButtonDown, callback, callbackID); }

    /** Listen for the mouse button up event (left button)
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachButtonUp(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseButtonUp, callback, callbackID); }

    /** Listen for the mouse button down event (right button)
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachRButtonDown(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseRButtonDown, callback, callbackID); }

    /** Listen for the mouse button up event (right button)
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachRButtonUp(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseRButtonUp, callback, callbackID); }

    /** Listen for the focus gained event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachSetFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSetFocus, callback, callbackID); }

    /** Listen for the focus lost event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachKillFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventKillFocus, callback, callbackID); }

    /** Listen for the window focus lost event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachWindowKillFocus(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventWindowKillFocus, callback, callbackID); }

    /** 监听右键菜单事件
     * @param [in] callback 事件处理的回调函数，请参考 EventCallback 声明
     * @param [in] callbackID 该回调函数对应的ID（用于删除回调函数）
     * @note 绑定该事件后，控件会自动响应上下文菜单消息(等同于调用 SetContextMenuUsed(true))
     */
    void AttachContextMenu(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventContextMenu, callback, callbackID); }

    /** Convenience binding of the right-click context menu: when this control is right-clicked,
    *   the menu specified by menuXml is popped up automatically;
    *   after a menu item is activated (by mouse click or keyboard Enter), actionCallback is called.
    *   A single line of code performs the binding: no manual Menu object creation and no
    *   coordinate conversion are needed.
    *   Note: the menu XML resource file name is relative to the window's resource path
    *         (Window::GetResourcePath()), for example "menu/settings_menu.xml", which uses the
    *         same lookup rules as the window's own XML resource.
    *         Calling this function again overwrites the previous binding (both the menu and the
    *         callbacks are taken from the last call);
    *         to remove the binding, call DetachPopupMenu().
    * @param [in] menuXml The menu XML resource file name
    * @param [in] actionCallback The callback after a menu item is activated; may be empty (no callback when empty)
    * @param [in] creatingCallback The callback after the menu is popped up, used to adjust the menu content dynamically; may be empty
    * @return Returns true on success, false otherwise (menuXml is empty)
    */
    bool AttachPopupMenu(const std::string& menuXml,
                         const ContextMenuActionEvent& actionCallback = nullptr,
                         const ContextMenuCreatingEvent& creatingCallback = nullptr);

    /** Removes the right-click context menu bound by AttachPopupMenu (used together with AttachPopupMenu)
    *   After the call, this control no longer responds to the right-click context menu; calling it
    *   when nothing is bound has no side effects.
    *   Note: event callbacks for kEventContextMenu registered separately through AttachContextMenu
    *         are not affected by this function.
    */
    void DetachPopupMenu();

    /** Listen for the control position change event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachPosChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventPosChanged, callback, callbackID); }

    /** Listen for the control size change event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachSizeChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSizeChanged, callback, callbackID); }

    /** Listen for the double click event
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachDoubleClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseDoubleClick, callback, callbackID); }

    /** Bind the mouse click handling function
    * @param [in] callback The callback function to bind
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID); }

    /** Bind the mouse right click handling function
    * @param [in] callback The callback function to bind
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachRClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventRClick, callback, callbackID); }

    /** Listen for the control show or hide event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachVisibleChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventVisibleChanged, callback, callbackID); }

    /** Listen for the control state change event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachStateChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventStateChanged, callback, callbackID); }

    /** Listen for the control drag and drop enter event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachDropEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropEnter, callback, callbackID); }

    /** Listen for the control drag and drop move event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachDropOver(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropOver, callback, callbackID); }

    /** Listen for the control drag and drop leave event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachDropLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropLeave, callback, callbackID); }

    /** Listen for the control drag and drop data event
    * @param[in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachDropData(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDropData, callback, callbackID); }

    /** Listen for the control image load complete event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachImageLoad(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageLoad, callback, callbackID); }

    /** Listen for the control image decode complete event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    /** Requests that asynchronous decoding of an image continues (for multi-frame playback). */
    void RequestAsyncDecodeImage(Image* pImage);

    /** Starts or resumes an asynchronous decode task for an image. */
    void StartAsyncDecodeImage(Image& duiImage, const std::shared_ptr<ImageInfo>& imageInfo,
                               const std::string& imagePath) const;

    void AttachImageDecode(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventImageDecode, callback, callbackID); }

    /** Listen for the control destroy event
    * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
    * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
    */
    void AttachDestroy(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventDestroy, callback, callbackID); }
    bool HasDestroyEventCallback() const;

public:
    /** Check whether the color definition is valid
    * @param [in] colorName The name of the color; valid color names can be the following definitions (in order of lookup priority):
    *           (1) Priority 1: starts with the '#' character, directly specifies the color value, e.g. #FFFFFFFF
    *           (2) Priority 2: defined as a child node of the <Window> node in the configuration XML, e.g. <TextColor name="wnd_darkcolor" value="#FF00BB96"/>
    *           (3) Priority 3: defined as a child node of the <Global> node in global.xml, e.g. <TextColor name="white" value="#FFFFFFFF"/>
    *           (4) Priority 4: see the definitions in the ui::UiColors::UiColorConsts function
    */
    bool HasUiColor(const std::string& colorName) const;

    /** Get the value corresponding to a color
    * @param [in] colorName The name of the color; valid color names can be the following definitions (in order of lookup priority):
    *           (1) Priority 1: starts with the '#' character, directly specifies the color value, e.g. #FFFFFFFF
    *           (2) Priority 2: defined as a child node of the <Window> node in the configuration XML, e.g. <TextColor name="wnd_darkcolor" value="#FF00BB96"/>
    *           (3) Priority 3: defined as a child node of the <Global> node in global.xml, e.g. <TextColor name="white" value="#FFFFFFFF"/>
    *           (4) Priority 4: directly specify a predefined color alias, see the definitions in the ui::UiColors::UiColorConsts function
    * @return The ARGB color value
    */
    UiColor GetUiColor(const std::string& colorName) const;

    /** Get the string corresponding to a color value, returning the string for the color
    * @param [in] color The color value
    * @return Returns the string corresponding to the color value, e.g. "#FF123456"
    */
    std::string GetColorString(const UiColor& color) const;

    /** Determine whether the control type is selectable
     * @return Returns false by default
     */
    virtual bool IsSelectableType() const;

    /** Determine whether TAB key messages are accepted
     * @return Returns true for accepted, false for not accepted; the default is false
     */
    virtual bool IsWantTab() const;

    /** Whether the control can be placed on the title bar (to handle NC message responses)
     * @return Returns true for yes, false for no; the default is false
     */
    virtual bool CanPlaceCaptionBar() const;

    /** Whether the current control and its cascading parent containers are visible (from the current control up to the top-level parent control, if any Visible is false, returns false)
    * @return true means the current control and all parent controls are visible
    *         false means there is a non-visible control among the current control or all parent controls
     */
    bool CheckVisibleAncestor(void) const;

    /** Whether the specified key is pressed in this message
    * @param [in] msg The message currently being processed
    * @param [in] modifierKey The keyboard state to check
    */
    bool IsKeyDown(const EventArgs& msg, ModifierKey modifierKey) const;

    /** 是否为使用原生子窗口显示内容的控件（例如CEF的子窗口模式控件、WebView2控件）
    *   这类控件的内容由独立的原生子窗口显示，键盘焦点可能已转移到子窗口，
    *   因此设置这些控件的焦点时，不能强制把窗口设为焦点窗口（会与子窗口争抢输入焦点）
    */
    virtual bool IsNativeChildWindow() const { return false; }

    /** Whether it is a CEF off-screen rendering control
    */
    virtual bool IsCefNative() const { return false; }
    virtual bool IsCefOSR() const { return false; }

    /** Whether it is a CEF off-screen rendering control that handles input method messages itself
    */
    virtual bool IsCefOsrImeMode() const { return false; }

    /** Set whether the drag and drop feature is allowed
    */
    virtual void SetEnableDragDrop(bool bEnable);

    /** Determine whether the drag and drop feature is already allowed (drag in text and drag in files)
    */
    virtual bool IsEnableDragDrop() const;

    /** Get the drag and drop interface (Windows)
    * @return Returns the drag and drop target interface; nullptr means drag and drop is not supported
    */
    virtual ControlDropTarget_Windows* GetControlDropTarget();

    /** Get the drag and drop interface (native backend)
    * @return Returns the drag and drop target interface; nullptr means drag and drop is not supported
    */
    virtual ControlDropTarget_Wayland* GetControlDropTarget_Wayland();

    /** Set whether dragging files is allowed
    */
    void SetEnableDropFile(bool bEnable);

    /** Determine whether dragging files is already allowed
    */
    bool IsEnableDropFile() const;

    /** Set the file extension list for file drag and drop
    * @param [in] fileTypes The file extension list, e.g. ".txt;.csv", meaning only txt and csv files are supported; empty means all files are supported
    */
    void SetDropFileTypes(const std::string& fileTypes);

    /** Get the filter of the file drag and drop
    */
    std::string GetDropFileTypes() const;

public:
    /**@name Event listening related interfaces
    * @{
    */

    /** (m_pOnEvent) Listen to the specified event
     * @param [in] eventType The event type, see the EventType enum
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnEvent)取消监听指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     */
    void DetachEvent(EventType eventType);

    /** (m_pOnEvent)根据回调函数ID取消监听
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachEventByID(EventCallbackID callbackID);

    /** (m_pOnEvent)根据事件类型和回调函数ID取消监听
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnEvent)是否含有指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @return 返回true表示含有该事件
     */
    bool HasEvent(EventType eventType) const;

    /** (m_pOnEvent)是否含有指定回调函数ID的事件
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasEventByID(EventCallbackID callbackID) const;

    /** (m_pOnEvent)是否含有指定事件类型和回调函数ID的事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** (m_pOnXmlEvent) Response events added by configuring the <Event tag in XML, the concrete operations are finally handled by the Control::OnApplyAttributeList function
     * @param [in] eventType The event type, see the EventType enum
     * @param [in] callback The event handling callback function, please refer to the EventCallback declaration
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachXmlEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnXmlEvent)取消监听指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     */
    void DetachXmlEvent(EventType eventType);

    /** (m_pOnXmlEvent)根据回调函数ID取消监听
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlEventByID(EventCallbackID callbackID);

    /** (m_pOnXmlEvent)根据事件类型和回调函数ID取消监听
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnXmlEvent)是否含有指定事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @return 返回true表示含有该事件
     */
    bool HasXmlEvent(EventType eventType) const;

    /** (m_pOnXmlEvent)是否含有指定回调函数ID的事件
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlEventByID(EventCallbackID callbackID) const;

    /** (m_pOnXmlEvent)是否含有指定事件类型和回调函数ID的事件
     * @param [in] eventType 事件类型，见 EventType 枚举
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** (m_pOnBubbledEvent) Bind an event handling function
     * @param [in] eventType The event type
     * @param [in] callback The specified callback function
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)解绑事件处理函数
     * @param [in] eventType 事件类型
     */
    void DetachBubbledEvent(EventType eventType);

    /** (m_pOnBubbledEvent)根据回调函数ID解绑事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachBubbledEventByID(EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)根据事件类型和回调函数ID解绑事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachBubbledEventByID(EventType eventType, EventCallbackID callbackID);

    /** (m_pOnBubbledEvent)是否含有指定类型的事件处理函数
     * @param [in] eventType 事件类型
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEvent(EventType eventType) const;

    /** (m_pOnBubbledEvent)是否含有指定回调函数ID的事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEventByID(EventCallbackID callbackID) const;

    /** (m_pOnBubbledEvent)是否含有指定事件类型和回调函数ID的事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasBubbledEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** Bind the handling functions of the Event and BubbleEvent events written in XML
     * @param [in] eventType The event type
     * @param [in] callback The specified callback function
     * @param [in] callbackID The ID corresponding to the callback function (used to remove the callback function)
     */
    void AttachXmlBubbledEvent(EventType eventType, const EventCallback& callback, EventCallbackID callbackID);

    /** 解绑XML事件处理函数
     * @param [in] eventType 事件类型
     */
    void DetachXmlBubbledEvent(EventType eventType);

    /** 根据回调函数ID解绑XML事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlBubbledEventByID(EventCallbackID callbackID);

    /** 根据事件类型和回调函数ID解绑XML事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     */
    void DetachXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID);

    /** 是否含有指定的事件处理函数
     * @param [in] eventType 事件类型
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEvent(EventType eventType) const;

    /** 是否含有指定回调函数ID的事件处理函数
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEventByID(EventCallbackID callbackID) const;

    /** 是否含有指定事件类型和回调函数ID的事件处理函数
     * @param [in] eventType 事件类型
     * @param [in] callbackID 该回调函数对应的ID
     * @return 返回true表示含有该事件
     */
    bool HasXmlBubbledEventByID(EventType eventType, EventCallbackID callbackID) const;

public:
    /** Fire all events, sending events to the listeners of all containers (m_pOnEvent, m_pOnXmlEvent, m_pOnBubbledEvent, m_pOnXmlBubbledEvent)
     *   For events registered in the m_pOnEvent and m_pOnXmlEvent containers: GetSender() needs to be checked to see if it is this; if it is not this, the event is not fired
     *   For events registered in the m_pOnBubbledEvent and m_pOnXmlBubbledEvent containers: GetSender() is not checked to see if it is this, the event is fired directly
     * @param [in] msg The message content
     * @return If all listener callback functions return true, this function returns true; otherwise returns false
     */
    bool FireAllEvents(const EventArgs& msg);

    /** Fire normal events, sending events to the listeners of the following containers (m_pOnEvent, m_pOnXmlEventt)
     *  For events registered in the m_pOnEvent and m_pOnXmlEvent containers: GetSender() needs to be checked to see if it is this; if it is not this, the event is not fired
     * @param [in] msg The message content
     * @return If all listener callback functions return true, this function returns true; otherwise returns false
     */
    bool FireNormalEvents(const EventArgs& msg);

    /** Fire Bubbled events, sending events to the listeners of the following containers (m_pOnBubbledEvent, m_pOnXmlBubbledEvent)
     *   For events registered in the m_pOnBubbledEvent and m_pOnXmlBubbledEvent containers: GetSender() is not checked to see if it is this, the event is fired directly
     * @param [in] msg The message content
     * @return If all listener callback functions return true, this function returns true; otherwise returns false
     */
    bool FireBubbledEvents(const EventArgs& msg);

    /** Determine whether there is an event callback function of a certain type (including all types of events; as long as eventType has been attached, returns true)
    */
    bool HasEventCallback(EventType eventType) const;

    /** @} */

protected:

    //Logic related to giving up the control focus
    void EnsureNoFocus();

    /** Determine whether the message is one that should be filtered out, a helper function
    *   If the current control is in the !IsEnabled() || !IsMouseEnabled() || !IsKeyboardEnabled() state,
        and the message is a mouse or keyboard message, returns true, otherwise returns false
    */
    bool IsDisabledEvents(const EventArgs& msg) const;

    //Protected member functions for message handling, external direct calls are not allowed

    /** The message handling function
    * @param [in] msg The message content
    */
    virtual void HandleEvent(const EventArgs& msg);

    //Mouse messages (returns true: the message has been handled; returns false: the message is unhandled and needs to be forwarded to the parent control)
    virtual bool MouseEnter(const EventArgs& msg);
    virtual bool MouseLeave(const EventArgs& msg);
    virtual bool ButtonDown(const EventArgs& msg);
    virtual bool ButtonUp(const EventArgs& msg);
    virtual bool ButtonDoubleClick(const EventArgs& msg);
    virtual bool RButtonDown(const EventArgs& msg);
    virtual bool RButtonUp(const EventArgs& msg);
    virtual bool RButtonDoubleClick(const EventArgs& msg);
    virtual bool MButtonDown(const EventArgs& msg);
    virtual bool MButtonUp(const EventArgs& msg);
    virtual bool MButtonDoubleClick(const EventArgs& msg);
    virtual bool MouseMove(const EventArgs& msg);
    virtual bool MouseHover(const EventArgs& msg);
    virtual bool MouseWheel(const EventArgs& msg);
    virtual bool MouseMenu(const EventArgs& msg);

    //Keyboard messages (returns true: the message has been handled; returns false: the message is unhandled and needs to be forwarded to the parent control)
    virtual bool OnChar(const EventArgs& msg);
    virtual bool OnKeyDown(const EventArgs& msg);
    virtual bool OnKeyUp(const EventArgs& msg);

    //Cursor and focus related messages (returns true: the message has been handled; returns false: the message is unhandled and needs to be forwarded to the parent control)
    virtual bool OnSetCursor(const EventArgs& msg);
    virtual bool OnSetFocus(const EventArgs& msg);
    virtual bool OnKillFocus(const EventArgs& msg); //The control loses focus
    virtual bool OnWindowSetFocus(const EventArgs& msg);//The window to which the control belongs gains focus
    virtual bool OnWindowKillFocus(const EventArgs& msg);//The window to which the control belongs loses focus
    virtual bool OnCaptureChanged(const EventArgs& msg);//The mouse capture of the window to which the control belongs is lost
    virtual bool OnImeSetContext(const EventArgs& msg);
    virtual bool OnImeStartComposition(const EventArgs& msg);
    virtual bool OnImeComposition(const EventArgs& msg);
    virtual bool OnImeEndComposition(const EventArgs& msg);

    /// 绘制相关保护成员函数，不允许外部直接调用
    virtual void PaintShadow(IRender* pRender);         //绘制BoxShadow
    virtual void PaintBkColor(IRender* pRender);        //绘制背景色
    virtual void PaintForeColor(IRender* pRender);      //绘制前景色
    virtual void PaintBkImage(IRender* pRender);        //绘制背景图片
    virtual void PaintStateColors(IRender* pRender);    //绘制状态颜色
    virtual void PaintStateImages(IRender* pRender);    //绘制状态图片
    virtual void PaintText(IRender* pRender);           //绘制文本
    virtual void PaintBorder(IRender* pRender);         //绘制边框

    /** 绘制焦点框
     * @note 该函数由 AlphaPaint 在绘制完边框、子控件和前景色之后调用，保证焦点框显示在最上层；
     *       基类默认调用 DoPaintFocusRect()，派生类可重写以实现自定义样式
     */
    virtual void PaintFocusRect(IRender* pRender);

    /** 是否绘制焦点框（默认为：开启焦点框属性、控件有焦点、并且所属窗口处于激活状态）
    * @return true 表示需要绘制焦点框；派生类可以重写，以实现更精细的控制（如只响应键盘操作）
    */
    virtual bool ShouldPaintFocusRect() const;
    virtual void PaintLoading(IRender* pRender, const UiRect& rcPaint);//绘制控件loading状态

protected:
    /** Whether there are state images; returns true as long as any state image is present
    */
    bool HasStateImages(void) const;

    /** Whether the image of the specified type is present
    */
    bool HasStateImage(StateImageType stateImageType) const;

    /** Get the image path in the specified state
     */
    std::string GetStateImage(StateImageType imageType, ControlStateType stateType) const;

    /** Set the image in the specified state
     */
    void SetStateImage(StateImageType imageType, ControlStateType stateType, const std::string& strImage);

    /** Draw the image of the specified type and state
    * @param [in] pRender The draw interface
    * @param [in] stateImageType The image type
    * @param [in] stateType The control state, used to select which image to draw
    * @param [in] sImageModify The additional attributes of the image
    * @param [out] pDestRect Returns the final target rectangle area of the image drawing
    * @return Returns true on successful drawing, otherwise returns false
    */
    bool PaintStateImage(IRender* pRender, 
                         StateImageType stateImageType, 
                         ControlStateType stateType, 
                         const std::string& sImageModify = "",
                         UiRect* pDestRect = nullptr);

    /** Clear all state image attributes
    */
    void ClearStateImages();

    /** Set the left margin value of the state images (the margins of all state images are adjusted together)
    * @param [in] leftOffset The image margin offset to set, positive means increase, negative means decrease
    * @param [in] bNeedDpiScale Compatible with DPI scaling, defaults to true
    * @return Returns true on success, false on failure
    */
    bool AdjustStateImagesMarginLeft(int32_t leftOffset, bool bNeedDpiScale);

    /** Get the outer margin of the background image
     */
    UiMargin GetBkImageMargin() const;

    /** Set the outer margin of the background image
     * @param[in] rcMargin The image margin to set
     * @param[in] bNeedDpiScale Compatible with DPI scaling
     */
    bool SetBkImageMargin(UiMargin rcMargin, bool bNeedDpiScale);

    /** Determine whether the background image drawing is disabled
    */
    bool IsBkImagePaintEnabled() const;

    /** Set whether the background image drawing is disabled
    */
    void SetBkImagePaintEnabled(bool bEnable);

    /** Get the background image path (without attributes)
    */
    std::string GetBkImagePath() const;

    /** Get the background image size (loads the image on demand)
    */
    UiSize GetBkImageSize() const;

    /** The interface of the background image
    */
    Image* GetBkImagePtr() const;

    /** Check the control estimate result (including whether there is a cached result), and pre-process the estimate conditions
    * @param [in,out] szAvailable The available width and height values input for the estimate, constrained and adjusted internally
    * @param [out] fixedSize The preset width and height values of this control
    * @param [out] returnEstSize Returns the estimate result; when this function returns false, it needs to be used as the return value of EstimateSize
    * @return If false is returned, the estimate needs to be terminated; if true is returned, the estimate needs to continue
    */
    bool PreEstimateSize(UiSize& szAvailable, UiFixedSize& fixedSize, UiEstSize& returnEstSize) const;

protected:
    /** Draw the color of the specified state
    */
    void PaintStateColor(IRender* pRender, ControlStateType stateType) const;

    /** @brief Get the draw area of the control
    */
    const UiRect& GetPaintRect() const { return m_rcPaint; }

    /** @brief Set the draw area of the control
    */
    void SetPaintRect(const UiRect& rect);

    /** 绘制焦点状态的矩形（派生类可以重写，绘制不同样式的焦点框）
    */
    virtual void DoPaintFocusRect(IRender* pRender);

    /** Pause all animation playback within the control (background image animations, etc.)
    */
    void PauseImageAnimation();

    /** Calculate the control size (width and height)
        If an image is set and either width or height is set to auto, the final size is calculated based on the image size and text size
     *  @param [in] szAvailable The available size, not including the padding or the margin
     *  @param [in] estImageType The type of image estimation
     *  @return The estimated size of the control, including the padding (Box), not including the margin
     */
    UiSize EstimateControlSize(UiSize szAvailable, EstimateImageType estImageType);

    /** Draw the border line
    */
    void DrawBorderLine(IRender* pRender, const UiPointF& pt1, const UiPointF& pt2,
                        float fBorderSize, UiColor dwBorderColor, int8_t borderDashStyle);

    /** Set a rectangular clip area
    */
    std::unique_ptr<AutoClip> CreateRectClip(IRender* pRender, const UiRect& rc, bool bClip) const;

    /** Set a rounded corner clip area
    */
    std::unique_ptr<AutoClip> CreateRoundClip(IRender* pRender, const UiRect& rc, bool bRoundClip) const;

private:
    /** Draw the border: determine whether to draw a rounded rectangle border or a normal rectangle border according to the conditions
    */
    void PaintBorders(IRender* pRender, UiRect rcDraw, 
                      float fBorderSize, UiColor dwBorderColor,
                      int8_t borderDashStyle) const;

    /** Draw a rounded rectangle
    */
    void DrawRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry,
                       UiColor dwBorderColor, float fBorderSize,
                       int8_t borderDashStyle) const;
    void DrawRoundRect(IRender* pRender, const UiRectF& rc, float rx, float ry,
                       UiColor dwBorderColor, float fBorderSize,
                       int8_t borderDashStyle) const;

    /** Fill a rounded rectangle
    */
    void FillRoundRect(IRender* pRender, const UiRect& rc, float rx, float ry, UiColor dwColor) const;

    /** Whether the current control is the Root node of the window
    */
    bool IsRootBox() const;

    /** Whether the current Window is rounded (used to determine whether to use the same rounded corner drawing method as Windows)
    */
    bool IsWindowRoundRect() const;

    /** Determine whether a rounded rectangle should be used to draw the border
    */
    bool ShouldBeRoundRectBorders() const;

public:
    /** Determine whether a rounded rectangle should be used to fill the background color
    */
    bool ShouldBeRoundRectFill() const;

    /** Get the image size in the specified state (loads the image on demand)
    */
    UiSize GetStateImageSize(StateImageType imageType, ControlStateType stateType);

    /** Get the image object pointer of the specified type and state (the caller does not need to
    *  release it; it may return nullptr)
    *  Used by scenarios that draw a state image into a rectangle of their own choice
    *  (for example the expand/collapse arrow of a Panel)
    */
    Image* GetStateImageData(StateImageType imageType, ControlStateType stateType) const;

    /** 立即设置系统光标（不改变控件的光标类型属性，鼠标移出后仍按控件的光标类型显示）
    * @param [in] cursorType 光标类型
    */
    void SetCursor(CursorType cursorType);

    /** Set the paint order
    * @param [in] nPaintOrder 0 means normal painting, non-zero means a specified paint order, the larger the value the later the painting
    */
    void SetPaintOrder(uint8_t nPaintOrder);

    /** Get the paint order
    */
    uint8_t GetPaintOrder() const;

    /** Get the font data interface corresponding to a font ID
    * @param[in] strFontId The font ID to set, must exist in global.xml
    * @return Returns the font interface on success, external callers do not need to release the resource; returns nullptr on failure
    */
    IFont* GetIFontById(const std::string& strFontId) const;

    /** 设置为动画模式(该模式下，可减少不必要的绘制)
    * @param [in] bAnimationMode true表示设置为动画模式，false表示取消动画模式
    */
    UiColor GetUiColorByName(const std::string& colorName) const;

protected:
    /** The visible state change event
    * @param [in] bChanged true means the state has changed, false means the state has not changed
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** The enabled state change event
    * @param [in] bChanged true means the state has changed, false means the state has not changed
    */
    virtual void OnSetEnabled(bool bChanged) override;

private:
    /** Whether BoxShadow is present
    */
    bool HasBoxShadow() const;

    /** Set the value of the control state and trigger the state change event
     * @param[in] controlState The control state to set, please refer to the `ControlStateType` enum
     */
    void PrivateSetState(ControlStateType controlState);

    /** Get the direction of the gradient color
    */
    int8_t GetColor2Direction(const UiString& bkColor2Direction) const;

    /** Parse and process the animation playback attribute
    */
    void ParseStartImageAnimation(const std::string& value);

    /** Parse and process the animation stop attribute
    */
    void ParseStopImageAnimation(const std::string& value);

    /** Parse and process the animation set current frame attribute
    */
    void ParseSetImageAnimationFrame(const std::string& value);

    /** Fire the image load complete and decode complete events
    */
    void FireImageEvent(Image* pImagePtr, const std::string& imageFilePath, bool bLoadImage, bool bLoadError, bool bDecodeError) const;

    /** Create a temporary Render object
    */
    std::unique_ptr<IRender> CreateTempRender() const;

    /** Check whether the event type is valid and matches
    * @return Returns true if the check passes, returns false if the check fails
    */
    bool CheckEventType(const EventArgs& msg, EventType eventType) const;

private:
    /** Get the listening event manager of the AttachXXX interfaces
    */
    EventMap& GetAttachEventMap();
    bool HasAttachEventMap() const;

    /** Get the response event management interface added by configuring the <Event> tag in XML
    */
    EventMap& GetXmlEventMap();
    bool HasXmlEventMap() const;

    /** Get the event management interface added through the AttachBubbledEvent interface
    */
    EventMap& GetBubbledEventMap();
    bool HasBubbledEventMap() const;

    /** Get the response event management interface added by configuring the <BubbledEvent> tag in XML
    */
    EventMap& GetXmlBubbledEventMap();
    bool HasXmlBubbledEventMap() const;

    /** The handler of the context menu event (kEventContextMenu), used internally by AttachPopupMenu
    */
    bool OnContextMenuEvent(const EventArgs& args);

private:
    /** Get the playback interface of the Hot animation
    */
    AnimationPlayer* GetHotAnimationPlayer() const;

private:
    /** The implementation function of asynchronous image decoding
    */
    struct TAsyncImageDecode;
    static void AsyncDecodeImageData(std::shared_ptr<TAsyncImageDecode> pAsyncDecoder);

    /** 启动图片数据的异步解码（如果满足启动条件）
    * @param [in] duiImage 图片接口
    * @param [in] imageInfo 图片信息
    * @param [in] imagePath 图片文件路径（用于解码完成的事件通知）
    */

    /** 多帧图片的预解码窗口是否已关闭（返回false表示不需要继续解码，等播放推进后再继续）
    */
    static bool IsAsyncDecodeWindowOpen(const std::shared_ptr<TAsyncImageDecode>& pAsyncDecoder);

    /** 颜色转换函数的实现
    */
    static UiColor PrivateGetUiColor(const std::string& colorName, Window* pWindow);

private:
    //Callback event management
    struct TEventMapData
    {
        //Listening events added through the AttachXXX interfaces
        EventMap m_attachEvent;

        //Response events added by configuring the <Event tag in XML, the concrete operations are finally handled by the Control::OnApplyAttributeList function
        EventMap* m_pXmlEvent = nullptr;

        //Events added through the AttachBubbledEvent interface
        EventMap* m_pBubbledEvent = nullptr;

        //Response events added by configuring the <BubbledEvent tag in XML, the concrete operations are finally handled by the Control::OnApplyAttributeList function
        EventMap* m_pXmlBubbledEvent = nullptr;

        //该数据块通过std::unique_ptr独占持有，禁止拷贝，避免裸指针被浅拷贝后重复释放
        TEventMapData() = default;
        TEventMapData(const TEventMapData&) = delete;
        TEventMapData& operator=(const TEventMapData&) = delete;

        //析构函数中释放资源
        ~TEventMapData()
        {
            if (m_pXmlEvent != nullptr) {
                delete m_pXmlEvent;
                m_pXmlEvent = nullptr;
            }
            if (m_pBubbledEvent != nullptr) {
                delete m_pBubbledEvent;
                m_pBubbledEvent = nullptr;
            }
            if (m_pXmlBubbledEvent != nullptr) {
                delete m_pXmlBubbledEvent;
                m_pXmlBubbledEvent = nullptr;
            }
        }
    };

    //Tooltip数据
    struct TTooltipData
    {
        //ToolTip的默认宽度（逻辑像素，创建数据时按当前DPI换算为实际像素）
        static constexpr int32_t kDefaultWidth = 500;

        explicit TTooltipData(int32_t nTooltipWidth) : m_nTooltipWidth(nTooltipWidth) {}

        //ToolTip的文本内容
        UiString m_sToolTipText;

        //The text ID of the ToolTip
        UiString m_sToolTipTextId;

        //ToolTip的宽度
        int32_t m_nTooltipWidth;
    };

    //Border related data
    struct TBorderData
    {
        //The border sizes of the four sides of the control (the top/bottom/left/right values can be set separately)
        UiRectF m_rcBorderSize;

        //The line styles of the four borders of the control
        int8_t m_borderDashStyle = 0;

        //The border color, each state can specify a different border color
        std::unique_ptr<StateColorMap> m_pBorderColorMap;

        //The border color in the focus state
        UiString m_focusBorderColor;

        /** The border corner radius (applied together with m_rcBorderSize) or the shadow corner radius (applied together with m_boxShadow)
            Only when all four m_rcBorderSize border values are valid and identical
            The value is the original value, not DPI scaled
        */
        UiSize16 m_borderRound;
    };

    //Color related data such as the background color/foreground color
    struct TColorData
    {
        //The background color of the control
        UiString m_strBkColor;

        //The second background color of the control (to implement the gradient background color)
        UiString m_strBkColor2;

        //The direction of the second background color: "1": left->right, "2": top->bottom, "3": top-left->bottom-right, "4": top-right->bottom-left
        int8_t m_nBkColor2Direction = 1;

        //The foreground color of the control
        UiString m_strForeColor;

        //The color of the focus state dashed rectangle
        UiString m_focusRectColor;
    };

    //Drag and drop related data
    struct TDragDropData
    {
        //Whether the drag and drop feature is enabled
        bool m_bDragDropEnabled = false;

        //Whether the file drag and drop feature is enabled
        bool m_bDropFileEnabled = false;
        bool m_bDropFileEnabledDefined = false;

        //The filter of the file drag and drop (by file extension, e.g. ".txt;.csv", meaning only txt and csv files are supported)
        UiString m_dropFileTypes;

#ifdef DUI_BUILD_FOR_WIN
        //Drag and drop implementation: Windows
        std::shared_ptr<ControlDropTargetImpl_Windows> m_pDropTargetWindows;
#endif

#ifdef DUI_BUILD_FOR_WAYLAND
        //Drag and drop implementation: native backend
#endif
    };

    /** Animation related data
    */
    struct TAnimationData
    {
        /** The control animation playback manager
        */
        std::unique_ptr<AnimationManager> m_animationManager;

        /** The render offset when the control plays an animation (X coordinate offset and Y coordinate offset)
        */
        UiPoint m_renderOffset;
    };

    //The data of the convenience context menu binding
    struct TContextMenuData
    {
        //The menu XML resource file name (relative to the window's resource path)
        UiString m_menuXml;

        //The callback after a menu item is activated
        ContextMenuActionEvent m_actionCallback;

        //The callback after the menu is popped up (used to adjust the menu content dynamically)
        ContextMenuCreatingEvent m_creatingCallback;
    };

    /** 非激活（窗口失去激活）状态下的外观数据
    * @note 仅在XML中配置了wndinactive_*属性时才创建，未配置的控件不产生内存开销
    */
    struct TInactiveState
    {
        /** 背景色(wndinactive_bkcolor)
        */
        UiString m_bkColor;

        /** 状态颜色(wndinactive_*_color)
        */
        UiString m_stateColors[kControlStateCount];

        /** 文字颜色(wndinactive_*_text_color)
        */
        UiString m_textColors[kControlStateCount];

        /** 边框颜色(wndinactive_*_border_color)
        */
        UiString m_borderColors[kControlStateCount];

        /** 状态图片(wndinactive_*_image)，按需创建
        */
        std::unique_ptr<StateImageMap> m_pStateImages;
    };

    /** 不常用的功能数据
    */
    struct TOtherData
    {
        /** The control shadow, its corner radius is controlled by the m_borderRound variable
        */
        std::unique_ptr<BoxShadow> m_pBoxShadow;

        /** The implementation interface of the control "loading" logic
        */
        std::unique_ptr<ControlLoading> m_pLoading;

        /** Tooltip data
        */
        std::unique_ptr<TTooltipData> m_pTooltip;

        /** The data of the convenience context menu binding (the AttachPopupMenu interface)
        */
        std::unique_ptr<TContextMenuData> m_pContextMenuData;

        /** 绘制渲染引擎接口(控件自身，仅当设置透明度时使用)
        */
        std::unique_ptr<IRender> m_pTempRender;

        /** 控件动画相关数据
        */
        std::unique_ptr<TAnimationData> m_pAnimationData;

        /** 拖放相关数据
        */
        std::unique_ptr<TDragDropData> m_pDragDropData;

        /** Hovered动画的播放接口
        */
        std::unique_ptr<AnimationPlayer> m_pHoveredAnimationPlayer;

        /** 用户绑定到控件的自定义字符串数据（多数控件不会使用，按需分配）
        */
        UiString m_sDataID;

        /** 非激活状态的外观数据（按需创建）
        */
        std::unique_ptr<TInactiveState> m_pInactiveState;
    };

    /** 检查并创建“不常用的功能数据”
    */
    TOtherData& CheckOtherData();

    /** 获取“不常用的功能数据”（未创建时返回nullptr，不会创建）
    */
    TOtherData* GetOtherData() const;

    /** 获取“非激活状态外观数据”（未创建时返回nullptr，不会创建）
    */
    TInactiveState* GetInactiveState() const;

    /** 检查并创建“非激活状态外观数据”
    */
    TInactiveState& CheckInactiveState();

    /** 从非激活状态的颜色数组中取值（含回退到非激活normal状态）
    */
    std::string GetInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const;

    /** 非激活状态的颜色数组中是否含有指定状态的颜色（不构造字符串，用于性能敏感的探测场景）
    */
    bool HasInactiveColorByArray(const UiString* pColors, ControlStateType stateType) const;

    /** 设置非激活状态的颜色值
    */
    void SetInactiveColor(UiString* pColors, ControlStateType stateType, const std::string& strValue);

    /** 解析非激活状态属性（属性名已经去掉"wndinactive_"前缀）
    * @return 返回true表示属性已被处理，false表示不是非激活状态属性
    */
    bool ParseInactiveAttribute(const std::string& strName, const std::string& strValue);

    /** 检查并创建拖放相关数据
    */
    TDragDropData& CheckDragDropData();

    /** 状态数据（状态颜色映射、状态图片映射，按需创建）
    */
    struct TStateData
    {
        /** 状态与颜色值MAP，每个状态可以指定不同的颜色
        */
        std::unique_ptr<StateColorMap2> m_pColorMap;

        /** 控件图片类型与状态图片的MAP
        */
        std::unique_ptr<StateImageMap> m_pImageMap;
    };

    /** 检查并创建“状态数据”
    */
    TStateData& CheckStateData();

    /** 获取状态颜色映射（未创建时返回nullptr，不会创建）
    */
    StateColorMap2* GetStateColorMap() const;

    /** 检查并创建状态颜色映射
    */
    StateColorMap2& CheckStateColorMap();

    /** 获取状态图片映射（未创建时返回nullptr，不会创建）
    */
    StateImageMap* GetStateImageMap() const;

    /** 检查并创建状态图片映射
    */
    StateImageMap& CheckStateImageMap();

private:
    /** The background image
    */
    std::unique_ptr<Image> m_pBkImage;

    /** The border data
    */
    std::unique_ptr<TBorderData> m_pBorderData;

    /** The background color
    */
    std::unique_ptr<TColorData> m_pColorData;

    /** 状态数据（状态颜色映射、状态图片映射）
    */
    std::unique_ptr<TStateData> m_pStateData;

    /** The callback event manager
    */
    std::unique_ptr<TEventMapData> m_pEventMapData;

    /** 其他不常用的数据
    */
    std::unique_ptr<TOtherData> m_pOtherData;

    /** 控件的绘制区域
    */
    UiRect m_rcPaint;

    /** The user data ID (integer value)
    */
    size_t m_uUserDataID;

private:
    /** Whether box-shadow has been drawn (since box-shadow drawing exceeds the GetRect() range, special handling is required)
    */
    bool m_bBoxShadowPainted;

    /** The control state (ControlStateType)
    */
    int8_t m_controlState;

    //The transparency of the control (0 - 255, 0 is fully transparent, 255 is opaque)
    uint8_t m_nAlpha;

    //The transparency of the control in the Hot state (0 - 255, 0 is fully transparent, 255 is opaque)
    uint8_t m_nHoveredAlpha;

    //Whether the mouse focus is on the control
    bool m_bMouseFocused;

    //Whether the control responds to the context menu
    bool m_bContextMenuUsed;

    //The control does not need focus (if true, the control will not get focus)
    bool m_bNoFocus;

    //是否允许TAB切换焦点（默认false，由交互控件在自己的构造函数中开启）
    bool m_bAllowTabstop;

    //The cursor type of the control (CursorType)
    CursorType m_cursorType;

    //Whether to show the focus state (a rectangle made of dashed lines)
    bool m_bShowFocusedRect;
    bool m_bAnimationMode = false;

    //The paint order: 0 means normal painting, non-zero means a specified paint order, the larger the value the later the painting
    uint8_t m_nPaintOrder;

    //Whether the border is on top (i.e. child controls are drawn first and the border afterwards, so the border is not covered by child controls)
    bool m_bBordersOnTop;

    //Whether it is in the MouseEnter state (a flag used to trigger events)
    bool m_bMouseEnter;
};

} // namespace ui

#endif // UI_CORE_CONTROL_H_
