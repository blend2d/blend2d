// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_MATRIX_H_INCLUDED
#define BLEND2D_CORE_MATRIX_H_INCLUDED

#include <blend2d/core/geometry.h>

//! \addtogroup bl_geometry
//! \{

//! \name BLMatrix Constants
//! \{

//! Transform classifications returned by \ref BLMatrix2D::type(). The diagrams show the coefficient patterns.
//!
//! ```
//!  Identity  Transl.  Scale     Swap    Affine
//!   [1  0]   [1  0]   [.  0]   [0  .]   [.  .]
//!   [0  1]   [0  1]   [0  .]   [.  0]   [.  .]
//!   [0  0]   [.  .]   [.  .]   [.  .]   [.  .]
//! ```
BL_DEFINE_ENUM(BLTransformType) {
  //! Identity matrix.
  BL_TRANSFORM_TYPE_IDENTITY = 0,
  //! Identity linear part with a nonzero translation.
  BL_TRANSFORM_TYPE_TRANSLATE = 1,
  //! Axis-aligned scaling with optional translation. Both scale factors are nonzero and at least one differs from 1.
  BL_TRANSFORM_TYPE_SCALE = 2,
  //! Exchanges the X and Y axes with nonzero scale factors and optional translation.
  BL_TRANSFORM_TYPE_SWAP = 3,
  //! Generic affine matrix.
  BL_TRANSFORM_TYPE_AFFINE = 4,
  //! Invalid/degenerate matrix not useful for transformations.
  BL_TRANSFORM_TYPE_INVALID = 5,

  //! Maximum value of `BLTransformType`.
  BL_TRANSFORM_TYPE_MAX_VALUE = 5

  BL_FORCE_ENUM_UINT32(BL_MATRIX2D_TYPE)
};

//! Transformation matrix operation type.
//!
//! Blend2D uses row vectors. To compose the current matrix `A` with an operation matrix `B`, regular
//! operations compute `B * A` and post operations compute `A * B`. Points therefore pass through `B`
//! first for a regular operation and through `A` first for a post operation.
BL_DEFINE_ENUM(BLTransformOp) {
  //! Resets the matrix to identity. The operation data is ignored and can be null.
  BL_TRANSFORM_OP_RESET = 0,
  //! Copies the supplied matrix.
  BL_TRANSFORM_OP_ASSIGN = 1,

  //! Translate the matrix by [x, y].
  BL_TRANSFORM_OP_TRANSLATE = 2,
  //! Scale the matrix by [x, y].
  BL_TRANSFORM_OP_SCALE = 3,
  //! Skew the matrix by angles `[x, y]` in radians.
  BL_TRANSFORM_OP_SKEW = 4,
  //! Rotate the matrix by the given angle in radians about `[0, 0]`.
  BL_TRANSFORM_OP_ROTATE = 5,
  //! Rotate the matrix by the given angle in radians about `[x, y]`.
  BL_TRANSFORM_OP_ROTATE_PT = 6,
  //! Transform this matrix by other \ref BLMatrix2D.
  BL_TRANSFORM_OP_TRANSFORM = 7,

  //! Post-translate the matrix by [x, y].
  BL_TRANSFORM_OP_POST_TRANSLATE = 8,
  //! Post-scale the matrix by [x, y].
  BL_TRANSFORM_OP_POST_SCALE = 9,
  //! Post-skew the matrix by angles `[x, y]` in radians.
  BL_TRANSFORM_OP_POST_SKEW = 10,
  //! Post-rotate the matrix by the given angle in radians about `[0, 0]`.
  BL_TRANSFORM_OP_POST_ROTATE = 11,
  //! Post-rotate the matrix by the given angle in radians about `[x, y]`.
  BL_TRANSFORM_OP_POST_ROTATE_PT = 12,
  //! Post-transform this matrix by other \ref BLMatrix2D.
  BL_TRANSFORM_OP_POST_TRANSFORM = 13,

  //! Maximum value of `BLTransformOp`.
  BL_TRANSFORM_OP_MAX_VALUE = 13

  BL_FORCE_ENUM_UINT32(BL_TRANSFORM_OP)
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLMatrix2D - C API
//!
//! Functions that initialize and manipulate \ref BLMatrix2D content.
//!
//! \{

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_matrix2d_set_identity(BLMatrix2D* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_matrix2d_set_translation(BLMatrix2D* self, double x, double y) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_matrix2d_set_scaling(BLMatrix2D* self, double x, double y) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_matrix2d_set_skewing(BLMatrix2D* self, double x, double y) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_matrix2d_set_rotation(BLMatrix2D* self, double angle, double cx, double cy) BL_NOEXCEPT_C;

//! Applies `op_type` to `self`. See \ref BLTransformOp for composition order.
//!
//! The layout of `op_data` depends on the operation.
//!
//! - Reset ignores the pointer, which can be null.
//! - Assignment and composition read a \ref BLMatrix2D.
//! - Translation, scaling, and skew read two `double` values in `[x, y]` order.
//! - Rotation about the origin reads one `double` angle. Rotation about a pivot reads three `double` values
//!   in `[angle, x, y]` order.
//!
//! Rotation and skew angles are in radians. The same layouts apply to the corresponding post operations.
BL_API BLResult BL_CDECL bl_matrix2d_apply_op(BLMatrix2D* self, BLTransformOp op_type, const void* op_data) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_matrix2d_invert(BLMatrix2D* dst, const BLMatrix2D* src) BL_NOEXCEPT_C;
BL_API BLTransformType BL_CDECL bl_matrix2d_get_type(const BLMatrix2D* self) BL_NOEXCEPT_C;

//! Maps `count` points from `src` to `dst` using `self`. Pass finite coordinates and matrix coefficients for
//! consistent mapping across dispatch paths. The ranges may be identical for an in-place transform. Otherwise
//! they must be disjoint.
BL_API BLResult BL_CDECL bl_matrix2d_map_point_d_array(const BLMatrix2D* self, BLPoint* dst, const BLPoint* src, size_t count) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_geometry
//! \{

//! \name BLMatrix2D - C/C++ API
//! \{

//! Represents a 2D affine transformation of geometry and images.
struct BLMatrix2D {
  // TODO: Remove the union, keep only m[] array.
  union {
    //! Matrix coefficients stored in an array.
    double m[6];
    //! Named aliases for the coefficients in `m`.
    struct {
      double m00;
      double m01;
      double m10;
      double m11;
      double m20;
      double m21;
    };
  };

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  //! Default initialization of a local `BLMatrix2D m;` leaves its coefficients uninitialized.
  //! Value initialization with `BLMatrix2D m{};` sets all coefficients to zero. Use \ref make_identity()
  //! to create an identity matrix.
  BL_INLINE BLMatrix2D() noexcept = default;

  //! Constructs a copy of `src`.
  BL_INLINE constexpr BLMatrix2D(const BLMatrix2D& src) noexcept = default;

  //! Creates a new matrix initialized to:
  //!
  //! ```
  //!   [m00 m01]
  //!   [m10 m11]
  //!   [m20 m21]
  //! ```
  BL_INLINE constexpr BLMatrix2D(double m00_value, double m01_value, double m10_value, double m11_value, double m20_value, double m21_value) noexcept
    : m00(m00_value), m01(m01_value),
      m10(m10_value), m11(m11_value),
      m20(m20_value), m21(m21_value) {}

  //! \}

  //! \name Static Construction
  //! \{

  //! Creates a new matrix initialized to identity.
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_identity() noexcept { return BLMatrix2D(1.0, 0.0, 0.0, 1.0, 0.0, 0.0); }

  //! \overload
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_translation(double x, double y) noexcept { return BLMatrix2D(1.0, 0.0, 0.0, 1.0, x, y); }

  //! Creates a new matrix initialized to translation.
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_translation(const BLPointI& p) noexcept { return BLMatrix2D(1.0, 0.0, 0.0, 1.0, double(p.x), double(p.y)); }

  //! \overload
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_translation(const BLPoint& p) noexcept { return BLMatrix2D(1.0, 0.0, 0.0, 1.0, p.x, p.y); }

  //! Creates a new matrix initialized to scaling.
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_scaling(double xy) noexcept { return BLMatrix2D(xy, 0.0, 0.0, xy, 0.0, 0.0); }

  //! \overload
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_scaling(double x, double y) noexcept { return BLMatrix2D(x, 0.0, 0.0, y, 0.0, 0.0); }

  //! \overload
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_scaling(const BLPointI& p) noexcept { return BLMatrix2D(double(p.x), 0.0, 0.0, double(p.y), 0.0, 0.0); }

  //! \overload
  [[nodiscard]]
  static BL_INLINE constexpr BLMatrix2D make_scaling(const BLPoint& p) noexcept { return BLMatrix2D(p.x, 0.0, 0.0, p.y, 0.0, 0.0); }

  //! Creates a rotation matrix using `angle` in radians.
  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_rotation(double angle) noexcept {
    BLMatrix2D result;
    result.reset_to_rotation(angle, 0.0, 0.0);
    return result;
  }

  //! \overload
  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_rotation(double angle, double x, double y) noexcept {
    BLMatrix2D result;
    result.reset_to_rotation(angle, x, y);
    return result;
  }

  //! \overload
  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_rotation(double angle, const BLPoint& origin) noexcept {
    BLMatrix2D result;
    result.reset_to_rotation(angle, origin.x, origin.y);
    return result;
  }

  //! Creates a skew matrix using angles `x` and `y` in radians.
  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_skewing(double x, double y) noexcept {
    BLMatrix2D result;
    result.reset_to_skewing(x, y);
    return result;
  }

  //! \overload
  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_skewing(const BLPoint& p) noexcept {
    BLMatrix2D result;
    result.reset_to_skewing(p.x, p.y);
    return result;
  }

  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_sin_cos(double sin, double cos, double tx = 0.0, double ty = 0.0) noexcept {
    return BLMatrix2D(cos, sin, -sin, cos, tx, ty);
  }

  [[nodiscard]]
  static BL_INLINE BLMatrix2D make_sin_cos(double sin, double cos, const BLPoint& t) noexcept {
    return make_sin_cos(sin, cos, t.x, t.y);
  }

  //! \}

  //! \name Reset Matrix
  //! \{

  //! Resets matrix to identity.
  BL_INLINE void reset() noexcept {
    reset(1.0, 0.0,
          0.0, 1.0,
          0.0, 0.0);
  }

  //! Copies the coefficients from `other`.
  BL_INLINE void reset(const BLMatrix2D& other) noexcept {
    reset(other.m00, other.m01,
          other.m10, other.m11,
          other.m20, other.m21);
  }

  //! Resets matrix to [`m00_value`, `m01_value`, `m10_value`, `m11_value`, `m20_value`, `m21_value`].
  BL_INLINE void reset(double m00_value, double m01_value, double m10_value, double m11_value, double m20_value, double m21_value) noexcept {
    m00 = m00_value;
    m01 = m01_value;
    m10 = m10_value;
    m11 = m11_value;
    m20 = m20_value;
    m21 = m21_value;
  }

  //! Resets matrix to translation.
  BL_INLINE void reset_to_translation(double x, double y) noexcept { reset(1.0, 0.0, 0.0, 1.0, x, y); }
  //! Resets matrix to translation.
  BL_INLINE void reset_to_translation(const BLPointI& p) noexcept { reset_to_translation(BLPoint(p)); }
  //! Resets matrix to translation.
  BL_INLINE void reset_to_translation(const BLPoint& p) noexcept { reset_to_translation(p.x, p.y); }

  //! Resets matrix to scaling.
  BL_INLINE void reset_to_scaling(double xy) noexcept { reset_to_scaling(xy, xy); }
  //! Resets matrix to scaling.
  BL_INLINE void reset_to_scaling(double x, double y) noexcept { reset(x, 0.0, 0.0, y, 0.0, 0.0); }
  //! Resets matrix to scaling.
  BL_INLINE void reset_to_scaling(const BLPointI& p) noexcept { reset_to_scaling(BLPoint(p)); }
  //! Resets matrix to scaling.
  BL_INLINE void reset_to_scaling(const BLPoint& p) noexcept { reset_to_scaling(p.x, p.y); }

  //! Sets the matrix to a skew with angles `x` and `y` in radians.
  BL_INLINE void reset_to_skewing(double x, double y) noexcept { bl_matrix2d_set_skewing(this, x, y); }
  //! Sets the matrix to a skew with the angles in `p` in radians.
  BL_INLINE void reset_to_skewing(const BLPoint& p) noexcept { bl_matrix2d_set_skewing(this, p.x, p.y); }

  //! Resets matrix to rotation specified by `sin` and `cos` and optional translation `tx` and `ty`.
  BL_INLINE void reset_to_sin_cos(double sin, double cos, double tx = 0.0, double ty = 0.0) noexcept { reset(cos, sin, -sin, cos, tx, ty); }
  //! Sets the rotation from `sin` and `cos` and applies translation `t`.
  BL_INLINE void reset_to_sin_cos(double sin, double cos, const BLPoint& t) noexcept { reset_to_sin_cos(sin, cos, t.x, t.y); }

  //! Sets the matrix to a rotation by `angle` radians about the origin.
  BL_INLINE void reset_to_rotation(double angle) noexcept { bl_matrix2d_set_rotation(this, angle, 0.0, 0.0); }
  //! Sets the matrix to a rotation by `angle` radians about `[x, y]`.
  BL_INLINE void reset_to_rotation(double angle, double x, double y) noexcept { bl_matrix2d_set_rotation(this, angle, x, y); }
  //! Sets the matrix to a rotation by `angle` radians about `origin`.
  BL_INLINE void reset_to_rotation(double angle, const BLPoint& origin) noexcept { bl_matrix2d_set_rotation(this, angle, origin.x, origin.y); }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE BLMatrix2D& operator=(const BLMatrix2D& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE bool operator==(const BLMatrix2D& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE bool operator!=(const BLMatrix2D& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  [[nodiscard]]
  BL_INLINE bool equals(const BLMatrix2D& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(m00, other.m00), bl_equals(m01, other.m01),
      bl_equals(m10, other.m10), bl_equals(m11, other.m11),
      bl_equals(m20, other.m20), bl_equals(m21, other.m21)
    );
  }

  //! \}

  //! \name Matrix Properties
  //! \{

  //! Returns the matrix type, see \ref BLTransformType.
  [[nodiscard]]
  BL_INLINE BLTransformType type() const noexcept { return bl_matrix2d_get_type(this); }

  //! Calculates the matrix determinant.
  [[nodiscard]]
  BL_INLINE double determinant() const noexcept { return m00 * m11 - m01 * m10; }

  //! \}

  //! \name Matrix Operations
  //!
  //! For the current matrix `A` and operation matrix `B`, regular operations compute `B * A` and post
  //! operations compute `A * B`. Rotation and skew angles are in radians. See \ref BLTransformOp.
  //! \{

  BL_INLINE BLResult translate(double x, double y) noexcept {
    m20 += x * m00 + y * m10;
    m21 += x * m01 + y * m11;

    return BL_SUCCESS;
  }

  BL_INLINE BLResult translate(const BLPointI& p) noexcept { return translate(double(p.x), double(p.y)); }
  BL_INLINE BLResult translate(const BLPoint& p) noexcept { return translate(p.x, p.y); }

  BL_INLINE BLResult scale(double xy) noexcept { return scale(xy, xy); }
  BL_INLINE BLResult scale(double x, double y) noexcept {
    m00 *= x;
    m01 *= x;
    m10 *= y;
    m11 *= y;

    return BL_SUCCESS;
  }

  BL_INLINE BLResult scale(const BLPointI& p) noexcept { return scale(double(p.x), double(p.y)); }
  BL_INLINE BLResult scale(const BLPoint& p) noexcept { return scale(p.x, p.y); }

  BL_INLINE BLResult skew(double x, double y) noexcept { return skew(BLPoint(x, y)); }
  BL_INLINE BLResult skew(const BLPoint& p) noexcept { return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_SKEW, &p); }

  BL_INLINE BLResult rotate(double angle) noexcept { return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_ROTATE, &angle); }
  BL_INLINE BLResult rotate(double angle, double x, double y) noexcept {
    double op_data[3] = { angle, x, y };
    return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_ROTATE_PT, op_data);
  }

  BL_INLINE BLResult rotate(double angle, const BLPointI& origin) noexcept { return rotate(angle, double(origin.x), double(origin.y)); }
  BL_INLINE BLResult rotate(double angle, const BLPoint& origin) noexcept { return rotate(angle, origin.x, origin.y); }

  BL_INLINE BLResult transform(const BLMatrix2D& m) noexcept {
    return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_TRANSFORM, &m);
  }

  BL_INLINE BLResult post_translate(double x, double y) noexcept {
    m20 += x;
    m21 += y;

    return BL_SUCCESS;
  }

  BL_INLINE BLResult post_translate(const BLPointI& p) noexcept { return post_translate(double(p.x), double(p.y)); }
  BL_INLINE BLResult post_translate(const BLPoint& p) noexcept { return post_translate(p.x, p.y); }

  BL_INLINE BLResult post_scale(double xy) noexcept { return post_scale(xy, xy); }
  BL_INLINE BLResult post_scale(double x, double y) noexcept {
    m00 *= x;
    m01 *= y;
    m10 *= x;
    m11 *= y;
    m20 *= x;
    m21 *= y;

    return BL_SUCCESS;
  }

  BL_INLINE BLResult post_scale(const BLPointI& p) noexcept { return post_scale(double(p.x), double(p.y)); }
  BL_INLINE BLResult post_scale(const BLPoint& p) noexcept { return post_scale(p.x, p.y); }

  BL_INLINE BLResult post_skew(double x, double y) noexcept { return post_skew(BLPoint(x, y)); }
  BL_INLINE BLResult post_skew(const BLPoint& p) noexcept { return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_POST_SKEW, &p); }

  BL_INLINE BLResult post_rotate(double angle) noexcept { return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_POST_ROTATE, &angle); }

  BL_INLINE BLResult post_rotate(double angle, double x, double y) noexcept {
    double params[3] = { angle, x, y };
    return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_POST_ROTATE_PT, params);
  }

  BL_INLINE BLResult post_rotate(double angle, const BLPointI& origin) noexcept { return post_rotate(angle, double(origin.x), double(origin.y)); }
  BL_INLINE BLResult post_rotate(double angle, const BLPoint& origin) noexcept { return post_rotate(angle, origin.x, origin.y); }

  BL_INLINE BLResult post_transform(const BLMatrix2D& m) noexcept { return bl_matrix2d_apply_op(this, BL_TRANSFORM_OP_POST_TRANSFORM, &m); }

  //! Inverts the matrix, returns \ref BL_SUCCESS if the matrix has been inverted successfully.
  BL_INLINE BLResult invert() noexcept { return bl_matrix2d_invert(this, this); }

  //! \}

  //! \name Map Points and Vectors
  //! \{

  //! Maps a point using the affine transform, including translation.
  BL_INLINE BLPoint map_point(double x, double y) const noexcept { return BLPoint(x * m00 + y * m10 + m20, x * m01 + y * m11 + m21); }
  //! \overload
  BL_INLINE BLPoint map_point(const BLPoint& p) const noexcept { return map_point(p.x, p.y); }

  //! Maps a vector using the linear part of the transform.
  BL_INLINE BLPoint map_vector(double x, double y) const noexcept { return BLPoint(x * m00 + y * m10, x * m01 + y * m11); }
  //! \overload
  BL_INLINE BLPoint map_vector(const BLPoint& v) const noexcept { return map_vector(v.x, v.y); }

  //! \}

  //! \name Static Operations
  //! \{

  //! Inverts `src` matrix and stores the result in `dst`.
  //!
  //! \overload
  static BL_INLINE BLResult invert(BLMatrix2D& dst, const BLMatrix2D& src) noexcept { return bl_matrix2d_invert(&dst, &src); }

  //! \}
#endif
};

//! \}
//! \}

#endif // BLEND2D_CORE_MATRIX_H_INCLUDED
