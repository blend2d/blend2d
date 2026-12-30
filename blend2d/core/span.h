// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_SPAN_H_INCLUDED
#define BLEND2D_CORE_SPAN_H_INCLUDED

#include <blend2d/core/api.h>

//! \addtogroup bl_containers
//! \{

#ifdef __cplusplus
//! A non-owning view of contiguous data of type `T`.
template<typename T>
class BLSpan {
public:
  T* _data {};
  size_t _size {};

  //! Resets the span to its default-constructed state, which sets its `data` to `nullptr` and `size` to `0`.
  BL_INLINE_CONSTEXPR void reset() noexcept { *this = BLSpan{}; }
  //! Resets the span to view `size` elements starting at `data`.
  BL_INLINE_CONSTEXPR void reset(T* data, size_t size) noexcept { *this = BLSpan{data, size}; }

  //! Tests whether the span is empty - returns `true` when `size() == 0u`.
  [[nodiscard]] BL_INLINE_CONSTEXPR bool is_empty() const noexcept { return _size == 0u; }
  //! Returns a pointer to the start of the span.
  [[nodiscard]] BL_INLINE_CONSTEXPR T* data() const noexcept { return _data; }
  //! Returns the number of elements in the span.
  [[nodiscard]] BL_INLINE_CONSTEXPR size_t size() const noexcept { return _size; }

  //! Returns the beginning of span data.
  [[nodiscard]] BL_INLINE_CONSTEXPR T* begin() const noexcept requires (!std::is_void_v<T>) { return _data; }
  //! Returns a pointer one past the last element of the span, or `begin()` if the span is empty.
  [[nodiscard]] BL_INLINE_CONSTEXPR T* end() const noexcept requires (!std::is_void_v<T>) { return _data + _size; }

  //! \name Equality & Comparison
  //! \{

  //! Returns `true` if the spans have the same size and all corresponding elements compare equal.
  //! The spans may have different element types if their elements can be compared using `==`.
  template<typename X>
  [[nodiscard]] BL_INLINE bool equals(BLSpan<X> other) const noexcept {
    size_t size = _size;

    if (size != other.size()) {
      return false;
    }

    for (size_t i = 0u; i < size; i++) {
      if (!(_data[i] == other._data[i])) {
        return false;
      }
    }

    return true;
  }

  //! \}

  //! \name Utility Functions
  //! \{

  //! Returns the subspan covering `[start, size())`. Requires `start <= size()`.
  [[nodiscard]]
  BL_INLINE BLSpan<T> slice(size_t start) const noexcept {
    BL_ASSERT(start <= _size);
    return BLSpan<T>{_data + start, _size - start};
  }

  //! Returns the subspan covering `[start, end)`. Requires `start <= end` and `end <= size()`.
  [[nodiscard]]
  BL_INLINE BLSpan<T> slice(size_t start, size_t end) const noexcept {
    BL_ASSERT(start <= end && end <= _size);
    return BLSpan<T>{_data + start, end - start};
  }

  //! \}

  //! \name Search
  //! \{

  //! Returns the index of the first element in the span matching `item`, or `SIZE_MAX` if no element matches.
  [[nodiscard]] BL_INLINE size_t index_of(const T& item) const noexcept {
    return index_of(item, 0);
  }

  //! Returns the index of the first element matching `item` at or after `from_index`, or `SIZE_MAX` if no element matches.
  [[nodiscard]] BL_INLINE size_t index_of(const T& item, size_t from_index) const noexcept {
    const T* self_data = data();
    size_t self_size = size();

    for (size_t i = from_index; i < self_size; i++) {
      if (self_data[i] == item) {
        return i;
      }
    }
    return SIZE_MAX;
  }

  //! Returns the index of the last element in the span matching `item`, or `SIZE_MAX` if no element matches.
  [[nodiscard]] BL_INLINE size_t last_index_of(const T& item) const noexcept {
    const T* self_data = data();
    size_t i = size();

    while (--i != SIZE_MAX && !(self_data[i] == item)) {
      continue;
    }
    return i;
  }

  //! Searches backward from `from_index` (clamped to the last element) through index `0` and returns the first
  //! matching index, or `SIZE_MAX` if no element matches.
  [[nodiscard]] BL_INLINE size_t last_index_of(const T& item, size_t from_index) const noexcept {
    const T* self_data = data();
    size_t i = size() - 1u;

    if (i == SIZE_MAX) {
      return i;
    }

    i = bl_min<size_t>(i, from_index);
    while (!(self_data[i] == item) && --i != SIZE_MAX) {
      continue;
    }

    return i;
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  [[nodiscard]] BL_INLINE auto& operator[](size_t index) noexcept requires (!std::is_void_v<T>) {
    BL_ASSERT_BOUNDS(index < _size);
    return _data[index];
  }

  //! Returns whether this span is equal to `other`.
  template<typename X> [[nodiscard]] BL_INLINE bool operator==(BLSpan<X> other) noexcept { return equals(other); }

  //! Returns whether this span differs from `other`.
  template<typename X> [[nodiscard]] BL_INLINE bool operator!=(BLSpan<X> other) noexcept { return !equals(other); }

  //! \}
};

using BLStringView = BLSpan<const char>;

template<typename S, typename T>
concept BLSpanConvertible = requires(S& s) {
  { s.data() } -> std::convertible_to<T*>;
  { s.size() } -> std::convertible_to<size_t>;

  // Require matching unqualified element types while allowing added `const` or `volatile` qualifiers.
  requires std::same_as<std::remove_cv_t<std::remove_pointer_t<std::remove_cvref_t<decltype(s.data())>>>,
                        std::remove_cv_t<T>>;
};

namespace bl { using StringView = BLStringView; }
namespace bl { template<typename T> using Span = BLSpan<T>; }

#else
typedef struct {
  const char* _data;
  size_t _size;
} BLStringView;
#endif

//! \}

#endif // BLEND2D_CORE_SPAN_H_INCLUDED
