#include "dui/Utils/ApiWrapper_Windows.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/Core/GlobalManager.h"
#include "dui/Utils/DllManager_Windows.h"
#include "dui/Render/IRender.h"
#include <VersionHelpers.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <map>

namespace ui
{

UINT GetDpiForWnd(HWND hWnd)
{
    if (!::IsWindow(hWnd)) {
        return 0;
    }
    uint32_t uDPI = 0;
    if ((uDPI == 0) && ::IsWindows8OrGreater()) {
        HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
        if (hMonitor != nullptr) {
            uint32_t dpix = 96;
            uint32_t dpiy = 96;
            if (GetDpiForMonitorWrapper(hMonitor, MDT_EFFECTIVE_DPI, &dpix, &dpiy)) {
                uDPI = dpix;
            }
        }
    }
    if (uDPI == 0) {
        HDC hDC = ::GetDC(hWnd);
        if (hDC != nullptr) {
            uDPI = (uint32_t)::GetDeviceCaps(hDC, LOGPIXELSX);
            ::ReleaseDC(hWnd, hDC);
        }
    }
    if ((uDPI == 0) && ::IsWindows10OrGreater()) {
        if (!GetDpiForWindowWrapper(hWnd, uDPI)) {
            uDPI = 0;
        }
    }
    return uDPI;
}

bool GetDpiForSystemWrapper(UINT& dpi)
{
    typedef UINT(WINAPI* GetDpiForSystemPtr)();
    static GetDpiForSystemPtr get_dpi_for_system_func = reinterpret_cast<GetDpiForSystemPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetDpiForSystem"));
    dpi = 96;
    if (get_dpi_for_system_func) {
        dpi = get_dpi_for_system_func();
        return true;
    }
    return false;
}

bool GetDpiForMonitorWrapper(HMONITOR hMonitor, MONITOR_DPI_TYPE dpiType, UINT *dpiX, UINT *dpiY)
{
    typedef HRESULT(WINAPI *GetDpiForMonitorPtr)(HMONITOR, MONITOR_DPI_TYPE, UINT*, UINT*);

    static GetDpiForMonitorPtr get_dpi_for_monitor_func = reinterpret_cast<GetDpiForMonitorPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetDpiForMonitorInternal"));
    if (get_dpi_for_monitor_func) {
        // Return value semantics: returns true on success, false on failure.
        // The original implementation treated failure as success (true) and success as failure (false), so callers could never obtain the real monitor DPI
        return get_dpi_for_monitor_func(hMonitor, dpiType, dpiX, dpiY) == S_OK;
    }
    return false;
}

bool GetDpiForWindowWrapper(HWND hwnd, UINT& dpi)
{
    typedef UINT(WINAPI* GetDpiForWindowPtr)(HWND hwnd);
    static GetDpiForWindowPtr get_dpi_for_window_func = reinterpret_cast<GetDpiForWindowPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetDpiForWindow"));
    dpi = 96;
    if (get_dpi_for_window_func) {
        dpi = get_dpi_for_window_func(hwnd);
        return true;
    }
    return false;
}

int GetSystemMetricsForDpiWrapper(int nIndex, UINT dpi)
{
    int nMetrics = 0;
    typedef int(WINAPI* GetSystemMetricsForDpiPtr)(int nIndex, UINT dpi);
    static GetSystemMetricsForDpiPtr get_system_metrics_for_dpi_func = reinterpret_cast<GetSystemMetricsForDpiPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetSystemMetricsForDpi"));
    if (get_system_metrics_for_dpi_func) {
        nMetrics = get_system_metrics_for_dpi_func(nIndex, dpi);
    }
    else {
        nMetrics = ::GetSystemMetrics(nIndex);
    }
    return nMetrics;
}

bool SetProcessDpiAwarenessContextWrapper(PROCESS_DPI_AWARENESS_CONTEXT value)
{
    typedef    BOOL (WINAPI *SetProcessDpiAwarenessContextPtr)(PROCESS_DPI_AWARENESS_CONTEXT value);
    static SetProcessDpiAwarenessContextPtr set_process_dpi_awareness_context_func = reinterpret_cast<SetProcessDpiAwarenessContextPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"));
    bool isOk = false;
    if (set_process_dpi_awareness_context_func) {
        isOk = set_process_dpi_awareness_context_func(value) != FALSE;
    }
    return isOk;
}

bool AreDpiAwarenessContextsEqualWrapper(PROCESS_DPI_AWARENESS_CONTEXT dpiContextA, PROCESS_DPI_AWARENESS_CONTEXT dpiContextB)
{
    typedef BOOL (WINAPI *AreDpiAwarenessContextsEqualPtr)(PROCESS_DPI_AWARENESS_CONTEXT dpiContextA, PROCESS_DPI_AWARENESS_CONTEXT dpiContextB);
    static AreDpiAwarenessContextsEqualPtr are_process_dpi_awareness_context_equal_func = reinterpret_cast<AreDpiAwarenessContextsEqualPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "AreDpiAwarenessContextsEqual"));
    bool isOk = false;
    if (are_process_dpi_awareness_context_equal_func) {
        if (are_process_dpi_awareness_context_equal_func(dpiContextA, dpiContextB)) {
            isOk = true;
        }
    }
    return isOk;
}

bool GetProcessDpiAwarenessContextWrapper(PROCESS_DPI_AWARENESS_CONTEXT& value)
{
    typedef PROCESS_DPI_AWARENESS_CONTEXT(WINAPI *GetDpiAwarenessContextForProcessPtr)(HANDLE hProcess);
    static GetDpiAwarenessContextForProcessPtr get_process_dpi_awareness_context_func = reinterpret_cast<GetDpiAwarenessContextForProcessPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetDpiAwarenessContextForProcess"));
    bool isOk = false;
    if (get_process_dpi_awareness_context_func) {
        value = get_process_dpi_awareness_context_func(nullptr);
        isOk = true;
    }
    return isOk;
}

bool SetProcessDPIAwarenessWrapper(PROCESS_DPI_AWARENESS value)
{
    typedef BOOL(WINAPI *SetProcessDpiAwarenessPtr)(PROCESS_DPI_AWARENESS);
    static SetProcessDpiAwarenessPtr set_process_dpi_awareness_func = reinterpret_cast<SetProcessDpiAwarenessPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessInternal"));
    if (set_process_dpi_awareness_func) {
        if (set_process_dpi_awareness_func(value)) {
            return true;
        }
    }
    return false;
}

bool GetProcessDPIAwarenessWrapper(PROCESS_DPI_AWARENESS& awareness)
{
    typedef BOOL (WINAPI* GetProcessDpiAwarenessPtr)(HANDLE, PROCESS_DPI_AWARENESS*);
    static GetProcessDpiAwarenessPtr get_process_dpi_awareness_func = reinterpret_cast<GetProcessDpiAwarenessPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetProcessDpiAwarenessInternal"));
    if (get_process_dpi_awareness_func) {
        if (get_process_dpi_awareness_func(nullptr, &awareness)) {
            return true;
        }
    }
    return false;
}

bool SetProcessDPIAwareWrapper()
{
    typedef BOOL(WINAPI *SetProcessDPIAwarePtr)(VOID);
    static SetProcessDPIAwarePtr set_process_dpi_aware_func = reinterpret_cast<SetProcessDPIAwarePtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware"));
    return set_process_dpi_aware_func && set_process_dpi_aware_func();
}

bool IsProcessDPIAwareWrapper(bool& bAware)
{
    typedef BOOL(WINAPI* IsProcessDPIAwarePtr)();
    static IsProcessDPIAwarePtr is_process_dpi_aware_func = reinterpret_cast<IsProcessDPIAwarePtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "IsProcessDPIAware"));
    if (is_process_dpi_aware_func) {
        bAware = is_process_dpi_aware_func() != FALSE;
        return true;
    }
    return false;
}

bool RegisterTouchWindowWrapper(HWND hwnd, ULONG ulFlags)
{
    typedef BOOL(WINAPI *RegisterTouchWindowPtr)(HWND, ULONG);

    static RegisterTouchWindowPtr register_touch_window_func = reinterpret_cast<RegisterTouchWindowPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "RegisterTouchWindow"));

    if (register_touch_window_func) {
        return (TRUE == register_touch_window_func(hwnd, ulFlags));
    }

    return false;
}


bool UnregisterTouchWindowWrapper(HWND hwnd)
{
    typedef BOOL(WINAPI *UnregisterTouchWindowPtr)(HWND);

    static UnregisterTouchWindowPtr unregister_touch_window_func = reinterpret_cast<UnregisterTouchWindowPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "UnregisterTouchWindow"));

    if (unregister_touch_window_func) {
        return (TRUE == unregister_touch_window_func(hwnd));
    }

    return false;
}

bool GetTouchInputInfoWrapper(HTOUCHINPUT hTouchInput, UINT cInputs, PTOUCHINPUT pInputs, int cbSize)
{
    typedef BOOL(WINAPI *GetTouchInputInfoPtr)(HTOUCHINPUT, UINT, PTOUCHINPUT, int);

    static GetTouchInputInfoPtr get_touch_input_info_func = reinterpret_cast<GetTouchInputInfoPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetTouchInputInfo"));
    
    if (get_touch_input_info_func) {
        return (TRUE == get_touch_input_info_func(hTouchInput, cInputs, pInputs, cbSize));
    }

    return false;
}


bool CloseTouchInputHandleWrapper(HTOUCHINPUT hTouchInput)
{
    typedef BOOL(WINAPI *CloseTouchInputHandlePtr)(HTOUCHINPUT);

    static CloseTouchInputHandlePtr close_touch_input_handle_func = reinterpret_cast<CloseTouchInputHandlePtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "CloseTouchInputHandle"));

    if (close_touch_input_handle_func) {
        return (TRUE == close_touch_input_handle_func(hTouchInput));
    }

    return false;
}

bool GetPointerTypeWrapper(UINT32 pointerId, POINTER_INPUT_TYPE *pointerType)
{
    typedef BOOL(WINAPI* GetPointerTypePtr)(UINT32 pointerId, POINTER_INPUT_TYPE *pointerType);
    static GetPointerTypePtr get_pointer_type = reinterpret_cast<GetPointerTypePtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetPointerType"));

    if (get_pointer_type) {
        return (TRUE == get_pointer_type(pointerId, pointerType));
    }

    return false;
}

bool GetPointerInfoWrapper(UINT32 pointerId, POINTER_INFO *pointerInfo)
{
    typedef BOOL(WINAPI* GetPointerInfoPtr)(UINT32 pointerId, POINTER_INFO *pointerInfo);
    static GetPointerInfoPtr get_pointer_info = reinterpret_cast<GetPointerInfoPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetPointerInfo"));

    if (get_pointer_info) {
        return (TRUE == get_pointer_info(pointerId, pointerInfo));
    }

    return false;
}

bool GetPointerTouchInfoWrapper(UINT32 pointerId, POINTER_TOUCH_INFO *touchInfo)
{
    typedef BOOL(WINAPI* GetPointerTouchInfoPtr)(UINT32 pointerId, POINTER_TOUCH_INFO *touchInfo);
    static GetPointerTouchInfoPtr get_pointer_touch_info = reinterpret_cast<GetPointerTouchInfoPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetPointerTouchInfo"));

    if (get_pointer_touch_info) {
        return (TRUE == get_pointer_touch_info(pointerId, touchInfo));
    }

    return false;
}

bool GetPointerPenInfoWrapper(UINT32 pointerId, POINTER_PEN_INFO *penInfo)
{
    typedef BOOL(WINAPI* GetPointerPenInfoPtr)(UINT32 pointerId, POINTER_PEN_INFO *penInfo);
    static GetPointerPenInfoPtr get_pointer_pen_info = reinterpret_cast<GetPointerPenInfoPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetPointerPenInfo"));

    if (get_pointer_pen_info) {
        return (TRUE == get_pointer_pen_info(pointerId, penInfo));
    }

    return false;
}

bool EnableMouseInPointerWrapper(BOOL fEnable)
{
    typedef BOOL(WINAPI* EnableMouseInPointerPtr)(BOOL);
    static EnableMouseInPointerPtr enable_mouse_in_pointer = reinterpret_cast<EnableMouseInPointerPtr>(GetProcAddress(GetModuleHandleA("user32.dll"), "EnableMouseInPointer"));

    if (enable_mouse_in_pointer) {
        return (TRUE == enable_mouse_in_pointer(fEnable));
    }

    return false;
}

// Checks whether "Show window contents while dragging" is enabled - dynamically loaded registry API version
bool IsDragWindowContentsEnabled()
{
    typedef LONG(WINAPI* PFUNC_RegOpenKeyExW)(
        HKEY hKey,
        LPCWSTR lpSubKey,
        DWORD ulOptions,
        REGSAM samDesired,
        PHKEY phkResult
        );

    typedef LONG(WINAPI* PFUNC_RegQueryValueExW)(
        HKEY hKey,
        LPCWSTR lpValueName,
        LPDWORD lpReserved,
        LPDWORD lpType,
        LPBYTE lpData,
        LPDWORD lpcbData
        );

    typedef LONG(WINAPI* PFUNC_RegCloseKey)(
        HKEY hKey
        );

    HMODULE hModAdvapi32 = DllManager::Instance().LoadDll("Advapi32.dll");
    if (NULL == hModAdvapi32) {
        return false;
    }

    // Get registry API function addresses
    PFUNC_RegOpenKeyExW pfnRegOpenKeyExW = (PFUNC_RegOpenKeyExW)GetProcAddress(hModAdvapi32, "RegOpenKeyExW");
    PFUNC_RegQueryValueExW pfnRegQueryValueExW = (PFUNC_RegQueryValueExW)GetProcAddress(hModAdvapi32, "RegQueryValueExW");
    PFUNC_RegCloseKey pfnRegCloseKey = (PFUNC_RegCloseKey)GetProcAddress(hModAdvapi32, "RegCloseKey");

    if (NULL == pfnRegOpenKeyExW || NULL == pfnRegQueryValueExW || NULL == pfnRegCloseKey) {
        return false;
    }

    HKEY hKey = NULL;
    LONG lResult = ERROR_SUCCESS;
    DWORD dwValueType = 0;
    wchar_t szValueBuffer[8] = { 0 };
    DWORD dwValueBuffer = 0;
    DWORD dwBufferSize = 0;

    // Open the registry key
    lResult = pfnRegOpenKeyExW(
        HKEY_CURRENT_USER,
        L"Control Panel\\Desktop",
        0,
        KEY_READ,
        &hKey
    );

    if (lResult != ERROR_SUCCESS) {
        if (hKey) {
            pfnRegCloseKey(hKey);
        }
        return false;
    }

    bool bEnabled = false;
    // First try reading as a string type (the common Windows 10/11 case)
    dwBufferSize = sizeof(szValueBuffer);
    lResult = pfnRegQueryValueExW(
        hKey,
        L"DragFullWindows",
        NULL,
        &dwValueType,
        (LPBYTE)szValueBuffer,
        &dwBufferSize
    );

    if (lResult == ERROR_SUCCESS) {
        if (dwValueType == REG_SZ) {
            bEnabled = (wcscmp(szValueBuffer, L"1") == 0);
        }
        else if (dwValueType == REG_DWORD) {
            dwValueBuffer = *(DWORD*)szValueBuffer;
            bEnabled = (dwValueBuffer == 1);
        }
    }
    else {
        // String read failed; try reading as DWORD type (Windows 7 compatibility)
        dwBufferSize = sizeof(dwValueBuffer);
        lResult = pfnRegQueryValueExW(
            hKey,
            L"DragFullWindows",
            NULL,
            NULL,
            (LPBYTE)&dwValueBuffer,
            &dwBufferSize
        );
        if (lResult == ERROR_SUCCESS) {
            bEnabled = (dwValueBuffer == 1);
        }
    }

    // Close the registry handle
    pfnRegCloseKey(hKey);
    return bEnabled;
}

bool IsSystemThemeDarkMode()
{
    bool bDarkMode = false; // Default is not Dark mode
    typedef LONG(WINAPI* PFUNC_RegOpenKeyExW)(
        HKEY hKey,
        LPCWSTR lpSubKey,
        DWORD ulOptions,
        REGSAM samDesired,
        PHKEY phkResult
        );

    typedef LONG(WINAPI* PFUNC_RegQueryValueExW)(
        HKEY hKey,
        LPCWSTR lpValueName,
        LPDWORD lpReserved,
        LPDWORD lpType,
        LPBYTE lpData,
        LPDWORD lpcbData
        );

    typedef LONG(WINAPI* PFUNC_RegCloseKey)(
        HKEY hKey
        );

    HMODULE hModAdvapi32 = DllManager::Instance().LoadDll("Advapi32.dll");
    if (NULL == hModAdvapi32) {
        return bDarkMode;
    }

    // Get registry API function addresses
    PFUNC_RegOpenKeyExW pfnRegOpenKeyExW = (PFUNC_RegOpenKeyExW)GetProcAddress(hModAdvapi32, "RegOpenKeyExW");
    PFUNC_RegQueryValueExW pfnRegQueryValueExW = (PFUNC_RegQueryValueExW)GetProcAddress(hModAdvapi32, "RegQueryValueExW");
    PFUNC_RegCloseKey pfnRegCloseKey = (PFUNC_RegCloseKey)GetProcAddress(hModAdvapi32, "RegCloseKey");

    if (NULL == pfnRegOpenKeyExW || NULL == pfnRegQueryValueExW || NULL == pfnRegCloseKey) {
        return bDarkMode;
    }

    HKEY hKey = NULL;
    LONG lResult = ERROR_SUCCESS;

    // Open the registry key
    lResult = pfnRegOpenKeyExW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        0,
        KEY_READ,
        &hKey
    );

    if (lResult != ERROR_SUCCESS) {
        if (hKey) {
            pfnRegCloseKey(hKey);
        }
        return bDarkMode;
    }

    DWORD dwType = REG_DWORD;
    DWORD value = ~0U;
    DWORD length = sizeof(value);

    // Read the registry value: 1 = light, 0 = dark
    lResult = pfnRegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, &dwType, (LPBYTE)&value, &length);
    if (lResult == ERROR_SUCCESS) {
        bDarkMode = (value == 0);
    }

    // Close the registry handle
    pfnRegCloseKey(hKey);
    return bDarkMode;
}

// Helper: convert width and height to a unique key (handling 0 meaning 256px)
static DWORD GetIconSizeKey(BYTE bWidth, BYTE bHeight)
{
    // High bits store width, low bits store height; 0 becomes 256
    UINT width = (bWidth == 0) ? 256 : bWidth;
    UINT height = (bHeight == 0) ? 256 : bHeight;
    return (width << 16) | height;
}

/** Finds the location of the icon resource of the specified size in the icon data
* @param [in] pIconData Start address of the ICO icon data (data of a *.ico file)
* @param [in] nDataSize Length of the icon data
* @param [in] targetWidth Width of the target icon
* @param [in] targetHeight Height of the target icon
* @param [out] outResSize Returns the length of the icon data
* @return Returns the start address of the icon resource data
*/
static const BYTE* ExtractIconResource(const BYTE* pIconData, DWORD nDataSize,
                                       int32_t targetWidth, int32_t targetHeight, DWORD& outResSize)
{
#pragma pack(push, 1)
    typedef struct
    {
        WORD idReserved;   // Reserved field, must be 0
        WORD idType;       // Resource type: 1=icon, 2=cursor
        WORD idCount;      // Number of icons/cursors
    } ICONDIR;

    typedef struct
    {
        BYTE bWidth;       // Icon width (0 means 256px)
        BYTE bHeight;      // Icon height (0 means 256px)
        BYTE bColorCount;  // Color count (0 means >=8bpp)
        BYTE bReserved;    // Reserved field, must be 0
        WORD wPlanes;      // Number of planes (always 1 for icons)
        WORD wBitCount;    // Bits per pixel
        DWORD dwBytesInRes;// Byte size of this icon resource
        DWORD dwImageOffset;// Offset of this icon resource in the file
    } ICONDIRENTRY;
#pragma pack(pop)

    outResSize = 0;
    if ((pIconData == nullptr) || (nDataSize == 0)) {
        return nullptr;
    }

    // Parse ICO file header
    const ICONDIR* pIconDir = (const ICONDIR*)pIconData;
    if ((pIconDir->idReserved != 0 || pIconDir->idType != 1 || pIconDir->idCount == 0)) {
        return nullptr;
    }

    // Traverse all icon entries and pre-filter: for icons of the same size, keep only the one with the highest bit depth (wBitCount)
    const ICONDIRENTRY* pFirstEntry = (const ICONDIRENTRY*)(pIconData + sizeof(ICONDIR));
    // Group with a map: key = width + height composite key, value = all icon entries of that size
    std::map<DWORD, std::vector<ICONDIRENTRY>> iconGroups;
    for (UINT i = 0; i < pIconDir->idCount; i++) {
        const ICONDIRENTRY* pEntry = &pFirstEntry[i];
        DWORD sizeKey = GetIconSizeKey(pEntry->bWidth, pEntry->bHeight);
        iconGroups[sizeKey].push_back(*pEntry);
    }
    // Traverse each group, keep the highest-bit-depth icon and drop the others; sort icons by size ascending
    std::vector<ICONDIRENTRY> allIconList;
    for (auto& group : iconGroups) {
        auto& entries = group.second;
        // Find the entry with the largest wBitCount in this group
        auto maxEntryIt = std::max_element(entries.begin(), entries.end(),
            [](const ICONDIRENTRY& a, const ICONDIRENTRY& b) {
                return a.wBitCount < b.wBitCount;
            });

        // Add the highest-bit-depth entry to the result
        if (maxEntryIt != entries.end()) {
            allIconList.push_back(*maxEntryIt);
        }
    }
    if (allIconList.empty()) {
        return nullptr;
    }

    // Select the best-matching icon
    ICONDIRENTRY bestEntry = allIconList.back(); // Default to the largest icon
    for (size_t nIndex = 0; nIndex < allIconList.size(); ++nIndex) {
        const ICONDIRENTRY& entry = allIconList[nIndex];
        int entryWidth = (entry.bWidth == 0) ? 256 : entry.bWidth;
        int entryHeight = (entry.bHeight == 0) ? 256 : entry.bHeight;
        bool isSizeQualified = (entryWidth >= targetWidth) && (entryHeight >= targetHeight);
        if (!isSizeQualified) {
            continue;
        }
        // Size qualifies
        if ((entryWidth == targetWidth) && (entryHeight == targetHeight)) {
            // Size matches exactly: select directly
            bestEntry = allIconList[nIndex];
        }
        else if (nIndex == 0) {
            // First qualifying icon: select directly
            bestEntry = allIconList[nIndex];
        }
        else {
            // Non-first qualifying icon: compare which is more suitable (less distortion when scaling)
            const ICONDIRENTRY& preEntry = allIconList[nIndex - 1];
            int preEntryWidth = (preEntry.bWidth == 0) ? 256 : preEntry.bWidth;
            int preEntryHeight = (preEntry.bHeight == 0) ? 256 : preEntry.bHeight;
            float wRatio = (float)(targetWidth - preEntryWidth) / (float)preEntryWidth;
            float hRatio = (float)(targetHeight - preEntryHeight) / (float)preEntryHeight;
            float preRatio = std::max(wRatio, hRatio);

            wRatio = (float)(entryWidth - targetWidth) / (float)entryWidth;
            hRatio = (float)(entryHeight - targetHeight) / (float)entryHeight;
            float curRatio = std::max(wRatio, hRatio);
            if (curRatio < preRatio) {
                bestEntry = allIconList[nIndex];            // Choose the larger size
            }
            else {
                const float minRatio = 0.20f; // Set minimum upscale ratio
                if (preRatio < minRatio) {
                    bestEntry = allIconList[nIndex - 1];    // Choose the smaller size
                }
                else {
                    bestEntry = allIconList[nIndex];        // Choose the larger size
                }
            }
        }
        break;
    }

    // Validate resource offset and size
    if ((bestEntry.dwImageOffset + bestEntry.dwBytesInRes) > nDataSize) {
        return nullptr;
    }
    // Output the result
    outResSize = bestEntry.dwBytesInRes;
    if (outResSize == 0) {
        return nullptr;
    }
    return pIconData + bestEntry.dwImageOffset;
}

/** Supports the ICO format
*/
static bool CreateIconsFromIcoData(const std::vector<uint8_t>& iconFileData, uint32_t uDpiScaleFactor,
                                   HICON* hSmallIcon, HICON* hBigIcon)
{
    if (iconFileData.empty()) {
        return false;
    }
    if ((hSmallIcon == nullptr) && (hBigIcon == nullptr)) {
        return false;
    }
    if (hSmallIcon != nullptr) {
        *hSmallIcon = nullptr;
    }
    if (hBigIcon != nullptr) {
        *hBigIcon = nullptr;
    }
    //Little Endian Only
    int16_t test = 1;
    bool bLittleEndianHost = (*((char*)&test) == 1);
    ASSERT_UNUSED_VARIABLE(bLittleEndianHost);

    bool bValidIcoFile = false;
    std::vector<uint8_t> fileData = iconFileData;
    fileData.resize(fileData.size() + 1024); // Pad with blanks
    typedef struct tagIconDir {
        uint16_t idReserved;
        uint16_t idType;
        uint16_t idCount;
    } ICONHEADER;
    typedef struct tagIconDirectoryEntry {
        uint8_t  bWidth;
        uint8_t  bHeight;
        uint8_t  bColorCount;
        uint8_t  bReserved;
        uint16_t  wPlanes;
        uint16_t  wBitCount;
        uint32_t dwBytesInRes;
        uint32_t dwImageOffset;
    } ICONDIRENTRY;

    ICONHEADER* icon_header = (ICONHEADER*)fileData.data();
    if ((icon_header->idReserved == 0) && (icon_header->idType == 1)) {
        bValidIcoFile = true;
        for (int32_t c = 0; c < icon_header->idCount; ++c) {
            size_t nDataOffset = sizeof(ICONHEADER) + sizeof(ICONDIRENTRY) * c;
            if (nDataOffset >= fileData.size()) {
                bValidIcoFile = false;
                break;
            }
            ICONDIRENTRY* pIconDir = (ICONDIRENTRY*)((uint8_t*)fileData.data() + nDataOffset);
            if (pIconDir->dwImageOffset >= iconFileData.size()) {
                bValidIcoFile = false;
                break;
            }
            else if ((pIconDir->dwImageOffset + pIconDir->dwBytesInRes) > iconFileData.size()) {
                bValidIcoFile = false;
                break;
            }
        }
    }
    //ASSERT(bValidIcoFile);
    if (!bValidIcoFile) {
        return false;
    }

    if (uDpiScaleFactor == 0) {
        uDpiScaleFactor = 100;
    }
    uint32_t uDpi = DpiManager::MulDiv(uDpiScaleFactor, 96u, 100u);
    struct TWinIconInfo
    {
        BOOL bLargeIcon;
        int32_t cxIcon;
        int32_t cyIcon;
    };
    std::vector<TWinIconInfo> iconInfos;

    // Large icon
    if (hBigIcon != nullptr) {
        int32_t cxBestIcon = GetSystemMetricsForDpiWrapper(SM_CXICON, uDpi);
        int32_t cyBestIcon = GetSystemMetricsForDpiWrapper(SM_CYICON, uDpi);
        iconInfos.push_back({ TRUE, cxBestIcon, cyBestIcon });
    }

    // Small icon
    if (hSmallIcon != nullptr) {
        int32_t cxBestIcon = GetSystemMetricsForDpiWrapper(SM_CXSMICON, uDpi);
        int32_t cyBestIcon = GetSystemMetricsForDpiWrapper(SM_CYSMICON, uDpi);
        iconInfos.push_back({ FALSE, cxBestIcon, cyBestIcon });
    }

    for (const TWinIconInfo& iconInfo : iconInfos) {
        DWORD nIconDataSize = 0;
        const BYTE* pIconData = ExtractIconResource((const BYTE*)fileData.data(), (DWORD)fileData.size(), iconInfo.cxIcon, iconInfo.cyIcon, nIconDataSize);
        if (pIconData == nullptr) {
            int32_t offset = ::LookupIconIdFromDirectoryEx((PBYTE)fileData.data(), TRUE, iconInfo.cxIcon, iconInfo.cyIcon, LR_DEFAULTCOLOR | LR_SHARED);
            if (offset > 0) {
                pIconData = (PBYTE)fileData.data() + offset;
                nIconDataSize = (DWORD)fileData.size() - (DWORD)offset;
            }
        }
        if (pIconData != nullptr) {
            HICON hIcon = ::CreateIconFromResourceEx((PBYTE)pIconData, nIconDataSize, TRUE, 0x00030000, iconInfo.cxIcon, iconInfo.cyIcon, LR_DEFAULTCOLOR | LR_SHARED);
            ASSERT(hIcon != nullptr);
            if (hIcon != nullptr) {
                if (iconInfo.bLargeIcon) {
                    // Large icon
                    ASSERT(hBigIcon != nullptr);
                    if (hBigIcon != nullptr) {
                        *hBigIcon = hIcon;
                    }
                }
                else {
                    // Small icon
                    ASSERT(hSmallIcon != nullptr);
                    if (hSmallIcon != nullptr) {
                        *hSmallIcon = hIcon;
                    }
                }
            }
        }
    }
    bool bRet = true;
    if (hSmallIcon != nullptr) {
        if (*hSmallIcon == nullptr) {
            bRet = false;
        }
    }
    if (hBigIcon != nullptr) {
        if (*hBigIcon == nullptr) {
            bRet = false;
        }
    }
    if (!bRet) {
        if (hSmallIcon != nullptr) {
            if (*hSmallIcon != nullptr) {
                ::DestroyIcon(*hSmallIcon);
            }
            *hSmallIcon = nullptr;
        }
        if (hBigIcon != nullptr) {
            if (*hBigIcon != nullptr) {
                ::DestroyIcon(*hBigIcon);
            }
            *hBigIcon = nullptr;
        }
    }
    return bRet;
}

/** Supports all image formats
*/
static bool CreateIconsFromImageData(const std::vector<uint8_t>& iconFileData,
                                     const FilePath& imageFilePath,
                                     uint32_t uDpiScaleFactor,                                     
                                     HICON* hSmallIcon, HICON* hBigIcon)
{
    if (iconFileData.empty()) {
        return false;
    }
    if ((hSmallIcon == nullptr) && (hBigIcon == nullptr)) {
        return false;
    }
    if (hSmallIcon != nullptr) {
        *hSmallIcon = nullptr;
    }
    if (hBigIcon != nullptr) {
        *hBigIcon = nullptr;
    }

    if (uDpiScaleFactor == 0) {
        uDpiScaleFactor = 100;
    }
    uint32_t uDpi = DpiManager::MulDiv(uDpiScaleFactor, 96u, 100u);
    struct TWinIconInfo
    {
        BOOL bLargeIcon;
        int32_t cxIcon;
        int32_t cyIcon;
    };
    std::vector<TWinIconInfo> iconInfos;

    // Large icon
    if (hBigIcon != nullptr) {
        int32_t cxBestIcon = GetSystemMetricsForDpiWrapper(SM_CXICON, uDpi);
        int32_t cyBestIcon = GetSystemMetricsForDpiWrapper(SM_CYICON, uDpi);
        iconInfos.push_back({ TRUE, cxBestIcon, cyBestIcon });
    }

    // Small icon
    if (hSmallIcon != nullptr) {
        int32_t cxBestIcon = GetSystemMetricsForDpiWrapper(SM_CXSMICON, uDpi);
        int32_t cyBestIcon = GetSystemMetricsForDpiWrapper(SM_CYSMICON, uDpi);
        iconInfos.push_back({ FALSE, cxBestIcon, cyBestIcon });
    }

    for (const TWinIconInfo& winIconInfo : iconInfos) {
        // Load from image data
        ImageDecoderFactory& imageDecoders = GlobalManager::Instance().ImageDecoders();
        float fImageSizeScale = uDpiScaleFactor / 100.0f;
        ImageDecodeParam decodeParam;
        decodeParam.m_imageFilePath = imageFilePath;
        decodeParam.m_fImageSizeScale = fImageSizeScale;
        decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>(iconFileData);
        decodeParam.m_rcMaxDestRectSize = UiSize(winIconInfo.cxIcon, winIconInfo.cyIcon);
        decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); // Image load limits (to prevent image decompression bombs)
        std::shared_ptr<IBitmap> pBitmap = imageDecoders.DecodeImageData(decodeParam);
        if (pBitmap == nullptr) {
            continue;
        }
        int32_t nWidth = (int32_t)pBitmap->GetWidth();
        int32_t nHeight = (int32_t)pBitmap->GetHeight();
        if ((nWidth < 1) || (nHeight < 1)) {
            continue;
        }

        const void* pPixelBits = pBitmap->GetPixelBits();
        ASSERT(pPixelBits != nullptr);
        if (pPixelBits == nullptr) {
            continue;
        }

        // Create the icon
        BITMAPINFO bmpInfo;
        memset(&bmpInfo, 0, sizeof(BITMAPINFO));
        bmpInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmpInfo.bmiHeader.biWidth = nWidth;
        bmpInfo.bmiHeader.biHeight = -nHeight; /* Top-down bitmap */
        bmpInfo.bmiHeader.biPlanes = 1;
        bmpInfo.bmiHeader.biBitCount = 32;
        bmpInfo.bmiHeader.biCompression = BI_RGB;

        HDC hdc = ::GetDC(NULL);
        void* pBits = NULL;
        HBITMAP hBitmap = ::CreateDIBSection(hdc, &bmpInfo, DIB_RGB_COLORS, &pBits, NULL, 0);
        if (hBitmap == nullptr) {
            ::ReleaseDC(NULL, hdc);
            continue;
        }
        memcpy(pBits, pPixelBits, nWidth * nHeight * 4);
        pPixelBits = nullptr;
        HBITMAP hMask = ::CreateBitmap(nWidth, nHeight, 1, 1, NULL);
        if (hMask == nullptr) {
            ::DeleteObject(hBitmap);
            ::ReleaseDC(NULL, hdc);
            continue;
        }

        HDC hdcMem = ::CreateCompatibleDC(hdc);
        HGDIOBJ oldBitmap = ::SelectObject(hdcMem, hMask);

        for (int y = 0; y < nHeight; y++) {
            for (int x = 0; x < nWidth; x++) {
                BYTE* pixel = (BYTE*)pBits + (y * nWidth + x) * 4;
                BYTE alpha = pixel[3];
                COLORREF maskColor = (alpha == 0) ? RGB(0, 0, 0) : RGB(255, 255, 255);
                ::SetPixel(hdcMem, x, y, maskColor);
            }
        }

        ICONINFO iconInfo;
        iconInfo.fIcon = TRUE;
        iconInfo.xHotspot = 0;
        iconInfo.yHotspot = 0;
        iconInfo.hbmMask = hMask;
        iconInfo.hbmColor = hBitmap;

        HICON hIcon = ::CreateIconIndirect(&iconInfo);
        ASSERT(hIcon != nullptr);
        if (hIcon != nullptr) {
            if (winIconInfo.bLargeIcon) {
                // Large icon
                ASSERT(hBigIcon != nullptr);
                if (hBigIcon != nullptr) {
                    *hBigIcon = hIcon;
                }
            }
            else {
                // Small icon
                ASSERT(hSmallIcon != nullptr);
                if (hSmallIcon != nullptr) {
                    *hSmallIcon = hIcon;
                }
            }
        }

        ::SelectObject(hdcMem, oldBitmap);
        ::DeleteDC(hdcMem);
        ::DeleteObject(hBitmap);
        ::DeleteObject(hMask);
        ::ReleaseDC(NULL, hdc);
    }

    bool bRet = true;
    if (hSmallIcon != nullptr) {
        if (*hSmallIcon == nullptr) {
            bRet = false;
        }
    }
    if (hBigIcon != nullptr) {
        if (*hBigIcon == nullptr) {
            bRet = false;
        }
    }
    if (!bRet) {
        if (hSmallIcon != nullptr) {
            if (*hSmallIcon != nullptr) {
                ::DestroyIcon(*hSmallIcon);
            }
            *hSmallIcon = nullptr;
        }
        if (hBigIcon != nullptr) {
            if (*hBigIcon != nullptr) {
                ::DestroyIcon(*hBigIcon);
            }
            *hBigIcon = nullptr;
        }
    }
    return bRet;
}

bool CreateIconsFromData(const std::vector<uint8_t>& iconFileData,
                         const std::string& imageFilePath,
                         uint32_t uDpiScaleFactor,
                         HICON* hSmallIcon, HICON* hBigIcon)
{
    if (CreateIconsFromIcoData(iconFileData, uDpiScaleFactor, hSmallIcon, hBigIcon)) {
        return true;
    }
    return CreateIconsFromImageData(iconFileData, FilePath(imageFilePath), uDpiScaleFactor, hSmallIcon, hBigIcon);
}

// Function to determine whether the OS is Windows 11
bool UiIsWindows11OrGreater()
{
    OSVERSIONINFOEXW osvi = { sizeof(osvi), 0, 0, 0, 0, {0}, 0, 0 };
    DWORDLONG const dwlConditionMask = VerSetConditionMask(
        VerSetConditionMask(
            VerSetConditionMask(
                0, VER_MAJORVERSION, VER_GREATER_EQUAL),
            VER_MINORVERSION, VER_GREATER_EQUAL),
        VER_BUILDNUMBER, VER_GREATER_EQUAL);

    osvi.dwMajorVersion = 10;
    osvi.dwMinorVersion = 0;
    osvi.dwBuildNumber = 22000; // Must distinguish by build number

    return ::VerifyVersionInfoW(&osvi, VER_MAJORVERSION | VER_MINORVERSION | VER_BUILDNUMBER, dwlConditionMask) != FALSE;
}

bool UiIsWindows7OrOlder()
{
    return ::IsWindows7OrGreater() && !::IsWindows8OrGreater();
}

// ===================== Compatibility: complete Win11 DWM definitions for the Win10 SDK =====================
// Minimum target SDK version: Windows 11 (21H2) -> 10.0.22000.0
// NTDDI_WIN10_CO corresponds to Windows 11 21H2 (Build 22000)
#ifndef NTDDI_WIN10_CO
    #define NTDDI_WIN10_CO 0x0A00000B
#endif

#if (WDK_NTDDI_VERSION < NTDDI_WIN10_CO)
    // DWM window corner preference enum
    typedef enum
    {
        DWMWCP_DEFAULT = 0,
        DWMWCP_DONOTROUND = 1,
        DWMWCP_ROUND = 2,
        DWMWCP_ROUNDSMALL = 3
    } DWM_WINDOW_CORNER_PREFERENCE;

    // Window corner preference attribute
    #define DWMWA_WINDOW_CORNER_PREFERENCE          33
    // Visible frame border thickness attribute
    #define DWMWA_VISIBLE_FRAME_BORDER_THICKNESS    37
#endif
// ==================================================================================

bool IsDwmCompositionEnabled()
{
    HMODULE hDwm = DllManager::Instance().LoadDll("dwmapi.dll");
    if (hDwm == nullptr) {
        return false;
    }
    BOOL bEnabled = FALSE;
    if (hDwm) {
        typedef HRESULT(WINAPI* LPDWMISCOMPOSITIONENABLED)(BOOL*);
        LPDWMISCOMPOSITIONENABLED pfn = (LPDWMISCOMPOSITIONENABLED)GetProcAddress(hDwm, "DwmIsCompositionEnabled");
        if (pfn) {
            pfn(&bEnabled);
        }
    }
    return (bEnabled == TRUE);
}

// Dynamically load and initialize DWM style (to support system window shadows)
bool ModifyDwmStyle(HWND hWnd, NativeWindowShadowType nativeShadowType)
{
    if (!::IsWindow(hWnd)) {
        return false;
    }
    HMODULE hDwm = DllManager::Instance().LoadDll("dwmapi.dll");
    if (hDwm == nullptr) {
        return false;
    }

    // Dynamic DWM API definitions
    typedef HRESULT(WINAPI* DWM_SET_WINDOW_ATTRIBUTE)(HWND, DWORD, LPCVOID, DWORD);
    typedef HRESULT(WINAPI* DWM_EXTEND_FRAME_INTO_CLIENT_AREA)(HWND, const MARGINS*);
    //typedef HRESULT(WINAPI* DWM_ENABLE_BLUR_BEHIND_WINDOW)(HWND, const DWM_BLURBEHIND*);

    DWM_SET_WINDOW_ATTRIBUTE DwmSetWindowAttribute = (DWM_SET_WINDOW_ATTRIBUTE)GetProcAddress(hDwm, "DwmSetWindowAttribute");
    DWM_EXTEND_FRAME_INTO_CLIENT_AREA DwmExtendFrameIntoClientArea = (DWM_EXTEND_FRAME_INTO_CLIENT_AREA)GetProcAddress(hDwm, "DwmExtendFrameIntoClientArea");
    //DWM_ENABLE_BLUR_BEHIND_WINDOW DwmEnableBlurBehindWindow = (DWM_ENABLE_BLUR_BEHIND_WINDOW)GetProcAddress(hDwm, "DwmEnableBlurBehindWindow");

    // Win11+: set rounded corners
    if (UiIsWindows11OrGreater() && DwmSetWindowAttribute) {
        DWORD corner = DWMWCP_DEFAULT;
        switch (nativeShadowType) {
        case NativeWindowShadowType::kShadowSystemDoNotRound:
            corner = DWMWCP_DONOTROUND;
            break;
        case NativeWindowShadowType::kShadowSystemRound:
            corner = DWMWCP_ROUND;
            break;
        case NativeWindowShadowType::kShadowSystemSmallRound:
            corner = DWMWCP_ROUNDSMALL;
            break;
        default:
            break;
        }
        HRESULT hr = DwmSetWindowAttribute(hWnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(DWORD));
        ASSERT_UNUSED_VARIABLE(SUCCEEDED(hr));
    }

    //// Enable blur behind (compatible with all versions)
    //if (DwmEnableBlurBehindWindow) {
    //    DWM_BLURBEHIND bb = { 0 };
    //    bb.dwFlags = DWM_BB_ENABLE;
    //    bb.fEnable = TRUE;
    //    DwmEnableBlurBehindWindow(hWnd, &bb);
    //}

    // Extend frame into the entire client area (compatible with all versions; this is a key function)
    HRESULT hr = E_FAIL;
    if (DwmExtendFrameIntoClientArea) {
        MARGINS margins = { -1, -1, -1, -1 };
        if (nativeShadowType == NativeWindowShadowType::kShadowSystemDisabled) {
            margins = { 0, 0, 0, 0 }; // Disable
        }        
        hr = DwmExtendFrameIntoClientArea(hWnd, &margins);
        ASSERT_UNUSED_VARIABLE(SUCCEEDED(hr));
    }
    return SUCCEEDED(hr);
}

bool GetDwmVisibleFrameBorderThickness(HWND hWnd, UINT& outThickness)
{
    // Initialize output value
    outThickness = 0;

    // Return immediately if handle is invalid
    if (!::IsWindow(hWnd)) {
        return false;
    }

    // Dynamically load dwmapi.dll (via DllManager, no duplicate loads)
    HMODULE hDwm = DllManager::Instance().LoadDll("dwmapi.dll");
    if (hDwm == nullptr) {
        return false;
    }

    // Get function address
    typedef HRESULT(WINAPI* DWM_GET_WINDOW_ATTRIBUTE)(HWND, DWORD, PVOID, DWORD);
    DWM_GET_WINDOW_ATTRIBUTE pDwmGetWindowAttribute = reinterpret_cast<DWM_GET_WINDOW_ATTRIBUTE>(::GetProcAddress(hDwm, "DwmGetWindowAttribute"));
    if (pDwmGetWindowAttribute == nullptr) {
        return false;
    }
    HRESULT hr = pDwmGetWindowAttribute(hWnd, DWMWA_VISIBLE_FRAME_BORDER_THICKNESS, &outThickness, sizeof(UINT));
    return SUCCEEDED(hr);
}

bool SetDwmEnableBlurBehindWindow(HWND hWnd, bool bEnable)
{
    // Return immediately if handle is invalid
    if (!::IsWindow(hWnd)) {
        return false;
    }

    // Dynamically load dwmapi.dll (via DllManager, no duplicate loads)
    HMODULE hDwm = DllManager::Instance().LoadDll("dwmapi.dll");
    if (hDwm == nullptr) {
        return false;
    }
    typedef HRESULT(WINAPI* DWM_ENABLE_BLUR_BEHIND_WINDOW)(HWND hWnd, const DWM_BLURBEHIND* pBlurBehind);
    DWM_ENABLE_BLUR_BEHIND_WINDOW pDwmEnableBlurBehindWindow = reinterpret_cast<DWM_ENABLE_BLUR_BEHIND_WINDOW>(::GetProcAddress(hDwm, "DwmEnableBlurBehindWindow"));
    if (pDwmEnableBlurBehindWindow == nullptr) {
        return false;
    }

    HRGN rgn = CreateRectRgn(-1, -1, 0, 0);
    DWM_BLURBEHIND bb;
    bb.dwFlags = (DWM_BB_ENABLE | DWM_BB_BLURREGION);
    bb.fEnable = bEnable ? TRUE : FALSE;
    bb.hRgnBlur = rgn;
    bb.fTransitionOnMaximized = FALSE;
    HRESULT hr = pDwmEnableBlurBehindWindow(hWnd, &bb);
    DeleteObject(rgn);
    return SUCCEEDED(hr);
}

bool IsTaskbarAutoHide()
{
    HMODULE hShell32 = DllManager::Instance().LoadDll("shell32.dll");
    if (!hShell32) {
        return false;
    }

    using FuncSHAppBarMessage = UINT(WINAPI*)(UINT, PAPPBARDATA);
    auto pSHAppBarMessage = (FuncSHAppBarMessage)GetProcAddress(hShell32, "SHAppBarMessage");
    if (!pSHAppBarMessage) {
        return false;
    }
    APPBARDATA abd{};
    abd.cbSize = sizeof(APPBARDATA);
    // Get taskbar state
    UINT state = pSHAppBarMessage(ABM_GETSTATE, &abd);
    // ABS_AUTOHIDE: auto-hide flag
    return (state & ABS_AUTOHIDE) != 0;
}

TaskbarPosition GetTaskbarPosition()
{
    HMODULE hShell32 = DllManager::Instance().LoadDll("shell32.dll");
    if (!hShell32) {
        return TASKBAR_BOTTOM;
    }

    using FuncSHAppBarMessage = UINT(WINAPI*)(UINT, PAPPBARDATA);
    FuncSHAppBarMessage pSHAppBarMessage = (FuncSHAppBarMessage)GetProcAddress(hShell32, "SHAppBarMessage");
    if (!pSHAppBarMessage) {
        return TASKBAR_BOTTOM;
    }

    // Call the API to get the taskbar position
    APPBARDATA abd{};
    abd.cbSize = sizeof(APPBARDATA);
    abd.uEdge = TASKBAR_BOTTOM;
    pSHAppBarMessage(ABM_GETTASKBARPOS, &abd);
    TaskbarPosition pos = TASKBAR_BOTTOM;
    switch (abd.uEdge)
    {
    case ABE_BOTTOM: pos = TASKBAR_BOTTOM; break;
    case ABE_LEFT:   pos = TASKBAR_LEFT;   break;
    case ABE_RIGHT:  pos = TASKBAR_RIGHT;  break;
    case ABE_TOP:    pos = TASKBAR_TOP;   break;
    default: break;
    }
    return pos;
}

} //namespace ui

#endif //DUI_BUILD_FOR_WIN
