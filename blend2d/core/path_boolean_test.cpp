// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/core/matrix.h>
#include <blend2d/core/path_boolean_p.h>
#include <blend2d/core/path_boolean_test_p.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/geometry/commons_p.h>

#include <stdlib.h>

#include <initializer_list>

// bl::PathBoolean - Tests
// =======================

namespace bl::PathBoolean::Tests {

using Geometry::SnapRound::Curve;
using Geometry::SnapRound::CurveType;

static constexpr double kFoldTolerance = 0.001;

static BLResult read_path(ArenaAllocator& allocator, ArenaVector<Curve>& dst, const BLPath& path) noexcept {
  return read_curves(&allocator, dst, path.view(), kFoldTolerance, 1e12);
}

static uint32_t count_curves(const ArenaVector<Curve>& curves, CurveType type) noexcept {
  uint32_t count = 0;
  for (const Curve& curve : curves) {
    count += curve.type == type;
  }
  return count;
}

TEST_CASE(path_boolean_read_folded_curves) {
  // All control points are on the line from (20, 100) to (100, 60).
  TEST_LOG("Curves that turn back on a line are replaced by lines");
  {
    ArenaAllocator allocator(1024);
    ArenaVector<Curve> curves;
    BLPath path;
    path.move_to(60, 80);
    path.quad_to(20, 100, 100, 60);
    path.line_to(100, 100);
    path.close();

    EXPECT_OK(read_path(allocator, curves, path));
    EXPECT_EQ(curves.size(), 4u);
    EXPECT_EQ(count_curves(curves, CurveType::kLine), 4u);

    // The last line replaces the curve, the ones before it are at the end.
    EXPECT_EQ(curves[3].first(), BLPoint(60, 80));
    EXPECT_EQ(curves[3].last(), curves[0].first());
    EXPECT_EQ(curves[0].last(), BLPoint(100, 60));
    EXPECT_LT(curves[3].last().x, 60.0);
  }

  {
    ArenaAllocator allocator(1024);
    ArenaVector<Curve> curves;
    BLPath path;
    path.move_to(60, 80);
    path.cubic_to(0, 110, 140, 40, 80, 70);
    path.line_to(100, 100);
    path.close();

    EXPECT_OK(read_path(allocator, curves, path));
    EXPECT_EQ(curves.size(), 5u);
    EXPECT_EQ(count_curves(curves, CurveType::kLine), 5u);
    EXPECT_EQ(curves[3].first(), BLPoint(60, 80));
    EXPECT_EQ(curves[3].last(), curves[4].first());
    EXPECT_EQ(curves[4].last(), curves[0].first());
    EXPECT_EQ(curves[0].last(), BLPoint(80, 70));
  }

  {
    ArenaAllocator allocator(1024);
    ArenaVector<Curve> curves;
    BLPath path;
    path.move_to(60, 80);
    path.conic_to(20, 100, 100, 60, 0.5);
    path.line_to(100, 100);
    path.close();

    EXPECT_OK(read_path(allocator, curves, path));
    EXPECT_EQ(curves.size(), 4u);
    EXPECT_EQ(count_curves(curves, CurveType::kLine), 4u);
    EXPECT_EQ(curves[3].first(), BLPoint(60, 80));
    EXPECT_EQ(curves[3].last(), curves[0].first());
    EXPECT_EQ(curves[0].last(), BLPoint(100, 60));
    EXPECT_LT(curves[3].last().x, 60.0);
  }

  TEST_LOG("Other curves are kept");
  {
    ArenaAllocator allocator(1024);
    ArenaVector<Curve> curves;
    BLPath path;
    path.move_to(0, 0);
    path.quad_to(10, 5, 20, 10);          // Straight, but doesn't turn back.
    path.quad_to(60, 10, 10, 11);         // Turns back, but not on a line.
    path.cubic_to(20, 11, 30, 11, 40, 11);
    path.cubic_to(90, 0, -20, 0, 0, 0);
    path.conic_to(10, 5, 20, 10, 0.5);    // Straight as well.
    path.conic_to(60, 10, 0, 0, 2.0);

    EXPECT_OK(read_path(allocator, curves, path));
    EXPECT_EQ(curves.size(), 6u);
    EXPECT_EQ(count_curves(curves, CurveType::kConic), 2u);
    EXPECT_EQ(count_curves(curves, CurveType::kQuad), 2u);
    EXPECT_EQ(count_curves(curves, CurveType::kCubic), 2u);
  }
}

TEST_CASE(path_boolean_read_conics) {
  TEST_LOG("All weights are exact, also for large curves");
  const double sizes[] = { 1.0, 1e4, 1e8, 1e11 };
  const double weights[] = { 1e-300, 1e-17, 1e-9, 0.01, 0.125, 1.0 - 1e-9, 1.0, 1.0 + 1e-9, 8.0, 30.0, 1e9, 1e17, 1e155, 1.7e308 };

  for (double size : sizes) {
    for (double w : weights) {
      BLPath path;
      EXPECT_OK(path.move_to(-size, 0));
      EXPECT_OK(path.conic_to(0, size, size, 0, w));

      ArenaAllocator allocator(4096);
      ArenaVector<Curve> curves;
      EXPECT_EQ(read_path(allocator, curves, path), BL_SUCCESS);

      // The part `b` of the control point in a point on the conic is its height. With `a` and `c` for the ends it's
      // `b^2 = 4 * w^2 * a * c`, `a + b + c = 1`, and `x = c - a`. This is the solution for `b`.
      auto height_at = [&](double x) noexcept -> double {
        double v = bl_max((1.0 - x) * (1.0 + x), 0.0);
        double k = Math::sqrt(v) / w;
        return v / (1.0 + Math::sqrt(x * x + k * k));
      };

      double max_error = 0.0;
      BLPoint last(-size, 0);

      for (const Curve& curve : curves) {
        if (curve.type != CurveType::kConic) {
          continue;
        }

        EXPECT_EQ(curve.first(), last);
        last = curve.last();

        EXPECT_GE(curve.w, 0.125);
        EXPECT_LE(curve.w, 8.0);

        for (uint32_t i = 0; i <= 32; i++) {
          BLPoint p = Geometry::eval_conic_precise(curve.vtx, curve.w, BLPoint(i / 32.0, i / 32.0));
          max_error = bl_max(max_error, bl_abs(p.y / size - height_at(p.x / size)));
        }
      }

      // Most of it is from the limit for weights.
      EXPECT_LT(max_error, 2e-14).message("size=%g weight=%g error=%g", size, w, max_error);
      EXPECT_EQ(last, BLPoint(size, 0));

      // Only the last one closes the figure.
      EXPECT_EQ(count_curves(curves, CurveType::kLine), 1u);
      if (w >= 0.125 && w <= 8.0) {
        EXPECT_EQ(curves.size(), 2u);
      }
    }
  }
}

static constexpr BLFillRule kFillRules[] = { BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD };

static bool is_in_result(bool in_a, bool in_b, BLBooleanOp op) noexcept {
  switch (op) {
    case BL_BOOLEAN_OP_COPY: return in_b;
    case BL_BOOLEAN_OP_AND: return in_a && in_b;
    case BL_BOOLEAN_OP_OR: return in_a || in_b;
    case BL_BOOLEAN_OP_XOR: return in_a != in_b;
    case BL_BOOLEAN_OP_AND_NOT: return in_a && !in_b;
    case BL_BOOLEAN_OP_NOT_AND: return !in_a && in_b;
    default: return false;
  }
}

static bool is_inside(const BLPath& path, const BLPoint& p, BLFillRule fill_rule) noexcept {
  return path.hit_test(p, fill_rule) == BL_HIT_TEST_IN;
}

// Returns whether `p` is so close to an edge that rounding can move the edge past it.
static bool is_near_edge(const BLPath& path, const BLPoint& p, BLFillRule fill_rule) noexcept {
  constexpr double kDistance = 0.05;
  bool expected = is_inside(path, p, fill_rule);
  return is_inside(path, p + BLPoint(kDistance, 0.0), fill_rule) != expected ||
         is_inside(path, p - BLPoint(kDistance, 0.0), fill_rule) != expected ||
         is_inside(path, p + BLPoint(0.0, kDistance), fill_rule) != expected ||
         is_inside(path, p - BLPoint(0.0, kDistance), fill_rule) != expected;
}

// Checks points of an area that all test paths are in.
static void expect_region(const BLPath& result, const BLPath& a, const BLPath& b, BLBooleanOp op, BLFillRule a_fill_rule, BLFillRule b_fill_rule) noexcept {
  uint32_t skipped = 0;

  for (double y = -10.123; y < 130.0; y += 3.717) {
    for (double x = -10.321; x < 130.0; x += 3.531) {
      BLPoint p(x, y);
      if (is_near_edge(a, p, a_fill_rule) || is_near_edge(b, p, b_fill_rule)) {
        skipped++;
        continue;
      }

      bool expected = is_in_result(is_inside(a, p, a_fill_rule), is_inside(b, p, b_fill_rule), op);

      // Figures of the result don't overlap, so the fill rule doesn't matter.
      for (BLFillRule fill_rule : kFillRules) {
        EXPECT_EQ(is_inside(result, p, fill_rule), expected)
          .message("op=%u rules=%u,%u point=[%f %f]", unsigned(op), unsigned(a_fill_rule), unsigned(b_fill_rule), x, y);
      }
    }
  }

  // Out of about 1500.
  EXPECT_LT(skipped, 50u);
}

static uint32_t count_commands(const BLPath& path, BLPathCmd cmd) noexcept {
  uint32_t count = 0;
  PathIterator it(path.view());
  while (it.has_command()) {
    count += it.command() == cmd;
    if (it.command() == BL_PATH_CMD_CONIC) {
      it.advance<BL_PATH_CMD_CONIC>();
    }
    else {
      it.advance_non_conic(it.command());
    }
  }
  return count;
}

// Creates a path from the data of a `CombineCase`.
static BLPath path_from_data(const char* data) noexcept {
  BLPath path;

  while (*data) {
    char cmd = *data++;
    double v[6] {};
    size_t count = cmd == 'M' || cmd == 'L' ? 2 : cmd == 'Q' ? 4 : cmd == 'C' ? 6 : 0;

    for (size_t i = 0; i < count; i++) {
      char* end;
      v[i] = strtod(data, &end);
      EXPECT_NE(end, data).message("Invalid test data: %s", data);
      data = end;
    }

    switch (cmd) {
      case 'M': EXPECT_OK(path.move_to(v[0], v[1])); break;
      case 'L': EXPECT_OK(path.line_to(v[0], v[1])); break;
      case 'Q': EXPECT_OK(path.quad_to(v[0], v[1], v[2], v[3])); break;
      case 'C': EXPECT_OK(path.cubic_to(v[0], v[1], v[2], v[3], v[4], v[5])); break;
      case 'Z': EXPECT_OK(path.close()); break;
      default: EXPECT_EQ(cmd, ' '); break;
    }
  }

  return path;
}

// Returns the sum of the signed areas of all figures, which must be closed.
static double signed_area(const BLPath& path) noexcept {
  double area = 0.0;
  BLPoint start {};
  BLPoint last {};

  auto cross = [&](const BLPoint& a, const BLPoint& b) noexcept -> double {
    // Relative to a point of the figure, for precision.
    return Geometry::cross(a - start, b - start);
  };

  PathIterator it(path.view());
  while (it.has_command()) {
    switch (it.command()) {
      case BL_PATH_CMD_MOVE:
        start = it.vertex(0);
        last = start;
        it.advance<BL_PATH_CMD_MOVE>();
        break;

      case BL_PATH_CMD_LINE:
        area += cross(last, it.vertex(0)) / 2.0;
        last = it.vertex(0);
        it.advance<BL_PATH_CMD_LINE>();
        break;

      case BL_PATH_CMD_QUAD: {
        BLPoint p1 = it.vertex(0);
        BLPoint p2 = it.vertex(1);
        area += (2.0 * cross(last, p1) + 2.0 * cross(p1, p2) + cross(last, p2)) / 6.0;
        last = p2;
        it.advance<BL_PATH_CMD_QUAD>();
        break;
      }

      case BL_PATH_CMD_CUBIC: {
        BLPoint p1 = it.vertex(0);
        BLPoint p2 = it.vertex(1);
        BLPoint p3 = it.vertex(2);
        area += (6.0 * cross(last, p1) + 3.0 * cross(last, p2) + cross(last, p3) +
                 3.0 * cross(p1, p2) + 3.0 * cross(p1, p3) + 6.0 * cross(p2, p3)) / 20.0;
        last = p3;
        it.advance<BL_PATH_CMD_CUBIC>();
        break;
      }

      case BL_PATH_CMD_CONIC: {
        // Simpson's rule, which is precise enough for the weights in results.
        constexpr uint32_t kStepCount = 64;
        Geometry::Conic<BLPoint> conic(last, it.vertex(0), it.vertex(1), it.weight());

        double sum = 0.0;
        for (uint32_t i = 0; i <= kStepCount; i++) {
          double t = double(i) / double(kStepCount);
          double factor = i == 0 || i == kStepCount ? 1.0 : i % 2u ? 4.0 : 2.0;
          sum += factor * Geometry::cross(Geometry::eval_conic_precise(conic.vtx, conic.w, BLPoint(t, t)) - start, Geometry::conic_derivative_at(Geometry::conic_ref(conic), t));
        }
        area += sum / (3.0 * kStepCount) / 2.0;
        last = conic[2];
        it.advance<BL_PATH_CMD_CONIC>();
        break;
      }

      case BL_PATH_CMD_CLOSE:
        area += cross(last, start) / 2.0;
        last = start;
        it.advance<BL_PATH_CMD_CLOSE>();
        break;

      default:
        EXPECT_TRUE(false).message("Unexpected command");
        return area;
    }
  }

  return area;
}

// Replaces cubics by lines that are at most 0.01 away from them.
//
// `BLPath::hit_test()` can be wrong if a coordinate of a cubic almost is a quadratic polynomial, see `Math::cubic_roots()`.
// That is often the case for parts of cubics.
static BLPath flatten_cubics(const BLPath& path) noexcept {
  BLPath out;
  BLPoint last {};

  PathIterator it(path.view());
  while (it.has_command()) {
    switch (it.command()) {
      case BL_PATH_CMD_MOVE:
        EXPECT_OK(out.move_to(it.vertex(0)));
        last = it.vertex(0);
        it.advance<BL_PATH_CMD_MOVE>();
        break;

      case BL_PATH_CMD_LINE:
        EXPECT_OK(out.line_to(it.vertex(0)));
        last = it.vertex(0);
        it.advance<BL_PATH_CMD_LINE>();
        break;

      case BL_PATH_CMD_QUAD:
        EXPECT_OK(out.quad_to(it.vertex(0), it.vertex(1)));
        last = it.vertex(1);
        it.advance<BL_PATH_CMD_QUAD>();
        break;

      case BL_PATH_CMD_CONIC:
        EXPECT_OK(out.conic_to(it.vertex(0), it.vertex(1), it.weight()));
        last = it.vertex(1);
        it.advance<BL_PATH_CMD_CONIC>();
        break;

      case BL_PATH_CMD_CUBIC: {
        BLPoint vtx[4] = { last, it.vertex(0), it.vertex(1), it.vertex(2) };

        // The second derivative is at most 6 times this, and the distance to a line at most an eighth of it.
        double d = bl_max(Geometry::magnitude(vtx[0] - vtx[1] * 2.0 + vtx[2]), Geometry::magnitude(vtx[1] - vtx[2] * 2.0 + vtx[3]));
        uint32_t count = uint32_t(Math::sqrt(d * 6.0 / 8.0 / 0.01)) + 1u;

        for (uint32_t i = 1; i <= count; i++) {
          EXPECT_OK(out.line_to(Geometry::cubic_evaluate_precise(Geometry::cubic_ref(vtx), double(i) / double(count))));
        }

        last = vtx[3];
        it.advance<BL_PATH_CMD_CUBIC>();
        break;
      }

      case BL_PATH_CMD_CLOSE:
        EXPECT_OK(out.close());
        it.advance<BL_PATH_CMD_CLOSE>();
        break;

      default:
        EXPECT_TRUE(false).message("Unexpected command");
        return out;
    }
  }

  return out;
}

// Sums up how long the lines and cubics of a path are, all figures must be closed.
static void measure_outline(const BLPath& path, double& line_length, double& cubic_length) noexcept {
  line_length = 0.0;
  cubic_length = 0.0;
  BLPoint start {};
  BLPoint last {};

  PathIterator it(path.view());
  while (it.has_command()) {
    switch (it.command()) {
      case BL_PATH_CMD_MOVE:
        start = it.vertex(0);
        last = start;
        it.advance<BL_PATH_CMD_MOVE>();
        break;

      case BL_PATH_CMD_LINE:
        line_length += Geometry::length(last, it.vertex(0));
        last = it.vertex(0);
        it.advance<BL_PATH_CMD_LINE>();
        break;

      case BL_PATH_CMD_CUBIC: {
        constexpr uint32_t kStepCount = 256;
        BLPoint vtx[4] = { last, it.vertex(0), it.vertex(1), it.vertex(2) };

        for (uint32_t i = 1; i <= kStepCount; i++) {
          BLPoint p = Geometry::cubic_evaluate_precise(Geometry::cubic_ref(vtx), double(i) / double(kStepCount));
          cubic_length += Geometry::length(last, p);
          last = p;
        }
        it.advance<BL_PATH_CMD_CUBIC>();
        break;
      }

      case BL_PATH_CMD_CLOSE:
        line_length += Geometry::length(last, start);
        last = start;
        it.advance<BL_PATH_CMD_CLOSE>();
        break;

      default:
        EXPECT_TRUE(false).message("Unexpected command");
        return;
    }
  }
}

TEST_CASE(path_boolean_combine_cases) {
  // In the order of `CombineCase::areas`.
  static constexpr BLBooleanOp kOps[] = { BL_BOOLEAN_OP_AND, BL_BOOLEAN_OP_OR, BL_BOOLEAN_OP_XOR, BL_BOOLEAN_OP_AND_NOT, BL_BOOLEAN_OP_NOT_AND };
  static constexpr uint32_t kOpCount = 5;
  static constexpr uint32_t kGridSize = 24;

  for (const CombineCase& test : kCombineCases) {
    BLPath a = path_from_data(test.a);
    BLPath b = path_from_data(test.b);

    BLPath results[kOpCount];
    double areas[kOpCount];

    // How much an area can be off if the outline moves by the tolerance. Circles are made of cubics, which are off by 0.03%.
    double length = 0.0;
    double area_of_all = 0.0;

    BLBox box {};
    if (!a.is_empty() || !b.is_empty()) {
      BLPath both(a);
      EXPECT_OK(both.add_path(b));
      EXPECT_OK(both.get_vertex_bounding_box(&box));

      BLPathView view = both.view();
      for (size_t i = 1; i < view.vertex_count; i++) {
        length += Geometry::length(view.vertex_data[i - 1], view.vertex_data[i]);
      }
    }

    for (uint32_t i = 0; i < kOpCount; i++) {
      EXPECT_OK(BLPath::combine(results[i], a, b, kOps[i], test.a_fill_rule, test.b_fill_rule)).message("%s", test.name);
      EXPECT_EQ(count_commands(results[i], BL_PATH_CMD_MOVE), count_commands(results[i], BL_PATH_CMD_CLOSE)).message("%s", test.name);
      areas[i] = bl_abs(signed_area(results[i]));
      area_of_all = bl_max(area_of_all, areas[i]);
    }

    double max_error = length * 0.02 + (count_commands(a, BL_PATH_CMD_CUBIC) ? area_of_all * 0.0004 : 0.0);
    for (uint32_t i = 0; i < kOpCount; i++) {
      if (test.areas[i] >= 0.0) {
        EXPECT_LE(bl_abs(areas[i] - test.areas[i]), max_error)
          .message("%s: op=%u area=%f expected=%f", test.name, unsigned(kOps[i]), areas[i], test.areas[i]);
      }
    }

    // Whatever the areas are, these have to add up.
    EXPECT_LE(bl_abs(areas[1] - areas[0] - areas[2]), max_error).message("%s", test.name);
    EXPECT_LE(bl_abs(areas[2] - areas[3] - areas[4]), max_error).message("%s", test.name);

    a = flatten_cubics(a);
    b = flatten_cubics(b);
    for (BLPath& result : results) {
      result = flatten_cubics(result);
    }

    // Also outside of the paths. The offset avoids points that are on edges.
    double step_x = (box.x1 - box.x0) * 1.1 / kGridSize;
    double step_y = (box.y1 - box.y0) * 1.1 / kGridSize;

    for (uint32_t i = 0; i < kGridSize * kGridSize; i++) {
      BLPoint p(box.x0 + step_x * (double(i % kGridSize) - 0.637), box.y0 + step_y * (double(i / kGridSize) - 0.719));
      if (is_near_edge(a, p, test.a_fill_rule) || is_near_edge(b, p, test.b_fill_rule)) {
        continue;
      }

      bool in_a = is_inside(a, p, test.a_fill_rule);
      bool in_b = is_inside(b, p, test.b_fill_rule);

      for (uint32_t k = 0; k < kOpCount; k++) {
        for (BLFillRule fill_rule : kFillRules) {
          EXPECT_EQ(is_inside(results[k], p, fill_rule), is_in_result(in_a, in_b, kOps[k]))
            .message("%s: op=%u point=[%f %f]", test.name, unsigned(kOps[k]), p.x, p.y);
        }
      }
    }
  }
}

static double distance_to_vertex(const BLPath& path, const BLPoint& p) noexcept {
  BLPathView view = path.view();
  double distance = Math::inf<double>();
  for (size_t i = 0; i < view.vertex_count; i++) {
    distance = bl_min(distance, Geometry::length(view.vertex_data[i], p));
  }
  return distance;
}

// Returns the largest distance between a circle and the conics of a path.
static double distance_to_circle(const BLPath& path, const BLPoint& center, double radius) noexcept {
  double max_distance = 0.0;
  BLPoint last {};

  PathIterator it(path.view());
  while (it.has_command()) {
    if (it.command() == BL_PATH_CMD_CONIC) {
      Geometry::Conic<BLPoint> conic(last, it.vertex(0), it.vertex(1), it.weight());
      for (uint32_t i = 0; i <= 16; i++) {
        BLPoint p = Geometry::eval_conic_precise(conic.vtx, conic.w, BLPoint(i / 16.0, i / 16.0));
        max_distance = bl_max(max_distance, bl_abs(Geometry::length(p, center) - radius));
      }
      last = conic[2];
      it.advance<BL_PATH_CMD_CONIC>();
    }
    else {
      size_t vertex_count = PathDetail::vertex_count_of_cmd(it.command());
      if (vertex_count) {
        last = it.vertex(vertex_count - 1u);
      }
      it.advance_non_conic(it.command());
    }
  }
  return max_distance;
}

TEST_CASE(path_boolean_combine_conics) {
  const BLFillRule kNonZero = BL_FILL_RULE_NON_ZERO;
  BLPath empty;
  BLPath result;

  TEST_LOG("A circle that is cut stays on the circle");
  {
    BLPath circle;
    BLPath box;
    EXPECT_OK(circle.add_circle(BLCircle(60, 60, 50)));
    EXPECT_OK(box.add_box(73, -10, 120, 81));

    const double tolerances[] = { 0.1, 0.01, 0.0001 };
    for (double tolerance : tolerances) {
      EXPECT_OK(BLPath::combine(result, circle, empty, BL_BOOLEAN_OP_OR, kNonZero, kNonZero, tolerance));
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_CONIC), 4u);
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), 1u);
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_LINE), 0u);
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_QUAD), 0u);
      EXPECT_LT(distance_to_circle(result, BLPoint(60, 60), 50.0), 1e-9);

      for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
        EXPECT_OK(BLPath::combine(result, circle, box, BLBooleanOp(op), kNonZero, kNonZero, tolerance));
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_CONIC) != 0u, op != BL_BOOLEAN_OP_COPY);
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_QUAD), 0u);
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_CUBIC), 0u);
        EXPECT_LT(distance_to_circle(result, BLPoint(60, 60), 50.0), 1e-6);
        expect_region(result, circle, box, BLBooleanOp(op), kNonZero, kNonZero);
      }
    }
  }

  TEST_LOG("Circles that are rotated are equal");
  {
    const double radiuses[] = { 1.0, 10.0, 300.0, 10000.0 };
    const double angles[] = { 0.0, 1.0, 30.0, 45.0, 77.0 };

    for (double radius : radiuses) {
      for (double angle : angles) {
        for (BLGeometryDirection direction : { BL_GEOMETRY_DIRECTION_CW, BL_GEOMETRY_DIRECTION_CCW }) {
          BLPath a;
          BLPath b;
          EXPECT_OK(a.add_circle(BLCircle(0, 0, radius)));
          EXPECT_OK(b.add_circle(BLCircle(0, 0, radius), direction));
          EXPECT_OK(b.transform(BLMatrix2D::make_rotation(angle * 0.017453292519943295)));

          EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_OR, kNonZero, kNonZero));
          EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), 1u);
          EXPECT_LE(count_commands(result, BL_PATH_CMD_CONIC), 5u);
          EXPECT_EQ(count_commands(result, BL_PATH_CMD_LINE), 0u);
          EXPECT_LT(distance_to_circle(result, BLPoint(0, 0), radius), 1e-6 * radius);

          EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero));
          EXPECT_TRUE(result.is_empty());
        }
      }
    }
  }

  TEST_LOG("Arcs end where they cross, even if the other circle is close to them until their end");
  {
    constexpr double kDegree = 0.017453292519943295;
    constexpr double kRadius = 15.582669875;

    BLPath a;
    BLPath b;
    EXPECT_OK(a.add_circle(BLCircle(0, 0, kRadius)));
    EXPECT_OK(a.transform(BLMatrix2D::make_rotation(13.900108194 * kDegree)));
    EXPECT_OK(b.add_circle(BLCircle(0, 0, kRadius)));
    EXPECT_OK(b.transform(BLMatrix2D::make_rotation(69.205680158 * kDegree)));
    EXPECT_OK(b.translate(BLPoint(0.435814308, 0.078830752)));

    BLPath intersection;
    BLPath difference;
    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_OR, kNonZero, kNonZero, 0.01));
    EXPECT_OK(BLPath::combine(intersection, a, b, BL_BOOLEAN_OP_AND, kNonZero, kNonZero, 0.01));
    EXPECT_OK(BLPath::combine(difference, a, b, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero, 0.01));
    EXPECT_LE(bl_abs(bl_abs(signed_area(result)) - bl_abs(signed_area(intersection)) - bl_abs(signed_area(difference))), 0.2);
  }

  TEST_LOG("A small circle is equal to the same one made of cubics");
  {
    BLPath conics;
    BLPath cubics;
    EXPECT_OK(conics.add_circle(BLCircle(50, 50, 5)));

    constexpr double k = 5.0 * 0.5522847498307936;
    cubics.move_to(55, 50);
    cubics.cubic_to(55, 50 + k, 50 + k, 55, 50, 55);
    cubics.cubic_to(50 - k, 55, 45, 50 + k, 45, 50);
    cubics.cubic_to(45, 50 - k, 50 - k, 45, 50, 45);
    cubics.cubic_to(50 + k, 45, 55, 50 - k, 55, 50);
    cubics.close();

    EXPECT_OK(BLPath::combine(result, conics, cubics, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero));
    EXPECT_TRUE(result.is_empty());
  }

  TEST_LOG("Conics of any weight, together with other curves");
  {
    BLPath other;
    other.move_to(10, 20);
    other.cubic_to(90, 0, 110, 60, 60, 115);
    other.quad_to(40, 50, 5, 90);
    other.close();

    const double weights[] = { 0.01, 0.2, 0.7, 1.0, 3.0, 50.0 };
    for (double w : weights) {
      BLPath a;
      a.move_to(0, 60);
      a.conic_to(20, -10, 115, 30, w);
      a.conic_to(90, 120, 40, 100, 1.0 / w);
      a.conic_to(70, 50, 0, 60, w);
      a.close();

      for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
        EXPECT_OK(BLPath::combine(result, a, other, BLBooleanOp(op), kNonZero, kNonZero));
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), count_commands(result, BL_PATH_CMD_CLOSE));
        expect_region(result, a, other, BLBooleanOp(op), kNonZero, kNonZero);
      }
    }
  }

  TEST_LOG("Extreme weights are a line or a corner");
  {
    BLPath box;
    EXPECT_OK(box.add_box(20, 20, 120, 80));

    const double weights[] = { 1e-300, 1e-9, 1e9, 1e300 };
    for (double w : weights) {
      BLPath a;
      a.move_to(10, 30);
      a.conic_to(60, 120, 110, 30, w);
      a.line_to(60, 5);
      a.close();

      BLPath expected;
      expected.move_to(10, 30);
      expected.line_to(w < 1.0 ? BLPoint(60, 30) : BLPoint(60, 120));
      expected.line_to(110, 30);
      expected.line_to(60, 5);
      expected.close();

      for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
        EXPECT_OK(BLPath::combine(result, a, box, BLBooleanOp(op), kNonZero, kNonZero));
        expect_region(result, expected, box, BLBooleanOp(op), kNonZero, kNonZero);
      }
    }
  }
}

TEST_CASE(path_boolean_combine_curves) {
  constexpr BLFillRule kNonZero = BL_FILL_RULE_NON_ZERO;
  BLPath result;

  TEST_LOG("Curves that are not cut stay the same");
  {
    BLPath a = path_from_data("M10 50 C10 0 90 0 90 50 Q90 100 50 100 Q10 100 10 50 Z");
    BLPath frame;
    EXPECT_OK(frame.add_box(0, 0, 100, 110));

    EXPECT_OK(BLPath::combine(result, a, frame, BL_BOOLEAN_OP_AND, kNonZero, kNonZero));
    EXPECT_EQ(count_commands(result, BL_PATH_CMD_LINE), 0u);
    EXPECT_EQ(count_commands(result, BL_PATH_CMD_QUAD), 2u);
    EXPECT_EQ(count_commands(result, BL_PATH_CMD_CUBIC), 1u);

    // Also if they are the same in both paths, or almost.
    for (double offset = 0.0; offset < 0.02; offset += 0.005) {
      BLPath b(a);
      EXPECT_OK(b.translate(BLPoint(offset, offset)));
      EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_OR, kNonZero, kNonZero));
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), 1u);
      EXPECT_LE(count_commands(result, BL_PATH_CMD_QUAD) + count_commands(result, BL_PATH_CMD_CUBIC), 6u);

      EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero));
      EXPECT_TRUE(result.is_empty());
    }
  }

  TEST_LOG("Corners are where the curves cross, and not on the grid");
  {
    BLPath a = path_from_data("M0 0 L90 0 L90 70 L0 70 Z");
    BLPath b = path_from_data("M20 -10 L41 100 L-10 100 Z");
    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_AND, kNonZero, kNonZero, 0.1));

    // The line from (20, -10) to (41, 100) crosses y=0 at 20 + 21/11 and y=70 at 20 + 80 * 21/110.
    const double expected_x[] = { 20.0 + 21.0 / 11.0, 20.0 + 80.0 * 21.0 / 110.0 };
    BLPathView view = result.view();

    for (double x : expected_x) {
      bool found = false;
      for (size_t i = 0; i < view.vertex_count; i++) {
        found |= bl_abs(view.vertex_data[i].x - x) < 1e-9;
      }
      EXPECT_TRUE(found).message("No vertex at x=%f", x);
    }
  }

  // The crossing on the grid is up to 0.2 away from the real one.
  TEST_LOG("Corners are also exact where curves cross at a small angle");
  {
    constexpr double kRadius = 80.0;
    BLPath circle = path_from_data(
      "M80 0 C80 44.18278 44.18278 80 0 80 C-44.18278 80 -80 44.18278 -80 0 "
      "C-80 -44.18278 -44.18278 -80 0 -80 C44.18278 -80 80 -44.18278 80 0 Z");
    BLPoint arc[] = { BLPoint(80, 0), BLPoint(80, 44.18278), BLPoint(44.18278, 80), BLPoint(0, 80) };

    // About 2 to 9 degrees.
    const double depths[] = { 0.05, 0.1, 0.3, 1.0 };
    for (double depth : depths) {
      BLPath box;
      EXPECT_OK(box.add_box(-200, kRadius - depth, 200, 180));

      // The arc goes up all the time.
      double t0 = 0.0;
      double t1 = 1.0;
      for (uint32_t i = 0; i < 100; i++) {
        double t = (t0 + t1) * 0.5;
        (Geometry::cubic_evaluate_precise(Geometry::cubic_ref(arc), t).y < kRadius - depth ? t0 : t1) = t;
      }
      double x = Geometry::cubic_evaluate_precise(Geometry::cubic_ref(arc), t0).x;

      // How far off the grid is depends on the angle.
      for (uint32_t i = 0; i < 12; i++) {
        BLMatrix2D m = BLMatrix2D::make_rotation((i * 30.0 + 1.0) * Math::kPI / 180.0);
        EXPECT_OK(m.post_translate(0.1234, 0.5678));

        BLPath a(circle);
        BLPath b(box);
        EXPECT_OK(a.transform(m));
        EXPECT_OK(b.transform(m));

        for (BLBooleanOp op : {BL_BOOLEAN_OP_OR, BL_BOOLEAN_OP_AND}) {
          EXPECT_OK(BLPath::combine(result, a, b, op, kNonZero, kNonZero));
          EXPECT_LT(distance_to_vertex(result, m.map_point(x, kRadius - depth)), 1e-6);
          EXPECT_LT(distance_to_vertex(result, m.map_point(-x, kRadius - depth)), 1e-6);
        }
      }
    }
  }

  // Only the tip of b is inside of a. It's so thin that both of its sides end at the same place on the grid.
  TEST_LOG("A tip that was cut off doesn't come back");
  for (uint32_t degrees = 6; degrees <= 11; degrees++) {
    double angle = degrees * Math::kPI / 180.0;
    double c = Math::cos(angle);
    double s = Math::sin(angle);
    BLPoint tip(0.3 * c + 0.1234, -0.3 * s + 0.5678);

    BLPath a;
    EXPECT_OK(a.add_box(-90 + 0.1234, -60 + 0.5678, 90 + 0.1234, 0.5678));

    BLPath b;
    EXPECT_OK(b.move_to(-60 * c + 0.1234, 60 * s + 0.5678));
    EXPECT_OK(b.line_to(tip));
    EXPECT_OK(b.line_to(tip.x - 20, tip.y + 20 * s + 4));
    EXPECT_OK(b.close());

    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_NOT_AND, kNonZero, kNonZero));
    EXPECT_FALSE(result.is_empty());
    EXPECT_GT(distance_to_vertex(result, tip), 0.1);
  }

  // The first quad is straight, and is flattened into short lines that are all on the line that closes the figure.
  TEST_LOG("A line along hundreds of vertices doesn't leave figures open");
  {
    BLPath a = path_from_data("M60000 100000 Q60000 80000 60000 60000 C80000 40000 20000 80000 0 80000 Q80000 40000 60000 40000 Z");
    BLPath b = path_from_data("M0 20000 L60000 60000 Z");

    for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
      EXPECT_OK(BLPath::combine(result, a, b, BLBooleanOp(op), BL_FILL_RULE_EVEN_ODD, kNonZero));
      EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), count_commands(result, BL_PATH_CMD_CLOSE));
    }
  }

  // The corners of the pieces are only almost on the outline, so the rest could run past them and back.
  TEST_LOG("Equal curves stay whole, or cancel out");
  {
    // The same circle, also in the other direction, and with a curve that is divided at t=0.5.
    BLPath circle = path_from_data("M100 0 C100 55 55 100 0 100 C-55 100 -100 55 -100 0 C-100 -55 -55 -100 0 -100 C55 -100 100 -55 100 0 Z");
    const char* others[] = {
      "M100 0 C100 55 55 100 0 100 C-55 100 -100 55 -100 0 C-100 -55 -55 -100 0 -100 C55 -100 100 -55 100 0 Z",
      "M100 0 C100 -55 55 -100 0 -100 C-55 -100 -100 -55 -100 0 C-100 55 -55 100 0 100 C55 100 100 55 100 0 Z",
      "M100 0 C100 27.5 88.75 52.5 70.625 70.625 C52.5 88.75 27.5 100 0 100 C-55 100 -100 55 -100 0 C-100 -55 -55 -100 0 -100 C55 -100 100 -55 100 0 Z"
    };

    for (const char* data : others) {
      BLPath other = path_from_data(data);

      // Curves of the first path are used where both have one.
      for (BLBooleanOp op : {BL_BOOLEAN_OP_OR, BL_BOOLEAN_OP_AND}) {
        EXPECT_OK(BLPath::combine(result, circle, other, op, kNonZero, kNonZero));
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), 1u);
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_LINE), 0u);
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_CUBIC), 4u);
      }

      for (BLBooleanOp op : {BL_BOOLEAN_OP_XOR, BL_BOOLEAN_OP_AND_NOT, BL_BOOLEAN_OP_NOT_AND}) {
        EXPECT_OK(BLPath::combine(result, circle, other, op, kNonZero, kNonZero));
        EXPECT_TRUE(result.is_empty());
      }
    }
  }

  TEST_LOG("A piece is cut out of its shape without notches");
  {
    struct { const char* whole; const char* piece; } cases[] = {
      {
        "M237.269 200 C237.269 220.583 220.583 237.269 200 237.269 C179.417 237.269 162.731 220.583 162.731 200 "
        "C162.731 179.417 179.417 162.731 200 162.731 C220.583 162.731 237.269 179.417 237.269 200 Z",
        "M163.096 205.236 C162.855 203.525 162.731 201.777 162.731 200 C162.731 181.27 176.548 165.767 194.546 163.127 "
        "L215.342 193.421 L163.096 205.236 Z"
      },
      {
        "M316.957 200 C316.957 264.593 264.593 316.957 200 316.957 C135.407 316.957 83.043 264.593 83.043 200 "
        "C83.043 135.407 135.407 83.043 200 83.043 C264.593 83.043 316.957 135.407 316.957 200 Z",
        "M140.049 300.444 C138.673 299.621 137.315 298.77 135.977 297.893 L83.195 193.978 "
        "C84.452 169.202 93.419 146.461 107.744 128.105 L263.874 135.014 L140.049 300.444 Z"
      }
    };

    for (const auto& test : cases) {
      BLPath whole = path_from_data(test.whole);
      BLPath piece = path_from_data(test.piece);
      EXPECT_OK(BLPath::combine(result, whole, piece, BL_BOOLEAN_OP_AND_NOT, kNonZero, kNonZero));

      double whole_lines, whole_cubics, piece_lines, piece_cubics, lines, cubics;
      measure_outline(whole, whole_lines, whole_cubics);
      measure_outline(piece, piece_lines, piece_cubics);
      measure_outline(result, lines, cubics);

      // The curves of the piece are replaced by its lines, which are all inside of the shape.
      double expected = whole_cubics - piece_cubics + piece_lines;
      EXPECT_LE(bl_abs(lines + cubics - expected), 0.02).message("length=%f expected=%f", lines + cubics, expected);
    }
  }

  TEST_LOG("Thin parts between both paths are removed, but not those of a single path");
  {
    BLPath a;
    BLPath b;
    BLPath thin;
    EXPECT_OK(a.add_box(0, 0, 100, 100));
    EXPECT_OK(b.add_box(0, 0, 100, 99.97));
    EXPECT_OK(thin.add_box(0, 200, 100, 200.03));

    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_AND_NOT, kNonZero, kNonZero));
    EXPECT_TRUE(result.is_empty());

    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_AND_NOT, kNonZero, kNonZero, 0.001));
    EXPECT_LE(bl_abs(bl_abs(signed_area(result)) - 3.0), 0.2);

    EXPECT_OK(BLPath::combine(result, a, thin, BL_BOOLEAN_OP_OR, kNonZero, kNonZero));
    EXPECT_LE(bl_abs(bl_abs(signed_area(result)) - 10003.0), 0.2);

    EXPECT_OK(BLPath::combine(result, thin, a, BL_BOOLEAN_OP_AND_NOT, kNonZero, kNonZero));
    EXPECT_LE(bl_abs(bl_abs(signed_area(result)) - 3.0), 0.2);
  }

  TEST_LOG("The tolerance has to fit the size of the paths");
  {
    const double scales[] = { 1.0 / 1048576.0, 1.0, 1048576.0 };
    for (double scale : scales) {
      BLPath a = path_from_data("M0 0 C30 90 70 -90 100 50 L50 100 Z");
      BLPath b = path_from_data("M10 40 Q60 -20 90 80 Z");
      EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero, 0.01));
      double expected = signed_area(result);

      EXPECT_OK(a.transform(BLMatrix2D::make_scaling(scale)));
      EXPECT_OK(b.transform(BLMatrix2D::make_scaling(scale)));
      EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_XOR, kNonZero, kNonZero, 0.01 * scale));
      EXPECT_LE(bl_abs(signed_area(result) / (scale * scale) - expected), 0.01);
    }
  }

  TEST_LOG("The smallest valid tolerance works");
  {
    // Almost equal circles have the smallest distances.
    const BLPoint centers[] = { BLPoint(5000, 2000), BLPoint(1, 0) };
    for (const BLPoint& center : centers) {
      double areas[2];
      const double tolerances[] = { 1.0, 1e-150 };
      for (size_t i = 0; i < 2; i++) {
        double scale = tolerances[i];
        BLPath a;
        BLPath b;
        a.add_circle(BLCircle(0, 0, 8000 * scale));
        b.add_circle(BLCircle(center.x * scale, center.y * scale, 8000 * scale));
        EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_OR, kNonZero, kNonZero, scale));
        areas[i] = bl_abs(signed_area(result)) / scale / scale;
      }

      // Crossings are not more precise than the tolerance if it's that small, as the squares of distances underflow. This is
      // about a fifth of the tolerance along the outline.
      EXPECT_GT(areas[0], 2e8);
      EXPECT_LE(bl_abs(areas[1] - areas[0]), 10000.0);
    }
  }
}

TEST_CASE(path_boolean_combine) {
  // Star that overlaps itself, open, and a figure with every other type of curve.
  BLPath star;
  star.move_to(50, 0);
  star.line_to(80, 95);
  star.line_to(2, 36);
  star.line_to(98, 36);
  star.line_to(20, 95);

  BLPath curves;
  curves.add_circle(BLCircle(70, 60, 45));
  curves.add_circle(BLCircle(80, 60, 20));
  curves.move_to(10, 10);
  curves.quad_to(60, 0, 50, 50);
  curves.cubic_to(90, 90, -20, 120, 15, 60);
  curves.close();

  TEST_LOG("All operators and fill rules");
  for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
    for (BLFillRule a_fill_rule : kFillRules) {
      for (BLFillRule b_fill_rule : kFillRules) {
        BLPath result;
        EXPECT_OK(BLPath::combine(result, star, curves, BLBooleanOp(op), a_fill_rule, b_fill_rule));
        EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), count_commands(result, BL_PATH_CMD_CLOSE));
        expect_region(result, star, curves, BLBooleanOp(op), a_fill_rule, b_fill_rule);
      }
    }
  }

  TEST_LOG("The destination can be one of the operands, and its content is replaced");
  {
    BLPath expected;
    EXPECT_OK(BLPath::combine(expected, star, curves, BL_BOOLEAN_OP_AND_NOT, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD));

    BLPath a(star);
    EXPECT_OK(a.combine(curves, BL_BOOLEAN_OP_AND_NOT, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD));
    EXPECT_TRUE(a.equals(expected));

    BLPath b(curves);
    EXPECT_OK(BLPath::combine(b, star, b, BL_BOOLEAN_OP_AND_NOT, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD));
    EXPECT_TRUE(b.equals(expected));

    BLPath both(star);
    EXPECT_OK(both.combine(both, BL_BOOLEAN_OP_XOR, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_NON_ZERO));
    EXPECT_TRUE(both.is_empty());

    EXPECT_OK(both.assign(star));
    EXPECT_OK(both.combine(both, BL_BOOLEAN_OP_XOR, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD));
    expect_region(both, star, star, BL_BOOLEAN_OP_XOR, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD);
  }

  TEST_LOG("Empty paths");
  for (uint32_t op = 0; op <= BL_BOOLEAN_OP_MAX_VALUE; op++) {
    BLPath empty;
    BLPath result(star);
    EXPECT_OK(BLPath::combine(result, empty, empty, BLBooleanOp(op), BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_NON_ZERO));
    EXPECT_TRUE(result.is_empty());

    EXPECT_OK(BLPath::combine(result, star, empty, BLBooleanOp(op), BL_FILL_RULE_EVEN_ODD, BL_FILL_RULE_NON_ZERO));
    expect_region(result, star, empty, BLBooleanOp(op), BL_FILL_RULE_EVEN_ODD, BL_FILL_RULE_NON_ZERO);

    EXPECT_OK(BLPath::combine(result, empty, star, BLBooleanOp(op), BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD));
    expect_region(result, empty, star, BLBooleanOp(op), BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD);
  }

  TEST_LOG("Edges that overlap");
  {
    BLPath a;
    BLPath b;
    BLPath result;
    a.add_box(0, 0, 50, 50);
    b.add_box(50, 0, 100, 50);

    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_OR, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_NON_ZERO));
    EXPECT_EQ(count_commands(result, BL_PATH_CMD_MOVE), 1u);
    expect_region(result, a, b, BL_BOOLEAN_OP_OR, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_NON_ZERO);

    EXPECT_OK(BLPath::combine(result, a, b, BL_BOOLEAN_OP_AND, BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_NON_ZERO));
    EXPECT_TRUE(result.is_empty());
  }
}

TEST_CASE(path_boolean_combine_errors) {
  BLPath a;
  BLPath b;
  a.add_box(0, 0, 50, 50);
  b.add_circle(BLCircle(50, 50, 30));

  auto expect_error = [&](BLResult expected, const BLPath& other, uint32_t op, uint32_t a_fill_rule, uint32_t b_fill_rule, double tolerance) noexcept {
    BLPath before(a);
    BLPath dst(a);
    EXPECT_EQ(BLPath::combine(dst, dst, other, BLBooleanOp(op), BLFillRule(a_fill_rule), BLFillRule(b_fill_rule), tolerance), expected);
    EXPECT_TRUE(dst.equals(before));
  };

  double inf = Math::inf<double>();
  double nan = Math::nan<double>();

  TEST_LOG("Invalid arguments");
  expect_error(BL_ERROR_INVALID_VALUE, b, BL_BOOLEAN_OP_MAX_VALUE + 1u, 0, 0, 0.0);
  expect_error(BL_ERROR_INVALID_VALUE, b, BL_BOOLEAN_OP_OR, BL_FILL_RULE_MAX_VALUE + 1u, 0, 0.0);
  expect_error(BL_ERROR_INVALID_VALUE, b, BL_BOOLEAN_OP_OR, 0, BL_FILL_RULE_MAX_VALUE + 1u, 0.0);

  // The last three are too small, squared distances could underflow.
  const double invalid_tolerances[] = { -0.01, inf, -inf, nan, 1e-151, 1e-165, 1e-310 };
  for (double tolerance : invalid_tolerances) {
    expect_error(BL_ERROR_INVALID_VALUE, b, BL_BOOLEAN_OP_OR, 0, 0, tolerance);
  }

  TEST_LOG("Drawing after a figure was closed, and conics without a positive weight");
  {
    BLPath other(b);
    other.line_to(10, 10);
    expect_error(BL_ERROR_INVALID_GEOMETRY, other, BL_BOOLEAN_OP_OR, 0, 0, 0.0);
  }

  const double invalid_weights[] = { 0.0, -1.0, inf, nan };
  for (double weight : invalid_weights) {
    BLPath other;
    other.move_to(0, 0);
    other.conic_to(50, 0, 50, 50, weight);
    other.close();
    expect_error(BL_ERROR_INVALID_GEOMETRY, other, BL_BOOLEAN_OP_OR, 0, 0, 0.0);
  }

  TEST_LOG("Coordinates that are not finite or too large");
  const double invalid_coordinates[] = { inf, nan, 1e13 };
  for (double x : invalid_coordinates) {
    BLPath other(b);
    other.move_to(0, 0);
    other.line_to(x, 10);
    other.line_to(10, 10);
    expect_error(BL_ERROR_INVALID_GEOMETRY, other, BL_BOOLEAN_OP_OR, 0, 0, 0.01);
  }
}

} // {bl::PathBoolean::Tests}

#endif // BL_TEST
