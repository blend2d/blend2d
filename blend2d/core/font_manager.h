// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_FONT_MANAGER_H_INCLUDED
#define BLEND2D_CORE_FONT_MANAGER_H_INCLUDED

#include <blend2d/core/font.h>
#include <blend2d/core/object_layer.h>
#include <blend2d/core/string.h>

//! \addtogroup bl_c_api
//! \{

//! \name BLFontManager - C API
//! \{

//! \cond INTERNAL
//! Font manager [C API Virtual Function Table].
struct BLFontManagerVirt BL_INHERITS_FROM(BLObjectVirt) {BL_DEFINE_VIRT_BASE};

#if defined(__cplusplus)
//! Font manager [C API Impl].
struct BLFontManagerImpl {};
#endif // __cplusplus
//! \endcond

//! Font manager [C API].
struct BLFontManagerCore BL_INHERITS_FROM(BLObjectCore) {
  BL_DEFINE_OBJECT_VIRT(BLFontManager, bl::ObjectLayer::ObjectInfo<
    BL_OBJECT_TYPE_FONT_MANAGER,
    bl::ObjectLayer::ObjectMode::kDyn,
    bl::ObjectLayer::ObjectLayout::kUnknown>
  )
};

BL_EXTERN_C_BEGIN

BL_API BLResult BL_CDECL bl_font_manager_init(BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_init_move(BLFontManagerCore* self, BLFontManagerCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_init_weak(BLFontManagerCore* self, const BLFontManagerCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_init_new(BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_destroy(BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_reset(BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_assign_move(BLFontManagerCore* self, BLFontManagerCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_assign_weak(BLFontManagerCore* self, const BLFontManagerCore* other) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_create(BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_manager_get_face_count(const BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API size_t BL_CDECL bl_font_manager_get_family_count(const BLFontManagerCore* self) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_manager_has_face(const BLFontManagerCore* self, const BLFontFaceCore* face) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_add_face(BLFontManagerCore* self, const BLFontFaceCore* face) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_query_face_cstr(const BLFontManagerCore* self, const char* name, const BLFontQueryProperties* properties, BLFontFaceCore* out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_query_face_span(const BLFontManagerCore* self, const char* name, size_t size, const BLFontQueryProperties* properties, BLFontFaceCore* out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_query_faces_by_family_name_cstr(const BLFontManagerCore* self, const char* name, BLArrayCore* out) BL_NOEXCEPT_C;
BL_API BLResult BL_CDECL bl_font_manager_query_faces_by_family_name_span(const BLFontManagerCore* self, const char* name, size_t size, BLArrayCore* out) BL_NOEXCEPT_C;
BL_API bool BL_CDECL bl_font_manager_equals(const BLFontManagerCore* a, const BLFontManagerCore* b) BL_NOEXCEPT_C;

BL_EXTERN_C_END

//! \}
//! \}

//! \addtogroup bl_text
//! \{

//! \name BLFontManager - Structs
//! \{

//! Properties used by \ref BLFontManager to select a matching \ref BLFontFace.
//!
//! \sa BLFontManager.
struct BLFontQueryProperties {
  //! \name Members
  //! \{

  //! Font style.
  uint32_t style;
  //! Font weight. Zero selects the normal weight.
  uint32_t weight;
  //! Font stretch. Zero selects the normal stretch.
  uint32_t stretch;

  //! \}

#ifdef __cplusplus
  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG void reset() noexcept { *this = BLFontQueryProperties{}; }

  //! \}
#endif
};

//! \}

//! \name BLFontManager - C++ API
//! \{

#ifdef __cplusplus

//! Font manager [C++ API].
class BLFontManager final : public BLFontManagerCore {
public:
  //! \cond INTERNAL
  using IsDefaultField = bl::ObjectLayer::ByteField<uint32_t, BLObjectDetail::kPL0ByteIndex, 0xFF>;
  //! \endcond

  //! \name Construction & Destruction
  //! \{

  BL_INLINE_NODEBUG BLFontManager() noexcept { bl_font_manager_init(this); }
  BL_INLINE_NODEBUG BLFontManager(BLFontManager&& other) noexcept { bl_font_manager_init_move(this, &other); }
  BL_INLINE_NODEBUG BLFontManager(const BLFontManager& other) noexcept { bl_font_manager_init_weak(this, &other); }
  BL_INLINE_NODEBUG ~BLFontManager() noexcept { bl_font_manager_destroy(this); }

  //! \}

  //! \name Overloaded Operators
  //! \{

  BL_INLINE_NODEBUG BLFontManager& operator=(BLFontManager&& other) noexcept { bl_font_manager_assign_move(this, &other); return *this; }
  BL_INLINE_NODEBUG BLFontManager& operator=(const BLFontManager& other) noexcept { bl_font_manager_assign_weak(this, &other); return *this; }

  BL_INLINE_NODEBUG bool operator==(const BLFontManager& other) const noexcept { return  equals(other); }
  BL_INLINE_NODEBUG bool operator!=(const BLFontManager& other) const noexcept { return !equals(other); }

  //! \}

  //! \name Common Functionality
  //! \{

  BL_INLINE_NODEBUG BLResult reset() noexcept { return bl_font_manager_reset(this); }
  BL_INLINE_NODEBUG void swap(BLFontManager& other) noexcept { _d.swap(other._d); }

  BL_INLINE_NODEBUG BLResult assign(BLFontManager&& other) noexcept { return bl_font_manager_assign_move(this, &other); }
  BL_INLINE_NODEBUG BLResult assign(const BLFontManager& other) noexcept { return bl_font_manager_assign_weak(this, &other); }

  //! Returns whether the font manager uses a valid (allocated) implementation. Returns `false` when this is a default
  //! constructed font manager.
  [[nodiscard]] BL_INLINE_NODEBUG bool is_valid() const noexcept { return bl::ObjectLayer::get_byte_field<IsDefaultField>(this) == 0u; }

  [[nodiscard]] BL_INLINE_NODEBUG bool equals(const BLFontManager& other) const noexcept { return bl_font_manager_equals(this, &other); }

  //! \}

  //! \name Create Functionality
  //! \{

  BL_INLINE_NODEBUG BLResult create() noexcept { return bl_font_manager_create(this); }

  //! \}

  //! Returns the number of BLFontFace instances the font manager holds.
  [[nodiscard]] BL_INLINE_NODEBUG size_t face_count() const noexcept { return bl_font_manager_get_face_count(this); }

  //! Returns the number of unique font families the font manager holds.
  [[nodiscard]] BL_INLINE_NODEBUG size_t family_count() const noexcept { return bl_font_manager_get_family_count(this); }

  //! \name Face Management
  //! \{

  //! Tests whether the font manager contains a face that shares `face`'s implementation.
  [[nodiscard]] BL_INLINE_NODEBUG bool has_face(const BLFontFaceCore& face) const noexcept {
    return bl_font_manager_has_face(this, &face);
  }

  //! Adds a font `face` to the font manager.
  //!
  //! Returns \ref BL_SUCCESS if the face was added or the manager already contains a face with the same family
  //! name, style, and weight. In the duplicate case, the existing face is kept.
  //!
  //! Returns \ref BL_ERROR_FONT_NOT_INITIALIZED for an invalid face or \ref BL_ERROR_OUT_OF_MEMORY if allocation fails.
  BL_INLINE_NODEBUG BLResult add_face(const BLFontFaceCore& face) noexcept {
    return bl_font_manager_add_face(this, &face);
  }

  //! Finds the best face for family `name` using normal style, weight, and stretch, and writes it to `out`.
  //!
  //! If no face matches, resets `out` and returns \ref BL_ERROR_FONT_NO_MATCH.
  BL_INLINE_NODEBUG BLResult query_face(const char* name, BLFontFaceCore& out) const noexcept {
    return bl_font_manager_query_face_cstr(this, name, nullptr, &out);
  }

  //! \overload
  BL_INLINE_NODEBUG BLResult query_face(BLStringView name, BLFontFaceCore& out) const noexcept {
    return bl_font_manager_query_face_span(this, name.data(), name.size(), nullptr, &out);
  }

  //! Finds the best face for family `name` and the requested `properties`, and writes it to `out`.
  //!
  //! For ASCII case-insensitive family matches, closer casing takes precedence. The manager then ranks faces
  //! by style, weight, and stretch, in that order. If no face matches, resets `out` and returns
  //! \ref BL_ERROR_FONT_NO_MATCH.
  BL_INLINE_NODEBUG BLResult query_face(const char* name, const BLFontQueryProperties& properties, BLFontFaceCore& out) const noexcept {
    return bl_font_manager_query_face_cstr(this, name, &properties, &out);
  }

  //! \overload
  BL_INLINE_NODEBUG BLResult query_face(BLStringView name, const BLFontQueryProperties& properties, BLFontFaceCore& out) const noexcept {
    return bl_font_manager_query_face_span(this, name.data(), name.size(), &properties, &out);
  }

  //! Writes the faces for the exact family `name`, including case, to `out`.
  //!
  //! If no family matches, clears `out` and returns \ref BL_ERROR_FONT_NO_MATCH.
  BL_INLINE_NODEBUG BLResult query_faces_by_family_name(const char* name, BLArray<BLFontFace>& out) const noexcept {
    return bl_font_manager_query_faces_by_family_name_cstr(this, name, &out);
  }

  //! \overload
  BL_INLINE_NODEBUG BLResult query_faces_by_family_name(BLStringView name, BLArray<BLFontFace>& out) const noexcept {
    return bl_font_manager_query_faces_by_family_name_span(this, name.data(), name.size(), &out);
  }

  //! \}
};

#endif
//! \}

//! \}

#endif // BLEND2D_CORE_FONT_MANAGER_H_INCLUDED
