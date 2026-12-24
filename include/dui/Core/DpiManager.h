#ifndef UI_CORE_DPI_MANAGER_H_
#define UI_CORE_DPI_MANAGER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/DpiAwareness.h"

#if defined DUI_BUILD_FOR_WIN && defined DUI_BUILD_FOR_WAYLAND
    //Define a macro dedicated to testing (can simulate a high-DPI screen in the Windows environment for functional testing)
    //#define DUI_HDPI_TEST_PIXEL_DENSITY (1.5f)
#endif

namespace ui
{
class WindowBase;

/** The interface of the DPI awareness feature (supports high-DPI screens)
*/
class DUI_API DpiManager
{
public:
    DpiManager();
    ~DpiManager();
    DpiManager(const DpiManager&) = delete;
    DpiManager& operator = (const DpiManager&) = delete;

public:
    /** Initialize the DPI awareness mode and DPI value (this function can only be called once, subsequent calls are ignored)
     *   This function is used to initialize the global DPI manager at process startup
     * @param [in] dpiInitParam The initialization parameter, see the parameter description for details
     */
    void InitDpiAwareness(const DpiInitParam& dpiInitParam);

    /** Return the manager to the state it is in just after construction.
     *  GlobalManager::Shutdown calls this so that a later Startup starts from a clean
     *  slate; previously the initialised flag survived Shutdown, so DpiInitParam passed
     *  to the second Startup was silently ignored.
     */
    void Reset();

    /** Get the DPI awareness mode of the process
     * This property is a per-process property, set once after program startup and cannot be changed afterwards
     * @return Returns the DPI awareness mode of the current process
     */
    DpiAwarenessMode GetDpiAwareness() const;

    /** Whether the current configuration supports DPI awareness; when DPI awareness is supported, the same window displayed on different screens follows the DPI of the screen it is on, with clear display
     *  This property is a per-process property, set once after program startup and cannot be changed afterwards
     *  Whether DPI awareness is actually supported requires a combined check: whether (!IsUserDefinedDpi() && IsDpiAware()) is true
     * @return Returns true if DPI awareness is supported, returns false if DPI awareness is not supported
     */
    bool IsDpiAware() const;

public:
    /** Set the DPI scale of the window and initialize the DPI manager
     @param [in] pWindow The interface of the window; if nullptr, read the system-configured DPI value
    */
    void SetDisplayScaleForWindow(const WindowBase* pWindow);

    /** 设置窗口的DPI缩放比，初始化DPI管理器
    * @param [in] fDisplayScale 界面缩放比，1.0f表示无缩放
    * @param [in] fPixelDensity 窗口像素密度，1.0f表示无缩放（仅SDL实现时有效）
    */
    void SetDisplayScale(float fDisplayScale, float fPixelDensity);

    /** 比较DPI缩放比与现在的值相比是否变化
    * @param [in] fDisplayScale 目标界面缩放比
    * @param [in] fPixelDensity 目标窗口像素密度
    * @return 返回true表示缩放比发生变化，返回false表示未变化
    */
    bool IsDisplayScaleChanged(float fDisplayScale, float fPixelDensity) const;

    /** Whether it is a user-defined DPI
    * @return true means the DPI is user-defined and DPI awareness is not supported; false means the DPI is system-managed and DPI awareness is supported
    */
    bool IsUserDefinedDpi() const;

    /** Set whether the DPI is user-defined; whether DPI awareness is actually supported requires a combined check: whether (!IsUserDefinedDpi() && IsDpiAware()) is true
    * @param [in] bUserDefinedDpi true means the DPI is user-defined and DPI awareness is not supported; false means the DPI is system-managed and DPI awareness is supported
    */
    void SetUserDefinedDpi(bool bUserDefinedDpi);

public:
    /** Whether the current UI has a DPI scale
    * @return Returns false if the current UI scale percentage is 100, otherwise returns true
    */
    bool IsDisplayScaled() const;

    /** Get the current UI scale percentage factor (for example: 100 means the scale percentage is 100%, no scaling)
    * @return The scale, for example: if the returned scale is 125, it means the UI scale percentage is 125%, corresponding to a DPI value of 120
    */
    uint32_t GetDisplayScaleFactor() const;

    /** Get the current UI scale (for example: 1.0 means the scale percentage is 100%, no scaling)
    */
    float GetDisplayScale() const;

    /** Check whether the current UI scale percentage factor matches the target scale; if not, trigger an assertion error
    */
    bool CheckDisplayScaleFactor(uint32_t nCheckScaleFactor) const;

public:
    /** Whether window pixel density is supported (supported only when using the native backend implementation)
    */
    bool IsPixelDensityEnabled() const;

    /** Whether a valid window pixel density value is present
    */
    bool HasPixelDensity() const;

    /** Get the window pixel density, 1.0f means no scaling
    */
    float GetPixelDensity() const;

public:
    /** Scale an integer according to the UI scale
    */
    void ScaleInt(int32_t& nValue) const;
    void ScaleInt(uint32_t& nValue) const;

    /** 获取按当前界面缩放比缩放后的整数
    */
    int32_t GetScaleInt(int32_t nValue) const;
    uint32_t GetScaleInt(uint32_t nValue) const;

    /** 将按旧界面缩放比计算的整数，换算到当前界面缩放比下
    * @param [in] nValue 按旧缩放比计算的数值
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的数值
    */
    int32_t GetScaleInt(int32_t nValue, uint32_t nOldScaleFactor) const;
    uint32_t GetScaleInt(uint32_t nValue, uint32_t nOldScaleFactor) const;

    /** 获取按当前界面缩放比缩放后的浮点值
    */
    float GetScaleFloat(int32_t nValue) const;
    float GetScaleFloat(uint32_t nValue) const;
    float GetScaleFloat(float fValue) const;

    /** 将按旧界面缩放比计算的浮点值，换算到当前界面缩放比下
    * @param [in] fValue 按旧缩放比计算的数值
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的数值
    */
    float GetScaleFloat(float fValue, uint32_t nOldScaleFactor) const;

    /** Scale a UiSize according to the UI scale
    */
    void ScaleSize(UiSize& size) const;

    /** 获取按当前界面缩放比缩放后的UiSize
    */
    UiSize GetScaleSize(UiSize size) const;

    /** 将按旧界面缩放比计算的UiSize，换算到当前界面缩放比下
    * @param [in] size 按旧缩放比计算的尺寸
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的尺寸
    */
    UiSize GetScaleSize(UiSize size, uint32_t nOldScaleFactor) const;

    /** Scale a UiPoint according to the UI scale
    */
    void ScalePoint(UiPoint& point) const;

    /** 将按旧界面缩放比计算的UiPoint，换算到当前界面缩放比下
    * @param [in] point 按旧缩放比计算的坐标点
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的坐标点
    */
    UiPoint GetScalePoint(UiPoint point, uint32_t nOldScaleFactor) const;

    /** Scale a UiRect according to the UI scale
    */
    void ScaleRect(UiRect& rect) const;
    void ScalePadding(UiPadding& padding) const;
    void ScaleMargin(UiMargin& margin) const;

    /** 将按旧界面缩放比计算的矩形，换算到当前界面缩放比下
    * @param [in] rect 按旧缩放比计算的矩形
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的矩形
    */
    UiRect GetScaleRect(UiRect rect, uint32_t nOldScaleFactor) const;

    /** 将按旧界面缩放比计算的内边距，换算到当前界面缩放比下
    * @param [in] padding 按旧缩放比计算的内边距
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的内边距
    */
    UiPadding GetScalePadding(UiPadding padding, uint32_t nOldScaleFactor) const;

    /** 将按旧界面缩放比计算的外边距，换算到当前界面缩放比下
    * @param [in] margin 按旧缩放比计算的外边距
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的外边距
    */
    UiMargin GetScaleMargin(UiMargin margin, uint32_t nOldScaleFactor) const;

public:
    /// Related API interfaces for high-DPI screen support

    /** 根据界面缩放比来缩放窗口大小相关数值（同时处理窗口像素密度）
    */
    void ScaleWindowSize(int32_t& windowSize) const;

    /** 将窗口大小还原为缩放前的数值（同时处理窗口像素密度）
    */
    void UnscaleWindowSize(int32_t& windowSize) const;

    /** 获取按当前界面缩放比缩放后的窗口大小（同时处理窗口像素密度）
    */
    int32_t GetScaleWindowSize(int32_t windowSize) const;

    /** 获取还原后的窗口大小（同时处理窗口像素密度）
    */
    int32_t GetUnscaleWindowSize(int32_t windowSize) const;

    /** 将按旧界面缩放比计算的窗口大小，换算到当前界面缩放比下
    * @param [in] windowSize 按旧缩放比计算的窗口大小
    * @param [in] nOldScaleFactor 旧的界面缩放百分比
    * @return 返回换算到当前缩放比后的窗口大小
    */
    int32_t GetScaleWindowSize(int32_t windowSize, uint32_t nOldScaleFactor) const;

    /** 根据界面缩放比来缩放窗口大小（UiSize 版本）
    */
    void ScaleWindowSize(UiSize& windowSize) const;

    /** 将窗口大小还原为缩放前的数值（UiSize 版本）
    */
    void UnscaleWindowSize(UiSize& windowSize) const;

    /** 获取按当前界面缩放比缩放后的窗口大小（UiSize 版本）
    */
    UiSize GetScaleWindowSize(UiSize windowSize) const;

    /** 获取还原后的窗口大小（UiSize 版本）
    */
    UiSize GetUnscaleWindowSize(UiSize windowSize) const;

    //将客户区尺寸转换为窗口尺寸(仅换算大小：除以窗口像素密度)
    void ClientSizeToWindowSize(int32_t& pt) const;
    void ClientSizeToWindowSize(UiPoint& pt) const;
    void ClientSizeToWindowSize(UiSize& size) const;
    void ClientSizeToWindowSize(UiRect& rc) const;
    void ClientSizeToWindowSize(UiPadding& padding) const;
    void ClientSizeToWindowSize(UiMargin& margin) const;

    /** 将客户区尺寸（物理像素）转换为DIP尺寸（同时处理像素密度与界面缩放比）
    */
    int32_t GetDipSizeFromClientSize(int32_t clientSize) const;
    UiSize GetDipSizeFromClientSize(UiSize clientSize) const;

    //将窗口尺寸转换为客户区尺寸(仅换算大小：乘以窗口像素密度)
    void WindowSizeToClientSize(int32_t& pt) const;
    void WindowSizeToClientSize(UiPoint& pt) const;
    void WindowSizeToClientSize(UiSize& size) const;
    void WindowSizeToClientSize(UiRect& rc) const;
    void WindowSizeToClientSize(UiPadding& padding) const;
    void WindowSizeToClientSize(UiMargin& margin) const;

public:
    /** 将已经做过DPI缩放的整数还原为原数值（即恢复到缩放比为1.0f条件下的原值）
    */
    void UnscaleInt(int32_t& nValue) const;
    void UnscaleInt(uint32_t& nValue) const;

    /** 获取还原后的整数（恢复到缩放比为1.0f条件下的原值）
    */
    int32_t GetUnscaleInt(int32_t nValue) const;
    uint32_t GetUnscaleInt(uint32_t nValue) const;

    /** Convert a client-area size (physical pixels) to DIP size. */

public:
    /** MulDiv 函数封装
    * @param [in] nNumber 被乘数
    * @param [in] nNumerator 乘数
    * @param [in] nDenominator 除数
    * @return 如果nDenominator为0，返回-1；否则返回nNumber * nNumerator / nDenominator的运算结果, 可确保运算中间结果不越界，并且计算结果有四舍五入
    */
    static int32_t MulDiv(int32_t nNumber, int32_t nNumerator, int32_t nDenominator);
    static uint32_t MulDiv(uint32_t nNumber, uint32_t nNumerator, uint32_t nDenominator);

private:
    /** Whether it has been initialized
    */
    bool m_bDpiInited;

    /** Whether the DPI value is user-defined; if user-defined, DPI awareness is no longer supported
    */
    bool m_bUserDefinedDpi;

    /** Whether UI pixel density is supported (this value is only valid when native backend is enabled, and only takes effect in system environments that support high-DPI screens)
     *  In macOS/Wayland desktop environments: true means high-DPI screens are supported, false means high-DPI screens are not supported
     *  In Windows/X11 desktop environments: this parameter is invalid
     */
    bool m_bEnablePixelDensity;

    /** The DPI awareness mode of the current process
    */
    DpiAwarenessMode m_dpiAwarenessMode;

private:
    /** The DPI scale factor, 100 means no scaling
    */
    uint32_t m_nScaleFactor;

    /** The window pixel density, 1.0f means no scaling
    */
    float m_fPixelDensity;
};
}
#endif //UI_CORE_DPI_MANAGER_H_
