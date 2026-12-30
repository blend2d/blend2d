// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_COMPOPINFO_P_H_INCLUDED
#define BLEND2D_CORE_COMPOPINFO_P_H_INCLUDED

#include <blend2d/axl/bitops_p.h>
#include <blend2d/axl/lookuptable_p.h>
#include <blend2d/core/api_internal_p.h>
#include <blend2d/core/compop_p.h>
#include <blend2d/pipeline/pipe_defs_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl {

//! Information about a composition operator.
struct CompOpInfo {
  uint16_t _flags;

  BL_INLINE_NODEBUG CompOpFlags flags() const noexcept { return (CompOpFlags)_flags; }
};

//! Provides flags for each composition operator, indexed by its `CompOpExt` value.
BL_HIDDEN extern const LookupTable<CompOpInfo, kCompOpExtCount> comp_op_info_table;

//! Describes an equivalent operation for the given composition operator and pixel formats. The renderer uses
//! this record before selecting a pipeline. The record can select different pipeline formats and optionally
//! override the source with a solid color.
//!
//! Simplification can reduce the work per pixel and the number of distinct pipelines the renderer needs. For
//! example, `Clear` can reuse a `SrcCopy` pipeline with transparent black for PRGB32 and A8 destinations or
//! opaque black for XRGB32. The XRGB32 case uses a PRGB32 destination pipeline to write an opaque high byte.
struct CompOpSimplifyInfo {
  //! \name Constants
  //! \{

  // These shifts specify the field positions in `data`.
  static inline constexpr uint32_t kCompOpShift = axl::ctz_const(Pipeline::Signature::kMaskCompOp);
  static inline constexpr uint32_t kDstFmtShift = axl::ctz_const(Pipeline::Signature::kMaskDstFormat);
  static inline constexpr uint32_t kSrcFmtShift = axl::ctz_const(Pipeline::Signature::kMaskSrcFormat);
  static inline constexpr uint32_t kSolidIdShift = 16;

  //! \}

  //! \name Members
  //! \{

  //! Alternative composition operator, destination format, source format, and solid-id information packed into 32 bits.
  uint32_t data;

  //! \}

  //! \name Accessors
  //! \{

  //! Returns the destination format, source format, and composition operator encoded in their pipeline signature positions.
  BL_INLINE_CONSTEXPR uint32_t signature_bits() const noexcept { return data & 0xFFFFu; }
  //! Returns a pipeline signature initialized with those fields. Callers can add the fill and fetch types.
  BL_INLINE_CONSTEXPR Pipeline::Signature signature() const noexcept { return Pipeline::Signature{signature_bits()}; }

  //! Returns the simplified composition operator.
  BL_INLINE_CONSTEXPR CompOpExt comp_op() const noexcept { return CompOpExt((data & Pipeline::Signature::kMaskCompOp) >> kCompOpShift); }
  //! Returns the simplified destination format.
  BL_INLINE_CONSTEXPR FormatExt dst_format() const noexcept { return FormatExt((data & Pipeline::Signature::kMaskDstFormat) >> kDstFmtShift); }
  //! Returns the simplified source format.
  BL_INLINE_CONSTEXPR FormatExt src_format() const noexcept { return FormatExt((data & Pipeline::Signature::kMaskSrcFormat) >> kSrcFmtShift); }

  //! Returns the solid source override or no-op sentinel for this simplification.
  BL_INLINE_CONSTEXPR CompOpSolidId solid_id() const noexcept { return CompOpSolidId(data >> kSolidIdShift); }

  //! \}

  //! \name Make
  //! \{

  //! Returns `CompOpSimplifyInfo` from decomposed arguments.
  static BL_INLINE_CONSTEXPR CompOpSimplifyInfo make(CompOpExt comp_op, FormatExt d, FormatExt s, CompOpSolidId solid_id) noexcept {
    return CompOpSimplifyInfo {
      uint32_t((uint32_t(comp_op) << kCompOpShift) |
               (uint32_t(d) << kDstFmtShift) |
               (uint32_t(s) << kSrcFmtShift) |
               (uint32_t(solid_id) << kSolidIdShift))
    };
  }

  //! Returns the canonical `DstCopy` no-op record, with both formats set to `kNone` and the solid ID set to `kAlwaysNop`.
  static BL_INLINE_CONSTEXPR CompOpSimplifyInfo dst_copy() noexcept {
    return make(CompOpExt::kDstCopy, FormatExt::kNone, FormatExt::kNone, CompOpSolidId::kAlwaysNop);
  }

  //! \}
};

// The table has one record set per destination format from zero through BL_FORMAT_MAX_VALUE. Within each set,
// records are grouped by composition operator, with kFormatExtCount source-format entries per operator.
// Generating the sets separately keeps template instantiation depth within older compiler limits.
static constexpr uint32_t kCompOpSimplifyRecordSize = kCompOpExtCount * (uint32_t(FormatExt::kMaxReserved) + 1);
typedef LookupTable<CompOpSimplifyInfo, kCompOpSimplifyRecordSize> CompOpSimplifyInfoRecordSet;

struct CompOpSimplifyInfoTable { CompOpSimplifyInfoRecordSet data[BL_FORMAT_MAX_VALUE + 1u]; };
BL_HIDDEN extern const CompOpSimplifyInfoTable comp_op_simplify_info_table;

//! Returns the `kFormatExtCount` entries for the given destination format and operator, indexed by source format.
//!
//! \pre The unchecked lookup requires `dst_format` in `[0, BL_FORMAT_MAX_VALUE]` and `comp_op` in
//! `[0, kCompOpExtCount)`.
static BL_INLINE const CompOpSimplifyInfo* comp_op_simplify_info_array_of(CompOpExt comp_op, FormatExt dst_format) noexcept {
  return &comp_op_simplify_info_table.data[size_t(dst_format)][size_t(comp_op) * kFormatExtCount];
}

//! Looks up the simplification record for a destination format, composition operator, and source format.
//!
//! \pre Uses the same unchecked destination and operator bounds as `comp_op_simplify_info_array_of()`.
//! `src_format` must be in `[0, kFormatExtCount)`.
static BL_INLINE const CompOpSimplifyInfo& comp_op_simplify_info(CompOpExt comp_op, FormatExt dst_format, FormatExt src_format) noexcept {
  return comp_op_simplify_info_array_of(comp_op, dst_format)[size_t(src_format)];
}

} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_COMPOPINFO_P_H_INCLUDED
