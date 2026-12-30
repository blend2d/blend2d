// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_COVERAGE_SET_P_H_INCLUDED
#define BLEND2D_CORE_COVERAGE_SET_P_H_INCLUDED

#include <blend2d/axl/commons.h>
#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/coverage_set.h>
#include <blend2d/core/object_layer_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl::CoverageSetDetail {

enum class PageIndex : size_t {};

//! The Unicode code point space is `[0, kMaxSize)` (1,114,112 code points).
//!
//! Values at or above `kMaxSize` are outside the supported index range.
static constexpr uint32_t kMaxSize = 0x110000u;
//! Size in bytes of a master-plane directory page or a sub-plane bitmap page.
static constexpr uint32_t kPageSize = 128u;

//! A master-plane covers `kMPBitCount` consecutive code points (32,768).
static constexpr uint32_t kMPBitCount = 0x8000u;
//! A bit-mask derived from \ref kMPBitCount.
static constexpr uint32_t kMPBitMask = kMPBitCount - 1u;
//! Shift to convert a code point to a master-plane index.
static constexpr uint32_t kMPBitShift = axl::ctz_const(kMPBitCount);
//! Number of master-planes required to cover the whole Unicode space (34).
static constexpr uint32_t kMPCount = kMaxSize / kMPBitCount;

//! A sub-plane covers 1,024 consecutive code points.
static constexpr uint32_t kSPBitCount = kPageSize * 8u;
//! A bit-mask derived from \ref kSPBitCount.
static constexpr uint32_t kSPBitMask = kSPBitCount - 1u;

//! Shift to obtain the sub-plane ordinal across the entire code point space.
static constexpr uint32_t kSPShift = axl::ctz_const(kSPBitCount);
//! Mask applied to the sub-plane ordinal to obtain its index within a master-plane.
static constexpr uint32_t kSPMask = (kMPBitCount >> kSPShift) - 1u;
//! Number of sub-planes for each master-plane (32).
static constexpr uint32_t kSPPerMP = kMPBitCount / kSPBitCount;

static constexpr uint32_t kBWCount = kSPBitCount / axl::bit_size_of<BLBitWord>;
static constexpr uint32_t kBWMask = kBWCount - 1u;

//! Maximum number of pages the container can possibly use (1122):
//!  - 1 page for each master-plane (kMPCount)
//!  - 32 sub-plane pages for each master-plane (kSPPerMP * kMPCount)
static constexpr uint32_t kMaxPageCapacity = kMPCount + kSPPerMP * kMPCount;

//! Flag bit in a master-plane or sub-plane page index. Use \ref is_page_special() to test it.
static constexpr uint16_t kPageSpecial = 0x0800u;
//! Master-plane or sub-plane special page index that describes a zero plane (all bits are 0 in the whole master/sub-plane).
static constexpr uint16_t kPageZero = kPageSpecial + 0u;
//! Master-plane or sub-plane special page index that describes a full plane (all bits are 1 in the whole master/sub-plane).
static constexpr uint16_t kPageFull = kPageSpecial + 1u;

//! Sentinel that marks the end of the free-page list or an empty list.
static constexpr uint16_t kUnassignedPage = 0xFFFFu;

static bool BL_INLINE_NODEBUG is_page_special(PageIndex page_index) noexcept { return (static_cast<size_t>(page_index) & kPageSpecial) != 0u; }
static bool BL_INLINE_NODEBUG is_page_zero(PageIndex page_index) noexcept { return static_cast<size_t>(page_index) == kPageZero; }
static bool BL_INLINE_NODEBUG is_page_full(PageIndex page_index) noexcept { return static_cast<size_t>(page_index) == kPageFull; }

using Layout = BLCoverageSet::Layout;

struct MasterPlane {
  //! For each sub-plane, the high 12 bits encode its page index, which can be a special index. The low four bits
  //! store the high four bits of its cardinality.
  uint16_t sp_page_hi[kSPPerMP];
  //! Low eight bits of each sub-plane cardinality.
  uint8_t sp_card_lo[kSPPerMP];
  //! Bit-mask of dense planes in this master-plane.
  uint32_t sp_dense_mask;
  //! Bit mask of full sub-planes represented by the special full index. These sub-planes occupy no page,
  //! so their bits are disjoint from `sp_dense_mask`.
  uint32_t sp_filled_mask;
  //! Master-plane cardinality - sum of cardinalities of each sub-plane.
  uint32_t mp_cardinality;
  //! Unused bytes at the moment.
  uint8_t unused[20];
};

struct SubPlane {
  BLBitWord bits[kBWCount];
};

struct FreePlane {
  uint16_t next_page;
  uint16_t reserved[64 - 1];
};

} // {bl::CoverageSetDetail}

namespace bl {

template<>
struct ObjectDispatchInfo<BLCoverageSetCore> {
  using ImplType = BLCoverageSetImpl;

  static constexpr bool kHasInitSSO = false;
  static constexpr size_t kImplDataOffset = 0;

  static BL_INLINE BLResult free_object(BLCoverageSetCore* self, ImplType* impl) noexcept {
    axl::maybe_unused(self);
    return ObjectLayer::dealloc_impl(impl);
  }
};

} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_COVERAGE_SET_P_H_INCLUDED
