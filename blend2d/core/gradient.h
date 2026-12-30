// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_GRADIENT_H_INCLUDED
#define BLEND2D_CORE_GRADIENT_H_INCLUDED

#include <blend2d/core/geometry.h>
#include <blend2d/core/matrix.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/rgba.h>
#include <blend2d/core/span.h>

//! \addtogroup bl_styling
//! \{

//! \name BLGradient - Constants
//! \{

//! Gradient type.
BL_DEFINE_ENUM(BLGradientType) {
  //! Linear gradient type.
  BL_GRADIENT_TYPE_LINEAR = 0,
  //! Radial gradient type.
  BL_GRADIENT_TYPE_RADIAL = 1,
  //! Conic gradient type.
  BL_GRADIENT_TYPE_CONIC = 2,

  //! Maximum value of `BLGradientType`.
  BL_GRADIENT_TYPE_MAX_VALUE = 2

  BL_FORCE_ENUM_UINT32(BL_GRADIENT_TYPE)
};

//! Index of a gradient parameter. Some indices have different meanings depending on the gradient type.
BL_DEFINE_ENUM(BLGradientValue) {
  //! The `x` coordinate of the start of a linear gradient or the center of a radial or conic gradient.
  BL_GRADIENT_VALUE_COMMON_X0 = 0,
  //! The `y` coordinate of the start of a linear gradient or the center of a radial or conic gradient.
  BL_GRADIENT_VALUE_COMMON_Y0 = 1,
  //! The `x` coordinate of the end of a linear gradient or the focal point of a radial gradient.
  BL_GRADIENT_VALUE_COMMON_X1 = 2,
  //! The `y` coordinate of the end of a linear gradient or the focal point of a radial gradient.
  BL_GRADIENT_VALUE_COMMON_Y1 = 3,
  //! Radius at the center of a radial gradient.
  BL_GRADIENT_VALUE_RADIAL_R0 = 4,
  //! Radius at the focal point of a radial gradient.
  BL_GRADIENT_VALUE_RADIAL_R1 = 5,
  //! Conic gradient starting angle in radians.
  BL_GRADIENT_VALUE_CONIC_ANGLE = 2,
  //! Number of conic gradient cycles per full revolution.
  BL_GRADIENT_VALUE_CONIC_REPEAT = 3,

  //! Maximum value of `BLGradientValue`.
  BL_GRADIENT_VALUE_MAX_VALUE = 5

  BL_FORCE_ENUM_UINT32(BL_GRADIENT_VALUE)
};

//! Selects which gradient stops to remove at a given offset.
BL_DEFINE_ENUM(BLGradientStopRemovePolicy) {
  //! Removes the first stop at the offset. This is the default policy.
  BL_GRADIENT_STOP_REMOVE_POLICY_FIRST = 0,
  //! Removes the second stop at the offset. If there is only one matching stop, returns \ref BL_ERROR_NO_ENTRY.
  BL_GRADIENT_STOP_REMOVE_POLICY_SECOND = 1,
  //! Removes all stops at the offset.
  BL_GRADIENT_STOP_REMOVE_POLICY_ALL = 2,

  //! Maximum value of `BLGradientStopRemovePolicy`.
  BL_GRADIENT_STOP_REMOVE_POLICY_MAX_VALUE = 2

  BL_FORCE_ENUM_UINT32(BL_GRADIENT_STOP_REMOVE_POLICY)
};

//! Gradient rendering quality.
BL_DEFINE_ENUM(BLGradientQuality) {
  //! Uses nearest-neighbor sampling.
  BL_GRADIENT_QUALITY_NEAREST = 0,

  //! Uses smoothing when if available (currently never available and internally bails to nearest-neighbor sampling).
  BL_GRADIENT_QUALITY_SMOOTH = 1,

  //! Requests implementation-specific dithering to reduce banding. A8 render targets use nearest-neighbor sampling.
  BL_GRADIENT_QUALITY_DITHER = 2,

  //! Maximum value of `BLGradientQuality`.
  BL_GRADIENT_QUALITY_MAX_VALUE = 2

  BL_FORCE_ENUM_UINT32(BL_GRADIENT_QUALITY)
};

//! \}

//! \name BLGradient - Structs
//! \{

//! Defines a color and its offset along a \ref BLGradient. Stops at different offsets define a gradual color
//! transition. Two stops can share an offset to create a sharp transition.
struct BLGradientStop {
  //! Position along the gradient in the range `[0, 1]`.
  double offset;
  //! Color at the stop.
  BLRgba64 rgba;

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLGradientStop() noexcept = default;
  BL_INLINE_CONSTEXPR BLGradientStop(const BLGradientStop& other) noexcept = default;

  BL_INLINE_NODEBUG BLGradientStop(double offset_value, const BLRgba32& rgba32_value) noexcept
    : offset(offset_value),
      rgba(rgba32_value) {}

  BL_INLINE_NODEBUG BLGradientStop(double offset_value, const BLRgba64& rgba64_value) noexcept
    : offset(offset_value),
      rgba(rgba64_value) {}

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG BLGradientStop& operator=(const BLGradientStop& other) noexcept = default;

  BL_INLINE_NODEBUG bool operator==(const BLGradientStop& other) const noexcept { return  equals(other); }
  BL_INLINE_NODEBUG bool operator!=(const BLGradientStop& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept {
    offset = 0.0;
    rgba.reset();
  }

  BL_INLINE_NODEBUG void reset(double offset_value, const BLRgba32& rgba32_value) noexcept {
    offset = offset_value;
    rgba.reset(rgba32_value);
  }

  BL_INLINE_NODEBUG void reset(double offset_value, const BLRgba64& rgba64_value) noexcept {
    offset = offset_value;
    rgba.reset(rgba64_value);
  }

  BL_INLINE_NODEBUG bool equals(const BLGradientStop& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(offset, other.offset),
      bl_equals(rgba, other.rgba)
    );
  }

  //! \}
#endif
};

//! Linear gradient values packed into a structure.
struct BLLinearGradientValues {
  double x0;
  double y0;
  double x1;
  double y1;

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLLinearGradientValues() noexcept = default;
  BL_INLINE_NODEBUG BLLinearGradientValues(const BLLinearGradientValues& other) noexcept = default;
  BL_INLINE_NODEBUG BLLinearGradientValues& operator=(const BLLinearGradientValues& other) noexcept = default;

  BL_INLINE_NODEBUG BLLinearGradientValues(double x0_value, double y0_value, double x1_value, double y1_value) noexcept
    : x0(x0_value),
      y0(y0_value),
      x1(x1_value),
      y1(y1_value) {}

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLLinearGradientValues{}; }

  //! \}
#endif
};

//! Radial gradient values packed into a structure.
struct BLRadialGradientValues {
  double x0;
  double y0;
  double x1;
  double y1;
  double r0;
  double r1;

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLRadialGradientValues() noexcept = default;
  BL_INLINE_NODEBUG BLRadialGradientValues(const BLRadialGradientValues& other) noexcept = default;
  BL_INLINE_NODEBUG BLRadialGradientValues& operator=(const BLRadialGradientValues& other) noexcept = default;

  BL_INLINE_NODEBUG BLRadialGradientValues(double x0_value, double y0_value, double x1_value, double y1_value, double r0_value, double r1_value = 0.0) noexcept
    : x0(x0_value),
      y0(y0_value),
      x1(x1_value),
      y1(y1_value),
      r0(r0_value),
      r1(r1_value) {}

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLRadialGradientValues{}; }

  //! \}
#endif
};

//! Conic gradient values packed into a structure.
struct BLConicGradientValues {
  //! The `x` coordinate of the center.
  double x0;
  //! The `y` coordinate of the center.
  double y0;
  //! Starting angle in radians.
  double angle;
  //! Number of gradient cycles per full revolution.
  double repeat;

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLConicGradientValues() noexcept = default;
  BL_INLINE_NODEBUG BLConicGradientValues(const BLConicGradientValues& other) noexcept = default;
  BL_INLINE_NODEBUG BLConicGradientValues& operator=(const BLConicGradientValues& other) noexcept = default;

  //! Sets the center, starting angle in radians, and cycles per revolution. `repeat_value` defaults to `1.0`.
  BL_INLINE_NODEBUG BLConicGradientValues(double x0_value, double y0_value, double angle_value, double repeat_value = 1.0) noexcept
    : x0(x0_value),
      y0(y0_value),
      angle(angle_value),
      repeat(repeat_value) {}

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLConicGradientValues{}; }

  //! \}
#endif
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLGradient - C API
//! \{

//! \cond INTERNAL
//! Gradient [C API Impl].
struct BLGradientImpl {
  //! Gradient transformation matrix.
  BLMatrix2D transform;

  union {
    //! Gradient parameters indexed by \ref BLGradientValue.
    double values[BL_GRADIENT_VALUE_MAX_VALUE + 1];
    //! Linear parameters.
    BLLinearGradientValues linear;
    //! Radial parameters.
    BLRadialGradientValues radial;
    //! Conic parameters.
    BLConicGradientValues conic;
  };
};
//! \endcond

//! Gradient [C API].
struct BLGradientCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLGradient, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_GRADIENT,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kNative32>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_gradient_init(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_init_move(BLGradientCore* self, BLGradientCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_init_weak(BLGradientCore* self, const BLGradientCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_init_as(BLGradientCore* self, BLGradientType type, const void* values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D* transform) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_destroy(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_reset(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_assign_move(BLGradientCore* self, BLGradientCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_assign_weak(BLGradientCore* self, const BLGradientCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_create(BLGradientCore* self, BLGradientType type, const void* values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D* transform) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_shrink(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_reserve(BLGradientCore* self, size_t n) BL_NOEXCEPT_C;
BL_API BLGradientType BL_CDECL bl_gradient_get_type(const BLGradientCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_gradient_set_type(BLGradientCore* self, BLGradientType type) BL_NOEXCEPT_C;
BL_API BLExtendMode BL_CDECL bl_gradient_get_extend_mode(const BLGradientCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_gradient_set_extend_mode(BLGradientCore* self, BLExtendMode extend_mode) BL_NOEXCEPT_C;
BL_API double BL_CDECL bl_gradient_get_value(const BLGradientCore* self, size_t index) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_gradient_set_value(BLGradientCore* self, size_t index, double value) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_set_values(BLGradientCore* self, size_t index, const double* values, size_t n) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_gradient_get_size(const BLGradientCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API size_t BL_CDECL bl_gradient_get_capacity(const BLGradientCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API const BLGradientStop* BL_CDECL bl_gradient_get_stops(const BLGradientCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_gradient_reset_stops(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_assign_stops(BLGradientCore* self, const BLGradientStop* stops, size_t n) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_add_stop_rgba32(BLGradientCore* self, double offset, uint32_t argb32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_add_stop_rgba64(BLGradientCore* self, double offset, uint64_t argb64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_remove_stop(BLGradientCore* self, size_t index) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_remove_stop_by_offset(BLGradientCore* self, double offset, BLGradientStopRemovePolicy policy) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_remove_stops_by_index(BLGradientCore* self, size_t r_start, size_t r_end) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_remove_stops_by_offset(BLGradientCore* self, double offset_min, double offset_max) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_replace_stop_rgba32(BLGradientCore* self, size_t index, double offset, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_replace_stop_rgba64(BLGradientCore* self, size_t index, double offset, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_gradient_index_of_stop(const BLGradientCore* self, double offset) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_gradient_get_transform(const BLGradientCore* self, BLMatrix2D* transform_out) BL_NOEXCEPT_C;
BL_API BLTransformType BL_CDECL bl_gradient_get_transform_type(const BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_set_transform(BLGradientCore* self, const BLMatrix2D* transform) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_reset_transform(BLGradientCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_gradient_apply_transform_op(BLGradientCore* self, BLTransformOp op_type, const void* op_data) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_gradient_equals(const BLGradientCore* a, const BLGradientCore* b) BL_NOEXCEPT_C BL_PURE;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_styling
//! \{

//! \name BLGradient - C++ API
//! \{
#ifdef __cplusplus

//! Gradient [C++ API].
//!
//! Constructors that take gradient parameters leave the gradient in its default-constructed state if creation
//! fails. Use \ref create() to obtain the result code.
class BLGradient final : public BLGradientCore {
public:
  //! \cond INTERNAL

  static constexpr uint8_t kDefaultMetaFlags = BLObjectDetail::kMetaFlagD;

  using ExtendModeField    = bl::ObjectLayer::PayloadField<BLExtendMode   , 0x000Fu>; // 4 bits.
  using TransformTypeField = bl::ObjectLayer::PayloadField<BLTransformType, 0x00F0u>; // 4 bits.
  using GradientTypeField  = bl::ObjectLayer::PayloadField<BLGradientType , 0xF000u>; // 4 bits.

  //! \endcond

  //! \name Construction & Destruction
  //! \{

  //! Creates a default gradient.
  //!
  //! The default gradient has type \ref BL_GRADIENT_TYPE_LINEAR, all parameter values set to zero, and no stops.
  BL_INLINE BLGradient() noexcept {
    bl_gradient_init(this);

    // Assume a default constructed BLGradient.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  //! Move constructor.
  //!
  //! The `other` gradient is reset to its default-constructed state after the move.
  BL_INLINE BLGradient(BLGradient&& other) noexcept {
    bl_gradient_init_move(this, &other);

    // Assume a default initialized `other`.
    BL_ASSUME(other._d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  //! Copy constructor creates a weak copy of `other`.
  BL_INLINE BLGradient(const BLGradient& other) noexcept {
    bl_gradient_init_weak(this, &other);
  }

  BL_INLINE explicit BLGradient(BLGradientType type, const double* values = nullptr) noexcept {
    bl_gradient_init_as(this, type, values, BL_EXTEND_MODE_PAD, nullptr, 0, nullptr);
  }

  BL_INLINE explicit BLGradient(const BLLinearGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE explicit BLGradient(const BLRadialGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE explicit BLGradient(const BLConicGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE BLGradient(const BLLinearGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLGradient(const BLRadialGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLGradient(const BLConicGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLGradient(const BLLinearGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, stops, n, &transform);
  }

  BL_INLINE BLGradient(const BLRadialGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, stops, n, &transform);
  }

  BL_INLINE BLGradient(const BLConicGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    bl_gradient_init_as(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, stops, n, &transform);
  }

  BL_INLINE ~BLGradient() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_gradient_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  //! Move assignment operator. Equivalent to `assign(std::move(other))`.
  BL_INLINE BLGradient& operator=(BLGradient&& other) noexcept { bl_gradient_assign_move(this, &other); return *this; }

  //! Copy assignment operator. Equivalent to `assign(other)`.
  BL_INLINE BLGradient& operator=(const BLGradient& other) noexcept { bl_gradient_assign_weak(this, &other); return *this; }

  //! Equality operator, performs the same operation as `equals(other)`.
  [[nodiscard]] BL_INLINE bool operator==(const BLGradient& other) const noexcept { return  bl_gradient_equals(this, &other); }

  //! Inequality operator, performs the same operation as `!equals(other)`.
  [[nodiscard]] BL_INLINE bool operator!=(const BLGradient& other) const noexcept { return !bl_gradient_equals(this, &other); }

  //! \}

  //! \name Common Functionality
  //! \{

  //! Resets the gradient to its default-constructed state.
  //!
  //! \note This operation always succeeds and returns \ref BL_SUCCESS. The return value is provided for convenience
  //! so `reset()` can be used in tail calls in case other functions need to return \ref BLResult.
  BL_INLINE BLResult reset() noexcept {
    BLResult result = bl_gradient_reset(this);

    // Reset operation always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume a default constructed BLGradient after reset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);

    return result;
  }

  //! Swaps this gradient with `other`.
  //!
  //! \note This operation always succeeds.
  BL_INLINE void swap(BLGradient& other) noexcept { _d.swap(other._d); }

  //! \}

  //! \name Create Gradient
  //! \{

  BL_INLINE BLResult create(const BLLinearGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE BLResult create(const BLRadialGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE BLResult create(const BLConicGradientValues& values, BLExtendMode extend_mode = BL_EXTEND_MODE_PAD) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, nullptr, 0, nullptr);
  }

  BL_INLINE BLResult create(const BLLinearGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLResult create(const BLRadialGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLResult create(const BLConicGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, stops, n, nullptr);
  }

  BL_INLINE BLResult create(const BLLinearGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_LINEAR, &values, extend_mode, stops, n, &transform);
  }

  BL_INLINE BLResult create(const BLRadialGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_RADIAL, &values, extend_mode, stops, n, &transform);
  }

  BL_INLINE BLResult create(const BLConicGradientValues& values, BLExtendMode extend_mode, const BLGradientStop* stops, size_t n, const BLMatrix2D& transform) noexcept {
    return bl_gradient_create(this, BL_GRADIENT_TYPE_CONIC, &values, extend_mode, stops, n, &transform);
  }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns the type of the gradient.
  [[nodiscard]] BL_INLINE_NODEBUG BLGradientType type() const noexcept {
    return bl::ObjectLayer::get_payload_field<GradientTypeField>(this);
  }

  //! Returns the stored gradient extend mode (\ref BLExtendMode).
  //!
  //! Gradients accept the simple extend modes (pad, repeat, and reflect). Conic gradients use
  //! \ref conic_repeat() to control repetition during rendering and ignore the stored extend mode.
  [[nodiscard]] BL_INLINE_NODEBUG BLExtendMode extend_mode() const noexcept {
    return bl::ObjectLayer::get_payload_field<ExtendModeField>(this);
  }

  //! Sets the gradient type to `type`.
  BL_INLINE BLResult set_type(BLGradientType type) noexcept {
    return bl_gradient_set_type(this, type);
  }

  //! Sets the stored extend mode. See \ref extend_mode() for how it affects rendering.
  BL_INLINE BLResult set_extend_mode(BLExtendMode extend_mode) noexcept {
    return bl_gradient_set_extend_mode(this, extend_mode);
  }

  //! Resets the extend mode of the gradient to \ref BL_EXTEND_MODE_PAD.
  BL_INLINE BLResult reset_extend_mode() noexcept {
    return bl::ObjectLayer::set_payload_field<ExtendModeField>(this, BL_EXTEND_MODE_PAD);
  }

  [[nodiscard]] BL_INLINE double value(size_t index) const noexcept {
    BL_ASSERT(index <= BL_GRADIENT_VALUE_MAX_VALUE);
    return _impl()->values[index];
  }

  [[nodiscard]] BL_INLINE_NODEBUG const BLLinearGradientValues& linear() const noexcept { return _impl()->linear; }
  [[nodiscard]] BL_INLINE_NODEBUG const BLRadialGradientValues& radial() const noexcept { return _impl()->radial; }
  [[nodiscard]] BL_INLINE_NODEBUG const BLConicGradientValues& conic() const noexcept { return _impl()->conic; }

  BL_INLINE BLResult set_value(size_t index, double value) noexcept { return bl_gradient_set_value(this, index, value); }
  BL_INLINE BLResult set_values(size_t index, const double* values, size_t n) noexcept { return bl_gradient_set_values(this, index, values, n); }

  BL_INLINE BLResult set_values(const BLLinearGradientValues& values) noexcept { return set_values(0, (const double*)&values, sizeof(BLLinearGradientValues) / sizeof(double)); }
  BL_INLINE BLResult set_values(const BLRadialGradientValues& values) noexcept { return set_values(0, (const double*)&values, sizeof(BLRadialGradientValues) / sizeof(double)); }
  BL_INLINE BLResult set_values(const BLConicGradientValues& values) noexcept { return set_values(0, (const double*)&values, sizeof(BLConicGradientValues) / sizeof(double)); }

  [[nodiscard]] BL_INLINE_NODEBUG double x0() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_COMMON_X0]; }
  [[nodiscard]] BL_INLINE_NODEBUG double y0() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_COMMON_Y0]; }
  [[nodiscard]] BL_INLINE_NODEBUG double x1() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_COMMON_X1]; }
  [[nodiscard]] BL_INLINE_NODEBUG double y1() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_COMMON_Y1]; }
  [[nodiscard]] BL_INLINE_NODEBUG double r0() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_RADIAL_R0]; }
  [[nodiscard]] BL_INLINE_NODEBUG double r1() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_RADIAL_R1]; }
  [[nodiscard]] BL_INLINE_NODEBUG double angle() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_CONIC_ANGLE]; }
  [[nodiscard]] BL_INLINE_NODEBUG double conic_angle() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_CONIC_ANGLE]; }
  [[nodiscard]] BL_INLINE_NODEBUG double conic_repeat() const noexcept { return _impl()->values[BL_GRADIENT_VALUE_CONIC_REPEAT]; }

  BL_INLINE BLResult set_x0(double value) noexcept { return set_value(BL_GRADIENT_VALUE_COMMON_X0, value); }
  BL_INLINE BLResult set_y0(double value) noexcept { return set_value(BL_GRADIENT_VALUE_COMMON_Y0, value); }
  BL_INLINE BLResult set_x1(double value) noexcept { return set_value(BL_GRADIENT_VALUE_COMMON_X1, value); }
  BL_INLINE BLResult set_y1(double value) noexcept { return set_value(BL_GRADIENT_VALUE_COMMON_Y1, value); }
  BL_INLINE BLResult set_r0(double value) noexcept { return set_value(BL_GRADIENT_VALUE_RADIAL_R0, value); }
  BL_INLINE BLResult set_r1(double value) noexcept { return set_value(BL_GRADIENT_VALUE_RADIAL_R1, value); }
  BL_INLINE BLResult set_angle(double value) noexcept { return set_value(BL_GRADIENT_VALUE_CONIC_ANGLE, value); }
  BL_INLINE BLResult set_conic_angle(double value) noexcept { return set_value(BL_GRADIENT_VALUE_CONIC_ANGLE, value); }
  BL_INLINE BLResult set_conic_repeat(double value) noexcept { return set_value(BL_GRADIENT_VALUE_CONIC_REPEAT, value); }

  //! \}

  //! \name Gradient Stops
  //! \{

  //! Tests whether the gradient has no color stops.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return bl::ObjectLayer::get_size(this) == 0u; }
  //! Returns the number of gradient stops.
  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return bl::ObjectLayer::get_size(this); }
  //! Returns the capacity of gradient stops.
  [[nodiscard]] BL_INLINE_NODEBUG size_t capacity() const noexcept { return bl::ObjectLayer::get_capacity(this); }

  //! Reserves the capacity of gradient for at least `n` stops.
  BL_INLINE_NODEBUG BLResult reserve(size_t n) noexcept { return bl_gradient_reserve(this, n); }
  //! Shrinks the capacity of gradient stops to fit the current use.
  BL_INLINE_NODEBUG BLResult shrink() noexcept { return bl_gradient_shrink(this); }

  //! Returns the gradient stop data.
  [[nodiscard]] BL_INLINE_NODEBUG const BLGradientStop* stops_data() const noexcept { return bl::ObjectLayer::get_data<const BLGradientStop>(this); }

  //! Returns a gradient stop at `i`.
  [[nodiscard]] BL_INLINE const BLGradientStop& stop_at(size_t i) const noexcept {
    BL_ASSERT(i < size());
    return stops()[i];
  }

  //! Returns a non-owning view of gradient stops and their count as \ref BLSpan<const BLGradientStop>.
  [[nodiscard]] BL_INLINE_NODEBUG BLSpan<const BLGradientStop> stops() const noexcept { return {stops_data(), size()}; }

  //! \}

  //! \name Content Manipulation
  //! \{

  //! Moves `other` into this gradient.
  //!
  //! When the gradients are distinct, this function resets `other` to its default-constructed state.
  BL_INLINE_NODEBUG BLResult assign(BLGradient&& other) noexcept { return bl_gradient_assign_move(this, &other); }

  //! Assigns a weak copy of `other` to this gradient.
  //!
  //! This function creates a weak copy of `other` gradient by increasing its reference count if `other` is reference counted.
  BL_INLINE_NODEBUG BLResult assign(const BLGradient& other) noexcept { return bl_gradient_assign_weak(this, &other); }

  //! Resets all stops of the gradient.
  //!
  //! After the operation the gradient will have no color stops.
  BL_INLINE_NODEBUG BLResult reset_stops() noexcept { return bl_gradient_reset_stops(this); }

  //! Replaces the gradient's stops with `n` stops from `stops` in ascending offset order.
  //!
  //! If more than two supplied stops share an offset, keeps the first and last in input order. Pass `n == 0`
  //! to clear all stops. Returns \ref BL_ERROR_INVALID_VALUE if any stop offset is outside `[0, 1]`.
  BL_INLINE_NODEBUG BLResult assign_stops(const BLGradientStop* stops, size_t n) noexcept { return bl_gradient_assign_stops(this, stops, n); }

  //! Replaces the gradient's stops with the supplied span of stops.
  //!
  //! \overload
  BL_INLINE_NODEBUG BLResult assign_stops(BLSpanConvertible<const BLGradientStop> auto&& stops) noexcept { return bl_gradient_assign_stops(this, stops.data(), stops.size()); }

  //! Adds a stop with the 32-bit color `rgba32` at `offset`.
  //!
  //! The offset must be in `[0, 1]`. If one stop already shares the offset, the new stop follows it. If two
  //! stops already share the offset, the new stop replaces the second one.
  BL_INLINE_NODEBUG BLResult add_stop(double offset, const BLRgba32& rgba32) noexcept { return bl_gradient_add_stop_rgba32(this, offset, rgba32.value); }

  //! Adds a stop with the 64-bit color `rgba64` at `offset`.
  //!
  //! \overload
  BL_INLINE_NODEBUG BLResult add_stop(double offset, const BLRgba64& rgba64) noexcept { return bl_gradient_add_stop_rgba64(this, offset, rgba64.value); }

  //! Adds a color stop described by `stop` to the gradient.
  //!
  //! Equivalent to `add_stop(stop.offset, stop.rgba)`.
  BL_INLINE_NODEBUG BLResult add_stop(const BLGradientStop& stop) noexcept { return bl_gradient_add_stop_rgba64(this, stop.offset, stop.rgba.value); }

  //! Removes the stop at `index`.
  //!
  //! Returns \ref BL_SUCCESS on successful removal or \ref BL_ERROR_NO_ENTRY if `index` is out of range.
  BL_INLINE_NODEBUG BLResult remove_stop(size_t index) noexcept { return bl_gradient_remove_stop(this, index); }

  //! Removes the stops selected by `policy` at `offset`.
  //!
  //! Up to two stops can share an offset to create a sharp transition. The default policy, \ref
  //! BL_GRADIENT_STOP_REMOVE_POLICY_FIRST, removes the first matching stop. Use \ref BL_GRADIENT_STOP_REMOVE_POLICY_SECOND
  //! to remove the second or \ref BL_GRADIENT_STOP_REMOVE_POLICY_ALL to remove every stop at that offset.
  //!
  //! Returns \ref BL_ERROR_NO_ENTRY if the policy selects no stops or \ref BL_ERROR_INVALID_VALUE if `offset` is outside `[0, 1]`.
  BL_INLINE_NODEBUG BLResult remove_stop_by_offset(double offset, BLGradientStopRemovePolicy policy = BL_GRADIENT_STOP_REMOVE_POLICY_FIRST) noexcept {
    return bl_gradient_remove_stop_by_offset(this, offset, policy);
  }

  //! Removes all stops with indices in the half-open range `[range.start, range.end)`.
  //!
  //! Caps `range.end` at `size()`. Returns \ref BL_ERROR_NO_ENTRY if the resulting range selects no stops.
  BL_INLINE_NODEBUG BLResult remove_stops(BLRange range) noexcept { return bl_gradient_remove_stops_by_index(this, range.start, range.end); }

  //! Removes all stops with offsets in the inclusive interval `[offset_min, offset_max]`. The endpoints may
  //! lie outside `[0, 1]`.
  //!
  //! Returns \ref BL_ERROR_NO_ENTRY if the interval selects no stops or \ref BL_ERROR_INVALID_VALUE if
  //! `offset_max < offset_min`.
  BL_INLINE_NODEBUG BLResult remove_stops_by_offset(double offset_min, double offset_max) noexcept { return bl_gradient_remove_stops_by_offset(this, offset_min, offset_max); }

  //! Replaces the stop at `index` with a stop defined by `offset` and the 32-bit color `rgba32`.
  //!
  //! If `offset` matches the existing stop, updates its color in place, preserving the order of stops at that
  //! offset. Otherwise, removes the old stop and adds the replacement using \ref add_stop().
  //!
  //! Returns \ref BL_ERROR_NO_ENTRY if `index` is out of range, or \ref BL_ERROR_INVALID_VALUE if `offset`
  //! is outside `[0, 1]`. On error, preserves the original gradient.
  BL_INLINE_NODEBUG BLResult replace_stop(size_t index, double offset, const BLRgba32& rgba32) noexcept { return bl_gradient_replace_stop_rgba32(this, index, offset, rgba32.value); }

  //! Replaces the stop at `index` with a stop defined by `offset` and the 64-bit color `rgba64`.
  //!
  //! \overload
  BL_INLINE_NODEBUG BLResult replace_stop(size_t index, double offset, const BLRgba64& rgba64) noexcept { return bl_gradient_replace_stop_rgba64(this, index, offset, rgba64.value); }

  //! Replaces the stop at `index` with `stop`.
  //!
  //! \overload
  BL_INLINE_NODEBUG BLResult replace_stop(size_t index, const BLGradientStop& stop) noexcept { return bl_gradient_replace_stop_rgba64(this, index, stop.offset, stop.rgba.value); }

  //! Returns the index of the first stop at `offset`, or `SIZE_MAX` if no stop matches.
  [[nodiscard]] BL_INLINE_NODEBUG size_t index_of_stop(double offset) const noexcept { return bl_gradient_index_of_stop(this, offset) ;}

  //! \}

  //! \name Equality & Comparison
  //! \{

  //! Tests whether the gradient equals `other`.
  //!
  //! \note The equality check returns true if both gradients are the same value-wise.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLGradient& other) const noexcept { return bl_gradient_equals(this, &other); }

  //! \}

  //! \name Transformations
  //! \{

  //! Tests whether the gradient has a non-identity transformation matrix.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_transform() const noexcept {
    return bl::ObjectLayer::get_payload_field<TransformTypeField>(this) != BL_TRANSFORM_TYPE_IDENTITY;
  }

  //! Returns the type of the transformation matrix returned by `transform()`.
  [[nodiscard]] BL_INLINE_NODEBUG BLTransformType transform_type() const noexcept {
    return bl::ObjectLayer::get_payload_field<TransformTypeField>(this);
  }

  //! Returns the transformation matrix applied to the gradient.
  [[nodiscard]] BL_INLINE_NODEBUG const BLMatrix2D& transform() const noexcept {
    return _impl()->transform;
  }

  //! Applies a matrix operation to the current transformation matrix (internal).
  BL_INLINE_NODEBUG BLResult _apply_transform_op(BLTransformOp op_type, const void* op_data) noexcept {
    return bl_gradient_apply_transform_op(this, op_type, op_data);
  }

  //! \cond INTERNAL
  //! Applies a matrix operation to the current transformation matrix (internal).
  template<typename... Args>
  BL_INLINE BLResult _apply_transform_op_v(BLTransformOp op_type, Args&&... args) noexcept {
    double op_data[] = { double(args)... };
    return bl_gradient_apply_transform_op(this, op_type, op_data);
  }
  //! \endcond

  BL_INLINE_NODEBUG BLResult set_transform(const BLMatrix2D& transform) noexcept { return bl_gradient_set_transform(this, &transform); }
  BL_INLINE_NODEBUG BLResult reset_transform() noexcept { return bl_gradient_reset_transform(this); }

  BL_INLINE_NODEBUG BLResult translate(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_TRANSLATE, x, y); }
  BL_INLINE_NODEBUG BLResult translate(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_TRANSLATE, p.x, p.y); }
  BL_INLINE_NODEBUG BLResult translate(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_TRANSLATE, &p); }
  BL_INLINE_NODEBUG BLResult scale(double xy) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, xy, xy); }
  BL_INLINE_NODEBUG BLResult scale(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, x, y); }
  BL_INLINE_NODEBUG BLResult scale(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, p.x, p.y); }
  BL_INLINE_NODEBUG BLResult scale(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_SCALE, &p); }
  BL_INLINE_NODEBUG BLResult skew(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SKEW, x, y); }
  BL_INLINE_NODEBUG BLResult skew(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_SKEW, &p); }
  BL_INLINE_NODEBUG BLResult rotate(double angle) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_ROTATE, &angle); }
  BL_INLINE_NODEBUG BLResult rotate(double angle, double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, x, y); }
  BL_INLINE_NODEBUG BLResult rotate(double angle, const BLPoint& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, origin.x, origin.y); }
  BL_INLINE_NODEBUG BLResult rotate(double angle, const BLPointI& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, origin.x, origin.y); }
  BL_INLINE_NODEBUG BLResult apply_transform(const BLMatrix2D& transform) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_TRANSFORM, &transform); }

  BL_INLINE_NODEBUG BLResult post_translate(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_TRANSLATE, x, y); }
  BL_INLINE_NODEBUG BLResult post_translate(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_TRANSLATE, p.x, p.y); }
  BL_INLINE_NODEBUG BLResult post_translate(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_TRANSLATE, &p); }
  BL_INLINE_NODEBUG BLResult post_scale(double xy) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, xy, xy); }
  BL_INLINE_NODEBUG BLResult post_scale(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, x, y); }
  BL_INLINE_NODEBUG BLResult post_scale(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, p.x, p.y); }
  BL_INLINE_NODEBUG BLResult post_scale(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_SCALE, &p); }
  BL_INLINE_NODEBUG BLResult post_skew(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SKEW, x, y); }
  BL_INLINE_NODEBUG BLResult post_skew(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_SKEW, &p); }
  BL_INLINE_NODEBUG BLResult post_rotate(double angle) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_ROTATE, &angle); }
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, x, y); }
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, const BLPoint& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, origin.x, origin.y); }
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, const BLPointI& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, origin.x, origin.y); }
  BL_INLINE_NODEBUG BLResult post_transform(const BLMatrix2D& transform) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_TRANSFORM, &transform); }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_GRADIENT_H_INCLUDED
