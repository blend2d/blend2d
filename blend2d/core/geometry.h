// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_GEOMETRY_H_INCLUDED
#define BLEND2D_CORE_GEOMETRY_H_INCLUDED

#include <blend2d/core/api.h>

//! \addtogroup bl_geometry
//! \{

//! Direction used when adding geometry to a path.
BL_DEFINE_ENUM(BLGeometryDirection) {
  //! Uses the default direction, \ref BL_GEOMETRY_DIRECTION_CW. Appending an input path preserves its traversal order.
  BL_GEOMETRY_DIRECTION_NONE = 0,
  //! Clockwise direction.
  BL_GEOMETRY_DIRECTION_CW = 1,
  //! Counterclockwise direction.
  BL_GEOMETRY_DIRECTION_CCW = 2,
  //! Maximum value of `BLGeometryDirection`.
  BL_GEOMETRY_DIRECTION_MAX_VALUE = 2

  BL_FORCE_ENUM_UINT32(BL_GEOMETRY_DIRECTION)
};

//! Geometry type.
//!
//! Describes a shape or path that can be rendered by \ref BLContext or added to a \ref BLPath. Pass a pointer to
//! the payload listed for the selected type when using an API that takes a geometry type and data pointer.
//! \ref BL_GEOMETRY_TYPE_NONE takes no payload, so its data pointer can be null.
//!
//! \cond INTERNAL
//! \note The rendering context copies the payload of each simple type into its render job. When adding a simple
//! type, add its size to the geometry size table in `blend2d/geometry/size_table.cpp`. Update
//! `BL_GEOMETRY_TYPE_SIMPLE_LAST` when the last simple type changes.
//! \endcond
BL_DEFINE_ENUM(BLGeometryType) {
  //! No geometry or payload.
  BL_GEOMETRY_TYPE_NONE = 0,
  //! BLBoxI struct.
  BL_GEOMETRY_TYPE_BOX_I = 1,
  //! BLBox struct.
  BL_GEOMETRY_TYPE_BOX_D = 2,
  //! BLRectI struct.
  BL_GEOMETRY_TYPE_RECT_I = 3,
  //! BLRect struct.
  BL_GEOMETRY_TYPE_RECT_D = 4,
  //! BLCircle struct.
  BL_GEOMETRY_TYPE_CIRCLE_D = 5,
  //! BLEllipse struct.
  BL_GEOMETRY_TYPE_ELLIPSE_D = 6,
  //! BLRoundRect struct.
  BL_GEOMETRY_TYPE_ROUND_RECT_D = 7,
  //! BLArc struct.
  BL_GEOMETRY_TYPE_ARC_D = 8,
  //! BLArc struct representing chord.
  BL_GEOMETRY_TYPE_CHORD_D = 9,
  //! BLArc struct representing pie.
  BL_GEOMETRY_TYPE_PIE_D = 10,
  //! BLLine struct.
  BL_GEOMETRY_TYPE_LINE_D = 11,
  //! BLTriangle struct.
  BL_GEOMETRY_TYPE_TRIANGLE_D = 12,
  //! `BLSpan<const BLPointI>` representing a polyline.
  BL_GEOMETRY_TYPE_POLYLINE_I = 13,
  //! `BLSpan<const BLPoint>` representing a polyline.
  BL_GEOMETRY_TYPE_POLYLINE_D = 14,
  //! `BLSpan<const BLPointI>` representing a polygon.
  BL_GEOMETRY_TYPE_POLYGON_I = 15,
  //! `BLSpan<const BLPoint>` representing a polygon.
  BL_GEOMETRY_TYPE_POLYGON_D = 16,
  //! Span of integer boxes (`BLSpan<const BLBoxI>`).
  BL_GEOMETRY_TYPE_SPAN_BOX_I = 17,
  //! Span of floating-point boxes (`BLSpan<const BLBox>`).
  BL_GEOMETRY_TYPE_SPAN_BOX_D = 18,
  //! Span of integer rectangles (`BLSpan<const BLRectI>`).
  BL_GEOMETRY_TYPE_SPAN_RECT_I = 19,
  //! Span of floating-point rectangles (`BLSpan<const BLRect>`).
  BL_GEOMETRY_TYPE_SPAN_RECT_D = 20,
  //! BLPath (or BLPathCore).
  BL_GEOMETRY_TYPE_PATH_D = 21,

  //! Maximum value of `BLGeometryType`.
  BL_GEOMETRY_TYPE_MAX_VALUE = 21,

  //! \cond INTERNAL

  //! The last simple type.
  BL_GEOMETRY_TYPE_SIMPLE_LAST = BL_GEOMETRY_TYPE_TRIANGLE_D

  //! \endcond

  BL_FORCE_ENUM_UINT32(BL_GEOMETRY_TYPE)
};

//! Fill rule.
BL_DEFINE_ENUM(BLFillRule) {
  //! Non-zero fill rule.
  BL_FILL_RULE_NON_ZERO = 0,
  //! Even-odd fill rule.
  BL_FILL_RULE_EVEN_ODD = 1,

  //! Maximum value of `BLFillRule`.
  BL_FILL_RULE_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_FILL_RULE)
};

//! Hit-test result.
BL_DEFINE_ENUM(BLHitTest) {
  //! Fully in.
  BL_HIT_TEST_IN = 0,
  //! Partially in/out.
  BL_HIT_TEST_PART = 1,
  //! Fully out.
  BL_HIT_TEST_OUT = 2,

  //! The hit test failed, for example because the path contains a malformed command sequence.
  BL_HIT_TEST_INVALID = 0xFFFFFFFFu

  BL_FORCE_ENUM_UINT32(BL_HIT_TEST)
};

//! Options used to describe how geometry is approximated.
//!
//! Initialize the options from \ref bl_default_approximation_options, declared in `blend2d/core/path.h`,
//! before overriding individual values.
//!
//! The example below changes only the curve simplification tolerance.
//!
//! ```
//! // Initialize with defaults first.
//! BLApproximationOptions approx = bl_default_approximation_options;
//!
//! // Override values you want to change.
//! approx.simplify_tolerance = 0.02f;
//!
//! // ... now safely use approximation options in your code ...
//! ```
struct BLApproximationOptions {
  //! Reserved for selecting the curve offset mode. Currently unused.
  uint8_t offset_mode;
  //! Reserved for future use, must be zero.
  uint8_t reserved_flags[3];

  //! Tolerance used to flatten curves.
  float flatten_tolerance;
  //! Tolerance used to approximate cubic and conic curves with quadratic curves, in stroker coordinates.
  float simplify_tolerance;
  //! Tangent of the angle used to subdivide quadratic curves during stroking and dashing.
  //! Dashing requires a positive finite value.
  float offset_parameter;
};

//! Point specified as [x, y] using `int` as a storage type.
struct BLPointI {
  int x;
  int y;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLPointI() noexcept = default;
  BL_INLINE_CONSTEXPR BLPointI(const BLPointI&) noexcept = default;

  BL_INLINE_CONSTEXPR BLPointI(int x, int y) noexcept
    : x(x),
      y(y) {}

  BL_INLINE_NODEBUG BLPointI& operator=(const BLPointI& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLPointI& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLPointI& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0); }
  BL_INLINE_NODEBUG void reset(const BLPointI& other) noexcept { reset(other.x, other.y); }
  BL_INLINE_NODEBUG void reset(int x_value, int y_value) noexcept {
    x = x_value;
    y = y_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLPointI& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x, other.x),
      bl_equals(y, other.y)
    );
  }
#endif
};

//! Size specified as [w, h] using `int` as a storage type.
struct BLSizeI {
  int w;
  int h;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLSizeI() noexcept = default;
  BL_INLINE_CONSTEXPR BLSizeI(const BLSizeI&) noexcept = default;

  BL_INLINE_CONSTEXPR BLSizeI(int w, int h) noexcept
    : w(w),
      h(h) {}

  BL_INLINE_NODEBUG BLSizeI& operator=(const BLSizeI& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLSizeI& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLSizeI& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0); }
  BL_INLINE_NODEBUG void reset(const BLSizeI& other) noexcept { reset(other.w, other.h); }
  BL_INLINE_NODEBUG void reset(int w_value, int h_value) noexcept {
    w = w_value;
    h = h_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLSizeI& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(w, other.w),
      bl_equals(h, other.h)
    );
  }
#endif
};

//! Box specified as [x0, y0, x1, y1] using `int` as a storage type.
struct BLBoxI {
  int x0;
  int y0;
  int x1;
  int y1;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLBoxI() noexcept = default;
  BL_INLINE_CONSTEXPR BLBoxI(const BLBoxI&) noexcept = default;

  BL_INLINE_CONSTEXPR BLBoxI(int x0, int y0, int x1, int y1) noexcept
    : x0(x0),
      y0(y0),
      x1(x1),
      y1(y1) {}

  BL_INLINE_NODEBUG BLBoxI& operator=(const BLBoxI& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLBoxI& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLBoxI& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0, 0, 0); }
  BL_INLINE_NODEBUG void reset(const BLBoxI& other) noexcept { reset(other.x0, other.y0, other.x1, other.y1); }
  BL_INLINE_NODEBUG void reset(int x0_value, int y0_value, int x1_value, int y1_value) noexcept {
    x0 = x0_value;
    y0 = y0_value;
    x1 = x1_value;
    y1 = y1_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLBoxI& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x0, other.x0),
      bl_equals(y0, other.y0),
      bl_equals(x1, other.x1),
      bl_equals(y1, other.y1)
    );
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool contains(int x, int y) const noexcept {
    return bl::Internal::bool_and(x >= x0, y >= y0, x < x1, y < y1);
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool contains(const BLPointI& pt) const noexcept { return contains(pt.x, pt.y); }
#endif
};

//! Rectangle specified as [x, y, w, h] using `int` as a storage type.
struct BLRectI {
  int x;
  int y;
  int w;
  int h;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLRectI() noexcept = default;
  BL_INLINE_CONSTEXPR BLRectI(const BLRectI&) noexcept = default;

  BL_INLINE_CONSTEXPR BLRectI(int x, int y, int w, int h) noexcept
    : x(x),
      y(y),
      w(w),
      h(h) {}

  BL_INLINE_NODEBUG BLRectI& operator=(const BLRectI& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLRectI& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLRectI& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0, 0, 0); }
  BL_INLINE_NODEBUG void reset(const BLRectI& other) noexcept { reset(other.x, other.y, other.w, other.h); }
  BL_INLINE_NODEBUG void reset(int x_value, int y_value, int w_value, int h_value) noexcept {
    x = x_value;
    y = y_value;
    w = w_value;
    h = h_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLRectI& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x, other.x),
      bl_equals(y, other.y),
      bl_equals(w, other.w),
      bl_equals(h, other.h)
    );
  }
#endif
};

//! Point specified as [x, y] using `double` as a storage type.
struct BLPoint {
  double x;
  double y;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLPoint() noexcept = default;
  BL_INLINE_CONSTEXPR BLPoint(const BLPoint&) noexcept = default;

  BL_INLINE_CONSTEXPR BLPoint(const BLPointI& other) noexcept
    : x(other.x),
      y(other.y) {}

  BL_INLINE_CONSTEXPR BLPoint(double x, double y) noexcept
    : x(x),
      y(y) {}

  BL_INLINE_NODEBUG BLPoint& operator=(const BLPoint& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLPoint& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLPoint& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0); }
  BL_INLINE_NODEBUG void reset(const BLPoint& other) noexcept { reset(other.x, other.y); }
  BL_INLINE_NODEBUG void reset(double x_value, double y_value) noexcept {
    x = x_value;
    y = y_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLPoint& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x, other.x),
      bl_equals(y, other.y)
    );
  }
#endif
};

//! Size specified as [w, h] using `double` as a storage type.
struct BLSize {
  double w;
  double h;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLSize() noexcept = default;
  BL_INLINE_CONSTEXPR BLSize(const BLSize&) noexcept = default;

  BL_INLINE_CONSTEXPR BLSize(double w, double h) noexcept
    : w(w),
      h(h) {}

  BL_INLINE_CONSTEXPR BLSize(const BLSizeI& other) noexcept
    : w(other.w),
      h(other.h) {}

  BL_INLINE_NODEBUG BLSize& operator=(const BLSize& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLSize& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLSize& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0); }
  BL_INLINE_NODEBUG void reset(const BLSize& other) noexcept { reset(other.w, other.h); }
  BL_INLINE_NODEBUG void reset(double w_value, double h_value) noexcept {
    w = w_value;
    h = h_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLSize& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(w, other.w),
      bl_equals(h, other.h)
    );
  }
#endif
};

//! Box specified as [x0, y0, x1, y1] using `double` as a storage type.
struct BLBox {
  double x0;
  double y0;
  double x1;
  double y1;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLBox() noexcept = default;
  BL_INLINE_CONSTEXPR BLBox(const BLBox&) noexcept = default;

  BL_INLINE_CONSTEXPR BLBox(const BLBoxI& other) noexcept
    : x0(other.x0),
      y0(other.y0),
      x1(other.x1),
      y1(other.y1) {}

  BL_INLINE_CONSTEXPR BLBox(double x0, double y0, double x1, double y1) noexcept
    : x0(x0),
      y0(y0),
      x1(x1),
      y1(y1) {}

  BL_INLINE_NODEBUG BLBox& operator=(const BLBox& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLBox& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLBox& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLBox& other) noexcept { reset(other.x0, other.y0, other.x1, other.y1); }
  BL_INLINE_NODEBUG void reset(double x0_value, double y0_value, double x1_value, double y1_value) noexcept {
    x0 = x0_value;
    y0 = y0_value;
    x1 = x1_value;
    y1 = y1_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLBox& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x0, other.x0),
      bl_equals(y0, other.y0),
      bl_equals(x1, other.x1),
      bl_equals(y1, other.y1)
    );
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool contains(double x, double y) const noexcept {
    return bl::Internal::bool_and(x >= x0, y >= y0, x < x1, y < y1);
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool contains(const BLPoint& pt) const noexcept { return contains(pt.x, pt.y); }
#endif
};

//! Rectangle specified as [x, y, w, h] using `double` as a storage type.
struct BLRect {
  double x;
  double y;
  double w;
  double h;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLRect() noexcept = default;
  BL_INLINE_CONSTEXPR BLRect(const BLRect&) noexcept = default;

  BL_INLINE_CONSTEXPR BLRect(const BLRectI& other) noexcept
    : x(other.x),
      y(other.y),
      w(other.w),
      h(other.h) {}

  BL_INLINE_CONSTEXPR BLRect(double x, double y, double w, double h) noexcept
    : x(x), y(y), w(w), h(h) {}

  BL_INLINE_NODEBUG BLRect& operator=(const BLRect& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLRect& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLRect& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLRect& other) noexcept { reset(other.x, other.y, other.w, other.h); }
  BL_INLINE_NODEBUG void reset(double x_value, double y_value, double w_value, double h_value) noexcept {
    x = x_value;
    y = y_value;
    w = w_value;
    h = h_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLRect& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x, other.x),
      bl_equals(y, other.y),
      bl_equals(w, other.w),
      bl_equals(h, other.h)
    );
  }
#endif
};

//! Line specified as [x0, y0, x1, y1] using `double` as a storage type.
struct BLLine {
  double x0, y0;
  double x1, y1;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLLine() noexcept = default;
  BL_INLINE_CONSTEXPR BLLine(const BLLine&) noexcept = default;

  BL_INLINE_CONSTEXPR BLLine(double x0, double y0, double x1, double y1) noexcept
    : x0(x0), y0(y0), x1(x1), y1(y1) {}

  BL_INLINE_NODEBUG BLLine& operator=(const BLLine& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLLine& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLLine& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLLine& other) noexcept { reset(other.x0, other.y0, other.x1, other.y1); }
  BL_INLINE_NODEBUG void reset(double x0_value, double y0_value, double x1_value, double y1_value) noexcept {
    x0 = x0_value;
    y0 = y0_value;
    x1 = x1_value;
    y1 = y1_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLLine& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x0, other.x0),
      bl_equals(y0, other.y0),
      bl_equals(x1, other.x1),
      bl_equals(y1, other.y1)
    );
  }
#endif
};

//! Triangle data specified as [x0, y0, x1, y1, x2, y2] using `double` as a storage type.
struct BLTriangle {
  double x0, y0;
  double x1, y1;
  double x2, y2;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLTriangle() noexcept = default;
  BL_INLINE_CONSTEXPR BLTriangle(const BLTriangle&) noexcept = default;

  BL_INLINE_CONSTEXPR BLTriangle(double x0, double y0, double x1, double y1, double x2, double y2) noexcept
    : x0(x0), y0(y0), x1(x1), y1(y1), x2(x2), y2(y2) {}

  BL_INLINE_NODEBUG BLTriangle& operator=(const BLTriangle& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLTriangle& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLTriangle& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLTriangle& other) noexcept { reset(other.x0, other.y0, other.x1, other.y1, other.x2, other.y2); }
  BL_INLINE_NODEBUG void reset(double x0_value, double y0_value, double x1_value, double y1_value, double x2_value, double y2_value) noexcept {
    x0 = x0_value;
    y0 = y0_value;
    x1 = x1_value;
    y1 = y1_value;
    x2 = x2_value;
    y2 = y2_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLTriangle& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x0, other.x0), bl_equals(y0, other.y0),
      bl_equals(x1, other.x1), bl_equals(y1, other.y1),
      bl_equals(x2, other.x2), bl_equals(y2, other.y2)
    );
  }
#endif
};

//! Rounded rectangle specified as [x, y, w, h, rx, ry] using `double` as a storage type.
struct BLRoundRect {
  double x, y, w, h;
  double rx, ry;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLRoundRect() noexcept = default;
  BL_INLINE_CONSTEXPR BLRoundRect(const BLRoundRect&) noexcept = default;

  BL_INLINE_CONSTEXPR BLRoundRect(const BLRect& rect, double r) noexcept
    : x(rect.x), y(rect.y), w(rect.w), h(rect.h), rx(r), ry(r) {}

  BL_INLINE_CONSTEXPR BLRoundRect(const BLRect& rect, double rx, double ry) noexcept
    : x(rect.x), y(rect.y), w(rect.w), h(rect.h), rx(rx), ry(ry) {}

  BL_INLINE_CONSTEXPR BLRoundRect(double x, double y, double w, double h, double r) noexcept
    : x(x), y(y), w(w), h(h), rx(r), ry(r) {}

  BL_INLINE_CONSTEXPR BLRoundRect(double x, double y, double w, double h, double rx, double ry) noexcept
    : x(x), y(y), w(w), h(h), rx(rx), ry(ry) {}

  BL_INLINE_NODEBUG BLRoundRect& operator=(const BLRoundRect& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLRoundRect& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLRoundRect& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0, 0.0, 0.0); }

  BL_INLINE_NODEBUG void reset(const BLRoundRect& other) noexcept {
    reset(other.x, other.y, other.w, other.h, other.rx, other.ry);
  }

  BL_INLINE_NODEBUG void reset(double x_value, double y_value, double w_value, double h_value, double r_value) noexcept {
    reset(x_value, y_value, w_value, h_value, r_value, r_value);
  }

  BL_INLINE_NODEBUG void reset(double x_value, double y_value, double w_value, double h_value, double rx_value, double ry_value) noexcept {
    x = x_value;
    y = y_value;
    w = w_value;
    h = h_value;
    rx = rx_value;
    ry = ry_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLRoundRect& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(x, other.x),
      bl_equals(y, other.y),
      bl_equals(w, other.w),
      bl_equals(h, other.h),
      bl_equals(rx, other.rx),
      bl_equals(rx, other.ry)
    );
  }
#endif
};

//! Circle specified as [cx, cy, r] using `double` as a storage type.
struct BLCircle {
  double cx, cy;
  double r;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLCircle() noexcept = default;
  BL_INLINE_CONSTEXPR BLCircle(const BLCircle&) noexcept = default;

  BL_INLINE_CONSTEXPR BLCircle(double cx, double cy, double r) noexcept
    : cx(cx), cy(cy), r(r) {}

  BL_INLINE_NODEBUG BLCircle& operator=(const BLCircle& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLCircle& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLCircle& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLCircle& other) noexcept { reset(other.cx, other.cy, other.r); }
  BL_INLINE_NODEBUG void reset(double cx_value, double cy_value, double r_value) noexcept {
    cx = cx_value;
    cy = cy_value;
    r = r_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLCircle& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(cx, other.cx),
      bl_equals(cy, other.cy),
      bl_equals(r, other.r)
    );
  }
#endif
};

//! Ellipse specified as [cx, cy, rx, ry] using `double` as a storage type.
struct BLEllipse {
  double cx, cy;
  double rx, ry;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLEllipse() noexcept = default;
  BL_INLINE_CONSTEXPR BLEllipse(const BLEllipse&) noexcept = default;

  BL_INLINE_CONSTEXPR BLEllipse(double cx, double cy, double r) noexcept
    : cx(cx), cy(cy), rx(r), ry(r) {}

  BL_INLINE_CONSTEXPR BLEllipse(double cx, double cy, double rx, double ry) noexcept
    : cx(cx), cy(cy), rx(rx), ry(ry) {}

  BL_INLINE_NODEBUG BLEllipse& operator=(const BLEllipse& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLEllipse& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLEllipse& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0); }
  BL_INLINE_NODEBUG void reset(const BLEllipse& other) noexcept { reset(other.cx, other.cy, other.rx, other.ry); }
  BL_INLINE_NODEBUG void reset(double cx, double cy, double r) noexcept { reset(cx, cy, r, r); }

  BL_INLINE_NODEBUG void reset(double cx_value, double cy_value, double rx_value, double ry_value) noexcept {
    cx = cx_value;
    cy = cy_value;
    rx = rx_value;
    ry = ry_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLEllipse& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(cx, other.cx),
      bl_equals(cy, other.cy),
      bl_equals(rx, other.rx),
      bl_equals(ry, other.ry)
    );
  }
#endif
};

//! Arc specified as [cx, cy, rx, ry, start, sweep] using `double` as a storage type.
struct BLArc {
  double cx, cy;
  double rx, ry;
  //! Start angle in radians.
  double start;
  //! Sweep angle in radians.
  double sweep;

#ifdef __cplusplus
  BL_INLINE_NODEBUG BLArc() noexcept = default;

  BL_INLINE_CONSTEXPR BLArc(const BLArc&) noexcept = default;

  BL_INLINE_CONSTEXPR BLArc(double cx, double cy, double rx, double ry, double start, double sweep) noexcept
    : cx(cx), cy(cy), rx(rx), ry(ry), start(start), sweep(sweep) {}

  BL_INLINE_NODEBUG BLArc& operator=(const BLArc& other) noexcept = default;

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLArc& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLArc& other) const noexcept { return !equals(other); }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0.0, 0.0, 0.0, 0.0, 0.0, 0.0); }

  BL_INLINE_NODEBUG void reset(const BLArc& other) noexcept {
    reset(other.cx, other.cy, other.rx, other.ry, other.start, other.sweep);
  }

  BL_INLINE_NODEBUG void reset(double cx_value, double cy_value, double rx_value, double ry_value, double start_value, double sweep_value) noexcept {
    cx = cx_value;
    cy = cy_value;
    rx = rx_value;
    ry = ry_value;
    start = start_value;
    sweep = sweep_value;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLArc& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(cx   , other.cx   ),
      bl_equals(cy   , other.cy   ),
      bl_equals(rx   , other.rx   ),
      bl_equals(ry   , other.ry   ),
      bl_equals(start, other.start),
      bl_equals(sweep, other.sweep)
    );
  }
#endif
};

//! \}

#ifdef __cplusplus
//! \addtogroup bl_geometry
//! \{

//! \name Global Specializations
//! \{

template<> BL_INLINE_CONSTEXPR BLPoint bl_abs(const BLPoint& a) noexcept { return BLPoint(bl_abs(a.x), bl_abs(a.y)); }
template<> BL_INLINE_CONSTEXPR BLPoint bl_min(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(bl_min(a.x, b.x), bl_min(a.y, b.y)); }
template<> BL_INLINE_CONSTEXPR BLPoint bl_max(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(bl_max(a.x, b.x), bl_max(a.y, b.y)); }

template<> BL_INLINE_CONSTEXPR BLSize bl_abs(const BLSize& a) noexcept { return BLSize(bl_abs(a.w), bl_abs(a.h)); }
template<> BL_INLINE_CONSTEXPR BLSize bl_min(const BLSize& a, const BLSize& b) noexcept { return BLSize(bl_min(a.w, b.w), bl_min(a.h, b.h)); }
template<> BL_INLINE_CONSTEXPR BLSize bl_max(const BLSize& a, const BLSize& b) noexcept { return BLSize(bl_max(a.w, b.w), bl_max(a.h, b.h)); }

static BL_INLINE_CONSTEXPR BLPoint bl_min(const BLPoint& a, double b) noexcept { return BLPoint(bl_min(a.x, b), bl_min(a.y, b)); }
static BL_INLINE_CONSTEXPR BLPoint bl_min(double a, const BLPoint& b) noexcept { return BLPoint(bl_min(a, b.x), bl_min(a, b.y)); }

static BL_INLINE_CONSTEXPR BLPoint bl_max(const BLPoint& a, double b) noexcept { return BLPoint(bl_max(a.x, b), bl_max(a.y, b)); }
static BL_INLINE_CONSTEXPR BLPoint bl_max(double a, const BLPoint& b) noexcept { return BLPoint(bl_max(a, b.x), bl_max(a, b.y)); }

static BL_INLINE_CONSTEXPR BLPoint bl_clamp(const BLPoint& a, double b, double c) noexcept { return bl_min(c, bl_max(b, a)); }

//! \}

//! \name Overloaded Operators
//! \{

static BL_INLINE_CONSTEXPR BLPointI operator-(const BLPointI& self) noexcept { return BLPointI(-self.x, -self.y); }

static BL_INLINE_CONSTEXPR BLPointI operator+(const BLPointI& a, int b) noexcept { return BLPointI(a.x + b, a.y + b); }
static BL_INLINE_CONSTEXPR BLPointI operator-(const BLPointI& a, int b) noexcept { return BLPointI(a.x - b, a.y - b); }
static BL_INLINE_CONSTEXPR BLPointI operator*(const BLPointI& a, int b) noexcept { return BLPointI(a.x * b, a.y * b); }

static BL_INLINE_CONSTEXPR BLPointI operator+(int a, const BLPointI& b) noexcept { return BLPointI(a + b.x, a + b.y); }
static BL_INLINE_CONSTEXPR BLPointI operator-(int a, const BLPointI& b) noexcept { return BLPointI(a - b.x, a - b.y); }
static BL_INLINE_CONSTEXPR BLPointI operator*(int a, const BLPointI& b) noexcept { return BLPointI(a * b.x, a * b.y); }

static BL_INLINE_CONSTEXPR BLPointI operator+(const BLPointI& a, const BLPointI& b) noexcept { return BLPointI(a.x + b.x, a.y + b.y); }
static BL_INLINE_CONSTEXPR BLPointI operator-(const BLPointI& a, const BLPointI& b) noexcept { return BLPointI(a.x - b.x, a.y - b.y); }
static BL_INLINE_CONSTEXPR BLPointI operator*(const BLPointI& a, const BLPointI& b) noexcept { return BLPointI(a.x * b.x, a.y * b.y); }

static BL_INLINE_NODEBUG BLPointI& operator+=(BLPointI& a, int b) noexcept { a.reset(a.x + b, a.y + b); return a; }
static BL_INLINE_NODEBUG BLPointI& operator-=(BLPointI& a, int b) noexcept { a.reset(a.x - b, a.y - b); return a; }
static BL_INLINE_NODEBUG BLPointI& operator*=(BLPointI& a, int b) noexcept { a.reset(a.x * b, a.y * b); return a; }
static BL_INLINE_NODEBUG BLPointI& operator/=(BLPointI& a, int b) noexcept { a.reset(a.x / b, a.y / b); return a; }

static BL_INLINE_NODEBUG BLPointI& operator+=(BLPointI& a, const BLPointI& b) noexcept { a.reset(a.x + b.x, a.y + b.y); return a; }
static BL_INLINE_NODEBUG BLPointI& operator-=(BLPointI& a, const BLPointI& b) noexcept { a.reset(a.x - b.x, a.y - b.y); return a; }
static BL_INLINE_NODEBUG BLPointI& operator*=(BLPointI& a, const BLPointI& b) noexcept { a.reset(a.x * b.x, a.y * b.y); return a; }
static BL_INLINE_NODEBUG BLPointI& operator/=(BLPointI& a, const BLPointI& b) noexcept { a.reset(a.x / b.x, a.y / b.y); return a; }

static BL_INLINE_CONSTEXPR BLPoint operator-(const BLPoint& a) noexcept { return BLPoint(-a.x, -a.y); }

static BL_INLINE_CONSTEXPR BLPoint operator+(const BLPoint& a, double b) noexcept { return BLPoint(a.x + b, a.y + b); }
static BL_INLINE_CONSTEXPR BLPoint operator-(const BLPoint& a, double b) noexcept { return BLPoint(a.x - b, a.y - b); }
static BL_INLINE_CONSTEXPR BLPoint operator*(const BLPoint& a, double b) noexcept { return BLPoint(a.x * b, a.y * b); }
static BL_INLINE_CONSTEXPR BLPoint operator/(const BLPoint& a, double b) noexcept { return BLPoint(a.x / b, a.y / b); }

static BL_INLINE_CONSTEXPR BLPoint operator+(double a, const BLPoint& b) noexcept { return BLPoint(a + b.x, a + b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator-(double a, const BLPoint& b) noexcept { return BLPoint(a - b.x, a - b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator*(double a, const BLPoint& b) noexcept { return BLPoint(a * b.x, a * b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator/(double a, const BLPoint& b) noexcept { return BLPoint(a / b.x, a / b.y); }

static BL_INLINE_CONSTEXPR BLPoint operator+(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(a.x + b.x, a.y + b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator-(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(a.x - b.x, a.y - b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator*(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(a.x * b.x, a.y * b.y); }
static BL_INLINE_CONSTEXPR BLPoint operator/(const BLPoint& a, const BLPoint& b) noexcept { return BLPoint(a.x / b.x, a.y / b.y); }

static BL_INLINE_NODEBUG BLPoint& operator+=(BLPoint& a, double b) noexcept { a.reset(a.x + b, a.y + b); return a; }
static BL_INLINE_NODEBUG BLPoint& operator-=(BLPoint& a, double b) noexcept { a.reset(a.x - b, a.y - b); return a; }
static BL_INLINE_NODEBUG BLPoint& operator*=(BLPoint& a, double b) noexcept { a.reset(a.x * b, a.y * b); return a; }
static BL_INLINE_NODEBUG BLPoint& operator/=(BLPoint& a, double b) noexcept { a.reset(a.x / b, a.y / b); return a; }

static BL_INLINE_NODEBUG BLPoint& operator+=(BLPoint& a, const BLPoint& b) noexcept { a.reset(a.x + b.x, a.y + b.y); return a; }
static BL_INLINE_NODEBUG BLPoint& operator-=(BLPoint& a, const BLPoint& b) noexcept { a.reset(a.x - b.x, a.y - b.y); return a; }
static BL_INLINE_NODEBUG BLPoint& operator*=(BLPoint& a, const BLPoint& b) noexcept { a.reset(a.x * b.x, a.y * b.y); return a; }
static BL_INLINE_NODEBUG BLPoint& operator/=(BLPoint& a, const BLPoint& b) noexcept { a.reset(a.x / b.x, a.y / b.y); return a; }

static BL_INLINE_CONSTEXPR BLBox operator+(double a, const BLBox& b) noexcept { return BLBox(a + b.x0, a + b.y0, a + b.x1, a + b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator-(double a, const BLBox& b) noexcept { return BLBox(a - b.x0, a - b.y0, a - b.x1, a - b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator*(double a, const BLBox& b) noexcept { return BLBox(a * b.x0, a * b.y0, a * b.x1, a * b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator/(double a, const BLBox& b) noexcept { return BLBox(a / b.x0, a / b.y0, a / b.x1, a / b.y1); }

static BL_INLINE_CONSTEXPR BLBox operator+(const BLBox& a, double b) noexcept { return BLBox(a.x0 + b, a.y0 + b, a.x1 + b, a.y1 + b); }
static BL_INLINE_CONSTEXPR BLBox operator-(const BLBox& a, double b) noexcept { return BLBox(a.x0 - b, a.y0 - b, a.x1 - b, a.y1 - b); }
static BL_INLINE_CONSTEXPR BLBox operator*(const BLBox& a, double b) noexcept { return BLBox(a.x0 * b, a.y0 * b, a.x1 * b, a.y1 * b); }
static BL_INLINE_CONSTEXPR BLBox operator/(const BLBox& a, double b) noexcept { return BLBox(a.x0 / b, a.y0 / b, a.x1 / b, a.y1 / b); }

static BL_INLINE_CONSTEXPR BLBox operator+(const BLPoint& a, const BLBox& b) noexcept { return BLBox(a.x + b.x0, a.y + b.y0, a.x + b.x1, a.y + b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator-(const BLPoint& a, const BLBox& b) noexcept { return BLBox(a.x - b.x0, a.y - b.y0, a.x - b.x1, a.y - b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator*(const BLPoint& a, const BLBox& b) noexcept { return BLBox(a.x * b.x0, a.y * b.y0, a.x * b.x1, a.y * b.y1); }
static BL_INLINE_CONSTEXPR BLBox operator/(const BLPoint& a, const BLBox& b) noexcept { return BLBox(a.x / b.x0, a.y / b.y0, a.x / b.x1, a.y / b.y1); }

static BL_INLINE_CONSTEXPR BLBox operator+(const BLBox& a, const BLPoint& b) noexcept { return BLBox(a.x0 + b.x, a.y0 + b.y, a.x1 + b.x, a.y1 + b.y); }
static BL_INLINE_CONSTEXPR BLBox operator-(const BLBox& a, const BLPoint& b) noexcept { return BLBox(a.x0 - b.x, a.y0 - b.y, a.x1 - b.x, a.y1 - b.y); }
static BL_INLINE_CONSTEXPR BLBox operator*(const BLBox& a, const BLPoint& b) noexcept { return BLBox(a.x0 * b.x, a.y0 * b.y, a.x1 * b.x, a.y1 * b.y); }
static BL_INLINE_CONSTEXPR BLBox operator/(const BLBox& a, const BLPoint& b) noexcept { return BLBox(a.x0 / b.x, a.y0 / b.y, a.x1 / b.x, a.y1 / b.y); }

static BL_INLINE_NODEBUG BLBox& operator+=(BLBox& a, double b) noexcept { a.reset(a.x0 + b, a.y0 + b, a.x1 + b, a.y1 + b); return a; }
static BL_INLINE_NODEBUG BLBox& operator-=(BLBox& a, double b) noexcept { a.reset(a.x0 - b, a.y0 - b, a.x1 - b, a.y1 - b); return a; }
static BL_INLINE_NODEBUG BLBox& operator*=(BLBox& a, double b) noexcept { a.reset(a.x0 * b, a.y0 * b, a.x1 * b, a.y1 * b); return a; }
static BL_INLINE_NODEBUG BLBox& operator/=(BLBox& a, double b) noexcept { a.reset(a.x0 / b, a.y0 / b, a.x1 / b, a.y1 / b); return a; }

static BL_INLINE_NODEBUG BLBox& operator+=(BLBox& a, const BLPoint& b) noexcept { a.reset(a.x0 + b.x, a.y0 + b.y, a.x1 + b.x, a.y1 + b.y); return a; }
static BL_INLINE_NODEBUG BLBox& operator-=(BLBox& a, const BLPoint& b) noexcept { a.reset(a.x0 - b.x, a.y0 - b.y, a.x1 - b.x, a.y1 - b.y); return a; }
static BL_INLINE_NODEBUG BLBox& operator*=(BLBox& a, const BLPoint& b) noexcept { a.reset(a.x0 * b.x, a.y0 * b.y, a.x1 * b.x, a.y1 * b.y); return a; }
static BL_INLINE_NODEBUG BLBox& operator/=(BLBox& a, const BLPoint& b) noexcept { a.reset(a.x0 / b.x, a.y0 / b.y, a.x1 / b.x, a.y1 / b.y); return a; }

//! \}

//! \}
#endif

#endif // BLEND2D_CORE_GEOMETRY_H_INCLUDED
