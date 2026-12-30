// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_STROKE_OPTIONS_H_INCLUDED
#define BLEND2D_CORE_STROKE_OPTIONS_H_INCLUDED

#include <blend2d/core/array.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/span.h>

//! \addtogroup bl_geometry
//! \{

//! \name Path Stroking
//! \{

//! Stroke join type.
//!
//! A miter join keeps the full tip if its distance from the input vertex is at most
//! half the stroke width multiplied by the miter limit (default `4.0`).
BL_DEFINE_ENUM(BLStrokeJoin) {
  //! Miter join that clips the tip if it exceeds the limit [default].
  BL_STROKE_JOIN_MITER_CLIP = 0,
  //! Miter join that uses a bevel join if the tip exceeds the limit.
  BL_STROKE_JOIN_MITER_BEVEL = 1,
  //! Miter join that uses a round join if the tip exceeds the limit.
  BL_STROKE_JOIN_MITER_ROUND = 2,
  //! Bevel join.
  BL_STROKE_JOIN_BEVEL = 3,
  //! Round join.
  BL_STROKE_JOIN_ROUND = 4,

  //! Maximum value of `BLStrokeJoin`.
  BL_STROKE_JOIN_MAX_VALUE = 4

  BL_FORCE_ENUM_UINT32(BL_STROKE_JOIN)
};

//! Position of a cap on an open figure.
BL_DEFINE_ENUM(BLStrokeCapPosition) {
  //! Start of the figure.
  BL_STROKE_CAP_POSITION_START = 0,
  //! End of the figure.
  BL_STROKE_CAP_POSITION_END = 1,

  //! Maximum value of `BLStrokeCapPosition`.
  BL_STROKE_CAP_POSITION_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_STROKE_CAP_POSITION)
};

//! Shape of a stroke at either endpoint of an open figure, including an open dash.
BL_DEFINE_ENUM(BLStrokeCap) {
  //! Butt cap [default].
  BL_STROKE_CAP_BUTT = 0,
  //! Square cap.
  BL_STROKE_CAP_SQUARE = 1,
  //! Round cap.
  BL_STROKE_CAP_ROUND = 2,
  //! Cap with a semicircular notch.
  BL_STROKE_CAP_ROUND_REV = 3,
  //! Triangle cap.
  BL_STROKE_CAP_TRIANGLE = 4,
  //! Cap with a V-shaped notch.
  BL_STROKE_CAP_TRIANGLE_REV = 5,

  //! Maximum value of `BLStrokeCap`.
  BL_STROKE_CAP_MAX_VALUE = 5

  BL_FORCE_ENUM_UINT32(BL_STROKE_CAP)
};

//! Stroke transform order for drawing with \ref BLContext.
//!
//! Direct outline construction with \ref BLPath::add_stroked_path uses the input path's coordinate system.
BL_DEFINE_ENUM(BLStrokeTransformOrder) {
  //! Strokes the input, then applies the combined user and meta transforms to the outline [default].
  BL_STROKE_TRANSFORM_ORDER_AFTER = 0,
  //! Applies the user transform before stroking and the meta transform to the resulting outline.
  BL_STROKE_TRANSFORM_ORDER_BEFORE = 1,

  //! Maximum value of `BLStrokeTransformOrder`.
  BL_STROKE_TRANSFORM_ORDER_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_STROKE_TRANSFORM_ORDER)
};

//! Reserved modes for constructing offset curves.
//!
//! Stroking and dashing currently ignore \ref BLApproximationOptions::offset_mode and use
//! \ref BLApproximationOptions::offset_parameter to control subdivision.
BL_DEFINE_ENUM(BLOffsetMode) {
  //! Default value of \ref BLApproximationOptions::offset_mode.
  BL_OFFSET_MODE_DEFAULT = 0,
  //! Reserved value for iterative offset construction.
  BL_OFFSET_MODE_ITERATIVE = 1,

  //! Maximum value of `BLOffsetMode`.
  BL_OFFSET_MODE_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_OFFSET_MODE)
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name Stroke Options - C API
//! \{

//! \cond INTERNAL

#if defined(__cplusplus)
//! Stroke options [Impl].
struct BLStrokeOptionsImpl {};
#endif // __cplusplus

//! \endcond

//! Stroke options [C API].
//!
//! The dash array contains alternating dash and gap lengths, starting with a dash.
//! An array with fewer than two entries produces a solid stroke. A dashed stroke requires finite,
//! nonnegative lengths with a positive sum and a finite offset. The setters store the lengths and
//! offset, and the stroker validates them when it uses the pattern.
//!
//! Lengths and offsets use the same coordinate system as the stroke width. At the start of each figure,
//! a positive offset advances into the pattern and a negative offset moves backward. The offset wraps
//! by the sum of the lengths for an even number of entries and by twice that sum for an odd number of
//! entries. The default offset is zero.
struct BLStrokeOptionsCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLStrokeOptions, bl::ObjectLayer::ContainerInfo<
    BL_OBJECT_TYPE_STROKE_OPTIONS,
    bl::ObjectLayer::ObjectMode::kAny,
    bl::ObjectLayer::ObjectLayout::kCompact32,
    4u, 8u, BLObjectDetail::kMetaByteIndex>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_stroke_options_init(BLStrokeOptionsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_init_move(BLStrokeOptionsCore* self, BLStrokeOptionsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_init_weak(BLStrokeOptionsCore* self, const BLStrokeOptionsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_destroy(BLStrokeOptionsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_reset(BLStrokeOptionsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_assign_move(BLStrokeOptionsCore* self, BLStrokeOptionsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_assign_weak(BLStrokeOptionsCore* self, const BLStrokeOptionsCore* other) BL_NOEXCEPT_C;
BL_API BLStrokeCap BL_CDECL bl_stroke_options_get_start_cap(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLStrokeCap BL_CDECL bl_stroke_options_get_end_cap(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLStrokeJoin BL_CDECL bl_stroke_options_get_join(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLStrokeTransformOrder BL_CDECL bl_stroke_options_get_transform_order(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API float BL_CDECL bl_stroke_options_get_width(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API float BL_CDECL bl_stroke_options_get_miter_limit(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API float BL_CDECL bl_stroke_options_get_dash_offset(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API const float* BL_CDECL bl_stroke_options_get_dash_array(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API size_t BL_CDECL bl_stroke_options_get_dash_count(const BLStrokeOptionsCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_stroke_options_set_start_cap(BLStrokeOptionsCore* self, BLStrokeCap start_cap) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_end_cap(BLStrokeOptionsCore* self, BLStrokeCap end_cap) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_join(BLStrokeOptionsCore* self, BLStrokeJoin join) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_transform_order(BLStrokeOptionsCore* self, BLStrokeTransformOrder order) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_width(BLStrokeOptionsCore* self, float width) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_miter_limit(BLStrokeOptionsCore* self, float miter_limit) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_dash_offset(BLStrokeOptionsCore* self, float dash_offset) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_dash_array_object(BLStrokeOptionsCore* self, const BLArrayCore* array) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_set_dash_array_data(BLStrokeOptionsCore* self, const float* data, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_stroke_options_reset_dash_array(BLStrokeOptionsCore* self) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_stroke_options_equals(const BLStrokeOptionsCore* a, const BLStrokeOptionsCore* b) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_geometry
//! \{

//! \name BLStrokeOptions - C++ API
//! \{

#ifdef __cplusplus
//! Stores stroke width, caps, join, miter limit, transform order, and dash pattern.
//!
//! Use the accessors and setters to read and update the options. See \ref BLStrokeOptionsCore for
//! the dash pattern and offset rules.
class BLStrokeOptions final : public BLStrokeOptionsCore {
public:
  //! \cond INTERNAL
  //! Stroke options layout (internal).
  struct Layout {
    float width;       // 00-03
    float miter_limit; // 04-07
    union DashArray {
      struct Dyn {
        BLObjectDetail::Ptr64<float> data; // aliases BLStrokeOptionsImpl because it has no content.
        uint32_t size;
        uint32_t capacity;
      } dyn;
      struct SSO {
        float data[4];
      } sso;
    } dash_array;
    float dash_offset; // 24-27
    uint16_t payload;  // 28-29 - 2 bytes to hold caps, join, and transform order.
    uint8_t type;      // 30
    uint8_t meta;      // 31    - dash-segment-count in SSO mode.
  };

  static_assert(sizeof(Layout) == sizeof(BLObjectDetail));

  static constexpr uint32_t _stroke_cap_bit_size = 3;

  using StartCapField  = bl::ObjectLayer::PayloadField<BLStrokeCap           , 0x0007u>; // 3 bits.
  using EndCapField    = bl::ObjectLayer::PayloadField<BLStrokeCap           , 0x0038u>; // 3 bits.
  using JoinField      = bl::ObjectLayer::PayloadField<BLStrokeJoin          , 0x7000u>; // 3 bits.
  using TransformField = bl::ObjectLayer::PayloadField<BLStrokeTransformOrder, 0x8000u>; // 1 bit.
  using BothCapsField  = bl::ObjectLayer::PayloadField<uint32_t              , 0x003Fu>; // 6 bits.

  //! \endcond

  //! Default stroke width.
  static constexpr float default_width = 1.0f;

  //! Default miter limit multiplier.
  static constexpr float default_miter_limit = 4.0f;

  //! Default dash offset.
  static constexpr float default_dash_offset = 0.0f;

  //! Default cap at both endpoints of an open figure.
  static constexpr BLStrokeCap default_caps = BL_STROKE_CAP_BUTT;

  //! Default stroke join.
  static constexpr BLStrokeJoin default_join = BL_STROKE_JOIN_MITER_CLIP;

  //! Default stroke transform order.
  static constexpr BLStrokeTransformOrder default_transform_order = BL_STROKE_TRANSFORM_ORDER_AFTER;

  //! \cond INTERNAL
  static BL_INLINE_NODEBUG void _init_default(BLObjectDetail& d) noexcept {
    d.zero_all();
    d.set_type_byte(uint8_t(BL_OBJECT_TYPE_STROKE_OPTIONS));
    d.layout<Layout>().width = default_width;
    d.layout<Layout>().miter_limit = default_miter_limit;
  }
  //! \endcond

  //! Constructs stroke options with the default settings and an empty dash array.
  BL_INLINE BLStrokeOptions() noexcept {
    _init_default(_d);
  }

  //! Moves the stroke options from `other` and resets `other` to its default-constructed state.
  BL_INLINE BLStrokeOptions(BLStrokeOptions&& other) noexcept {
    this->_d = other._d;
    _init_default(other._d);
  }

  //! Copies the stroke options from `other`.
  //!
  //! The copies can share dash storage. Updating the dash array of either copy preserves the other's pattern.
  BL_INLINE BLStrokeOptions(const BLStrokeOptions& other) noexcept {
    bl_stroke_options_init_weak(this, &other);
  }

  //! Destroys the stroke options and releases their reference to any shared dash storage.
  BL_INLINE ~BLStrokeOptions() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_stroke_options_destroy(this);
    }
  }

  //! Move assignment. See \ref assign(BLStrokeOptions&&).
  BL_INLINE_NODEBUG BLStrokeOptions& operator=(BLStrokeOptions&& other) noexcept {
    bl_stroke_options_assign_move(this, &other);
    return *this;
  }

  //! Copy assignment. See \ref assign(const BLStrokeOptions&).
  BL_INLINE_NODEBUG BLStrokeOptions& operator=(const BLStrokeOptions& other) noexcept {
    bl_stroke_options_assign_weak(this, &other);
    return *this;
  }

  //! Tests whether the stored options match `other`. See \ref equals().
  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLStrokeOptions& other) const noexcept { return equals(other); }

  //! Tests whether any stored option differs from `other`. See \ref equals().
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLStrokeOptions& other) const noexcept { return !equals(other); }

  //! Restores the default settings and clears the dash array.
  //!
  //! Returns \ref BL_SUCCESS.
  BL_INLINE_NODEBUG BLResult reset() noexcept {
    return bl_stroke_options_reset(this);
  }

  //! Tests whether the stored settings and dash entries match those in `other`.
  //!
  //! Floating-point values are compared bitwise, so positive and negative zero compare differently.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLStrokeOptions& other) const noexcept {
    return bl_stroke_options_equals(this, &other);
  }

  //! Moves the options from `other`. When the two objects are distinct, resets `other` to its default-constructed state.
  //!
  //! Returns \ref BL_SUCCESS.
  BL_INLINE_NODEBUG BLResult assign(BLStrokeOptions&& other) noexcept {
    return bl_stroke_options_assign_move(this, &other);
  }

  //! Copies the options from `other`, sharing dash storage when possible.
  //!
  //! Returns \ref BL_SUCCESS.
  BL_INLINE_NODEBUG BLResult assign(const BLStrokeOptions& other) noexcept {
    return bl_stroke_options_assign_weak(this, &other);
  }

  //! Returns the cap at the start of open figures.
  [[nodiscard]] BL_INLINE_NODEBUG BLStrokeCap start_cap() const noexcept { return bl::ObjectLayer::get_payload_field<StartCapField>(this); }

  //! Returns the cap at the end of open figures.
  [[nodiscard]] BL_INLINE_NODEBUG BLStrokeCap end_cap() const noexcept { return bl::ObjectLayer::get_payload_field<EndCapField>(this); }

  //! Returns the cap at the endpoint selected by `pos`. See \ref BLStrokeCapPosition.
  [[nodiscard]] BL_INLINE BLStrokeCap cap_by_position(BLStrokeCapPosition pos) const noexcept {
    constexpr uint32_t cap_bit_mask = (1u << _stroke_cap_bit_size) - 1;

    uint32_t payload = bl::ObjectLayer::get_payload_u16(this);
    uint32_t shift = uint32_t(pos) * _stroke_cap_bit_size;
    return BLStrokeCap((payload >> shift) & cap_bit_mask);
  }

  //! Returns the stroke join. See \ref BLStrokeJoin.
  [[nodiscard]] BL_INLINE_NODEBUG BLStrokeJoin join() const noexcept { return bl::ObjectLayer::get_payload_field<JoinField>(this); }

  //! Returns the stroke transform order. See \ref BLStrokeTransformOrder.
  [[nodiscard]] BL_INLINE_NODEBUG BLStrokeTransformOrder transform_order() const noexcept { return bl::ObjectLayer::get_payload_field<TransformField>(this); }

  //! Returns the full stroke width.
  [[nodiscard]] BL_INLINE_NODEBUG float width() const noexcept { return _d.layout<Layout>().width; }

  //! Returns the miter limit multiplier. See \ref BLStrokeJoin.
  [[nodiscard]] BL_INLINE_NODEBUG float miter_limit() const noexcept { return _d.layout<Layout>().miter_limit; }

  //! Returns the stored dash offset.
  [[nodiscard]] BL_INLINE_NODEBUG float dash_offset() const noexcept { return _d.layout<Layout>().dash_offset; }

  //! Tests whether the stored dash array contains any entries.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_dash_array() const noexcept { return bl::ObjectLayer::get_size(this) != 0u; }

  //! Returns a borrowed pointer to `dash_array_size()` stored dash lengths.
  //! Modifying or destroying the stroke options can invalidate the pointer.
  [[nodiscard]] BL_INLINE_NODEBUG const float* dash_array_data() const noexcept { return bl::ObjectLayer::get_data<float>(this); }

  //! Returns the number of stored dash array entries.
  [[nodiscard]] BL_INLINE_NODEBUG size_t dash_array_size() const noexcept { return bl::ObjectLayer::get_size(this); }

  //! Returns the capacity of the dash array in entries.
  [[nodiscard]] BL_INLINE_NODEBUG size_t dash_array_capacity() const noexcept { return bl::ObjectLayer::get_capacity(this); }

  //! Returns a borrowed span of the stored dash lengths.
  //! Modifying or destroying the stroke options can invalidate the span.
  [[nodiscard]] BL_INLINE_NODEBUG BLSpan<const float> dash_array() const noexcept { return {dash_array_data(), dash_array_size()}; }

  //! Sets the cap at the start of open figures to `start_cap`.
  BL_INLINE_NODEBUG BLResult set_start_cap(BLStrokeCap start_cap) noexcept {
    return bl::ObjectLayer::set_payload_field<StartCapField>(this, start_cap);
  }

  //! Sets the cap at the end of open figures to `end_cap`.
  BL_INLINE_NODEBUG BLResult set_end_cap(BLStrokeCap end_cap) noexcept {
    return bl::ObjectLayer::set_payload_field<EndCapField>(this, end_cap);
  }

  //! Sets both endpoint caps to `caps`.
  BL_INLINE_NODEBUG BLResult set_caps(BLStrokeCap caps) noexcept {
    uint32_t combined = uint32_t(caps) * (1u | (1u << 3));
    return bl::ObjectLayer::set_payload_field<BothCapsField>(this, combined);
  }

  //! Sets the start and end caps independently.
  BL_INLINE_NODEBUG BLResult set_caps(BLStrokeCap start_cap, BLStrokeCap end_cap) noexcept {
    uint32_t combined = uint32_t(start_cap) | (uint32_t(end_cap) << 3);
    return bl::ObjectLayer::set_payload_field<BothCapsField>(this, combined);
  }

  //! Sets the cap at the endpoint selected by `pos` to `cap`. See \ref BLStrokeCapPosition.
  BL_INLINE BLResult set_cap_by_position(BLStrokeCapPosition pos, BLStrokeCap cap) noexcept {
    constexpr uint32_t cap_bit_mask = (1u << _stroke_cap_bit_size) - 1;

    uint32_t payload = bl::ObjectLayer::get_payload_u16(this);
    uint32_t shift = uint32_t(pos) * _stroke_cap_bit_size;
    uint32_t mask = cap_bit_mask << shift;

    return bl::ObjectLayer::set_payload_u16(this, (payload & ~mask) | (uint32_t(cap) << shift));
  }

  //! Sets the stroke join to `join`. See \ref BLStrokeJoin.
  BL_INLINE_NODEBUG BLResult set_join(BLStrokeJoin join) noexcept {
    return bl::ObjectLayer::set_payload_field<JoinField>(this, join);
  }

  //! Sets the stroke transform order to `order`. See \ref BLStrokeTransformOrder.
  BL_INLINE_NODEBUG BLResult set_transform_order(BLStrokeTransformOrder order) noexcept {
    return bl::ObjectLayer::set_payload_field<TransformField>(this, order);
  }

  //! Sets the full stroke width to `value` in the coordinate system where stroking occurs.
  BL_INLINE_NODEBUG BLResult set_width(float value) noexcept {
    _d.layout<Layout>().width = value;
    return BL_SUCCESS;
  }

  //! Sets the miter limit multiplier. See \ref BLStrokeJoin.
  BL_INLINE_NODEBUG BLResult set_miter_limit(float value) noexcept {
    _d.layout<Layout>().miter_limit = value;
    return BL_SUCCESS;
  }

  //! Stores the dash offset. See \ref BLStrokeOptionsCore for how it is applied.
  BL_INLINE_NODEBUG BLResult set_dash_offset(float value) noexcept {
    _d.layout<Layout>().dash_offset = value;
    return BL_SUCCESS;
  }

  //! Sets the dash pattern from `size` lengths at `data`. See \ref BLStrokeOptionsCore for the pattern rules.
  BL_INLINE_NODEBUG BLResult set_dash_array(const float* data, size_t size) noexcept {
    return bl_stroke_options_set_dash_array_data(this, data, size);
  }

  //! Sets the dash pattern from `array`. See \ref BLStrokeOptionsCore for the pattern rules.
  BL_INLINE_NODEBUG BLResult set_dash_array(const BLArray<float>& array) noexcept {
    return bl_stroke_options_set_dash_array_object(this, &array);
  }

  //! Sets the dash pattern from `data`. See \ref BLStrokeOptionsCore for the pattern rules.
  BL_INLINE_NODEBUG BLResult set_dash_array(BLSpanConvertible<const float> auto&& data) noexcept
    requires (!std::same_as<std::remove_cvref_t<decltype(data)>, BLArray<float>>)
  {
    return bl_stroke_options_set_dash_array_data(this, data.data(), data.size());
  }

  //! Clears the dash array to produce a solid stroke.
  BL_INLINE_NODEBUG BLResult reset_dash_array() noexcept {
    return bl_stroke_options_reset_dash_array(this);
  }

  //! Resets both endpoint caps to \ref default_caps.
  BL_INLINE_NODEBUG BLResult reset_caps() noexcept { return set_caps(BL_STROKE_CAP_BUTT); }

  //! Resets the stroke join to \ref default_join.
  BL_INLINE_NODEBUG BLResult reset_join() noexcept { return set_join(BL_STROKE_JOIN_MITER_CLIP); }

  //! Resets the stroke transform order to \ref default_transform_order.
  BL_INLINE_NODEBUG BLResult reset_transform_order() noexcept { return set_transform_order(BL_STROKE_TRANSFORM_ORDER_AFTER); }

  //! Resets the stroke width to \ref default_width.
  BL_INLINE_NODEBUG BLResult reset_width() noexcept { return set_width(default_width); }

  //! Resets the miter limit to \ref default_miter_limit.
  BL_INLINE_NODEBUG BLResult reset_miter_limit() noexcept { return set_miter_limit(default_miter_limit); }

  //! Resets the dash offset to \ref default_dash_offset.
  BL_INLINE_NODEBUG BLResult reset_dash_offset() noexcept { return set_dash_offset(default_dash_offset); }
};
#endif

//! \}
//! \}

#endif // BLEND2D_CORE_STROKE_OPTIONS_H_INCLUDED
