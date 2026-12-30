// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_COVERAGE_SET_H_INCLUDED
#define BLEND2D_CORE_COVERAGE_SET_H_INCLUDED

#include <blend2d/core/object.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/span.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLCoverageSet - C API
//! \{

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_coverage_set_init(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_init_move(BLCoverageSetCore* self, BLCoverageSetCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_init_weak(BLCoverageSetCore* self, const BLCoverageSetCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_init_range(BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_destroy(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_reset(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_assign_move(BLCoverageSetCore* self, BLCoverageSetCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_assign_weak(BLCoverageSetCore* self, const BLCoverageSetCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_assign_deep(BLCoverageSetCore* self, const BLCoverageSetCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_assign_range(BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_is_empty(const BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_coverage_set_get_page_count(const BLCoverageSetCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API size_t BL_CDECL bl_coverage_set_get_page_capacity(const BLCoverageSetCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API bool BL_CDECL bl_coverage_set_get_range(const BLCoverageSetCore* self, uint32_t* range_start_out, uint32_t* range_end_out) BL_NOEXCEPT_C;
BL_API uint32_t BL_CDECL bl_coverage_set_get_cardinality(const BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API uint32_t BL_CDECL bl_coverage_set_get_cardinality_in_range(const BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_contains(const BLCoverageSetCore* self, uint32_t index) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_contains_in_range(const BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_equals(const BLCoverageSetCore* a, const BLCoverageSetCore* b) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_subsumes(const BLCoverageSetCore* a, const BLCoverageSetCore* b) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_coverage_set_intersects(const BLCoverageSetCore* a, const BLCoverageSetCore* b) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_clear(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_shrink(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_optimize(BLCoverageSetCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_chop(BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_add(BLCoverageSetCore* self, uint32_t index) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_add_range(BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_add_ranges(BLCoverageSetCore* self, const BLCoverageSetRange* range_data, size_t range_count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_remove(BLCoverageSetCore* self, uint32_t index) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_remove_range(BLCoverageSetCore* self, uint32_t range_start, uint32_t range_end) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_remove_ranges(BLCoverageSetCore* self, const BLCoverageSetRange* range_data, size_t range_count) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_coverage_set_combine(BLCoverageSetCore* dst, const BLCoverageSetCore* a, const BLCoverageSetCore* b, BLBooleanOp op) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! Coverage set [C API].
struct BLCoverageSetCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLCoverageSet, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_COVERAGE_SET,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

//! \}

//! \cond INTERNAL
//! \name BLCoverageSet - Internals
//! \{

#ifdef __cplusplus
//! Coverage set [C Impl].
struct BLCoverageSetImpl {
  //! Page indices or special indices for the master-planes.
  uint16_t mp_offsets[34];
  //! Padding that makes the header size a multiple of 16 bytes.
  uint8_t reserved[12];
};
#endif // __cplusplus

//! \}
//! \endcond

//! \}

//! \addtogroup bl_containers
//! \{

//! \name BLCoverageSet - C/C++ API
//! \{

//! Range to be used with \ref BLCoverageSet container, defined as `[start, end)` (end is exclusive).
struct BLCoverageSetRange {
  uint32_t start;
  uint32_t end;
};

//! \}

//! \name BLCoverageSet - C++ API
//! \{
#ifdef __cplusplus

//! Coverage set [C++ API].
//!
//! A coverage set is a bit set for indices in `[0, 0x110000)`. Add decoded Unicode code points to collect the
//! distinct code points in a text, or add glyph indices to track which glyphs are used. A set can also represent
//! all code points supported by a font face. Use \ref BLFontFace::get_cmap_coverage() to obtain that coverage.
//!
//! Each allocated page is 128 bytes and holds either a master-plane directory or a sub-plane bitmap. The
//! directory stores the indices and cardinalities of its 32 sub-planes. A bitmap page needs the corresponding
//! directory page. For example, text entirely within the Basic Multilingual Plane (BMP) needs at most two
//! directory pages to cover all 64 sub-planes in that part of the index space.
//!
//! Empty and full planes can use special indices that require no page for the plane itself. This saves space
//! for sparse sets and sets that contain long ranges. Representing a single contiguous range can require bitmap
//! pages for up to two partial sub-planes, one at each end.
class BLCoverageSet final : public BLCoverageSetCore {
public:
  //! \cond INTERNAL
  //! Object layout used by \ref BLCoverageSet.
  struct alignas(BLObjectDetail) Layout {
    //! Extent of the master-plane scan, including any gaps.
    uint16_t mp_count;
    //! Number of pages in use (a single page can be used for either a master-plane header or plane-data itself).
    uint16_t page_count;
    //! Number of allocated pages (capacity of the container in page units).
    uint16_t page_capacity;
    //! Head of the free-page list. Allocation reuses pages from this list first.
    uint16_t page_free_list;

    //! Pointer to \ref BLCoverageSetImpl data.
    BLObjectDetail::Ptr64<BLCoverageSetImpl> impl;

    //! Reserved, currently set to zero.
    uint16_t reserved[7];
    //! Aliases with `BLObjectDetail::type_byte` (not much reasons to access `type_byte` via this member).
    uint8_t type_byte;
    //! Aliases with `BLObjectDetail::meta_byte` (not much reasons to access `meta_byte` via this member).
    uint8_t meta_byte;
  };

  static_assert(sizeof(Layout) == sizeof(BLObjectDetail));
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  //! Creates an empty coverage set backed by the shared default implementation.
  BL_INLINE BLCoverageSet() noexcept {
    bl_coverage_set_init(this);
  }

  //! Moves the coverage set from `other` into this instance and resets `other`.
  BL_INLINE BLCoverageSet(BLCoverageSet&& other) noexcept {
    bl_coverage_set_init_move(this, &other);
  }

  //! Creates a weak copy of `other`. The two instances initially share the same data.
  BL_INLINE BLCoverageSet(const BLCoverageSet& other) noexcept {
    bl_coverage_set_init_weak(this, &other);
  }

  //! Destroys the coverage set container.
  BL_INLINE ~BLCoverageSet() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_coverage_set_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  //! Returns `true` if the coverage set contains at least one set bit.
  //!
  //! This is the inverse of \ref is_empty().
  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return !is_empty(); }

  //! Move assignment.
  //!
  //! When the source and destination are distinct, this resets `other` to its default-constructed state.
  BL_INLINE BLCoverageSet& operator=(BLCoverageSet&& other) noexcept {
    bl_coverage_set_assign_move(this, &other);
    return *this;
  }

  //! Copy assignment. Shares the data held by `other`.
  BL_INLINE BLCoverageSet& operator=(const BLCoverageSet& other) noexcept {
    bl_coverage_set_assign_weak(this, &other);
    return *this;
  }

  //! Tests whether this coverage set and `other` have the same bits set.
  BL_INLINE_NODEBUG bool operator==(const BLCoverageSet& other) const noexcept { return  equals(other); }
  //! Tests whether this coverage set and `other` differ in any bit.
  BL_INLINE_NODEBUG bool operator!=(const BLCoverageSet& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  //! Clears the content of the coverage set and releases its data.
  //!
  //! After reset the container is in its default-constructed state.
  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_coverage_set_reset(this); }

  //! Swaps the content of this coverage set with `other`.
  BL_INLINE_NODEBUG void swap(BLCoverageSetCore& other) noexcept { _d.swap(other._d); }

  //! \}

  //! \name Accessors
  //! \{

  //! Tests whether the coverage set is empty (has no bits set to 1).
  //!
  //! Returns `true` if the container's cardinality is zero.
  BL_INLINE_NODEBUG bool is_empty() const noexcept {
    return bl_coverage_set_is_empty(this);
  }

  //! Returns the number of pages used by the coverage set.
  //!
  //! An empty set can have pages in use, and a set containing only implicit full master-planes can use zero
  //! pages. Use \ref is_empty() to test whether the set is empty.
  BL_INLINE_NODEBUG size_t page_count() const noexcept { return _d.layout<Layout>().page_count; }

  //! Returns the number of pages the coverage set has allocated.
  //!
  //! Each page holds 128 bytes for a master-plane directory or a sub-plane bitmap.
  BL_INLINE_NODEBUG size_t page_capacity() const noexcept { return _d.layout<Layout>().page_capacity; }

  //! Writes the lowest set index to `range_start_out` and one past the highest set index to `range_end_out`.
  //!
  //! Returns `true` for a nonempty set. The resulting half-open interval can contain gaps. For an empty set,
  //! writes zero to both outputs and returns `false`.
  BL_INLINE bool get_range(uint32_t* range_start_out, uint32_t* range_end_out) const noexcept {
    return bl_coverage_set_get_range(this, range_start_out, range_end_out);
  }

  //! Returns the number of bits set in the coverage set.
  BL_INLINE uint32_t cardinality() const noexcept {
    return bl_coverage_set_get_cardinality(this);
  }

  //! Returns the number of bits set in `[range_start, range_end)`.
  BL_INLINE uint32_t cardinality_in_range(uint32_t range_start, uint32_t range_end) const noexcept {
    return bl_coverage_set_get_cardinality_in_range(this, range_start, range_end);
  }

  //! \}

  //! \name Equality & Comparison
  //! \{

  //! Tests whether this coverage set and `other` contain the same indices, regardless of page representation.
  //!
  //! For example, two sets are equal if their common master-planes contain the same bits and any extra
  //! master-planes are empty.
  BL_INLINE bool equals(const BLCoverageSetCore& other) const noexcept {
    return bl_coverage_set_equals(this, &other);
  }

  //! \}

  //! \name Test Operations
  //! \{

  //! Returns whether the bit at `index` is set.
  BL_INLINE bool contains(uint32_t index) const noexcept {
    return bl_coverage_set_contains(this, index);
  }

  //! Returns whether at least one bit is set in `[range_start, range_end)`.
  BL_INLINE bool contains_in_range(uint32_t range_start, uint32_t range_end) const noexcept {
    return bl_coverage_set_contains_in_range(this, range_start, range_end);
  }

  //! Returns whether this coverage set subsumes `other`.
  BL_INLINE bool subsumes(const BLCoverageSetCore& other) const noexcept {
    return bl_coverage_set_subsumes(this, &other);
  }

  //! Returns whether this coverage set intersects with `other` (which means they have bits in common).
  BL_INLINE bool intersects(const BLCoverageSetCore& other) const noexcept {
    return bl_coverage_set_intersects(this, &other);
  }

  //! \}

  //! \name Content Manipulation
  //! \{

  //! Performs move assignment and returns a `BLResult`. The corresponding `operator=` returns `*this` by reference.
  //!
  //! \remarks This function always succeeds and returns \ref BL_SUCCESS.
  BL_INLINE BLResult assign(BLCoverageSetCore&& other) noexcept {
    return bl_coverage_set_assign_move(this, &other);
  }

  //! Performs copy assignment and returns a `BLResult`. The corresponding `operator=` returns `*this` by reference.
  //!
  //! \remarks This function always succeeds and returns \ref BL_SUCCESS.
  BL_INLINE BLResult assign(const BLCoverageSetCore& other) noexcept {
    return bl_coverage_set_assign_weak(this, &other);
  }

  //! Assigns a deep copy of `other`.
  BL_INLINE BLResult assign_deep(const BLCoverageSetCore& other) noexcept {
    return bl_coverage_set_assign_deep(this, &other);
  }

  //! Replaces the contents with the bits in `[range_start, range_end)`, with `range_end` capped at `0x110000`.
  //!
  //! Clears the previous contents before adding the range. If `range_start` is at or above the capped end, the
  //! set is left empty.
  //! If adding the range fails, the previous contents have already been discarded.
  BL_INLINE BLResult assign_range(uint32_t range_start, uint32_t range_end) noexcept {
    return bl_coverage_set_assign_range(this, range_start, range_end);
  }

  //! Clears the content of the coverage set without releasing its dynamically allocated data, when possible.
  //!
  //! A set with shared storage switches to the default empty representation. A set with unique storage retains
  //! its capacity for later operations.
  BL_INLINE BLResult clear() noexcept {
    return bl_coverage_set_clear(this);
  }

  //! Shrinks the coverage set by using special indices for empty and full master-planes and sub-planes.
  //!
  //! An empty set resets to its default representation. If a nonempty set needs fewer pages than its current
  //! capacity, this allocates smaller storage and copies the retained pages consecutively. If the required
  //! page count already matches capacity, it returns immediately.
  BL_INLINE BLResult shrink() noexcept {
    return bl_coverage_set_shrink(this);
  }

  //! Replaces empty or full master-planes and sub-planes with their built-in representations where possible.
  //!
  //! A mutable set returns the freed pages to its own free list for reuse, which is useful when more edits are
  //! expected. A shared set uses \ref shrink().
  BL_INLINE BLResult optimize() noexcept {
    return bl_coverage_set_optimize(this);
  }

  //! Keeps only bits in `[range_start, range_end)`. An empty or reversed interval clears the set.
  BL_INLINE BLResult chop(uint32_t range_start, uint32_t range_end) noexcept {
    return bl_coverage_set_chop(this, range_start, range_end);
  }

  //! Removes all bits at or above `range_end`.
  //!
  //! \remarks This operation does the same as `chop(0, range_end)`.
  BL_INLINE BLResult truncate(uint32_t range_end) noexcept {
    return bl_coverage_set_chop(this, 0, range_end);
  }

  //! Sets the bit at `index`.
  //!
  //! Returns \ref BL_ERROR_INVALID_VALUE if `index` is `0x110000` or higher.
  BL_INLINE BLResult add(uint32_t index) noexcept {
    return bl_coverage_set_add(this, index);
  }

  //! Sets the bits in `[range_start, range_end)`.
  //!
  //! Caps `range_end` at `0x110000` and ignores the range if it is empty after clamping. Returns
  //! \ref BL_ERROR_OUT_OF_MEMORY if allocation fails.
  BL_INLINE BLResult add_range(uint32_t range_start, uint32_t range_end) noexcept {
    return bl_coverage_set_add_range(this, range_start, range_end);
  }

  //! \overload
  BL_INLINE BLResult add_range(BLCoverageSetRange range) noexcept {
    return bl_coverage_set_add_range(this, range.start, range.end);
  }

  //! Sets the bits in each half-open interval in `ranges`.
  //!
  //! Caps each range end at `0x110000` and ignores ranges that are empty after clamping. Returns
  //! \ref BL_ERROR_OUT_OF_MEMORY if allocation fails.
  BL_INLINE BLResult add_ranges(BLSpanConvertible<const BLCoverageSetRange> auto&& ranges) noexcept {
    return bl_coverage_set_add_ranges(this, ranges.data(), ranges.size());
  }

  //! \overload
  BL_INLINE BLResult add_ranges(const BLCoverageSetRange* range_data, size_t range_count) noexcept {
    return bl_coverage_set_add_ranges(this, range_data, range_count);
  }

  //! Clears the bit at `index`.
  //!
  //! Returns \ref BL_ERROR_INVALID_VALUE if `index` is `0x110000` or higher.
  BL_INLINE BLResult remove(uint32_t index) noexcept {
    return bl_coverage_set_remove(this, index);
  }

  //! Clears the bits in `[range_start, range_end)`.
  //!
  //! Caps `range_end` at `0x110000` and ignores the range if it is empty after clamping. Returns
  //! \ref BL_ERROR_OUT_OF_MEMORY if allocation fails.
  BL_INLINE BLResult remove_range(uint32_t range_start, uint32_t range_end) noexcept {
    return bl_coverage_set_remove_range(this, range_start, range_end);
  }

  //! \overload
  BL_INLINE BLResult remove_range(BLCoverageSetRange range) noexcept {
    return bl_coverage_set_remove_range(this, range.start, range.end);
  }

  //! Clears the bits in each half-open interval in `ranges`.
  //!
  //! Caps each range end at `0x110000` and ignores ranges that are empty after clamping. Returns
  //! \ref BL_ERROR_OUT_OF_MEMORY if allocation fails.
  BL_INLINE BLResult remove_ranges(BLSpanConvertible<const BLCoverageSetRange> auto&& ranges) noexcept {
    return bl_coverage_set_remove_ranges(this, ranges.data(), ranges.size());
  }

  //! \overload
  BL_INLINE BLResult remove_ranges(const BLCoverageSetRange* range_data, size_t range_count) noexcept {
    return bl_coverage_set_remove_ranges(this, range_data, range_count);
  }

  //! Combines this coverage set and `other` using the given boolean `op`.
  BL_INLINE BLResult combine(const BLCoverageSetCore& other, BLBooleanOp op) noexcept {
    return bl_coverage_set_combine(this, this, &other, op);
  }

  //! Combines `a` and `b` coverage sets using the given boolean `op` and stores the result into `dst`.
  static BL_INLINE BLResult combine(BLCoverageSetCore& dst, const BLCoverageSetCore& a, const BLCoverageSetCore& b, BLBooleanOp op) noexcept {
    return bl_coverage_set_combine(&dst, &a, &b, op);
  }

  //! \}
};

#endif

//! \}
//! \}

#endif // BLEND2D_CORE_COVERAGE_SET_H_INCLUDED
