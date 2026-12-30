// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#ifndef CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_WIN_H_
#define CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_WIN_H_
#pragma once

// When generating the project with CMake, if a supported Visual Studio version is used,
// the value of CEF_USE_ATL is defined automatically. Pass -DUSE_ATL=OFF on the CMake
// command line to disable ATL. To enable ATL support manually, uncomment the line below.
// #define CEF_USE_ATL 1
#include "dui/dui_defs.h"

#ifdef DUI_BUILD_FOR_CEF

#include <memory>
#include <objidl.h>
#include <stdio.h>

#include "dui/CEFControl/internal/osr_dragdrop_events.h"

namespace client {

// Macro: generates the standard QueryInterface implementation for the specified interface (supports querying IUnknown and the specified interface)
#define DEFAULT_QUERY_INTERFACE(__Class)                                     \
  HRESULT __stdcall QueryInterface(const IID& iid, void** object) override { \
    *object = nullptr;                                                       \
    if (IsEqualIID(iid, IID_IUnknown)) {                                     \
      IUnknown* obj = this;                                                  \
      *object = obj;                                                         \
    } else if (IsEqualIID(iid, IID_##__Class)) {                             \
      __Class* obj = this;                                                   \
      *object = obj;                                                         \
    } else {                                                                 \
      return E_NOINTERFACE;                                                  \
    }                                                                        \
    AddRef();                                                                \
    return S_OK;                                                             \
  }

// Macro: standard reference-counting implementation (AddRef/Release and the ref_count_ member variable)
#define IUNKNOWN_IMPLEMENTATION        \
  ULONG __stdcall AddRef() override {  \
    return ++ref_count_;               \
  }                                    \
  ULONG __stdcall Release() override { \
    if (--ref_count_ == 0) {           \
      delete this;                     \
      return 0U;                       \
    }                                  \
    return ref_count_;                 \
  }                                    \
                                       \
 protected:                            \
  ULONG ref_count_ = 0;

/** Off-screen rendering drop target implementation (corresponds to the IDropTarget interface)
*/
class DropTargetWin : public IDropTarget {
 public:
  // IDropTarget interface implementation:
  virtual HRESULT __stdcall DragEnter(IDataObject* data_object,
                                      DWORD key_state,
                                      POINTL cursor_position,
                                      DWORD* effect) override;

  virtual HRESULT __stdcall DragOver(DWORD key_state,
                                     POINTL cursor_position,
                                     DWORD* effect) override;

  virtual HRESULT __stdcall DragLeave() override;

  virtual HRESULT __stdcall Drop(IDataObject* data_object,
                                 DWORD key_state,
                                 POINTL cursor_position,
                                 DWORD* effect) override;

  // Managed with shared_ptr instead of ComPtr
  DEFAULT_QUERY_INTERFACE(IDropTarget)
  virtual ULONG __stdcall AddRef() override { return 1; }
  virtual ULONG __stdcall Release() override { return 1; }

 public:
  /** Gets the associated window handle
  * @return Returns the window handle
  */
  HWND GetHWND() { return hWnd_; };

  /** Constructor
  * @param [in] hWnd Target window handle
  * @param [in] browser_handler Drag event handler interface
  */
  DropTargetWin(HWND hWnd, OsrDragEvents* browser_handler)
      : hWnd_(hWnd), browser_handler_(browser_handler){ }
  virtual ~DropTargetWin() = default;

private:
    DropTargetWin() = delete;

 private:
  HWND hWnd_ = nullptr;
  OsrDragEvents *browser_handler_ = nullptr;
};
using DropTargetHandle = std::shared_ptr<client::DropTargetWin>;

/** Starts a drag-and-drop operation (called by StartDragging in off-screen rendering mode)
* @param [in] drag_data Data being dragged
* @param [in] allowed_ops Allowed drag operation types
* @param [in] x X coordinate of the drag start point (view coordinates)
* @param [in] y Y coordinate of the drag start point (view coordinates)
* @return Returns the drag operation type actually used
*/
CefBrowserHost::DragOperationsMask OsrStartDragging(CefRefPtr<CefDragData> drag_data,
                                                    CefRenderHandler::DragOperationsMask allowed_ops,
                                                    int x, int y);

/** Drag source implementation (corresponds to the IDropSource interface)
*/
class DropSourceWin : public IDropSource {
 public:
  /** Creates a drag source object
  * @return Returns the newly created drag source object
  */
  static DropSourceWin* Create();

  // IDropSource interface implementation:
  HRESULT __stdcall GiveFeedback(DWORD dwEffect) override;

  /** Queries whether to continue or cancel the drag
  * @param [in] fEscapePressed Whether the Esc key is pressed
  * @param [in] grfKeyState Current mouse button state
  * @return S_OK to continue dragging; DRAGDROP_S_DROP to perform a drop;
  *         DRAGDROP_S_CANCEL to cancel the drag
  */
  HRESULT __stdcall QueryContinueDrag(BOOL fEscapePressed,
                                      DWORD grfKeyState) override;

  DEFAULT_QUERY_INTERFACE(IDropSource)
  IUNKNOWN_IMPLEMENTATION

 protected:
  explicit DropSourceWin() : ref_count_(0) {}
  virtual ~DropSourceWin() = default;
};

/** FORMATETC enumerator implementation (corresponds to the IEnumFORMATETC interface)
*/
class DragEnumFormatEtc : public IEnumFORMATETC {
 public:
  /** Creates a FORMATETC enumerator
  * @param [in] cfmt Number of FORMATETC entries
  * @param [in] afmt FORMATETC array
  * @param [out] ppEnumFormatEtc Returns the created enumerator interface
  * @return S_OK on success, otherwise an error code
  */
  static HRESULT CreateEnumFormatEtc(UINT cfmt,
                                     FORMATETC* afmt,
                                     IEnumFORMATETC** ppEnumFormatEtc);

  //
  // Member functions of the IEnumFORMATETC interface
  //
  HRESULT __stdcall Next(ULONG celt,
                         FORMATETC* pFormatEtc,
                         ULONG* pceltFetched) override;
  HRESULT __stdcall Skip(ULONG celt) override;
  HRESULT __stdcall Reset() override;
  HRESULT __stdcall Clone(IEnumFORMATETC** ppEnumFormatEtc) override;

  //
  // Constructor / destructor
  //
  DragEnumFormatEtc(FORMATETC* pFormatEtc, int nNumFormats);
  virtual ~DragEnumFormatEtc();

  /** Deep-copies a FORMATETC structure (the caller must release the resources of the destination structure)
  * @param [out] dest Destination structure
  * @param [in] source Source structure
  */
  static void DeepCopyFormatEtc(FORMATETC* dest, FORMATETC* source);

  DEFAULT_QUERY_INTERFACE(IEnumFORMATETC)
  IUNKNOWN_IMPLEMENTATION

 private:
  // Data members: m_nIndex is the current enumeration index; m_nNumFormats is the number of FORMATETC entries; m_pFormatEtc is the FORMATETC array
  ULONG m_nIndex;                             // current enumerator index
  ULONG m_nNumFormats;                        // number of FORMATETC members
  std::unique_ptr<FORMATETC[]> m_pFormatEtc;  // array of FORMATETC objects
};

/** Drag data implementation (corresponds to the IDataObject interface)
*/
class DataObjectWin : public IDataObject {
 public:
  /** Creates a drag data object
  * @param [in] fmtetc FORMATETC array
  * @param [in] stgmed STGMEDIUM array
  * @param [in] count Number of FORMATETC entries
  * @return Returns the newly created drag data object, or nullptr on failure
  */
  static DataObjectWin* Create(FORMATETC* fmtetc, STGMEDIUM* stgmed, int count);

  // Member functions of the IDataObject interface
  HRESULT __stdcall GetDataHere(FORMATETC* pFormatEtc,
                                STGMEDIUM* pmedium) override;
  HRESULT __stdcall QueryGetData(FORMATETC* pFormatEtc) override;
  HRESULT __stdcall GetCanonicalFormatEtc(FORMATETC* pFormatEct,
                                          FORMATETC* pFormatEtcOut) override;
  HRESULT __stdcall SetData(FORMATETC* pFormatEtc,
                            STGMEDIUM* pMedium,
                            BOOL fRelease) override;
  HRESULT __stdcall DAdvise(FORMATETC* pFormatEtc,
                            DWORD advf,
                            IAdviseSink*,
                            DWORD*) override;
  HRESULT __stdcall DUnadvise(DWORD dwConnection) override;
  HRESULT __stdcall EnumDAdvise(IEnumSTATDATA** ppEnumAdvise) override;

  HRESULT __stdcall EnumFormatEtc(DWORD dwDirection,
                                  IEnumFORMATETC** ppEnumFormatEtc) override;
  HRESULT __stdcall GetData(FORMATETC* pFormatEtc, STGMEDIUM* pMedium) override;

  DEFAULT_QUERY_INTERFACE(IDataObject)
  IUNKNOWN_IMPLEMENTATION

 protected:
  int m_nNumFormats;
  std::unique_ptr<FORMATETC[]> m_pFormatEtc;
  std::unique_ptr<STGMEDIUM[]> m_pStgMedium;

  /** Duplicates a global memory handle (avoids sharing the same memory block when returning data)
  * @param [in] hMem Global memory handle to duplicate
  * @return Returns the duplicated global memory handle, or nullptr on failure
  */
  static HGLOBAL DupGlobalMem(HGLOBAL hMem);

  /** Looks up the index of the specified format in the internal array
  * @param [in] pFormatEtc Format to look up
  * @return Returns the matching index, or -1 if not found
  */
  int LookupFormatEtc(FORMATETC* pFormatEtc);

  /** Constructor (protected; use Create to create objects)
  * @param [in] fmtetc FORMATETC array
  * @param [in] stgmed STGMEDIUM array
  * @param [in] count Number of FORMATETC entries
  */
  explicit DataObjectWin(FORMATETC* fmtetc, STGMEDIUM* stgmed, int count);
  virtual ~DataObjectWin();
};

}  // namespace client

#endif //DUI_BUILD_FOR_CEF

#endif  // CEF_TESTS_CEFCLIENT_BROWSER_OSR_DRAGDROP_WIN_H_
