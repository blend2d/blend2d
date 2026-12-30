// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_PIXEL_CONVERTER_H_INCLUDED
#define BLEND2D_CORE_PIXEL_CONVERTER_H_INCLUDED

#include <blend2d/core/api.h>
#include <blend2d/core/format.h>
#include <blend2d/core/geometry.h>

//! \addtogroup bl_imaging
//! \{

//! \cond INTERNAL
//! \name BLPixelConverter - Types
//! \{

//! Pixel converter function.
typedef BLResult (BL_CDECL* BLPixelConverterFunc)(
  const BLPixelConverterCore* self,
  uint8_t* dst_data, intptr_t dst_stride,
  const uint8_t* src_data, intptr_t src_stride,
  uint32_t w, uint32_t h, const BLPixelConverterOptions* options) BL_NOEXCEPT_C;

//! \}
//! \endcond

//! \name BLPixelConverter - Constants
//! \{

//! Flags used by `BLPixelConverter::create()` function.
BL_DEFINE_ENUM(BLPixelConverterCreateFlags) {
  //! No flags.
  BL_PIXEL_CONVERTER_CREATE_NO_FLAGS = 0u,

  //! Allows the converter to borrow the source palette from `BLFormatInfo` when possible. Keep the palette valid for
  //! as long as any converter uses it, including copies of the original converter.
  BL_PIXEL_CONVERTER_CREATE_FLAG_DONT_COPY_PALETTE = 0x00000001u,

  //! Allows `create()` to modify the source palette in place. Pass a writable palette whose original entries you no
  //! longer need. This flag takes effect only when `BL_PIXEL_CONVERTER_CREATE_FLAG_DONT_COPY_PALETTE` is also set.
  BL_PIXEL_CONVERTER_CREATE_FLAG_ALTERABLE_PALETTE = 0x00000002u,

  //! Disables conversion through an intermediate format. With this flag, `create()` returns `BL_ERROR_NOT_IMPLEMENTED`
  //! when it would otherwise try the multi-step fallback.
  BL_PIXEL_CONVERTER_CREATE_FLAG_NO_MULTI_STEP = 0x00000004u

  BL_FORCE_ENUM_UINT32(BL_PIXEL_CONVERTER_CREATE_FLAG)
};

//! \}

//! \name BLPixelConverter - Structs
//! \{

//! Pixel conversion options.
struct BLPixelConverterOptions {
  BLPointI origin;
  size_t gap;
};

//! \}
//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLPixelConverter - C API
//! \{

//! Pixel converter [C API].
struct BLPixelConverterCore {
  union {
    struct {
      //! Converter function.
      BLPixelConverterFunc convert_func;
      //! Internal flags used by the converter - non-zero value means initialized.
      uint8_t internal_flags;
    };

    //! Internal data not exposed to users, aligned to sizeof(void*).
    uint8_t data[80];
  };
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_pixel_converter_init(BLPixelConverterCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_pixel_converter_init_weak(BLPixelConverterCore* self, const BLPixelConverterCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_pixel_converter_destroy(BLPixelConverterCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_pixel_converter_reset(BLPixelConverterCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_pixel_converter_assign(BLPixelConverterCore* self, const BLPixelConverterCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_pixel_converter_create(BLPixelConverterCore* self, const BLFormatInfo* dst_info, const BLFormatInfo* src_info, BLPixelConverterCreateFlags create_flags) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_pixel_converter_convert(const BLPixelConverterCore* self,
  void* dst_data, intptr_t dst_stride,
  const void* src_data, intptr_t src_stride,
  uint32_t w, uint32_t h, const BLPixelConverterOptions* options) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_imaging
//! \{

//! \name BLPixelConverter - C++ API
//! \{

#ifdef __cplusplus
//! Pixel converter [C++ API].
//!
//! Provides an interface to convert pixels between various pixel formats. The primary purpose of this class is to
//! allow efficient conversion between pixel formats used natively by Blend2D and pixel formats used elsewhere, for
//! example image codecs or native framebuffers.
//!
//! \note A default-initialized converter has a valid conversion function that would return \ref BL_ERROR_NOT_INITIALIZED
//! if invoked. Use `is_initialized()` member function to test whether the pixel converter was properly initialized.
class BLPixelConverter final : public BLPixelConverterCore {
public:
  //! Creates a new default-initialized pixel converter.
  BL_INLINE BLPixelConverter() noexcept {
    bl_pixel_converter_init(this);
  }

  //! Creates a copy of the `other` converter.
  //!
  //! If the `other` converter has dynamically allocated resources they will be properly managed (reference counting).
  //! Only very specific converters require such resources so this operation should be considered very cheap.
  BL_INLINE BLPixelConverter(const BLPixelConverter& other) noexcept {
    bl_pixel_converter_init_weak(this, &other);
  }

  //! Destroys the converter and releases its reference to any shared resources.
  BL_INLINE ~BLPixelConverter() noexcept {
    bl_pixel_converter_destroy(this);
  }

  BL_INLINE BLPixelConverter& operator=(const BLPixelConverter& other) noexcept {
    bl_pixel_converter_assign(this, &other);
    return *this;
  }

  //! Returns true if a pixel conversion is configured.
  [[nodiscard]]
  BL_INLINE bool is_initialized() const noexcept {
    // Internal flags are non-zero when the pixel converter is initialized.
    return internal_flags != 0;
  }

  //! Resets the converter to its default state. Conversion calls return `BL_ERROR_NOT_INITIALIZED` until a conversion
  //! is configured.
  BL_INLINE BLResult reset() noexcept {
    return bl_pixel_converter_reset(this);
  }

  //! Assigns `other` to this converter.
  BL_INLINE BLResult assign(const BLPixelConverter& other) noexcept {
    return bl_pixel_converter_assign(this, &other);
  }

  //! Configures this converter to convert pixels from `src_info` to `dst_info`. The converter retains its previous
  //! configuration if creation fails. Returns `BL_ERROR_INVALID_VALUE` if either format description fails validation.
  BL_INLINE BLResult create(const BLFormatInfo& dst_info, const BLFormatInfo& src_info, BLPixelConverterCreateFlags create_flags = BL_PIXEL_CONVERTER_CREATE_NO_FLAGS) noexcept {
    return bl_pixel_converter_create(this, &dst_info, &src_info, create_flags);
  }

  //! Converts a single row of `w` pixels.
  BL_INLINE BLResult convert_span(void* dst_data, const void* src_data, uint32_t w,
                                 const BLPixelConverterOptions* options = nullptr) const noexcept {
    return convert_func(this, static_cast<uint8_t*>(dst_data), 0, static_cast<const uint8_t*>(src_data), 0, w, 1, options);
  }

  //! Converts a `w`-by-`h` rectangle of pixels from the source format to the destination format.
  BL_INLINE BLResult convert_rect(void* dst_data, intptr_t dst_stride,
                                 const void* src_data, intptr_t src_stride,
                                 uint32_t w, uint32_t h, const BLPixelConverterOptions* options = nullptr) const noexcept {
    return convert_func(this, static_cast<uint8_t*>(dst_data), dst_stride, static_cast<const uint8_t*>(src_data), src_stride, w, h, options);
  }
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_PIXEL_CONVERTER_H_INCLUDED
