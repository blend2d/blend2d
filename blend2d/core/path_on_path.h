// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_PATH_ON_PATH_H_INCLUDED
#define BLEND2D_CORE_PATH_ON_PATH_H_INCLUDED

#include <blend2d/core/path.h>

//! \addtogroup bl_geometry
//! \{

//! \name BLPathOnPath - Constants
//! \{

//! Flags controlling clipping and corner joins.
BL_DEFINE_ENUM(BLPathOnPathFlags) {
  //! No flags.
  BL_PATH_ON_PATH_NO_FLAGS = 0u,
  //! Join non-smooth corners with a straight line.
  BL_PATH_ON_PATH_FLAT_CORNERS = 0x00000001u,
  //! Cut the source at the start and end of the spine.
  BL_PATH_ON_PATH_CLIP_SOURCE = 0x00000002u

  BL_FORCE_ENUM_UINT32(BL_PATH_ON_PATH_FLAG)
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLPathOnPath - C API
//! \{

//! 2D vector path-on-path effect [C API].
struct BLPathOnPathCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLPathOnPath, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_PATH_ON_PATH,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_path_on_path_init(BLPathOnPathCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_init_move(BLPathOnPathCore* self, BLPathOnPathCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_init_weak(BLPathOnPathCore* self, const BLPathOnPathCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_destroy(BLPathOnPathCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_reset(BLPathOnPathCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_assign_move(BLPathOnPathCore* self, BLPathOnPathCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_assign_weak(BLPathOnPathCore* self, const BLPathOnPathCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_create(BLPathOnPathCore* self, const BLPathCore* spine, const BLApproximationOptions* approx_options) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_path_on_path_apply(const BLPathOnPathCore* self, BLPathCore* dst, const BLPathCore* src, const BLPoint* origin, BLPathOnPathFlags flags) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_geometry
//! \{

//! \name BLPathOnPath - C++ API
//! \{

#ifdef __cplusplus
BL_INLINE_CONSTEXPR BLPathOnPathFlags operator|(BLPathOnPathFlags a, BLPathOnPathFlags b) noexcept {
  return BLPathOnPathFlags(uint32_t(a) | uint32_t(b));
}

BL_INLINE_CONSTEXPR BLPathOnPathFlags& operator|=(BLPathOnPathFlags& a, BLPathOnPathFlags b) noexcept {
  return a = a | b;
}

//! Public part of the implementation. Treat its contents as read-only.
struct BLPathOnPathImpl {
  //! Original spine retained by the layout.
  BLPathCore spine;
};

//! Lays source paths onto a prepared spine. Source coordinates are translated by the origin before mapping. The
//! resulting X is measured along the spine by arc length, and Y is an offset along the left normal. By default,
//! corners are joined by circular arcs centered at the spine vertex. Separate spine figures cut the source at
//! their shared arc-length position, and closed source contours are closed at the cut. A move between figures
//! contributes zero length.
//!
//! By default the spine extends along its end tangents, and an empty or zero-length spine only translates the
//! source. With \ref BL_PATH_ON_PATH_CLIP_SOURCE, the source is clipped to the spine length and a zero-length
//! spine produces an empty result. A source touching a corner stays on the side it reaches. Crossing the
//! corner joins the two offsets, including when a closed figure crosses at its starting point.
//!
//! On both paths, conic weights are clamped to zero from below. Zero gives the line between endpoints.
//! NaN and positive infinity give the two lines through the control point. The retained spine is unchanged.
class BLPathOnPath final : public BLPathOnPathCore {
public:
  BL_INLINE BLPathOnPath() noexcept { bl_path_on_path_init(this); }
  BL_INLINE BLPathOnPath(BLPathOnPath&& other) noexcept { bl_path_on_path_init_move(this, &other); }
  BL_INLINE BLPathOnPath(const BLPathOnPath& other) noexcept { bl_path_on_path_init_weak(this, &other); }

  BL_INLINE ~BLPathOnPath() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_path_on_path_destroy(this);
    }
  }

  BL_INLINE BLPathOnPath& operator=(BLPathOnPath&& other) noexcept {
    bl_path_on_path_assign_move(this, &other);
    return *this;
  }

  BL_INLINE BLPathOnPath& operator=(const BLPathOnPath& other) noexcept {
    bl_path_on_path_assign_weak(this, &other);
    return *this;
  }

  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_path_on_path_reset(this); }

  //! Returns the retained spine as supplied to \ref create().
  [[nodiscard]] BL_INLINE_NODEBUG const BLPath& spine() const noexcept { return _impl()->spine.dcast(); }

  //! Returns whether the path-on-path effect is empty (has no spine).
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return spine().is_empty(); }

  //! Retains the spine and prepares its quadratic spans for repeated layouts.
  //!
  //! On failure, this object retains its previous spine.
  BL_INLINE_NODEBUG BLResult create(const BLPathCore& spine) noexcept {
    return bl_path_on_path_create(this, &spine, nullptr);
  }

  //! Retains the spine and a copy of the approximation options for preparation and subsequent layouts.
  //! The simplification tolerance and offset parameter must be positive and finite. The tolerance controls
  //! curve simplification and fitting locally. Large normal offsets can amplify tangent errors. Preparation
  //! returns \ref BL_ERROR_DATA_TOO_LARGE if a curve requires excessive subdivision.
  //!
  //! On failure, this object retains its previous spine and options.
  BL_INLINE_NODEBUG BLResult create(const BLPathCore& spine, const BLApproximationOptions& options) noexcept {
    return bl_path_on_path_create(this, &spine, &options);
  }

  //! Translates `source` by `origin` in spine coordinates, warps it, and appends the result to `dst`.
  //! The destination may be the source path.
  BL_INLINE_NODEBUG BLResult apply(
    BLPathCore& dst,
    const BLPathCore& src,
    const BLPoint& origin = BLPoint{},
    BLPathOnPathFlags flags = BL_PATH_ON_PATH_NO_FLAGS
  ) const noexcept {
    return bl_path_on_path_apply(this, &dst, &src, &origin, flags);
  }
};

#endif
//! \}
//! \}

#endif // BLEND2D_CORE_PATH_ON_PATH_H_INCLUDED
