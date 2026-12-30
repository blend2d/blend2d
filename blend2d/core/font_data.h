// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_DATA_H_INCLUDED
#define BLEND2D_CORE_FONT_DATA_H_INCLUDED

#include <blend2d/core/array.h>
#include <blend2d/core/file_system.h>
#include <blend2d/core/font_defs.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/string.h>

//! \addtogroup bl_text
//! \{

//! \name BLFontData - Constants
//! \{

//! Flags used by \ref BLFontData (or \ref BLFontDataCore).
BL_DEFINE_ENUM(BLFontDataFlags) {
  //! No flags.
  BL_FONT_DATA_NO_FLAGS = 0u,
  //! The font data represents a font collection.
  BL_FONT_DATA_FLAG_COLLECTION = 0x00000001u

  BL_FORCE_ENUM_UINT32(BL_FONT_DATA_FLAG)
};

//! \}

//! \name BLFontData - Structs
//! \{

//! A read-only view of a font table or subtable.
struct BLFontTable {
  //! \name Members
  //! \{

  //! Pointer to the first byte of the table data.
  const uint8_t* data;
  //! Size of `data` in bytes.
  size_t size;

  //! \}

#ifdef __cplusplus
  //! \name Common Functionality
  //! \{

  //! Returns `true` if `size` is nonzero.
  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return size != 0; }

  //! Returns `true` if `size` is zero.
  BL_INLINE_NODEBUG bool is_empty() const noexcept { return !size; }

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLFontTable{}; }

  BL_INLINE_NODEBUG void reset(const uint8_t* data_, size_t size_) noexcept {
    data = data_;
    size = size_;
  }

  //! \}

  //! \name Accessors
  //! \{

  template<typename T>
  BL_INLINE_NODEBUG const T* data_as() const noexcept { return reinterpret_cast<const T*>(data); }

  //! \}
#endif
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLFontData - C API
//! \{

//! Font data [C API].
struct BLFontDataCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT_VIRT(BLFontData, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_FONT_DATA,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

//! \cond INTERNAL
//! Font data [C API Virtual Function Table].
struct BLFontDataVirt BL_INHERITS_FROM(BLObjectVirt) {
  BL_DEFINE_VIRT_BASE

  BLResult (BL_CDECL* get_table_tags)(const BLFontDataCore* self, uint32_t face_index, BLArrayCore* out) BL_NOEXCEPT_C;
  size_t (BL_CDECL* get_tables)(const BLFontDataCore* self, uint32_t face_index, BLFontTable* dst, const BLTag* tags, size_t n) BL_NOEXCEPT_C;
};

//! Font data [C API Impl].
struct BLFontDataImpl {
  //! Type of the face that would be created with this font data.
  uint8_t face_type;

  //! Number of font faces stored in this font data instance.
  uint32_t face_count;
  //! Font data flags.
  uint32_t flags;
};
//! \endcond

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_font_data_init(BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_init_move(BLFontDataCore* self, BLFontDataCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_init_weak(BLFontDataCore* self, const BLFontDataCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_destroy(BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_reset(BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_assign_move(BLFontDataCore* self, BLFontDataCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_assign_weak(BLFontDataCore* self, const BLFontDataCore* other) BL_NOEXCEPT_C;

#if !defined(BL_BUILD_NO_FILESYSTEM)
BL_API BLResult BL_CDECL bl_font_data_create_from_file(BLFontDataCore* self, const char* file_name, BLFileReadFlags read_flags) BL_NOEXCEPT_C;
#endif // !BL_BUILD_NO_FILESYSTEM

BL_API BLResult BL_CDECL bl_font_data_create_from_data_array(BLFontDataCore* self, const BLArrayCore* data_array) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_create_from_data(BLFontDataCore* self, const void* data, size_t data_size, BLDestroyExternalDataFunc destroy_func, void* user_data) BL_NOEXCEPT_C;

BL_API bool BL_CDECL bl_font_data_equals(const BLFontDataCore* a, const BLFontDataCore* b) BL_NOEXCEPT_C;
BL_API uint32_t BL_CDECL bl_font_data_get_face_count(const BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLFontFaceType BL_CDECL bl_font_data_get_face_type(const BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLFontDataFlags BL_CDECL bl_font_data_get_flags(const BLFontDataCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_data_get_table_tags(const BLFontDataCore* self, uint32_t face_index, BLArrayCore* dst) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_data_get_tables(const BLFontDataCore* self, uint32_t face_index, BLFontTable* dst, const BLTag* tags, size_t count) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_text
//! \{

//! \name BLFontData - C++ API
//! \{

#ifdef __cplusplus

//! Font data [C++ API].
class BLFontData final : public BLFontDataCore {
public:
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLFontData() noexcept {
    bl_font_data_init(this);
  }

  BL_INLINE_NODEBUG BLFontData(BLFontData&& other) noexcept {
    bl_font_data_init_move(this, &other);
  }

  BL_INLINE_NODEBUG BLFontData(const BLFontData& other) noexcept {
    bl_font_data_init_weak(this, &other);
  }

  BL_INLINE_NODEBUG ~BLFontData() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_font_data_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return is_valid(); }

  BL_INLINE_NODEBUG BLFontData& operator=(BLFontData&& other) noexcept { bl_font_data_assign_move(this, &other); return *this; }
  BL_INLINE_NODEBUG BLFontData& operator=(const BLFontData& other) noexcept { bl_font_data_assign_weak(this, &other); return *this; }

  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLFontData& other) const noexcept { return  equals(other); }
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLFontData& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_font_data_reset(this); }
  BL_INLINE_NODEBUG void swap(BLFontData& other) noexcept { _d.swap(other._d); }

  BL_INLINE_NODEBUG BLResult assign(BLFontData&& other) noexcept { return bl_font_data_assign_move(this, &other); }
  BL_INLINE_NODEBUG BLResult assign(const BLFontData& other) noexcept { return bl_font_data_assign_weak(this, &other); }

  //! Returns `true` if the font data contains at least one face.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_valid() const noexcept { return _impl()->face_count != 0; }

  //! Tests whether the font data is empty, which is the same as `!is_valid()`.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_empty() const noexcept { return !is_valid(); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLFontData& other) const noexcept { return bl_font_data_equals(this, &other); }

  //! \}

  //! \name Create Functionality
  //! \{

#if !defined(BL_BUILD_NO_FILESYSTEM)
  //! Creates a \ref BLFontData from a file specified by the given `file_name`.
  //!
  //! Pass \ref BLFileReadFlags in `read_flags` to control how the file is read. For example, combine
  //! \ref BL_FILE_READ_MMAP_ENABLED and \ref BL_FILE_READ_MMAP_AVOID_SMALL to attempt memory mapping for
  //! files at or above the implementation-defined size threshold. Smaller files use ordinary reads. A failed
  //! mapping falls back to reading the already-open file unless \ref BL_FILE_READ_MMAP_NO_FALLBACK is set.
  BL_INLINE_NODEBUG BLResult create_from_file(const char* file_name, BLFileReadFlags read_flags = BL_FILE_READ_NO_FLAGS) noexcept {
    return bl_font_data_create_from_file(this, file_name, read_flags);
  }
#endif // !BL_BUILD_NO_FILESYSTEM

  //! Creates a \ref BLFontData from the bytes in `data`.
  //!
  //! On success, the font data retains a copy of the array handle, so the caller may destroy its own handle
  //! after the call.
  //!
  //! The retained array is internal. Use \ref get_table() or \ref get_tables() to access the individual font
  //! tables through the same API regardless of how the font data is stored.
  BL_INLINE_NODEBUG BLResult create_from_data(const BLArray<uint8_t>& data) noexcept {
    return bl_font_data_create_from_data_array(this, &data);
  }

  //! Creates a \ref BLFontData using `data_size` bytes directly from `data`.
  //!
  //! On success, keep the bytes readable and unchanged until the last reference to the font data is released,
  //! including references held by font faces. At that point the optional `destroy_func` receives an internal
  //! implementation pointer, the external data pointer, and `user_data`. For example, a static byte array
  //! can use a null callback.
  BL_INLINE_NODEBUG BLResult create_from_data(
    const void* data, size_t data_size,
    BLDestroyExternalDataFunc destroy_func = nullptr, void* user_data = nullptr
  ) noexcept {
    return bl_font_data_create_from_data(this, data, data_size, destroy_func, user_data);
  }

  //! Creates a \ref BLFontData using the bytes in `data` directly.
  //!
  //! The same lifetime and optional destroy callback rules apply as for the pointer and size overload.
  BL_INLINE_NODEBUG BLResult create_from_data(
    BLSpanConvertible<const uint8_t> auto&& data,
    BLDestroyExternalDataFunc destroy_func = nullptr, void* user_data = nullptr
  ) noexcept
    requires (!std::same_as<std::remove_cvref_t<decltype(data)>, BLArray<uint8_t>>)
  {
    return bl_font_data_create_from_data(this, data.data(), data.size(), destroy_func, user_data);
  }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns \ref BL_FONT_FACE_TYPE_NONE for empty data, or the type that \ref BLFontFace::create_from_data()
  //! uses for successfully created faces from this data.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLFontFaceType face_type() const noexcept { return BLFontFaceType(_impl()->face_type); }

  //! Returns zero for empty data, one for a single font, or the number of faces in the collection.
  //!
  //! Use \ref is_collection() to identify a collection, which may contain just one face.
  [[nodiscard]]
  BL_INLINE_NODEBUG uint32_t face_count() const noexcept { return _impl()->face_count; }

  //! Returns font data flags.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLFontDataFlags flags() const noexcept { return BLFontDataFlags(_impl()->flags); }

  //! Tests whether the font data represents a font collection.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_collection() const noexcept { return (_impl()->flags & BL_FONT_DATA_FLAG_COLLECTION) != 0; }

  //! Replaces `dst` with the table tags for the face at the zero-based `face_index`.
  //!
  //! For loaded data, an out-of-range index clears `dst` and returns \ref BL_ERROR_INVALID_VALUE. The default
  //! empty instance clears `dst` and returns the result of that operation.
  BL_INLINE_NODEBUG BLResult get_table_tags(uint32_t face_index, BLArray<BLTag>& dst) const noexcept {
    return _virt()->get_table_tags(this, face_index, &dst);
  }

  BL_INLINE_NODEBUG size_t get_table(uint32_t face_index, BLFontTable* dst, BLTag tag) const noexcept {
    return _virt()->get_tables(this, face_index, dst, &tag, 1);
  }

  BL_INLINE_NODEBUG size_t get_tables(uint32_t face_index, BLFontTable* dst, const BLTag* tags, size_t count) const noexcept {
    return _virt()->get_tables(this, face_index, dst, tags, count);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_FONT_DATA_H_INCLUDED
