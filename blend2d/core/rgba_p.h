// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_RGBA_P_H_INCLUDED
#define BLEND2D_CORE_RGBA_P_H_INCLUDED

#include <blend2d/axl/math_p.h>
#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/rgba.h>

#if defined(BL_BUILD_OPT_SSE2)
  #include <blend2d/simd/simd_p.h>
#endif

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl {
namespace RgbaInternal {

//! Returns true if no channel is NaN. Infinite and out-of-range values are accepted.
static BL_INLINE bool is_valid(const BLRgba& rgba) noexcept {
  return !Math::is_nan(rgba.r, rgba.g, rgba.b, rgba.a);
}

static BL_INLINE bool is_rgba32_fully_opaque(uint32_t rgba32) noexcept {
  return rgba32 >= 0xFF000000u;
}

static BL_INLINE bool is_rgba64_fully_opaque(uint64_t rgba64) noexcept {
  return (rgba64 & 0xFFFF000000000000u) == 0xFFFF000000000000u;
}

//! Packs A, R, G, B from the most significant bits to the least significant bits of a 32-bit integer.
//! Each input channel must fit in 8 bits.
static BL_INLINE uint32_t pack_rgba32(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 0xFFu) noexcept {
  BL_ASSUME(r <= 0xFFu);
  BL_ASSUME(g <= 0xFFu);
  BL_ASSUME(b <= 0xFFu);
  BL_ASSUME(a <= 0xFFu);

  return (a << 24) | (r << 16) | (g << 8) | (b);
}

//! Packs A, R, G, B from the most significant bits to the least significant bits of a 64-bit integer.
//! Each input channel must fit in 16 bits.
static BL_INLINE uint64_t pack_rgba64(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 0xFFFFu) noexcept {
  BL_ASSUME(r <= 0xFFFFu);
  BL_ASSUME(g <= 0xFFFFu);
  BL_ASSUME(b <= 0xFFFFu);
  BL_ASSUME(a <= 0xFFFFu);

  uint32_t ar = (a << 16) | r;
  uint32_t gb = (g << 16) | b;

  return (uint64_t(ar) << 32) | gb;
}

//! Expands each 8-bit channel to 16 bits by duplicating its byte.
static BL_INLINE uint64_t rgba64_from_rgba32(uint32_t src) noexcept {
#if defined(BL_BUILD_OPT_SSE2)
  using namespace SIMD;
  Vec16xU8 src128 = cast_from_u32<Vec16xU8>(src);
  return cast_to_u64(interleave_lo_u8(src128, src128));
#else
  return BLRgba64(BLRgba32(src)).value;
#endif
}

//! Reduces each 16-bit channel to 8 bits by keeping its high byte.
static BL_INLINE uint32_t rgba32_from_rgba64(uint64_t src) noexcept {
#if defined(BL_BUILD_OPT_SSE2)
  using namespace SIMD;
  return cast_to_u32(packs_128_i16_u8(srli_u16<8>(cast_from_u64<Vec8xU16>(src))));
#else
  return BLRgba32(BLRgba64(src)).value;
#endif
}

} // {RgbaInternal}
} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_RGBA_P_H_INCLUDED
