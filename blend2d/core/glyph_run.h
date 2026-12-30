// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_GLYPH_RUN_H_INCLUDED
#define BLEND2D_CORE_GLYPH_RUN_H_INCLUDED

#include <blend2d/core/font_defs.h>

//! \addtogroup bl_text
//! \{

//! \name BLGlyphRun - Constants
//! \{

//! Flags used by \ref BLGlyphRun.
BL_DEFINE_ENUM(BLGlyphRunFlags) {
  //! No flags.
  BL_GLYPH_RUN_NO_FLAGS = 0u,
  //! The run exposes UCS-4 code points from a glyph buffer before character-to-glyph mapping.
  BL_GLYPH_RUN_FLAG_UCS4_CONTENT = 0x10000000u,
  //! Text decoding encountered an invalid Unicode sequence and inserted U+FFFD.
  BL_GLYPH_RUN_FLAG_INVALID_TEXT = 0x20000000u,
  //! The font had no glyph mapping for at least one input code point.
  BL_GLYPH_RUN_FLAG_UNDEFINED_GLYPHS = 0x40000000u,
  //! Reserved for reporting invalid font data encountered during text or glyph processing.
  BL_GLYPH_RUN_FLAG_INVALID_FONT_DATA = 0x80000000u

  BL_FORCE_ENUM_UINT32(BL_GLYPH_RUN_FLAG)
};

//! Specifies the placement record format and how glyph offsets are interpreted in a \ref BLGlyphRun.
BL_DEFINE_ENUM(BLGlyphPlacementType) {
  //! No placement data. When extracting outlines, all glyphs share the same origin. An optional
  //! \ref BLPathSinkFunc can process each glyph separately.
  BL_GLYPH_PLACEMENT_TYPE_NONE = 0,
  //! Each glyph has a \ref BLGlyphPlacement in font design units. The offset is relative to the
  //! current pen position. The advance moves the pen for the next glyph. Outline extraction transforms
  //! both vectors by the linear parts of the font matrix and user transform.
  BL_GLYPH_PLACEMENT_TYPE_ADVANCE_OFFSET = 1,
  //! Each glyph has a \ref BLPoint offset from the run origin in font design units. Outline extraction
  //! transforms the offset by the linear parts of the font matrix and user transform.
  BL_GLYPH_PLACEMENT_TYPE_DESIGN_UNITS = 2,
  //! Each glyph has a \ref BLPoint offset from the run origin in user-space units. Outline extraction
  //! transforms the offset by the linear part of the user transform.
  BL_GLYPH_PLACEMENT_TYPE_USER_UNITS = 3,
  //! Each glyph has a \ref BLPoint offset from the run origin in absolute units. Outline extraction
  //! adds the offset directly to the transformed origin.
  BL_GLYPH_PLACEMENT_TYPE_ABSOLUTE_UNITS = 4,

  //! Maximum value of `BLGlyphPlacementType`.
  BL_GLYPH_PLACEMENT_TYPE_MAX_VALUE = 4

  BL_FORCE_ENUM_UINT32(BL_GLYPH_PLACEMENT_TYPE)
};

//! \}

//! \name BLGlyphRun - Structs
//! \{

//! A non-owning view of a sequence of glyph IDs and their optional placements.
//!
//! Pass a glyph run to a rendering context or to \ref BLFont::get_glyph_run_outlines() to use glyphs shaped by
//! Blend2D or another shaping engine such as HarfBuzz. Keep the referenced storage valid while using the view.
//! A \ref BLGlyphBuffer can also expose unmapped text through this view, with \ref BL_GLYPH_RUN_FLAG_UCS4_CONTENT set.
//!
//! Glyph IDs can come from an array of \ref BLGlyphId or from fields in larger records such as HarfBuzz's
//! `hb_glyph_info_t`. Placements use \ref BLGlyphPlacement or \ref BLPoint, as specified by \ref BLGlyphPlacementType.
//!
//! Asynchronous rendering requires placement data for every glyph in a nonempty run. When placement data is
//! absent, outline extraction and synchronous rendering put all glyphs at the run origin.
struct BLGlyphRun {
  //! \name Members
  //! \{

  //! Pointer to the first glyph ID, or to the first UCS-4 code point when \ref BL_GLYPH_RUN_FLAG_UCS4_CONTENT is set.
  void* glyph_data;
  //! Pointer to the first placement record, or null when placement data is absent.
  void* placement_data;
  //! Number of glyph IDs or UCS-4 code points in the run.
  size_t size;
  //! Reserved for future use. Must be zero.
  uint8_t reserved;
  //! Placement type from \ref BLGlyphPlacementType.
  uint8_t placement_type;
  //! Signed byte stride between entries in `glyph_data`.
  int8_t glyph_advance;
  //! Signed byte stride between records in `placement_data`.
  int8_t placement_advance;
  //! Combination of \ref BLGlyphRunFlags.
  uint32_t flags;

  //! \}

#ifdef __cplusplus
  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLGlyphRun{}; }

  //! \}

  //! \name Accessors
  //! \{

  BL_INLINE_NODEBUG bool is_empty() const noexcept { return size == 0; }

  template<typename T>
  BL_INLINE_NODEBUG T* glyph_data_as() const noexcept { return static_cast<T*>(glyph_data); }

  template<typename T>
  BL_INLINE_NODEBUG T* placement_data_as() const noexcept { return static_cast<T*>(placement_data); }

  //! Sets the pointer and stride for a contiguous array of glyph IDs. Set `size` to the number of entries.
  BL_INLINE_NODEBUG void set_glyph_data(const uint32_t* glyph_data) noexcept { set_glyph_data(glyph_data, intptr_t(sizeof(uint32_t))); }

  //! Sets the pointer to the first glyph ID and the signed byte stride. `advance` must fit in `int8_t`.
  //! Set `size` to the number of entries.
  BL_INLINE_NODEBUG void set_glyph_data(const void* data, intptr_t advance) noexcept {
    this->glyph_data = const_cast<void*>(data);
    this->glyph_advance = int8_t(advance);
  }

  BL_INLINE_NODEBUG void reset_glyph_id_data() noexcept {
    this->glyph_data = nullptr;
    this->glyph_advance = 0;
  }

  //! Sets the pointer and stride for a contiguous array of placement records. `sizeof(T)` must fit in `int8_t`.
  //! Set `placement_type` to match the record format.
  template<typename T>
  BL_INLINE_NODEBUG void set_placement_data(const T* data) noexcept {
    set_placement_data(data, sizeof(T));
  }

  //! Sets the pointer to the first placement record and the signed byte stride. `advance` must fit in `int8_t`.
  //! Set `placement_type` to match the record format.
  BL_INLINE_NODEBUG void set_placement_data(const void* data, intptr_t advance) noexcept {
    this->placement_data = const_cast<void*>(data);
    this->placement_advance = int8_t(advance);
  }

  BL_INLINE_NODEBUG void reset_placement_data() noexcept {
    this->placement_data = nullptr;
    this->placement_advance = 0;
  }

  //! \}
#endif
};

//! \}

//! \name BLGlyphRun - C++ API
//! \{

#ifdef __cplusplus
//! A helper to iterate over a \ref BLGlyphRun.
//!
//! Advances through glyph IDs and placement records using their byte strides.
//!
//! The following example reads glyph IDs and placement records from a positioned run.
//!
//! ```cpp
//! void inspect_positioned_glyph_run(const BLGlyphRun& glyph_run) noexcept {
//!   BLGlyphRunIterator it(glyph_run);
//!   if (!it.has_placement())
//!     return;
//!
//!   while (!it.at_end()) {
//!     [[maybe_unused]] BLGlyphId glyph_id = it.glyph_id();
//!
//!     switch (glyph_run.placement_type) {
//!       case BL_GLYPH_PLACEMENT_TYPE_ADVANCE_OFFSET: {
//!         [[maybe_unused]] const BLGlyphPlacement& placement = it.placement<BLGlyphPlacement>();
//!         // Use `glyph_id`, `placement.placement`, and `placement.advance`.
//!         break;
//!       }
//!       case BL_GLYPH_PLACEMENT_TYPE_DESIGN_UNITS:
//!       case BL_GLYPH_PLACEMENT_TYPE_USER_UNITS:
//!       case BL_GLYPH_PLACEMENT_TYPE_ABSOLUTE_UNITS: {
//!         [[maybe_unused]] const BLPoint& offset = it.placement<BLPoint>();
//!         // Use `glyph_id` and `offset`.
//!         break;
//!       }
//!     }
//!
//!     it.advance();
//!   }
//! }
//! ```
class BLGlyphRunIterator {
public:
  //! \name Members
  //! \{

  size_t index;
  size_t size;
  void* glyph_data;
  void* placement_data;
  intptr_t glyph_advance;
  intptr_t placement_advance;

  //! \}

  //! \name Construction & Destruction
  //! \{

  BL_INLINE BLGlyphRunIterator() noexcept { reset(); }
  BL_INLINE explicit BLGlyphRunIterator(const BLGlyphRun& glyph_run) noexcept { reset(glyph_run); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE void reset() noexcept {
    index = 0;
    size = 0;
    glyph_data = nullptr;
    placement_data = nullptr;
    glyph_advance = 0;
    placement_advance = 0;
  }

  BL_INLINE void reset(const BLGlyphRun& glyph_run) noexcept {
    index = 0;
    size = glyph_run.size;
    glyph_data = glyph_run.glyph_data;
    placement_data = glyph_run.placement_data;
    glyph_advance = glyph_run.glyph_advance;
    placement_advance = glyph_run.placement_advance;
  }

  //! \}

  //! \name Accessors
  //! \{

  BL_INLINE_NODEBUG bool is_empty() const noexcept { return size == 0; }
  BL_INLINE_NODEBUG bool at_end() const noexcept { return index == size; }

  //! Tests whether the placement pointer is non-null. Consult \ref BLGlyphRun::placement_type for the record format.
  BL_INLINE_NODEBUG bool has_placement() const noexcept { return placement_data != nullptr; }

  //! Returns the current glyph ID. Call only while the iterator is on a glyph.
  BL_INLINE_NODEBUG BLGlyphId glyph_id() const noexcept { return *static_cast<const BLGlyphId*>(glyph_data); }

  //! Returns the current placement record. Call while the iterator is on a glyph with placement data and
  //! use the record type `T` specified by \ref BLGlyphRun::placement_type.
  template<typename T>
  BL_INLINE_NODEBUG const T& placement() const noexcept { return *static_cast<const T*>(placement_data); }

  //! \}

  //! \name Iterator Interface
  //! \{

  BL_INLINE void advance() noexcept {
    BL_ASSERT(!at_end());

    index++;
    glyph_data = static_cast<uint8_t*>(glyph_data) + glyph_advance;
    placement_data = static_cast<uint8_t*>(placement_data) + placement_advance;
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_GLYPH_RUN_H_INCLUDED
