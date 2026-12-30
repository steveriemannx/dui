// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#ifndef CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_EVENTS_H_
#define CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_EVENTS_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_CEF

#pragma warning (push)
#pragma warning (disable:4100)
    #include "include/cef_render_handler.h"
#pragma warning (pop)

namespace client {

/** Drag event handler interface for off-screen rendering mode
*   Forwards system drag-and-drop events to the CEF browser so that the browser can handle drag-and-drop logic within the web page.
*/
class OsrDragEvents {
 public:
  /** Drag enters the browser area
  * @param [in] drag_data The dragged data
  * @param [in] ev Mouse event (coordinates are in view coordinates)
  * @param [in] effect Allowed drag operation type
  * @return Returns the drag operation type actually performed
  */
  virtual CefBrowserHost::DragOperationsMask OnDragEnter(
      CefRefPtr<CefDragData> drag_data,
      CefMouseEvent ev,
      CefBrowserHost::DragOperationsMask effect) = 0;

  /** Drag moves within the browser area
  * @param [in] ev Mouse event (coordinates are in view coordinates)
  * @param [in] effect Allowed drag operation type
  * @return Returns the drag operation type actually performed
  */
  virtual CefBrowserHost::DragOperationsMask OnDragOver(
      CefMouseEvent ev,
      CefBrowserHost::DragOperationsMask effect) = 0;

  /** Drag leaves the browser area
  */
  virtual void OnDragLeave() = 0;

  /** Drop the dragged data within the browser area
  * @param [in] ev Mouse event (coordinates are in view coordinates)
  * @param [in] effect Allowed drag operation type
  * @return Returns the drag operation type actually performed
  */
  virtual CefBrowserHost::DragOperationsMask OnDrop(
      CefMouseEvent ev,
      CefBrowserHost::DragOperationsMask effect) = 0;

 protected:
  virtual ~OsrDragEvents() = default;
};

}  // namespace client

#endif //DUI_BUILD_FOR_CEF
#endif  // CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_EVENTS_H_
