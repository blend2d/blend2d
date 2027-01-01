// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_CONTEXT_H_INCLUDED
#define BLEND2D_CORE_CONTEXT_H_INCLUDED

#include <blend2d/core/font.h>
#include <blend2d/core/geometry.h>
#include <blend2d/core/glyph_run.h>
#include <blend2d/core/gradient.h>
#include <blend2d/core/image.h>
#include <blend2d/core/matrix.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/pattern.h>
#include <blend2d/core/path.h>
#include <blend2d/core/span.h>
#include <blend2d/core/rgba.h>
#include <blend2d/core/var.h>

//! \addtogroup bl_rendering
//! \{

//! \name BLContext - Constants
//! \{

//! Rendering context type.
BL_DEFINE_ENUM(BLContextType) {
  //! No rendering context.
  BL_CONTEXT_TYPE_NONE = 0,
  //! Dummy rendering context.
  BL_CONTEXT_TYPE_DUMMY = 1,

  /*
  //! Proxy rendering context.
  BL_CONTEXT_TYPE_PROXY = 2,
  */

  //! Software-accelerated rendering context.
  BL_CONTEXT_TYPE_RASTER = 3,

  //! Maximum value of `BLContextType`.
  BL_CONTEXT_TYPE_MAX_VALUE = 3

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_TYPE)
};

//! Rendering context hint.
BL_DEFINE_ENUM(BLContextHint) {
  //! Rendering quality.
  BL_CONTEXT_HINT_RENDERING_QUALITY = 0,
  //! Gradient quality.
  BL_CONTEXT_HINT_GRADIENT_QUALITY = 1,
  //! Pattern quality.
  BL_CONTEXT_HINT_PATTERN_QUALITY = 2,

  //! Maximum value of `BLContextHint`.
  BL_CONTEXT_HINT_MAX_VALUE = 7

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_HINT)
};

//! Describes a rendering context style slot - fill or stroke.
BL_DEFINE_ENUM(BLContextStyleSlot) {
  //! Fill operation style slot.
  BL_CONTEXT_STYLE_SLOT_FILL = 0,
  //! Stroke operation style slot.
  BL_CONTEXT_STYLE_SLOT_STROKE = 1,

  //! Maximum value of `BLContextStyleSlot`.
  BL_CONTEXT_STYLE_SLOT_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_STYLE_SLOT)
};

//! The type of a text rendering operation.
//!
//! This value specifies the input type passed to the text rendering backend.
//!
//! The public C and C++ drawing functions select the operation for the caller. They provide entry points for
//! UTF-8, UTF-16, UTF-32, and glyph runs.
BL_DEFINE_ENUM(BLContextRenderTextOp) {
  //! UTF-8 text rendering operation - UTF-8 string passed as \ref BLStringView or \ref BLSpan<const uint8_t>.
  BL_CONTEXT_RENDER_TEXT_OP_UTF8 = BL_TEXT_ENCODING_UTF8,
  //! UTF-16 text rendering operation - UTF-16 string passed as \ref BLSpan<const uint16_t>.
  BL_CONTEXT_RENDER_TEXT_OP_UTF16 = BL_TEXT_ENCODING_UTF16,
  //! UTF-32 text rendering operation - UTF-32 string passed as \ref BLSpan<const uint32_t>.
  BL_CONTEXT_RENDER_TEXT_OP_UTF32 = BL_TEXT_ENCODING_UTF32,
  //! Latin-1 text rendering operation - Latin-1 string passed as \ref BLStringView or \ref BLSpan<const uint8_t>.
  BL_CONTEXT_RENDER_TEXT_OP_LATIN1 = BL_TEXT_ENCODING_LATIN1,
  //! `wchar_t` text rendering operation - wchar_t string is passed as \ref BLSpan<const wchar_t>.
  BL_CONTEXT_RENDER_TEXT_OP_WCHAR = BL_TEXT_ENCODING_WCHAR,
  //! Glyph run text rendering operation - the \ref BLGlyphRun parameter is passed.
  BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN = 4,

  //! Maximum value of `BLContextRenderTextOp`.
  BL_CONTEXT_RENDER_TEXT_OP_MAX_VALUE = 4

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_RENDER_TEXT_OP_TYPE)
};

//! Rendering context flush flags, used by \ref BLContext::flush().
BL_DEFINE_ENUM(BLContextFlushFlags) {
  //! No flags specified.
  BL_CONTEXT_FLUSH_NO_FLAGS = 0u,

  //! Flushes the command queue and waits for all pending commands to finish.
  BL_CONTEXT_FLUSH_SYNC = 0x80000000u

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_FLUSH)
};

//! Rendering context creation flags.
BL_DEFINE_ENUM(BLContextCreateFlags) {
  //! No flags.
  BL_CONTEXT_CREATE_NO_FLAGS = 0u,

  //! Disables the JIT pipeline generator.
  BL_CONTEXT_CREATE_FLAG_DISABLE_JIT = 0x00000001u,

  //! Falls back to synchronous rendering when asynchronous rendering was requested and no worker threads can be
  //! acquired. Without this flag, the context can still queue commands and execute them on the calling thread.
  //!
  //! With `thread_count == 1`, the context uses synchronous rendering immediately because no workers are requested.
  BL_CONTEXT_CREATE_FLAG_FALLBACK_TO_SYNC = 0x00100000u,

  //! Creates a context-specific thread pool when additional worker threads are requested (`thread_count > 1`).
  //!
  //! This flag is intended for testing, debugging, and isolated benchmarking. Each isolated pool creates and
  //! destroys the workers it uses, which involves a significant overhead.
  BL_CONTEXT_CREATE_FLAG_ISOLATED_THREAD_POOL = 0x01000000u,

  //! Creates an isolated runtime when JIT pipeline generation is supported and enabled.
  //!
  //! This flag is intended for testing, debugging, and isolated benchmarking. The isolated runtime uses its own
  //! pipeline cache. The runtime and all of its compiled pipelines are destroyed with the context.
  BL_CONTEXT_CREATE_FLAG_ISOLATED_JIT_RUNTIME = 0x02000000u,

  //! Enables isolated JIT runtime logging to `stderr` in builds with JIT logging support.
  //!
  //! \note Requires \ref BL_CONTEXT_CREATE_FLAG_ISOLATED_JIT_RUNTIME.
  BL_CONTEXT_CREATE_FLAG_ISOLATED_JIT_LOGGING = 0x04000000u,

  //! Uses `BLContextCreateInfo::cpu_features` to restrict the detected CPU features used by the x86 JIT.
  //!
  //! \note Requires JIT pipeline generation and \ref BL_CONTEXT_CREATE_FLAG_ISOLATED_JIT_RUNTIME.
  BL_CONTEXT_CREATE_FLAG_OVERRIDE_CPU_FEATURES = 0x08000000u

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_CREATE_FLAG)
};

//! Error flags accumulated during the lifetime of a rendering context. Deferred errors can occur after a drawing
//! call returns. After a synchronous flush, query \ref BLContext::accumulated_error_flags() for errors recorded
//! during that batch and earlier work.
BL_DEFINE_ENUM(BLContextErrorFlags) {
  //! No flags.
  BL_CONTEXT_ERROR_NO_FLAGS = 0u,

  //! The rendering context recorded \ref BL_ERROR_INVALID_VALUE, usually due to an invalid argument.
  BL_CONTEXT_ERROR_FLAG_INVALID_VALUE = 0x00000001u,

  //! Intended for invalid-state errors. The raster backend currently accumulates \ref BL_ERROR_INVALID_STATE
  //! as \ref BL_CONTEXT_ERROR_FLAG_UNKNOWN_ERROR.
  BL_CONTEXT_ERROR_FLAG_INVALID_STATE = 0x00000002u,

  //! The rendering context has encountered invalid geometry.
  BL_CONTEXT_ERROR_FLAG_INVALID_GEOMETRY = 0x00000004u,

  //! The rendering context has encountered an invalid glyph.
  BL_CONTEXT_ERROR_FLAG_INVALID_GLYPH = 0x00000008u,

  //! The rendering context has encountered an uninitialized font.
  BL_CONTEXT_ERROR_FLAG_INVALID_FONT = 0x00000010u,

  //! The thread pool could not supply the requested number of threads.
  BL_CONTEXT_ERROR_FLAG_THREAD_POOL_EXHAUSTED = 0x20000000u,

  //! Out of memory condition.
  BL_CONTEXT_ERROR_FLAG_OUT_OF_MEMORY = 0x40000000u,

  //! An error without a dedicated flag in the raster backend's error accumulator.
  BL_CONTEXT_ERROR_FLAG_UNKNOWN_ERROR = 0x80000000u

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_ERROR_FLAG)
};

//! Specifies the behavior of \ref BLContext::swap_styles() operation.
BL_DEFINE_ENUM(BLContextStyleSwapMode) {
  //! Swap only fill and stroke styles without affecting fill and stroke alpha.
  BL_CONTEXT_STYLE_SWAP_MODE_STYLES = 0,

  //! Swap both fill and stroke styles and their alpha values.
  BL_CONTEXT_STYLE_SWAP_MODE_STYLES_WITH_ALPHA = 1,

  //! Maximum value of `BLContextStyleSwapMode`.
  BL_CONTEXT_STYLE_SWAP_MODE_MAX_VALUE = 1

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_STYLE_SWAP_MODE)
};

//! Specifies how style transformation matrix is combined with the rendering context transformation matrix, used by
//! \ref BLContext::set_style() function.
BL_DEFINE_ENUM(BLContextStyleTransformMode) {
  //! Combines the style transform with the context's user and meta transforms (default).
  //!
  //! This mode uses the same context transform as user geometry.
  BL_CONTEXT_STYLE_TRANSFORM_MODE_USER = 0,

  //! Combines the style transform with the context's meta transform only.
  BL_CONTEXT_STYLE_TRANSFORM_MODE_META = 1,

  //! Uses the style transform directly in target coordinates.
  BL_CONTEXT_STYLE_TRANSFORM_MODE_NONE = 2,

  //! Maximum value of `BLContextStyleTransformMode`.
  BL_CONTEXT_STYLE_TRANSFORM_MODE_MAX_VALUE = 2

  BL_FORCE_ENUM_UINT32(BL_CONTEXT_STYLE_TRANSFORM_MODE)
};

//! Clip mode.
BL_DEFINE_ENUM(BLClipMode) {
  //! Clipping to a rectangle that is aligned to the pixel grid.
  BL_CLIP_MODE_ALIGNED_RECT = 0,
  //! Clipping to a rectangle that is not aligned to the pixel grid.
  BL_CLIP_MODE_UNALIGNED_RECT = 1,
  //! Mask-based clipping to a non-rectangular area. This mode is currently unused.
  BL_CLIP_MODE_MASK = 2,

  //! Count of clip modes.
  BL_CLIP_MODE_COUNT = 3

  BL_FORCE_ENUM_UINT32(BL_CLIP_MODE)
};

//! Composition & blending operator.
BL_DEFINE_ENUM(BLCompOp) {
  //! Source-over [default].
  BL_COMP_OP_SRC_OVER = 0,
  //! Source-copy.
  BL_COMP_OP_SRC_COPY = 1,
  //! Source-in.
  BL_COMP_OP_SRC_IN = 2,
  //! Source-out.
  BL_COMP_OP_SRC_OUT = 3,
  //! Source-atop.
  BL_COMP_OP_SRC_ATOP = 4,
  //! Destination-over.
  BL_COMP_OP_DST_OVER = 5,
  //! Destination-copy [nop].
  BL_COMP_OP_DST_COPY = 6,
  //! Destination-in.
  BL_COMP_OP_DST_IN = 7,
  //! Destination-out.
  BL_COMP_OP_DST_OUT = 8,
  //! Destination-atop.
  BL_COMP_OP_DST_ATOP = 9,
  //! Xor.
  BL_COMP_OP_XOR = 10,
  //! Clear.
  BL_COMP_OP_CLEAR = 11,
  //! Plus.
  BL_COMP_OP_PLUS = 12,
  //! Minus.
  BL_COMP_OP_MINUS = 13,
  //! Modulate.
  BL_COMP_OP_MODULATE = 14,
  //! Multiply.
  BL_COMP_OP_MULTIPLY = 15,
  //! Screen.
  BL_COMP_OP_SCREEN = 16,
  //! Overlay.
  BL_COMP_OP_OVERLAY = 17,
  //! Darken.
  BL_COMP_OP_DARKEN = 18,
  //! Lighten.
  BL_COMP_OP_LIGHTEN = 19,
  //! Color dodge.
  BL_COMP_OP_COLOR_DODGE = 20,
  //! Color burn.
  BL_COMP_OP_COLOR_BURN = 21,
  //! Linear burn.
  BL_COMP_OP_LINEAR_BURN = 22,
  //! Linear light.
  BL_COMP_OP_LINEAR_LIGHT = 23,
  //! Pin light.
  BL_COMP_OP_PIN_LIGHT = 24,
  //! Hard-light.
  BL_COMP_OP_HARD_LIGHT = 25,
  //! Soft-light.
  BL_COMP_OP_SOFT_LIGHT = 26,
  //! Difference.
  BL_COMP_OP_DIFFERENCE = 27,
  //! Exclusion.
  BL_COMP_OP_EXCLUSION = 28,

  //! Maximum value of `BLCompOp`.
  BL_COMP_OP_MAX_VALUE = 28

  BL_FORCE_ENUM_UINT32(BL_COMP_OP)
};

//! Rendering quality.
BL_DEFINE_ENUM(BLRenderingQuality) {
  //! Render using anti-aliasing.
  BL_RENDERING_QUALITY_ANTIALIAS = 0,

  //! Maximum value of `BLRenderingQuality`.
  BL_RENDERING_QUALITY_MAX_VALUE = 0

  BL_FORCE_ENUM_UINT32(BL_RENDERING_QUALITY)
};

//! \}

//! \name BLContext - Structs
//! \{

//! Information that can be used to customize the rendering context.
struct BLContextCreateInfo {
  //! Create flags, see \ref BLContextCreateFlags.
  uint32_t flags;

  //! Requested total number of threads for asynchronous rendering, including the calling thread.
  //!
  //! Zero selects synchronous rendering, where drawing calls render immediately. One selects deferred rendering on
  //! the calling thread alone. Larger values request up to `thread_count - 1` additional workers from a thread pool.
  //! If no workers can be acquired, the calling thread executes the deferred work unless
  //! \ref BL_CONTEXT_CREATE_FLAG_FALLBACK_TO_SYNC selects synchronous rendering.
  //!
  //! Query \ref BLContext::thread_count() for the actual thread count and rendering mode.
  uint32_t thread_count;

  //! Mask of \ref BLRuntimeCpuFeatures used to restrict the detected CPU features of an isolated x86 JIT runtime.
  //! Requires \ref BL_CONTEXT_CREATE_FLAG_OVERRIDE_CPU_FEATURES and \ref BL_CONTEXT_CREATE_FLAG_ISOLATED_JIT_RUNTIME.
  uint32_t cpu_features;

  //! Command count at which the asynchronous renderer flushes a batch as the queue fills.
  //!
  //! The renderer rounds this value up to a multiple of the internal command queue capacity. Zero selects the
  //! default of 10,240 commands.
  uint32_t command_queue_limit;

  //! Maximum number of saved states.
  //!
  //! Zero selects the current default limit of 4,096 saved states. A nonzero value can raise or lower the limit.
  uint32_t saved_state_limit;

  //! Pixel origin.
  //!
  //! Pixel origin is an offset in pixel units that can be used as an origin for fetchers and effects that use a pixel
  //! X/Y coordinate in the calculation. One example of using pixel origin is dithering, where it's used to shift the
  //! dithering matrix.
  BLPointI pixel_origin;

  //! Reserved for future use, must be zero.
  uint32_t reserved[1];

#ifdef __cplusplus
  BL_INLINE_NODEBUG void reset() noexcept { *this = BLContextCreateInfo{}; }
#endif
};

//! A 128-bit token used to match a saved rendering state during restoration.
//!
//! Cookies can be used with \ref BLContext::save() and \ref BLContext::restore() operations.
struct BLContextCookie {
  uint64_t data[2];

#ifdef __cplusplus
  [[nodiscard]] BL_INLINE_NODEBUG bool operator==(const BLContextCookie& other) const noexcept { return  equals(other); }
  [[nodiscard]] BL_INLINE_NODEBUG bool operator!=(const BLContextCookie& other) const noexcept { return !equals(other); }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_empty() const noexcept {
    return data[0] == 0 && data[1] == 0;
  }

  BL_INLINE_NODEBUG void reset() noexcept { reset(0, 0); }
  BL_INLINE_NODEBUG void reset(const BLContextCookie& other) noexcept { reset(other.data[0], other.data[1]); }

  BL_INLINE_NODEBUG void reset(uint64_t data0_init, uint64_t data1_init) noexcept {
    data[0] = data0_init;
    data[1] = data1_init;
  }

  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLContextCookie& other) const noexcept {
    return bl::Internal::bool_and(
      bl_equals(data[0], other.data[0]),
      bl_equals(data[1], other.data[1])
    );
  }

  #endif
};

//! Rendering context hints.
struct BLContextHints {
  union {
    struct {
      uint8_t rendering_quality;
      uint8_t gradient_quality;
      uint8_t pattern_quality;
    };

    uint8_t hints[BL_CONTEXT_HINT_MAX_VALUE + 1];
  };

#ifdef __cplusplus
  BL_INLINE_NODEBUG void reset() noexcept { *this = BLContextHints{}; }
#endif
};

//! \}

//! \}

//! \addtogroup bl_c_api
//! \{

//! \name BLContext - C API
//! \{

//! Rendering context [C API].
struct BLContextCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT_VIRT(BLContext, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_CONTEXT,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

//! \cond INTERNAL
//! Rendering context state.
//!
//! The context implementation owns this state. The C++ API reads it directly for efficient state queries.
struct BLContextState {
  //! Borrowed pointer to the attached target image, or null if the context is unattached.
  BLImageCore* target_image;
  //! Current size of the target in abstract units, pixels if rendering to \ref BLImage.
  BLSize target_size;

  //! Current rendering context hints.
  BLContextHints hints;
  //! Current composition operator.
  uint8_t comp_op;
  //! Current fill rule.
  uint8_t fill_rule;
  //! Current type of a style object of fill and stroke operations indexed by \ref BLContextStyleSlot.
  uint8_t style_type[2];
  //! Count of saved states in the context.
  uint32_t saved_state_count;

  //! Current global alpha value [0, 1].
  double global_alpha;
  //! Current fill or stroke alpha indexed by style slot, see \ref BLContextStyleSlot.
  double style_alpha[2];

  //! Current stroke options.
  BLStrokeOptionsCore stroke_options;
  //! Current approximation options.
  BLApproximationOptions approximation_options;

  //! Current meta transformation matrix.
  BLMatrix2D meta_transform;
  //! Current user transformation matrix.
  BLMatrix2D user_transform;
  //! Product of the user and meta transforms in that order, or the zero matrix for the unattached context.
  BLMatrix2D final_transform;
};

//! Rendering context [C API Impl].
struct BLContextImpl {
  //! Type of the rendering context, see \ref BLContextType.
  uint32_t context_type;
};

//! Rendering context [Virtual Function Table].
struct BLContextVirt BL_INHERITS_FROM(BLObjectVirt) {
  BL_DEFINE_VIRT_BASE

  // Interface - Most Used Functions
  // -------------------------------

  // NOTE 1: These functions are called directly by the BLContext C++ API (the dispatch is inlined). So in general
  // on x86 targets the compiler will generate something like `call [base + offset]` instruction to perform the call.
  // We want to have the most used functions first as these would use 8-bit offset instead of 32-bit offset. We have
  // space for 12 functions as 8-bit offset is signed (from -128 to 127) and the BLObjectVirt already uses 3 functions.
  //
  // NOTE 2: On non-X86 platforms such as AArch64 we don't have to worry about offsets as the ISA usually requires to
  // load the address into a register before invoking a function call, so there is nothing to optimize.

  BLResult (BL_CDECL* apply_transform_op          )(BLContextCore* self, BLTransformOp op_type, const void* op_data) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_rect_i                 )(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_rect_i_rgba32          )(BLContextCore* self, const BLRectI* rect, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_rect_i_ext             )(BLContextCore* self, const BLRectI* rect, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_rect_d                 )(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_rect_d_rgba32          )(BLContextCore* self, const BLRect* rect, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_rect_d_ext             )(BLContextCore* self, const BLRect* rect, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_path_d                 )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_path_d_rgba32          )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_path_d_ext             )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* blit_image_i                )(BLContextCore* self, const BLPointI* origin, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* blit_scaled_image_i         )(BLContextCore* self, const BLRectI* rect, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;

  // Interface
  // ---------

  BLResult (BL_CDECL* flush                       )(BLContextCore* self, BLContextFlushFlags flags) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* save                        )(BLContextCore* self, BLContextCookie* cookie) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* restore                     )(BLContextCore* self, const BLContextCookie* cookie) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* user_to_meta                )(BLContextCore* self) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* set_hint                    )(BLContextCore* self, BLContextHint hint_type, uint32_t value) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_hints                   )(BLContextCore* self, const BLContextHints* hints) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_flatten_tolerance       )(BLContextCore* self, float tolerance) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* get_style                   )(const BLContextCore* self, BLContextStyleSlot slot, bool transformed, BLVarCore* style_out) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_style                   )(BLContextCore* self, BLContextStyleSlot slot, const BLObjectCore* style, BLContextStyleTransformMode transform_mode) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_style_rgba              )(BLContextCore* self, BLContextStyleSlot slot, const BLRgba* rgba) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_style_rgba32            )(BLContextCore* self, BLContextStyleSlot slot, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_style_rgba64            )(BLContextCore* self, BLContextStyleSlot slot, uint64_t rgba64) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* disable_style               )(BLContextCore* self, BLContextStyleSlot slot) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_style_alpha             )(BLContextCore* self, BLContextStyleSlot slot, double alpha) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* swap_styles                 )(BLContextCore* self, BLContextStyleSwapMode mode) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* set_global_alpha            )(BLContextCore* self, double alpha) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_comp_op                 )(BLContextCore* self, BLCompOp comp_op) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* set_fill_rule               )(BLContextCore* self, BLFillRule fill_rule) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_width            )(BLContextCore* self, float width) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_miter_limit      )(BLContextCore* self, float miter_limit) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_cap              )(BLContextCore* self, BLStrokeCapPosition position, BLStrokeCap stroke_cap) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_caps             )(BLContextCore* self, BLStrokeCap stroke_cap) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_join             )(BLContextCore* self, BLStrokeJoin stroke_join) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_dash_offset      )(BLContextCore* self, float dash_offset) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_dash_array_object)(BLContextCore* self, const BLArrayCore* dash_array) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_dash_array_data  )(BLContextCore* self, const float* data, size_t size) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* reset_stroke_dash_array     )(BLContextCore* self) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_transform_order  )(BLContextCore* self, BLStrokeTransformOrder transform_order) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* set_stroke_options          )(BLContextCore* self, const BLStrokeOptionsCore* options) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* clip_to_rect_i              )(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* clip_to_rect_d              )(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* restore_clipping            )(BLContextCore* self) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* clear_all                   )(BLContextCore* self) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* clear_rect_i                )(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* clear_rect_d                )(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_all                    )(BLContextCore* self) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_all_rgba32             )(BLContextCore* self, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_all_ext                )(BLContextCore* self, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_geometry               )(BLContextCore* self, BLGeometryType type, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_geometry_rgba32        )(BLContextCore* self, BLGeometryType type, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_geometry_ext           )(BLContextCore* self, BLGeometryType type, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_text_op_i              )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_text_op_i_rgba32       )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_text_op_i_ext          )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_text_op_d              )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_text_op_d_rgba32       )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_text_op_d_ext          )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_mask_i                 )(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_mask_i_rgba32          )(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_mask_i_ext             )(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* fill_mask_d                 )(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_mask_d_Rgba32          )(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* fill_mask_d_ext             )(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* stroke_path_d               )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_path_d_rgba32        )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_path_d_ext           )(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* stroke_geometry             )(BLContextCore* self, BLGeometryType type, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_geometry_rgba32      )(BLContextCore* self, BLGeometryType type, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_geometry_ext         )(BLContextCore* self, BLGeometryType type, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* stroke_text_op_i            )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_text_op_i_rgba32     )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_text_op_i_ext        )(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* stroke_text_op_d            )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_text_op_d_rgba32     )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* stroke_text_op_d_ext        )(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, BLContextRenderTextOp op, const void* data, const BLObjectCore* style) BL_NOEXCEPT_C;

  BLResult (BL_CDECL* blit_image_d                )(BLContextCore* self, const BLPoint* origin, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
  BLResult (BL_CDECL* blit_scaled_image_d         )(BLContextCore* self, const BLRect* rect, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
};
//! \endcond

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_context_init(BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_init_move(BLContextCore* self, BLContextCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_init_weak(BLContextCore* self, const BLContextCore* other) BL_NOEXCEPT_C;

//! Initializes a context and attaches it to `image`. If attachment fails, `self` is initialized and unattached.
BL_API BLResult BL_CDECL bl_context_init_as(BLContextCore* self, BLImageCore* image, const BLContextCreateInfo* cci) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_destroy(BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_reset(BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_assign_move(BLContextCore* self, BLContextCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_assign_weak(BLContextCore* self, const BLContextCore* other) BL_NOEXCEPT_C;

BL_API BLContextType BL_CDECL bl_context_get_type(const BLContextCore* self) BL_NOEXCEPT_C BL_PURE;
BL_API BLResult BL_CDECL bl_context_get_target_size(const BLContextCore* self, BLSize* target_size_out) BL_NOEXCEPT_C;

//! Returns a borrowed pointer to the target image held by the context, or null if the context is unattached.
//! The pointer is valid while the context implementation remains attached.
BL_API BLImageCore* BL_CDECL bl_context_get_target_image(const BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_begin(BLContextCore* self, BLImageCore* image, const BLContextCreateInfo* cci) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_end(BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_flush(BLContextCore* self, BLContextFlushFlags flags) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_save(BLContextCore* self, BLContextCookie* cookie) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_restore(BLContextCore* self, const BLContextCookie* cookie) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_get_meta_transform(const BLContextCore* self, BLMatrix2D* transform_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_get_user_transform(const BLContextCore* self, BLMatrix2D* transform_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_get_final_transform(const BLContextCore* self, BLMatrix2D* transform_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_user_to_meta(BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_apply_transform_op(BLContextCore* self, BLTransformOp op_type, const void* op_data) BL_NOEXCEPT_C;

BL_API uint32_t BL_CDECL bl_context_get_hint(const BLContextCore* self, BLContextHint hint_type) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_hint(BLContextCore* self, BLContextHint hint_type, uint32_t value) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_get_hints(const BLContextCore* self, BLContextHints* hints_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_hints(BLContextCore* self, const BLContextHints* hints) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_set_flatten_tolerance(BLContextCore* self, float tolerance) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_get_fill_style(const BLContextCore* self, BLVarCore* style_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_get_transformed_fill_style(const BLContextCore* self, BLVarCore* style_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_style(BLContextCore* self, const BLUnknown* style) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_style_with_mode(BLContextCore* self, const BLUnknown* style, BLContextStyleTransformMode transform_mode) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_style_rgba(BLContextCore* self, const BLRgba* rgba) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_style_rgba32(BLContextCore* self, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_style_rgba64(BLContextCore* self, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_disable_fill_style(BLContextCore* self) BL_NOEXCEPT_C;
BL_API double BL_CDECL bl_context_get_fill_alpha(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_alpha(BLContextCore* self, double alpha) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_get_stroke_style(const BLContextCore* self, BLVarCore* style_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_get_transformed_stroke_style(const BLContextCore* self, BLVarCore* style_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_style(BLContextCore* self, const BLUnknown* style) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_style_with_mode(BLContextCore* self, const BLUnknown* style, BLContextStyleTransformMode transform_mode) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_style_rgba(BLContextCore* self, const BLRgba* rgba) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_style_rgba32(BLContextCore* self, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_style_rgba64(BLContextCore* self, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_disable_stroke_style(BLContextCore* self) BL_NOEXCEPT_C;
BL_API double BL_CDECL bl_context_get_stroke_alpha(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_alpha(BLContextCore* self, double alpha) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_swap_styles(BLContextCore* self, BLContextStyleSwapMode mode) BL_NOEXCEPT_C;

BL_API double BL_CDECL bl_context_get_global_alpha(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_global_alpha(BLContextCore* self, double alpha) BL_NOEXCEPT_C;

BL_API BLCompOp BL_CDECL bl_context_get_comp_op(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_comp_op(BLContextCore* self, BLCompOp comp_op) BL_NOEXCEPT_C;

BL_API BLFillRule BL_CDECL bl_context_get_fill_rule(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_fill_rule(BLContextCore* self, BLFillRule fill_rule) BL_NOEXCEPT_C;

BL_API float BL_CDECL bl_context_get_stroke_width(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_width(BLContextCore* self, float width) BL_NOEXCEPT_C;

BL_API float BL_CDECL bl_context_get_stroke_miter_limit(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_miter_limit(BLContextCore* self, float miter_limit) BL_NOEXCEPT_C;

BL_API BLStrokeCap BL_CDECL bl_context_get_stroke_cap(const BLContextCore* self, BLStrokeCapPosition position) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_cap(BLContextCore* self, BLStrokeCapPosition position, BLStrokeCap stroke_cap) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_caps(BLContextCore* self, BLStrokeCap stroke_cap) BL_NOEXCEPT_C;

BL_API BLStrokeJoin BL_CDECL bl_context_get_stroke_join(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_join(BLContextCore* self, BLStrokeJoin stroke_join) BL_NOEXCEPT_C;

BL_API BLStrokeTransformOrder BL_CDECL bl_context_get_stroke_transform_order(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_transform_order(BLContextCore* self, BLStrokeTransformOrder transform_order) BL_NOEXCEPT_C;

BL_API float BL_CDECL bl_context_get_stroke_dash_offset(const BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_dash_offset(BLContextCore* self, float dash_offset) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_get_stroke_dash_array(const BLContextCore* self, BLArrayCore* dash_array_out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_dash_array_object(BLContextCore* self, const BLArrayCore* dash_array) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_dash_array_data(BLContextCore* self, const float* data, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_reset_stroke_dash_array(BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_get_stroke_options(const BLContextCore* self, BLStrokeOptionsCore* options) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_set_stroke_options(BLContextCore* self, const BLStrokeOptionsCore* options) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_clip_to_rect_i(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_clip_to_rect_d(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_restore_clipping(BLContextCore* self) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_clear_all(BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_clear_rect_i(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_clear_rect_d(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_all(BLContextCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_all_rgba32(BLContextCore* self, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_all_rgba64(BLContextCore* self, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_all_ext(BLContextCore* self, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_rect_i(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_i_rgba32(BLContextCore* self, const BLRectI* rect, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_i_rgba64(BLContextCore* self, const BLRectI* rect, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_i_ext(BLContextCore* self, const BLRectI* rect, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_rect_d(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_d_rgba32(BLContextCore* self, const BLRect* rect, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_d_rgba64(BLContextCore* self, const BLRect* rect, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_rect_d_ext(BLContextCore* self, const BLRect* rect, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_path_d(BLContextCore* self, const BLPoint* origin, const BLPathCore* path) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_path_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_path_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_path_d_ext(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_geometry(BLContextCore* self, BLGeometryType type, const void* data) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_geometry_rgba32(BLContextCore* self, BLGeometryType type, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_geometry_rgba64(BLContextCore* self, BLGeometryType type, const void* data, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_geometry_ext(BLContextCore* self, BLGeometryType type, const void* data, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf8_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf8_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf8_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf16_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf16_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf16_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf32_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_utf32_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_utf32_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_glyph_run_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_glyph_run_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_glyph_run_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_mask_i(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_i_ext(BLContextCore* self, const BLPointI* origin, const BLImageCore* mask, const BLRectI* mask_area, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_fill_mask_d(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_fill_mask_d_ext(BLContextCore* self, const BLPoint* origin, const BLImageCore* mask, const BLRectI* mask_area, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_rect_i(BLContextCore* self, const BLRectI* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_i_rgba32(BLContextCore* self, const BLRectI* rect, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_i_rgba64(BLContextCore* self, const BLRectI* rect, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_i_ext(BLContextCore* self, const BLRectI* rect, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_rect_d(BLContextCore* self, const BLRect* rect) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_d_rgba32(BLContextCore* self, const BLRect* rect, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_d_rgba64(BLContextCore* self, const BLRect* rect, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_rect_d_ext(BLContextCore* self, const BLRect* rect, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_path_d(BLContextCore* self, const BLPoint* origin, const BLPathCore* path) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_path_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_path_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_path_d_ext(BLContextCore* self, const BLPoint* origin, const BLPathCore* path, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_geometry(BLContextCore* self, BLGeometryType type, const void* data) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_geometry_rgba32(BLContextCore* self, BLGeometryType type, const void* data, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_geometry_rgba64(BLContextCore* self, BLGeometryType type, const void* data, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_geometry_ext(BLContextCore* self, BLGeometryType type, const void* data, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const char* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf8_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const char* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint16_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf16_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint16_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const uint32_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_utf32_text_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const uint32_t* text, size_t size, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_i(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_i_rgba32(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_i_rgba64(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_i_ext(BLContextCore* self, const BLPointI* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_d(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_d_rgba32(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint32_t rgba32) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_d_rgba64(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, uint64_t rgba64) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_stroke_glyph_run_d_ext(BLContextCore* self, const BLPoint* origin, const BLFontCore* font, const BLGlyphRun* glyph_run, const BLUnknown* style) BL_NOEXCEPT_C;

BL_API BLResult BL_CDECL bl_context_blit_image_i(BLContextCore* self, const BLPointI* origin, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_blit_image_d(BLContextCore* self, const BLPoint* origin, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_blit_scaled_image_i(BLContextCore* self, const BLRectI* rect, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_context_blit_scaled_image_d(BLContextCore* self, const BLRect* rect, const BLImageCore* img, const BLRectI* img_area) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_rendering
//! \{

#ifdef __cplusplus

//! \cond INTERNAL

namespace bl::Internal {

static BL_INLINE BLVarCore make_inline_style(const BLRgba32& rgba32) noexcept {
  BLVarCore style;
  ObjectLayer::init_sso_with_value(&style, BL_OBJECT_TYPE_RGBA32, rgba32.value);
  return style;
}

static BL_INLINE BLVarCore make_inline_style(const BLRgba64& rgba64) noexcept {
  BLVarCore style;
  ObjectLayer::init_sso_with_value(&style, BL_OBJECT_TYPE_RGBA64, rgba64.value);
  return style;
}

static BL_INLINE BLVarCore make_inline_style(const BLRgba& rgba) noexcept {
  BLVarCore style;
  ObjectLayer::init_sso_with_value(&style, BL_OBJECT_TYPE_RGBA, rgba);
  return style;
}

template<typename StyleT> struct ForwardedStyleOf { typedef const StyleT& Type; };
template<> struct ForwardedStyleOf<BLRgba> { typedef BLVarCore Type; };
template<> struct ForwardedStyleOf<BLRgba32> { typedef BLVarCore Type; };
template<> struct ForwardedStyleOf<BLRgba64> { typedef BLVarCore Type; };

static BL_INLINE_NODEBUG BLVarCore forward_style(const BLRgba& rgba) { return make_inline_style(rgba); }
static BL_INLINE_NODEBUG BLVarCore forward_style(const BLRgba32& rgba) { return make_inline_style(rgba); }
static BL_INLINE_NODEBUG BLVarCore forward_style(const BLRgba64& rgba) { return make_inline_style(rgba); }

static BL_INLINE_NODEBUG const BLVarCore& forward_style(const BLVarCore& var) { return var; }
static BL_INLINE_NODEBUG const BLPatternCore& forward_style(const BLPatternCore& pattern) { return pattern; }
static BL_INLINE_NODEBUG const BLGradientCore& forward_style(const BLGradientCore& gradient) { return gradient; }

static BL_INLINE_NODEBUG const BLVar& forward_style(const BLVar& var) { return var; }
static BL_INLINE_NODEBUG const BLPattern& forward_style(const BLPattern& pattern) { return pattern; }
static BL_INLINE_NODEBUG const BLGradient& forward_style(const BLGradient& gradient) { return gradient; }

} // {bl::Internal}

//! \endcond

//! \name BLContext - C++ API
//! \{

//! Rendering context [C++ API].
class BLContext /* final */ : public BLContextCore {
public:
  //! \cond INTERNAL

  static constexpr uint8_t kDefaultMetaFlags = BLObjectDetail::kMetaFlagD;

  BL_INLINE_NODEBUG const BLContextState* _state() const noexcept {
    return static_cast<const BLContextState*>(_d.dyn.extra_ptr);
  }

  // Optimize the virtual call dispatch (only clang currently understands this optimization).
#if defined(__clang__)
  #define BL_CONTEXT_CALL_RETURN(fn, ...)                                                   \
    BLContextImpl* impl = static_cast<BLContextImpl*>(_d.dyn.impl.ptr);                     \
    const BLContextVirt* virt = static_cast<const BLContextVirt*>(_d.dyn.data_or_virt.ptr); \
                                                                                            \
    BLResult result = virt->fn(__VA_ARGS__);                                                \
                                                                                            \
    BL_ASSUME(impl == static_cast<BLContextImpl*>(_d.dyn.impl.ptr));                        \
    BL_ASSUME(virt == static_cast<const BLContextVirt*>(_d.dyn.data_or_virt.ptr));          \
                                                                                            \
    return result
#else
  #define BL_CONTEXT_CALL_RETURN(fn, ...) return _virt()->fn(__VA_ARGS__)
#endif
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  //! Creates an unattached rendering context.
  //!
  //! Call \ref begin() to attach a target. Before attachment, queries such as \ref context_type() and
  //! \ref target_image() are valid. Drawing and operations that change rendering state require a target and return
  //! \ref BL_ERROR_INVALID_STATE while the context is unattached.
  BL_INLINE_NODEBUG BLContext() noexcept {
    bl_context_init(this);

    // Assume that a default constructed BLContext has the required flags set/unset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);
  }

  //! Move constructor.
  //!
  //! Moves the `other` rendering context into this one and resets the `other` rendering context to
  //! a default-constructed state. This is an efficient way of "moving" the rendering context as it doesn't touch its
  //! internal reference count, which is atomic, because moving is internally implemented as a trivial memory copy.
  BL_INLINE_NODEBUG BLContext(BLContext&& other) noexcept {
    bl_context_init_move(this, &other);
  }

  //! Copy constructor.
  //!
  //! Creates a weak copy of `other` by increasing its internal reference count. Both handles refer to the same
  //! implementation and share changes to its rendering state.
  //!
  //! For example, a copy can keep a shared rendering context alive through a global reference. Access to the
  //! shared implementation must be serialized across threads.
  BL_INLINE_NODEBUG BLContext(const BLContext& other) noexcept {
    bl_context_init_weak(this, &other);
  }

  //! Creates a new rendering context for rendering to the image `target`.
  //!
  //! This is a simplified constructor that can be used to create a rendering context without any additional parameters,
  //! which means that the rendering context will use a single-threaded synchronous rendering.
  //!
  //! If attachment fails, the context remains in its default unattached state. Check \ref is_valid() or use the
  //! bool conversion to test whether attachment succeeded. Use \ref begin() to get the `BLResult` directly.
  BL_INLINE_NODEBUG explicit BLContext(BLImageCore& target) noexcept {
    bl_context_init_as(this, &target, nullptr);
  }

  //! Creates a new rendering context for rendering to the image `target`.
  //!
  //! This is an advanced constructor that can be used to create a rendering context with additional parameters. These
  //! parameters can be used to specify the number of threads to be used during rendering and to select other features.
  //!
  //! If attachment fails, the context remains in its default unattached state. Check \ref is_valid() or use the
  //! bool conversion to test whether attachment succeeded. Use \ref begin() to get the `BLResult` directly.
  BL_INLINE_NODEBUG BLContext(BLImageCore& target, const BLContextCreateInfo& create_info) noexcept {
    bl_context_init_as(this, &target, &create_info);
  }

  //! \overload
  BL_INLINE_NODEBUG BLContext(BLImageCore& target, const BLContextCreateInfo* create_info) noexcept {
    bl_context_init_as(this, &target, create_info);
  }

  //! Releases this reference to the rendering context.
  //!
  //! Releasing the last reference waits for pending render commands and detaches the target. Copies share the
  //! implementation and keep the target attached until the last reference is released.
  BL_INLINE_NODEBUG ~BLContext() noexcept {
    if (bl::ObjectLayer::requires_destroy(this)) {
      bl_context_destroy(this);
    }
  }

  //! \}

  //! \name Overloaded Operators
  //! \{

  //! Returns true if the rendering context is initialized (has target attached).
  //!
  //! Provided for users that want to use bool idiom in C++ to check for the status of the object.
  //!
  //! ```
  //! BLContext ctx(some_image);
  //! if (ctx) {
  //!   // Rendering context is initialized.
  //! }
  //! ```
  BL_INLINE_NODEBUG explicit operator bool() const noexcept { return is_valid(); }

  //! Implements a copy-assignment operator.
  //!
  //! Copying a rendering context creates a weak-copy only, which means that all copied instances share the same
  //! underlying rendering context. The rendering context internally uses atomic reference counting to manage its
  //! lifetime.
  BL_INLINE_NODEBUG BLContext& operator=(const BLContext& other) noexcept { bl_context_assign_weak(this, &other); return *this; }

  //! Implements a move-assignment operator.
  //!
  //! Moves the rendering context of `other` to this rendering context and makes the `other` rendering context
  //! default constructed (which uses an internal "null" implementation that renders to nothing).
  BL_INLINE_NODEBUG BLContext& operator=(BLContext&& other) noexcept { bl_context_assign_move(this, &other); return *this; }

  //! Returns whether this and `other` point to the same rendering context.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator==(const BLContext& other) const noexcept { return equals(other); }

  //! Returns whether this and `other` are different rendering contexts.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool operator!=(const BLContext& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Target Information
  //! \{

  //! Returns the target size in abstract units (pixels in case of \ref BLImage).
  [[nodiscard]]
  BL_INLINE_NODEBUG BLSize target_size() const noexcept { return _state()->target_size; }

  //! Returns the target width in abstract units (pixels in case of \ref BLImage).
  [[nodiscard]]
  BL_INLINE_NODEBUG double target_width() const noexcept { return _state()->target_size.w; }

  //! Returns the target height in abstract units (pixels in case of \ref BLImage).
  [[nodiscard]]
  BL_INLINE_NODEBUG double target_height() const noexcept { return _state()->target_size.h; }

  //! Returns a borrowed pointer to the target image, or null if the context is unattached.
  //!
  //! The pointer refers to an image handle stored in the context implementation and is valid only while that
  //! implementation remains attached. The handle refers to the same pixels as the target supplied to the
  //! constructor or \ref begin() at attachment time. The context holds a writer reference so the pixels survive
  //! even if the caller releases the original image handle during rendering.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLImage* target_image() const noexcept {
    return static_cast<BLImage*>(_state()->target_image);
  }

  //! \}

  //! \name Context Lifetime and Others
  //! \{

  //! Returns the type of this context, see \ref BLContextType.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLContextType context_type() const noexcept {
    return BLContextType(_impl()->context_type);
  }

  //! Returns whether the rendering context has an attached target.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool is_valid() const noexcept {
    return context_type() != BL_CONTEXT_TYPE_NONE;
  }

  //! Returns whether this and `other` point to the same rendering context.
  [[nodiscard]]
  BL_INLINE_NODEBUG bool equals(const BLContext& other) const noexcept {
    return this->_d.dyn.impl.ptr == other._d.dyn.impl.ptr;
  }

  //! Releases this reference and resets the object to its default-constructed state.
  //!
  //! Like \ref end(), this waits for pending render commands and detaches the target on final release.
  BL_INLINE_NODEBUG BLResult reset() noexcept {
    BLResult result = bl_context_reset(this);

    // Assume that reset always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume that a default constructed BLContext has the required flags set/unset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);

    return result;
  }

  //! Assigns the `other` rendering context to this rendering context.
  //!
  //! This is the same as using C++ copy-assignment operator, see \ref operator=().
  BL_INLINE_NODEBUG BLResult assign(const BLContext& other) noexcept {
    return bl_context_assign_weak(this, &other);
  }

  //! Moves `other` into this context and resets `other` to its default unattached state.
  //!
  //! This is the same as using C++ move-assignment operator, see \ref operator=().
  BL_INLINE_NODEBUG BLResult assign(BLContext&& other) noexcept {
    return bl_context_assign_move(this, &other);
  }

  //! Begins rendering to the given `image`.
  //!
  //! This is a simplified `begin()` function that can be used to create a rendering context without any additional
  //! parameters, which means that the rendering context will use a single-threaded synchronous rendering.
  //!
  //! The caller must give this context exclusive access to the target pixel buffer while rendering.
  BL_INLINE_NODEBUG BLResult begin(BLImageCore& image) noexcept {
    return bl_context_begin(this, &image, nullptr);
  }

  //! Begins rendering to the given `image`.
  //!
  //! This is an advanced `begin()` function that can be used to create a rendering context with additional parameters.
  //! These parameters can be used to specify the number of threads to be used during rendering and to select other
  //! features.
  //!
  //! For an immutable `image`, an asynchronous context replaces it with a mutable target and queues a copy from the
  //! original. The copy reads the source pixels when the batch runs. The image's reference count determines its
  //! mutability independently of any contexts already attached to it.
  //!
  //! The caller must give this context exclusive access to the target pixel buffer while rendering.
  //! Call `flush(BL_CONTEXT_FLUSH_SYNC)` or release the last context reference before reading the target pixels.
  //! Flush synchronously before using the target as a source image in that context.
  BL_INLINE_NODEBUG BLResult begin(BLImageCore& image, const BLContextCreateInfo& create_info) noexcept {
    return bl_context_begin(this, &image, &create_info);
  }

  //! \overload
  BL_INLINE_NODEBUG BLResult begin(BLImageCore& image, const BLContextCreateInfo* create_info) noexcept {
    return bl_context_begin(this, &image, create_info);
  }

  //! Releases this reference and resets the object to its default-constructed state.
  //!
  //! Releasing the last reference waits for pending render commands and detaches the target. If a copy of the
  //! context remains, call `flush(BL_CONTEXT_FLUSH_SYNC)` to complete pending commands before reading the pixels.
  BL_INLINE_NODEBUG BLResult end() noexcept {
    BLResult result = bl_context_end(this);

    // Assume that end always succeeds.
    BL_ASSUME(result == BL_SUCCESS);
    // Assume that a default constructed BLContext has the required flags set/unset.
    BL_ASSUME(_d._sso_data[BLObjectDetail::kMetaByteIndex] == kDefaultMetaFlags);

    return result;
  }

  //! Executes pending commands and waits for completion when `flags` includes \ref BL_CONTEXT_FLUSH_SYNC.
  //!
  //! \ref BL_CONTEXT_FLUSH_NO_FLAGS leaves pending commands queued. Drawing calls on a synchronous context
  //! complete immediately, so that context has no pending commands to flush.
  BL_INLINE_NODEBUG BLResult flush(BLContextFlushFlags flags) noexcept {
    BL_CONTEXT_CALL_RETURN(flush, this, flags);
  }

  //! \}

  //! \name Properties
  //! \{

  BL_DEFINE_OBJECT_PROPERTY_API

  //! Returns the actual number of threads used for asynchronous rendering, including the calling thread.
  //!
  //! Zero indicates synchronous rendering. One indicates deferred rendering on the calling thread alone, and
  //! two indicates deferred rendering on the calling thread and one additional worker.
  [[nodiscard]]
  BL_INLINE_NODEBUG uint32_t thread_count() const noexcept {
    static const char property_name[] = "thread_count";

    uint32_t value;
    bl_object_get_property_uint32(this, property_name, sizeof(property_name) - 1u, &value);
    return value;
  }

  //! Queries accumulated errors as flags, see \ref BLContextErrorFlags.
  //!
  //! Flags include errors recorded throughout the context's lifetime. Use a synchronous \ref flush() before
  //! querying to include errors from all commands submitted so far.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLContextErrorFlags accumulated_error_flags() const noexcept {
    static const char property_name[] = "accumulated_error_flags";

    uint32_t value;
    bl_object_get_property_uint32(this, property_name, sizeof(property_name) - 1u, &value);
    return BLContextErrorFlags(value);
  }

  //! \}

  //! \name State Management
  //! \{

  //! Returns the number of saved states in the context (0 means no saved states).
  //!
  //! A successful \ref save() increments the count by one. A successful \ref restore() decreases it by the
  //! number of states removed. A failed operation leaves the count unchanged.
  [[nodiscard]]
  BL_INLINE_NODEBUG uint32_t saved_state_count() const noexcept {
    return _state()->saved_state_count;
  }

  //! Saves the current rendering context state.
  //!
  //! Blend2D uses optimizations that make \ref save() a cheap operation. Only core values are actually saved in
  //! \ref save(), others will only be saved if they are modified. This means that consecutive calls to \ref save()
  //! and \ref restore() do almost nothing.
  BL_INLINE_NODEBUG BLResult save() noexcept {
    BL_CONTEXT_CALL_RETURN(save, this, nullptr);
  }

  //! Saves the current rendering context state and creates a restoration `cookie`.
  //!
  //! Use the matching `cookie` to restore this state directly. This lets a caller guard its saved state when it
  //! passes the rendering context to other code. Restoring to an older cookie also removes this state.
  BL_INLINE_NODEBUG BLResult save(BLContextCookie& cookie) noexcept {
    BL_CONTEXT_CALL_RETURN(save, this, &cookie);
  }

  //! Restores the top saved context state if it was saved without a cookie.
  //!
  //! Possible return conditions:
  //!
  //!   - \ref BL_SUCCESS - State was restored successfully.
  //!   - \ref BL_ERROR_NO_STATES_TO_RESTORE - There are no saved states to restore.
  //!   - \ref BL_ERROR_NO_MATCHING_COOKIE - The top state was saved with a cookie. Pass that cookie to restore it.
  //!   - \ref BL_ERROR_INVALID_STATE - The context is unattached.
  BL_INLINE_NODEBUG BLResult restore() noexcept {
    BL_CONTEXT_CALL_RETURN(restore, this, nullptr);
  }

  //! Restores the saved state that matches `cookie`.
  //!
  //! Removes the matching state and all newer states from the stack, including any saved with other cookies.
  //!
  //! Possible return conditions:
  //!
  //!   - \ref BL_SUCCESS - Matching state was restored successfully.
  //!   - \ref BL_ERROR_NO_STATES_TO_RESTORE - There are no saved states to restore.
  //!   - \ref BL_ERROR_NO_MATCHING_COOKIE - The cookie did not match any saved state.
  //!   - \ref BL_ERROR_INVALID_STATE - The context is unattached.
  BL_INLINE_NODEBUG BLResult restore(const BLContextCookie& cookie) noexcept {
    BL_CONTEXT_CALL_RETURN(restore, this, &cookie);
  }

  //! \}

  //! \cond INTERNAL
  //! \name Transformations (Internal)
  //! \{

  //! Applies a matrix operation to the current transformation matrix (internal).
  BL_INLINE_NODEBUG BLResult _apply_transform_op(BLTransformOp op_type, const void* op_data) noexcept {
    BL_CONTEXT_CALL_RETURN(apply_transform_op, this, op_type, op_data);
  }

  //! Applies a matrix operation to the current transformation matrix (internal).
  template<typename... Args>
  BL_INLINE_NODEBUG BLResult _apply_transform_op_v(BLTransformOp op_type, Args&&... args) noexcept {
    double op_data[] = { double(args)... };
    BL_CONTEXT_CALL_RETURN(apply_transform_op, this, op_type, op_data);
  }

  //! \}
  //! \endcond

  //! \name Transformations
  //! \{

  //! Returns the meta transformation matrix.
  //!
  //! The meta transform is the base matrix applied after the user transform. Ordinary transform operations
  //! update the user matrix.
  //!
  //! Use the meta transform to scale the whole context for high-DPI rendering or to change the orientation of
  //! the image being rendered.
  //!
  //! To update it, change the user transform and then call \ref user_to_meta() to store the combined transform
  //! as meta and reset the user transform to identity.
  //!
  //! See `user_transform()` and `user_to_meta()`.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLMatrix2D& meta_transform() const noexcept { return _state()->meta_transform; }

  //! Returns the user transformation matrix.
  //!
  //! Transform operations modify this matrix. \ref restore() can restore a saved matrix, and \ref user_to_meta()
  //! resets it to identity after moving the combined transform to the meta matrix.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLMatrix2D& user_transform() const noexcept { return _state()->user_transform; }

  //! Returns the final transformation matrix.
  //!
  //! The attached context maps geometry to the target using the product of the user and meta transforms in that
  //! order. An unattached context returns the zero matrix.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLMatrix2D& final_transform() const noexcept { return _state()->final_transform; }

  //! Sets the user transformation matrix to `transform`.
  //!
  //! The final matrix is recalculated from `transform` and the current meta transformation matrix.
  BL_INLINE_NODEBUG BLResult set_transform(const BLMatrix2D& transform) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_ASSIGN, &transform); }

  //! Resets user transformation matrix to identity.
  //!
  //! \note This only resets the user transformation matrix, which means that the meta transformation matrix is kept
  //! as is. This means that the final transformation matrix after \ref reset_transform() would be the same as meta
  //! transformation matrix.
  BL_INLINE_NODEBUG BLResult reset_transform() noexcept { return _apply_transform_op(BL_TRANSFORM_OP_RESET, nullptr); }

  //! Translates the user transformation matrix by `[x, y]`.
  BL_INLINE_NODEBUG BLResult translate(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_TRANSLATE, x, y); }

  //! Translates the user transformation matrix by `[p]` (integer).
  BL_INLINE_NODEBUG BLResult translate(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_TRANSLATE, p.x, p.y); }

  //! Translates the user transformation matrix by `[p]` (floating-point).
  BL_INLINE_NODEBUG BLResult translate(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_TRANSLATE, &p); }

  //! Scales the user transformation matrix by `xy` along both axes.
  BL_INLINE_NODEBUG BLResult scale(double xy) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, xy, xy); }

  //! Scales the user transformation matrix by `[x, y]`.
  BL_INLINE_NODEBUG BLResult scale(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, x, y); }

  //! Scales the user transformation matrix by `[p]` (integer).
  BL_INLINE_NODEBUG BLResult scale(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SCALE, p.x, p.y); }

  //! Scales the user transformation matrix by `[p]` (floating-point).
  BL_INLINE_NODEBUG BLResult scale(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_SCALE, &p); }

  //! Skews the user transformation matrix by `[x, y]`.
  BL_INLINE_NODEBUG BLResult skew(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_SKEW, x, y); }

  //! Skews the user transformation matrix by `[p]` (floating-point).
  BL_INLINE_NODEBUG BLResult skew(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_SKEW, &p); }

  //! Rotates the user transformation matrix by `angle` radians.
  BL_INLINE_NODEBUG BLResult rotate(double angle) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_ROTATE, &angle); }

  //! Rotates the user transformation matrix about `[x, y]` by `angle` radians.
  BL_INLINE_NODEBUG BLResult rotate(double angle, double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, x, y); }

  //! Rotates the user transformation matrix about the floating-point `origin` by `angle` radians.
  BL_INLINE_NODEBUG BLResult rotate(double angle, const BLPoint& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, origin.x, origin.y); }

  //! Rotates the user transformation matrix about the integer `origin` by `angle` radians.
  BL_INLINE_NODEBUG BLResult rotate(double angle, const BLPointI& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_ROTATE_PT, angle, origin.x, origin.y); }

  //! Transforms the user transformation matrix by `transform`.
  BL_INLINE_NODEBUG BLResult apply_transform(const BLMatrix2D& transform) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_TRANSFORM, &transform); }

  //! Post-translates the user transformation matrix by `[x, y]`.
  //!
  //! \note Post-translation uses a reversed order of matrix multiplication when compared to \ref translate().
  BL_INLINE_NODEBUG BLResult post_translate(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_TRANSLATE, x, y); }

  //! Post-translates the user transformation matrix by `[p]` (integer).
  //!
  //! \note Post-translation uses a reversed order of matrix multiplication when compared to \ref translate().
  BL_INLINE_NODEBUG BLResult post_translate(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_TRANSLATE, p.x, p.y); }

  //! Post-translates the user transformation matrix by `[p]` (floating-point).
  //!
  //! \note Post-translation uses a reversed order of matrix multiplication when compared to \ref translate().
  BL_INLINE_NODEBUG BLResult post_translate(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_TRANSLATE, &p); }

  //! Post-scales the user transformation matrix by `xy` along both axes.
  //!
  //! \note Post-scale uses a reversed order of matrix multiplication when compared to \ref scale().
  BL_INLINE_NODEBUG BLResult post_scale(double xy) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, xy, xy); }

  //! Post-scales the user transformation matrix by `[x, y]`.
  //!
  //! \note Post-scale uses a reversed order of matrix multiplication when compared to \ref scale().
  BL_INLINE_NODEBUG BLResult post_scale(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, x, y); }

  //! Post-scales the user transformation matrix by `[p]` (integer).
  //!
  //! \note Post-scale uses a reversed order of matrix multiplication when compared to \ref scale().
  BL_INLINE_NODEBUG BLResult post_scale(const BLPointI& p) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SCALE, p.x, p.y); }

  //! Post-scales the user transformation matrix by `[p]` (floating-point).
  //!
  //! \note Post-scale uses a reversed order of matrix multiplication when compared to \ref scale().
  BL_INLINE_NODEBUG BLResult post_scale(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_SCALE, &p); }

  //! Post-skews the user transformation matrix by `[x, y]`.
  //!
  //! \note Post-skew uses a reversed order of matrix multiplication when compared to \ref skew().
  BL_INLINE_NODEBUG BLResult post_skew(double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_SKEW, x, y); }

  //! Post-skews the user transformation matrix by `[p]` (floating-point).
  //!
  //! \note Post-skew uses a reversed order of matrix multiplication when compared to \ref skew().
  BL_INLINE_NODEBUG BLResult post_skew(const BLPoint& p) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_SKEW, &p); }

  //! Post-rotates the user transformation matrix by `angle` radians.
  //!
  //! \note Post-rotation uses a reversed order of matrix multiplication when compared to \ref rotate().
  BL_INLINE_NODEBUG BLResult post_rotate(double angle) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_ROTATE, &angle); }

  //! Post-rotates the user transformation matrix about `[x, y]` by `angle` radians.
  //!
  //! \note Post-rotation uses a reversed order of matrix multiplication when compared to \ref rotate().
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, double x, double y) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, x, y); }

  //! Post-rotates the user transformation matrix about the floating-point `origin` by `angle` radians.
  //!
  //! \note Post-rotation uses a reversed order of matrix multiplication when compared to \ref rotate().
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, const BLPoint& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, origin.x, origin.y); }

  //! Post-rotates the user transformation matrix about the integer `origin` by `angle` radians.
  //!
  //! \note Post-rotation uses a reversed order of matrix multiplication when compared to \ref rotate().
  BL_INLINE_NODEBUG BLResult post_rotate(double angle, const BLPointI& origin) noexcept { return _apply_transform_op_v(BL_TRANSFORM_OP_POST_ROTATE_PT, angle, origin.x, origin.y); }

  //! Post-multiplies the user transformation matrix by `transform`.
  //!
  //! \note Post-transform uses a reversed order of matrix multiplication when compared to \ref apply_transform().
  BL_INLINE_NODEBUG BLResult post_transform(const BLMatrix2D& transform) noexcept { return _apply_transform_op(BL_TRANSFORM_OP_POST_TRANSFORM, &transform); }

  //! Stores the final transformation matrix as the new meta transformation and resets the user transformation
  //! to identity. The final transformation remains the same.
  //!
  //! ```
  //! meta_transform = final_transform
  //! user_transform = identity
  //! ```
  //!
  //! Use \ref save() before this operation to preserve both matrices for a later call to \ref restore().
  BL_INLINE_NODEBUG BLResult user_to_meta() noexcept {
    BL_CONTEXT_CALL_RETURN(user_to_meta, this);
  }

  //! \}

  //! \name Rendering Hints
  //! \{

  //! Returns rendering context hints.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLContextHints& hints() const noexcept {
    return _state()->hints;
  }

  //! Sets the given rendering hint `hint_type` to `value`.
  BL_INLINE_NODEBUG BLResult set_hint(BLContextHint hint_type, uint32_t value) noexcept {
    BL_CONTEXT_CALL_RETURN(set_hint, this, hint_type, value);
  }

  //! Sets all rendering hints of this context to `hints`.
  BL_INLINE_NODEBUG BLResult set_hints(const BLContextHints& hints) noexcept {
    BL_CONTEXT_CALL_RETURN(set_hints, this, &hints);
  }

  //! Returns the rendering quality hint.
  //!
  //! \note This is the same as calling \ref hints() and extracting the rendering quality from it.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLRenderingQuality rendering_quality() const noexcept {
    return BLRenderingQuality(hints().rendering_quality);
  }

  //! Sets rendering quality hint to `value`.
  BL_INLINE_NODEBUG BLResult set_rendering_quality(BLRenderingQuality value) noexcept {
    return set_hint(BL_CONTEXT_HINT_RENDERING_QUALITY, uint32_t(value));
  }

  //! Returns the gradient quality hint.
  //!
  //! \note This is the same as calling \ref hints() and extracting the gradient quality from it.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLGradientQuality gradient_quality() const noexcept {
    return BLGradientQuality(hints().gradient_quality);
  }

  //! Sets gradient quality hint to `value`.
  BL_INLINE_NODEBUG BLResult set_gradient_quality(BLGradientQuality value) noexcept {
    return set_hint(BL_CONTEXT_HINT_GRADIENT_QUALITY, uint32_t(value));
  }

  //! Returns the pattern quality hint.
  //!
  //! \note This is the same as calling \ref hints() and extracting the pattern quality from it.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLPatternQuality pattern_quality() const noexcept {
    return BLPatternQuality(hints().pattern_quality);
  }

  //! Sets pattern quality hint to `value`.
  BL_INLINE_NODEBUG BLResult set_pattern_quality(BLPatternQuality value) noexcept {
    return set_hint(BL_CONTEXT_HINT_PATTERN_QUALITY, uint32_t(value));
  }

  //! \}

  //! \name Approximation Options
  //! \{

  //! Returns the current approximation options.
  //!
  //! For stroke simplification, the renderer uses the largest scale of the transform applied after stroking.
  //! That is the final transform with \ref BL_STROKE_TRANSFORM_ORDER_AFTER and the meta transform with
  //! \ref BL_STROKE_TRANSFORM_ORDER_BEFORE. When that scale is positive and below `0.25`, or above `4`, the
  //! renderer divides the default simplification tolerance by the scale.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLApproximationOptions& approximation_options() const noexcept {
    return _state()->approximation_options;
  }

  //! Returns tolerance used for curve flattening.
  [[nodiscard]]
  BL_INLINE_NODEBUG float flatten_tolerance() const noexcept {
    return _state()->approximation_options.flatten_tolerance;
  }

  //! Sets tolerance used for curve flattening.
  BL_INLINE_NODEBUG BLResult set_flatten_tolerance(float tolerance) noexcept {
    BL_CONTEXT_CALL_RETURN(set_flatten_tolerance, this, tolerance);
  }

  //! \}

  //! \name Composition Options
  //! \{

  //! Returns a composition operator.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLCompOp comp_op() const noexcept { return BLCompOp(_state()->comp_op); }

  //! Sets the composition operator to `comp_op`, see \ref BLCompOp.
  //!
  //! The composition operator is part of the rendering context state and is subject to \ref save() and
  //! \ref restore(). The default composition operator is \ref BL_COMP_OP_SRC_OVER, which would be returned
  //! immediately after the rendering context is created.
  BL_INLINE_NODEBUG BLResult set_comp_op(BLCompOp comp_op) noexcept { BL_CONTEXT_CALL_RETURN(set_comp_op, this, comp_op); }

  //! Returns a global alpha value.
  [[nodiscard]]
  BL_INLINE_NODEBUG double global_alpha() const noexcept { return _state()->global_alpha; }

  //! Sets the global alpha value.
  //!
  //! The global alpha value is part of the rendering context state and is subject to \ref save() and
  //! \ref restore(). The default value is `1.0`, which would be returned immediately after the rendering
  //! context is created.
  BL_INLINE_NODEBUG BLResult set_global_alpha(double alpha) noexcept { BL_CONTEXT_CALL_RETURN(set_global_alpha, this, alpha); }

  //! \}

  //! \cond INTERNAL
  //! \name Style Options (Internal)
  //! \{

private:

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLRgba& rgba) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_rgba, this, slot, &rgba);
  }

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_rgba32, this, slot, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLRgba64& rgba64) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_rgba64, this, slot, rgba64.value);
  }

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &style, BL_CONTEXT_STYLE_TRANSFORM_MODE_USER);
  }

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLPatternCore& pattern) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &pattern, BL_CONTEXT_STYLE_TRANSFORM_MODE_USER);
  }

  BL_INLINE_NODEBUG BLResult _set_style_internal(BLContextStyleSlot slot, const BLGradientCore& gradient) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &gradient, BL_CONTEXT_STYLE_TRANSFORM_MODE_USER);
  }

  BL_INLINE_NODEBUG BLResult _set_style_with_mode(BLContextStyleSlot slot, const BLVarCore& style, BLContextStyleTransformMode transform_mode) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &style, transform_mode);
  }

  BL_INLINE_NODEBUG BLResult _set_style_with_mode(BLContextStyleSlot slot, const BLPatternCore& pattern, BLContextStyleTransformMode transform_mode) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &pattern, transform_mode);
  }

  BL_INLINE_NODEBUG BLResult _set_style_with_mode(BLContextStyleSlot slot, const BLGradientCore& gradient, BLContextStyleTransformMode transform_mode) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style, this, slot, &gradient, transform_mode);
  }

public:

  //! \}
  //! \endcond

  //! \name Style Options
  //! \{

  //! Returns the current style type associated with the given style `slot`.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLObjectType style_type(BLContextStyleSlot slot) const noexcept {
    return uint32_t(slot) <= BL_CONTEXT_STYLE_SLOT_MAX_VALUE ? BLObjectType(_state()->style_type[slot]) : BL_OBJECT_TYPE_NULL;
  }

  //! Reads a style state associated with the given style `slot` and writes it into `style_out`.
  //!
  //! \note This function returns the original style passed to the rendering context with its original transformation
  //! matrix if it's not a solid color. Consider using \ref get_transformed_style() if you want to get a style with the
  //! transformation matrix that the rendering context actually uses to render it.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_style(BLContextStyleSlot slot, BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, slot, false, &style_out);
  }

  //! Reads a style state associated with the given style `slot` and writes it into `style_out`.
  //!
  //! A pattern or gradient carries the transform computed when \ref set_style() was called, according to the
  //! selected \ref BLContextStyleTransformMode. Solid colors have no style transform.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_transformed_style(BLContextStyleSlot slot, BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, slot, true, &style_out);
  }

  //! Sets `style` to be used with the given style `slot` operation.
  //!
  //! Patterns and gradients use \ref BL_CONTEXT_STYLE_TRANSFORM_MODE_USER by default.
  //!
  //! \note The `style` argument could be \ref BLRgba, \ref BLRgba32, \ref BLRgba64, \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_style(BLContextStyleSlot slot, const StyleT& style) noexcept {
    return _set_style_internal(slot, style);
  }

  //! Sets `style` for the given style `slot` using `transform_mode`.
  //!
  //! The mode selects which context transforms are combined with a pattern or gradient at the time the style is set.
  //! The default `USER` mode uses both user and meta transforms, as for geometry. `META` uses only the meta
  //! transform, and `NONE` uses the style's own transform directly. See \ref BLContextStyleTransformMode.
  //!
  //! \note The `style` argument could be \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_style(BLContextStyleSlot slot, const StyleT& style, BLContextStyleTransformMode transform_mode) noexcept {
    return _set_style_with_mode(slot, style, transform_mode);
  }

  //! Disables the given style `slot` by setting its implicit style to null.
  //!
  //! Drawing operations that use the disabled style succeed without painting.
  BL_INLINE_NODEBUG BLResult disable_style(BLContextStyleSlot slot) noexcept {
    BL_CONTEXT_CALL_RETURN(disable_style, this, slot);
  }

  //! Returns the fill or stroke alpha value associated with the given style `slot`.
  //!
  //! The function behaves like `fill_alpha()` or `stroke_alpha()` depending on style `slot`, see \ref BLContextStyleSlot.
  [[nodiscard]]
  BL_INLINE_NODEBUG double style_alpha(BLContextStyleSlot slot) const noexcept {
    return slot <= BL_CONTEXT_STYLE_SLOT_MAX_VALUE ? _state()->style_alpha[slot] : 0.0;
  }

  //! Sets the fill or stroke `alpha` value associated with the given style `slot`.
  //!
  //! The function behaves like `set_fill_alpha()` or `set_stroke_alpha()` depending on style `slot`, see \ref BLContextStyleSlot.
  BL_INLINE_NODEBUG BLResult set_style_alpha(BLContextStyleSlot slot, double alpha) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_alpha, this, slot, alpha);
  }

  //! Swaps fill and stroke styles, see \ref BLContextStyleSwapMode for options.
  BL_INLINE_NODEBUG BLResult swap_styles(BLContextStyleSwapMode mode) noexcept {
    BL_CONTEXT_CALL_RETURN(swap_styles, this, mode);
  }

  //! \}

  //! \name Fill Style & Options
  //! \{


  //! Returns the current fill style type.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLObjectType fill_style_type() const noexcept {
    return BLObjectType(_state()->style_type[BL_CONTEXT_STYLE_SLOT_FILL]);
  }

  //! Reads a fill style state and writes it into `style_out` variant.
  //!
  //! \note This function returns the original style passed to the rendering context with its original transformation
  //! matrix if it's not a solid color. Consider using \ref get_transformed_fill_style() if you want to get a fill style
  //! with the transformation matrix that the rendering context actually uses to render it.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_fill_style(BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, BL_CONTEXT_STYLE_SLOT_FILL, false, &style_out);
  }

  //! Reads a fill style state and writes it into `style_out` variant.
  //!
  //! Patterns and gradients carry the transform computed when the style was set, according to the selected
  //! \ref BLContextStyleTransformMode. To reuse that transform, set the returned style with
  //! \ref BL_CONTEXT_STYLE_TRANSFORM_MODE_NONE. Solid colors have no style transform.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_transformed_fill_style(BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, BL_CONTEXT_STYLE_SLOT_FILL, true, &style_out);
  }

  //! Sets fill style.
  //!
  //! \note The `style` argument could be \ref BLRgba, \ref BLRgba32, \ref BLRgba64, \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_fill_style(const StyleT& style) noexcept {
    return _set_style_internal(BL_CONTEXT_STYLE_SLOT_FILL, style);
  }

  //! Sets the fill style to `style` using `transform_mode`, see \ref BLContextStyleTransformMode.
  //!
  //! \note The `style` argument could be \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_fill_style(const StyleT& style, BLContextStyleTransformMode transform_mode) noexcept {
    return _set_style_with_mode(BL_CONTEXT_STYLE_SLOT_FILL, style, transform_mode);
  }

  //! Sets fill style to NULL, which disables it.
  BL_INLINE_NODEBUG BLResult disable_fill_style() noexcept {
    BL_CONTEXT_CALL_RETURN(disable_style, this, BL_CONTEXT_STYLE_SLOT_FILL);
  }

  //! Returns fill alpha value.
  [[nodiscard]]
  BL_INLINE_NODEBUG double fill_alpha() const noexcept {
    return _state()->style_alpha[BL_CONTEXT_STYLE_SLOT_FILL];
  }

  //! Sets fill `alpha` value.
  BL_INLINE_NODEBUG BLResult set_fill_alpha(double alpha) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_alpha, this, BL_CONTEXT_STYLE_SLOT_FILL, alpha);
  }

  //! Returns fill-rule, see \ref BLFillRule.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLFillRule fill_rule() const noexcept {
    return BLFillRule(_state()->fill_rule);
  }

  //! Sets fill-rule, see \ref BLFillRule.
  BL_INLINE_NODEBUG BLResult set_fill_rule(BLFillRule fill_rule) noexcept {
    BL_CONTEXT_CALL_RETURN(set_fill_rule, this, fill_rule);
  }

  //! \}

  //! \name Stroke Style & Options
  //! \{

  //! Returns the current stroke style type.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLObjectType stroke_style_type() const noexcept {
    return BLObjectType(_state()->style_type[BL_CONTEXT_STYLE_SLOT_STROKE]);
  }

  //! Reads a stroke style state and writes it into `style_out` variant.
  //!
  //! \note This function returns the original style passed to the rendering context with its original transformation
  //! matrix if it's not a solid color. Consider using \ref get_transformed_stroke_style() if you want to get a stroke
  //! style with the transformation matrix that the rendering context actually uses to render it.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_stroke_style(BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, BL_CONTEXT_STYLE_SLOT_STROKE, false, &style_out);
  }

  //! Reads a stroke style state and writes it into `style_out` variant.
  //!
  //! Patterns and gradients carry the transform computed when the style was set, according to the selected
  //! \ref BLContextStyleTransformMode. To reuse that transform, set the returned style with
  //! \ref BL_CONTEXT_STYLE_TRANSFORM_MODE_NONE. Solid colors have no style transform.
  //!
  //! \warning This function requires an initialized variant. Use a C++ provided `BLVar` class instead of C-API
  //! `BLVarCore` to retrieve a style. `BLVar` is always initialized and properly destroyed.
  BL_INLINE_NODEBUG BLResult get_transformed_stroke_style(BLVarCore& style_out) const noexcept {
    BL_CONTEXT_CALL_RETURN(get_style, this, BL_CONTEXT_STYLE_SLOT_STROKE, true, &style_out);
  }

  //! Sets stroke style.
  //!
  //! \note The `style` argument could be \ref BLRgba, \ref BLRgba32, \ref BLRgba64, \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_stroke_style(const StyleT& style) noexcept {
    return _set_style_internal(BL_CONTEXT_STYLE_SLOT_STROKE, style);
  }

  //! Sets the stroke style to `style` using `transform_mode`, see \ref BLContextStyleTransformMode.
  //!
  //! \note The `style` argument could be \ref BLGradient, \ref BLPattern, and \ref BLVar.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult set_stroke_style(const StyleT& style, BLContextStyleTransformMode transform_mode) noexcept {
    return _set_style_with_mode(BL_CONTEXT_STYLE_SLOT_STROKE, style, transform_mode);
  }

  //! Sets stroke style to NULL, which disables it.
  BL_INLINE_NODEBUG BLResult disable_stroke_style() noexcept {
    BL_CONTEXT_CALL_RETURN(disable_style, this, BL_CONTEXT_STYLE_SLOT_STROKE);
  }

  //! Returns stroke width.
  [[nodiscard]]
  BL_INLINE_NODEBUG float stroke_width() const noexcept {
    return _state()->stroke_options.dcast().width();
  }

  //! Returns stroke miter-limit.
  [[nodiscard]]
  BL_INLINE_NODEBUG float stroke_miter_limit() const noexcept {
    return _state()->stroke_options.dcast().miter_limit();
  }

  //! Returns stroke join, see \ref BLStrokeJoin.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLStrokeJoin stroke_join() const noexcept {
    return BLStrokeJoin(_state()->stroke_options.dcast().join());
  }

  //! Returns stroke start-cap, see \ref BLStrokeCap.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLStrokeCap stroke_start_cap() const noexcept {
    return BLStrokeCap(_state()->stroke_options.dcast().start_cap());
  }

  //! Returns stroke end-cap, see \ref BLStrokeCap.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLStrokeCap stroke_end_cap() const noexcept {
    return BLStrokeCap(_state()->stroke_options.dcast().end_cap());
  }

  //! Returns stroke transform order, see \ref BLStrokeTransformOrder.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLStrokeTransformOrder stroke_transform_order() const noexcept {
    return BLStrokeTransformOrder(_state()->stroke_options.dcast().transform_order());
  }

  //! Returns stroke dash-offset.
  [[nodiscard]]
  BL_INLINE_NODEBUG float stroke_dash_offset() const noexcept {
    return _state()->stroke_options.dcast().dash_offset();
  }

  //! Returns stroke dash-array.
  [[nodiscard]]
  BL_INLINE_NODEBUG BLSpan<const float> stroke_dash_array() const noexcept {
    return _state()->stroke_options.dcast().dash_array();
  }

  //! Returns stroke options as a reference to \ref BLStrokeOptions.
  [[nodiscard]]
  BL_INLINE_NODEBUG const BLStrokeOptions& stroke_options() const noexcept {
    return _state()->stroke_options.dcast();
  }

  //! Sets stroke width to `width`.
  BL_INLINE_NODEBUG BLResult set_stroke_width(float width) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_width, this, width);
  }

  //! Sets miter limit to `miter_limit`.
  BL_INLINE_NODEBUG BLResult set_stroke_miter_limit(float miter_limit) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_miter_limit, this, miter_limit);
  }

  //! Sets stroke join to `stroke_join`, see \ref BLStrokeJoin.
  BL_INLINE_NODEBUG BLResult set_stroke_join(BLStrokeJoin stroke_join) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_join, this, stroke_join);
  }

  //! Sets the stroke cap at the specified `position` to `stroke_cap`, see \ref BLStrokeCap.
  BL_INLINE_NODEBUG BLResult set_stroke_cap(BLStrokeCapPosition position, BLStrokeCap stroke_cap) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_cap, this, position, stroke_cap);
  }

  //! Sets stroke start cap to `stroke_cap`, see \ref BLStrokeCap.
  BL_INLINE_NODEBUG BLResult set_stroke_start_cap(BLStrokeCap stroke_cap) noexcept {
    return set_stroke_cap(BL_STROKE_CAP_POSITION_START, stroke_cap);
  }

  //! Sets stroke end cap to `stroke_cap`, see \ref BLStrokeCap.
  BL_INLINE_NODEBUG BLResult set_stroke_end_cap(BLStrokeCap stroke_cap) noexcept {
    return set_stroke_cap(BL_STROKE_CAP_POSITION_END, stroke_cap);
  }

  //! Sets all stroke caps to `stroke_cap`, see \ref BLStrokeCap.
  BL_INLINE_NODEBUG BLResult set_stroke_caps(BLStrokeCap stroke_cap) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_caps, this, stroke_cap);
  }

  //! Sets stroke transformation order to `transform_order`, see \ref BLStrokeTransformOrder.
  BL_INLINE_NODEBUG BLResult set_stroke_transform_order(BLStrokeTransformOrder transform_order) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_transform_order, this, transform_order);
  }

  //! Sets stroke dash-offset to `dash_offset`.
  BL_INLINE_NODEBUG BLResult set_stroke_dash_offset(float dash_offset) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_dash_offset, this, dash_offset);
  }

  //! Sets stroke dash-array to `dash_array`.
  BL_INLINE_NODEBUG BLResult set_stroke_dash_array(const BLArray<float>& dash_array) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_dash_array_object, this, &dash_array);
  }

  //! Sets stroke dash-array to `dash_array`.
  BL_INLINE_NODEBUG BLResult set_stroke_dash_array(BLSpanConvertible<const float> auto&& dash_array) noexcept
    requires (!std::same_as<std::remove_cvref_t<decltype(dash_array)>, BLArray<float>>)
  {
    BL_CONTEXT_CALL_RETURN(set_stroke_dash_array_data, this, dash_array.data(), dash_array.size());
  }

  //! Clears the stroke dash array.
  BL_INLINE_NODEBUG BLResult reset_stroke_dash_array() noexcept {
    BL_CONTEXT_CALL_RETURN(reset_stroke_dash_array, this);
  }

  //! Sets all stroke `options`.
  BL_INLINE_NODEBUG BLResult set_stroke_options(const BLStrokeOptions& options) noexcept {
    BL_CONTEXT_CALL_RETURN(set_stroke_options, this, &options);
  }

  //! Returns stroke alpha value.
  [[nodiscard]]
  BL_INLINE_NODEBUG double stroke_alpha() const noexcept {
    return _state()->style_alpha[BL_CONTEXT_STYLE_SLOT_STROKE];
  }

  //! Sets stroke alpha value to `alpha`.
  BL_INLINE_NODEBUG BLResult set_stroke_alpha(double alpha) noexcept {
    BL_CONTEXT_CALL_RETURN(set_style_alpha, this, BL_CONTEXT_STYLE_SLOT_STROKE, alpha);
  }

  //! \}

  //! \name Clip Operations
  //! \{

  //! Restores clipping to the last saved state or to the context default clipping if there is no saved state.
  //!
  //! If there are no saved states then it resets clipping completely to the initial state that was used when
  //! the rendering context was created.
  BL_INLINE_NODEBUG BLResult restore_clipping() noexcept {
    BL_CONTEXT_CALL_RETURN(restore_clipping, this);
  }

  //! Intersects the current clip with the axis-aligned bounds of the transformed integer rectangle `rect`.
  BL_INLINE_NODEBUG BLResult clip_to_rect(const BLRectI& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(clip_to_rect_i, this, &rect);
  }

  //! Intersects the current clip with the axis-aligned bounds of the transformed floating-point rectangle `rect`.
  BL_INLINE_NODEBUG BLResult clip_to_rect(const BLRect& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(clip_to_rect_d, this, &rect);
  }

  //! Intersects the current clip with the axis-aligned bounds of the transformed rectangle `[x, y, w, h]`.
  BL_INLINE_NODEBUG BLResult clip_to_rect(double x, double y, double w, double h) noexcept {
    return clip_to_rect(BLRect(x, y, w, h));
  }

  //! \}

  //! \name Clear Geometry Operations
  //! \{

  //! Clears the current clip to transparent black, ignoring the fill style, global alpha, fill alpha, and
  //! composition operator.
  //!
  //! \note If the target surface doesn't have alpha, but has X component, like \ref BL_FORMAT_XRGB32, the `X`
  //! component would be set to `1.0`, which would translate to `0xFF` in case of \ref BL_FORMAT_XRGB32.
  BL_INLINE_NODEBUG BLResult clear_all() noexcept {
    BL_CONTEXT_CALL_RETURN(clear_all, this);
  }

  //! Clears the transformed integer rectangle `rect` within the current clip to transparent black.
  //!
  //! Like \ref clear_all(), this ignores the fill style, global alpha, fill alpha, and composition operator.
  //!
  //! \note If the target surface doesn't have alpha, but has X component, like \ref BL_FORMAT_XRGB32, the `X`
  //! component would be set to `1.0`, which would translate to `0xFF` in case of \ref BL_FORMAT_XRGB32.
  BL_INLINE_NODEBUG BLResult clear_rect(const BLRectI& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(clear_rect_i, this, &rect);
  }

  //! Clears the transformed floating-point rectangle `rect` within the current clip to transparent black.
  //!
  //! Like \ref clear_all(), this ignores the fill style, global alpha, fill alpha, and composition operator.
  //!
  //! \note If the target surface doesn't have alpha, but has X component, like \ref BL_FORMAT_XRGB32, the `X`
  //! component would be set to `1.0`, which would translate to `0xFF` in case of \ref BL_FORMAT_XRGB32.
  BL_INLINE_NODEBUG BLResult clear_rect(const BLRect& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(clear_rect_d, this, &rect);
  }

  //! Clears the transformed rectangle `[x, y, w, h]` within the current clip to transparent black.
  //!
  //! \overload
  BL_INLINE_NODEBUG BLResult clear_rect(double x, double y, double w, double h) noexcept {
    return clear_rect(BLRect(x, y, w, h));
  }

  //! \}

  //! \cond INTERNAL
  //! \name Fill Wrappers (Internal)
  //! \{

private:
  BL_INLINE_NODEBUG BLResult _fill_all(const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_all_ext, this, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_all(const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_all_rgba32, this, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_all(const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_all_ext, this, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_all(const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_all_ext, this, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_all(const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_all_ext, this, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_all(const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_all_ext, this, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_rect_i_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_i_rgba32, this, &rect, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_rect_i_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_i_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_i_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_i(const BLRectI& rect, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_i_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_rect_d_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_d_rgba32, this, &rect, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_rect_d_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_d_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_d_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_rect_d(const BLRect& rect, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_d_ext, this, &rect, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_geometry, this, type, data);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_geometry_rgba32, this, type, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_geometry_op(BLGeometryType type, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_path_d_rgba32, this, &origin, &path, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_path_d(const BLPoint& origin, const BLPathCore& path, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_i, this, &origin, &font, op, data);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_rgba32, this, &origin, &font, op, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_d, this, &origin, &font, op, data);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_rgba32, this, &origin, &font, op, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_i, this, &origin, &mask, mask_area);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_mask_i_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_i_rgba32, this, &origin, &mask, mask_area, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_mask_i_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_i_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_i_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_i(const BLPointI& origin, const BLImage& mask, const BLRectI* mask_area, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_i_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_d, this, &origin, &mask, mask_area);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(fill_mask_d_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_d_Rgba32, this, &origin, &mask, mask_area, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(fill_mask_d_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_d_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_d_ext, this, &origin, &mask, mask_area, &style);
  }

  BL_INLINE_NODEBUG BLResult _fill_mask_d(const BLPoint& origin, const BLImage& mask, const BLRectI* mask_area, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_mask_d_ext, this, &origin, &mask, mask_area, &style);
  }

public:

  //! \}
  //! \endcond

  //! \name Fill Geometry Operations
  //! \{

  //! Fills everything non-clipped with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_all() noexcept {
    BL_CONTEXT_CALL_RETURN(fill_all, this);
  }

  //! Fills everything non-clipped with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_all(const StyleT& style) noexcept {
    return _fill_all(style);
  }

  //! Fills a `box` (floating point coordinates) with the current fill style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  BL_INLINE_NODEBUG BLResult fill_box(const BLBox& box) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_BOX_D, &box);
  }

  //! Fills a `box` (floating point coordinates) with an explicit fill `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box(const BLBox& box, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_BOX_D, &box, style);
  }

  //! Fills a `box` (integer coordinates) with the current fill style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  BL_INLINE_NODEBUG BLResult fill_box(const BLBoxI& box) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_BOX_I, &box);
  }

  //! Fills a `box` (integer coordinates) with an explicit fill `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box(const BLBoxI& box, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_BOX_I, &box, style);
  }

  //! Fills a box `[x0, y0, x1, y1]` (floating point coordinates) with the current fill style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  BL_INLINE_NODEBUG BLResult fill_box(double x0, double y0, double x1, double y1) noexcept {
    return fill_box(BLBox(x0, y0, x1, y1));
  }

  //! Fills a box `[x0, y0, x1, y1]` (floating point coordinates) with an explicit fill `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref fill_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box(double x0, double y0, double x1, double y1, const StyleT& style) noexcept {
    return fill_box(BLBox(x0, y0, x1, y1), style);
  }

  //! Fills a rectangle `rect` (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect(const BLRectI& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_i, this, &rect);
  }

  //! Fills a rectangle `rect` (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect(const BLRectI& rect, const StyleT& style) noexcept {
    return _fill_rect_i(rect, style);
  }

  //! Fills a rectangle `rect` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect(const BLRect& rect) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_rect_d, this, &rect);
  }

  //! Fills a rectangle `rect` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect(const BLRect& rect, const StyleT& style) noexcept {
    return _fill_rect_d(rect, style);
  }

  //! Fills a rectangle `[x, y, w, h]` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect(double x, double y, double w, double h) noexcept {
    return fill_rect(BLRect(x, y, w, h));
  }

  //! Fills a rectangle `[x, y, w, h]` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect(double x, double y, double w, double h, const StyleT& style) noexcept {
    return _fill_rect_d(BLRect(x, y, w, h), style);
  }

  //! Fills a `circle` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_circle(const BLCircle& circle) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_CIRCLE_D, &circle);
  }

  //! Fills a `circle` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_circle(const BLCircle& circle, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_CIRCLE_D, &circle, style);
  }

  //! Fills a circle at `[cx, cy]` and radius `r` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_circle(double cx, double cy, double r) noexcept {
    return fill_circle(BLCircle(cx, cy, r));
  }

  //! Fills a circle at `[cx, cy]` and radius `r` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_circle(double cx, double cy, double r, const StyleT& style) noexcept {
    return fill_circle(BLCircle(cx, cy, r), style);
  }

  //! Fills an `ellipse` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_ellipse(const BLEllipse& ellipse) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_ELLIPSE_D, &ellipse);
  }

  //! Fills an `ellipse` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_ellipse(const BLEllipse& ellipse, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_ELLIPSE_D, &ellipse, style);
  }

  //! Fills an ellipse at `[cx, cy]` with radius `[rx, ry]` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_ellipse(double cx, double cy, double rx, double ry) noexcept {
    return fill_ellipse(BLEllipse(cx, cy, rx, ry));
  }

  //! Fills an ellipse at `[cx, cy]` with radius `[rx, ry]` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_ellipse(double cx, double cy, double rx, double ry, const StyleT& style) noexcept {
    return fill_ellipse(BLEllipse(cx, cy, rx, ry), style);
  }

  //! Fills a rounded rectangle `rr` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_round_rect(const BLRoundRect& rr) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_ROUND_RECT_D, &rr);
  }

  //! Fills a rounded rectangle `rr` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_round_rect(const BLRoundRect& rr, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_ROUND_RECT_D, &rr, style);
  }

  //! Fills a rounded rectangle bounded by `rect` with radius `r` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_round_rect(const BLRect& rect, double r) noexcept {
    return fill_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, r));
  }

  //! Fills a rounded rectangle bounded by `rect` with radius `[rx, ry]` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_round_rect(const BLRect& rect, double rx, double ry) noexcept {
    return fill_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, rx, ry));
  }

  //! Fills a rounded rectangle bounded by `rect` with radius `[rx, ry]` with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_round_rect(const BLRect& rect, double rx, double ry, const StyleT& style) noexcept {
    return fill_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, rx, ry), style);
  }

  //! Fills a rounded rectangle bounded by `[x, y, w, h]` with radius `r` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_round_rect(double x, double y, double w, double h, double r) noexcept {
    return fill_round_rect(BLRoundRect(x, y, w, h, r));
  }

  //! Fills a rounded rectangle bounded as `[x, y, w, h]` with radius `[rx, ry]` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_round_rect(double x, double y, double w, double h, double rx, double ry) noexcept {
    return fill_round_rect(BLRoundRect(x, y, w, h, rx, ry));
  }

  //! Fills a rounded rectangle bounded as `[x, y, w, h]` with radius `[rx, ry]` with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_round_rect(double x, double y, double w, double h, double rx, double ry, const StyleT& style) noexcept {
    return fill_round_rect(BLRoundRect(x, y, w, h, rx, ry), style);
  }

  //! Fills a `chord` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_chord(const BLArc& chord) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_CHORD_D, &chord);
  }

  //! Fills a `chord` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_chord(const BLArc& chord, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_CHORD_D, &chord, style);
  }

  //! Fills a chord centered at `[cx, cy]` with radius `r`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_chord(double cx, double cy, double r, double start, double sweep) noexcept {
    return fill_chord(BLArc(cx, cy, r, r, start, sweep));
  }

  //! Fills a chord centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_chord(double cx, double cy, double rx, double ry, double start, double sweep) noexcept {
    return fill_chord(BLArc(cx, cy, rx, ry, start, sweep));
  }

  //! Fills a chord centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_chord(double cx, double cy, double rx, double ry, double start, double sweep, const StyleT& style) noexcept {
    return fill_chord(BLArc(cx, cy, rx, ry, start, sweep), style);
  }

  //! Fills a `pie` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_pie(const BLArc& pie) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_PIE_D, &pie);
  }

  //! Fills a `pie` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_pie(const BLArc& pie, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_PIE_D, &pie, style);
  }

  //! Fills a pie centered at `[cx, cy]` with radius `r`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_pie(double cx, double cy, double r, double start, double sweep) noexcept {
    return fill_pie(BLArc(cx, cy, r, r, start, sweep));
  }

  //! Fills a pie centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_pie(double cx, double cy, double rx, double ry, double start, double sweep) noexcept {
    return fill_pie(BLArc(cx, cy, rx, ry, start, sweep));
  }

  //! Fills a pie centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_pie(double cx, double cy, double rx, double ry, double start, double sweep, const StyleT& style) noexcept {
    return fill_pie(BLArc(cx, cy, rx, ry, start, sweep), style);
  }

  //! Fills a `triangle` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_triangle(const BLTriangle& triangle) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_TRIANGLE_D, &triangle);
  }

  //! Fills a `triangle` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_triangle(const BLTriangle& triangle, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_TRIANGLE_D, &triangle, style);
  }

  //! Fills a triangle defined by `[x0, y0]`, `[x1, y1]`, `[x2, y2]` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_triangle(double x0, double y0, double x1, double y1, double x2, double y2) noexcept {
    return fill_triangle(BLTriangle(x0, y0, x1, y1, x2, y2));
  }

  //! Fills a triangle defined by `[x0, y0]`, `[x1, y1]`, `[x2, y2]` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_triangle(double x0, double y0, double x1, double y1, double x2, double y2, const StyleT& style) noexcept {
    return fill_triangle(BLTriangle(x0, y0, x1, y1, x2, y2), style);
  }

  //! Fills a polygon `poly` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLSpan<const BLPoint>& poly) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_POLYGON_D, &poly);
  }

  //! Fills a polygon `poly` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLSpan<const BLPoint>& poly, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_POLYGON_D, &poly, style);
  }

  //! Fills a polygon `poly` having `n` vertices (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLPoint* poly, size_t n) noexcept {
    return fill_polygon(BLSpan<const BLPoint>{poly, n});
  }

  //! Fills a polygon `poly` having `n` vertices (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLPoint* poly, size_t n, const StyleT& style) noexcept {
    return fill_polygon(BLSpan<const BLPoint>{poly, n}, style);
  }

  //! Fills a polygon `poly` (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLSpan<const BLPointI>& poly) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_POLYGON_I, &poly);
  }

  //! Fills a polygon `poly` (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLSpan<const BLPointI>& poly, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_POLYGON_I, &poly, style);
  }

  //! Fills a polygon `poly` having `n` vertices (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLPointI* poly, size_t n) noexcept {
    return fill_polygon(BLSpan<const BLPointI>{poly, n});
  }

  //! Fills a polygon `poly` having `n` vertices (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_polygon(const BLPointI* poly, size_t n, const StyleT& style) noexcept {
    return fill_polygon(BLSpan<const BLPointI>{poly, n}, style);
  }

  //! Fills an `array` of boxes (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLSpan<const BLBox>& array) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_D, &array);
  }

  //! Fills an `array` of boxes (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLSpan<const BLBox>& array, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_D, &array, style);
  }

  //! Fills an `array` of boxes of size `n` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLBox* array, size_t n) noexcept {
    return fill_box_array(BLSpan<const BLBox>{array, n});
  }

  //! Fills an `array` of boxes of size `n` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLBox* array, size_t n, const StyleT& style) noexcept {
    return fill_box_array(BLSpan<const BLBox>{array, n}, style);
  }

  //! Fills an `array` of boxes (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLSpan<const BLBoxI>& array) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_I, &array);
  }

  //! Fills an `array` of boxes (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLSpan<const BLBoxI>& array, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_I, &array, style);
  }

  //! Fills an `array` of boxes of size `n` (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLBoxI* array, size_t n) noexcept {
    return fill_box_array(BLSpan<const BLBoxI>{array, n});
  }

  //! Fills an array of boxes of size `n` (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_box_array(const BLBoxI* array, size_t n, const StyleT& style) noexcept {
    return fill_box_array(BLSpan<const BLBoxI>{array, n}, style);
  }

  //! Fills an `array` of rectangles (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLSpan<const BLRect>& array) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_D, &array);
  }

  //! Fills an `array` of rectangles (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLSpan<const BLRect>& array, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_D, &array, style);
  }

  //! Fills an `array` of rectangles of size `n` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLRect* array, size_t n) noexcept {
    return fill_rect_array(BLSpan<const BLRect>{array, n});
  }

  //! Fills an `array` of rectangles of size `n` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLRect* array, size_t n, const StyleT& style) noexcept {
    return fill_rect_array(BLSpan<const BLRect>{array, n}, style);
  }

  //! Fills an array of rectangles (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLSpan<const BLRectI>& array) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_I, &array);
  }

  //! Fills an array of rectangles (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLSpan<const BLRectI>& array, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_I, &array, style);
  }

  //! Fills an `array` of rectangles of size `n` (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLRectI* array, size_t n) noexcept {
    return fill_rect_array(BLSpan<const BLRectI>{array, n});
  }

  //! Fills an `array` of rectangles of size `n` (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_rect_array(const BLRectI* array, size_t n, const StyleT& style) noexcept {
    return fill_rect_array(BLSpan<const BLRectI>{array, n}, style);
  }

  //! Fills the given `path` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_path(const BLPathCore& path) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_PATH_D, &path);
  }

  //! Fills the given `path` with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_path(const BLPathCore& path, const StyleT& style) noexcept {
    return _fill_geometry_op(BL_GEOMETRY_TYPE_PATH_D, &path, style);
  }

  //! Fills the given `path` translated by `origin` with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_path(const BLPoint& origin, const BLPathCore& path) noexcept {
    BL_CONTEXT_CALL_RETURN(fill_path_d, this, &origin, &path);
  }

  //! Fills the given `path` translated by `origin` with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_path(const BLPoint& origin, const BLPathCore& path, const StyleT& style) noexcept {
    return _fill_path_d(origin, path, style);
  }

  //! Fills geometry specified by `type` and `data` with the current fill style.
  //!
  //! Use this low-level interface when selecting the geometry type at runtime. `data` must point to the
  //! object or view corresponding to `type`, as listed in \ref BLGeometryType.
  BL_INLINE_NODEBUG BLResult fill_geometry(BLGeometryType type, const void* data) noexcept {
    return _fill_geometry_op(type, data);
  }

  //! Fills geometry specified by `type` and `data` with an explicit fill `style`.
  //!
  //! Use this low-level interface when selecting the geometry type at runtime. `data` must point to the
  //! object or view corresponding to `type`, as listed in \ref BLGeometryType.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_geometry(BLGeometryType type, const void* data, const StyleT& style) noexcept {
    return _fill_geometry_op(type, data, style);
  }

  //! \}

  //! \name Fill Text & Glyphs Operations
  //! \{

  //! Fills UTF-8 `text` using `font` at the integer `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPointI& origin, const BLFontCore& font, const char* text, size_t size = SIZE_MAX) noexcept {
    BLStringView span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Fills UTF-8 `text` using `font` at the integer `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPointI& origin, const BLFontCore& font, const char* text, size_t size, const StyleT& style) noexcept {
    BLStringView span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Fills the UTF-8 text in the \ref BLStringView using `font` at the integer `origin`
  //! with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPointI& origin, const BLFontCore& font, BLStringView text) noexcept {
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &text);
  }

  //! Fills the UTF-8 text in the \ref BLStringView using `font` at the integer `origin`
  //! with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPointI& origin, const BLFontCore& font, BLStringView text, const StyleT& style) noexcept {
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &text, style);
  }

  //! Fills UTF-8 `text` using `font` at the floating-point `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPoint& origin, const BLFontCore& font, const char* text, size_t size = SIZE_MAX) noexcept {
    BLStringView span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Fills UTF-8 `text` using `font` at the floating-point `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPoint& origin, const BLFontCore& font, const char* text, size_t size, const StyleT& style) noexcept {
    BLStringView span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Fills the UTF-8 text in the \ref BLStringView using `font` at the floating-point `origin`
  //! with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPoint& origin, const BLFontCore& font, BLStringView span) noexcept {
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Fills the UTF-8 text in the \ref BLStringView using `font` at the floating-point `origin`
  //! with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf8_text(const BLPoint& origin, const BLFontCore& font, BLStringView span, const StyleT& style) noexcept {
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Fills UTF-16 `text` using `font` at the integer `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult fill_utf16_text(const BLPointI& origin, const BLFontCore& font, const uint16_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span);
  }

  //! Fills UTF-16 `text` using `font` at the integer `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf16_text(const BLPointI& origin, const BLFontCore& font, const uint16_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span, style);
  }

  //! Fills UTF-16 `text` using `font` at the floating-point `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult fill_utf16_text(const BLPoint& origin, const BLFontCore& font, const uint16_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span);
  }

  //! Fills UTF-16 `text` using `font` at the floating-point `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf16_text(const BLPoint& origin, const BLFontCore& font, const uint16_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span, style);
  }

  //! Fills UTF-32 `text` using `font` at the integer `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult fill_utf32_text(const BLPointI& origin, const BLFontCore& font, const uint32_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span);
  }

  //! Fills UTF-32 `text` using `font` at the integer `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf32_text(const BLPointI& origin, const BLFontCore& font, const uint32_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span, style);
  }

  //! Fills UTF-32 `text` using `font` at the floating-point `origin` with the current fill style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult fill_utf32_text(const BLPoint& origin, const BLFontCore& font, const uint32_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span);
  }

  //! Fills UTF-32 `text` using `font` at the floating-point `origin` with an explicit fill `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_utf32_text(const BLPoint& origin, const BLFontCore& font, const uint32_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span, style);
  }

  //! Fills a `glyph_run` by using the given `font` at `origin` (integer coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_glyph_run(const BLPointI& origin, const BLFontCore& font, const BLGlyphRun& glyph_run) noexcept {
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run);
  }

  //! Fills a `glyph_run` by using the given `font` at `origin` (integer coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_glyph_run(const BLPointI& origin, const BLFontCore& font, const BLGlyphRun& glyph_run, const StyleT& style) noexcept {
    return _fill_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run, style);
  }

  //! Fills the passed `glyph_run` by using the given `font` at `origin` (floating point coordinates) with the current fill style.
  BL_INLINE_NODEBUG BLResult fill_glyph_run(const BLPoint& origin, const BLFontCore& font, const BLGlyphRun& glyph_run) noexcept {
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run);
  }

  //! Fills the passed `glyph_run` by using the given `font` at `origin` (floating point coordinates) with an explicit fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_glyph_run(const BLPoint& origin, const BLFontCore& font, const BLGlyphRun& glyph_run, const StyleT& style) noexcept {
    return _fill_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run, style);
  }

  //! \}

  //! \name Fill Mask Operations
  //!
  //! The mask must use \ref BL_FORMAT_A8. An optional `mask_area` selects a rectangle within the mask.
  //! Use an identity or translation transform with a pixel-aligned destination and clip. The raster backend
  //! can return \ref BL_ERROR_NOT_IMPLEMENTED for scaling, rotation, or fractional placement or clipping.
  //! \{

  //! Paints through `mask` at the integer `origin` using the current fill style.
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPointI& origin, const BLImage& mask) noexcept {
    return _fill_mask_i(origin, mask, nullptr);
  }

  //! Paints through `mask` at the integer `origin` using the given fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPointI& origin, const BLImage& mask, const StyleT& style) noexcept {
    return _fill_mask_i(origin, mask, nullptr, style);
  }

  //! Paints through `mask_area` of `mask` at the integer `origin` using the current fill style.
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPointI& origin, const BLImage& mask, const BLRectI& mask_area) noexcept {
    return _fill_mask_i(origin, mask, &mask_area);
  }

  //! Paints through `mask_area` of `mask` at the integer `origin` using the given fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPointI& origin, const BLImage& mask, const BLRectI& mask_area, const StyleT& style) noexcept {
    return _fill_mask_i(origin, mask, &mask_area, style);
  }

  //! Paints through `mask` at the floating-point `origin` using the current fill style.
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPoint& origin, const BLImage& mask) noexcept {
    return _fill_mask_d(origin, mask, nullptr);
  }

  //! Paints through `mask` at the floating-point `origin` using the given fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPoint& origin, const BLImage& mask, const StyleT& style) noexcept {
    return _fill_mask_d(origin, mask, nullptr, style);
  }

  //! Paints through `mask_area` of `mask` at the floating-point `origin` using the current fill style.
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPoint& origin, const BLImage& mask, const BLRectI& mask_area) noexcept {
    return _fill_mask_d(origin, mask, &mask_area);
  }

  //! Paints through `mask_area` of `mask` at the floating-point `origin` using the given fill `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult fill_mask(const BLPoint& origin, const BLImage& mask, const BLRectI& mask_area, const StyleT& style) noexcept {
    return _fill_mask_d(origin, mask, &mask_area, style);
  }

  //! \}

  //! \cond INTERNAL
  //! \name Stroke Wrappers (Internal)
  //! \{

private:
  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_geometry, this, type, data);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(stroke_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_geometry_rgba32, this, type, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(stroke_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_geometry_op(BLGeometryType type, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_geometry_ext, this, type, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(stroke_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_path_d_rgba32, this, &origin, &path, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(stroke_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_path_d(const BLPoint& origin, const BLPathCore& path, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_path_d_ext, this, &origin, &path, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i, this, &origin, &font, op, data);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_rgba32, this, &origin, &font, op, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_i(const BLPointI& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_i_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d, this, &origin, &font, op, data);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba& rgba) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba);
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba32& rgba32) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_rgba32, this, &origin, &font, op, data, rgba32.value);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLRgba64& rgba64) noexcept {
    BLVarCore style = bl::Internal::make_inline_style(rgba64);
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLVarCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLPatternCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

  BL_INLINE_NODEBUG BLResult _stroke_text_op_d(const BLPoint& origin, const BLFontCore& font, BLContextRenderTextOp op, const void* data, const BLGradientCore& style) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_text_op_d_ext, this, &origin, &font, op, data, &style);
  }

public:

  //! \}
  //! \endcond

  //! \name Stroke Geometry Operations
  //! \{

  //! Strokes a `box` (floating point coordinates) with the current stroke style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  BL_INLINE_NODEBUG BLResult stroke_box(const BLBox& box) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_BOX_D, &box);
  }

  //! Strokes a `box` (floating point coordinates) with an explicit stroke `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box(const BLBox& box, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_BOX_D, &box, style);
  }

  //! Strokes a `box` (integer coordinates) with the current stroke style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  BL_INLINE_NODEBUG BLResult stroke_box(const BLBoxI& box) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_BOX_I, &box);
  }

  //! Strokes a `box` (integer coordinates) with an explicit stroke `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box(const BLBoxI& box, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_BOX_I, &box, style);
  }

  //! Strokes a box `[x0, y0, x1, y1]` (floating point coordinates) with the current stroke style.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  BL_INLINE_NODEBUG BLResult stroke_box(double x0, double y0, double x1, double y1) noexcept {
    return stroke_box(BLBox(x0, y0, x1, y1));
  }

  //! Strokes a box `[x0, y0, x1, y1]` (floating point coordinates) with an explicit stroke `style`.
  //!
  //! \note Box is defined as `[x0, y0, x1, y1]`, if you need `[x, y, w, h]`, use \ref stroke_rect() instead.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box(double x0, double y0, double x1, double y1, const StyleT& style) noexcept {
    return stroke_box(BLBox(x0, y0, x1, y1), style);
  }

  //! Strokes a rectangle `rect` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect(const BLRectI& rect) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_RECT_I, &rect);
  }

  //! Strokes a rectangle `rect` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect(const BLRectI& rect, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_RECT_I, &rect, style);
  }

  //! Strokes a rectangle `rect` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect(const BLRect& rect) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_RECT_D, &rect);
  }

  //! Strokes a rectangle `rect` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect(const BLRect& rect, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_RECT_D, &rect, style);
  }

  //! Strokes a rectangle `[x, y, w, h]` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect(double x, double y, double w, double h) noexcept {
    return stroke_rect(BLRect(x, y, w, h));
  }

  //! Strokes a rectangle `[x, y, w, h]` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect(double x, double y, double w, double h, const StyleT& style) noexcept {
    return stroke_rect(BLRect(x, y, w, h), style);
  }

  //! Strokes a line specified as `line` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_line(const BLLine& line) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_LINE_D, &line);
  }

  //! Strokes a line specified as `line` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_line(const BLLine& line, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_LINE_D, &line, style);
  }

  //! Strokes a line starting at `p0` and ending at `p1` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_line(const BLPoint& p0, const BLPoint& p1) noexcept {
    return stroke_line(BLLine(p0.x, p0.y, p1.x, p1.y));
  }

  //! Strokes a line starting at `p0` and ending at `p1` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_line(const BLPoint& p0, const BLPoint& p1, const StyleT& style) noexcept {
    return stroke_line(BLLine(p0.x, p0.y, p1.x, p1.y), style);
  }

  //! Strokes a line starting at `[x0, y0]` and ending at `[x1, y1]` (floating point coordinates) with the default
  //! stroke style.
  BL_INLINE_NODEBUG BLResult stroke_line(double x0, double y0, double x1, double y1) noexcept {
    return stroke_line(BLLine(x0, y0, x1, y1));
  }

  //! Strokes a line starting at `[x0, y0]` and ending at `[x1, y1]` (floating point coordinates) with an explicit
  //! stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_line(double x0, double y0, double x1, double y1, const StyleT& style) noexcept {
    return stroke_line(BLLine(x0, y0, x1, y1), style);
  }

  //! Strokes a `circle` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_circle(const BLCircle& circle) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_CIRCLE_D, &circle);
  }

  //! Strokes a `circle` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_circle(const BLCircle& circle, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_CIRCLE_D, &circle, style);
  }

  //! Strokes a circle at `[cx, cy]` and radius `r` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_circle(double cx, double cy, double r) noexcept {
    return stroke_circle(BLCircle(cx, cy, r));
  }

  //! Strokes a circle at `[cx, cy]` and radius `r` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_circle(double cx, double cy, double r, const StyleT& style) noexcept {
    return stroke_circle(BLCircle(cx, cy, r), style);
  }

  //! Strokes an `ellipse` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_ellipse(const BLEllipse& ellipse) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ELLIPSE_D, &ellipse);
  }

  //! Strokes an `ellipse` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_ellipse(const BLEllipse& ellipse, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ELLIPSE_D, &ellipse, style);
  }

  //! Strokes an ellipse at `[cx, cy]` with radius `[rx, ry]` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_ellipse(double cx, double cy, double rx, double ry) noexcept {
    return stroke_ellipse(BLEllipse(cx, cy, rx, ry));
  }

  //! Strokes an ellipse at `[cx, cy]` with radius `[rx, ry]` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_ellipse(double cx, double cy, double rx, double ry, const StyleT& style) noexcept {
    return stroke_ellipse(BLEllipse(cx, cy, rx, ry), style);
  }

  //! Strokes a rounded rectangle `rr` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_round_rect(const BLRoundRect& rr) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ROUND_RECT_D, &rr);
  }

  //! Strokes a rounded rectangle `rr` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_round_rect(const BLRoundRect& rr, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ROUND_RECT_D, &rr, style);
  }

  //! Strokes a rounded rectangle bounded by `rect` with radius `r` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_round_rect(const BLRect& rect, double r) noexcept {
    return stroke_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, r));
  }

  //! Strokes a rounded rectangle bounded by `rect` with radius `[rx, ry]` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_round_rect(const BLRect& rect, double rx, double ry) noexcept {
    return stroke_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, rx, ry));
  }

  //! Strokes a rounded rectangle bounded by `rect` with radius `[rx, ry]` with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_round_rect(const BLRect& rect, double rx, double ry, const StyleT& style) noexcept {
    return stroke_round_rect(BLRoundRect(rect.x, rect.y, rect.w, rect.h, rx, ry), style);
  }

  //! Strokes a rounded rectangle bounded by `[x, y, w, h]` with radius `r` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_round_rect(double x, double y, double w, double h, double r) noexcept {
    return stroke_round_rect(BLRoundRect(x, y, w, h, r));
  }

  //! Strokes a rounded rectangle bounded as `[x, y, w, h]` with radius `[rx, ry]` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_round_rect(double x, double y, double w, double h, double rx, double ry) noexcept {
    return stroke_round_rect(BLRoundRect(x, y, w, h, rx, ry));
  }

  //! Strokes a rounded rectangle bounded as `[x, y, w, h]` with radius `[rx, ry]` with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_round_rect(double x, double y, double w, double h, double rx, double ry, const StyleT& style) noexcept {
    return stroke_round_rect(BLRoundRect(x, y, w, h, rx, ry), style);
  }

  //! Strokes an `arc` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_arc(const BLArc& arc) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ARC_D, &arc);
  }

  //! Strokes an `arc` with an explicit stroke `style.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_arc(const BLArc& arc, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_ARC_D, &arc, style);
  }

  //! Strokes an arc centered at `[cx, cy]` with radius `r`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_arc(double cx, double cy, double r, double start, double sweep) noexcept {
    return stroke_arc(BLArc(cx, cy, r, r, start, sweep));
  }

  //! Strokes an arc centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_arc(double cx, double cy, double rx, double ry, double start, double sweep) noexcept {
    return stroke_arc(BLArc(cx, cy, rx, ry, start, sweep));
  }

  //! Strokes an arc centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_arc(double cx, double cy, double rx, double ry, double start, double sweep, const StyleT& style) noexcept {
    return stroke_arc(BLArc(cx, cy, rx, ry, start, sweep), style);
  }

  //! Strokes a `chord` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_chord(const BLArc& chord) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_CHORD_D, &chord);
  }

  //! Strokes a `chord` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_chord(const BLArc& chord, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_CHORD_D, &chord, style);
  }

  //! Strokes a chord centered at `[cx, cy]` with radius `r`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_chord(double cx, double cy, double r, double start, double sweep) noexcept {
    return stroke_chord(BLArc(cx, cy, r, r, start, sweep));
  }

  //! Strokes a chord centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_chord(double cx, double cy, double rx, double ry, double start, double sweep) noexcept {
    return stroke_chord(BLArc(cx, cy, rx, ry, start, sweep));
  }

  //! Strokes a chord centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_chord(double cx, double cy, double rx, double ry, double start, double sweep, const StyleT& style) noexcept {
    return stroke_chord(BLArc(cx, cy, rx, ry, start, sweep), style);
  }

  //! Strokes a `pie` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_pie(const BLArc& pie) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_PIE_D, &pie);
  }

  //! Strokes a `pie` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_pie(const BLArc& pie, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_PIE_D, &pie, style);
  }

  //! Strokes a pie centered at `[cx, cy]` with radius `r`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_pie(double cx, double cy, double r, double start, double sweep) noexcept {
    return stroke_pie(BLArc(cx, cy, r, r, start, sweep));
  }

  //! Strokes a pie centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_pie(double cx, double cy, double rx, double ry, double start, double sweep) noexcept {
    return stroke_pie(BLArc(cx, cy, rx, ry, start, sweep));
  }

  //! Strokes a pie centered at `[cx, cy]` with radius `[rx, ry]`, starting at angle `start` and sweeping
  //! through angle `sweep`, with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_pie(double cx, double cy, double rx, double ry, double start, double sweep, const StyleT& style) noexcept {
    return stroke_pie(BLArc(cx, cy, rx, ry, start, sweep), style);
  }

  //! Strokes a `triangle` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_triangle(const BLTriangle& triangle) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_TRIANGLE_D, &triangle);
  }

  //! Strokes a `triangle` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_triangle(const BLTriangle& triangle, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_TRIANGLE_D, &triangle, style);
  }

  //! Strokes a triangle defined by `[x0, y0]`, `[x1, y1]`, `[x2, y2]` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_triangle(double x0, double y0, double x1, double y1, double x2, double y2) noexcept {
    return stroke_triangle(BLTriangle(x0, y0, x1, y1, x2, y2));
  }

  //! Strokes a triangle defined by `[x0, y0]`, `[x1, y1]`, `[x2, y2]` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_triangle(double x0, double y0, double x1, double y1, double x2, double y2, const StyleT& style) noexcept {
    return stroke_triangle(BLTriangle(x0, y0, x1, y1, x2, y2), style);
  }

  //! Strokes a polyline `poly` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLSpan<const BLPoint>& poly) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYLINE_D, &poly);
  }

  //! Strokes a polyline `poly` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLSpan<const BLPoint>& poly, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYLINE_D, &poly, style);
  }

  //! Strokes a polyline `poly` having `n` vertices (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLPoint* poly, size_t n) noexcept {
    return stroke_polyline(BLSpan<const BLPoint>{poly, n});
  }

  //! Strokes a polyline `poly` having `n` vertices (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLPoint* poly, size_t n, const StyleT& style) noexcept {
    return stroke_polyline(BLSpan<const BLPoint>{poly, n}, style);
  }

  //! Strokes a polyline `poly` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLSpan<const BLPointI>& poly) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYLINE_I, &poly);
  }

  //! Strokes a polyline `poly` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLSpan<const BLPointI>& poly, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYLINE_I, &poly, style);
  }

  //! Strokes a polyline `poly` having `n` vertices (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLPointI* poly, size_t n) noexcept {
    return stroke_polyline(BLSpan<const BLPointI>{poly, n});
  }

  //! Strokes a polyline `poly` having `n` vertices (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polyline(const BLPointI* poly, size_t n, const StyleT& style) noexcept {
    return stroke_polyline(BLSpan<const BLPointI>{poly, n}, style);
  }

  //! Strokes a polygon `poly` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLSpan<const BLPoint>& poly) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYGON_D, &poly);
  }

  //! Strokes a polygon `poly` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLSpan<const BLPoint>& poly, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYGON_D, &poly, style);
  }

  //! Strokes a polygon `poly` having `n` vertices (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLPoint* poly, size_t n) noexcept {
    return stroke_polygon(BLSpan<const BLPoint>{poly, n});
  }

  //! Strokes a polygon `poly` having `n` vertices (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLPoint* poly, size_t n, const StyleT& style) noexcept {
    return stroke_polygon(BLSpan<const BLPoint>{poly, n}, style);
  }

  //! Strokes a polygon `poly` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLSpan<const BLPointI>& poly) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYGON_I, &poly);
  }

  //! Strokes a polygon `poly` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLSpan<const BLPointI>& poly, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_POLYGON_I, &poly, style);
  }

  //! Strokes a polygon `poly` having `n` vertices (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLPointI* poly, size_t n) noexcept {
    return stroke_polygon(BLSpan<const BLPointI>{poly, n});
  }

  //! Strokes a polygon `poly` having `n` vertices (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_polygon(const BLPointI* poly, size_t n, const StyleT& style) noexcept {
    return stroke_polygon(BLSpan<const BLPointI>{poly, n}, style);
  }

  //! Strokes an `array` of boxes (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLSpan<const BLBox>& array) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_D, &array);
  }

  //! Strokes an `array` of boxes (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLSpan<const BLBox>& array, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_D, &array, style);
  }

  //! Strokes an `array` of boxes of size `n` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLBox* array, size_t n) noexcept {
    return stroke_box_array(BLSpan<const BLBox>{array, n});
  }

  //! Strokes an `array` of boxes of size `n` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLBox* array, size_t n, const StyleT& style) noexcept {
    return stroke_box_array(BLSpan<const BLBox>{array, n}, style);
  }

  //! Strokes an `array` of boxes (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLSpan<const BLBoxI>& array) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_I, &array);
  }

  //! Strokes an `array` of boxes (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLSpan<const BLBoxI>& array, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_BOX_I, &array, style);
  }

  //! Strokes an `array` of boxes of size `n` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLBoxI* array, size_t n) noexcept {
    return stroke_box_array(BLSpan<const BLBoxI>{array, n});
  }

  //! Strokes an array of boxes of size `n` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_box_array(const BLBoxI* array, size_t n, const StyleT& style) noexcept {
    return stroke_box_array(BLSpan<const BLBoxI>{array, n}, style);
  }

  //! Strokes an `array` of rectangles (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLSpan<const BLRect>& array) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_D, &array);
  }

  //! Strokes an `array` of rectangles (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLSpan<const BLRect>& array, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_D, &array, style);
  }

  //! Strokes an `array` of rectangles of size `n` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLRect* array, size_t n) noexcept {
    return stroke_rect_array(BLSpan<const BLRect>{array, n});
  }

  //! Strokes an `array` of rectangles of size `n` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLRect* array, size_t n, const StyleT& style) noexcept {
    return stroke_rect_array(BLSpan<const BLRect>{array, n}, style);
  }

  //! Strokes an array of rectangles (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLSpan<const BLRectI>& array) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_I, &array);
  }

  //! Strokes an array of rectangles (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLSpan<const BLRectI>& array, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_SPAN_RECT_I, &array, style);
  }

  //! Strokes an `array` of rectangles of size `n` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLRectI* array, size_t n) noexcept {
    return stroke_rect_array(BLSpan<const BLRectI>{array, n});
  }

  //! Strokes an `array` of rectangles of size `n` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_rect_array(const BLRectI* array, size_t n, const StyleT& style) noexcept {
    return stroke_rect_array(BLSpan<const BLRectI>{array, n}, style);
  }

  //! Strokes the given `path` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_path(const BLPathCore& path) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_PATH_D, &path);
  }

  //! Strokes the given `path` with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_path(const BLPathCore& path, const StyleT& style) noexcept {
    return _stroke_geometry_op(BL_GEOMETRY_TYPE_PATH_D, &path, style);
  }

  //! Strokes the given `path` translated by `origin` with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_path(const BLPoint& origin, const BLPathCore& path) noexcept {
    BL_CONTEXT_CALL_RETURN(stroke_path_d, this, &origin, &path);
  }

  //! Strokes the given `path` translated by `origin` with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_path(const BLPoint& origin, const BLPathCore& path, const StyleT& style) noexcept {
    return _stroke_path_d(origin, path, style);
  }

  //! Strokes geometry specified by `type` and `data` with the current stroke style.
  //!
  //! Use this low-level interface when selecting the geometry type at runtime. `data` must point to the
  //! object or view corresponding to `type`, as listed in \ref BLGeometryType.
  BL_INLINE_NODEBUG BLResult stroke_geometry(BLGeometryType type, const void* data) noexcept {
    return _stroke_geometry_op(type, data);
  }

  //! Strokes geometry specified by `type` and `data` with an explicit stroke `style`.
  //!
  //! Use this low-level interface when selecting the geometry type at runtime. `data` must point to the
  //! object or view corresponding to `type`, as listed in \ref BLGeometryType.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_geometry(BLGeometryType type, const void* data, const StyleT& style) noexcept {
    return _stroke_geometry_op(type, data, style);
  }

  //! \}

  //! \name Stroke Text & Glyphs Operations
  //! \{

  //! Strokes UTF-8 `text` using `font` at the integer `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPointI& origin, const BLFontCore& font, const char* text, size_t size = SIZE_MAX) noexcept {
    BLStringView span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Strokes UTF-8 `text` using `font` at the integer `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPointI& origin, const BLFontCore& font, const char* text, size_t size, const StyleT& style) noexcept {
    BLStringView span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Strokes the UTF-8 text in the \ref BLStringView using `font` at the integer `origin`
  //! with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPointI& origin, const BLFontCore& font, BLStringView span) noexcept {
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Strokes the UTF-8 text in the \ref BLStringView using `font` at the integer `origin`
  //! with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPointI& origin, const BLFontCore& font, BLStringView span, const StyleT& style) noexcept {
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Strokes UTF-8 `text` using `font` at the floating-point `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPoint& origin, const BLFontCore& font, const char* text, size_t size = SIZE_MAX) noexcept {
    BLStringView span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Strokes UTF-8 `text` using `font` at the floating-point `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! For a substring or text without a terminator, pass its byte length or use the \ref BLStringView overload.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPoint& origin, const BLFontCore& font, const char* text, size_t size, const StyleT& style) noexcept {
    BLStringView span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Strokes the UTF-8 text in the \ref BLStringView using `font` at the floating-point `origin`
  //! with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPoint& origin, const BLFontCore& font, BLStringView span) noexcept {
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span);
  }

  //! Strokes the UTF-8 text in the \ref BLStringView using `font` at the floating-point `origin`
  //! with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf8_text(const BLPoint& origin, const BLFontCore& font, BLStringView span, const StyleT& style) noexcept {
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF8, &span, style);
  }

  //! Strokes UTF-16 `text` using `font` at the integer `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult stroke_utf16_text(const BLPointI& origin, const BLFontCore& font, const uint16_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span);
  }

  //! Strokes UTF-16 `text` using `font` at the integer `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf16_text(const BLPointI& origin, const BLFontCore& font, const uint16_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span, style);
  }

  //! Strokes UTF-16 `text` using `font` at the floating-point `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult stroke_utf16_text(const BLPoint& origin, const BLFontCore& font, const uint16_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span);
  }

  //! Strokes UTF-16 `text` using `font` at the floating-point `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (16-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf16_text(const BLPoint& origin, const BLFontCore& font, const uint16_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint16_t> span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF16, &span, style);
  }

  //! Strokes UTF-32 `text` using `font` at the integer `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult stroke_utf32_text(const BLPointI& origin, const BLFontCore& font, const uint32_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span);
  }

  //! Strokes UTF-32 `text` using `font` at the integer `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf32_text(const BLPointI& origin, const BLFontCore& font, const uint32_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span, style);
  }

  //! Strokes UTF-32 `text` using `font` at the floating-point `origin` with the current stroke style.
  //!
  //! With the default `size` of `SIZE_MAX`, `text` must be null-terminated.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  BL_INLINE_NODEBUG BLResult stroke_utf32_text(const BLPoint& origin, const BLFontCore& font, const uint32_t* text, size_t size = SIZE_MAX) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span);
  }

  //! Strokes UTF-32 `text` using `font` at the floating-point `origin` with an explicit stroke `style`.
  //!
  //! Pass `SIZE_MAX` as `size` to read null-terminated text.
  //! Pass the length in code units (32-bit values) for a substring or text without a terminator.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_utf32_text(const BLPoint& origin, const BLFontCore& font, const uint32_t* text, size_t size, const StyleT& style) noexcept {
    BLSpan<const uint32_t> span{text, size};
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_UTF32, &span, style);
  }

  //! Strokes a `glyph_run` by using the given `font` at `origin` (integer coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_glyph_run(const BLPointI& origin, const BLFontCore& font, const BLGlyphRun& glyph_run) noexcept {
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run);
  }

  //! Strokes a `glyph_run` by using the given `font` at `origin` (integer coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_glyph_run(const BLPointI& origin, const BLFontCore& font, const BLGlyphRun& glyph_run, const StyleT& style) noexcept {
    return _stroke_text_op_i(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run, style);
  }

  //! Strokes the passed `glyph_run` by using the given `font` at `origin` (floating point coordinates) with the current stroke style.
  BL_INLINE_NODEBUG BLResult stroke_glyph_run(const BLPoint& origin, const BLFontCore& font, const BLGlyphRun& glyph_run) noexcept {
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run);
  }

  //! Strokes the passed `glyph_run` by using the given `font` at `origin` (floating point coordinates) with an explicit stroke `style`.
  template<typename StyleT>
  BL_INLINE_NODEBUG BLResult stroke_glyph_run(const BLPoint& origin, const BLFontCore& font, const BLGlyphRun& glyph_run, const StyleT& style) noexcept {
    return _stroke_text_op_d(origin, font, BL_CONTEXT_RENDER_TEXT_OP_GLYPH_RUN, &glyph_run, style);
  }

  //! \}

  //! \name Image Blit Operations
  //! \{

  //! Blits source image `src` at coordinates specified by `origin` (int coordinates).
  BL_INLINE_NODEBUG BLResult blit_image(const BLPointI& origin, const BLImageCore& src) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_image_i, this, &origin, &src, nullptr);
  }

  //! Blits `src_area` of `src` at the integer `origin`. `src_area` must lie within the source image.
  BL_INLINE_NODEBUG BLResult blit_image(const BLPointI& origin, const BLImageCore& src, const BLRectI& src_area) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_image_i, this, &origin, &src, &src_area);
  }

  //! Blits source image `src` at coordinates specified by `origin` (floating point coordinates).
  BL_INLINE_NODEBUG BLResult blit_image(const BLPoint& origin, const BLImageCore& src) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_image_d, this, &origin, &src, nullptr);
  }

  //! Blits `src_area` of `src` at the floating-point `origin`. `src_area` must lie within the source image.
  BL_INLINE_NODEBUG BLResult blit_image(const BLPoint& origin, const BLImageCore& src, const BLRectI& src_area) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_image_d, this, &origin, &src, &src_area);
  }

  //! Blits `src` into the integer destination rectangle `rect`, scaling each axis independently.
  BL_INLINE_NODEBUG BLResult blit_image(const BLRectI& rect, const BLImageCore& src) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_scaled_image_i, this, &rect, &src, nullptr);
  }

  //! Blits `src_area` of `src` into the integer destination rectangle `rect`, scaling each axis independently.
  //! `src_area` must lie within the source image.
  BL_INLINE_NODEBUG BLResult blit_image(const BLRectI& rect, const BLImageCore& src, const BLRectI& src_area) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_scaled_image_i, this, &rect, &src, &src_area);
  }

  //! Blits `src` into the floating-point destination rectangle `rect`, scaling each axis independently.
  BL_INLINE_NODEBUG BLResult blit_image(const BLRect& rect, const BLImageCore& src) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_scaled_image_d, this, &rect, &src, nullptr);
  }

  //! Blits `src_area` of `src` into the floating-point destination rectangle `rect`, scaling each axis independently.
  //! `src_area` must lie within the source image.
  BL_INLINE_NODEBUG BLResult blit_image(const BLRect& rect, const BLImageCore& src, const BLRectI& src_area) noexcept {
    BL_CONTEXT_CALL_RETURN(blit_scaled_image_d, this, &rect, &src, &src_area);
  }

  //! \}

  #undef BL_CONTEXT_CALL_RETURN
};

//! \}
#endif

//! \}

#endif // BLEND2D_CORE_CONTEXT_H_INCLUDED
