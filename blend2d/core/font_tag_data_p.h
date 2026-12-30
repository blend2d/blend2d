// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_TAG_DATA_P_H_INCLUDED
#define BLEND2D_CORE_FONT_TAG_DATA_P_H_INCLUDED

#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/font_tag_data_ids_p.h>
#include <blend2d/core/font_tag_data_info_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl {
namespace FontTagData {

//! Number of printable ASCII characters allowed in each byte of a tag.
static constexpr uint32_t kCharRangeInTag = 95;

//! Number of distinct four-byte tags whose bytes are printable ASCII (`0x20` through `0x7E` inclusive).
static constexpr uint32_t kUniqueTagCount = kCharRangeInTag * kCharRangeInTag * kCharRangeInTag * kCharRangeInTag;

//! Tests whether all four bytes of `tag` are in the printable ASCII range `[32, 126]`.
static BL_INLINE bool is_valid_tag(BLTag tag) noexcept {
  constexpr uint32_t kSubPattern = 32;        // Tests characters in range [0, 31].
  constexpr uint32_t kAddPattern = 127 - 126; // Tests characters in range [127, 255].

  uint32_t x = tag - BL_MAKE_TAG(kSubPattern, kSubPattern, kSubPattern, kSubPattern);
  uint32_t y = tag + BL_MAKE_TAG(kAddPattern, kAddPattern, kAddPattern, kAddPattern);

  // For printable bytes, the results stay below 0x80 and neither operation carries or borrows between bytes.
  // Otherwise, the least significant invalid byte has its high bit set in at least one result.
  return ((x | y) & 0x80808080u) == 0u;
}

//! Tests for the `ttcf` collection signature.
static BL_INLINE bool is_open_type_collection_tag(BLTag tag) noexcept {
  return tag == BL_MAKE_TAG('t', 't', 'c', 'f');
}

//! Tests for a supported SFNT version of an individual font (`OTTO`, `0x00010000`, or `true`).
static BL_INLINE bool is_open_type_version_tag(BLTag tag) noexcept {
  return tag == BL_MAKE_TAG('O', 'T', 'T', 'O') ||
         tag == BL_MAKE_TAG( 0 ,  1 ,  0 ,  0 ) ||
         tag == BL_MAKE_TAG('t', 'r', 'u', 'e') ;
}

//! Converts `tag` to a null-terminated ASCII string `str`. Characters that are not printable are replaced by '?'.
static BL_INLINE void tag_to_ascii(char str[5], uint32_t tag) noexcept {
  for (size_t i = 0; i < 4; i++, tag <<= 8) {
    uint32_t c = tag >> 24;
    str[i] = (c < 32 || c > 126) ? char('?') : char(c);
  }
  str[4] = '\0';
}

} // {FontTagData}
} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_FONT_TAG_DATA_P_H_INCLUDED
