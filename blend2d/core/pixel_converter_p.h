// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_PIXEL_CONVERTER_P_H_INCLUDED
#define BLEND2D_CORE_PIXEL_CONVERTER_P_H_INCLUDED

#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/pixel_converter.h>

namespace bl {

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

//! Internal flags used by `PixelConverterData::internal_flags`.
enum BLPixelConverterInternalFlags : uint8_t {
  //! The pixel converter is initialized.
  BL_PIXEL_CONVERTER_INTERNAL_FLAG_INITIALIZED = 0x01u,

  //! Set by `pixel_converter_init_func_opt()` for CPU-specific converter implementations.
  BL_PIXEL_CONVERTER_INTERNAL_FLAG_OPTIMIZED = 0x02u,

  //! Set for direct pixel copies and 32-bit copies that apply a fill mask.
  BL_PIXEL_CONVERTER_INTERNAL_FLAG_RAW_COPY = 0x04u,

  //! Set when the pixel converter is a multi-step converter.
  BL_PIXEL_CONVERTER_INTERNAL_FLAG_MULTI_STEP = 0x40u,

  //! `data_ptr` points to a shared allocation containing converter data and the reference count. `ref_count` points to
  //! the count within that allocation. The last reference releases the allocation.
  BL_PIXEL_CONVERTER_INTERNAL_FLAG_DYNAMIC_DATA = 0x80u
};

BL_HIDDEN extern const BLPixelConverterOptions pixel_converter_default_options;

//! Internal initializer that accepts sanitized destination (`di`) and source (`si`) format information.
BL_HIDDEN BLResult pixel_converter_init_internal(
  BLPixelConverterCore* self,
  const BLFormatInfo& di, const BLFormatInfo& si, BLPixelConverterCreateFlags create_flags) noexcept;

// Size in bytes of the stack buffer used for intermediate pixels. Keep the buffer small to help keep the conversion
// function's stack frame below the target's stack-probe threshold.
static constexpr uint32_t BL_PIXEL_CONVERTER_MULTISTEP_BUFFER_SIZE = 2048 + 1024;

//! Shared context for the source-to-intermediate and intermediate-to-destination converters.
struct PixelConverterMultiStepContext {
  size_t ref_count;
  BLPixelConverterCore first;
  BLPixelConverterCore second;
};

//! Internal data mapped to `BLPixelConverter::data`.
struct PixelConverterData {
  struct MultiStepData {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t dst_bytes_per_pixel;
    uint8_t src_bytes_per_pixel;
    uint8_t intermediate_bytes_per_pixel;
    uint32_t intermediate_pixel_count;

    PixelConverterMultiStepContext* ctx;
    size_t* ref_count;
  };

  //! Data used to convert an indexed format to a non-indexed format.
  struct IndexedData {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t reserved[3];
    uint32_t alpha_mask;

    struct DynamicData {
      union {
        void* table;
        uint8_t* table8;
        uint16_t* table16;
        uint32_t* table32;
      };
      size_t* ref_count;
    };

    union EmbeddedData {
      uint8_t table8[64];
      uint16_t table16[32];
      uint32_t table32[16];
    };

    union {
      DynamicData dynamic;
      EmbeddedData embedded;
    };
  };

  //! Data shared by direct pixel copies and 32-bit copies that apply a fill mask.
  struct MemCopyData {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t bytes_per_pixel;           // Only used by generic implementations.
    uint8_t reserved[2];               // Alignment only.
    uint32_t fill_mask;                // Zero for direct copies.
  };

  //! Data for extracting A8 alpha from a byte-aligned 32-bit source.
  struct X8FromRgb32Data {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t bytes_per_pixel;
    uint8_t alpha_shift;
    uint8_t reserved[2];
  };

  //! Replicate the A8 or L8 byte across the destination pixel, apply `zero_mask` with AND, then apply `fill_mask` with OR.
  struct Rgb32FromX8Data {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t reserved[3];               // Alignment only.
    uint32_t fill_mask;
    uint32_t zero_mask;
  };

  //! Data used by byte shuffles.
  struct ShufbData {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t reserved[3];
    uint32_t fill_mask;
    uint32_t shufb_predicate[4];
  };

  struct PremultiplyData {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t alpha_shift;               // Not always used.
    uint8_t reserved[2];               // Alignment only.
    uint32_t fill_mask;                // Destination fill-mask (to fill alpha/undefined bits).
    uint32_t shufb_predicate[4];       // Shuffle predicate for implementations using PSHUFB.
  };

  //! Data for converting supported 16-, 24-, and 32-bit foreign formats to native 32-bit RGB layouts.
  struct NativeFromForeign {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t reserved[3];
    uint32_t fill_mask;
    uint32_t shufb_predicate[4];

    uint8_t shifts[4];
    uint32_t masks[4];
    uint32_t scale[4];
  };

  struct ForeignFromNative {
    BLPixelConverterFunc convert_func;
    uint8_t internal_flags;
    uint8_t reserved[3];
    uint32_t fill_mask;
    uint32_t shufb_predicate[4];

    uint8_t shifts[4];
    uint32_t masks[4];
  };

  union {
    struct {
      BLPixelConverterFunc convert_func;
      uint8_t internal_flags;
      uint8_t reserved[7];

      void* data_ptr;
      size_t* ref_count;
    };

    MultiStepData multi_step_data;
    IndexedData indexed_data;
    MemCopyData mem_copy_data;
    X8FromRgb32Data x8FromRgb32Data;
    Rgb32FromX8Data rgb32FromX8Data;
    ShufbData shufb_data;
    PremultiplyData premultiply_data;
    NativeFromForeign native_from_foreign;
    ForeignFromNative foreign_from_native;
  };
};

static_assert(sizeof(PixelConverterData) <= sizeof(BLPixelConverterCore));

static BL_INLINE PixelConverterData* pixel_converter_get_data(BLPixelConverterCore* self) noexcept {
  return reinterpret_cast<PixelConverterData*>(self->data);
}

static BL_INLINE const PixelConverterData* pixel_converter_get_data(const BLPixelConverterCore* self) noexcept {
  return reinterpret_cast<const PixelConverterData*>(self->data);
}

static BL_INLINE uint8_t* pixel_converter_fill_gap(uint8_t* data, size_t size) noexcept {
  uint8_t* end = data + size;
  BL_NOUNROLL
  while (data != end) {
    *data++ = 0;
  }
  return data;
}

// This header declares the fallback functions used by optimized converters and the optimized functions selected in
// `pixel_converter.cpp`.

#define BL_DECLARE_CONVERTER_BASE(NAME)                                       \
  BL_HIDDEN BLResult BL_CDECL NAME(                                           \
    const BLPixelConverterCore* self,                                         \
    uint8_t* dst_data, intptr_t dst_stride,                                   \
    const uint8_t* src_data, intptr_t src_stride,                             \
    uint32_t w, uint32_t h, const BLPixelConverterOptions* options) noexcept;

#ifdef BL_BUILD_OPT_SSE2
#define BL_DECLARE_CONVERTER_SSE2(NAME) BL_DECLARE_CONVERTER_BASE(NAME)
#else
#define BL_DECLARE_CONVERTER_SSE2(NAME)
#endif

#ifdef BL_BUILD_OPT_SSSE3
#define BL_DECLARE_CONVERTER_SSSE3(NAME) BL_DECLARE_CONVERTER_BASE(NAME)
#else
#define BL_DECLARE_CONVERTER_SSSE3(NAME)
#endif

#ifdef BL_BUILD_OPT_AVX2
#define BL_DECLARE_CONVERTER_AVX2(NAME) BL_DECLARE_CONVERTER_BASE(NAME)
#else
#define BL_DECLARE_CONVERTER_AVX2(NAME)
#endif

BL_DECLARE_CONVERTER_BASE(convert_copy)
BL_DECLARE_CONVERTER_SSE2(convert_copy_sse2)
BL_DECLARE_CONVERTER_AVX2(convert_copy_avx2)

BL_DECLARE_CONVERTER_BASE(convert_copy_or_8888)
BL_DECLARE_CONVERTER_SSE2(convert_copy_or_8888_sse2)
BL_DECLARE_CONVERTER_AVX2(convert_copy_or_8888_avx2)

BL_DECLARE_CONVERTER_SSSE3(convert_copy_shufb_8888_ssse3)
BL_DECLARE_CONVERTER_AVX2(convert_copy_shufb_8888_avx2)

BL_DECLARE_CONVERTER_BASE(convert_a8_from_8888)

BL_DECLARE_CONVERTER_BASE(convert_8888_from_x8)
BL_DECLARE_CONVERTER_SSE2(convert_8888_from_x8_sse2)

BL_DECLARE_CONVERTER_SSSE3(convert_rgb32_from_rgb24_shufb_ssse3)
BL_DECLARE_CONVERTER_AVX2(convert_rgb32_from_rgb24_shufb_avx2)

BL_DECLARE_CONVERTER_SSE2(convert_premultiply_8888_leading_alpha_sse2)
BL_DECLARE_CONVERTER_SSE2(convert_premultiply_8888_trailing_alpha_sse2)

BL_DECLARE_CONVERTER_AVX2(convert_premultiply_8888_leading_alpha_avx2)
BL_DECLARE_CONVERTER_AVX2(convert_premultiply_8888_trailing_alpha_avx2)

BL_DECLARE_CONVERTER_SSSE3(convert_premultiply_8888_leading_alpha_shufb_ssse3)
BL_DECLARE_CONVERTER_SSSE3(convert_premultiply_8888_trailing_alpha_shufb_ssse3)

BL_DECLARE_CONVERTER_AVX2(convert_premultiply_8888_leading_alpha_shufb_avx2)
BL_DECLARE_CONVERTER_AVX2(convert_premultiply_8888_trailing_alpha_shufb_avx2)

BL_DECLARE_CONVERTER_SSE2(convert_unpremultiply_8888_leading_alpha_sse2)
BL_DECLARE_CONVERTER_SSE2(convert_unpremultiply_8888_trailing_alpha_sse2)

BL_DECLARE_CONVERTER_AVX2(convert_unpremultiply_8888_leading_alpha_pmulld_avx2)
BL_DECLARE_CONVERTER_AVX2(convert_unpremultiply_8888_trailing_alpha_pmulld_avx2)

BL_DECLARE_CONVERTER_AVX2(convert_unpremultiply_8888_leading_alpha_float_avx2)
BL_DECLARE_CONVERTER_AVX2(convert_unpremultiply_8888_trailing_alpha_float_avx2)

#undef BL_DECLARE_CONVERTER_AVX2
#undef BL_DECLARE_CONVERTER_SSSE3
#undef BL_DECLARE_CONVERTER_SSE2
#undef BL_DECLARE_CONVERTER_BASE

//! \}
//! \endcond

} // {bl}

#endif // BLEND2D_CORE_PIXEL_CONVERTER_P_H_INCLUDED
