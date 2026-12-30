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

    /** Set the window DPI scale and initialize the DPI manager
    * @param [in] fDisplayScale UI scale factor; 1.0f means no scaling
    * @param [in] fPixelDensity Window pixel density; 1.0f means no scaling (only effective in the SDL implementation)
    */
    void SetDisplayScale(float fDisplayScale, float fPixelDensity);

    /** Compare the DPI scale with the current value to see whether it changed
    * @param [in] fDisplayScale Target UI scale factor
    * @param [in] fPixelDensity Target window pixel density
    * @return Returns true if the scale changed, false if unchanged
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

    /** Get the integer scaled by the current UI scale factor
    */
    int32_t GetScaleInt(int32_t nValue) const;
    uint32_t GetScaleInt(uint32_t nValue) const;

    /** Convert an integer computed with the old UI scale factor to the current UI scale factor
    * @param [in] nValue The value computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the value converted to the current scale factor
    */
    int32_t GetScaleInt(int32_t nValue, uint32_t nOldScaleFactor) const;
    uint32_t GetScaleInt(uint32_t nValue, uint32_t nOldScaleFactor) const;

    /** Get the floating-point value scaled by the current UI scale factor
    */
    float GetScaleFloat(int32_t nValue) const;
    float GetScaleFloat(uint32_t nValue) const;
    float GetScaleFloat(float fValue) const;

    /** Convert a floating-point value computed with the old UI scale factor to the current UI scale factor
    * @param [in] fValue The value computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the value converted to the current scale factor
    */
    float GetScaleFloat(float fValue, uint32_t nOldScaleFactor) const;

    /** Scale a UiSize according to the UI scale
    */
    void ScaleSize(UiSize& size) const;

    /** Get the UiSize scaled by the current UI scale factor
    */
    UiSize GetScaleSize(UiSize size) const;

    /** Convert a UiSize computed with the old UI scale factor to the current UI scale factor
    * @param [in] size The size computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the size converted to the current scale factor
    */
    UiSize GetScaleSize(UiSize size, uint32_t nOldScaleFactor) const;

    /** Scale a UiPoint according to the UI scale
    */
    void ScalePoint(UiPoint& point) const;

    /** Convert a UiPoint computed with the old UI scale factor to the current UI scale factor
    * @param [in] point The point computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the point converted to the current scale factor
    */
    UiPoint GetScalePoint(UiPoint point, uint32_t nOldScaleFactor) const;

    /** Scale a UiRect according to the UI scale
    */
    void ScaleRect(UiRect& rect) const;
    void ScalePadding(UiPadding& padding) const;
    void ScaleMargin(UiMargin& margin) const;

    /** Convert a rectangle computed with the old UI scale factor to the current UI scale factor
    * @param [in] rect The rectangle computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the rectangle converted to the current scale factor
    */
    UiRect GetScaleRect(UiRect rect, uint32_t nOldScaleFactor) const;

    /** Convert padding computed with the old UI scale factor to the current UI scale factor
    * @param [in] padding The padding computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the padding converted to the current scale factor
    */
    UiPadding GetScalePadding(UiPadding padding, uint32_t nOldScaleFactor) const;

    /** Convert margin computed with the old UI scale factor to the current UI scale factor
    * @param [in] margin The margin computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the margin converted to the current scale factor
    */
    UiMargin GetScaleMargin(UiMargin margin, uint32_t nOldScaleFactor) const;

public:
    /// Related API interfaces for high-DPI screen support

    /** Scale values related to window size according to the UI scale factor (also handles window pixel density)
    */
    void ScaleWindowSize(int32_t& windowSize) const;

    /** Restore window size values to their pre-scale values (also handles window pixel density)
    */
    void UnscaleWindowSize(int32_t& windowSize) const;

    /** Get the window size scaled by the current UI scale factor (also handles window pixel density)
    */
    int32_t GetScaleWindowSize(int32_t windowSize) const;

    /** Get the restored window size (also handles window pixel density)
    */
    int32_t GetUnscaleWindowSize(int32_t windowSize) const;

    /** Convert a window size computed with the old UI scale factor to the current UI scale factor
    * @param [in] windowSize The window size computed with the old scale factor
    * @param [in] nOldScaleFactor The old UI scale percentage
    * @return Returns the window size converted to the current scale factor
    */
    int32_t GetScaleWindowSize(int32_t windowSize, uint32_t nOldScaleFactor) const;

    /** Scale values related to window size according to the UI scale factor (UiSize version)
    */
    void ScaleWindowSize(UiSize& windowSize) const;

    /** Restore window size values to their pre-scale values (UiSize version)
    */
    void UnscaleWindowSize(UiSize& windowSize) const;

    /** Get the window size scaled by the current UI scale factor (UiSize version)
    */
    UiSize GetScaleWindowSize(UiSize windowSize) const;

    /** Get the restored window size (UiSize version)
    */
    UiSize GetUnscaleWindowSize(UiSize windowSize) const;

    //Convert client area size to window size (size conversion only: divide by window pixel density)
    void ClientSizeToWindowSize(int32_t& pt) const;
    void ClientSizeToWindowSize(UiPoint& pt) const;
    void ClientSizeToWindowSize(UiSize& size) const;
    void ClientSizeToWindowSize(UiRect& rc) const;
    void ClientSizeToWindowSize(UiPadding& padding) const;
    void ClientSizeToWindowSize(UiMargin& margin) const;

    /** Convert client area size (physical pixels) to DIP size (handles both pixel density and UI scale factor)
    */
    int32_t GetDipSizeFromClientSize(int32_t clientSize) const;
    UiSize GetDipSizeFromClientSize(UiSize clientSize) const;

    //Convert window size to client area size (size conversion only: multiply by window pixel density)
    void WindowSizeToClientSize(int32_t& pt) const;
    void WindowSizeToClientSize(UiPoint& pt) const;
    void WindowSizeToClientSize(UiSize& size) const;
    void WindowSizeToClientSize(UiRect& rc) const;
    void WindowSizeToClientSize(UiPadding& padding) const;
    void WindowSizeToClientSize(UiMargin& margin) const;

public:
    /** Restore an already DPI-scaled integer to its original value (i.e. the original value at scale factor 1.0f)
    */
    void UnscaleInt(int32_t& nValue) const;
    void UnscaleInt(uint32_t& nValue) const;

    /** Get the restored integer (restored to the original value at scale factor 1.0f)
    */
    int32_t GetUnscaleInt(int32_t nValue) const;
    uint32_t GetUnscaleInt(uint32_t nValue) const;

    /** Convert a client-area size (physical pixels) to DIP size. */

public:
    /** Wrapper for the MulDiv function
    * @param [in] nNumber Multiplicand
    * @param [in] nNumerator Multiplier
    * @param [in] nDenominator Divisor
    * @return If nDenominator is 0, returns -1; otherwise returns the result of nNumber * nNumerator / nDenominator, ensuring intermediate results do not overflow and the result is rounded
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
