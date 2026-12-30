#ifndef UI_UTILS_APIWRAPPER_WINDOWS_H_
#define UI_UTILS_APIWRAPPER_WINDOWS_H_

#include "dui/Utils/Macros_Windows.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/Core/NativeWindowShadow.h"

namespace ui
{
    /** Get the DPI of the specified window
    * @param [in] hWnd Handle to the target window
    * @return Returns the window DPI (96 means no scaling); returns 0 if the handle is invalid or the query fails
    */
    UINT GetDpiForWnd(HWND hWnd);

    // DPI adaptation APIs: prefer dynamically loaded system APIs; return failure if unsupported
    /** Get the system DPI (supported on Windows 10 version 1607 and later)
    * @note After the process starts, this API still returns the old value if the system DPI is changed
    * @param [out] dpi Receives the system DPI (default 96 if the API is unavailable)
    * @return true if the call succeeds, otherwise false
    */
    bool GetDpiForSystemWrapper(UINT& dpi);

    /** Get the DPI of the specified window (supported on Windows 10 version 1607 and later)
    * @note After the process starts, this API still returns the old value if the system DPI is changed
    * @param [in] hwnd Handle to the target window
    * @param [out] dpi Receives the window DPI (default 96 if the API is unavailable)
    * @return true if the call succeeds, otherwise false
    */
    bool GetDpiForWindowWrapper(HWND hwnd, UINT& dpi);

    /** Get system metrics for the specified DPI (supported on Windows 10 version 1607 and later)
    * @param [in] nIndex System metric index (such as SM_CXICON, SM_CXSMICON)
    * @param [in] dpi DPI value used for conversion
    * @return Returns the corresponding metric value (in pixels); falls back to GetSystemMetrics if the API is unavailable
    */
    int GetSystemMetricsForDpiWrapper(int nIndex, UINT dpi);

    /** Get the DPI of the specified monitor (supported on Windows 8.1 and later)
    * @param [in] hMonitor Monitor handle
    * @param [in] dpiType DPI type to query (such as MDT_EFFECTIVE_DPI)
    * @param [out] dpiX Receives the horizontal DPI
    * @param [out] dpiY Receives the vertical DPI
    * @return true if the call succeeds; false on failure or if unsupported
    */
    bool GetDpiForMonitorWrapper(HMONITOR hMonitor, MONITOR_DPI_TYPE dpiType, UINT *dpiX, UINT *dpiY);

    /** Set the process DPI awareness context (supported on Windows 10 version 1703 and later)
    * @param [in] value DPI awareness context, such as PROCESS_DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
    * @return true if set successfully; false on failure or if unsupported
    */
    bool SetProcessDpiAwarenessContextWrapper(PROCESS_DPI_AWARENESS_CONTEXT value);

    /** Get the current process DPI awareness context (supported on Windows 10 version 1703 and later)
    * @param [out] value Receives the current process DPI awareness context
    * @return true if retrieved successfully; false on failure or if unsupported
    */
    bool GetProcessDpiAwarenessContextWrapper(PROCESS_DPI_AWARENESS_CONTEXT& value);

    /** Determine whether two DPI awareness contexts are equal (supported on Windows 10 version 1703 and later)
    * @param [in] dpiContextA First DPI awareness context
    * @param [in] dpiContextB Second DPI awareness context
    * @return true if they are equal; false if unequal or unsupported
    */
    bool AreDpiAwarenessContextsEqualWrapper(PROCESS_DPI_AWARENESS_CONTEXT dpiContextA, PROCESS_DPI_AWARENESS_CONTEXT dpiContextB);
    
    /** Set the process DPI awareness level (supported on Windows 8.1 and later)
    * @param [in] value DPI awareness level; see PROCESS_DPI_AWARENESS
    * @return true if set successfully; false on failure or if unsupported
    */
    bool SetProcessDPIAwarenessWrapper(PROCESS_DPI_AWARENESS value);

    /** Get the process DPI awareness level (supported on Windows 8.1 and later)
    * @param [out] awareness Receives the current process DPI awareness level
    * @return true if retrieved successfully; false on failure or if unsupported
    */
    bool GetProcessDPIAwarenessWrapper(PROCESS_DPI_AWARENESS& awareness);

    /** Set the process to be DPI aware (supported on Windows Vista and later)
    * @return true if set successfully; false on failure or if unsupported
    */
    bool SetProcessDPIAwareWrapper();

    /** Determine whether the current process is DPI aware (supported on Windows Vista and later)
    * @param [out] bAware Receives true if the process is DPI aware, false otherwise
    * @return true if the query succeeds; false on failure or if unsupported
    */
    bool IsProcessDPIAwareWrapper(bool& bAware);

    // WM_TOUCH touch message handling APIs
    /** Register a window to receive WM_TOUCH touch messages
    * @param [in] hwnd Handle to the target window
    * @param [in] ulFlags Registration flags; see TWF_FINETOUCH, TWF_WANTPALM
    * @return true if registration succeeds, otherwise false
    */
    bool RegisterTouchWindowWrapper(HWND hwnd, ULONG ulFlags);

    /** Unregister a window from receiving WM_TOUCH touch messages
    * @param [in] hwnd Handle to the target window
    * @return true if unregistration succeeds, otherwise false
    */
    bool UnregisterTouchWindowWrapper(HWND hwnd);

    /** Get detailed touch input information
    * @param [in] hTouchInput Touch input handle (from a WM_TOUCH message)
    * @param [in] cInputs Number of elements in the pInputs array
    * @param [out] pInputs Array that receives the touch input information
    * @param [in] cbSize Size of the TOUCHINPUT structure (in bytes)
    * @return true if retrieved successfully, otherwise false
    */
    bool GetTouchInputInfoWrapper(HTOUCHINPUT hTouchInput, UINT cInputs, PTOUCHINPUT pInputs, int cbSize);

    /** Close the touch input handle and release related resources
    * @param [in] hTouchInput Touch input handle
    * @return true if closed successfully, otherwise false
    */
    bool CloseTouchInputHandleWrapper(HTOUCHINPUT hTouchInput); 

    // WM_POINTER pointer input message handling APIs
    /** Get the type of pointer input
    * @param [in] pointerId Pointer ID (from a WM_POINTER* message)
    * @param [out] pointerType Receives the pointer input type (such as PT_TOUCH, PT_PEN, PT_MOUSE)
    * @return true if retrieved successfully, otherwise false
    */
    bool GetPointerTypeWrapper(UINT32 pointerId, POINTER_INPUT_TYPE *pointerType);

    /** Get general pointer input information
    * @param [in] pointerId Pointer ID
    * @param [out] pointerInfo Receives the pointer input information
    * @return true if retrieved successfully, otherwise false
    */
    bool GetPointerInfoWrapper(UINT32 pointerId, POINTER_INFO *pointerInfo);

    /** Get detailed touch pointer input information
    * @param [in] pointerId Pointer ID
    * @param [out] touchInfo Receives detailed touch pointer information
    * @return true if retrieved successfully, otherwise false
    */
    bool GetPointerTouchInfoWrapper(UINT32 pointerId, POINTER_TOUCH_INFO *touchInfo);

    /** Get detailed pen pointer input information
    * @param [in] pointerId Pointer ID
    * @param [out] penInfo Receives detailed pen pointer information
    * @return true if retrieved successfully, otherwise false
    */
    bool GetPointerPenInfoWrapper(UINT32 pointerId, POINTER_PEN_INFO *penInfo);

    /** Set whether mouse input is treated as pointer input (supported on Windows 8 and later)
    * @param [in] fEnable TRUE treats the mouse as pointer input; FALSE disables conversion
    * @return true if set successfully, otherwise false
    */
    bool EnableMouseInPointerWrapper(BOOL fEnable);

    /** Check whether the system "Show window contents while dragging" option is enabled
    * @return true if enabled; false if the option is disabled or reading the registry fails
    */
    bool IsDragWindowContentsEnabled();

    /** Get whether the current system theme is dark
    * @return true for a dark theme, false for a light theme (also false if reading fails)
    */
    bool IsSystemThemeDarkMode();
    
    /** Generate two icons (large and small) from icon file data; the caller is responsible for releasing the icon handles
    * @param [in] iconFileData Icon data in any supported image format, though ICO format is recommended for best results
    * @param [in] imageFilePath Image path used to determine the image type
    * @param [in] uDpiScaleFactor Current UI scale percentage factor (e.g., 100 means 100% scale, no scaling; 0 is treated as 100)
    * @param [out] hSmallIcon Small icon handle; the caller is responsible for releasing it; may be nullptr if no small icon is needed
    * @param [out] hBigIcon Large icon handle; the caller is responsible for releasing it; may be nullptr if no large icon is needed
    * @return true if generation succeeds; on failure, any generated icons are destroyed and their handles set to nullptr
    */
    bool CreateIconsFromData(const std::vector<uint8_t>& iconFileData,
                             const std::string& imageFilePath,
                             uint32_t uDpiScaleFactor,
                             HICON* hSmallIcon, HICON* hBigIcon);

    /** Determine whether the current system is Windows 11 or later
    * @return true if Windows 11 or later, otherwise false
    */
    bool UiIsWindows11OrGreater();

    /** Determine whether the current system is Windows 7 or earlier
    * @return true if Windows 7 or earlier, otherwise false
    * @note Sample programs use this directly in DLL mode, so it is declared as an exported interface
    */
    DUI_API bool UiIsWindows7OrOlder();

    /** Determine whether the DWM service is available
    * @return true if the DWM service is available, otherwise false
    */
    bool IsDwmCompositionEnabled();

    /** Set the system window shadow attributes to support system shadows
    * @param [in] hWnd Handle to the target window
    * @param [in] nativeShadowType System shadow type (no shadow / rounded corners / square corners, etc.)
    * @return true if set successfully, otherwise false
    */
    bool ModifyDwmStyle(HWND hWnd, NativeWindowShadowType nativeShadowType);

    /** Get the visible DWM border thickness of a window
    * @param [in] hWnd Handle to the target window
    * @param [out] outThickness Receives the border thickness (UINT, in pixels; set to 0 on failure)
    * @return true if retrieved successfully; false on failure or if unsupported
    */
    bool GetDwmVisibleFrameBorderThickness(HWND hWnd, UINT& outThickness);

    /** Set whether DWM transparency is supported (enables/disables window blur effects)
    * @param [in] hWnd Handle to the target window
    * @param [in] bEnable true enables blur effects, false disables them
    * @return true if set successfully; false on failure or if unsupported
    */
    bool SetDwmEnableBlurBehindWindow(HWND hWnd, bool bEnable);

    /** Determine whether the operating system taskbar auto-hides
    * @return true if the taskbar auto-hides; false if not auto-hidden or the query fails
    */
    bool IsTaskbarAutoHide();

    /** Position of the taskbar on the screen
    */
    enum TaskbarPosition
    {
        TASKBAR_BOTTOM = 0,
        TASKBAR_LEFT,
        TASKBAR_RIGHT,
        TASKBAR_TOP
    };

    /** Get the taskbar position
    * @return Returns the taskbar position; returns TASKBAR_BOTTOM if the query fails
    */
    TaskbarPosition GetTaskbarPosition();
}

#endif //DUI_BUILD_FOR_WIN

#endif //UI_UTILS_APIWRAPPER_WINDOWS_H_
