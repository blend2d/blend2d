// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FILE_SYSTEM_H_INCLUDED
#define BLEND2D_CORE_FILE_SYSTEM_H_INCLUDED

#include <blend2d/core/api.h>
#if !defined(BL_BUILD_NO_FILESYSTEM)

#include <blend2d/core/array.h>
#include <blend2d/core/span.h>

//! \addtogroup bl_filesystem
//! \{

//! \name BLFile API Constants
//! \{

//! File open flags, see \ref BLFile::open().
//!
//! On Windows, the read, write, and delete access flags also enable the corresponding sharing options by default.
//! The exclusive flags suppress those sharing options.
BL_DEFINE_ENUM(BLFileOpenFlags) {
  //! No flags.
  BL_FILE_OPEN_NO_FLAGS = 0u,

  //! Opens the file for reading.
  //!
  //! The following system flags are used when opening the file:
  //!   - `O_RDONLY` (POSIX)
  //!   - `GENERIC_READ` (Windows)
  BL_FILE_OPEN_READ = 0x00000001u,

  //! Opens the file for writing.
  //!
  //! The following system flags are used when opening the file:
  //!   - `O_WRONLY` (POSIX)
  //!   - `GENERIC_WRITE` (Windows)
  BL_FILE_OPEN_WRITE = 0x00000002u,

  //! Opens the file for reading and writing.
  //!
  //! The following system flags are used when opening the file:
  //!   - `O_RDWR` (POSIX)
  //!   - `GENERIC_READ | GENERIC_WRITE` (Windows)
  BL_FILE_OPEN_RW = 0x00000003u,

  //! Creates the file if it does not exist, or opens the existing file.
  //!
  //! Uses `O_CREAT` on POSIX and `OPEN_ALWAYS` on Windows. On Windows, combining this flag with
  //! \ref BL_FILE_OPEN_TRUNCATE uses `CREATE_ALWAYS`. Exclusive creation takes precedence.
  BL_FILE_OPEN_CREATE = 0x00000004u,

  //! Opens the file for deleting or renaming (Windows).
  //!
  //! Adds `DELETE` to the requested Windows access mask.
  BL_FILE_OPEN_DELETE = 0x00000008u,

  //! Truncates the file.
  //!
  //! Uses `O_TRUNC` on POSIX. On Windows, uses `TRUNCATE_EXISTING` for truncation alone and `CREATE_ALWAYS`
  //! when combined with ordinary creation. Exclusive creation takes precedence on Windows.
  BL_FILE_OPEN_TRUNCATE = 0x00000010u,

  //! Disables read sharing by omitting `FILE_SHARE_READ` (Windows).
  BL_FILE_OPEN_READ_EXCLUSIVE = 0x10000000u,

  //! Disables write sharing by omitting `FILE_SHARE_WRITE` (Windows).
  BL_FILE_OPEN_WRITE_EXCLUSIVE = 0x20000000u,

  //! Disables both read and write sharing (Windows).
  //!
  //! This is a combination of both `BL_FILE_OPEN_READ_EXCLUSIVE` and `BL_FILE_OPEN_WRITE_EXCLUSIVE`.
  BL_FILE_OPEN_RW_EXCLUSIVE = 0x30000000u,

  //! Creates a new file, failing if the file already exists.
  //!
  //! The following system flags are used when opening the file:
  //!   - `O_CREAT | O_EXCL` (POSIX)
  //!   - `CREATE_NEW` (Windows)
  BL_FILE_OPEN_CREATE_EXCLUSIVE = 0x40000000u,

  //! Disables delete sharing by omitting `FILE_SHARE_DELETE` (Windows).
  BL_FILE_OPEN_DELETE_EXCLUSIVE = 0x80000000u

  BL_FORCE_ENUM_UINT32(BL_FILE_OPEN)
};

//! File seek mode, see \ref BLFile::seek().
//!
//! \note Seek constants should be compatible with constants used by both POSIX
//! and Windows API.
BL_DEFINE_ENUM(BLFileSeekType) {
  //! Seek from the beginning of the file (SEEK_SET).
  BL_FILE_SEEK_SET = 0,
  //! Seek from the current position (SEEK_CUR).
  BL_FILE_SEEK_CUR = 1,
  //! Seek from the end of the file (SEEK_END).
  BL_FILE_SEEK_END = 2,

  //! Sentinel one past the last valid seek origin.
  BL_FILE_SEEK_MAX_VALUE = 3

  BL_FORCE_ENUM_UINT32(BL_FILE_SEEK)
};

//! File read flags used by `BLFileSystem::read_file()` and \ref bl_file_system_read_file().
BL_DEFINE_ENUM(BLFileReadFlags) {
  //! No flags.
  BL_FILE_READ_NO_FLAGS = 0u,

  //! Attempts to read the file by memory mapping it.
  //!
  //! On success, the destination array uses the read-only mapping as its backing buffer.
  BL_FILE_READ_MMAP_ENABLED = 0x00000001u,

  //! Uses a regular read when the selected size is below the mapping threshold.
  //!
  //! The threshold is currently 16 KiB. It applies to the number of bytes selected after applying `max_size`.
  BL_FILE_READ_MMAP_AVOID_SMALL = 0x00000002u,

  //! Returns the error if an attempted mapping fails. By default, the reader retries with a regular read.
  BL_FILE_READ_MMAP_NO_FALLBACK = 0x00000008u

  BL_FORCE_ENUM_UINT32(BL_FILE_READ)
};

//! File permission flags, used by \ref BLFileInfo.
//!
//! Windows queries can set \ref BL_FILE_PERMISSION_WINDOWS_READ_ONLY. POSIX queries report read, write,
//! execute, set-user-ID, and set-group-ID permission bits.
BL_DEFINE_ENUM(BLFilePermissions) {
  //! No permissions.
  BL_FILE_PERMISSION_NONE = 0u,
  //! File owner has read permission (compatible with 0400 octal notation).
  BL_FILE_PERMISSION_OWNER_R = 0x00000100u,
  //! File owner has write permission (compatible with 0200 octal notation).
  BL_FILE_PERMISSION_OWNER_W = 0x00000080u,
  //! File owner has execute permission (compatible with 0100 octal notation).
  BL_FILE_PERMISSION_OWNER_X = 0x00000040u,
  //! A combination of \ref BL_FILE_PERMISSION_OWNER_R, \ref BL_FILE_PERMISSION_OWNER_W, and \ref BL_FILE_PERMISSION_OWNER_X.
  BL_FILE_PERMISSION_OWNER_MASK = 0x000001C0u,

  //! The file's group has read permission (compatible with 040 octal notation).
  BL_FILE_PERMISSION_GROUP_R = 0x00000020u,
  //! The file's group has write permission (compatible with 020 octal notation).
  BL_FILE_PERMISSION_GROUP_W = 0x00000010u,
  //! The file's group has execute permission (compatible with 010 octal notation).
  BL_FILE_PERMISSION_GROUP_X = 0x00000008u,
  //! A combination of \ref BL_FILE_PERMISSION_GROUP_R, \ref BL_FILE_PERMISSION_GROUP_W, and \ref BL_FILE_PERMISSION_GROUP_X.
  BL_FILE_PERMISSION_GROUP_MASK = 0x00000038u,

  //! Other users have read permission (compatible with 04 octal notation).
  BL_FILE_PERMISSION_OTHER_R = 0x00000004u,
  //! Other users have write permission (compatible with 02 octal notation).
  BL_FILE_PERMISSION_OTHER_W = 0x00000002u,
  //! Other users have execute permission (compatible with 01 octal notation).
  BL_FILE_PERMISSION_OTHER_X = 0x00000001u,
  //! A combination of \ref BL_FILE_PERMISSION_OTHER_R, \ref BL_FILE_PERMISSION_OTHER_W, and \ref BL_FILE_PERMISSION_OTHER_X.
  BL_FILE_PERMISSION_OTHER_MASK = 0x00000007u,

  //! Sets the effective user ID to the file owner's user ID on execution (compatible with 04000 octal notation).
  BL_FILE_PERMISSION_SUID = 0x00000800u,
  //! Sets the effective group ID to the file's group ID on execution (compatible with 02000 octal notation).
  BL_FILE_PERMISSION_SGID = 0x00000400u,

  //! Mask for the POSIX permission bits.
  BL_FILE_PERMISSION_POSIX_MASK = 0x00000FFFu,

  //! File is read-only (Windows).
  BL_FILE_PERMISSION_WINDOWS_READ_ONLY = 0x00010000u

  BL_FORCE_ENUM_UINT32(BL_FILE_PERMISSION)
};

//! File information flags, used by \ref BLFileInfo.
BL_DEFINE_ENUM(BLFileInfoFlags) {
  //! No file-info flags.
  BL_FILE_INFO_NO_FLAGS = 0u,
  //! A flag specifying that this is a regular file.
  BL_FILE_INFO_REGULAR = 0x00010000u,
  //! A flag specifying that this is a directory.
  BL_FILE_INFO_DIRECTORY = 0x00020000u,
  //! A flag for symbolic links. Windows sets it for entries with the reparse-point attribute. POSIX path and
  //! directory-entry metadata queries follow symbolic links and report the target's type.
  BL_FILE_INFO_SYMLINK = 0x00040000u,

  //! A flag describing a character device.
  BL_FILE_INFO_CHAR_DEVICE = 0x00100000u,
  //! A flag describing a block device.
  BL_FILE_INFO_BLOCK_DEVICE = 0x00200000u,
  //! A flag describing a FIFO (named pipe).
  BL_FILE_INFO_FIFO = 0x00400000u,
  //! A flag describing a socket.
  BL_FILE_INFO_SOCKET = 0x00800000u,

  //! A flag describing a hidden file (Windows only).
  BL_FILE_INFO_HIDDEN = 0x01000000u,
  //! A flag for executable files, currently unset by file information queries. On POSIX, the available mode
  //! bits are \ref BL_FILE_PERMISSION_OWNER_X, \ref BL_FILE_PERMISSION_GROUP_X, and \ref BL_FILE_PERMISSION_OTHER_X.
  BL_FILE_INFO_EXECUTABLE = 0x02000000u,
  //! A flag describing an archive (Windows only).
  BL_FILE_INFO_ARCHIVE = 0x04000000u,
  //! A flag describing a system file (Windows only).
  BL_FILE_INFO_SYSTEM = 0x08000000u,

  //! File information is valid (the request succeeded).
  BL_FILE_INFO_VALID = 0x80000000u

  BL_FORCE_ENUM_UINT32(BL_FILE_INFO)
};

//! \}

//! \name BLFile C API Structs
//!
//! \{

//! A thin abstraction over a native OS file IO [C API].
struct BLFileCore {
  //! A file handle - either a file descriptor used by POSIX or file handle used by Windows. On both platforms the
  //! handle is always `intptr_t` to make FFI easier (it's basically the size of a pointer / machine register).
  //!
  //! \note A handle of value `-1` is considered invalid and/or uninitialized. This value also matches Windows API
  //! `INVALID_HANDLE_VALUE`, which is also defined to be -1.
  intptr_t handle;
};

//! A thin abstraction over a native OS directory iteration [C API].
struct BLDirectoryIteratorCore {
  //! A directory iterator handle.
  void* handle;
};

//! \}

//! \name BLFileInfo Struct
//!
//! \{

//! File information.
struct BLFileInfo {
  //! \name Members
  //! \{

  uint64_t size;
  //! Last modification time in microseconds since the Unix epoch, with platform-dependent precision.
  int64_t modified_time;
  BLFilePermissions permissions;
  BLFileInfoFlags flags;
  uint32_t uid;
  uint32_t gid;
  uint32_t reserved[4];

  //! \}

#ifdef __cplusplus

  //! \name Accessors
  //! \{

  //! Returns whether any bits in the requested `permission` mask are set.
  BL_INLINE_NODEBUG bool has_permissions(BLFilePermissions permission) const noexcept { return (permissions & permission) != 0; }

  //! Returns whether any bits in the requested `flag` mask are set.
  BL_INLINE_NODEBUG bool has_flag(BLFileInfoFlags flag) const noexcept { return (flags & flag) != 0; }

  BL_INLINE_NODEBUG bool has_owner_r() const noexcept { return has_permissions(BL_FILE_PERMISSION_OWNER_R); }
  BL_INLINE_NODEBUG bool has_owner_w() const noexcept { return has_permissions(BL_FILE_PERMISSION_OWNER_W); }
  BL_INLINE_NODEBUG bool has_owner_x() const noexcept { return has_permissions(BL_FILE_PERMISSION_OWNER_X); }

  BL_INLINE_NODEBUG bool has_group_r() const noexcept { return has_permissions(BL_FILE_PERMISSION_GROUP_R); }
  BL_INLINE_NODEBUG bool has_group_w() const noexcept { return has_permissions(BL_FILE_PERMISSION_GROUP_W); }
  BL_INLINE_NODEBUG bool has_group_x() const noexcept { return has_permissions(BL_FILE_PERMISSION_GROUP_X); }

  BL_INLINE_NODEBUG bool has_other_r() const noexcept { return has_permissions(BL_FILE_PERMISSION_OTHER_R); }
  BL_INLINE_NODEBUG bool has_other_w() const noexcept { return has_permissions(BL_FILE_PERMISSION_OTHER_W); }
  BL_INLINE_NODEBUG bool has_other_x() const noexcept { return has_permissions(BL_FILE_PERMISSION_OTHER_X); }

  BL_INLINE_NODEBUG bool has_suid() const noexcept { return has_permissions(BL_FILE_PERMISSION_SUID); }
  BL_INLINE_NODEBUG bool has_sgid() const noexcept { return has_permissions(BL_FILE_PERMISSION_SGID); }

  BL_INLINE_NODEBUG bool is_windows_read_only() const noexcept { return has_permissions(BL_FILE_PERMISSION_WINDOWS_READ_ONLY); }

  BL_INLINE_NODEBUG bool is_regular() const noexcept { return has_flag(BL_FILE_INFO_REGULAR); }
  BL_INLINE_NODEBUG bool is_directory() const noexcept { return has_flag(BL_FILE_INFO_DIRECTORY); }
  BL_INLINE_NODEBUG bool is_symlink() const noexcept { return has_flag(BL_FILE_INFO_SYMLINK); }

  BL_INLINE_NODEBUG bool is_char_device() const noexcept { return has_flag(BL_FILE_INFO_CHAR_DEVICE); }
  BL_INLINE_NODEBUG bool is_block_device() const noexcept { return has_flag(BL_FILE_INFO_BLOCK_DEVICE); }
  BL_INLINE_NODEBUG bool is_fifo() const noexcept { return has_flag(BL_FILE_INFO_FIFO); }
  BL_INLINE_NODEBUG bool is_socket() const noexcept { return has_flag(BL_FILE_INFO_SOCKET); }

  BL_INLINE_NODEBUG bool is_hidden() const noexcept { return has_flag(BL_FILE_INFO_HIDDEN); }
  BL_INLINE_NODEBUG bool is_executable() const noexcept { return has_flag(BL_FILE_INFO_EXECUTABLE); }
  BL_INLINE_NODEBUG bool is_archive() const noexcept { return has_flag(BL_FILE_INFO_ARCHIVE); }
  BL_INLINE_NODEBUG bool is_system() const noexcept { return has_flag(BL_FILE_INFO_SYSTEM); }

  BL_INLINE_NODEBUG bool is_valid() const noexcept { return has_flag(BL_FILE_INFO_VALID); }

  //! \}

#endif
};

//! \}

//! \}

//! \addtogroup bl_c_api
//! \{

BL_EXTERN_C_BEGIN

//! \name BLFile C API Functions
//!
//! File read/write functionality is provided by \ref BLFileCore in C API and wrapped by \ref BLFile in C++ API.
//!
//! \{

BL_API BLResult BL_CDECL bl_file_init(BLFileCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_reset(BLFileCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_open(BLFileCore* self, const char* file_name, BLFileOpenFlags open_flags) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_close(BLFileCore* self) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_file_is_open(const BLFileCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_seek(BLFileCore* self, int64_t offset, BLFileSeekType seek_type, int64_t* position_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_read(BLFileCore* self, void* buffer, size_t n, size_t* bytes_read_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_write(BLFileCore* self, const void* buffer, size_t n, size_t* bytes_written_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_truncate(BLFileCore* self, int64_t max_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_get_info(BLFileCore* self, BLFileInfo* info_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_get_size(BLFileCore* self, uint64_t* file_size_out) BL_NOEXCEPT_C;

//! \}

//! \name BLDirectoryIterator C API Functions
//!
//! Directory iteration is provided by \ref BLDirectoryIteratorCore in C API and wrapped by \ref BLDirectoryIterator in C++ API.
//!
//! \{

BL_API BLResult BL_CDECL bl_directory_iterator_init(BLDirectoryIteratorCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_directory_iterator_reset(BLDirectoryIteratorCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_directory_iterator_open(BLDirectoryIteratorCore* self, const char* dir_path) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_directory_iterator_close(BLDirectoryIteratorCore* self) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_directory_iterator_is_open(const BLDirectoryIteratorCore* self) BL_NOEXCEPT_C;
//! Returns the next entry's borrowed basename in `name_out`. Pass null for `info_out` to skip metadata.
//! See \ref BLDirectoryIterator for the iteration and encoding rules.
BL_API BLResult BL_CDECL bl_directory_iterator_next(BLDirectoryIteratorCore* self, BLStringView* name_out, BLFileInfo* info_out) BL_NOEXCEPT_C;

//! \}

//! \name BLFileSystem C API Functions
//!
//! \{

BL_API BLResult BL_CDECL bl_file_system_get_file_info(const char* file_name, BLFileInfo* info_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_system_read_file(const char* file_name, BLArrayCore* dst, size_t max_size, BLFileReadFlags read_flags) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_file_system_write_file(const char* file_name, const void* data, size_t size, size_t* bytes_written_out) BL_NOEXCEPT_C;

//! \}

BL_EXTERN_C_END

//! \}

//! \addtogroup bl_filesystem
//! \{

#ifdef __cplusplus
//! \name BLFile C++ API
//! \{

//! A thin wrapper around native file I/O [C++ API].
//!
//! The file handle is an `intptr_t` that holds a POSIX file descriptor or a Windows file handle.
//!
//! On Windows, \ref open() accepts paths encoded as WTF-8, which can represent unpaired surrogates in Windows
//! file names.
//!
//! On non-Windows platforms, Blend2D passes path bytes through to the operating system. Their encoding depends
//! on the platform and file system.
class BLFile final : public BLFileCore {
public:
  // Prevent copy-constructor and copy-assignment.
  BL_INLINE_NODEBUG BLFile(const BLFile& other) noexcept = delete;
  BL_INLINE_NODEBUG BLFile& operator=(const BLFile& other) noexcept = delete;

  //! \name Construction & Destruction
  //! \{

  //! Creates a closed file instance.
  //!
  //! The handle of a closed file is `-1`.
  BL_INLINE_NODEBUG BLFile() noexcept
    : BLFileCore{-1} {}

  //! Transfers the native handle from `other` to this instance and leaves `other` closed.
  BL_INLINE_NODEBUG BLFile(BLFile&& other) noexcept {
    intptr_t h = other.handle;
    other.handle = -1;
    handle = h;
  }

  //! Takes ownership of an existing native `handle`, either a POSIX file descriptor or a Windows `HANDLE`.
  BL_INLINE_NODEBUG explicit BLFile(intptr_t handle) noexcept
    : BLFileCore { handle } {}

  BL_INLINE_NODEBUG BLFile& operator=(BLFile&& other) noexcept {
    intptr_t h = other.handle;
    other.handle = -1;

    this->close();
    this->handle = h;

    return *this;
  }

  //! Destroys this instance and closes its native handle if open.
  BL_INLINE_NODEBUG ~BLFile() noexcept { bl_file_reset(this); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void swap(BLFile& other) noexcept { bl::Internal::swap(this->handle, other.handle); }

  //! \}

  //! \name Interface
  //! \{

  //! Tests whether the file is open.
  BL_INLINE_NODEBUG bool is_open() const noexcept { return handle != -1; }

  //! Attempts to open a file specified by `file_name` with the given `open_flags`.
  //!
  //! Specify read, write, or read-write access. Creation and truncation flags require write access. On success,
  //! replaces any previously open handle. On failure, preserves the existing handle.
  //!
  //! \note `O_CLOEXEC` is always used when it's available when opening a file on POSIX platforms.
  BL_INLINE_NODEBUG BLResult open(const char* file_name, BLFileOpenFlags open_flags) noexcept {
    return bl_file_open(this, file_name, open_flags);
  }

  //! Closes the file (if open) and sets the file handle to -1.
  BL_INLINE_NODEBUG BLResult close() noexcept {
    return bl_file_close(this);
  }

  //! Sets the file position to `offset` bytes relative to the origin selected by `seek_type`.
  BL_INLINE_NODEBUG BLResult seek(int64_t offset, BLFileSeekType seek_type) noexcept {
    int64_t position_out;
    return bl_file_seek(this, offset, seek_type, &position_out);
  }

  //! Sets the file position to `offset` bytes relative to the origin selected by `seek_type`.
  //!
  //! Writes the resulting absolute byte position to `position_out` on success and `-1` on failure.
  BL_INLINE_NODEBUG BLResult seek(int64_t offset, BLFileSeekType seek_type, int64_t* position_out) noexcept {
    return bl_file_seek(this, offset, seek_type, position_out);
  }

  //! Reads up to `n` bytes from the file into `buffer`. Reaching end of file can produce a successful short read.
  //!
  //! Writes the actual byte count to `bytes_read_out`, including when an error follows partial progress.
  BL_INLINE_NODEBUG BLResult read(void* buffer, size_t n, size_t* bytes_read_out) noexcept {
    return bl_file_read(this, buffer, n, bytes_read_out);
  }

  //! Attempts to write `n` bytes from `buffer` to the file.
  //!
  //! Writes the actual byte count to `bytes_written_out`, including when an error follows partial progress.
  BL_INLINE_NODEBUG BLResult write(const void* buffer, size_t n, size_t* bytes_written_out) noexcept {
    return bl_file_write(this, buffer, n, bytes_written_out);
  }

  //! Truncates the file to at most `max_size` bytes without changing the file position.
  //!
  //! Does nothing if the file size is already less than or equal to `max_size`. Concurrent changes to the file
  //! size must be externally synchronized.
  BL_INLINE_NODEBUG BLResult truncate(int64_t max_size) noexcept {
    return bl_file_truncate(this, max_size);
  }

  //! Stores information about the open file in `info_out`.
  BL_INLINE_NODEBUG BLResult get_info(BLFileInfo* info_out) noexcept {
    return bl_file_get_info(this, info_out);
  }

  //! Stores the size of the open file in bytes in `size_out`.
  //!
  //! Uses `GetFileSizeEx()` on Windows and `fstat()` on POSIX.
  BL_INLINE_NODEBUG BLResult get_size(uint64_t* size_out) noexcept {
    return bl_file_get_size(this, size_out);
  }

  //! \}
};

//! Iterates over directory entries and optionally queries their file information.
//!
//! This example prints each entry and propagates errors encountered during iteration.
//!
//! ```
//! BLResult print_directory_entries(const char* path) {
//!   BLDirectoryIterator it;
//!   BL_PROPAGATE(it.open(path));
//!
//!   BLStringView entry_name;
//!   BLFileInfo entry_info;
//!   BLResult result;
//!   while ((result = it.next(&entry_name, &entry_info)) == BL_SUCCESS) {
//!     printf("Entry '%.*s': IsFile(%s) IsDirectory(%s)\n",
//!       int(entry_name.size()), entry_name.data(),
//!       entry_info.is_regular() ? "true" : "false",
//!       entry_info.is_directory() ? "true" : "false"
//!     );
//!   }
//!   return result == BL_ERROR_NO_MORE_FILES ? BL_SUCCESS : result;
//! }
//! ```
//!
//! Start with `open()`, which returns `BL_SUCCESS` when the directory opens. Each call to `next()` returns
//! `BL_SUCCESS` for one entry, `BL_ERROR_NO_MORE_FILES` at the end of iteration, or another error on failure.
//!
//! On Windows, `open()` accepts WTF-8 paths, including names with unpaired surrogates. `next()` converts entry
//! names from UTF-16 to UTF-8 in strict mode and can fail on an unpaired surrogate.
//!
//! On non-Windows platforms, Blend2D passes paths and entry names through as bytes. Their encoding depends on
//! the platform and file system.
class BLDirectoryIterator : public BLDirectoryIteratorCore {
public:
  // Prevent copy-constructor and copy-assignment.
  BL_INLINE_NODEBUG BLDirectoryIterator(const BLDirectoryIterator& other) noexcept = delete;
  BL_INLINE_NODEBUG BLDirectoryIterator& operator=(const BLDirectoryIterator& other) noexcept = delete;

  //! Creates an empty directory iterator instance.
  BL_INLINE_NODEBUG BLDirectoryIterator() noexcept
    : BLDirectoryIteratorCore{nullptr} {}

  //! Transfers the iterator handle from `other` to this instance and leaves `other` closed.
  BL_INLINE_NODEBUG BLDirectoryIterator(BLDirectoryIterator&& other) noexcept {
    void* h = other.handle;
    other.handle = nullptr;
    handle = h;
  }

  //! Destroys the directory iterator and all resources associated with it.
  BL_INLINE_NODEBUG ~BLDirectoryIterator() noexcept {
    bl_directory_iterator_reset(this);
  }

  //! Closes the current directory and releases its resources. The iterator can then open another directory.
  BL_INLINE_NODEBUG BLResult reset() noexcept {
    return bl_directory_iterator_reset(this);
  }

  //! Tests whether the directory iterator is open.
  BL_INLINE_NODEBUG bool is_open() const noexcept { return handle != nullptr; }

  //! Opens a directory for iteration. On success, replaces any previously open directory. On failure,
  //! preserves the current directory.
  BL_INLINE_NODEBUG BLResult open(const char* dir_path) noexcept {
    return bl_directory_iterator_open(this, dir_path);
  }

  //! Closes the current directory if one is open.
  BL_INLINE_NODEBUG BLResult close() noexcept {
    return bl_directory_iterator_close(this);
  }

  //! Advances to the next entry, skipping `.` and `..`, and writes its basename to `name_out` on success.
  //!
  //! The view borrows the iterator's storage. Copy the name before advancing, reopening, or closing the iterator.
  //! Returns \ref BL_ERROR_NO_MORE_FILES at the end of iteration, or another error on failure.
  BL_INLINE_NODEBUG BLResult next(BLStringView* name_out) noexcept {
    return bl_directory_iterator_next(this, name_out, nullptr);
  }

  //! Advances to the next entry and also writes its metadata to `info_out` when requested.
  //!
  //! Like the name-only overload, this skips `.` and `..` and returns a borrowed basename. Pass null for
  //! `info_out` to skip metadata. On POSIX, the metadata lookup follows symbolic links and can fail after
  //! `name_out` is populated, for example when the entry is a dangling symlink.
  //! Returns \ref BL_ERROR_NO_MORE_FILES at the end of iteration, or another error on failure.
  BL_INLINE_NODEBUG BLResult next(BLStringView* name_out, BLFileInfo* info_out) noexcept {
    return bl_directory_iterator_next(this, name_out, info_out);
  }
};

//! File-system utilities.
namespace BLFileSystem {

//! Reads a file and replaces the contents of `dst`.
//!
//! A nonzero `max_size` limits how many bytes are read or mapped. Use \ref BLFileReadFlags to control whether
//! to try memory mapping. The previous contents of `dst` are cleared before opening the file.
static BL_INLINE_NODEBUG BLResult read_file(const char* file_name, BLArray<uint8_t>& dst, size_t max_size = 0, BLFileReadFlags read_flags = BL_FILE_READ_NO_FLAGS) noexcept {
  return bl_file_system_read_file(file_name, &dst, max_size, read_flags);
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, const void* data, size_t size) noexcept {
  size_t bytes_written_out;
  return bl_file_system_write_file(file_name, data, size, &bytes_written_out);
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, const void* data, size_t size, size_t* bytes_written_out) noexcept {
  return bl_file_system_write_file(file_name, data, size, bytes_written_out);
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, BLSpanConvertible<const uint8_t> auto&& data) noexcept {
  return write_file(file_name, data.data(), data.size());
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, BLSpanConvertible<const uint8_t> auto&& data, size_t* bytes_written_out) noexcept {
  return write_file(file_name, data.data(), data.size(), bytes_written_out);
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, const BLArray<uint8_t>& array) noexcept {
  return write_file(file_name, array.data(), array.size());
}

static BL_INLINE_NODEBUG BLResult write_file(const char* file_name, const BLArray<uint8_t>& array, size_t* bytes_written_out) noexcept {
  return write_file(file_name, array.data(), array.size(), bytes_written_out);
}

static BL_INLINE_NODEBUG BLResult get_file_info(const char* file_name, BLFileInfo* info_out) noexcept {
  return bl_file_system_get_file_info(file_name, info_out);
}

} // {BLFileSystem}

//! \}
#endif

//! \}

#endif // !BL_BUILD_NO_FILESYSTEM
#endif // BLEND2D_CORE_FILE_SYSTEM_H_INCLUDED
