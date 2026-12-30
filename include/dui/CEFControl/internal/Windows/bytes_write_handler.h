// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#ifndef CEF_TESTS_CEFCLIENT_BROWSER_BYTES_WRITE_HANDLER_H_
#define CEF_TESTS_CEFCLIENT_BROWSER_BYTES_WRITE_HANDLER_H_
#pragma once

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_CEF

#pragma warning (push)
#pragma warning (disable:4100)
#include "include/base/cef_lock.h"
#include "include/cef_stream.h"
#pragma warning (pop)

namespace client {

/** In-memory write stream handler (corresponding to the CefWriteHandler interface)
*   Stores written data in an automatically growable memory buffer. Commonly used to
*   capture web page content into memory (for example, CEF zip compression, web page snapshots, etc.).
*/
class BytesWriteHandler : public CefWriteHandler {
 public:
  /** Constructor
  * @param [in] grow Number of bytes by which the buffer grows each time (also the initial capacity)
  */
  explicit BytesWriteHandler(size_t grow);
  ~BytesWriteHandler() override;

  /** Writes data to the buffer (automatically grows when space is insufficient)
  * @param [in] ptr Data to write
  * @param [in] size Size of a single data block in bytes
  * @param [in] n Number of data blocks
  * @return Returns the number of data blocks actually written; returns 0 on failure
  */
  size_t Write(const void* ptr, size_t size, size_t n) override;

  /** Moves the current read/write position
  * @param [in] offset Offset relative to whence
  * @param [in] whence Base position (SEEK_CUR/SEEK_END/SEEK_SET)
  * @return Returns 0 on success, -1 on failure
  */
  int Seek(int64_t offset, int whence) override;

  /** Gets the current read/write position
  * @return Returns the byte offset of the current read/write position
  */
  int64_t Tell() override;

  /** Flushes the buffer (memory streams need no flushing and return 0 directly)
  * @return Returns 0
  */
  int Flush() override;
  bool MayBlock() override { return false; }

  /** Gets the start address of the memory buffer
  * @return Returns the memory buffer pointer (ownership is not transferred)
  */
  void* GetData() { return data_; }

  /** Gets the length of data currently written
  * @return Returns the number of bytes written
  */
  int64_t GetDataSize() { return offset_; }

 private:
  /** Expands the buffer capacity
  * @param [in] size Minimum number of bytes to add this time
  * @return Returns the expanded capacity; returns 0 on failure
  */
  size_t Grow(size_t size);

  size_t grow_;
  void* data_;
  int64_t datasize_;
  int64_t offset_;

  base::Lock lock_;

  // Macro implementations for CEF reference counting and copy control
  IMPLEMENT_REFCOUNTING(BytesWriteHandler);
  DISALLOW_COPY_AND_ASSIGN(BytesWriteHandler);
};

}  // namespace client

#endif //DUI_BUILD_FOR_CEF

#endif  // CEF_TESTS_CEFCLIENT_BROWSER_BYTES_WRITE_HANDLER_H_
