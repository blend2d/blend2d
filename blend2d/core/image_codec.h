// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_IMAGE_CODEC_H_INCLUDED
#define BLEND2D_CORE_IMAGE_CODEC_H_INCLUDED

#include <blend2d/core/api.h>
#if !defined(BL_BUILD_NO_CODECS)

#include <blend2d/core/array.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/span.h>
#include <blend2d/core/string.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLImageCodec - C API
//! \{

//! Image codec [C API].
struct BLImageCodecCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT_VIRT(BLImageCodec, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_IMAGE_CODEC,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

//! \cond
//! Image codec [C API Virtual Function Table].
struct BLImageCodecVirt BL_INHERITS_FROM(BLObjectVirt) {
  BL_DEFINE_VIRT_BASE

  uint32_t (BL_CDECL* inspect_data)(const BLImageCodecCore* self, const uint8_t* data, size_t size) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* create_decoder)(const BLImageCodecCore* self, BLImageDecoderCore* dst) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* create_encoder)(const BLImageCodecCore* self, BLImageEncoderCore* dst) BL_NOEXCEPT_C;
};

#ifdef __cplusplus

//! Image codec [C API Impl].
struct BLImageCodecImpl {
  //! \name Members
  //! \{

  //! Codec name, such as `PNG` or `JPEG`.
  BLStringCore name;
  //! Codec vendor. Codecs shipped with Blend2D use `Blend2D`.
  BLStringCore vendor;
  //! MIME type for the codec's image format.
  BLStringCore mime_type;
  //! File extensions for the codec's image format, separated by `|`.
  BLStringCore extensions;

  //! Image codec features.
  uint32_t features;

  //! \}

  //! \name Construction & Destruction
  //! \{

  //! Explicit constructor that constructs this Impl.
  BL_INLINE void ctor() noexcept {
    bl_call_ctor(name.dcast());
    bl_call_ctor(vendor.dcast());
    bl_call_ctor(mime_type.dcast());
    bl_call_ctor(extensions.dcast());
    features = 0;
  }

  //! Explicit destructor that destructs this Impl.
  BL_INLINE void dtor() noexcept {
    bl_call_dtor(name.dcast());
    bl_call_dtor(vendor.dcast());
    bl_call_dtor(mime_type.dcast());
    bl_call_dtor(extensions.dcast());
  }

  //! \}
};
#endif

//! \endcond

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_image_codec_init(BLImageCodecCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_init_move(BLImageCodecCore* self, BLImageCodecCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_init_weak(BLImageCodecCore* self, const BLImageCodecCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_init_by_name_cstr(BLImageCodecCore* self, const char* name, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_init_by_name_span(BLImageCodecCore* self, const char* name, size_t size, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_destroy(BLImageCodecCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_reset(BLImageCodecCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_assign_move(BLImageCodecCore* self, BLImageCodecCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_assign_weak(BLImageCodecCore* self, const BLImageCodecCore* other) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_image_codec_equals(const BLImageCodecCore* a, const BLImageCodecCore* b) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_find_by_name_cstr(BLImageCodecCore* self, const char* name, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_find_by_name_span(BLImageCodecCore* self, const char* name, size_t size, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_find_by_extension_cstr(BLImageCodecCore* self, const char* extension, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_find_by_extension_span(BLImageCodecCore* self, const char* extension, size_t size, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_find_by_data(BLImageCodecCore* self, const void* data, size_t size, const BLArrayCore* codecs) BL_NOEXCEPT_C;
BL_API uint32_t BL_CDECL bl_image_codec_inspect_data(const BLImageCodecCore* self, const void* data, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_create_decoder(const BLImageCodecCore* self, BLImageDecoderCore* dst) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_create_encoder(const BLImageCodecCore* self, BLImageEncoderCore* dst) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_array_init_built_in_codecs(BLArrayCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_array_assign_built_in_codecs(BLArrayCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_add_to_built_in(const BLImageCodecCore* codec) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_codec_remove_from_built_in(const BLImageCodecCore* codec) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_imaging
//! \{

//! \name BLImageCodec - Constants
//! \{

//! Image codec feature bits.
BL_DEFINE_ENUM(BLImageCodecFeatures) {
  //! No features.
  BL_IMAGE_CODEC_NO_FEATURES = 0u,
  //! Image codec supports reading images (can create BLImageDecoder).
  BL_IMAGE_CODEC_FEATURE_READ = 0x00000001u,
  //! Image codec supports writing images (can create BLImageEncoder).
  BL_IMAGE_CODEC_FEATURE_WRITE = 0x00000002u,
  //! Image codec supports lossless compression.
  BL_IMAGE_CODEC_FEATURE_LOSSLESS = 0x00000004u,
  //! Image codec supports lossy compression.
  BL_IMAGE_CODEC_FEATURE_LOSSY = 0x00000008u,
  //! Image codec supports encoding multiple frames into one image stream.
  BL_IMAGE_CODEC_FEATURE_MULTI_FRAME = 0x00000010u,
  //! Image codec supports IPTC metadata.
  BL_IMAGE_CODEC_FEATURE_IPTC = 0x10000000u,
  //! Image codec supports EXIF metadata.
  BL_IMAGE_CODEC_FEATURE_EXIF = 0x20000000u,
  //! Image codec supports XMP metadata.
  BL_IMAGE_CODEC_FEATURE_XMP = 0x40000000u

  BL_FORCE_ENUM_UINT32(BL_IMAGE_CODEC_FEATURE)
};

//! \}

//! \name BLImageCodec - C++ API
//! \{
#ifdef __cplusplus

//! Image codec [C++ API].
//!
//! Provides a unified interface for inspecting image data and creating image
//! decoders & encoders.
class BLImageCodec final : public BLImageCodecCore {
public:
  //! \cond INTERNAL
  //! \name Internals
  //! \{

  static constexpr uint8_t kDefaultMetaFlags = BLObjectDetail::kMetaFlagD;

  //! \}
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLImageCodec() noexcept {
    bl_image_codec_init(this);

    // Assume a default constructed BLImageCodec.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  BL_INLINE_NODEBUG BLImageCodec(BLImageCodec&& other) noexcept {
    bl_image_codec_init_move(this, &other);

    // Assume a default initialized `other`.
    BL_ASSUME(other._d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  BL_INLINE_NODEBUG BLImageCodec(const BLImageCodec& other) noexcept {
    bl_image_codec_init_weak(this, &other);
  }

  BL_INLINE_NODEBUG ~BLImageCodec() {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_image_codec_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return is_valid(); }

  BL_INLINE_NODEBUG BLImageCodec& operator=(BLImageCodec&& other) noexcept {
    bl_image_codec_assign_move(this, &other);
    return *this;
  }

  BL_INLINE_NODEBUG BLImageCodec& operator=(const BLImageCodec& other) noexcept {
    bl_image_codec_assign_weak(this, &other);
    return *this;
  }

  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLImageCodec& other) const noexcept { return  equals(other); }
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLImageCodec& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG BLResult reset() noexcept {
    BLResult result = bl_image_codec_reset(this);

    // Reset operation always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume a default constructed BLImageCodec after reset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);

    return result;
  }

  BL_INLINE_NODEBUG void swap(BLImageCodecCore& other) noexcept { _d.swap(other._d); }

  BL_INLINE_NODEBUG BLResult assign(BLImageCodecCore&& other) noexcept { return bl_image_codec_assign_move(this, &other); }
  BL_INLINE_NODEBUG BLResult assign(const BLImageCodecCore& other) noexcept { return bl_image_codec_assign_weak(this, &other); }

  //! Returns whether the codec supports reading or writing images.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_valid() const noexcept { return (_impl()->features & (BL_IMAGE_CODEC_FEATURE_READ | BL_IMAGE_CODEC_FEATURE_WRITE)) != 0; }

  //! Returns whether both objects refer to the same codec implementation.
  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLImageCodecCore& other) const noexcept { return _d.dyn.impl.ptr == other._d.dyn.impl.ptr; }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns the codec name, such as `PNG` or `JPEG`.
  [[nodiscard]] BL_INLINE_NODEBUG const BLString& name() const noexcept { return _impl()->name.dcast(); }

  //! Returns the codec vendor. Codecs shipped with Blend2D use `Blend2D`.
  [[nodiscard]] BL_INLINE_NODEBUG const BLString& vendor() const noexcept { return _impl()->vendor.dcast(); }

  //! Returns the MIME type for the codec's image format.
  [[nodiscard]] BL_INLINE_NODEBUG const BLString& mime_type() const noexcept { return _impl()->mime_type.dcast(); }

  //! Returns the file extensions for the codec's image format, separated by `|`.
  [[nodiscard]] BL_INLINE_NODEBUG const BLString& extensions() const noexcept { return _impl()->extensions.dcast(); }

  //! Returns image codec flags, see \ref BLImageCodecFeatures.
  [[nodiscard]] BL_INLINE_NODEBUG BLImageCodecFeatures features() const noexcept { return BLImageCodecFeatures(_impl()->features); }

  //! Returns whether any bit in `feature` is set in the codec's feature flags.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_feature(BLImageCodecFeatures feature) const noexcept { return (_impl()->features & feature) != 0; }

  //! \}

  //! \name Properties
  //! \{

  BL_DEFINE_OBJECT_PROPERTY_API

  //! \}

  //! \name Find Functionality
  //!
  //! The find functions replace this codec on a match and return \ref BL_ERROR_IMAGE_NO_MATCHING_CODEC when no codec
  //! matches. They search the supplied `codecs` list when provided and the global registry otherwise.
  //! \{

  BL_INLINE_NODEBUG BLResult find_by_name(const char* name) noexcept {
    return bl_image_codec_find_by_name_cstr(this, name, nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_name(const char* name, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_name_cstr(this, name, &codecs);
  }

  BL_INLINE_NODEBUG BLResult find_by_name(BLStringView name) noexcept {
    return bl_image_codec_find_by_name_span(this, name.data(), name.size(), nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_name(BLStringView name, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_name_span(this, name.data(), name.size(), &codecs);
  }

  BL_INLINE_NODEBUG BLResult find_by_extension(const char* name) noexcept {
    return bl_image_codec_find_by_extension_cstr(this, name, nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_extension(const char* name, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_extension_cstr(this, name, &codecs);
  }

  BL_INLINE_NODEBUG BLResult find_by_extension(BLSpanConvertible<const char> auto&& name) noexcept {
    return bl_image_codec_find_by_extension_span(this, name.data(), name.size(), nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_extension(BLSpanConvertible<const char> auto&& name, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_extension_span(this, name.data(), name.size(), &codecs);
  }

  BL_INLINE_NODEBUG BLResult find_by_data(const void* data, size_t size) noexcept {
    return bl_image_codec_find_by_data(this, data, size, nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_data(const void* data, size_t size, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_data(this, data, size, &codecs);
  }

  BL_INLINE_NODEBUG BLResult find_by_data(BLSpanConvertible<const uint8_t> auto&& buffer) noexcept {
    return bl_image_codec_find_by_data(this, buffer.data(), buffer.size(), nullptr);
  }

  BL_INLINE_NODEBUG BLResult find_by_data(BLSpanConvertible<const uint8_t> auto&& buffer, const BLArray<BLImageCodec>& codecs) noexcept {
    return bl_image_codec_find_by_data(this, buffer.data(), buffer.size(), &codecs);
  }

  //! \}

  //! \name Codec Functionality
  //! \{

  //! Inspects the input bytes and returns a confidence score, with zero indicating no match.
  [[nodiscard]] BL_INLINE_NODEBUG uint32_t inspect_data(const void* data, size_t size) const noexcept {
    return bl_image_codec_inspect_data(this, static_cast<const uint8_t*>(data), size);
  }

  //! \overload
  [[nodiscard]] BL_INLINE_NODEBUG uint32_t inspect_data(BLSpanConvertible<const uint8_t> auto&& span) const noexcept {
    return bl_image_codec_inspect_data(this, span.data(), span.size());
  }

  //! Creates a decoder in `dst`. See \ref bl_image_codec_create_decoder() for errors.
  BL_INLINE_NODEBUG BLResult create_decoder(BLImageDecoderCore* dst) const noexcept { return bl_image_codec_create_decoder(this, dst); }

  //! Creates an encoder in `dst`. See \ref bl_image_codec_create_encoder() for errors.
  BL_INLINE_NODEBUG BLResult create_encoder(BLImageEncoderCore* dst) const noexcept { return bl_image_codec_create_encoder(this, dst); }

  //! \}

  //! \name Built-In Codecs
  //! \{

  //! Returns a snapshot of the global codec registry used by lookups without an explicit codec list.
  [[nodiscard]]
  static BL_INLINE_NODEBUG BLArray<BLImageCodec> built_in_codecs() noexcept {
    BLArray<BLImageCodec> result;
    bl_image_codec_array_init_built_in_codecs(&result);
    return result;
  }

  //! Adds a codec to the global registry. Returns \ref BL_ERROR_ALREADY_EXISTS if it is already registered.
  static BL_INLINE_NODEBUG BLResult add_to_built_in(const BLImageCodecCore& codec) noexcept {
    return bl_image_codec_add_to_built_in(&codec);
  }

  //! Removes a codec from the global registry. Returns \ref BL_ERROR_NO_ENTRY if it is absent.
  static BL_INLINE_NODEBUG BLResult remove_from_built_in(const BLImageCodecCore& codec) noexcept {
    return bl_image_codec_remove_from_built_in(&codec);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // !BL_BUILD_NO_CODECS
#endif // BLEND2D_CORE_IMAGE_CODEC_H_INCLUDED
