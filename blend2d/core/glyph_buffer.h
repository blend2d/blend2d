// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_GLYPH_BUFFER_H_INCLUDED
#define BLEND2D_CORE_GLYPH_BUFFER_H_INCLUDED

#include <blend2d/core/font_defs.h>
#include <blend2d/core/glyph_run.h>
#include <blend2d/core/object_layer.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLGlyphBuffer - C API
//!
//! \{

//! Glyph buffer [Impl].
struct BLGlyphBufferImpl {
  union {
    struct {
      //! UCS-4 code points or glyph IDs.
      uint32_t* content;
      //! Glyph placement data, or null when absent.
      BLGlyphPlacement* placement_data;
      //! Number of code points or glyph IDs.
      size_t size;
      //! Storage for the glyph run's reserved byte, placement type, and two strides.
      uint32_t reserved;
      //! Flags shared between BLGlyphRun and BLGlyphBuffer.
      uint32_t flags;
    };

    //! View that shares the buffer's content, placement data, size, and flags. See \ref BLGlyphBuffer::glyph_run()
    //! for how to prepare the view for rendering.
    //!
    //! Use `content` and `placement_data` to access the buffer's typed pointers directly. \ref BLGlyphRun uses
    //! `void*` pointers to support other layouts.
    BLGlyphRun glyph_run;
  };

  //! Additional information about each code point or glyph.
  BLGlyphInfo* info_data;
};

//! Glyph buffer [C API].
struct BLGlyphBufferCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLGlyphBuffer, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_GLYPH_BUFFER,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_glyph_buffer_init(BLGlyphBufferCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_init_move(BLGlyphBufferCore* self, BLGlyphBufferCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_init_weak(BLGlyphBufferCore* self, const BLGlyphBufferCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_destroy(BLGlyphBufferCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_reset(BLGlyphBufferCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_clear(BLGlyphBufferCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_assign_move(BLGlyphBufferCore* self, BLGlyphBufferCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_assign_weak(BLGlyphBufferCore* self, const BLGlyphBufferCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_make_mutable(BLGlyphBufferCore* self, uint32_t** content_out, BLGlyphInfo** info_data_out, BLGlyphPlacement** placement_data_out) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_glyph_buffer_get_size(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API uint32_t BL_CDECL bl_glyph_buffer_get_flags(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;

//! Returns a read-only view of the current content, valid until the buffer is modified or destroyed.
//! Use \ref bl_font_shape() for text input or \ref bl_font_position_glyphs() to position glyph IDs before rendering.
BL_API const BLGlyphRun* BL_CDECL bl_glyph_buffer_get_glyph_run(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;

BL_API const uint32_t* BL_CDECL bl_glyph_buffer_get_content(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API const BLGlyphInfo* BL_CDECL bl_glyph_buffer_get_info_data(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API const BLGlyphPlacement* BL_CDECL bl_glyph_buffer_get_placement_data(const BLGlyphBufferCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_glyph_buffer_set_text(BLGlyphBufferCore* self, const void* text_data, size_t size, BLTextEncoding encoding) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_set_glyphs(BLGlyphBufferCore* self, const uint32_t* glyph_data, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_glyph_buffer_set_glyphs_from_struct(BLGlyphBufferCore* self, const void* glyph_data, size_t size, size_t glyph_id_size, intptr_t glyph_id_advance) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_text
//! \{

//! \name BLGlyphBuffer - C++ API
//!
//! \{
#ifdef __cplusplus

//! Glyph buffer [C++ API].
//!
//! Holds text or glyph IDs for shaping, including character-to-glyph mapping, substitution, and positioning.
//!
//! One buffer holds the current text or glyph IDs and their associated information. Glyph substitution uses the
//! other buffer as scratch storage and can swap the two. Glyph positioning uses the second buffer to store
//! advances and offsets.
//!
//! Glyph buffers are implicitly shared. Modifying a shared buffer detaches its content, glyph information, and
//! placement data. Use \ref make_mutable() to obtain writable pointers before modifying the data directly.
class BLGlyphBuffer final : public BLGlyphBufferCore {
public:
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLGlyphBuffer() noexcept { bl_glyph_buffer_init(this); }
  BL_INLINE_NODEBUG BLGlyphBuffer(BLGlyphBuffer&& other) noexcept { bl_glyph_buffer_init_move(this, &other); }
  BL_INLINE_NODEBUG BLGlyphBuffer(const BLGlyphBuffer& other) noexcept { bl_glyph_buffer_init_weak(this, &other); }
  BL_INLINE_NODEBUG ~BLGlyphBuffer() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_glyph_buffer_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return !is_empty(); }

  BL_INLINE_NODEBUG BLGlyphBuffer& operator=(const BLGlyphBuffer& other) noexcept { bl_glyph_buffer_assign_weak(this, &other); return *this; }
  BL_INLINE_NODEBUG BLGlyphBuffer& operator=(BLGlyphBuffer&& other) noexcept { bl_glyph_buffer_assign_move(this, &other); return *this; }

  //! \}

  //! \name Accessors
  //! \{

  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return _impl()->glyph_run.is_empty(); }

  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return _impl()->size; }

  [[nodiscard]] BL_INLINE_NODEBUG uint32_t flags() const noexcept { return _impl()->flags; }

  //! Returns the buffer's `size()` UCS-4 code points or glyph IDs. The pointer is valid until the buffer is
  //! modified or destroyed. Use \ref has_text() to tell which kind of content it holds.
  [[nodiscard]] BL_INLINE_NODEBUG const uint32_t* content() const noexcept { return _impl()->content; }

  //! Returns one \ref BLGlyphInfo per entry in \ref content(). The pointer is valid until the buffer is
  //! modified or destroyed.
  [[nodiscard]] BL_INLINE_NODEBUG const BLGlyphInfo* info_data() const noexcept { return _impl()->info_data; }

  //! Returns one \ref BLGlyphPlacement per glyph, or null when placement data is absent. The pointer is valid
  //! until the buffer is modified or destroyed.
  [[nodiscard]] BL_INLINE_NODEBUG const BLGlyphPlacement* placement_data() const noexcept { return _impl()->placement_data; }

  //! Returns a read-only view valid until this buffer is modified or destroyed.
  //!
  //! For rendering, use \ref BLFont::shape() to map and position text input, or \ref BLFont::position_glyphs()
  //! to position glyph IDs. Synchronous rendering can also use unpositioned glyphs, which share the run origin
  //! as described by \ref BLGlyphRun.
  [[nodiscard]] BL_INLINE_NODEBUG const BLGlyphRun& glyph_run() const noexcept { return _impl()->glyph_run; }

  //! Returns whether any bit in the requested `flag` mask is set.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_flag(uint32_t flag) const noexcept { return (_impl()->flags & flag) != 0; }

  //! Returns whether the buffer contains Unicode text.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_text() const noexcept { return has_flag(BL_GLYPH_RUN_FLAG_UCS4_CONTENT); }

  //! Returns `true` for glyph-ID content or an empty buffer.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_glyphs() const noexcept { return !has_flag(BL_GLYPH_RUN_FLAG_UCS4_CONTENT); }

  //! Returns whether text decoding encountered an invalid Unicode sequence.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_invalid_chars() const noexcept { return has_flag(BL_GLYPH_RUN_FLAG_INVALID_TEXT); }

  //! Returns whether character-to-glyph mapping found an input code point without a glyph mapping.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_undefined_chars() const noexcept { return has_flag(BL_GLYPH_RUN_FLAG_UNDEFINED_GLYPHS); }

  //! Returns whether \ref BL_GLYPH_RUN_FLAG_INVALID_FONT_DATA is set.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_invalid_font_data() const noexcept { return has_flag(BL_GLYPH_RUN_FLAG_INVALID_FONT_DATA); }

  //! \}

  //! \name Operations
  //! \{

  //! Restores the default empty state and releases this buffer's reference to its storage.
  //! Any copies retain their references to the original storage.
  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_glyph_buffer_reset(this); }

  //! Clears the content and retains exclusive storage for reuse. A nonempty shared buffer detaches first,
  //! which can require an allocation.
  BL_INLINE_NODEBUG BLResult clear() noexcept { return bl_glyph_buffer_clear(this); }

  //! Swaps this glyph buffer with `other`.
  BL_INLINE_NODEBUG void swap(BLGlyphBuffer& other) noexcept { _d.swap(other._d); }

  //! Assigns a weak copy of `other` to this glyph buffer.
  BL_INLINE_NODEBUG BLResult assign(const BLGlyphBuffer& other) noexcept { return bl_glyph_buffer_assign_weak(this, &other); }

  //! Moves `other` into this glyph buffer. When the objects are distinct, resets `other`.
  BL_INLINE_NODEBUG BLResult assign(BLGlyphBuffer&& other) noexcept { return bl_glyph_buffer_assign_move(this, &other); }

  //! Detaches shared data and optionally returns writable pointers to the existing data.
  //!
  //! On success, the placement output can be null if the buffer has no placement data. On failure, each
  //! supplied output is set to null.
  //!
  //! The pointers remain valid until the buffer is modified or destroyed. After sharing the buffer with another
  //! object, call `make_mutable()` again before writing through these pointers.
  BL_INLINE_NODEBUG BLResult make_mutable(uint32_t** content_out = nullptr, BLGlyphInfo** info_data_out = nullptr, BLGlyphPlacement** placement_data_out = nullptr) noexcept {
    return bl_glyph_buffer_make_mutable(this, content_out, info_data_out, placement_data_out);
  }

  //! Replaces the buffer's content with text decoded from `text_data` using `encoding`.
  //!
  //! `size` counts bytes for Latin-1 and UTF-8, 16-bit code units for UTF-16, or 32-bit code units for UTF-32.
  //! Pass `SIZE_MAX` for a null-terminated string.
  //!
  //! When the decoder reports an invalid sequence, it inserts U+FFFD and sets
  //! \ref BL_GLYPH_RUN_FLAG_INVALID_TEXT.
  BL_INLINE_NODEBUG BLResult set_text(const void* text_data, size_t size, BLTextEncoding encoding) noexcept {
    return bl_glyph_buffer_set_text(this, text_data, size, encoding);
  }

  //! Replaces the buffer's content with Latin-1 (ISO/IEC 8859-1) text. `size` counts bytes.
  BL_INLINE_NODEBUG BLResult set_latin1_text(const char* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_LATIN1);
  }

  //! Replaces the buffer's content with UTF-8 text. `size` counts bytes.
  BL_INLINE_NODEBUG BLResult set_utf8_text(const char* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_UTF8);
  }
  //! \overload
  BL_INLINE_NODEBUG BLResult set_utf8_text(const uint8_t* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_UTF8);
  }

  //! Replaces the buffer's content with UTF-16 text. `size` counts 16-bit code units.
  BL_INLINE_NODEBUG BLResult set_utf16_text(const uint16_t* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_UTF16);
  }

  //! Replaces the buffer's content with UTF-32 text. `size` counts 32-bit code units.
  BL_INLINE_NODEBUG BLResult set_utf32_text(const uint32_t* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_UTF32);
  }

  //! Replaces the buffer's content with a wide-character string in the platform's native wide-character
  //! encoding. `size` counts `wchar_t` code units.
  BL_INLINE_NODEBUG BLResult set_wchar_text(const wchar_t* text, size_t size = SIZE_MAX) noexcept {
    return bl_glyph_buffer_set_text(this, text, size, BL_TEXT_ENCODING_WCHAR);
  }

  //! Replaces the buffer's content by copying `size` glyph IDs from `glyph_data`. Clears any previous placements.
  BL_INLINE_NODEBUG BLResult set_glyphs(const uint32_t* glyph_data, size_t size) noexcept {
    return bl_glyph_buffer_set_glyphs(this, glyph_data, size);
  }

  //! Replaces the buffer's content by copying glyph IDs from an array or strided records.
  //!
  //! `glyph_data` points to the first glyph ID, `size` counts IDs, and `glyph_id_size` is either 2 or 4 bytes.
  //! `glyph_id_advance` is the signed byte stride between IDs. Copies only the ID fields and clears any previous
  //! placements.
  BL_INLINE_NODEBUG BLResult set_glyphs_from_struct(const void* glyph_data, size_t size, size_t glyph_id_size, intptr_t glyph_advance) noexcept {
    return bl_glyph_buffer_set_glyphs_from_struct(this, glyph_data, size, glyph_id_size, glyph_advance);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_GLYPH_BUFFER_H_INCLUDED
