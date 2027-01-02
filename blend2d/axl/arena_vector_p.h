// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_AXL_ARENA_VECTOR_P_H_INCLUDED
#define BLEND2D_AXL_ARENA_VECTOR_P_H_INCLUDED

#include <blend2d/axl/arena_allocator_p.h>
#include <blend2d/axl/span_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_support
//! \{

namespace bl {

//! Growable array that uses memory allocated by `ArenaAllocator`.
//!
//! Only provides storage for trivial types, which are copied by `memcpy()` and never destroyed.
//!
//! \note Growing leaves the previous data in the arena, unless it was the last allocation, in which case it's extended
//! in place. Use `reserve()` if the size is known, and reuse a cleared vector instead of creating a new one in a loop.
template<typename T>
class ArenaVector {
public:
  BL_NONCOPYABLE(ArenaVector)

  static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>,
                "ArenaVector<T> can only be used with trivial types");

  //! \name Constants
  //! \{

  static inline constexpr size_t kMinCapacity = 8;
  //! Sizes of all allocations are multiples of this, in bytes.
  static inline constexpr size_t kMinSizeAlignment = 8;
  static inline constexpr size_t kMaxCapacity = (SIZE_MAX / 2u) / sizeof(T);

  //! \}

  //! \name Members
  //! \{

  T* _data = nullptr;
  size_t _size = 0;
  size_t _capacity = 0;

  //! \}

  //! \name Construction & Destruction
  //! \{

  BL_INLINE ArenaVector() noexcept {}

  BL_INLINE ArenaVector(ArenaVector&& other) noexcept
    : _data(other._data),
      _size(other._size),
      _capacity(other._capacity) { other.reset(); }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE T& operator[](size_t index) noexcept {
    BL_ASSERT(index < _size);
    return _data[index];
  }

  BL_INLINE const T& operator[](size_t index) const noexcept {
    BL_ASSERT(index < _size);
    return _data[index];
  }

  //! \}

  //! \name Accessors
  //! \{

  [[nodiscard]]
  BL_INLINE bool is_empty() const noexcept { return _size == 0; }

  [[nodiscard]]
  BL_INLINE size_t size() const noexcept { return _size; }

  [[nodiscard]]
  BL_INLINE size_t capacity() const noexcept { return _capacity; }

  [[nodiscard]]
  BL_INLINE T* data() noexcept { return _data; }

  [[nodiscard]]
  BL_INLINE const T* data() const noexcept { return _data; }

  [[nodiscard]]
  BL_INLINE T& first() noexcept { return operator[](0); }

  [[nodiscard]]
  BL_INLINE const T& first() const noexcept { return operator[](0); }

  [[nodiscard]]
  BL_INLINE T& last() noexcept { return operator[](_size - 1u); }

  [[nodiscard]]
  BL_INLINE const T& last() const noexcept { return operator[](_size - 1u); }

  //! Returns a view of all items, which is only valid until the vector grows.
  [[nodiscard]]
  BL_INLINE Span<const T> as_span() const noexcept { return Span<const T>(_data, _size); }

  //! \}

  //! \name C++ Compatibility
  //! \{

  BL_INLINE T* begin() noexcept { return _data; }
  BL_INLINE T* end() noexcept { return _data + _size; }

  BL_INLINE const T* begin() const noexcept { return _data; }
  BL_INLINE const T* end() const noexcept { return _data + _size; }

  //! \}

  //! \name Utilities
  //! \{

  BL_INLINE void swap(ArenaVector& other) noexcept {
    Internal::swap(_data, other._data);
    Internal::swap(_size, other._size);
    Internal::swap(_capacity, other._capacity);
  }

  //! Removes all items, but keeps the memory.
  BL_INLINE void clear() noexcept { _size = 0; }

  //! Forgets the memory as well, must be called if the arena was reset.
  BL_INLINE void reset() noexcept {
    _data = nullptr;
    _size = 0;
    _capacity = 0;
  }

  BL_INLINE void truncate(size_t new_size) noexcept { _size = bl_min(_size, new_size); }

  //! \}

  //! \name Memory Management
  //! \{

  //! Makes sure that the vector can hold `n` items in total without growing.
  [[nodiscard]]
  BL_INLINE BLResult reserve(ArenaAllocator* allocator, size_t n) noexcept {
    return n <= _capacity ? BLResult(BL_SUCCESS) : _reallocate(allocator, n);
  }

  //! Changes the size to `new_size`, new items are copies of `value`.
  [[nodiscard]]
  BL_INLINE BLResult resize(ArenaAllocator* allocator, size_t new_size, const T& value) noexcept {
    T value_copy(value);
    BL_PROPAGATE(reserve(allocator, new_size));

    for (size_t i = _size; i < new_size; i++) {
      _data[i] = value_copy;
    }

    _size = new_size;
    return BL_SUCCESS;
  }

  //! \}

  //! \name Item Manipulation
  //! \{

  [[nodiscard]]
  BL_INLINE BLResult append(ArenaAllocator* allocator, const T& item) noexcept {
    // It's fine if `item` is part of this vector as growing doesn't invalidate the previous data.
    if (BL_UNLIKELY(_size == _capacity)) {
      BL_PROPAGATE(_grow(allocator, 1u));
    }

    append_unsafe(item);
    return BL_SUCCESS;
  }

  //! Appends an item without checking the capacity, which must have been reserved.
  BL_INLINE void append_unsafe(const T& item) noexcept {
    BL_ASSERT(_size < _capacity);
    memcpy(static_cast<void*>(_data + _size), &item, sizeof(T));
    _size++;
  }

  //! Appends `n` items, which must not be part of this vector.
  [[nodiscard]]
  BL_INLINE BLResult append_data(ArenaAllocator* allocator, const T* items, size_t n) noexcept {
    if (n == 0) {
      return BL_SUCCESS;
    }

    if (n > _capacity - _size) {
      BL_PROPAGATE(_grow(allocator, n));
    }

    memcpy(static_cast<void*>(_data + _size), items, n * sizeof(T));
    _size += n;
    return BL_SUCCESS;
  }

  //! Inserts an item before the item at `index`, or at the end if `index` equals size.
  [[nodiscard]]
  BL_INLINE BLResult insert(ArenaAllocator* allocator, size_t index, const T& item) noexcept {
    BL_ASSERT(index <= _size);

    T item_copy(item);
    if (BL_UNLIKELY(_size == _capacity)) {
      BL_PROPAGATE(_grow(allocator, 1u));
    }

    T* dst = _data + index;
    memmove(static_cast<void*>(dst + 1), dst, (_size - index) * sizeof(T));
    memcpy(static_cast<void*>(dst), &item_copy, sizeof(T));
    _size++;
    return BL_SUCCESS;
  }

  BL_INLINE void remove_at(size_t index) noexcept {
    BL_ASSERT(index < _size);

    T* dst = _data + index;
    _size--;
    memmove(static_cast<void*>(dst), dst + 1, (_size - index) * sizeof(T));
  }

  [[nodiscard]]
  BL_INLINE T pop() noexcept {
    BL_ASSERT(_size > 0);
    return _data[--_size];
  }

  //! \}

  //! \cond INTERNAL
  //! \name Internal
  //! \{

  //! Makes space for at least `n` more items, so that appending one by one is amortized constant.
  [[nodiscard]]
  BL_NOINLINE BLResult _grow(ArenaAllocator* allocator, size_t n) noexcept {
    if (BL_UNLIKELY(n > kMaxCapacity - _size)) {
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
    }

    size_t min_capacity = bl_max(_size + n, kMinCapacity);
    return _reallocate(allocator, bl_max(min_capacity, bl_min(_capacity * 2u, kMaxCapacity)));
  }

  [[nodiscard]]
  BL_NOINLINE BLResult _reallocate(ArenaAllocator* allocator, size_t new_capacity) noexcept {
    BL_ASSERT(new_capacity > _capacity);

    if (BL_UNLIKELY(new_capacity > kMaxCapacity)) {
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
    }

    // Extend the memory in place if nothing else was allocated after it.
    size_t extra_size = (new_capacity - _capacity) * sizeof(T);
    if (_data && allocator->ptr<T>() == _data + _capacity && extra_size <= allocator->remaining_size()) {
      axl::maybe_unused(allocator->alloc_no_check(extra_size));
      _capacity = new_capacity;
      return BL_SUCCESS;
    }

    // `ArenaAllocator` makes blocks for large requests exactly as large as necessary. If the end of a block is not aligned,
    // the next allocation that has to be aligned starts after it.
    T* new_data = allocator->alloc_t<T>(axl::align_up(new_capacity * sizeof(T), kMinSizeAlignment));
    if (BL_UNLIKELY(!new_data)) {
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
    }

    if (_size) {
      memcpy(static_cast<void*>(new_data), _data, _size * sizeof(T));
    }

    _data = new_data;
    _capacity = new_capacity;
    return BL_SUCCESS;
  }

  //! \}
  //! \endcond
};

} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_AXL_ARENA_VECTOR_P_H_INCLUDED
