// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>

#include <blend2d/axl/fixedarray_p.h>
#include <blend2d/axl/math_p.h>
#include <blend2d/core/path_boolean_p.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/geometry/path_graph_p.h>

namespace bl::PathBoolean {

using Geometry::SnapRound::Curve;
using Geometry::SnapRound::CurveType;

// bl::PathBoolean - Reading
// =========================

//! Conics with a larger weight are halved before they are approximated by quads of equal steps, as those would miss the
//! sharp bend of a heavy conic.
static constexpr double kMaxConicWeight = 2.0;

//! Returns whether a conic is so close to the line between its ends that its weight doesn't matter.
static BL_INLINE bool is_conic_flat(Geometry::ConicRef conic, double max_distance) noexcept {
  BLPoint line = conic[2] - conic[0];
  BLPoint v = conic[1] - conic[0];

  // The conic is inside of its control polygon, so it's enough that the control point is close to the line.
  double length_sq = Geometry::magnitude_squared(line);
  if (length_sq != 0.0) {
    v -= line * bl_clamp(Geometry::dot(v, line) / length_sq, 0.0, 1.0);
  }

  return Geometry::magnitude_squared(v) <= Math::square(max_distance);
}

class CurveReader {
public:
  BL_NONCOPYABLE(CurveReader)

  ArenaAllocator* _allocator;
  ArenaVector<Curve>& _dst;
  double _simplify_tolerance;
  double _max_coordinate;

  BLPoint _start {};
  BLPoint _last {};
  uint32_t _figure_index = 0;
  bool _is_open = false;

  BL_INLINE CurveReader(ArenaAllocator* allocator, ArenaVector<Curve>& dst, double simplify_tolerance, double max_coordinate) noexcept
    : _allocator(allocator),
      _dst(dst),
      _simplify_tolerance(simplify_tolerance),
      _max_coordinate(max_coordinate) {}

  [[nodiscard]]
  BLResult read(BLPathView view) noexcept {
    PathIterator it(view);

    while (it.has_command()) {
      BLPathCmd cmd = it.command();

      if (cmd == BL_PATH_CMD_CLOSE) {
        BL_PROPAGATE(close_figure());
        it.advance<BL_PATH_CMD_CLOSE>();
        continue;
      }

      if (cmd == BL_PATH_CMD_MOVE) {
        BL_PROPAGATE(check_vertices(it.vertex_ptr(), 1));
        BL_PROPAGATE(close_figure());

        _start = it.vertex(0);
        _last = _start;
        _is_open = true;
        it.advance<BL_PATH_CMD_MOVE>();
        continue;
      }

      if (BL_UNLIKELY(!_is_open)) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }

      switch (cmd) {
        case BL_PATH_CMD_LINE: {
          BL_PROPAGATE(check_vertices(it.vertex_ptr(), 1));
          BL_PROPAGATE(add_curve(CurveType::kLine, it.vertex_ptr()));
          it.advance<BL_PATH_CMD_LINE>();
          break;
        }

        case BL_PATH_CMD_QUAD: {
          BL_PROPAGATE(check_vertices(it.vertex_ptr(), 2));
          BL_PROPAGATE(add_curve(CurveType::kQuad, it.vertex_ptr()));
          it.advance<BL_PATH_CMD_QUAD>();
          break;
        }

        case BL_PATH_CMD_CONIC: {
          BL_PROPAGATE(check_vertices(it.vertex_ptr(), 2));
          BL_PROPAGATE(add_conic(it.vertex_ptr(), it.weight()));
          it.advance<BL_PATH_CMD_CONIC>();
          break;
        }

        case BL_PATH_CMD_CUBIC: {
          BL_PROPAGATE(check_vertices(it.vertex_ptr(), 3));
          BL_PROPAGATE(add_curve(CurveType::kCubic, it.vertex_ptr()));
          it.advance<BL_PATH_CMD_CUBIC>();
          break;
        }

        default:
          return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
    }

    return close_figure();
  }

  [[nodiscard]]
  BL_INLINE BLResult check_vertices(const BLPoint* vertices, size_t count) const noexcept {
    for (size_t i = 0; i < count; i++) {
      // Written so that NaN is rejected as well.
      if (BL_UNLIKELY(!(bl_abs(vertices[i].x) <= _max_coordinate && bl_abs(vertices[i].y) <= _max_coordinate))) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
    }

    return BL_SUCCESS;
  }

  //! Adds a curve from the last vertex, `vertices` are the ones after it.
  [[nodiscard]]
  BL_INLINE BLResult add_curve(CurveType type, const BLPoint* vertices) noexcept {
    Curve curve {};
    curve.type = type;
    curve.figure_index = _figure_index;
    curve.vtx[0] = _last;

    for (size_t i = 0; i < size_t(type); i++) {
      curve.vtx[i + 1] = vertices[i];
    }

    _last = curve.last();
    return _dst.append(_allocator, curve);
  }

  //! Adds quads that replace a conic, which starts at the last vertex.
  [[nodiscard]]
  BLResult add_conic_quads(Geometry::ConicRef conic) noexcept {
    if (is_conic_flat(conic, _simplify_tolerance)) {
      return add_curve(CurveType::kQuad, conic.vtx + 1);
    }

    // The weight of both halves is `sqrt((1 + w) / 2)`, so even the largest one is small enough after 10 times. This also
    // can't overflow, unlike splitting a conic with a huge weight somewhere else.
    if (conic.w > kMaxConicWeight) {
      Geometry::Conic<BLPoint> a;
      Geometry::Conic<BLPoint> b;
      Geometry::conic_split(conic, Geometry::conic_out(a), Geometry::conic_out(b));

      BL_PROPAGATE(add_conic_quads(Geometry::conic_ref(a)));
      return add_conic_quads(Geometry::conic_ref(b));
    }

    return Geometry::approximate_conic_with_quads(conic, _simplify_tolerance, [&](Geometry::QuadRef quad) noexcept -> BLResult {
      return add_curve(CurveType::kQuad, quad.vtx + 1);
    });
  }

  [[nodiscard]]
  BLResult add_conic(const BLPoint* vertices, double weight) noexcept {
    // The weight of a conic that is part of a figure is always positive, others go through infinity.
    if (BL_UNLIKELY(!(weight > 0.0 && Math::is_finite(weight)))) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    // The last quad ends exactly where the conic does, so there is no gap before the next curve.
    Geometry::Conic<BLPoint> conic(_last, vertices[0], vertices[1], weight);
    return add_conic_quads(Geometry::conic_ref(conic));
  }

  //! Only areas are operated on, so figures are always closed. The comparison is exact, as a gap of any size could
  //! otherwise become one between pixels.
  [[nodiscard]]
  BL_INLINE BLResult close_figure() noexcept {
    if (_is_open && _last != _start) {
      BLPoint start = _start;
      BL_PROPAGATE(add_curve(CurveType::kLine, &start));
    }

    _figure_index++;
    _is_open = false;
    return BL_SUCCESS;
  }
};

// bl::PathBoolean - Folded Curves
// ===============================

//! Times where a curve turns back, in order.
using CurveTurns = FixedArray<double, 2>;

//! Finds the real roots of `a * t^2 + 2 * half_b * t + c`, in order. Returns false if there are none.
//!
//! Unlike `Math::quad_roots()`, which clamps the discriminant, there are no roots if they are complex. If only `a` is
//! zero, one of them is infinite.
static BL_INLINE bool quadratic_roots(double a, double half_b, double c, double& t0, double& t1) noexcept {
  double d = half_b * half_b - a * c;
  if ((a == 0.0 && half_b == 0.0) || d < 0.0) {
    return false;
  }

  d = Math::sqrt(d);
  t0 = d / a;
  t1 = -d / a;

  if (half_b != 0.0) {
    double q = half_b > 0.0 ? -half_b - d : -half_b + d;
    t0 = q / a;
    t1 = c / q;
  }

  if (t0 > t1) {
    Internal::swap(t0, t1);
  }

  return true;
}

//! Finds the turns of a quad or cubic that is on a straight line, others have none.
static CurveTurns find_turns(const Curve& curve, double tolerance) noexcept {
  CurveTurns turns;
  size_t last = size_t(curve.type);

  // The line goes from the start of the curve to the vertex that is the furthest from it.
  BLPoint line {};
  for (size_t i = 1; i <= last; i++) {
    BLPoint v = curve.vtx[i] - curve.vtx[0];
    if (i == 1 || Geometry::magnitude_squared(v) > Geometry::magnitude_squared(line)) {
      line = v;
    }
  }

  double max_cross = tolerance * Geometry::magnitude(line);
  for (size_t i = 1; i <= last; i++) {
    if (!(bl_abs(Geometry::cross(line, curve.vtx[i] - curve.vtx[0])) <= max_cross)) {
      return turns;
    }
  }

  auto add_turn = [&](double t) noexcept { turns.append_if(t, Geometry::SnapRound::is_inner_time(t)); };

  // Roots of the derivative along the line.
  if (curve.type == CurveType::kQuad) {
    Geometry::QuadDerivativeCoefficients dc = Geometry::quad_derivative_coefficients(Geometry::quad_ref(curve.vtx));
    double a = Geometry::dot(dc.a, line);

    if (a != 0.0) {
      add_turn(-Geometry::dot(dc.b, line) / a);
    }
  }
  else {
    Geometry::CubicDerivativeCoefficients dc = Geometry::cubic_derivative_coefficients(Geometry::cubic_ref(curve.vtx));

    double t0;
    double t1;
    if (quadratic_roots(Geometry::dot(dc.a, line), 0.5 * Geometry::dot(dc.b, line), Geometry::dot(dc.c, line), t0, t1)) {
      add_turn(t0);
      add_turn(t1);
    }
  }

  return turns;
}

//! Replaces folded curves by lines, starting at index `start`.
[[nodiscard]]
static BLResult replace_folded_curves(ArenaAllocator* allocator, ArenaVector<Curve>& curves, size_t start, double tolerance) noexcept {
  size_t end = curves.size();

  for (size_t i = start; i < end; i++) {
    if (curves[i].type == CurveType::kLine) {
      continue;
    }

    CurveTurns turns = find_turns(curves[i], tolerance);
    if (turns.is_empty()) {
      continue;
    }

    // Copied, as adding lines can move the curves.
    Curve curve = curves[i];

    Curve line {};
    line.type = CurveType::kLine;
    line.figure_index = curve.figure_index;
    line.vtx[1] = curve.vtx[0];

    for (size_t k = 0; k < turns.size(); k++) {
      line.vtx[0] = line.vtx[1];
      line.vtx[1] = curve.type == CurveType::kQuad
        ? Geometry::quad_evaluate_precise(Geometry::quad_ref(curve.vtx), turns[k])
        : Geometry::cubic_evaluate_precise(Geometry::cubic_ref(curve.vtx), turns[k]);
      BL_PROPAGATE(curves.append(allocator, line));
    }

    // The last line takes the place of the curve.
    line.vtx[0] = line.vtx[1];
    line.vtx[1] = curve.last();
    curves[i] = line;
  }

  return BL_SUCCESS;
}

// bl::PathBoolean - Interface
// ===========================

BLResult read_curves(
  ArenaAllocator* allocator,
  ArenaVector<Curve>& dst,
  BLPathView view,
  double simplify_tolerance,
  double fold_tolerance,
  double max_coordinate) noexcept {

  // Every curve needs a command, and closing a figure adds at most one line per move command.
  BL_PROPAGATE(dst.reserve(allocator, dst.size() + view.vertex_count));

  size_t start = dst.size();
  BL_PROPAGATE(CurveReader(allocator, dst, simplify_tolerance, max_coordinate).read(view));
  return replace_folded_curves(allocator, dst, start, fold_tolerance);
}

// bl::PathBoolean - Sweep
// =======================

using Geometry::PathGraph::RefGraph;
using Geometry::SnapRound::kInvalidIndex;
using Geometry::SnapRound::SweepEvent;

//! Operator and fill rules, decides which regions are part of the result.
struct Operation {
  BLBooleanOp op;
  BLFillRule a_fill_rule;
  BLFillRule b_fill_rule;

  static BL_INLINE bool is_inside(int32_t winding, BLFillRule fill_rule) noexcept {
    return fill_rule == BL_FILL_RULE_EVEN_ODD ? (winding & 1) != 0 : winding != 0;
  }

  BL_INLINE bool is_in_result(int32_t a_winding, int32_t b_winding) const noexcept {
    bool in_a = is_inside(a_winding, a_fill_rule);
    bool in_b = is_inside(b_winding, b_fill_rule);

    switch (op) {
      case BL_BOOLEAN_OP_AND:
        return in_a && in_b;
      case BL_BOOLEAN_OP_OR:
        return in_a || in_b;
      case BL_BOOLEAN_OP_XOR:
        return in_a != in_b;
      case BL_BOOLEAN_OP_AND_NOT:
        return in_a && !in_b;
      case BL_BOOLEAN_OP_NOT_AND:
        return !in_a && in_b;
      default:
        return in_b;
    }
  }
};

//! Edges that cross the sweep line, sorted along it.
//!
//! Every event moves a part of the status, and right events sum the windings after their edge. So only pointers are
//! sorted, and windings are in a separate array, along with their sum for each block of it.
class SweepStatus {
public:
  BL_NONCOPYABLE(SweepStatus)

  static inline constexpr size_t kBlockSize = 64;

  //! Winding numbers of a region, or how much an edge changes them - which is zero for the path it's not part of.
  struct Windings {
    int32_t a;
    int32_t b;

    BL_INLINE Windings& operator+=(const Windings& other) noexcept {
      a += other.a;
      b += other.b;
      return *this;
    }

    BL_INLINE Windings& operator-=(const Windings& other) noexcept {
      a -= other.a;
      b -= other.b;
      return *this;
    }
  };

  //! Which side of an edge is inside of the result.
  enum class InsideSide : uint32_t {
    //! Neither or both, so the edge is not part of the result.
    kNone,
    kBefore,
    kAfter
  };

  ArenaAllocator* _allocator;
  ArenaVector<const SweepEvent*> _events;
  //! Windings of each event.
  ArenaVector<Windings> _windings;
  //! Sum of each block of `_windings`.
  ArenaVector<Windings> _sums;

  BL_INLINE explicit SweepStatus(ArenaAllocator* allocator) noexcept
    : _allocator(allocator) {}

  BL_INLINE const SweepEvent& event_at(size_t index) const noexcept { return *_events[index]; }

  //! Adds a left event, which must outlive the status.
  [[nodiscard]]
  BLResult insert(const SweepEvent& left) noexcept {
    // After all edges that are equal.
    size_t index = lower_bound(_events.data(), _events.size(), left, [](const SweepEvent* item, const SweepEvent& value) noexcept -> bool {
      return !is_before(value, *item);
    });

    Windings windings {0, 0};
    (left.ref.path_index == 0 ? windings.a : windings.b) = left.winding;

    BL_PROPAGATE(_events.insert(_allocator, index, &left));
    BL_PROPAGATE(_windings.insert(_allocator, index, windings));

    if (_sums.size() * kBlockSize < _windings.size()) {
      BL_PROPAGATE(_sums.append(_allocator, Windings{0, 0}));
    }

    // The last one of each block moved to the start of the next one.
    size_t block = index / kBlockSize;
    _sums[block] += windings;
    for (size_t i = block + 1; i < _sums.size(); i++) {
      const Windings& moved = _windings[i * kBlockSize];
      _sums[i - 1] -= moved;
      _sums[i] += moved;
    }

    return BL_SUCCESS;
  }

  //! Returns the index of the first edge that is equal to the one of `left`, or `SIZE_MAX` if there is none.
  //!
  //! It can come from another left event if edges overlap.
  size_t find(const SweepEvent& left) const noexcept {
    size_t index = lower_bound(_events.data(), _events.size(), left, [](const SweepEvent* item, const SweepEvent& value) noexcept -> bool {
      return is_before(*item, value);
    });

    if (index < _events.size() && is_same_edge(*_events[index], left)) {
      return index;
    }

    // Only if the order is inconsistent. That is rare, but happens if cross products are too large for a double, which is
    // the case for coordinates of about 1e9 pixels, or if rounded edges still cross each other by less than a pixel.
    for (size_t i = 0; i < _events.size(); i++) {
      if (is_same_edge(*_events[i], left)) {
        return i;
      }
    }

    return SIZE_MAX;
  }

  void remove(size_t index) noexcept {
    // The first one of each block moves to the end of the previous one.
    size_t block = index / kBlockSize;
    _sums[block] -= _windings[index];
    for (size_t i = block + 1; i < _sums.size(); i++) {
      const Windings& moved = _windings[i * kBlockSize];
      _sums[i - 1] += moved;
      _sums[i] -= moved;
    }

    _events.remove_at(index);
    _windings.remove_at(index);
    _sums.truncate((_windings.size() + kBlockSize - 1u) / kBlockSize);
  }

  //! Returns which side of the edge at `index` is inside of the result.
  //!
  //! `index` must be the first of its equal edges. They are handled as one, so their windings are reset, and then the
  //! others are not part of the result again.
  InsideSide take_inside_side(size_t index, const Operation& operation) noexcept {
    if (_windings[index].a == 0 && _windings[index].b == 0) {
      return InsideSide::kNone;
    }

    size_t end = index + 1u;
    while (end < _events.size() && is_same_edge(*_events[end], *_events[index])) {
      end++;
    }

    // Subtract the windings of everything after the edges, and then those of the edges as well.
    Windings after {0, 0};
    size_t next_block = end / kBlockSize + 1u;
    size_t block_end = bl_min(next_block * kBlockSize, _windings.size());

    for (size_t i = end; i < block_end; i++) {
      after -= _windings[i];
    }

    for (size_t i = next_block; i < _sums.size(); i++) {
      after -= _sums[i];
    }

    Windings before = after;
    for (size_t i = index; i < end; i++) {
      before -= _windings[i];
      _sums[i / kBlockSize] -= _windings[i];
      _windings[i] = Windings{0, 0};
    }

    bool in_before = operation.is_in_result(before.a, before.b);
    bool in_after = operation.is_in_result(after.a, after.b);

    if (in_before == in_after) {
      return InsideSide::kNone;
    }

    return in_before ? InsideSide::kBefore : InsideSide::kAfter;
  }

private:
  static BL_INLINE bool is_before(const SweepEvent& a, const SweepEvent& b) noexcept {
    return Geometry::SnapRound::is_before_in_status(a, b);
  }

  static BL_INLINE bool is_same_edge(const SweepEvent& a, const SweepEvent& b) noexcept {
    return a.p0 == b.p0 && a.p1 == b.p1;
  }
};

//! Creates the edges of the result, which have the inside on the same side. Events are in pixels, but nodes are in units
//! of the input paths, `precision` is the number of pixels per unit.
[[nodiscard]]
static BLResult sweep(ArenaAllocator* allocator, RefGraph& dst, const ArenaVector<SweepEvent>& events, double precision, const Operation& operation) noexcept {
  // Left event of an edge, and the index of its point.
  struct LeftEvent {
    const SweepEvent* event;
    uint32_t point_index;
  };

  if (BL_UNLIKELY(events.size() >= kInvalidIndex)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }

  ArenaVector<LeftEvent> left_events;
  BL_PROPAGATE(left_events.resize(allocator, events.size() / 2u, LeftEvent{nullptr, 0u}));
  BL_PROPAGATE(dst.reserve(allocator, events.size() / 2u));

  // Events are sorted by point, so the ones at the same point are consecutive. Points are numbered in that order, and
  // only get a node when they are used.
  ArenaVector<uint32_t> point_nodes;
  BL_PROPAGATE(point_nodes.reserve(allocator, events.size()));
  BLPoint current_point {};

  auto node_at = [&](uint32_t point_index, const BLPoint& p, uint32_t& node_out) noexcept -> BLResult {
    uint32_t& node = point_nodes[point_index];
    if (node == kInvalidIndex) {
      node = uint32_t(dst.nodes.size());
      BL_PROPAGATE(dst.nodes.append(allocator, p / precision));
    }

    node_out = node;
    return BL_SUCCESS;
  };

  SweepStatus status(allocator);

  for (const SweepEvent& event : events) {
    if (point_nodes.is_empty() || event.p0 != current_point) {
      point_nodes.append_unsafe(kInvalidIndex);
      current_point = event.p0;
    }

    uint32_t point_index = uint32_t(point_nodes.size() - 1u);

    if (event.is_left) {
      left_events[event.edge_index] = LeftEvent{&event, point_index};
      BL_PROPAGATE(status.insert(event));
      continue;
    }

    // The left event always comes first, and every right event removes one of the equal edges. So there is one left, even
    // if the order of the status is inconsistent.
    const SweepEvent* left = left_events[event.edge_index].event;
    BL_ASSERT(left != nullptr);

    size_t index = status.find(*left);
    BL_ASSERT(index != SIZE_MAX);

    const SweepEvent& edge = status.event_at(index);
    SweepStatus::InsideSide side = status.take_inside_side(index, operation);

    if (side != SweepStatus::InsideSide::kNone) {
      uint32_t from;
      uint32_t to;
      BL_PROPAGATE(node_at(left_events[edge.edge_index].point_index, edge.p0, from));
      BL_PROPAGATE(node_at(point_index, edge.p1, to));

      Geometry::SnapRound::CurveRef ref = edge.ref;
      ref.reversed = uint32_t(edge.winding < 0);

      if (side == SweepStatus::InsideSide::kBefore) {
        Internal::swap(from, to);
        ref.reversed ^= 1u;
      }

      BL_PROPAGATE(dst.add_edge(allocator, from, to, ref));
    }

    status.remove(index);
  }

  return dst.update_lists(allocator);
}

// bl::PathBoolean - Combine
// =========================

//! Bounding box of all vertices, or one that overlaps nothing if there are none.
static BLBox vertex_bounding_box(const ArenaVector<Curve>& curves) noexcept {
  BLBox box(Math::inf<double>(), Math::inf<double>(), -Math::inf<double>(), -Math::inf<double>());
  for (const Curve& curve : curves) {
    for (size_t i = 0; i <= size_t(curve.type); i++) {
      Geometry::bound(box, curve.vtx[i]);
    }
  }
  return box;
}

BLResult combine_paths(
  BLPathCore* dst,
  BLPathView a,
  BLPathView b,
  BLBooleanOp op,
  BLFillRule a_fill_rule,
  BLFillRule b_fill_rule,
  double tolerance) noexcept {

  // Further out, doubles are too coarse for the grid and results get wrong. Cross products must not overflow either.
  double max_coordinate = bl_min(1e14 * tolerance, 1e150);
  double simplify_tolerance = 0.5 * tolerance;
  double fold_tolerance = kMaxFoldError * tolerance;

  ArenaAllocator allocator(65536);
  ArenaVector<Curve> a_curves;
  ArenaVector<Curve> b_curves;

  // The result doesn't depend on A if it's just B.
  if (op != BL_BOOLEAN_OP_COPY) {
    BL_PROPAGATE(read_curves(&allocator, a_curves, a, simplify_tolerance, fold_tolerance, max_coordinate));
  }
  BL_PROPAGATE(read_curves(&allocator, b_curves, b, simplify_tolerance, fold_tolerance, max_coordinate));

  // Rounding can't change that this is empty. It keeps the order of coordinates, so outlines can meet, but not cross.
  if (op == BL_BOOLEAN_OP_AND && !Geometry::overlaps(vertex_bounding_box(a_curves), vertex_bounding_box(b_curves))) {
    return BL_SUCCESS;
  }

  Geometry::SnapRound::EdgeStoreOptions options;
  options.precision = 1.0 / tolerance;
  options.simplify_tolerance = simplify_tolerance;
  options.split_quad_tolerance = 10000.0 * tolerance;
  options.flatten_tolerance = 0.5;

  Geometry::SnapRound::EdgeStore store(&allocator, options);
  BL_PROPAGATE(store.init(a_curves.as_span(), b_curves.as_span()));
  BL_PROPAGATE(store.add_intersections());

  ArenaVector<SweepEvent> events;
  BL_PROPAGATE(store.create_sweep_events(events));

  RefGraph ref_graph;
  BL_PROPAGATE(sweep(&allocator, ref_graph, events, options.precision, Operation{op, a_fill_rule, b_fill_rule}));

  // A union never loses regions.
  bool only_gaps = op == BL_BOOLEAN_OP_OR;
  BL_PROPAGATE(Geometry::PathGraph::remove_slivers(&allocator, ref_graph, store, tolerance, only_gaps));

  Geometry::PathGraph::CurveGraph curve_graph;
  BL_PROPAGATE(Geometry::PathGraph::stitch_graph(&allocator, curve_graph, ref_graph, store, tolerance));
  return Geometry::PathGraph::append_graph_to_path(&allocator, dst, curve_graph);
}

} // {bl::PathBoolean}

// bl::Path - API - Combine
// ========================

BL_API_IMPL BLResult bl_path_combine(
    BLPathCore* dst,
    const BLPathCore* a,
    const BLPathCore* b,
    BLBooleanOp op,
    BLFillRule a_fill_rule,
    BLFillRule b_fill_rule,
    double tolerance) noexcept {

  BL_ASSERT(bl::ObjectLayer::is_object_valid(dst));
  BL_ASSERT(bl::ObjectLayer::is_object_valid(a));
  BL_ASSERT(bl::ObjectLayer::is_object_valid(b));

  if (tolerance == 0.0) {
    tolerance = 0.01;
  }

  // Squares of distances that are smaller than a pixel must not underflow.
  constexpr double kMinTolerance = 1e-150;

  // Written so that NaN is rejected as well.
  bool is_tolerance_valid = tolerance >= kMinTolerance && bl::Math::is_finite(tolerance);

  if (BL_UNLIKELY(uint32_t(op) > BL_BOOLEAN_OP_MAX_VALUE ||
                  uint32_t(a_fill_rule) > BL_FILL_RULE_MAX_VALUE ||
                  uint32_t(b_fill_rule) > BL_FILL_RULE_MAX_VALUE ||
                  !is_tolerance_valid)) {
    return bl_make_error(BL_ERROR_INVALID_VALUE);
  }

  // `dst` can be the same as `a` or `b`, and must not change if this fails.
  BLPath result;
  BL_PROPAGATE(bl::PathBoolean::combine_paths(&result, a->dcast().view(), b->dcast().view(), op, a_fill_rule, b_fill_rule, tolerance));
  return bl_path_assign_move(dst, &result);
}
