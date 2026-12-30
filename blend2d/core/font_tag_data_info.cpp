// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>
#include <blend2d/core/font_tag_data_info_p.h>

namespace bl {
namespace FontTagData {

// Sort by feature ID so iterating the presence bits yields features in tag order.
constexpr uint8_t feature_bit_id_to_feature_id_table[kFeatureBitCount] = {
  uint8_t(FeatureId::kAFRC),
  uint8_t(FeatureId::kC2PC),
  uint8_t(FeatureId::kC2SC),
  uint8_t(FeatureId::kCALT),
  uint8_t(FeatureId::kCASE),
  uint8_t(FeatureId::kCHWS),
  uint8_t(FeatureId::kCLIG),
  uint8_t(FeatureId::kCPCT),
  uint8_t(FeatureId::kCPSP),
  uint8_t(FeatureId::kDLIG),
  uint8_t(FeatureId::kDNOM),
  uint8_t(FeatureId::kEXPT),
  uint8_t(FeatureId::kFALT),
  uint8_t(FeatureId::kFRAC),
  uint8_t(FeatureId::kFWID),
  uint8_t(FeatureId::kHALT),
  uint8_t(FeatureId::kHIST),
  uint8_t(FeatureId::kHLIG),
  uint8_t(FeatureId::kHWID),
  uint8_t(FeatureId::kJALT),
  uint8_t(FeatureId::kKERN),
  uint8_t(FeatureId::kLIGA),
  uint8_t(FeatureId::kLNUM),
  uint8_t(FeatureId::kONUM),
  uint8_t(FeatureId::kORDN),
  uint8_t(FeatureId::kPALT),
  uint8_t(FeatureId::kPCAP),
  uint8_t(FeatureId::kPNUM),
  uint8_t(FeatureId::kPWID),
  uint8_t(FeatureId::kQWID),
  uint8_t(FeatureId::kRUBY),
  uint8_t(FeatureId::kSINF),
  uint8_t(FeatureId::kSMCP),
  uint8_t(FeatureId::kSS01),
  uint8_t(FeatureId::kSS02),
  uint8_t(FeatureId::kSS03),
  uint8_t(FeatureId::kSS04),
  uint8_t(FeatureId::kSS05),
  uint8_t(FeatureId::kSS06),
  uint8_t(FeatureId::kSS07),
  uint8_t(FeatureId::kSS08),
  uint8_t(FeatureId::kSS09),
  uint8_t(FeatureId::kSS10),
  uint8_t(FeatureId::kSS11),
  uint8_t(FeatureId::kSS12),
  uint8_t(FeatureId::kSS13),
  uint8_t(FeatureId::kSS14),
  uint8_t(FeatureId::kSS15),
  uint8_t(FeatureId::kSS16),
  uint8_t(FeatureId::kSS17),
  uint8_t(FeatureId::kSS18),
  uint8_t(FeatureId::kSS19),
  uint8_t(FeatureId::kSS20),
  uint8_t(FeatureId::kSUBS),
  uint8_t(FeatureId::kSUPS),
  uint8_t(FeatureId::kTITL),
  uint8_t(FeatureId::kTNAM),
  uint8_t(FeatureId::kTNUM),
  uint8_t(FeatureId::kTWID),
  uint8_t(FeatureId::kUNIC),
  uint8_t(FeatureId::kVALT),
  uint8_t(FeatureId::kVKRN),
  uint8_t(FeatureId::kVPAL),
  uint8_t(FeatureId::kZERO)
};

static_assert([]() noexcept {
  for (size_t i = 1; i < kFeatureBitCount; i++) {
    if (feature_bit_id_to_feature_id_table[i - 1u] >= feature_bit_id_to_feature_id_table[i])
      return false;
  }
  return true;
}(), "Feature bits must be sorted by feature ID");

struct FeatureInfoTableGen {
  static consteval uint8_t bit_id_for_feature(size_t id) noexcept {
    for (uint8_t bit_id = 0; bit_id < kFeatureBitCount; bit_id++) {
      if (feature_bit_id_to_feature_id_table[bit_id] == id)
        return bit_id;
    }
    return uint8_t(kInvalidFeatureBitId);
  }

  static consteval FeatureInfo value(size_t id) noexcept {
    return FeatureInfo {
      // Enabled by default:
      uint8_t(id == uint32_t(FeatureId::kCALT) ? 1u :
              id == uint32_t(FeatureId::kCLIG) ? 1u :
              id == uint32_t(FeatureId::kCPSP) ? 1u :
              id == uint32_t(FeatureId::kKERN) ? 1u :
              id == uint32_t(FeatureId::kLIGA) ? 1u :
              id == uint32_t(FeatureId::kOPBD) ? 1u :
              id == uint32_t(FeatureId::kRVRN) ? 1u :
              0u),

      // User control:
      uint8_t(id == uint32_t(FeatureId::kAALT) ? 1u :
              id == uint32_t(FeatureId::kAFRC) ? 1u :
              id == uint32_t(FeatureId::kC2PC) ? 1u :
              id == uint32_t(FeatureId::kC2SC) ? 1u :
              id == uint32_t(FeatureId::kCALT) ? 1u :
              id == uint32_t(FeatureId::kCASE) ? 1u :
              id == uint32_t(FeatureId::kCHWS) ? 1u :
              id == uint32_t(FeatureId::kCLIG) ? 1u :
              id == uint32_t(FeatureId::kCPCT) ? 1u :
              id == uint32_t(FeatureId::kCPSP) ? 1u :
              id == uint32_t(FeatureId::kCSWH) ? 1u :
              id >= uint32_t(FeatureId::kCV01) && id <= uint32_t(FeatureId::kCV99) ? 1u :
              id == uint32_t(FeatureId::kDLIG) ? 1u :
              id == uint32_t(FeatureId::kDNOM) ? 1u :
              id == uint32_t(FeatureId::kEXPT) ? 1u :
              id == uint32_t(FeatureId::kFALT) ? 1u :
              id == uint32_t(FeatureId::kFRAC) ? 1u :
              id == uint32_t(FeatureId::kFWID) ? 1u :
              id == uint32_t(FeatureId::kHALT) ? 1u :
              id == uint32_t(FeatureId::kHIST) ? 1u :
              id == uint32_t(FeatureId::kHKNA) ? 1u :
              id == uint32_t(FeatureId::kHLIG) ? 1u :
              id == uint32_t(FeatureId::kHNGL) ? 1u :
              id == uint32_t(FeatureId::kHOJO) ? 1u :
              id == uint32_t(FeatureId::kHWID) ? 1u :
              id == uint32_t(FeatureId::kJALT) ? 1u :
              id == uint32_t(FeatureId::kJP04) ? 1u :
              id == uint32_t(FeatureId::kJP78) ? 1u :
              id == uint32_t(FeatureId::kJP83) ? 1u :
              id == uint32_t(FeatureId::kJP90) ? 1u :
              id == uint32_t(FeatureId::kKERN) ? 1u :
              id == uint32_t(FeatureId::kLFBD) ? 1u :
              id == uint32_t(FeatureId::kLIGA) ? 1u :
              id == uint32_t(FeatureId::kLNUM) ? 1u :
              id == uint32_t(FeatureId::kMGRK) ? 1u :
              id == uint32_t(FeatureId::kNALT) ? 1u :
              id == uint32_t(FeatureId::kNLCK) ? 1u :
              id == uint32_t(FeatureId::kONUM) ? 1u :
              id == uint32_t(FeatureId::kOPBD) ? 1u :
              id == uint32_t(FeatureId::kORDN) ? 1u :
              id == uint32_t(FeatureId::kORNM) ? 1u :
              id == uint32_t(FeatureId::kPALT) ? 1u :
              id == uint32_t(FeatureId::kPCAP) ? 1u :
              id == uint32_t(FeatureId::kPKNA) ? 1u :
              id == uint32_t(FeatureId::kPNUM) ? 1u :
              id == uint32_t(FeatureId::kPWID) ? 1u :
              id == uint32_t(FeatureId::kQWID) ? 1u :
              id == uint32_t(FeatureId::kRAND) ? 1u :
              id == uint32_t(FeatureId::kRTBD) ? 1u :
              id == uint32_t(FeatureId::kRUBY) ? 1u :
              id == uint32_t(FeatureId::kSALT) ? 1u :
              id == uint32_t(FeatureId::kSINF) ? 1u :
              id == uint32_t(FeatureId::kSMCP) ? 1u :
              id == uint32_t(FeatureId::kSMPL) ? 1u :
              id >= uint32_t(FeatureId::kSS01) && id <= uint32_t(FeatureId::kSS20) ? 1u :
              id == uint32_t(FeatureId::kSUBS) ? 1u :
              id == uint32_t(FeatureId::kSUPS) ? 1u :
              id == uint32_t(FeatureId::kSWSH) ? 1u :
              id == uint32_t(FeatureId::kTITL) ? 1u :
              id == uint32_t(FeatureId::kTNAM) ? 1u :
              id == uint32_t(FeatureId::kTNUM) ? 1u :
              id == uint32_t(FeatureId::kTRAD) ? 1u :
              id == uint32_t(FeatureId::kTWID) ? 1u :
              id == uint32_t(FeatureId::kUNIC) ? 1u :
              id == uint32_t(FeatureId::kVHAL) ? 1u :
              id == uint32_t(FeatureId::kVKNA) ? 1u :
              id == uint32_t(FeatureId::kVKRN) ? 1u :
              id == uint32_t(FeatureId::kVPAL) ? 1u :
              id == uint32_t(FeatureId::kVRT2) ? 1u :
              id == uint32_t(FeatureId::kVRTR) ? 1u :
              id == uint32_t(FeatureId::kZERO) ? 1u :
              0u),

      bit_id_for_feature(id)
    };
  }
};

BL_CONSTEXPR_TABLE(feature_info_table, FeatureInfoTableGen, FeatureInfo, kFeatureIdCount + 1u);

} // {FontTagData}
} // {bl}
