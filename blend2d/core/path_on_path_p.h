// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_PATH_ON_PATH_P_H_INCLUDED
#define BLEND2D_CORE_PATH_ON_PATH_P_H_INCLUDED

#include <blend2d/core/object_layer_p.h>
#include <blend2d/core/path_on_path.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl { struct PathOnPathPrivateImpl; }

namespace bl::PathOnPathDetail {
BLResult free_object(PathOnPathPrivateImpl* impl) noexcept;
} // {bl::PathOnPathDetail}

namespace bl {

template<>
struct ObjectDispatchInfo<BLPathOnPathCore> {
  using ImplType = PathOnPathPrivateImpl;

  static constexpr bool kHasInitSSO = false;

  static BL_INLINE BLResult free_object(BLPathOnPathCore*, ImplType* impl) noexcept {
    return PathOnPathDetail::free_object(impl);
  }
};

} // {bl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_PATH_ON_PATH_P_H_INCLUDED
