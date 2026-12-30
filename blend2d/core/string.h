// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_STRING_H_INCLUDED
#define BLEND2D_CORE_STRING_H_INCLUDED

#include <blend2d/core/object_layer.h>
#include <blend2d/core/span.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLString - C API
//! \{

//! \cond INTERNAL

#if defined(__cplusplus)
//! Byte string [Impl].
struct BLStringImpl {};
#endif // __cplusplus

//! \endcond

//! Byte string [C API].
struct BLStringCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLString, bl::ObjectLayer::ContainerInfo<
    BL_OBJECT_TYPE_STRING,
    bl::ObjectLayer::ObjectMode::kAny,
    bl::ObjectLayer::ObjectLayout::kNative,
    BLObjectDetail::kSSOCapacity, 0u, BLObjectDetail::kMetaByteIndex>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_string_init(BLStringCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_init_move(BLStringCore* self, BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_init_weak(BLStringCore* self, const BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_init_with_span(BLStringCore* self, const char* data, size_t data_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_init_with_cstr(BLStringCore* self, const char* cstr) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_init_with_spans(BLStringCore* self, const BLStringView* spans, size_t count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_destroy(BLStringCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_reset(BLStringCore* self) BL_NOEXCEPT_C;
BL_API const char* BL_CDECL bl_string_get_data(const BLStringCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API size_t BL_CDECL bl_string_get_size(const BLStringCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API size_t BL_CDECL bl_string_get_capacity(const BLStringCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_string_clear(BLStringCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_shrink(BLStringCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_reserve(BLStringCore* self, size_t capacity) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_resize(BLStringCore* self, size_t new_size, char fill) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_truncate(BLStringCore* self, size_t truncate_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_make_mutable(BLStringCore* self, char** data_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_move(BLStringCore* self, BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_weak(BLStringCore* self, const BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_char(BLStringCore* self, char c, size_t count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_span(BLStringCore* self, const char* data, size_t data_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_cstr(BLStringCore* self, const char* cstr) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_format(BLStringCore* self, const char* fmt, ...) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_format_v(BLStringCore* self, const char* fmt, va_list ap) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_assign_uninitialized(BLStringCore* self, size_t data_size, char** data_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_char(BLStringCore* self, char c, size_t count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_span(BLStringCore* self, const char* data, size_t data_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_cstr(BLStringCore* self, const char* cstr) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_string(BLStringCore* self, const BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_format(BLStringCore* self, const char* fmt, ...) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_format_v(BLStringCore* self, const char* fmt, va_list ap) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_append_uninitialized(BLStringCore* self, size_t data_size, char** data_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_insert_char(BLStringCore* self, size_t index, char c, size_t count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_insert_span(BLStringCore* self, size_t index, const char* data, size_t data_size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_insert_cstr(BLStringCore* self, size_t index, const char* cstr) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_insert_string(BLStringCore* self, size_t index, const BLStringCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_insert_uninitialized(BLStringCore* self, size_t index, size_t data_size, char** data_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_remove_index(BLStringCore* self, size_t index) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_string_remove_range(BLStringCore* self, size_t start, size_t end) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_string_equals(const BLStringCore* a, const BLStringCore* b) BL_NOEXCEPT_C BL_PURE;
BL_API bool BL_CDECL bl_string_equals_span(const BLStringCore* self, const char* data, size_t data_size) BL_NOEXCEPT_C BL_PURE;
BL_API bool BL_CDECL bl_string_equals_cstr(const BLStringCore* self, const char* cstr) BL_NOEXCEPT_C BL_PURE;
BL_API int BL_CDECL bl_string_compare(const BLStringCore* a, const BLStringCore* b) BL_NOEXCEPT_C BL_PURE;
BL_API int BL_CDECL bl_string_compare_span(const BLStringCore* self, const char* data, size_t data_size) BL_NOEXCEPT_C BL_PURE;
BL_API int BL_CDECL bl_string_compare_cstr(const BLStringCore* self, const char* cstr) BL_NOEXCEPT_C BL_PURE;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_containers
//! \{

//! \name BLString - C++ API
//! \{
#ifdef __cplusplus

//! Byte string [C++ API].
//!
//! Blend2D interprets text in its public APIs as UTF-8 by default, but doesn't enforce this encoding. Users can
//! use BLString for any encoding, even binary data (although we recommend using BLArray<uint8_t> for binary data.
//! `BLString` stores arbitrary byte sequences, including embedded null bytes, without validating their encoding.
//!
//! Sizes, capacities, and indices count bytes. The trailing null terminator is at `data()[size()]`.
class BLString final : public BLStringCore {
public:
  //! \name Construction & Destruction
  //! \{

  //! Creates an empty string.
  BL_INLINE_NODEBUG BLString() noexcept {
    bl::ObjectLayer::init_sso(this);
  }

  //! Moves the contents of `other` into this string and leaves `other` empty.
  BL_INLINE_NODEBUG BLString(BLString&& other) noexcept {
    _d = other._d;
    bl::ObjectLayer::init_sso(&other);
  }

  //! Copies the inline bytes of `other` or shares its dynamically allocated storage.
  //! Shared storage is copied when needed for mutation.
  BL_INLINE_NODEBUG BLString(const BLString& other) noexcept {
    if (bl::ObjectLayer::is_comptime_sso(&other) && other.size() <= Info::kSSOCapacity) {
      size_t size = other.size();
      bl::ObjectLayer::init_sso_with_data(this, size, BLSpan<const char>(bl::ObjectLayer::sso_data<char>(&other), size));
      return;
    }

    bl_string_init_weak(this, &other);
  }

  //! Creates a string from `data_size` bytes at `data`.
  //!
  //! \remarks This convenience constructor produces an empty string if initialization fails.
  BL_INLINE_NODEBUG explicit BLString(const char* data, size_t data_size) noexcept {
    if BL_BUILTIN_CONSTANT_P(data_size) {
      if (data_size <= Info::kSSOCapacity) {
        bl::ObjectLayer::init_sso_with_data(this, data_size, BLSpan<const char>(data, data_size));
        return;
      }
    }

    bl_string_init_with_span(this, data, data_size);
  }

  //! Creates a string from the null-terminated string `cstr`.
  //!
  //! \remarks This convenience constructor produces an empty string if initialization fails.
  BL_INLINE_NODEBUG explicit BLString(const char* cstr) noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      size_t cstr_length = strlen(cstr);
      if (cstr_length <= Info::kSSOCapacity) {
        bl::ObjectLayer::init_sso_with_data(this, cstr_length, BLSpan<const char>(cstr, cstr_length));
      }
      else {
        bl_string_init_with_span(this, cstr, cstr_length);
      }
      return;
    }

    bl_string_init_with_cstr(this, cstr);
  }

  //! Creates a string from the contents of `span`.
  //!
  //! \remarks This convenience constructor produces an empty string if initialization fails.
  BL_INLINE_NODEBUG explicit BLString(BLStringView span) noexcept
    : BLString(span.data(), span.size()) {}

  //! Creates a string by concatenating the views in `spans` in order.
  //!
  //! \remarks This convenience constructor produces an empty string if initialization fails.
  BL_INLINE_NODEBUG explicit BLString(BLSpan<const BLStringView> spans) noexcept {
    bl_string_init_with_spans(this, spans.data(), spans.size());
  }

  //! Destroys the string.
  BL_INLINE_NODEBUG ~BLString() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_string_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  //! Returns whether the string is nonempty.
  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return !is_empty(); }

  //! Moves the contents of `other` into this string. A distinct source is left empty.
  //! Self-move preserves the contents. Returns a reference to this string.
  BL_INLINE_NODEBUG BLString& operator=(BLString&& other) noexcept { bl_string_assign_move(this, &other); return *this; }

  //! Copies the inline bytes of `other` or shares its dynamically allocated storage.
  //! Shared storage is copied when needed for mutation.
  //! Returns a reference to this string.
  BL_INLINE_NODEBUG BLString& operator=(const BLString& other) noexcept { bl_string_assign_weak(this, &other); return *this; }

  //! Returns whether this string equals `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLString& other) const noexcept { return  equals(other); }
  //! Returns whether this string differs from `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLString& other) const noexcept { return !equals(other); }
  //! Returns whether this string is lexicographically less than `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator< (const BLString& other) const noexcept { return compare(other) <  0; }
  //! Returns whether this string is lexicographically less than or equal to `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator<=(const BLString& other) const noexcept { return compare(other) <= 0; }
  //! Returns whether this string is lexicographically greater than `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator> (const BLString& other) const noexcept { return compare(other) >  0; }
  //! Returns whether this string is lexicographically greater than or equal to `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator>=(const BLString& other) const noexcept { return compare(other) >= 0; }

  //! Returns whether this string has the same bytes as the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLStringView s) const noexcept { return  equals(s); }
  //! Returns whether this string differs from the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLStringView s) const noexcept { return !equals(s); }
  //! Returns whether this string is lexicographically less than the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator< (const BLStringView s) const noexcept { return compare(s) <  0; }
  //! Returns whether this string is lexicographically less than or equal to the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator<=(const BLStringView s) const noexcept { return compare(s) <= 0; }
  //! Returns whether this string is lexicographically greater than the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator> (const BLStringView s) const noexcept { return compare(s) >  0; }
  //! Returns whether this string is lexicographically greater than or equal to the view `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator>=(const BLStringView s) const noexcept { return compare(s) >= 0; }

  //! Returns whether this string equals the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const char* s) const noexcept { return equals(s); }
  //! Returns whether this string differs from the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const char* s) const noexcept { return !equals(s); }
  //! Returns whether this string is lexicographically less than the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator< (const char* s) const noexcept { return compare(s) <  0; }
  //! Returns whether this string is lexicographically less than or equal to the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator<=(const char* s) const noexcept { return compare(s) <= 0; }
  //! Returns whether this string is lexicographically greater than the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator> (const char* s) const noexcept { return compare(s) >  0; }
  //! Returns whether this string is lexicographically greater than or equal to the null-terminated string `s`.
  [[nodiscard]] BL_INLINE_NODEBUG bool operator>=(const char* s) const noexcept { return compare(s) >= 0; }

  //! Returns a view of the string's content bytes.
  [[nodiscard]] BL_INLINE_NODEBUG operator BLStringView() const noexcept { return {data(), size()}; }

  //! Returns the byte at `index`, which must be at most `size()`.
  //! An index of `size()` returns the null terminator. Calls `at(index)`.
  [[nodiscard]]
  BL_INLINE_NODEBUG const char& operator[](size_t index) const noexcept { return at(index); }

  //! \}

  //! \name Common Functionality
  //! \{

  //! Resets the string to its default empty state and releases its reference to the previous storage.
  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_string_reset(this); }

  //! Swaps the content of this string with the `other` string.
  BL_INLINE_NODEBUG void swap(BLString& other) noexcept { _d.swap(other._d); }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns the number of content bytes.
  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return bl::ObjectLayer::get_size(this); }
  //! Returns the total capacity for content bytes.
  [[nodiscard]] BL_INLINE_NODEBUG size_t capacity() const noexcept { return bl::ObjectLayer::get_capacity(this); }
  //! Tests whether the string is empty (its `size() == 0`).
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return size() == 0u; }

  //! Returns a read-only pointer to the string data. The byte at offset `size()` is the null terminator.
  [[nodiscard]] BL_INLINE_NODEBUG const char* data() const noexcept { return bl::ObjectLayer::get_data<char>(this); }
  //! Returns a pointer to the beginning of the string data.
  [[nodiscard]] BL_INLINE_NODEBUG const char* begin() const noexcept { return data(); }
  //! Returns a pointer past the content bytes, at the null terminator.
  [[nodiscard]] BL_INLINE_NODEBUG const char* end() const noexcept { return data() + size(); }

  //! Returns a view of the string's content bytes.
  [[nodiscard]] BL_INLINE_NODEBUG BLStringView span() const noexcept { return {data(), size()}; }

  //! Returns the byte at `index`, which must be at most `size()`.
  //! An index of `size()` returns the null terminator.
  //!
  //! \note Asserts the bound when bounds assertions are enabled.
  [[nodiscard]] BL_INLINE const char& at(size_t index) const noexcept {
    BL_ASSERT_BOUNDS(index <= size());
    return data()[index];
  }

  //! \}

  //! \name Data Manipulation
  //! \{

  //! Clears the content of the string without releasing its dynamically allocated data, if possible.
  BL_INLINE_NODEBUG BLResult clear() noexcept {
    return bl_string_clear(this);
  }

  //! Compacts dynamically allocated storage when possible.
  //!
  //! Moves the contents to inline storage if they fit there, or uses the smallest aligned allocation that fits.
  //! Inline capacity and allocation alignment can leave spare bytes.
  BL_INLINE_NODEBUG BLResult shrink() noexcept {
    return bl_string_shrink(this);
  }

  //! Ensures at least `capacity` bytes of total capacity on success.
  //! May allocate when storage is shared, even when the current capacity is sufficient.
  BL_INLINE_NODEBUG BLResult reserve(size_t capacity) noexcept {
    return bl_string_reserve(this, capacity);
  }

  //! Resizes the string to `new_size` bytes. If the string grows, initializes each new byte with `fill`.
  BL_INLINE_NODEBUG BLResult resize(size_t new_size, char fill = '\0') noexcept {
    return bl_string_resize(this, new_size, fill);
  }

  //! Limits the string size to `truncated_size` bytes without increasing it.
  //! Shared storage may detach even if the size stays the same.
  BL_INLINE_NODEBUG BLResult truncate(size_t truncated_size) noexcept {
    return bl_string_truncate(this, truncated_size);
  }

  //! Provides writable access to the string's existing content, copying shared storage if needed.
  //!
  //! `*data_out` points to the `size()` writable content bytes on success. Detaching can change the capacity.
  //!
  //! \see assign_uninitialized(), append_uninitialized(), prepend_uninitialized(), insert_uninitialized()
  BL_INLINE_NODEBUG BLResult make_mutable(char** data_out) noexcept {
    return bl_string_make_mutable(this, data_out);
  }

  //! Copies the inline bytes of `s` or shares its dynamically allocated storage.
  //! Returns a `BLResult`. The corresponding `operator=` returns a reference to the destination.
  BL_INLINE_NODEBUG BLResult assign(const BLString& s) noexcept {
    return bl_string_assign_weak(this, &s);
  }

  //! Moves the contents of `s` into this string and leaves a distinct source empty. Self-move preserves the contents.
  //! Returns a `BLResult`. The corresponding `operator=` returns a reference to the destination.
  BL_INLINE_NODEBUG BLResult assign(BLString&& s) noexcept {
    return bl_string_assign_move(this, &s);
  }

  //! Replaces the string with a byte-for-byte copy of `other`.
  BL_INLINE_NODEBUG BLResult assign_deep(const BLString& other) noexcept {
    return assign(other.span());
  }

  //! Replaces the string with `count` copies of the byte `c`.
  BL_INLINE_NODEBUG BLResult assign(char c, size_t count = 1) noexcept {
    return bl_string_assign_char(this, c, count);
  }

  //! Replaces the string with `data_size` bytes from `data`.
  BL_INLINE_NODEBUG BLResult assign(const char* data, size_t data_size) noexcept {
    if BL_BUILTIN_CONSTANT_P(data_size) {
      if (bl::ObjectLayer::is_comptime_sso(this) && data_size < Info::kSSOCapacity) {
        // ALIASING: data can alias the current SSO string content, so use a temporary BLString data.
        BLStringCore tmp;
        bl::ObjectLayer::init_sso_with_data(&tmp, data_size, BLSpan<const char>(data, data_size));
        _d = tmp._d;
        return BL_SUCCESS;
      }
    }

    return bl_string_assign_span(this, data, data_size);
  }

  //! Replaces the string with the contents of the null-terminated string `cstr`.
  BL_INLINE_NODEBUG BLResult assign(const char* cstr) noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return assign(cstr, strlen(cstr));
    }

    return bl_string_assign_cstr(this, cstr);
  }

  //! Replaces the string with the contents of `span`.
  BL_INLINE_NODEBUG BLResult assign(BLStringView span) noexcept {
    return bl_string_assign_span(this, span.data(), span.size());
  }

  //! Replaces the string with the formatted text produced from `fmt` and `args`.
  template<typename... Args>
  BL_INLINE_NODEBUG BLResult assign_format(const char* fmt, Args&&... args) noexcept {
    return bl_string_assign_format(this, fmt, bl::Internal::forward<Args>(args)...);
  }

  //! Replaces the string with the formatted text produced from `fmt` and the argument list `ap`.
  BL_INLINE_NODEBUG BLResult assign_format_v(const char* fmt, va_list ap) noexcept {
    return bl_string_assign_format_v(this, fmt, ap);
  }

  //! Sets the size to `data_size`, leaves the content uninitialized, and writes the null terminator.
  //!
  //! `*data_out` points to the start of the string on success. The caller must initialize all `data_size`
  //! content bytes through that pointer.
  BL_INLINE_NODEBUG BLResult assign_uninitialized(size_t data_size, char** data_out) noexcept {
    return bl_string_assign_uninitialized(this, data_size, data_out);
  }

  //! Appends `count` copies of the byte `c`.
  BL_INLINE_NODEBUG BLResult append(char c, size_t count = 1) noexcept {
    return bl_string_append_char(this, c, count);
  }

  //! Appends `data_size` bytes from `data`.
  BL_INLINE_NODEBUG BLResult append(const char* data, size_t data_size) noexcept {
    if (bl::ObjectLayer::is_comptime_sso(this) && Info::kSSOCapacity - bl::ObjectLayer::sso_size(this) >= data_size) {
      return bl::ObjectLayer::append_sso_data(this, BLSpan<const char>(data, data_size));
    }

    return bl_string_append_span(this, data, data_size);
  }

  //! Appends the contents of the null-terminated string `cstr`.
  BL_INLINE_NODEBUG BLResult append(const char* cstr) noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return append(cstr, strlen(cstr));
    }

    return bl_string_append_cstr(this, cstr);
  }

  //! Appends the contents of `s`.
  BL_INLINE_NODEBUG BLResult append(const BLString& s) noexcept {
    return bl_string_append_string(this, &s);
  }

  //! Appends the contents of `span`.
  BL_INLINE_NODEBUG BLResult append(BLStringView span) noexcept {
    return append(span.data(), span.size());
  }

  //! Appends the formatted text produced from `fmt` and `args`.
  template<typename... Args>
  BL_INLINE_NODEBUG BLResult append_format(const char* fmt, Args&&... args) noexcept {
    return bl_string_append_format(this, fmt, bl::Internal::forward<Args>(args)...);
  }

  //! Appends the formatted text produced from `fmt` and the argument list `ap`.
  BL_INLINE_NODEBUG BLResult append_format_v(const char* fmt, va_list ap) noexcept {
    return bl_string_append_format_v(this, fmt, ap);
  }

  //! Appends `data_size` uninitialized bytes to the string.
  //!
  //! `*data_out` points to the start of the added region at the previous `size()` on success.
  //! The caller must initialize all `data_size` bytes in that region.
  BL_INLINE_NODEBUG BLResult append_uninitialized(size_t data_size, char** data_out) noexcept {
    return bl_string_append_uninitialized(this, data_size, data_out);
  }

  //! Prepends `n` copies of the byte `c`.
  BL_INLINE_NODEBUG BLResult prepend(char c, size_t n = 1) noexcept {
    return bl_string_insert_char(this, 0u, c, n);
  }

  //! Prepends `data_size` bytes from `data`.
  BL_INLINE_NODEBUG BLResult prepend(const char* data, size_t data_size) noexcept {
    return bl_string_insert_span(this, 0u, data, data_size);
  }

  //! Prepends the contents of the null-terminated string `cstr`.
  BL_INLINE_NODEBUG BLResult prepend(const char* cstr) noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return prepend(cstr, strlen(cstr));
    }
    else {
      return bl_string_insert_cstr(this, 0u, cstr);
    }
  }

  //! Prepends the contents of `s`.
  BL_INLINE_NODEBUG BLResult prepend(const BLString& s) noexcept {
    return bl_string_insert_string(this, 0u, &s);
  }

  //! Prepends the contents of `span`.
  BL_INLINE_NODEBUG BLResult prepend(BLStringView span) noexcept {
    return prepend(span.data(), span.size());
  }

  //! Prepends `data_size` uninitialized bytes to the string.
  //!
  //! `*data_out` points to the beginning of the string on success.
  //! The caller must initialize the first `data_size` bytes through that pointer.
  BL_INLINE_NODEBUG BLResult prepend_uninitialized(size_t data_size, char** data_out) noexcept {
    return bl_string_insert_uninitialized(this, 0u, data_size, data_out);
  }

  //! Inserts `n` copies of the byte `c` at `index`, capped at the current `size()`.
  BL_INLINE_NODEBUG BLResult insert(size_t index, char c, size_t n = 1) noexcept {
    return bl_string_insert_char(this, index, c, n);
  }

  //! Inserts `data_size` bytes from `data` at `index`, capped at the current `size()`.
  BL_INLINE_NODEBUG BLResult insert(size_t index, const char* data, size_t data_size) noexcept {
    return bl_string_insert_span(this, index, data, data_size);
  }

  //! Inserts the contents of the null-terminated string `cstr` at `index`, capped at the current `size()`.
  BL_INLINE_NODEBUG BLResult insert(size_t index, const char* cstr) noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return insert(index, cstr, strlen(cstr));
    }
    else {
      return bl_string_insert_cstr(this, index, cstr);
    }
  }

  //! Inserts the contents of `s` at `index`, capped at the current `size()`.
  BL_INLINE_NODEBUG BLResult insert(size_t index, const BLString& s) noexcept {
    return bl_string_insert_string(this, index, &s);
  }

  //! Inserts the contents of `span` at `index`, capped at the current `size()`.
  BL_INLINE_NODEBUG BLResult insert(size_t index, BLStringView span) noexcept {
    return insert(index, span.data(), span.size());
  }

  //! Inserts `data_size` uninitialized bytes at `index`, capped at the current `size()`.
  //!
  //! `*data_out` points to the start of the inserted region on success.
  //! The caller must initialize all `data_size` bytes in that region.
  BL_INLINE_NODEBUG BLResult insert_uninitialized(size_t index, size_t data_size, char** data_out) noexcept {
    return bl_string_insert_uninitialized(this, index, data_size, data_out);
  }

  //! Removes one byte at `index` when `index < size()`. An out-of-range index removes nothing.
  BL_INLINE_NODEBUG BLResult remove(size_t index) noexcept {
    return bl_string_remove_index(this, index);
  }

  //! Removes the bytes in `range`. The exclusive end is capped at `size()`.
  //! An empty or reversed range removes nothing.
  //!
  //! For example, `[2, 4)` removes the bytes at indices `2` and `3` when both exist.
  BL_INLINE_NODEBUG BLResult remove(BLRange range) noexcept {
    return bl_string_remove_range(this, range.start, range.end);
  }

  //! \}

  //! \name Equality & Comparison
  //! \{

  //! Returns whether this string has the same bytes as `other`.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLStringCore& other) const noexcept {
    return bl_string_equals(this, &other);
  }

  //! Returns whether this string has the same bytes as `span`.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(BLStringView span) const noexcept {
    return bl_string_equals_span(this, span.data(), span.size());
  }

  //! Returns whether this string equals the bytes specified by `data` and `data_size`.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const char* data, size_t data_size) const noexcept {
    return bl_string_equals_span(this, data, data_size);
  }

  //! Returns whether this string equals the null-terminated string `cstr`.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const char* cstr) const noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return equals(cstr, strlen(cstr));
    }
    else {
      return bl_string_equals_cstr(this, cstr);
    }
  }

  //! Compares this string with `other` in unsigned-byte lexicographic order.
  //! Returns a negative value, zero, or a positive value if this string sorts before, equals, or sorts after `other`.
  [[nodiscard]] BL_INLINE_NODEBUG int compare(const BLString& other) const noexcept {
    return bl_string_compare(this, &other);
  }

  //! Compares this string with the bytes in `span` in unsigned-byte lexicographic order.
  //! Returns a negative value, zero, or a positive value for less than, equal to, or greater than, respectively.
  [[nodiscard]] BL_INLINE_NODEBUG int compare(BLStringView span) const noexcept {
    return bl_string_compare_span(this, span.data(), span.size());
  }

  //! Compares this string with the bytes specified by `data` and `data_size` in unsigned-byte lexicographic order.
  //! Returns a negative value, zero, or a positive value for less than, equal to, or greater than, respectively.
  [[nodiscard]] BL_INLINE_NODEBUG int compare(const char* data, size_t data_size) const noexcept {
    return bl_string_compare_span(this, data, data_size);
  }

  //! Compares this string with the null-terminated string `cstr` in unsigned-byte lexicographic order.
  //! Returns a negative value, zero, or a positive value if this string sorts before, equals, or sorts after `cstr`.
  [[nodiscard]] BL_INLINE_NODEBUG int compare(const char* cstr) const noexcept {
    if BL_BUILTIN_CONSTANT_P(strlen(cstr)) {
      return compare(cstr, strlen(cstr));
    }
    else {
      return bl_string_compare_cstr(this, cstr);
    }
  }

  //! \}

  //! \name Search
  //! \{

  //! Returns the index of the first content byte matching `c`, or `SIZE_MAX` if there is no match.
  [[nodiscard]] BL_INLINE size_t index_of(char c) const noexcept {
    return span().index_of(c);
  }

  //! Returns the index of the first content byte matching `c` at or after `from_index`, or `SIZE_MAX` if there
  //! is no match.
  [[nodiscard]] BL_INLINE size_t index_of(char c, size_t from_index) const noexcept {
    return span().index_of(c, from_index);
  }

  //! Returns the index of the last content byte matching `c`, or `SIZE_MAX` if there is no match.
  [[nodiscard]] BL_INLINE size_t last_index_of(char c) const noexcept {
    return span().last_index_of(c);
  }

  //! Searches backward from the smaller of `from_index` and the last content byte index, through index `0`.
  //! Returns the first matching index for `c`, or `SIZE_MAX` if there is no match.
  [[nodiscard]] BL_INLINE size_t last_index_of(char c, size_t from_index) const noexcept {
    return span().last_index_of(c, from_index);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_STRING_H_INCLUDED
