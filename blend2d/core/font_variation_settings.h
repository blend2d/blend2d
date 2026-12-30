// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_VARIATION_SETTINGS_H_INCLUDED
#define BLEND2D_CORE_FONT_VARIATION_SETTINGS_H_INCLUDED

#include <blend2d/core/array.h>
#include <blend2d/core/file_system.h>
#include <blend2d/core/font_defs.h>
#include <blend2d/core/geometry.h>
#include <blend2d/core/glyph_buffer.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/path.h>
#include <blend2d/core/string.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLFontVariationSettings - Structs
//! \{

//! Associates a font variation tag with a value.
struct BLFontVariationItem {
  //! \name Members
  //! \{

  //! Variation tag (32-bit).
  BLTag tag;
  //! Variation coordinate in the axis's own units.
  float value;

  //! \}

#ifdef __cplusplus
  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLFontVariationItem{}; }

  //! \}
#endif
};

//! An iterable view of the variation tag/value pairs stored in \ref BLFontVariationSettings.
struct BLFontVariationSettingsView {
  //! Pointer to font variation items, where each item describes a variation tag and its value.
  //!
  //! \note If the container is in SSO mode the `data` member will point to `_decomposed_sso_data`.
  const BLFontVariationItem* data;
  //! Number of items in `data`.
  size_t size;

  //! Storage for items decoded from inline storage.
  //!
  //! For inline settings, \ref BLFontVariationSettings::get_view() writes exactly `size` entries of this array.
  //! For dynamic settings, `data` points to the container's storage and this array is unused.
  BLFontVariationItem _decomposed_sso_data[6];

#ifdef __cplusplus
  //! \name C++ Iterator Compatibility
  //! \{

  //! Tests whether the view is empty.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return size == 0; }
  //! Returns a const pointer to \ref BLFontVariationSettingsView data (iterator compatibility).
  [[nodiscard]] BL_INLINE_NODEBUG const BLFontVariationItem* begin() const noexcept { return data; }
  //! Returns a const pointer to the end of \ref BLFontVariationSettingsView data (iterator compatibility).
  [[nodiscard]] BL_INLINE_NODEBUG const BLFontVariationItem* end() const noexcept { return data + size; }

  //! \}
#endif
};

//! \}

//! \name BLFontVariationSettings - C API
//! \{

//! Font variation settings [C API].
struct BLFontVariationSettingsCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLFontVariationSettings, bl::ObjectLayer::ContainerInfo<
    BL_OBJECT_TYPE_FONT_VARIATION_SETTINGS,
    bl::ObjectLayer::ObjectMode::kAny,
    bl::ObjectLayer::ObjectLayout::kNative,
    6u, 0u, BLObjectDetail::kMetaByteIndex>
  )

#ifdef __cplusplus
  static_assert(sizeof(BLFontVariationSettingsView::_decomposed_sso_data) >= sizeof(BLFontVariationItem) * Info::kSSOCapacity,
                "'BLFontVariationSettingsView' must be able to hold a copy of all items that 'BLFontVariationSettingsCore' can store in SSO mode");
#endif
};

//! \cond INTERNAL

#if defined(__cplusplus)
//! Font variation settings [C API Impl].
//!
//! \note This Impl's layout is fully compatible with \ref BLArrayImpl.
struct BLFontVariationSettingsImpl {};
#endif // __cplusplus

//! \endcond

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_font_variation_settings_init(BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_init_move(BLFontVariationSettingsCore* self, BLFontVariationSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_init_weak(BLFontVariationSettingsCore* self, const BLFontVariationSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_destroy(BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_reset(BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_clear(BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_shrink(BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_assign_move(BLFontVariationSettingsCore* self, BLFontVariationSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_assign_weak(BLFontVariationSettingsCore* self, const BLFontVariationSettingsCore* other) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_variation_settings_get_size(const BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_variation_settings_get_capacity(const BLFontVariationSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_get_view(const BLFontVariationSettingsCore* self, BLFontVariationSettingsView* out) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_variation_settings_has_value(const BLFontVariationSettingsCore* self, BLTag variation_tag) BL_NOEXCEPT_C;
BL_API float BL_CDECL bl_font_variation_settings_get_value(const BLFontVariationSettingsCore* self, BLTag variation_tag) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_set_value(BLFontVariationSettingsCore* self, BLTag variation_tag, float variation_value) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_variation_settings_remove_value(BLFontVariationSettingsCore* self, BLTag variation_tag) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_variation_settings_equals(const BLFontVariationSettingsCore* a, const BLFontVariationSettingsCore* b) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_text
//! \{

//! \name BLFontVariationSettings - C++ API
//! \{
#ifdef __cplusplus

//! Font variation settings [C++ API].
class BLFontVariationSettings final : public BLFontVariationSettingsCore {
public:
  //! \cond INTERNAL
  //! SSO representation used by \ref BLFontVariationSettings.
  struct alignas(BLObjectDetail) SSO {
    //! Variation values.
    float values[6];
    //! Variation tag IDs.
    uint8_t ids[6];
    //! Overlays `BLObjectDetail::type_byte`.
    uint8_t type_byte;
    //! Overlays `BLObjectDetail::meta_byte`.
    uint8_t size;
  };

  static_assert(sizeof(SSO) == sizeof(BLObjectDetail));
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLFontVariationSettings() noexcept {
    bl::ObjectLayer::init_sso(this);
  }

  BL_INLINE_NODEBUG BLFontVariationSettings(BLFontVariationSettings&& other) noexcept {
    _d = other._d;
    bl::ObjectLayer::init_sso(&other);
  }

  BL_INLINE_NODEBUG BLFontVariationSettings(const BLFontVariationSettings& other) noexcept {
    bl_font_variation_settings_init_weak(this, &other);
  }

  BL_INLINE_NODEBUG ~BLFontVariationSettings() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_font_variation_settings_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG BLFontVariationSettings& operator=(BLFontVariationSettings&& other) noexcept { bl_font_variation_settings_assign_move(this, &other); return *this; }
  BL_INLINE_NODEBUG BLFontVariationSettings& operator=(const BLFontVariationSettings& other) noexcept { bl_font_variation_settings_assign_weak(this, &other); return *this; }

  BL_INLINE_NODEBUG bool operator==(const BLFontVariationSettings& other) const noexcept { return  equals(other); }
  BL_INLINE_NODEBUG bool operator!=(const BLFontVariationSettings& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  //! Restores the default empty state and releases this object's reference to any dynamic storage.
  BL_INLINE_NODEBUG BLResult reset() noexcept {
    BLResult result = bl_font_variation_settings_reset(this);

    // Reset operation always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume that a default constructed BLFontVariationSettings has the required flags set/unset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == 0u);

    return result;
  }

  BL_INLINE_NODEBUG void swap(BLFontVariationSettings& other) noexcept { _d.swap(other._d); }

  //! \}

  //! \name Accessors
  //! \{

  //! Tests whether the container is empty, which means that no tag/value pairs are stored in it.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return size() == 0; }

  //! Returns the number of tag/value pairs stored in the container.
  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return bl::ObjectLayer::get_size(this); }

  //! Returns the container capacity.
  //!
  //! The inline capacity applies only to tags with an internal Blend2D ID.
  [[nodiscard]] BL_INLINE_NODEBUG size_t capacity() const noexcept { return bl::ObjectLayer::get_capacity(this); }

  //! Fills `out` with an iterable view of the variation tag/value pairs.
  //!
  //! For inline settings, copies the items into `out->_decomposed_sso_data` and points `out->data` at that array.
  //! A copy of the view still points into the original view's array. For dynamic settings, `out->data` borrows
  //! the container's storage. Use the borrowed view while the container is alive and before modifying it.
  BL_INLINE_NODEBUG BLResult get_view(BLFontVariationSettingsView* out) const noexcept {
    return bl_font_variation_settings_get_view(this, out);
  }

  //! \}

  //! \name Data Manipulation
  //! \{

  //! Removes all entries and retains mutable dynamic storage for reuse.
  //!
  //! For shared storage, this releases the container's reference and restores its empty inline state.
  BL_INLINE_NODEBUG BLResult clear() noexcept { return bl_font_variation_settings_clear(this); }

  //! Reduces the storage used by the container.
  //!
  //! Moves dynamically stored entries into inline storage if they fit and their tags have internal IDs.
  //! Otherwise, reduces the dynamic allocation if possible.
  BL_INLINE_NODEBUG BLResult shrink() noexcept { return bl_font_variation_settings_shrink(this); }

  //! Moves the settings from `other`. If the containers are distinct, resets `other` to its default state.
  BL_INLINE_NODEBUG BLResult assign(BLFontVariationSettings&& other) noexcept { return bl_font_variation_settings_assign_move(this, &other); }
  //! Copies the settings from `other`, sharing any dynamically allocated storage.
  BL_INLINE_NODEBUG BLResult assign(const BLFontVariationSettings& other) noexcept { return bl_font_variation_settings_assign_weak(this, &other); }


  //! Tests whether the settings contain `variation_tag`.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_value(BLTag variation_tag) const noexcept {
    return bl_font_variation_settings_has_value(this, variation_tag);
  }

  //! Returns the value associated with `variation_tag`, or NaN if it is absent.
  [[nodiscard]] BL_INLINE_NODEBUG float get_value(BLTag variation_tag) const noexcept {
    return bl_font_variation_settings_get_value(this, variation_tag);
  }

  //! Inserts or updates `variation_tag` with `variation_value` as supplied. Returns \ref BL_ERROR_INVALID_VALUE
  //! if any of the tag's four characters is outside the printable ASCII range (32 through 126, inclusive).
  BL_INLINE_NODEBUG BLResult set_value(BLTag variation_tag, float variation_value) noexcept {
    return bl_font_variation_settings_set_value(this, variation_tag, variation_value);
  }

  //! Inserts or updates the tag/value pair in `variation_item`. Returns \ref BL_ERROR_INVALID_VALUE for an invalid tag.
  BL_INLINE_NODEBUG BLResult set_value(const BLFontVariationItem& variation_item) noexcept {
    return bl_font_variation_settings_set_value(this, variation_item.tag, variation_item.value);
  }

  //! Removes the given `variation_tag` and its value from the settings.
  //!
  //! Returns \ref BL_ERROR_NO_ENTRY if `variation_tag` is absent.
  BL_INLINE_NODEBUG BLResult remove_value(BLTag variation_tag) noexcept {
    return bl_font_variation_settings_remove_value(this, variation_tag);
  }

  //! \}

  //! \name Equality & Comparison
  //! \{

  //! Tests whether this container and `other` store the same tags with bitwise-identical values. For example,
  //! positive and negative zero compare differently.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLFontVariationSettingsCore& other) const noexcept {
    return bl_font_variation_settings_equals(this, &other);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_FONT_VARIATION_SETTINGS_H_INCLUDED
