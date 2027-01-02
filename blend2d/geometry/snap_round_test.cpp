// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/core/random_p.h>
#include <blend2d/geometry/snap_round_p.h>

#include <initializer_list>

// Geometry - Snap Round - Tests
// =============================

namespace bl::Geometry::SnapRound::Tests {

struct TestEdge {
  BLPoint p0;
  BLPoint p1;

  TestEdge reversed() const noexcept { return TestEdge{p1, p0}; }

  SweepEvent event(uint32_t edge_index, bool at_end) const noexcept {
    return SweepEvent::make(p0, p1, CurveRef::make(0, 0), edge_index, at_end);
  }
};

static int compare_events(const SweepEvent& a, const SweepEvent& b) noexcept { return SweepEventQueueCompare{}(a, b); }

TEST_CASE(geometry_snap_round_event_order) {
  TEST_LOG("Edges that end at a point are before those that start there");
  {
    TestEdge first { BLPoint(0, 0), BLPoint(5, 5) };
    TestEdge second { BLPoint(5, 5), BLPoint(9, 0) };

    EXPECT_LT(compare_events(first.event(1, true), second.event(0, false)), 0);
    EXPECT_GT(compare_events(second.event(0, false), first.event(1, true)), 0);
  }

  TEST_LOG("Edges with the same left or right end are sorted by angle, from low to high y at the sweep line");
  {
    TestEdge upper { BLPoint(0, 0), BLPoint(10, -5) };
    TestEdge lower { BLPoint(0, 0), BLPoint(10, 5) };

    EXPECT_LT(compare_events(upper.event(1, false), lower.event(0, false)), 0);
    EXPECT_TRUE(is_before_in_status(upper.event(1, false), lower.event(0, false)));
    EXPECT_FALSE(is_before_in_status(lower.event(0, false), upper.event(1, false)));

    TestEdge from_upper { BLPoint(0, -5), BLPoint(10, 0) };
    TestEdge from_lower { BLPoint(0, 5), BLPoint(10, 0) };
    EXPECT_LT(compare_events(from_upper.event(1, true), from_lower.event(0, true)), 0);
  }

  // Where curves overlap, the first event decides which one the result follows. If that is arbitrary, it jumps between
  // them and can't be stitched.
  TEST_LOG("Equal edges are sorted by their source");
  {
    static const TestEdge edges[] = {
      { BLPoint(0, 0), BLPoint(10, 5) },
      { BLPoint(0, 5), BLPoint(10, 0) },
      { BLPoint(0, 0), BLPoint(10, 0) },
      { BLPoint(0, 0), BLPoint(0, 10) }
    };

    for (const TestEdge& edge : edges) {
      for (bool reverse_a : {false, true}) {
        for (bool reverse_b : {false, true}) {
          for (bool is_left : {false, true}) {
            // `edge` starts at its left point, so its reverse has to be flipped.
            SweepEvent a = (reverse_a ? edge.reversed() : edge).event(1, reverse_a == is_left);
            SweepEvent b = (reverse_b ? edge.reversed() : edge).event(2, reverse_b == is_left);

            EXPECT_EQ(a.is_left, is_left);
            EXPECT_EQ(b.is_left, is_left);
            EXPECT_EQ(a.p0, b.p0);
            EXPECT_EQ(a.p1, b.p1);
            EXPECT_EQ(a.winding, reverse_a ? -1 : 1);

            EXPECT_LT(compare_events(a, b), 0);
            EXPECT_GT(compare_events(b, a), 0);
            EXPECT_FALSE(is_before_in_status(a, b));
          }
        }
      }
    }
  }

  // The edges of twins are next to each other, so indexes alone don't sort them by path.
  TEST_LOG("Equal edges of different paths are sorted by path");
  {
    TestEdge edge { BLPoint(0, 0), BLPoint(10, 5) };
    for (bool at_end : {false, true}) {
      SweepEvent a = edge.event(2, at_end);
      SweepEvent b = edge.event(1, at_end);
      b.ref.path_index = 1;

      EXPECT_LT(compare_events(a, b), 0);
      EXPECT_GT(compare_events(b, a), 0);
    }
  }

  // Only fails with enough different coordinates, and far more often if the compiler uses fused multiply-adds (-mfma, or
  // any build for AArch64).
  TEST_LOG("Events are never before each other");
  {
    BLRandom rnd(1);
    auto next = [&](int max) noexcept { return double(int(rnd.next_uint32() % uint32_t(2 * max + 1)) - max); };

    uint32_t failures = 0;
    for (uint32_t i = 0; i < 100000; i++) {
      // Assigned one by one, as the order of evaluating arguments isn't specified.
      double px = next(100000);
      double py = next(100000);
      double dx = next(300);
      double dy = next(300);

      if (dx == 0.0 && dy == 0.0) {
        continue;
      }

      // On the snap rounding grid.
      auto at = [&](uint32_t steps) noexcept { return BLPoint((px + steps * dx) / 100.0, (py + steps * dy) / 100.0); };
      uint32_t n = 1u + rnd.next_uint32() % 9u;
      uint32_t m = 1u + rnd.next_uint32() % 9u;

      // The same, another length, and further along the same line.
      TestEdge first { at(0), at(n) };
      TestEdge others[] = { first, { at(0), at(m) }, { at(m), at(m + n) } };

      for (const TestEdge& second : others) {
        for (bool at_end : {false, true}) {
          SweepEvent a = first.event(1, at_end);
          SweepEvent b = second.event(2, at_end);

          failures += compare_events(a, b) != -compare_events(b, a);
          failures += is_before_in_status(a, b) && is_before_in_status(b, a);
        }
      }
    }
    EXPECT_EQ(failures, 0u);
  }
}

static Curve make_line(double x0, double y0, double x1, double y1) noexcept {
  Curve curve {};
  curve.type = CurveType::kLine;
  curve.vtx[0] = BLPoint(x0, y0);
  curve.vtx[1] = BLPoint(x1, y1);
  return curve;
}

TEST_CASE(geometry_snap_round_events) {
  static constexpr double kPrecision = 100.0;
  EdgeStoreOptions options { kPrecision, 0.005, 100.0, 0.5 };

  TEST_LOG("No curves have no events");
  {
    ArenaAllocator allocator(1024);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;

    EXPECT_EQ(store.init(Span<const Curve>(), Span<const Curve>()), BL_SUCCESS);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);
    EXPECT_EQ(events.size(), 0u);
  }

  TEST_LOG("Lines that cross are split where they do");
  {
    ArenaAllocator allocator(1024);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;

    Curve a[] = { make_line(0, 0, 10, 10) };
    Curve b[] = { make_line(10, 0, 0, 10) };
    EXPECT_EQ(store.init(Span<const Curve>(a, 1), Span<const Curve>(b, 1)), BL_SUCCESS);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);

    EXPECT_EQ(events.size(), 8u);
    uint32_t at_center = 0;
    for (const SweepEvent& event : events) {
      at_center += event.p0 == BLPoint(5, 5) * kPrecision;
    }
    EXPECT_EQ(at_center, 4u);
  }

  // Rounding would move the long line away from the short one otherwise, and leave a gap between them.
  TEST_LOG("Lines are split where another one that is on them ends");
  {
    ArenaAllocator allocator(1024);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;

    Curve a[] = { make_line(84.519573108992, 55.782918127287, 30.733798804859, 63.466600170734) };
    Curve b[] = { make_line(62, 59, 55, 60) };
    EXPECT_EQ(store.init(Span<const Curve>(a, 1), Span<const Curve>(b, 1)), BL_SUCCESS);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);

    uint32_t shared[2] = { 0, 0 };
    for (const SweepEvent& event : events) {
      shared[event.ref.path_index] += event.p0 == BLPoint(55, 60) * kPrecision && event.p1 == BLPoint(62, 59) * kPrecision;
    }
    EXPECT_EQ(shared[0], 1u);
    EXPECT_EQ(shared[1], 1u);
  }

  // They don't cross, so only the vertices tell where to split the long line. All of them are on it.
  TEST_LOG("A line is split at every vertex on it, even if there are hundreds");
  {
    static constexpr uint32_t kLineCount = 500;

    Curve short_lines[kLineCount];
    for (uint32_t i = 0; i < kLineCount; i++) {
      short_lines[i] = make_line(i, 0, i + 1, 0);
    }
    Curve long_line = make_line(-10, 0, kLineCount + 10, 0);

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;
    EXPECT_EQ(store.init(Span<const Curve>(short_lines, kLineCount), Span<const Curve>(&long_line, 1)), BL_SUCCESS);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);

    // One edge for each short line, and one at both ends.
    uint32_t edge_counts[2] = { 0, 0 };
    for (const SweepEvent& event : events) {
      edge_counts[event.ref.path_index] += event.is_left;
    }
    EXPECT_EQ(edge_counts[0], kLineCount);
    EXPECT_EQ(edge_counts[1], kLineCount + 2u);
  }

  // Enough lines to use radix sort.
  TEST_LOG("Events are sorted, on the grid, and come in pairs");
  {
    static constexpr uint32_t kLineCount = 120;

    BLRandom rnd(1);
    Curve curves[2][kLineCount];
    for (auto& path : curves) {
      for (Curve& curve : path) {
        double x0 = rnd.next_double() * 100.0;
        double y0 = rnd.next_double() * 100.0;
        double x1 = rnd.next_double() * 100.0;
        double y1 = rnd.next_double() * 100.0;
        curve = make_line(x0, y0, x1, y1);
      }
    }

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;
    EXPECT_EQ(store.init(Span<const Curve>(curves[0], kLineCount), Span<const Curve>(curves[1], kLineCount)), BL_SUCCESS);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);
    EXPECT_GT(events.size(), 1024u);

    ArenaVector<uint32_t> open_edges;
    EXPECT_EQ(open_edges.resize(&allocator, events.size() / 2u, 0u), BL_SUCCESS);

    for (size_t i = 0; i < events.size(); i++) {
      const SweepEvent& event = events[i];
      EXPECT_TRUE(i == 0 || compare_events(events[i - 1], event) < 0);
      EXPECT_EQ(event.p0, BLPoint(Math::round(event.p0.x), Math::round(event.p0.y)));

      // The left event of an edge is always first.
      EXPECT_EQ(open_edges[event.edge_index], event.is_left ? 0u : 1u);
      open_edges[event.edge_index]++;
    }
  }
}

// Circle of four cubics, which turn at the points where they meet.
static void make_circle(Curve* curves, double x, double y, double r) noexcept {
  constexpr double kKappa = 0.5522847498307936;
  static const BLPoint directions[] = { BLPoint(1, 0), BLPoint(0, 1), BLPoint(-1, 0), BLPoint(0, -1) };

  for (uint32_t i = 0; i < 4; i++) {
    BLPoint center(x, y);
    BLPoint d0 = directions[i] * r;
    BLPoint d1 = directions[(i + 1u) % 4u] * r;

    curves[i] = Curve{};
    curves[i].type = CurveType::kCubic;
    curves[i].vtx[0] = center + d0;
    curves[i].vtx[1] = center + d0 + d1 * kKappa;
    curves[i].vtx[2] = center + d1 + d0 * kKappa;
    curves[i].vtx[3] = center + d1;
  }
}

static double distance_to_line(const BLPoint& p, const BLPoint& p0, const BLPoint& p1) noexcept {
  return bl_abs(cross(p1 - p0, p - p0)) / length(p0, p1);
}

// The same circle made of conics, which starts at an angle.
static void make_conic_circle(Curve* curves, double x, double y, double r, double angle) noexcept {
  BLPoint center(x, y);
  BLPoint d0(r * Math::cos(angle), r * Math::sin(angle));

  for (uint32_t i = 0; i < 4; i++) {
    // Exact, so arcs that start at an axis don't turn back.
    BLPoint d1(-d0.y, d0.x);
    curves[i] = Curve{};
    curves[i].type = CurveType::kConic;
    curves[i].vtx[0] = center + d0;
    curves[i].vtx[1] = center + d0 + d1;
    curves[i].vtx[2] = center + d1;
    curves[i].w = Math::sqrt(0.5);
    d0 = d1;
  }
}

static BLPoint evaluate_curve(const Curve& curve, double t) noexcept {
  if (curve.type == CurveType::kConic) {
    return eval_conic_precise(curve.vtx, curve.w, BLPoint(t, t));
  }

  BLPoint cubic[4] {};
  curve_to_cubic(curve, cubic);
  return cubic_evaluate_precise(cubic_ref(cubic), t);
}

// Splits a piece until only lines are left, and returns how many.
static uint32_t split_into_lines(EdgeStore& store, uint32_t piece_index) noexcept {
  bool is_split = false;
  EXPECT_EQ(store.split_piece(piece_index, is_split), BL_SUCCESS);
  if (!is_split) {
    EXPECT_TRUE(store.pieces().data()[piece_index].is_line());
    return 1;
  }

  uint32_t halves = store.pieces().data()[piece_index].halves;
  size_t piece_count = store.pieces().size();

  // Only once.
  EXPECT_EQ(store.split_piece(piece_index, is_split), BL_SUCCESS);
  EXPECT_TRUE(is_split);
  EXPECT_EQ(store.pieces().size(), piece_count);

  uint32_t count = split_into_lines(store, halves);
  return count + split_into_lines(store, halves + 1u);
}

TEST_CASE(geometry_snap_round_chains) {
  static constexpr double kPrecision = 100.0;
  static constexpr double kSimplifyTolerance = 0.005;
  static constexpr double kFlattenTolerance = 0.5;

  for (bool is_conic : {false, true}) {
    Curve circle[4];
    if (is_conic) {
      make_conic_circle(circle, 50, 50, 30, 0.0);
    }
    else {
      make_circle(circle, 50, 50, 30);
    }

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, EdgeStoreOptions{kPrecision, kSimplifyTolerance, 100.0, kFlattenTolerance});
    EXPECT_EQ(store.init(Span<const Curve>(circle, 4), Span<const Curve>()), BL_SUCCESS);

    TEST_LOG("Curves that go in one direction stay whole until they are split");
    EXPECT_EQ(store.chain_count(), 4u);
    EXPECT_EQ(store.segments().size(), 4u);

    TEST_LOG("All parts of a chain are connected, and as close to the curve as the tolerances say");
    for (uint32_t i = 0; i < 4; i++) {
      Piece whole = store.pieces().data()[i];
      EXPECT_FALSE(whole.is_line());

      uint32_t line_count = split_into_lines(store, i);
      EXPECT_GT(line_count, 8u);

      BLPoint last = whole.p0;
      double last_time = 0.0;
      uint32_t count = 0;

      EXPECT_EQ(store._visit_pieces(i, [&](const Piece& piece, uint32_t) noexcept -> BLResult {
        CurveRef ref = store.ref_of(piece);
        EXPECT_EQ(ref.curve_index, i);
        EXPECT_EQ(piece.p0, last);
        EXPECT_LT(bl_abs(ref.range.t0 - last_time), 1e-12);
        EXPECT_LT(ref.range.t0, ref.range.t1);

        double t = (ref.range.t0 + ref.range.t1) * 0.5;
        BLPoint middle = evaluate_curve(circle[i], t) * kPrecision;
        EXPECT_LE(distance_to_line(middle, piece.p0, piece.p1), kFlattenTolerance + 1.2 * kSimplifyTolerance * kPrecision);

        last = piece.p1;
        last_time = ref.range.t1;
        count++;
        return BL_SUCCESS;
      }), BL_SUCCESS);

      EXPECT_EQ(count, line_count);
      EXPECT_EQ(last, whole.p1);
      EXPECT_EQ(last_time, 1.0);
    }
  }
}

// Checks a piece, and all that it can be split into. Returns how many.
static uint32_t check_deviation(EdgeStore& store, uint32_t piece_index) noexcept {
  const EdgeStoreOptions& options = store._options;

  // A copy, as splitting it moves the original.
  Piece piece = store.pieces().data()[piece_index];
  double deviation = store.max_deviation(piece);
  EXPECT_EQ(deviation == 0.0, piece.is_line());

  CurveRef ref = store.ref_of(piece);
  const Curve& curve = store.curve_of(ref);

  double furthest = 0.0;
  for (uint32_t i = 0; i <= 32; i++) {
    double t = lerp(ref.range.t0, ref.range.t1, double(i) / 32.0);
    BLPoint p = evaluate_curve(curve, t) * options.precision;
    furthest = bl_max(furthest, distance_to_line(p, piece.p0, piece.p1));
  }

  // Quads are off by the simplify tolerance, and lines by the other one too.
  double error = 1.2 * options.simplify_tolerance * options.precision;
  EXPECT_LE(furthest, deviation + error + (piece.is_line() ? options.flatten_tolerance : 0.0));

  // Times have to match as well, even if a conic is replaced by quads that have others. Ends are rounded to pixels.
  EXPECT_LE(length(evaluate_curve(curve, ref.range.t0) * options.precision, piece.p0), error + 1.0);
  EXPECT_LE(length(evaluate_curve(curve, ref.range.t1) * options.precision, piece.p1), error + 1.0);

  // Not much larger either, or it would be of no use. The control point of a quad can be up to three times as far away as
  // its curve.
  EXPECT_LE(deviation, 3.0 * (furthest + error));

  bool is_split = false;
  EXPECT_EQ(store.split_piece(piece_index, is_split), BL_SUCCESS);
  if (!is_split) {
    return 1;
  }

  uint32_t halves = store.pieces().data()[piece_index].halves;
  uint32_t count = 1u + check_deviation(store, halves);
  return count + check_deviation(store, halves + 1u);
}

TEST_CASE(geometry_snap_round_deviation) {
  Curve curves[8] {};
  make_circle(curves, 50, 50, 30);

  // Both control points on one side.
  curves[4].type = CurveType::kCubic;
  curves[4].vtx[0] = BLPoint(0, 0);
  curves[4].vtx[1] = BLPoint(30, 1);
  curves[4].vtx[2] = BLPoint(40, 15);
  curves[4].vtx[3] = BLPoint(45, 60);

  // On different sides.
  curves[5].type = CurveType::kCubic;
  curves[5].vtx[0] = BLPoint(45, 60);
  curves[5].vtx[1] = BLPoint(80, 62);
  curves[5].vtx[2] = BLPoint(50, 99);
  curves[5].vtx[3] = BLPoint(90, 100);

  curves[6].type = CurveType::kQuad;
  curves[6].vtx[0] = BLPoint(90, 100);
  curves[6].vtx[1] = BLPoint(90, 180);
  curves[6].vtx[2] = BLPoint(200, 190);

  curves[7] = make_line(200, 190, 0, 0);

  ArenaAllocator allocator(4096);
  EdgeStore store(&allocator, EdgeStoreOptions{100.0, 0.01, 1.0, 0.5});
  EXPECT_EQ(store.init(Span<const Curve>(curves, 8), Span<const Curve>()), BL_SUCCESS);

  uint32_t count = 0;
  for (size_t i = 0; i < store.chain_count(); i++) {
    count += check_deviation(store, uint32_t(i));
  }
  EXPECT_GT(count, 100u);

  // Some of these parts are small enough to stay conics, others have to be split first.
  make_conic_circle(curves, 50, 50, 30, 0.4);
  make_conic_circle(curves + 4, 50, 50, 20, 0.0);

  EdgeStore conic_store(&allocator, EdgeStoreOptions{100.0, 0.01, 1.0, 0.5});
  EXPECT_EQ(conic_store.init(Span<const Curve>(curves, 8), Span<const Curve>()), BL_SUCCESS);
  EXPECT_FALSE(conic_store._conics.is_empty());

  count = 0;
  for (size_t i = 0; i < conic_store.chain_count(); i++) {
    count += check_deviation(conic_store, uint32_t(i));
  }
  EXPECT_GT(count, 100u);
}

// Lines that replace the curves of both circles, or of a circle and a triangle.
static size_t count_parts(Span<const Curve> a, Span<const Curve> b, bool& are_all_flat) noexcept {
  ArenaAllocator allocator(4096);
  EdgeStore store(&allocator, EdgeStoreOptions{1.0, 0.005, 100000.0, 0.5});
  EXPECT_EQ(store.init(a, b), BL_SUCCESS);
  EXPECT_EQ(store.add_intersections(), BL_SUCCESS);

  size_t count = 0;
  are_all_flat = true;

  for (size_t i = 0; i < store.chain_count(); i++) {
    Span<const Part> parts = store.parts_of(i);
    BLPoint last = store.pieces().data()[i].p0;

    for (const Part& part : parts) {
      EXPECT_EQ(part.p0, last);
      last = part.p1;
      are_all_flat &= part.first_piece == part.last_piece && store.pieces().data()[part.first_piece].is_line();
    }

    EXPECT_EQ(last, store.pieces().data()[i].p1);
    count += parts.size();
  }

  return count;
}

TEST_CASE(geometry_snap_round_parts) {
  Curve a[4];
  Curve b[4];
  bool are_all_flat;
  make_circle(a, 0, 0, 10000);

  auto count_with_circle = [&](double x, double y, double r) noexcept {
    make_circle(b, x, y, r);
    return count_parts(Span<const Curve>(a, 4), Span<const Curve>(b, 4), are_all_flat);
  };

  TEST_LOG("Curves are not flattened if nothing is close, also not where they meet");
  EXPECT_EQ(count_with_circle(30000, 0, 10000), 8u);
  EXPECT_LT(count_with_circle(0, 0, 9000), 40u);

  TEST_LOG("Curves are only flattened where they cross");
  EXPECT_LT(count_with_circle(5000, 2000, 10000), 30u);
  EXPECT_LT(count_with_circle(10000, 10000, 10000), 20u);
  {
    Curve triangle[] = {
      make_line(-9000, -20000, 20000, 9000),
      make_line(20000, 9000, 20000, -20000),
      make_line(20000, -20000, -9000, -20000)
    };
    EXPECT_LT(count_parts(Span<const Curve>(a, 4), Span<const Curve>(triangle, 3), are_all_flat), 20u);
  }

  // There can be slivers, which are found by comparing points.
  TEST_LOG("Curves are flattened everywhere if the other path is almost the same");
  EXPECT_GT(count_with_circle(0, 0, 10003), 200u);
  EXPECT_TRUE(are_all_flat);
}

// Number of curve parts without segments, as they are equal to an earlier one.
static uint32_t count_twins(const EdgeStore& store) noexcept {
  uint32_t count = 0;
  for (const CurvePart& part : store._curve_parts) {
    bool is_twin = part.next_twin != uint32_t(&part - store._curve_parts.data()) && part.first_segment == part.end_segment;
    count += is_twin;
  }
  return count;
}

TEST_CASE(geometry_snap_round_twins) {
  static constexpr double kPrecision = 100.0;
  static constexpr double kPixel = 1.0 / kPrecision;
  EdgeStoreOptions options { kPrecision, 0.005, 100.0, 0.5 };

  Curve a[8];
  Curve b[8];
  make_circle(a, 0, 0, 100);

  auto reverse = [](Curve* curves, size_t count) noexcept {
    for (size_t i = 0; i < count; i++) {
      Internal::swap(curves[i].vtx[0], curves[i].vtx[3]);
      Internal::swap(curves[i].vtx[1], curves[i].vtx[2]);
    }
    for (size_t i = 0; i < count / 2u; i++) {
      Internal::swap(curves[i], curves[count - 1u - i]);
    }
  };

  // Replaces a curve by two parts of it, and returns the number of curves.
  auto divide = [](Curve* curves, size_t count, size_t index, double t) noexcept -> size_t {
    for (size_t i = count; i > index + 1u; i--) {
      curves[i] = curves[i - 1u];
    }
    Curve whole = curves[index];
    curves[index + 1u] = whole;
    cubic_split(cubic_ref(whole.vtx), cubic_out(curves[index].vtx), cubic_out(curves[index + 1u].vtx), t);
    return count + 1u;
  };

  auto count_in = [&](size_t a_size, size_t b_size) noexcept -> uint32_t {
    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    EXPECT_EQ(store.init(Span<const Curve>(a, a_size), Span<const Curve>(b, b_size)), BL_SUCCESS);
    return count_twins(store);
  };

  TEST_LOG("Equal curves are only flattened once, and are part of both paths");
  for (bool is_reversed : {false, true}) {
    make_circle(b, 0, 0, 100);
    if (is_reversed) {
      reverse(b, 4);
    }

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;
    EXPECT_EQ(store.init(Span<const Curve>(a, 4), Span<const Curve>(b, 4)), BL_SUCCESS);
    EXPECT_EQ(store.chain_count(), 4u);
    EXPECT_EQ(count_twins(store), 4u);
    for (size_t i = 0; i < 4; i++) {
      EXPECT_EQ(store.path_mask_of(i), 3u);
    }

    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);
    EXPECT_LT(events.size(), 100u);
  }

  TEST_LOG("Curves without anything at their ends, and lines, have no twins");
  {
    make_circle(b, 300, 0, 100);
    EXPECT_EQ(count_in(4, 4), 0u);

    Curve line = make_line(0, 0, 10, 10);
    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    EXPECT_EQ(store.init(Span<const Curve>(&line, 1), Span<const Curve>(&line, 1)), BL_SUCCESS);
    EXPECT_EQ(count_twins(store), 0u);
  }

  TEST_LOG("Curves are the same up to half a pixel, if their ends are in the same one");
  {
    for (double distance : {0.4, 0.6}) {
      // A control point is only part of one curve.
      make_circle(b, 0, 0, 100);
      b[0].vtx[1].y += distance * kPixel;
      EXPECT_EQ(count_in(4, 4), distance < 0.5 ? 4u : 3u);

      // An end belongs to two.
      make_circle(b, 0, 0, 100);
      b[0].vtx[3].y += distance * kPixel;
      b[1].vtx[0].y += distance * kPixel;
      EXPECT_EQ(count_in(4, 4), distance < 0.5 ? 4u : 2u);
    }

    // Close enough, but in another pixel.
    make_circle(b, 0, 0, 100);
    b[0].vtx[3].y += 0.6 * kPixel;
    b[1].vtx[0].y += 0.6 * kPixel;
    a[0].vtx[3].y += 0.4 * kPixel;
    a[1].vtx[0].y += 0.4 * kPixel;
    EXPECT_EQ(count_in(4, 4), 2u);
    make_circle(a, 0, 0, 100);
  }

  TEST_LOG("Every path has edges along all of its curves, in their direction");
  for (bool is_reversed : {false, true}) {
    // Both circles are divided at other places, and another curve only in the second one.
    size_t a_size = divide(a, 4, 1, 0.6);
    make_circle(b, 0, 0, 100);
    size_t b_size = divide(b, 4, 1, 0.37);
    b_size = divide(b, b_size, 4, 0.5);
    if (is_reversed) {
      reverse(b, b_size);
    }

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, options);
    ArenaVector<SweepEvent> events;
    EXPECT_EQ(store.init(Span<const Curve>(a, a_size), Span<const Curve>(b, b_size)), BL_SUCCESS);
    // The curve that is divided in both has three parts.
    EXPECT_EQ(count_twins(store), 7u);
    EXPECT_EQ(store.add_intersections(), BL_SUCCESS);
    EXPECT_EQ(store.create_sweep_events(events), BL_SUCCESS);

    for (uint32_t path_index = 0; path_index < 2; path_index++) {
      const Curve* curves = path_index == 0 ? a : b;
      size_t size = path_index == 0 ? a_size : b_size;

      for (size_t i = 0; i < size; i++) {
        // Follow the edges, each one starts exactly where the previous one ends.
        double t = 0.0;
        for (bool is_found = true; is_found && t < 1.0;) {
          is_found = false;
          for (const SweepEvent& event : events) {
            const CurveRef& ref = event.ref;
            if (!event.is_left || ref.path_index != path_index || ref.curve_index != i || ref.range.t0 != t) {
              continue;
            }

            BLPoint start = (event.winding < 0 ? event.p1 : event.p0) / kPrecision;
            BLPoint end = (event.winding < 0 ? event.p0 : event.p1) / kPrecision;
            EXPECT_LT(ref.range.t0, ref.range.t1);
            EXPECT_LT(length(start, cubic_evaluate_precise(cubic_ref(curves[i].vtx), ref.range.t0)), 3.0 * kPixel);
            EXPECT_LT(length(end, cubic_evaluate_precise(cubic_ref(curves[i].vtx), ref.range.t1)), 3.0 * kPixel);

            t = ref.range.t1;
            is_found = true;
            break;
          }
        }
        EXPECT_EQ(t, 1.0);
      }
    }
    make_circle(a, 0, 0, 100);
  }
}

TEST_CASE(geometry_snap_round_conic_twins) {
  static constexpr double kPrecision = 100.0;

  Curve a[4];
  Curve b[4];
  make_conic_circle(a, 10, 20, 100, 0.0);

  // Starts somewhere else, so parts of it have other times.
  struct Variant { double angle; bool is_reversed; };
  const Variant variants[] = { {0.0, false}, {0.0, true}, {0.5, false}, {0.5, true}, {0.01, true} };

  for (const Variant& variant : variants) {
    make_conic_circle(b, 10, 20, 100, variant.angle);
    if (variant.is_reversed) {
      for (Curve& curve : b) {
        Internal::swap(curve.vtx[0], curve.vtx[2]);
      }
      Internal::swap(b[0], b[3]);
      Internal::swap(b[1], b[2]);
    }

    ArenaAllocator allocator(4096);
    EdgeStore store(&allocator, EdgeStoreOptions{kPrecision, 0.005, 100.0, 0.5});
    EXPECT_EQ(store.init(Span<const Curve>(a, 4), Span<const Curve>(b, 4)), BL_SUCCESS);

    TEST_LOG("All of a rotated circle is shared, angle %g", variant.angle);
    EXPECT_EQ(count_twins(store), variant.angle == 0.0 ? 4u : 8u);

    TEST_LOG("Times of a twin are at the same place");
    for (size_t i = 0; i < store.chain_count(); i++) {
      EXPECT_EQ(store.path_mask_of(i), 3u);
      EXPECT_EQ(store.visit_twins(i, [&](const CurvePart& first, const CurvePart& twin) noexcept -> BLResult {
        EXPECT_EQ(twin.ref.reversed != 0u, variant.is_reversed);

        for (uint32_t k = 0; k < 8; k++) {
          CurveRef ref = first.ref;
          ref.range = TimeRange{lerp(first.ref.range.t0, first.ref.range.t1, k / 8.0), lerp(first.ref.range.t0, first.ref.range.t1, (k + 1) / 8.0)};

          CurveRef other = twin.ref_to_twin(first, ref);
          EXPECT_LT(other.range.t0, other.range.t1);

          BLPoint p0 = evaluate_curve(store.curve_of(other), variant.is_reversed ? other.range.t1 : other.range.t0);
          BLPoint p1 = evaluate_curve(store.curve_of(other), variant.is_reversed ? other.range.t0 : other.range.t1);
          EXPECT_LT(length(p0, evaluate_curve(store.curve_of(ref), ref.range.t0)), 1e-9);
          EXPECT_LT(length(p1, evaluate_curve(store.curve_of(ref), ref.range.t1)), 1e-9);
        }
        return BL_SUCCESS;
      }), BL_SUCCESS);
    }
  }

  TEST_LOG("Conics are not twins of cubics, or of a slightly larger circle");
  {
    ArenaAllocator allocator(4096);
    make_circle(b, 10, 20, 100);

    EdgeStore store(&allocator, EdgeStoreOptions{kPrecision, 0.005, 100.0, 0.5});
    EXPECT_EQ(store.init(Span<const Curve>(a, 4), Span<const Curve>(b, 4)), BL_SUCCESS);
    EXPECT_EQ(count_twins(store), 0u);

    make_conic_circle(b, 10, 20, 100.02, 0.0);
    EdgeStore other_store(&allocator, EdgeStoreOptions{kPrecision, 0.005, 100.0, 0.5});
    EXPECT_EQ(other_store.init(Span<const Curve>(a, 4), Span<const Curve>(b, 4)), BL_SUCCESS);
    EXPECT_EQ(count_twins(other_store), 0u);
  }
}

// Finds which of `points` are on a cubic.
static void find_vertices_on(ArenaAllocator& allocator, ArenaVector<VertexIndex::Split>& dst, const Cubic<BLPoint>& cubic, std::initializer_list<BLPoint> points, double max_distance) noexcept {
  ArenaVector<Curve> curves;
  for (const BLPoint& p : points) {
    EXPECT_EQ(curves.append(&allocator, make_line(p.x, p.y, -500, -500)), BL_SUCCESS);
  }

  VertexIndex vertices;
  EXPECT_EQ(vertices.init(&allocator, Span<const Curve>(curves.data(), curves.size()), Span<const Curve>()), BL_SUCCESS);

  bool is_start_shared;
  bool is_end_shared;
  EXPECT_EQ(vertices.find_on(&allocator, dst, cubic_ref(cubic), max_distance, max_distance, is_start_shared, is_end_shared), BL_SUCCESS);
}

TEST_CASE(geometry_snap_round_vertex_index) {
  static constexpr double kMaxDistance = 0.001;

  ArenaAllocator allocator(4096);
  ArenaVector<VertexIndex::Split> splits;

  Cubic<BLPoint> arch(BLPoint(0, 0), BLPoint(20, 90), BLPoint(80, 90), BLPoint(100, 0));
  auto on_arch = [&](double t) noexcept { return cubic_evaluate_precise(cubic_ref(arch), t); };

  TEST_LOG("Vertices on a curve are found in the order of time");
  {
    find_vertices_on(allocator, splits, arch, { on_arch(0.7), on_arch(0.01), on_arch(0.25), BLPoint(50, 50) }, kMaxDistance);
    EXPECT_EQ(splits.size(), 3u);

    const double expected[] = { 0.01, 0.25, 0.7 };
    for (size_t i = 0; i < 3; i++) {
      EXPECT_LT(bl_abs(splits[i].t - expected[i]), 1e-6);
    }
  }

  TEST_LOG("Only vertices that are close enough are found, and they are not moved");
  {
    BLPoint top = on_arch(0.5);
    find_vertices_on(allocator, splits, arch, { BLPoint(top.x, top.y + 1.1 * kMaxDistance) }, kMaxDistance);
    EXPECT_EQ(splits.size(), 0u);

    BLPoint near(top.x, top.y + 0.9 * kMaxDistance);
    find_vertices_on(allocator, splits, arch, { near }, kMaxDistance);
    EXPECT_EQ(splits.size(), 1u);
    EXPECT_EQ(splits[0].vertex, near);
  }

  TEST_LOG("The same vertices are found along both axes");
  {
    BLPoint p = on_arch(0.3);

    // Many others in the same column or row make it search along the other axis.
    const BLPoint steps[] = { BLPoint(0, 200), BLPoint(200, 0) };
    for (const BLPoint& step : steps) {
      ArenaVector<Curve> curves;
      for (int i = -50; i <= 50; i++) {
        EXPECT_EQ(curves.append(&allocator, make_line(p.x + i * step.x, p.y + i * step.y, -500, -500)), BL_SUCCESS);
      }

      VertexIndex vertices;
      EXPECT_EQ(vertices.init(&allocator, Span<const Curve>(curves.data(), curves.size()), Span<const Curve>()), BL_SUCCESS);

      // It only sorts by y after enough searches.
      for (uint32_t i = 0; i < 1200; i++) {
        bool is_start_shared;
        bool is_end_shared;
        EXPECT_EQ(vertices.find_on(&allocator, splits, cubic_ref(arch), kMaxDistance, kMaxDistance, is_start_shared, is_end_shared), BL_SUCCESS);
        EXPECT_EQ(splits.size(), 1u);
        EXPECT_LT(bl_abs(splits[0].t - 0.3), 1e-6);
        EXPECT_EQ(splits[0].vertex, p);
      }

      // Every vertex of the column has an x that the curve has as well, but only one of the row.
      EXPECT_EQ(vertices._by_y.is_empty(), step.x != 0.0);
    }
  }

  TEST_LOG("The ends of a curve and equal vertices are ignored");
  {
    find_vertices_on(allocator, splits, arch, { arch[0], arch[3] }, kMaxDistance);
    EXPECT_EQ(splits.size(), 0u);

    find_vertices_on(allocator, splits, arch, { on_arch(0.4), on_arch(0.4) }, kMaxDistance);
    EXPECT_EQ(splits.size(), 1u);
  }

  TEST_LOG("Both times are found where a curve crosses itself");
  {
    // It's symmetric, so it crosses itself at x=50, at two times that add up to 1. It's also there at 0.5.
    Cubic<BLPoint> loop(BLPoint(0, 0), BLPoint(150, 80), BLPoint(-50, 80), BLPoint(100, 0));
    double t0 = 0.0;
    double t1 = 0.45;
    for (uint32_t i = 0; i < 100; i++) {
      double t = (t0 + t1) * 0.5;
      (cubic_evaluate_precise(cubic_ref(loop), t).x < 50.0 ? t0 : t1) = t;
    }

    find_vertices_on(allocator, splits, loop, { cubic_evaluate_precise(cubic_ref(loop), t0) }, kMaxDistance);
    EXPECT_EQ(splits.size(), 2u);
    EXPECT_LT(bl_abs(splits[0].t - t0), 1e-6);
    EXPECT_LT(bl_abs(splits[1].t - (1.0 - t0)), 1e-6);
  }

  TEST_LOG("Vertices on a conic are found as well");
  {
    Conic<BLPoint> conic(BLPoint(0, 0), BLPoint(50, 120), BLPoint(100, 0), 3.0);
    BLPoint on_conic[] = {
      eval_conic_precise(conic.vtx, conic.w, BLPoint(0.2, 0.2)),
      eval_conic_precise(conic.vtx, conic.w, BLPoint(0.85, 0.85)),
      BLPoint(50, 50)
    };

    Curve curves[3];
    for (size_t i = 0; i < 3; i++) {
      curves[i] = make_line(on_conic[i].x, on_conic[i].y, -500, -500);
    }

    VertexIndex vertices;
    EXPECT_EQ(vertices.init(&allocator, Span<const Curve>(curves, 3), Span<const Curve>()), BL_SUCCESS);

    bool is_start_shared;
    bool is_end_shared;
    EXPECT_EQ(vertices.find_on(&allocator, splits, conic_ref(conic), kMaxDistance, kMaxDistance, is_start_shared, is_end_shared), BL_SUCCESS);
    EXPECT_EQ(splits.size(), 2u);
    EXPECT_LT(bl_abs(splits[0].t - 0.2), 1e-6);
    EXPECT_LT(bl_abs(splits[1].t - 0.85), 1e-6);
  }

  TEST_LOG("Quads and cubics are split exactly at the vertices, without gaps");
  {
    static constexpr double kPrecision = 100.0;

    Curve curves[2] {};
    curves[0].type = CurveType::kCubic;
    curves[1].type = CurveType::kQuad;
    for (size_t i = 0; i < 4; i++) {
      curves[0].vtx[i] = arch[i];
    }
    curves[1].vtx[0] = BLPoint(100, 0);
    curves[1].vtx[1] = BLPoint(50, -90);
    curves[1].vtx[2] = BLPoint(0, 0);

    BLPoint on_curve[] = { on_arch(0.3), quad_evaluate_precise(quad_ref(curves[1].vtx), 0.3) };
    for (const BLPoint& p : on_curve) {
      BLPoint vertex(p.x + 0.0005, p.y);
      Curve other = make_line(vertex.x, vertex.y, -500, -500);

      EdgeStore store(&allocator, EdgeStoreOptions{kPrecision, 0.005, 100.0, 0.5});
      EXPECT_EQ(store.init(Span<const Curve>(curves, 2), Span<const Curve>(&other, 1)), BL_SUCCESS);

      uint32_t count = 0;
      BLPoint last = curves[1].last() * kPrecision;
      for (const Segment& segment : store.segments()) {
        if (segment.ref.path_index == 0) {
          count += segment.first() == vertex * kPrecision;
          EXPECT_LT(length_squared(segment.first(), last), 1e-12);
          last = segment.last();
        }
      }
      EXPECT_EQ(count, 1u);
    }
  }
}

} // {bl::Geometry::SnapRound::Tests}

#endif // BL_TEST
