// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_PATH_BOOLEAN_P_H_INCLUDED
#define BLEND2D_CORE_PATH_BOOLEAN_P_H_INCLUDED

#include <blend2d/axl/arena_allocator_p.h>
#include <blend2d/axl/arena_vector_p.h>
#include <blend2d/core/path_p.h>
#include <blend2d/geometry/snap_round_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

namespace bl::PathBoolean {

//! How far control points can be from a straight line for the curve to be on it, in pixels of the snap rounding grid.
static constexpr double kMaxFoldError = 0.1;

//! Appends all curves of a path to `dst`, open figures are closed by a line.
//!
//! Conics with a very small or large weight are split into several ones, as their times would not be precise enough.
//!
//! Curves that turn back on a straight line, up to `fold_tolerance`, are replaced by lines. The parts of such a curve
//! cover each other, and flattening would split each of them at other points, which then round to different pixels and
//! leave tiny figures. All but the last of these lines are at the end of `dst`, so curves of a figure don't have to be
//! consecutive.
//!
//! Fails with `BL_ERROR_INVALID_GEOMETRY` if the path is malformed, or if it has a coordinate that isn't finite or that is
//! further than `max_coordinate` from zero.
[[nodiscard]]
BL_HIDDEN BLResult read_curves(
  ArenaAllocator* allocator,
  ArenaVector<Geometry::SnapRound::Curve>& dst,
  BLPathView view,
  double fold_tolerance,
  double max_coordinate) noexcept;

//! Combines the areas of two paths, and appends the result to `dst`.
//!
//! `tolerance` is the size of the snap rounding grid, in units of the paths. All arguments must be valid.
[[nodiscard]]
BL_HIDDEN BLResult combine_paths(
  BLPathCore* dst,
  BLPathView a,
  BLPathView b,
  BLBooleanOp op,
  BLFillRule a_fill_rule,
  BLFillRule b_fill_rule,
  double tolerance) noexcept;

} // {bl::PathBoolean}

//! \}
//! \endcond

#endif // BLEND2D_CORE_PATH_BOOLEAN_P_H_INCLUDED
