// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_IMAGE_ENCODER_H_INCLUDED
#define BLEND2D_CORE_IMAGE_ENCODER_H_INCLUDED

#include <blend2d/core/api.h>
#if !defined(BL_BUILD_NO_CODECS)

#include <blend2d/core/image_codec.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/string.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLImageEncoder - C API
//! \{

//! \cond INTERNAL
//! Image encoder [Virtual Function Table].
struct BLImageEncoderVirt BL_INHERITS_FROM(BLObjectVirt) {
  BL_DEFINE_VIRT_BASE

  BLResult (BL_CDECL* restart)(BLImageEncoderCore* self) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* write_frame)(BLImageEncoderCore* self, BLArrayCore* dst, const BLImageCore* image) BL_NOEXCEPT_C;
};

//! Image encoder [Impl].
struct BLImageEncoderImpl {
  //! \name Members
  //! \{

  //! Image codec that created this encoder.
  BLImageCodecCore codec;

  //! Stored encoder status.
  BLResult last_result;

  //! Third-party library handle, if the encoder wraps one.
  void* handle;
  //! Index of the next frame in a multi-frame stream. Zero for single-frame encoders.
  uint64_t frame_index;
  //! Byte position in the destination buffer for a multi-frame stream. Zero for single-frame encoders.
  size_t buffer_index;

  //! \}

#ifdef __cplusplus
  //! \name Construction & Destruction
  //! \{

  //! Initializes the implementation with the supplied codec.
  BL_INLINE void ctor(const BLImageCodecCore* codec_) noexcept {
    bl_image_codec_init_weak(&codec, codec_);
    last_result = BL_SUCCESS;
    handle = nullptr;
    buffer_index = 0;
    frame_index = 0;
  }

  //! Releases the encoder's codec reference.
  BL_INLINE void dtor() noexcept {
    bl_image_codec_destroy(&codec);
  }

  //! \}
#endif
};
//! \endcond

//! Image encoder [C API].
struct BLImageEncoderCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT_VIRT(BLImageEncoder, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_IMAGE_ENCODER,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_image_encoder_init(BLImageEncoderCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_init_move(BLImageEncoderCore* self, BLImageEncoderCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_init_weak(BLImageEncoderCore* self, const BLImageEncoderCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_destroy(BLImageEncoderCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_reset(BLImageEncoderCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_assign_move(BLImageEncoderCore* self, BLImageEncoderCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_image_encoder_assign_weak(BLImageEncoderCore* self, const BLImageEncoderCore* other) BL_NOEXCEPT_C;

//! Restarts encoding with the current codec. Returns \ref BL_ERROR_NOT_INITIALIZED for a default encoder.
BL_API BLResult BL_CDECL bl_image_encoder_restart(BLImageEncoderCore* self) BL_NOEXCEPT_C;

//! Encodes `image` and appends the encoded bytes to `dst` on success. A default encoder returns
//! \ref BL_ERROR_NOT_INITIALIZED.
BL_API BLResult BL_CDECL bl_image_encoder_write_frame(BLImageEncoderCore* self, BLArrayCore* dst, const BLImageCore* image) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_imaging
//! \{

//! \name BLImageEncoder - C++ API
//! \{
#ifdef __cplusplus

//! Image encoder [C++ API].
class BLImageEncoder final : public BLImageEncoderCore {
public:
  //! \cond INTERNAL
  //! \name Internals
  //! \{

  static constexpr uint8_t kDefaultMetaFlags = BLObjectDetail::kMetaFlagD;

  //! \}
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLImageEncoder() noexcept {
    bl_image_encoder_init(this);

    // Assume a default constructed BLImageEncoder.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  BL_INLINE_NODEBUG BLImageEncoder(BLImageEncoder&& other) noexcept {
    bl_image_encoder_init_move(this, &other);

    // Assume a default initialized `other`.
    BL_ASSUME(other._d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  BL_INLINE_NODEBUG BLImageEncoder(const BLImageEncoder& other) noexcept {
    bl_image_encoder_init_weak(this, &other);
  }

  BL_INLINE_NODEBUG ~BLImageEncoder() {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_image_encoder_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return is_valid(); }

  BL_INLINE_NODEBUG BLImageEncoder& operator=(BLImageEncoder&& other) noexcept { bl_image_encoder_assign_move(this, &other); return *this; }
  BL_INLINE_NODEBUG BLImageEncoder& operator=(const BLImageEncoder& other) noexcept { bl_image_encoder_assign_weak(this, &other); return *this; }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLImageEncoder& other) const noexcept { return  equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLImageEncoder& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG BLResult reset() noexcept {
    BLResult result = bl_image_encoder_reset(this);

    // Reset operation always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume a default constructed BLImageEncoder after reset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);

    return result;
  }

  BL_INLINE_NODEBUG void swap(BLImageEncoderCore& other) noexcept { _d.swap(other._d); }

  BL_INLINE_NODEBUG BLResult assign(BLImageEncoderCore&& other) noexcept { return bl_image_encoder_assign_move(this, &other); }
  BL_INLINE_NODEBUG BLResult assign(const BLImageEncoderCore& other) noexcept { return bl_image_encoder_assign_weak(this, &other); }

  //! Returns whether a codec has initialized the encoder.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_valid() const noexcept { return _impl()->last_result != BL_ERROR_NOT_INITIALIZED; }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLImageEncoderCore& other) const noexcept { return _d.dyn.impl.ptr == other._d.dyn.impl.ptr; }

  //! \}

  //! \name Accessors
  //! \{

  //! Returns the codec associated with this encoder.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLImageCodec& codec() const noexcept { return _impl()->codec.dcast(); }

  //! Returns \ref BL_ERROR_NOT_INITIALIZED for a default encoder, \ref BL_SUCCESS for a newly created or
  //! restarted encoder, or the result of the most recent \ref write_frame() call.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLResult last_result() const noexcept { return _impl()->last_result; }

  //! Returns the zero-based index of the next frame in a multi-frame stream. Single-frame encoders return zero.
  [[nodiscard]]
  BL_INLINE_NODEBUG uint64_t frame_index() const noexcept { return _impl()->frame_index; }

  //! Returns the byte position in the destination buffer for a multi-frame stream. Single-frame encoders return zero.
  [[nodiscard]]
  BL_INLINE_NODEBUG size_t buffer_index() const noexcept { return _impl()->buffer_index; }

  //! \}

  //! \name Properties
  //! \{

  BL_DEFINE_OBJECT_PROPERTY_API

  //! \}

  //! \name Encoder Functionality
  //! \{

  //! Restarts encoding and resets the stored status and indices. A default encoder returns
  //! \ref BL_ERROR_NOT_INITIALIZED.
  BL_INLINE_NODEBUG BLResult restart() noexcept {
    return bl_image_encoder_restart(this);
  }

  //! Encodes `image` and appends the encoded bytes to `dst` on success.
  //!
  //! The single-frame BMP, PNG, and QOI encoders write a complete image on each successful call and keep both
  //! indices at zero. They can be used again after a failed write. A default encoder returns \ref BL_ERROR_NOT_INITIALIZED.
  BL_INLINE_NODEBUG BLResult write_frame(BLArray<uint8_t>& dst, const BLImageCore& image) noexcept {
    return bl_image_encoder_write_frame(this, &dst, &image);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // !BL_BUILD_NO_CODECS
#endif // BLEND2D_CORE_IMAGE_ENCODER_H_INCLUDED
