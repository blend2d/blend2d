// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_TAG_DATA_INFO_P_H_INCLUDED
#define BLEND2D_CORE_FONT_TAG_DATA_INFO_P_H_INCLUDED

#include <blend2d/axl/lookuptable_p.h>
#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/font_tag_data_ids_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

//! \namespace bl::FontTagData
//! Namespace that provides private information regarding font features.

namespace bl {
namespace FontTagData {

static constexpr uint32_t kFeatureBitCount = 64;

//! Marker for a known feature without a bit in the inline settings representation.
static constexpr uint32_t kInvalidFeatureBitId = kFeatureBitCount;

struct FeatureInfo {
  uint8_t enabled_by_default : 1;
  uint8_t user_control : 1;
  uint8_t bit_id;

  BL_INLINE bool has_bit_id() const noexcept { return bit_id != kInvalidFeatureBitId; }
};

//! Feature metadata indexed by ID, with a final entry at `kFeatureIdCount` for unrecognized tags.
extern const LookupTable<FeatureInfo, kFeatureIdCount + 1u> feature_info_table;

extern const uint8_t feature_bit_id_to_feature_id_table[kFeatureBitCount];

//! Looks up the feature for an assigned bit ID in `[0, kFeatureBitCount)`.
static BL_INLINE FeatureId feature_bit_id_to_feature_id(size_t bit_id) noexcept {
  BL_ASSERT(bit_id < kFeatureBitCount);
  return FeatureId(feature_bit_id_to_feature_id_table[bit_id]);
}

//! Returns the inline bit ID of a known feature, or `kInvalidFeatureBitId` if it has no assigned bit.
static BL_INLINE uint32_t feature_id_to_feature_bit_id(FeatureId feature_id) noexcept {
  BL_ASSERT(size_t(feature_id) < kFeatureIdCount);
  return feature_info_table[size_t(feature_id)].bit_id;
}

} // {FontTagData}
} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_FONT_TAG_DATA_INFO_P_H_INCLUDED
