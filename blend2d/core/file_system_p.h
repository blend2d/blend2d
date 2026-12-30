// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FILE_SYSTEM_P_H_INCLUDED
#define BLEND2D_CORE_FILE_SYSTEM_P_H_INCLUDED

#include <blend2d/core/api_internal_p.h>
#if !defined(BL_BUILD_NO_FILESYSTEM)

#include <blend2d/core/file_system.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

//! Internal read-only file mapping used to load fonts and other resources. Uses `mmap()` and `munmap()` on POSIX
//! and the file mapping API on Windows. Public functions such as \ref bl_file_system_read_file() can use it
//! to back their output buffers.
class BLFileMapping {
public:
  BL_NONCOPYABLE(BLFileMapping)

  void* _data = nullptr;
  size_t _size = 0;

#if defined(_WIN32)
  HANDLE _file_mapping_handle = INVALID_HANDLE_VALUE;
#endif

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLFileMapping() noexcept {}

  BL_INLINE BLFileMapping(BLFileMapping&& other) noexcept {
    void* data = other._data;
    size_t size = other._size;

    other._data = nullptr;
    other._size = 0;

    _data = data;
    _size = size;

#if defined(_WIN32)
    HANDLE file_mapping_handle = other._file_mapping_handle;
    other._file_mapping_handle = INVALID_HANDLE_VALUE;
    _file_mapping_handle = file_mapping_handle;
#endif
  }

  BL_INLINE ~BLFileMapping() noexcept { unmap(); }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE BLFileMapping& operator=(BLFileMapping&& other) noexcept {
    void* data = other._data;
    size_t size = other._size;

    other._data = nullptr;
    other._size = 0;

#if defined(_WIN32)
    HANDLE file_mapping_handle = other._file_mapping_handle;
    other._file_mapping_handle = INVALID_HANDLE_VALUE;
#endif

    unmap();

    _data = data;
    _size = size;
#if defined(_WIN32)
    _file_mapping_handle = file_mapping_handle;
#endif

    return *this;
  }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns whether the mapping is empty.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return _size == 0; }

  //! Returns a `T*` pointing to the read-only mapped data.
  template<typename T = void>
  [[nodiscard]] BL_INLINE_NODEBUG T* data() noexcept { return static_cast<T*>(_data); }

  //! Returns a `const T*` pointing to the read-only mapped data.
  template<typename T = void>
  [[nodiscard]] BL_INLINE_NODEBUG const T* data() const noexcept { return static_cast<const T*>(_data); }

  //! Returns the size of the mapped data in bytes.
  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return _size; }

#if defined(_WIN32)
  //! Returns a Windows-specific HANDLE of the mapped object.
  [[nodiscard]] BL_INLINE_NODEBUG HANDLE file_mapping_handle() const noexcept { return _file_mapping_handle; }
#endif

  //! \}

  //! \name Map & Unmap
  //! \{

  //! Maps the first `size` bytes of the open `file` as read-only. The caller retains ownership of `file`.
  //!
  //! On success, the new mapping replaces any existing mapping. `flags` is currently unused.
  BLResult map(BLFile& file, size_t size, uint32_t flags = 0) noexcept;

  //! Releases the current mapping, if any.
  BLResult unmap() noexcept;

  //! \}
};

//! \}
//! \endcond

#endif // !BL_BUILD_NO_FILESYSTEM
#endif // BLEND2D_CORE_FILE_SYSTEM_P_H_INCLUDED
