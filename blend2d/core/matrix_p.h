// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_MATRIX_P_H_INCLUDED
#define BLEND2D_CORE_MATRIX_P_H_INCLUDED

#include <blend2d/core/api_internal_p.h>

#include <blend2d/axl/math_p.h>
#include <blend2d/core/matrix.h>
#include <blend2d/core/runtime_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

//! Maps `count` double-precision points from `src` to `dst` using `transform`. `dst` may equal `src`
//! for an in-place transform.
typedef BLResult (BL_CDECL* BLMapPointDArrayFunc)(const BLMatrix2D* transform, BLPoint* dst, const BLPoint* src, size_t count) noexcept;

namespace bl {
namespace TransformDetail {

//! Internal point-array mapping dispatch table indexed by \ref BLTransformType. Runtime initialization selects
//! the available implementations.
extern BLMapPointDArrayFunc map_pointd_array_funcs[BL_TRANSFORM_TYPE_MAX_VALUE + 1];

BL_HIDDEN extern const BLMatrix2D identity_transform;

//! Returns the axis-aligned bounds of `src` mapped by a general affine transform.
static BL_INLINE BLBox map_box(const BLMatrix2D& transform, const BLBox& src) noexcept {
  double x0a = src.x0 * transform.m00;
  double y0a = src.y0 * transform.m10;
  double x1a = src.x1 * transform.m00;
  double y1a = src.y1 * transform.m10;

  double x0b = src.x0 * transform.m01;
  double y0b = src.y0 * transform.m11;
  double x1b = src.x1 * transform.m01;
  double y1b = src.y1 * transform.m11;

  return BLBox(bl_min(x0a, x1a) + bl_min(y0a, y1a) + transform.m20,
               bl_min(x0b, x1b) + bl_min(y0b, y1b) + transform.m21,
               bl_max(x0a, x1a) + bl_max(y0a, y1a) + transform.m20,
               bl_max(x0b, x1b) + bl_max(y0b, y1b) + transform.m21);
}

//! Maps the bounds of `src` using an identity, translation, scale, or axis-swap transform.
//! Use \ref map_box() for a general affine transform.
static BL_INLINE BLBox map_box_scaled_swapped(const BLMatrix2D& transform, const BLBox& src) noexcept {
  double x0 = src.x0 * transform.m00 + src.y0 * transform.m10 + transform.m20;
  double y0 = src.x0 * transform.m01 + src.y0 * transform.m11 + transform.m21;
  double x1 = src.x1 * transform.m00 + src.y1 * transform.m10 + transform.m20;
  double y1 = src.x1 * transform.m01 + src.y1 * transform.m11 + transform.m21;

  return BLBox(bl_min(x0, x1), bl_min(y0, y1), bl_max(x0, x1), bl_max(y0, y1));
}

static BL_INLINE void multiply(BLMatrix2D& dst, const BLMatrix2D& a, const BLMatrix2D& b) noexcept {
  dst.reset(a.m00 * b.m00 + a.m01 * b.m10,
            a.m00 * b.m01 + a.m01 * b.m11,
            a.m10 * b.m00 + a.m11 * b.m10,
            a.m10 * b.m01 + a.m11 * b.m11,
            a.m20 * b.m00 + a.m21 * b.m10 + b.m20,
            a.m20 * b.m01 + a.m21 * b.m11 + b.m21);
}

} // {TransformDetail}
} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_MATRIX_P_H_INCLUDED
