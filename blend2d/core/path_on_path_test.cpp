// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/axl/math_p.h>
#include <blend2d/core/path_on_path.h>
#include <blend2d/core/var.h>
#include <blend2d/geometry/bezier_p.h>

namespace bl::PathOnPathTests {

static bool contains_vertex(const BLPath& path, const BLPoint& expected, double tolerance = 1e-8) noexcept {
  for (size_t i = 0; i < path.vertex_count(); i++) {
    BLPoint d = path.vertex_data()[i] - expected;
    if (bl_abs(d.x) <= tolerance && bl_abs(d.y) <= tolerance) {
      return true;
    }
  }
  return false;
}

static bool same_controls(const BLPath& a, const BLPath& b) noexcept {
  size_t size = a.control_data_size();
  return size == b.control_data_size() && memcmp(a.control_data_rev() - size, b.control_data_rev() - size, size) == 0;
}

TEST_CASE(core_path_on_path_origin) {
  BLPath source;
  EXPECT_OK(source.move_to(-20, 5));
  EXPECT_OK(source.conic_to(10, -5, 25, 5, 0.75));
  EXPECT_OK(source.cubic_to(30, 20, 50, 25, 60, 5));
  EXPECT_OK(source.close());

  BLPath spine;
  EXPECT_OK(spine.move_to(10, 20));
  EXPECT_OK(spine.line_to(10, 20));
  EXPECT_OK(spine.line_to(10, 70));
  EXPECT_OK(spine.line_to(10, 70));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));
  EXPECT_TRUE(effect.spine().equals(spine));
  EXPECT_OK(spine.set_vertex_at(0, BLPoint(30, 20)));
  EXPECT_EQ(effect.spine().vertex_data()[0], BLPoint(10, 20));

  BLPoint origin(7, -3);
  BLPath unshifted, shifted;
  EXPECT_OK(effect.apply(unshifted, source));
  EXPECT_OK(effect.apply(shifted, source, origin));
  EXPECT_TRUE(same_controls(source, unshifted));
  EXPECT_TRUE(same_controls(source, shifted));

  for (size_t i = 0; i < source.vertex_count(); i++) {
    BLPoint p = source.vertex_data()[i];
    BLPoint expected(10 - p.y, 20 + p.x);
    EXPECT_EQ(unshifted.vertex_data()[i], expected);
    EXPECT_EQ(shifted.vertex_data()[i], expected + BLPoint(-origin.y, origin.x));
  }

  BLPath appended(source);
  BLPath expected(source);
  EXPECT_OK(expected.add_path(shifted));
  EXPECT_OK(effect.apply(appended, appended, origin));
  EXPECT_TRUE(appended.equals(expected));
}

TEST_CASE(core_path_on_path_curved_spine) {
  // A rational conic describes a circle quadrant with known arc length and midpoint.
  BLPath spine;
  EXPECT_OK(spine.move_to(100, 0));
  EXPECT_OK(spine.conic_to(100, 100, 0, 100, Math::kSQRT_0p5));

  double length = Math::kPI * 50;
  BLPath source;
  EXPECT_OK(source.move_to(0, 0));
  EXPECT_OK(source.line_to(length * 0.5, 0));
  EXPECT_OK(source.line_to(length, 0));
  EXPECT_OK(source.close());

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));
  BLPath end;
  EXPECT_OK(effect.apply(end, source));

  uint32_t flags;
  EXPECT_OK(end.get_info_flags(&flags));
  EXPECT_TRUE((flags & BL_PATH_FLAG_QUADS) != 0);
  EXPECT_TRUE(contains_vertex(end, BLPoint(100 * Math::kSQRT_0p5, 100 * Math::kSQRT_0p5), 0.1));
  EXPECT_TRUE(contains_vertex(end, BLPoint(0, 100), 0.1));
  EXPECT_EQ(end.control_data_rev()[-ptrdiff_t(end.control_data_size())], uint8_t(BL_PATH_CMD_CLOSE));

  // Reuse the same prepared spine to place a point half way around the quadrant, five units inward.
  BLPath probe, placed;
  EXPECT_OK(probe.move_to(0, 0));
  EXPECT_OK(effect.apply(placed, probe, BLPoint(length * 0.5, 5)));
  EXPECT_TRUE(contains_vertex(placed, BLPoint(95 * Math::kSQRT_0p5, 95 * Math::kSQRT_0p5), 0.1));

  BLPath expected(source);
  EXPECT_OK(expected.add_path(end));
  EXPECT_OK(effect.apply(source, source));
  EXPECT_TRUE(source.equals(expected));
}

TEST_CASE(core_path_on_path_approximation_options) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.quad_to(60, -80, 120, 0));

  BLPath source;
  EXPECT_OK(source.move_to(0, 0));
  EXPECT_OK(source.line_to(200, 0));

  BLApproximationOptions options = bl_default_approximation_options;
  BLPathOnPath fine, coarse, tight_angle;
  options.simplify_tolerance = 0.005f;
  EXPECT_OK(fine.create(spine, options));
  options.simplify_tolerance = 4.0f;
  EXPECT_OK(coarse.create(spine, options));
  options.offset_parameter = 0.08f;
  EXPECT_OK(tight_angle.create(spine, options));

  // The quad spine uses the same preparation for both tolerances, so this checks fitting at apply time.
  BLPath fine_path, coarse_path, tight_angle_path;
  EXPECT_OK(fine.apply(fine_path, source));
  EXPECT_OK(coarse.apply(coarse_path, source));
  EXPECT_GT(fine_path.vertex_count(), coarse_path.vertex_count());

  // A tighter angle bound produces more spans on the prepared spine.
  EXPECT_OK(tight_angle.apply(tight_angle_path, source));
  EXPECT_GT(tight_angle_path.vertex_count(), coarse_path.vertex_count());

  options.offset_parameter = 0.0f;
  EXPECT_EQ(fine.create(spine, options), BL_ERROR_INVALID_VALUE);
  BLPath repeated;
  EXPECT_OK(fine.apply(repeated, source));
  EXPECT_TRUE(repeated.equals(fine_path));

  // A move-only source isolates the effect of simplifying a cubic spine during create().
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.cubic_to(80, -100, 40, 120, 120, 0));
  options = bl_default_approximation_options;
  options.simplify_tolerance = 0.005f;
  EXPECT_OK(fine.create(spine, options));
  options.simplify_tolerance = 4.0f;
  EXPECT_OK(coarse.create(spine, options));

  BLPath probe, fine_probe, coarse_probe;
  EXPECT_OK(probe.move_to(60, 0));
  EXPECT_OK(fine.apply(fine_probe, probe));
  EXPECT_OK(coarse.apply(coarse_probe, probe));
  EXPECT_FALSE(fine_probe.equals(coarse_probe));
}

TEST_CASE(core_path_on_path_spine_boundaries) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(5, 0));
  EXPECT_OK(spine.line_to(5, 0.125));
  EXPECT_OK(spine.move_to(30, 10));
  EXPECT_OK(spine.line_to(230, 10));

  // The short vertical span would fall between the sampling positions on either source line.
  BLPath source;
  EXPECT_OK(source.move_to(200, 2));
  EXPECT_OK(source.line_to(0, 2));
  EXPECT_OK(source.line_to(200, 2));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));
  BLPath end;
  EXPECT_OK(effect.apply(end, source));
  EXPECT_TRUE(contains_vertex(end, BLPoint(5, 2)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(3, 0)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(3, 0.125)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(30, 12)));

  // A collinear quadratic reverses direction halfway along the spine.
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.quad_to(100, 0, 0, 0));
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(25, 2));
  EXPECT_OK(source.line_to(75, 2));
  EXPECT_OK(effect.create(spine));
  EXPECT_OK(end.clear());
  EXPECT_OK(effect.apply(end, source));
  EXPECT_TRUE(contains_vertex(end, BLPoint(25, 2)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(50, 2)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(48, 0)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(50, -2)));
  EXPECT_TRUE(contains_vertex(end, BLPoint(25, -2)));

  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(75, 2));
  EXPECT_OK(source.line_to(25, 2));
  EXPECT_OK(end.clear());
  EXPECT_OK(effect.apply(end, source));
  EXPECT_TRUE(contains_vertex(end, BLPoint(48, 0)));
}

TEST_CASE(core_path_on_path_clip_source) {
  BLPath spine;
  EXPECT_OK(spine.move_to(100, 50));
  EXPECT_OK(spine.line_to(110, 50));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));

  BLPath source;
  EXPECT_OK(source.move_to(-3, 4));
  EXPECT_OK(source.line_to(15, 4));
  BLPoint origin(1, -2);

  BLPath extended, clipped, expected;
  EXPECT_OK(effect.apply(extended, source, origin));
  EXPECT_EQ(extended.vertex_data()[0], BLPoint(98, 52));
  EXPECT_EQ(extended.vertex_data()[1], BLPoint(116, 52));
  EXPECT_OK(effect.apply(clipped, source, origin, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_OK(expected.move_to(100, 52));
  EXPECT_OK(expected.line_to(110, 52));
  EXPECT_TRUE(clipped.equals(expected));

  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(1, 0));
  EXPECT_OK(source.cubic_to(2, 4, 3, 5, 4, 0));
  EXPECT_OK(source.conic_to(6, -2, 8, 0, 0.7));
  EXPECT_OK(clipped.clear());
  EXPECT_OK(effect.apply(clipped, source, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_TRUE(same_controls(clipped, source));

  // A curve can leave the interval and reenter even when both its endpoints are inside.
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(2, 0));
  EXPECT_OK(source.quad_to(22, 10, 2, 20));
  EXPECT_OK(clipped.clear());
  EXPECT_OK(effect.apply(clipped, source, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  uint32_t flags;
  EXPECT_OK(clipped.get_info_flags(&flags));
  EXPECT_TRUE((flags & BL_PATH_FLAG_MULTIPLE) != 0);
  EXPECT_TRUE((flags & BL_PATH_FLAG_QUADS) != 0);
  BLBox bounds;
  EXPECT_OK(clipped.get_ink_bounding_box(&bounds));
  EXPECT_EQ(bounds.x1, 110.0);

  // Appending a fully clipped source leaves the destination intact.
  EXPECT_OK(effect.apply(expected, source, BLPoint(20, 0), BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_EQ(expected.vertex_count(), 2u);
  EXPECT_OK(effect.reset());
  EXPECT_OK(effect.apply(expected, source, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_EQ(expected.vertex_count(), 2u);
}

TEST_CASE(core_path_on_path_disconnected_spine) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.move_to(50, 50)); // A move-only figure contributes no length.
  EXPECT_OK(spine.move_to(30, 10));
  EXPECT_OK(spine.line_to(40, 10));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));

  BLPath source, out, expected;
  EXPECT_OK(source.move_to(25, 2));
  EXPECT_OK(source.line_to(-5, 2));
  EXPECT_OK(effect.apply(out, source));
  EXPECT_OK(expected.move_to(45, 12));
  EXPECT_OK(expected.line_to(40, 12));
  EXPECT_OK(expected.line_to(30, 12));
  EXPECT_OK(expected.move_to(10, 2));
  EXPECT_OK(expected.line_to(0, 2));
  EXPECT_OK(expected.line_to(-5, 2));
  EXPECT_TRUE(out.equals(expected));

  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(5, 2));
  EXPECT_OK(source.line_to(10, 2));
  EXPECT_OK(source.line_to(10, 4));
  EXPECT_OK(source.line_to(5, 4));
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.apply(out, source));
  EXPECT_TRUE(out.equals(source));

  EXPECT_OK(source.clear());
  EXPECT_OK(source.add_rect(-2, -4, 24, 8));
  EXPECT_OK(source.add_rect(8, -1, 4, 2, BL_GEOMETRY_DIRECTION_CCW));
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.apply(out, source, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  BLBox bounds;
  EXPECT_OK(out.get_ink_bounding_box(&bounds));
  EXPECT_EQ(bounds, BLBox(0, -4, 40, 14));
  EXPECT_EQ(out.hit_test(BLPoint(5, 0), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);
  EXPECT_EQ(out.hit_test(BLPoint(9, 0), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_OUT);
  EXPECT_EQ(out.hit_test(BLPoint(20, 5), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_OUT);
  EXPECT_EQ(out.hit_test(BLPoint(31, 10), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_OUT);
  EXPECT_EQ(out.hit_test(BLPoint(35, 10), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);

  BLPathIterator it(out);
  size_t closes = 0;
  while (it.has_command()) {
    BLPathCmd cmd = it.command();
    closes += cmd == BL_PATH_CMD_CLOSE;
    it.advance_non_conic(cmd);
  }
  EXPECT_EQ(closes, 4u);

  // Cubic and conic contours also preserve the cut after simplification.
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(-2, 0));
  EXPECT_OK(source.cubic_to(5, -12, 15, -12, 22, 0));
  EXPECT_OK(source.conic_to(10, 8, -2, 0, 0.75));
  EXPECT_OK(source.close());
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.apply(out, source, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_EQ(out.hit_test(BLPoint(5, 0), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);
  EXPECT_EQ(out.hit_test(BLPoint(20, 5), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_OUT);
  EXPECT_EQ(out.hit_test(BLPoint(35, 10), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);

  // An off-curve control can cross the cut even though the contour only touches it.
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(8, 0));
  EXPECT_OK(source.quad_to(12, 2, 8, 4));
  EXPECT_OK(source.line_to(10, 4));
  EXPECT_OK(source.line_to(10, 6));
  EXPECT_OK(source.line_to(8, 6));
  EXPECT_OK(source.close());
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.apply(out, source));
  EXPECT_OK(out.get_vertex_bounding_box(&bounds));
  EXPECT_LE(bounds.x1, 10.0);

  // Coincident endpoints are still separate spine figures when separated by a Move.
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.move_to(10, 0));
  EXPECT_OK(spine.line_to(20, 0));
  EXPECT_OK(effect.create(spine));
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(5, 2));
  EXPECT_OK(source.line_to(15, 2));
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.apply(out, source));
  EXPECT_OK(expected.clear());
  EXPECT_OK(expected.move_to(5, 2));
  EXPECT_OK(expected.line_to(10, 2));
  EXPECT_OK(expected.move_to(10, 2));
  EXPECT_OK(expected.line_to(15, 2));
  EXPECT_TRUE(out.equals(expected));
}

TEST_CASE(core_path_on_path_corner_arcs) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.line_to(10, 10));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));
  constexpr double offsets[] = {-4.0, 0.0, 0.005, 4.0};
  constexpr bool directions[] = {true, false};
  for (double y : offsets) {
    for (bool forward : directions) {
      // Include a source vertex exactly at the join and approach it from both sides.
      BLPath source;
      EXPECT_OK(source.move_to(forward ? 5 : 15, 0));
      EXPECT_OK(source.line_to(10, 0));
      EXPECT_OK(source.line_to(forward ? 15 : 5, 0));

      BLPath end;
      EXPECT_OK(effect.apply(end, source, BLPoint(0, y)));

      BLPoint incoming(10, y);
      BLPoint outgoing(10 - y, 0);
      BLPathIterator it(end);
      EXPECT_EQ(it.command(), BL_PATH_CMD_MOVE);
      it.advance<BL_PATH_CMD_MOVE>();
      EXPECT_EQ(it.command(), BL_PATH_CMD_LINE);
      it.advance<BL_PATH_CMD_LINE>();
      if (y != 0.0) {
        EXPECT_EQ(it.command(), BL_PATH_CMD_CONIC);
        EXPECT_LE(bl_abs(it.weight() - Math::kSQRT_0p5), 1e-15);
        EXPECT_EQ(it.vertex(-1), forward ? incoming : outgoing);
        EXPECT_EQ(it.vertex(1), forward ? outgoing : incoming);

        BLPoint midpoint = Geometry::eval_conic_precise(it.vertex_ptr() - 1, it.weight(), BLPoint(0.5, 0.5));
        EXPECT_LE(bl_abs(midpoint.x - (10 - y * Math::kSQRT_0p5)), 1e-12);
        EXPECT_LE(bl_abs(midpoint.y - y * Math::kSQRT_0p5), 1e-12);
        it.advance<BL_PATH_CMD_CONIC>();
      }

      EXPECT_EQ(it.command(), BL_PATH_CMD_LINE);
      it.advance<BL_PATH_CMD_LINE>();
      EXPECT_FALSE(it.has_command());

      BLPath flat;
      EXPECT_OK(effect.apply(flat, source, BLPoint(0, y), BL_PATH_ON_PATH_FLAT_CORNERS));
      uint32_t info_flags;
      EXPECT_OK(flat.get_info_flags(&info_flags));
      EXPECT_EQ(info_flags & BL_PATH_FLAG_CONICS, 0u);
      if (bl_abs(y) == 4.0) {
        EXPECT_EQ(flat.vertex_count(), 4u);
        EXPECT_EQ(flat.control_data_size(), 4u);
        BLPathIterator flat_join(flat);
        flat_join.advance<BL_PATH_CMD_MOVE>();
        flat_join.advance<BL_PATH_CMD_LINE>();
        EXPECT_EQ(flat_join.command(), BL_PATH_CMD_LINE);
        EXPECT_EQ(flat_join.vertex(-1), forward ? incoming : outgoing);
        EXPECT_EQ(flat_join.vertex(0), forward ? outgoing : incoming);
      }
      else if (y == 0.0) {
        EXPECT_TRUE(flat.equals(end));
      }
    }
  }
}

TEST_CASE(core_path_on_path_source_curves) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.cubic_to(20, -40, 100, -40, 120, 0));

  BLPath source;
  EXPECT_OK(source.move_to(20, 10));
  EXPECT_OK(source.cubic_to(20, 30, 80, 30, 80, 10));
  EXPECT_OK(source.conic_to(50, -10, 20, 10, 0.75));
  EXPECT_OK(source.close());
  EXPECT_OK(source.move_to(50, 0));
  EXPECT_OK(source.quad_to(120, 0, 50, 0));

  BLPathOnPath effect;
  EXPECT_OK(effect.create(spine));
  BLPath end;
  EXPECT_OK(effect.apply(end, source));

  BLPath markers, warped_markers;
  EXPECT_OK(markers.move_to(20, 10));
  EXPECT_OK(markers.move_to(80, 10));
  EXPECT_OK(markers.move_to(85, 0));
  EXPECT_OK(effect.apply(warped_markers, markers));
  for (size_t i = 0; i < warped_markers.vertex_count(); i++) {
    EXPECT_TRUE(contains_vertex(end, warped_markers.vertex_data()[i]));
  }

  uint32_t flags;
  EXPECT_OK(end.get_info_flags(&flags));
  EXPECT_TRUE((flags & BL_PATH_FLAG_QUADS) != 0);
}

static size_t count_command(const BLPath& path, BLPathCmd cmd) noexcept {
  size_t count = 0;
  for (BLPathIterator it(path); it.has_command();) {
    count += it.command() == cmd;
    if (it.is_conic_to()) {
      it.advance<BL_PATH_CMD_CONIC>();
    }
    else {
      it.advance_non_conic(it.command());
    }
  }
  return count;
}

TEST_CASE(core_path_on_path_conic_limits) {
  constexpr double inf = Math::inf<double>();
  const double weights[] = {-inf, -5.0, -0.5, 0.0, inf, Math::nan<double>()};
  for (double w : weights) {
    BLPath conic, lines;
    EXPECT_OK(conic.move_to(0, 0));
    EXPECT_OK(conic.conic_to(10, 0, 10, 10, w));
    EXPECT_OK(lines.move_to(0, 0));
    if (!(w <= 0.0)) {
      EXPECT_OK(lines.line_to(10, 0));
    }
    EXPECT_OK(lines.line_to(10, 10));

    BLPathOnPath layout, reference;
    BLPath actual, expected;
    EXPECT_OK(layout.apply(actual, conic));
    EXPECT_TRUE(actual.equals(lines));

    BLPath affine;
    EXPECT_OK(affine.move_to(10, 10));
    EXPECT_OK(affine.line_to(10, 20));
    EXPECT_OK(layout.create(affine));
    EXPECT_OK(actual.clear());
    EXPECT_OK(layout.apply(actual, conic, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
    EXPECT_OK(layout.apply(expected, lines));
    EXPECT_TRUE(actual.equals(expected));

    EXPECT_OK(layout.create(conic));
    EXPECT_TRUE(same_controls(layout.spine(), conic));
    EXPECT_OK(reference.create(lines));
    BLPath probe;
    EXPECT_OK(probe.move_to(-1, 2));
    EXPECT_OK(probe.line_to(25, 2));
    EXPECT_OK(actual.clear());
    EXPECT_OK(expected.clear());
    EXPECT_OK(layout.apply(actual, probe, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
    EXPECT_OK(reference.apply(expected, probe, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
    EXPECT_TRUE(actual.equals(expected));

    EXPECT_OK(actual.clear());
    EXPECT_OK(expected.clear());
    EXPECT_OK(layout.apply(actual, conic, BLPoint(3, -1)));
    EXPECT_OK(layout.apply(expected, lines, BLPoint(3, -1)));
    EXPECT_TRUE(actual.equals(expected));
  }
}

TEST_CASE(core_path_on_path_corner_touches) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.line_to(10, 10));
  BLPathOnPath layout;
  EXPECT_OK(layout.create(spine));

  BLPath source, out;
  EXPECT_OK(source.move_to(5, -4));
  EXPECT_OK(source.quad_to(15, -4, 5, -4));
  EXPECT_OK(source.move_to(10, -2));
  EXPECT_OK(source.line_to(10, -4));
  EXPECT_OK(source.line_to(5, -4));
  EXPECT_OK(source.line_to(10, -4));
  EXPECT_OK(source.close());
  EXPECT_OK(layout.apply(out, source));
  EXPECT_EQ(count_command(out, BL_PATH_CMD_CONIC), 0u);
  BLBox bounds;
  EXPECT_OK(out.get_vertex_bounding_box(&bounds));
  EXPECT_EQ(bounds, BLBox(5, -4, 10, -2));

  // Crossing at the starting vertex must still emit a round join on close.
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(10, -4));
  EXPECT_OK(source.line_to(15, -5));
  EXPECT_OK(source.line_to(5, -5));
  EXPECT_OK(source.close());
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, source));
  EXPECT_EQ(count_command(out, BL_PATH_CMD_CONIC), 2u);
  EXPECT_EQ(out.vertex_data()[0], out.vertex_data()[out.vertex_count() - 1]);

  // A vertical edge starting exactly at a figure cut belongs with the rest of the figure.
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.move_to(100, 0));
  EXPECT_OK(spine.line_to(110, 0));
  EXPECT_OK(layout.create(spine));
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(10, 4));
  EXPECT_OK(source.line_to(10, 2));
  EXPECT_OK(source.line_to(5, 2));
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, source));
  EXPECT_TRUE(out.equals(source));
}

TEST_CASE(core_path_on_path_curve_cuts) {
  BLPath spine;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(spine.move_to(1000, 0));
  EXPECT_OK(spine.line_to(1010, 0));
  BLPathOnPath layout;
  EXPECT_OK(layout.create(spine));

  // This cubic reaches its maximum X of 9.995 at t = 1/4. Simplifying before
  // splitting at the extremum used to create an extra contour at X = 1000.
  BLPath source, out;
  EXPECT_OK(source.move_to(9.745, 0));
  EXPECT_OK(source.cubic_to(10.4325, 10, 9.620, 20, 8.3075, 30));
  EXPECT_OK(layout.apply(out, source));
  EXPECT_EQ(count_command(out, BL_PATH_CMD_MOVE), 1u);
  EXPECT_TRUE(contains_vertex(out, BLPoint(9.995, 7.5)));
  EXPECT_EQ(out.vertex_data()[out.vertex_count() - 1], BLPoint(8.3075, 30));
  EXPECT_OK(source.close());
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, source));
  EXPECT_EQ(count_command(out, BL_PATH_CMD_CLOSE), 1u);

  // The actual intersection Y must be independent of simplification tolerance.
  BLApproximationOptions options = bl_default_approximation_options;
  options.simplify_tolerance = 4.0f;
  EXPECT_OK(layout.create(spine, options));
  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(0, 0));
  EXPECT_OK(source.cubic_to(0, 8, 0, 16, 16, 24));
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, source, BLPoint(8, 0)));
  EXPECT_TRUE(contains_vertex(out, BLPoint(10, 12)));
  EXPECT_TRUE(contains_vertex(out, BLPoint(1000, 12)));

  EXPECT_OK(source.clear());
  EXPECT_OK(source.move_to(16, 0));
  EXPECT_OK(source.conic_to(8, 24, 0, 0, 0.5));
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, source, BLPoint(2, 0)));
  EXPECT_TRUE(contains_vertex(out, BLPoint(1000, 8)));
  EXPECT_TRUE(contains_vertex(out, BLPoint(10, 8)));
}

TEST_CASE(core_path_on_path_clip_components) {
  BLPath spine, source, out;
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(10, 0));
  BLPathOnPath layout;
  EXPECT_OK(layout.create(spine));

  // Clipping the connecting stem of a C leaves two separately strokeable rectangles.
  EXPECT_OK(source.move_to(-10, 0));
  EXPECT_OK(source.line_to(15, 0));
  EXPECT_OK(source.line_to(15, 2));
  EXPECT_OK(source.line_to(-5, 2));
  EXPECT_OK(source.line_to(-5, 8));
  EXPECT_OK(source.line_to(15, 8));
  EXPECT_OK(source.line_to(15, 10));
  EXPECT_OK(source.line_to(-10, 10));
  EXPECT_OK(source.close());
  BLPath reversed;
  EXPECT_OK(reversed.add_reversed_path(source));
  const BLPath* inputs[] = {&source, &reversed};
  for (const BLPath* input : inputs) {
    EXPECT_OK(out.clear());
    EXPECT_OK(layout.apply(out, *input, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE | BL_PATH_ON_PATH_FLAT_CORNERS));
    EXPECT_EQ(count_command(out, BL_PATH_CMD_CLOSE), 2u);
    EXPECT_EQ(count_command(out, BL_PATH_CMD_MOVE), 2u);
    EXPECT_EQ(out.hit_test(BLPoint(5, 1), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);
    EXPECT_EQ(out.hit_test(BLPoint(5, 5), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_OUT);
    EXPECT_EQ(out.hit_test(BLPoint(5, 9), BL_FILL_RULE_NON_ZERO), BL_HIT_TEST_IN);
    for (BLPathIterator it(out); it.has_command(); it.advance_non_conic(it.command())) {
      if (it.is_line_to()) {
        EXPECT_LE(bl_abs(it.vertex(-1).y - it.vertex(0).y), 2.0);
      }
    }
  }
}

TEST_CASE(core_path_on_path_spine_accuracy) {
  BLPath spine, probes, out;
  EXPECT_OK(spine.move_to(100, 0));
  EXPECT_OK(spine.conic_to(100, 100, 0, 100, Math::kSQRT_0p5));
  BLPathOnPath layout;
  EXPECT_OK(layout.create(spine));
  for (int i = 0; i <= 100; i++) {
    EXPECT_OK(probes.move_to(double(i) * Math::kPI * 0.5, 100));
  }
  EXPECT_OK(layout.apply(out, probes));
  for (size_t i = 0; i < out.vertex_count(); i++) {
    EXPECT_LE(Geometry::magnitude(out.vertex_data()[i]), 0.05);
  }

  // The turning point of a collinear conic is weight-dependent. It must
  // contribute both legs even when the start and end coincide.
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.conic_to(30, 0, 0, 0, 0.5));
  EXPECT_OK(layout.create(spine));
  EXPECT_OK(probes.clear());
  EXPECT_OK(probes.move_to(0, 0));
  EXPECT_OK(probes.line_to(40, 0));
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, probes, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_TRUE(contains_vertex(out, BLPoint(10, 0)));
  EXPECT_EQ(out.vertex_data()[out.vertex_count() - 1], BLPoint(0, 0));

  // Collinear lines are one affine region, even with clipping enabled.
  EXPECT_OK(spine.clear());
  EXPECT_OK(spine.move_to(0, 0));
  EXPECT_OK(spine.line_to(5, 0));
  EXPECT_OK(spine.line_to(10, 0));
  EXPECT_OK(layout.create(spine));
  EXPECT_OK(probes.clear());
  EXPECT_OK(probes.move_to(1, 0));
  EXPECT_OK(probes.cubic_to(2, 3, 7, 4, 9, 0));
  EXPECT_OK(out.clear());
  EXPECT_OK(layout.apply(out, probes, BLPoint{}, BL_PATH_ON_PATH_CLIP_SOURCE));
  EXPECT_TRUE(out.equals(probes));

  BLApproximationOptions options = bl_default_approximation_options;
  options.offset_parameter = 1e-6f;
  BLPath excessive;
  EXPECT_OK(excessive.move_to(0, 0));
  EXPECT_OK(excessive.quad_to(100, 0, 100, 100));
  EXPECT_EQ(layout.create(excessive, options), BL_ERROR_DATA_TOO_LARGE);
  EXPECT_TRUE(layout.spine().equals(spine));
}

TEST_CASE(core_path_on_path_lifetime_and_errors) {
  BLPathOnPath effect;
  BLPath out;
  EXPECT_TRUE(effect.is_empty());
  EXPECT_OK(effect.apply(out, BLPath()));
  EXPECT_TRUE(out.is_empty());

  BLPath source;
  EXPECT_OK(source.move_to(12.125, 3.14));
  EXPECT_OK(source.line_to(43.19, -10.73));
  BLPath spine;
  EXPECT_OK(spine.move_to(3, 7));
  EXPECT_OK(spine.line_to(3, 7));
  EXPECT_OK(effect.apply(out, source));
  EXPECT_TRUE(out.equals(source));
  EXPECT_OK(out.clear());
  EXPECT_OK(effect.create(spine));
  EXPECT_FALSE(effect.is_empty());

  BLPathOnPath copy(effect);
  BLPathOnPath moved(static_cast<BLPathOnPath&&>(copy));
  EXPECT_TRUE(copy.is_empty());
  EXPECT_OK(effect.reset());
  EXPECT_TRUE(effect.is_empty());

  BLVar generic(moved);
  EXPECT_TRUE(generic.is_path_on_path());
  EXPECT_TRUE(moved.spine().equals(spine));
  BLPoint origin(-3, 4);
  BLPath translated;
  EXPECT_OK(translated.add_path(source, origin));
  EXPECT_OK(moved.apply(out, source, origin));
  EXPECT_TRUE(out.equals(translated));

  EXPECT_EQ(moved.apply(out, source, BLPoint(Math::inf<double>(), 0)), BL_ERROR_INVALID_VALUE);
  EXPECT_TRUE(out.equals(translated));

  BLPath invalid;
  BLPoint* vertices;
  uint8_t* controls;
  EXPECT_OK(invalid.add_uninitialized(1, 2, &vertices, &controls));
  vertices[0] = BLPoint(0, 0);
  controls[-1] = BL_PATH_CMD_MOVE;
  controls[-2] = BL_PATH_CMD_CUBIC;
  EXPECT_EQ(moved.create(invalid), BL_ERROR_CORRUPTED_PATH_DATA);
  EXPECT_TRUE(moved.spine().equals(spine));
  EXPECT_EQ(moved.apply(out, invalid), BL_ERROR_CORRUPTED_PATH_DATA);
  EXPECT_TRUE(out.equals(translated));

  EXPECT_OK(out.clear());
  EXPECT_OK(moved.apply(out, source));
  EXPECT_TRUE(out.equals(source));
  EXPECT_OK(moved.reset());
  EXPECT_OK(generic.reset());
}

} // {bl::PathOnPathTests}

#endif // BL_TEST
