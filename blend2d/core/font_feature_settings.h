// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_FEATURE_SETTINGS_H_INCLUDED
#define BLEND2D_CORE_FONT_FEATURE_SETTINGS_H_INCLUDED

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

//! \name BLFontFeatureSettings - Structs
//! \{

//! Pairs a feature tag with a value. The Boolean-only tags listed under \ref BLFontFeatureSettings::set_value()
//! accept `0` and `1`. Other valid tags accept values from `0` through `65535`. A lookup of an absent tag
//! returns \ref BL_FONT_FEATURE_INVALID_VALUE.
//!
//! See the [OpenType feature tag registry](https://learn.microsoft.com/en-us/typography/opentype/spec/featuretags)
//! and [Adobe's CSS examples](https://helpx.adobe.com/fonts/web/language-support-and-opentype-features/open-type-syntax.html).
struct BLFontFeatureItem {
  //! \name Members
  //! \{

  //! Feature tag (32-bit).
  BLTag tag;

  //! Feature value, within the range allowed by `tag`.
  uint32_t value;

  //! \}

#ifdef __cplusplus
  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLFontFeatureItem{}; }

  //! \}
#endif
};

//! An iterable view of the feature items stored in \ref BLFontFeatureSettings.
struct BLFontFeatureSettingsView {
  //! \name Members
  //! \{

  //! Pointer to font feature items, where each item describes a tag and its value.
  //!
  //! \note If the container is in SSO mode the `data` member will point to `_decomposed_sso_data`.
  const BLFontFeatureItem* data;
  //! Number of items in `data`.
  size_t size;

  //! Storage for items decoded from inline storage.
  //!
  //! For inline settings, \ref BLFontFeatureSettings::get_view() writes exactly `size` entries of this array.
  //! For dynamic settings, `data` points to the container's storage and this array is unused.
  BLFontFeatureItem _decomposed_sso_data[80];

  //! \}

#ifdef __cplusplus
  //! \name C++ Iterator Compatibility
  //! \{

  //! Tests whether the view is empty.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return size == 0u; }

  //! Returns a const pointer to \ref BLFontFeatureSettingsView data (iterator compatibility).
  [[nodiscard]] BL_INLINE_NODEBUG const BLFontFeatureItem* begin() const noexcept { return data; }
  //! Returns a const pointer to the end of \ref BLFontFeatureSettingsView data (iterator compatibility).
  [[nodiscard]] BL_INLINE_NODEBUG const BLFontFeatureItem* end() const noexcept { return data + size; }

  //! \}
#endif
};

//! \}

//! \name BLFontFeatureSettings - C API
//! \{

//! \cond INTERNAL

#if defined(__cplusplus)
//! Font feature settings [C API Impl].
struct BLFontFeatureSettingsImpl {};
#endif // __cplusplus

//! \endcond

//! Font feature settings [C API].
struct BLFontFeatureSettingsCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT(BLFontFeatureSettings, bl::ObjectLayer::ContainerInfo<
    BL_OBJECT_TYPE_FONT_FEATURE_SETTINGS,
    bl::ObjectLayer::ObjectMode::kAny,
    bl::ObjectLayer::ObjectLayout::kNative,
    64u + 6u, 0u, BLObjectDetail::kPL0ByteIndex>
  )

#ifdef __cplusplus
  static_assert(sizeof(BLFontFeatureSettingsView::_decomposed_sso_data) >= sizeof(BLFontFeatureItem) * Info::kSSOCapacity,
                "'BLFontFeatureSettingsView' must be able to hold a copy of all items that 'BLFontFeatureSettingsCore' can store in SSO mode");
#endif
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_font_feature_settings_init(BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_init_move(BLFontFeatureSettingsCore* self, BLFontFeatureSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_init_weak(BLFontFeatureSettingsCore* self, const BLFontFeatureSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_destroy(BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_reset(BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_clear(BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_shrink(BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_assign_move(BLFontFeatureSettingsCore* self, BLFontFeatureSettingsCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_assign_weak(BLFontFeatureSettingsCore* self, const BLFontFeatureSettingsCore* other) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_feature_settings_get_size(const BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_feature_settings_get_capacity(const BLFontFeatureSettingsCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_get_view(const BLFontFeatureSettingsCore* self, BLFontFeatureSettingsView* out) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_feature_settings_has_value(const BLFontFeatureSettingsCore* self, BLTag feature_tag) BL_NOEXCEPT_C;
BL_API uint32_t BL_CDECL bl_font_feature_settings_get_value(const BLFontFeatureSettingsCore* self, BLTag feature_tag) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_set_value(BLFontFeatureSettingsCore* self, BLTag feature_tag, uint32_t value) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_feature_settings_remove_value(BLFontFeatureSettingsCore* self, BLTag feature_tag) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_feature_settings_equals(const BLFontFeatureSettingsCore* a, const BLFontFeatureSettingsCore* b) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_text
//! \{

//! \name BLFontFeatureSettings - Constants
//! \{

//! Sentinel returned when a feature tag has no stored value.
BL_DEFINE_CONST uint32_t BL_FONT_FEATURE_INVALID_VALUE = 0xFFFFFFFFu;

//! \}

//! \name BLFontFeatureSettings - C++ API
//! \{

#ifdef __cplusplus

//! Font feature settings [C++ API].
class BLFontFeatureSettings final : public BLFontFeatureSettingsCore {
public:
  //! \cond INTERNAL
  //! Font features layout used in SSO mode (internal).
  struct alignas(BLObjectDetail) SSO {
    static constexpr size_t kFatCapacity = 6;

    static constexpr uint32_t kFatValueBits = 8u;
    static constexpr uint32_t kFatValueMask = (uint32_t(1) << kFatValueBits) - 1u;

    //! 64-bit presence mask for Boolean tags.
    uint64_t bit_ids;
    //! 64-bit value mask for the same tags (`0` for disabled, `1` for enabled).
    uint64_t bit_values;
    //! Fat tag ids and values.
    uint16_t fat_features[kFatCapacity];
    //! The number of features set in SSO mode (regardless of their associated value).
    uint8_t size;
    //! The number of "fat" features stored in `fat_features` array.
    uint8_t fat_count;
    //! Aliases with BLObjectDetail::type_byte.
    uint8_t type_byte;
    //! Aliases with BLObjectDetail::meta_byte.
    uint8_t meta_byte;
  };

  static_assert(sizeof(SSO) == sizeof(BLObjectDetail));
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLFontFeatureSettings() noexcept {
    bl::ObjectLayer::init_sso(this);
  }

  BL_INLINE_NODEBUG BLFontFeatureSettings(BLFontFeatureSettings&& other) noexcept {
    _d = other._d;
    bl::ObjectLayer::init_sso(&other);
  }

  BL_INLINE_NODEBUG BLFontFeatureSettings(const BLFontFeatureSettings& other) noexcept {
    bl_font_feature_settings_init_weak(this, &other);
  }

  BL_INLINE_NODEBUG ~BLFontFeatureSettings() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_font_feature_settings_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG BLFontFeatureSettings& operator=(BLFontFeatureSettings&& other) noexcept { bl_font_feature_settings_assign_move(this, &other); return *this; }
  BL_INLINE_NODEBUG BLFontFeatureSettings& operator=(const BLFontFeatureSettings& other) noexcept { bl_font_feature_settings_assign_weak(this, &other); return *this; }

  BL_INLINE_NODEBUG bool operator==(const BLFontFeatureSettings& other) const noexcept { return equals(other); }
  BL_INLINE_NODEBUG bool operator!=(const BLFontFeatureSettings& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  //! Restores the default empty state and releases this object's reference to any dynamic storage.
  BL_INLINE_NODEBUG BLResult reset() noexcept {
    BLResult result = bl_font_feature_settings_reset(this);

    // Reset operation always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume that a default constructed BLFontFeatureSettings has the required flags set/unset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == 0u);

    return result;
  }

  BL_INLINE_NODEBUG void swap(BLFontFeatureSettings& other) noexcept { _d.swap(other._d); }

  //! \}

  //! \name Accessors
  //! \{

  //! Tests whether the container is empty, which means that no tag/value pairs are stored in it.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_empty() const noexcept { return bl::ObjectLayer::get_size(this) == 0u; }

  //! Returns the number of feature tag/value pairs stored in the container.
  [[nodiscard]] BL_INLINE_NODEBUG size_t size() const noexcept { return bl::ObjectLayer::get_size(this); }

  //! Returns the container capacity.
  //!
  //! Inline storage can hold the 64 Boolean tags listed under
  //! \ref set_value() and up to six additional recognized tags with values from `0` through `255`.
  //! Unknown tags and values above `255` for non-Boolean tags require dynamic storage.
  [[nodiscard]] BL_INLINE_NODEBUG size_t capacity() const noexcept { return bl::ObjectLayer::get_capacity(this); }

  //! Fills `out` with an iterable view of the tag/value pairs in ascending tag order.
  //!
  //! For inline settings, copies the items into `out->_decomposed_sso_data` and points `out->data` at that array.
  //! A copy of the view still points into the original view's array. For dynamic settings, `out->data` borrows
  //! the container's storage. Use the borrowed view while the container is alive and before modifying it.
  BL_INLINE_NODEBUG BLResult get_view(BLFontFeatureSettingsView* out) const noexcept {
    return bl_font_feature_settings_get_view(this, out);
  }

  //! \}

  //! \name Data Manipulation
  //! \{

  //! Removes all entries and retains mutable dynamic storage for reuse.
  //!
  //! For shared storage, this releases the container's reference and restores its empty inline state.
  //! Use \ref reset() to release this object's reference to dynamic storage regardless of ownership.
  BL_INLINE_NODEBUG BLResult clear() noexcept { return bl_font_feature_settings_clear(this); }

  //! Reduces the storage used by the container.
  //!
  //! Moves dynamically stored entries into inline storage if they fit. Otherwise, reduces the dynamic allocation
  //! to the smallest capacity that fits the current entries.
  BL_INLINE_NODEBUG BLResult shrink() noexcept { return bl_font_feature_settings_shrink(this); }

  //! Moves the settings from `other`. If the containers are distinct, resets `other` to its default state.
  BL_INLINE_NODEBUG BLResult assign(BLFontFeatureSettingsCore&& other) noexcept { return bl_font_feature_settings_assign_move(this, &other); }
  //! Copies the settings from `other`, sharing any dynamically allocated storage.
  BL_INLINE_NODEBUG BLResult assign(const BLFontFeatureSettingsCore& other) noexcept { return bl_font_feature_settings_assign_weak(this, &other); }

  //! Tests whether the settings contain `feature_tag`.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_value(BLTag feature_tag) const noexcept {
    return bl_font_feature_settings_has_value(this, feature_tag);
  }

  //! Returns the value associated with `feature_tag`, or \ref BL_FONT_FEATURE_INVALID_VALUE if it is absent.
  [[nodiscard]] BL_INLINE_NODEBUG uint32_t get_value(BLTag feature_tag) const noexcept {
    return bl_font_feature_settings_get_value(this, feature_tag);
  }

  //! Inserts or updates the `value` for `feature_tag`.
  //!
  //! Each of the tag's four characters must be printable ASCII (32 through 126, inclusive). The maximum value
  //! is `65535`, or `1` for the Boolean tags listed below. An invalid tag or out-of-range value returns
  //! \ref BL_ERROR_INVALID_VALUE.
  //!
  //! The following tags accept either `0` (disabled) or `1` (enabled).
  //!
  //!   - 'afrc'
  //!   - 'c2pc'
  //!   - 'c2sc'
  //!   - 'calt'
  //!   - 'case'
  //!   - 'chws'
  //!   - 'clig'
  //!   - 'cpct'
  //!   - 'cpsp'
  //!   - 'dlig'
  //!   - 'dnom'
  //!   - 'expt'
  //!   - 'falt'
  //!   - 'frac'
  //!   - 'fwid'
  //!   - 'halt'
  //!   - 'hist'
  //!   - 'hlig'
  //!   - 'hwid'
  //!   - 'jalt'
  //!   - 'kern'
  //!   - 'liga'
  //!   - 'lnum'
  //!   - 'onum'
  //!   - 'ordn'
  //!   - 'palt'
  //!   - 'pcap'
  //!   - 'pnum'
  //!   - 'pwid'
  //!   - 'qwid'
  //!   - 'ruby'
  //!   - 'sinf'
  //!   - 'smcp'
  //!   - 'ss01' through 'ss20'
  //!   - 'subs'
  //!   - 'sups'
  //!   - 'titl'
  //!   - 'tnam'
  //!   - 'tnum'
  //!   - 'twid'
  //!   - 'unic'
  //!   - 'valt'
  //!   - 'vkrn'
  //!   - 'vpal'
  //!   - 'zero'
  BL_INLINE_NODEBUG BLResult set_value(BLTag feature_tag, uint32_t value) noexcept {
    return bl_font_feature_settings_set_value(this, feature_tag, value);
  }

  //! \overload
  BL_INLINE_NODEBUG BLResult set_value(BLFontFeatureItem feature_item) noexcept {
    return bl_font_feature_settings_set_value(this, feature_item.tag, feature_item.value);
  }

  //! Removes the given `feature_tag` and its associated value from the settings.
  //!
  //! Returns \ref BL_ERROR_NO_ENTRY if `feature_tag` is absent.
  BL_INLINE_NODEBUG BLResult remove_value(BLTag feature_tag) noexcept {
    return bl_font_feature_settings_remove_value(this, feature_tag);
  }

  //! \}

  //! \name Equality & Comparison
  //! \{

  //! Tests whether this container and `other` store the same tag/value pairs.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLFontFeatureSettingsCore& other) const noexcept {
    return bl_font_feature_settings_equals(this, &other);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_FONT_FEATURE_SETTINGS_H_INCLUDED
