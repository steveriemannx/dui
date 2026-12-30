// Copyright 2016 The Chromium Embedded Framework Authors. Portions copyright
// 2013 The Chromium Authors. All rights reserved. Use of this source code is
// governed by a BSD-style license that can be found in the LICENSE file.

#ifndef CEF_TESTS_CEFCLIENT_BROWSER_OSR_IME_HANDLER_WIN_H_
#define CEF_TESTS_CEFCLIENT_BROWSER_OSR_IME_HANDLER_WIN_H_
#pragma once

#include "dui/dui_defs.h"

#ifdef DUI_BUILD_FOR_CEF

#include <vector>

#pragma warning(push)
#pragma warning(disable: 4100)
#include "include/internal/cef_types_wrappers.h"
#pragma warning(pop)

namespace client {

// Handles Input Method Editor (IME) related logic for the native parent window hosting an off-screen rendered browser.
// This object is accessed only on the CEF UI thread.
class OsrImeHandlerWin {
 public:
  /** Constructor
  * @param [in] hwnd Native window handle hosting the off-screen browser
  */
  explicit OsrImeHandlerWin(HWND hwnd);
  virtual ~OsrImeHandlerWin();

  // Get whether currently in an IME composition state
  bool is_composing() const { return is_composing_; }

  // Retrieve the current input language from Windows and update the internal state
  void SetInputLanguage();

  // Create the IME caret window on demand
  void CreateImeWindow();

  // Destroy the IME caret window
  void DestroyImeWindow();

  // Clean up all resources associated with this IMM32 manager object and reset the composition state
  void CleanupComposition();

  // Reset the composition state and cancel any ongoing composition
  void ResetComposition();

  /** Get the result of the current composition operation (if a composition operation exists)
  * @param [in] lparam The lParam associated with the IME message
  * @param [out] result Returns the text of the composition result
  * @return Returns true on success, otherwise returns false
  */
  bool GetResult(LPARAM lparam, CefString& result);

  /** Get the state of the current composition operation
  * Includes the composition text, underline information and the selected range within the composition text.
  * Note: IMM32 does not support character-level selection.
  * @param [in] lparam The lParam associated with the IME message
  * @param [out] composition_text Returns the composition text
  * @param [out] underlines Returns the underline information of the composition text
  * @param [out] composition_start Returns the start position of the composition text
  * @return Returns true on success, otherwise returns false
  */
  bool GetComposition(LPARAM lparam,
                      CefString& composition_text,
                      std::vector<CefCompositionUnderline>& underlines,
                      int& composition_start);

  // Enable the IME associated with the specified window
  virtual void EnableIME();

  // Disable the IME associated with the specified window
  virtual void DisableIME();

  // Cancel the ongoing composition operation of the IME
  virtual void CancelIME();

  /** Update the IME caret position of the specified window
  * @param [in] index The caret index within the composition text
  */
  void UpdateCaretPosition(uint32_t index);

  /** Update the range of the composition text
  * selection_range is the range of characters that are selected;
  * character_bounds is the bounds of each character in view device coordinates.
  * @param [in] selection_range The selected character range
  * @param [in] character_bounds The bounding rectangle of each character
  */
  void ChangeCompositionRange(const CefRange& selection_range,
                              const std::vector<CefRect>& character_bounds);

  // Update the position of the IME window
  void MoveImeWindow();

  //Get the associated window
  HWND GetHandlerHWND() const { return hwnd_; }

 private:
  /** Get composition information
  * @param [in] imm_context Input method context
  * @param [in] lparam The lParam associated with the IME message
  * @param [out] composition_text Returns the composition text
  * @param [out] underlines Returns the underline information of the composition text
  * @param [out] composition_start Returns the start position of the composition text
  */
  void GetCompositionInfo(HIMC imm_context,
                          LPARAM lparam,
                          CefString& composition_text,
                          std::vector<CefCompositionUnderline>& underlines,
                          int& composition_start);

  /** Get a string from the Input Method Manager (IMM)
  * @param [in] imm_context Input method context
  * @param [in] lparam The lParam associated with the IME message
  * @param [in] type The type of string to retrieve
  * @param [out] result Returns the retrieved string
  * @return Returns true on success, otherwise returns false
  */
  bool GetString(HIMC imm_context, WPARAM lparam, int type, CefString& result);

  // Whether currently in an IME composition state
  bool is_composing_ = false;

  // Character range of the current composition text and its bounding rectangles
  std::vector<CefRect> composition_bounds_;

  // Current input language ID retrieved from Windows
  // Used for language-dependent operations of the input method
  LANGID input_language_id_;

  // Whether the current input context has created a system caret (used to position the IME candidate window)
  bool system_caret_ = false;

  // Input caret rectangle received from the renderer process
  CefRect ime_rect_;

  // Current caret index within the composition text
  uint32_t cursor_index_;

  // Value range of the composition text (used to determine the offset within the composition bounds)
  CefRange composition_range_;

  // Window handle associated with this object
  HWND hwnd_;
};

}  // namespace client

#endif //DUI_BUILD_FOR_CEF

#endif  // CEF_TESTS_CEFCLIENT_BROWSER_OSR_IME_HANDLER_WIN_H_
