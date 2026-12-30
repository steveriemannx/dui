// Copyright (c) 2015 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#ifndef CEF_TESTS_CEFCLIENT_BROWSER_UTIL_WIN_H_
#define CEF_TESTS_CEFCLIENT_BROWSER_UTIL_WIN_H_
#pragma once

#include "dui/dui_defs.h"

#ifdef DUI_BUILD_FOR_CEF

#include <string>

#pragma warning (push)
#pragma warning (disable:4100)
#include "include/internal/cef_types_wrappers.h"
#pragma warning (pop)

namespace client {

// Get the current time (unit: microseconds)
uint64_t GetTimeNow();

/** Set the user data pointer of a window
* @param [in] hWnd Window handle
* @param [in] ptr User data pointer to set
*/
void SetUserDataPtr(HWND hWnd, void* ptr);

/** Get the user data pointer of a window
* @param [in] hWnd Window handle
* @return Returns the user data pointer of the window
*/
template <typename T>
T GetUserDataPtr(HWND hWnd) {
  return reinterpret_cast<T>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
}

/** Set the window procedure function pointer of a window
* @param [in] hWnd Window handle
* @param [in] wndProc New window procedure function
* @return Returns the previous window procedure function
*/
WNDPROC SetWndProcPtr(HWND hWnd, WNDPROC wndProc);

/** Get a resource string
* @param [in] id ID of the string resource
* @return Returns the resource string
*/
std::string GetResourceString(UINT id);

/** Build CEF mouse event modifier flags from the wParam of a mouse message
* @param [in] wparam wParam parameter of the mouse message (combination of MK_XXX flags)
* @return Returns the combination of EVENTFLAG_XXX modifier flags
*/
int GetCefMouseModifiers(WPARAM wparam);

/** Build CEF keyboard event modifier flags from the wParam and lParam of a keyboard message
* @param [in] wparam wParam parameter of the keyboard message (virtual key code)
* @param [in] lparam lParam parameter of the keyboard message
* @return Returns the combination of EVENTFLAG_XXX modifier flags
*/
int GetCefKeyboardModifiers(WPARAM wparam, LPARAM lparam);

/** Determine whether the specified key is currently pressed
* @param [in] wparam Virtual key code
* @return Returns true if the key is pressed
*/
bool IsKeyDown(WPARAM wparam);

/** Get the device scale factor (for example, 200% display scaling returns 2.0)
* @return Returns the device scale factor
*/
float GetDeviceScaleFactor();

}  // namespace client

#endif //DUI_BUILD_FOR_CEF

#endif  // UI_CEF_CONTROL_UTIL_WIN_H_
