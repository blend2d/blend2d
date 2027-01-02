// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>

#include <blend2d/axl/arena_bit_set_p.h>
#include <blend2d/axl/math_p.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/geometry/path_graph_p.h>

namespace bl::Geometry::PathGraph {

using SnapRound::Curve;
using SnapRound::TimeRange;
using SnapRound::closest_time;
using SnapRound::cubic_derivative;
using SnapRound::curve_to_cubic;
using SnapRound::last_vertex_index;

// bl::Geometry::PathGraph - AdjacencyLists
// ========================================

BLResult AdjacencyLists::init(ArenaAllocator* allocator, size_t node_count, Span<const Edge> edges) noexcept {
  size_t edge_count = edges.size();

  if (BL_UNLIKELY(edge_count >= kInvalidIndex || node_count >= kInvalidIndex)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }

  auto init_lists = [&](Lists& lists, uint32_t Edge::*node) noexcept -> BLResult {
    lists.starts.clear();
    lists.edges.clear();
    BL_PROPAGATE(lists.starts.resize(allocator, node_count + 1u, 0u));
    BL_PROPAGATE(lists.edges.resize(allocator, edge_count, 0u));

    // Count the edges of each node, and add them up to where its list ends.
    for (const Edge& edge : edges) {
      lists.starts[edge.*node]++;
    }

    uint32_t sum = 0;
    for (uint32_t& start : lists.starts) {
      sum += start;
      start = sum;
    }

    // Fill the lists from the back, which moves the ends to the starts.
    for (size_t i = edge_count; i-- > 0;) {
      lists.edges[--lists.starts[edges[i].*node]] = uint32_t(i);
    }

    return BL_SUCCESS;
  };

  BL_PROPAGATE(init_lists(_incoming, &Edge::to));
  return init_lists(_outgoing, &Edge::from);
}

// bl::Geometry::PathGraph - Slivers
// =================================

class SliverRemover {
public:
  BL_NONCOPYABLE(SliverRemover)

  //! Largest width of a sliver, relative to the size of the figures that it comes from. Otherwise the result of small
  //! figures would be a sliver as a whole.
  static inline constexpr double kMaxRelativeSliverWidth = 1.0 / 16.0;

  //! Consecutive edges that come from one path, without other edges at the nodes between them.
  struct Side {
    uint32_t path_index;
    uint32_t from;
    uint32_t to;
    //! Range in `_side_edges`.
    uint32_t edge_start;
    uint32_t edge_end;
  };

  ArenaAllocator* _allocator;
  RefGraph& _graph;
  const SnapRound::EdgeStore& _store;
  double _max_width;
  bool _only_gaps;

  //! Size of each figure of both paths.
  ArenaVector<double> _figure_sizes[SnapRound::kPathCount];

  // These change in every round, but only get smaller.
  ArenaVector<Side> _sides;
  //! Edges of all sides, one after the other.
  ArenaVector<uint32_t> _side_edges;
  ArenaBitSet<BLBitWord> _is_used;
  ArenaBitSet<BLBitWord> _is_removed;
  //! Points of the two sides that `is_sliver()` compares.
  ArenaVector<BLPoint> _a_points;
  ArenaVector<BLPoint> _b_points;

  BL_INLINE SliverRemover(ArenaAllocator* allocator, RefGraph& graph, const SnapRound::EdgeStore& store, double pixel_size, bool only_gaps) noexcept
    : _allocator(allocator),
      _graph(graph),
      _store(store),
      _max_width(SnapRound::kMaxSliverWidth * pixel_size),
      _only_gaps(only_gaps) {}

  [[nodiscard]]
  BLResult run() noexcept {
    // A sliver has a side of each path.
    if (_store.curves_of(0).is_empty() || _store.curves_of(1).is_empty()) {
      return BL_SUCCESS;
    }

    // Without a sliver, the sides next to it may turn out to be another one.
    bool found = true;
    while (found && !_graph.edges.is_empty()) {
      BL_PROPAGATE(find_sides());
      BL_PROPAGATE(mark_slivers(found));

      if (found) {
        remove_marked_edges();
        BL_PROPAGATE(_graph.update_lists(_allocator));
      }
    }

    return BL_SUCCESS;
  }

private:
  [[nodiscard]]
  BLResult find_figure_sizes(uint32_t path_index) noexcept {
    Span<const Curve> curves = _store.curves_of(path_index);

    uint32_t figure_count = 0;
    for (const Curve& curve : curves) {
      figure_count = bl_max(figure_count, curve.figure_index + 1u);
    }

    constexpr double kInf = Math::inf<double>();
    ArenaVector<BLBox> boxes;
    BL_PROPAGATE(boxes.resize(_allocator, figure_count, BLBox(kInf, kInf, -kInf, -kInf)));

    // Control points are close enough to the size of a curve.
    for (const Curve& curve : curves) {
      for (size_t i = 0; i <= last_vertex_index(curve.type); i++) {
        bound(boxes[curve.figure_index], curve.vtx[i]);
      }
    }

    BL_PROPAGATE(_figure_sizes[path_index].reserve(_allocator, figure_count));
    for (const BLBox& box : boxes) {
      _figure_sizes[path_index].append_unsafe(bl_max(box.x1 - box.x0, box.y1 - box.y0));
    }

    return BL_SUCCESS;
  }

  //! Returns whether a node is between two edges of a side.
  BL_INLINE bool is_inside_side(uint32_t node) const noexcept {
    Span<const uint32_t> incoming = _graph.lists.incoming(node);
    Span<const uint32_t> outgoing = _graph.lists.outgoing(node);
    return incoming.size() == 1u && outgoing.size() == 1u &&
           _graph.refs[incoming[0]].path_index == _graph.refs[outgoing[0]].path_index;
  }

  //! Finds all sides, except for loops that come from a single path. They are sorted by the node they start at, and then
  //! by their first edge.
  [[nodiscard]]
  BLResult find_sides() noexcept {
    _sides.clear();
    _side_edges.clear();
    BL_PROPAGATE(_side_edges.reserve(_allocator, _graph.edges.size()));

    for (uint32_t from = 0; from < uint32_t(_graph.nodes.size()); from++) {
      if (is_inside_side(from)) {
        continue;
      }

      for (uint32_t first_edge : _graph.lists.outgoing(from)) {
        uint32_t start = uint32_t(_side_edges.size());
        _side_edges.append_unsafe(first_edge);

        uint32_t to = _graph.edges[first_edge].to;
        while (is_inside_side(to)) {
          uint32_t next = _graph.lists.outgoing(to)[0];
          _side_edges.append_unsafe(next);
          to = _graph.edges[next].to;
        }

        BL_PROPAGATE(_sides.append(_allocator, Side{_graph.refs[first_edge].path_index, from, to, start, uint32_t(_side_edges.size())}));
      }
    }

    return BL_SUCCESS;
  }

  //! Marks the edges of all slivers. Both sides of a sliver go around it, so every node keeps as many edges in as out
  //! without them.
  [[nodiscard]]
  BLResult mark_slivers(bool& found_out) noexcept {
    found_out = false;

    _is_used.clear();
    BL_PROPAGATE(_is_used.resize(_allocator, uint32_t(_sides.size())));

    for (uint32_t i = 0; i < uint32_t(_sides.size()); i++) {
      if (_is_used.bit_at(i)) {
        continue;
      }

      // Find the sides that go back from the end of this one. A side can only be part of one sliver, so their order
      // decides which one it is.
      const Side& side = _sides[i];
      size_t other_index = lower_bound(_sides.data(), _sides.size(), side.to, [](const Side& item, uint32_t node) noexcept -> bool {
        return item.from < node;
      });

      for (uint32_t k = uint32_t(other_index); k < uint32_t(_sides.size()) && _sides[k].from == side.to; k++) {
        if (_is_used.bit_at(k)) {
          continue;
        }

        bool result;
        BL_PROPAGATE(is_sliver(side, _sides[k], result));

        if (result) {
          if (!found_out) {
            found_out = true;
            _is_removed.clear();
            BL_PROPAGATE(_is_removed.resize(_allocator, uint32_t(_graph.edges.size())));
          }

          _is_used.set_bit(i);
          _is_used.set_bit(k);
          mark_side(side);
          mark_side(_sides[k]);
          break;
        }
      }
    }

    return BL_SUCCESS;
  }

  BL_INLINE void mark_side(const Side& side) noexcept {
    for (uint32_t i = side.edge_start; i < side.edge_end; i++) {
      _is_removed.set_bit(_side_edges[i]);
    }
  }

  void remove_marked_edges() noexcept {
    size_t count = 0;
    for (uint32_t i = 0; i < uint32_t(_graph.edges.size()); i++) {
      if (!_is_removed.bit_at(i)) {
        _graph.edges[count] = _graph.edges[i];
        _graph.refs[count] = _graph.refs[i];
        count++;
      }
    }

    _graph.edges.truncate(count);
    _graph.refs.truncate(count);
  }

  [[nodiscard]]
  BLResult is_sliver(const Side& a, const Side& b, bool& result_out) noexcept {
    result_out = false;
    if (a.path_index == b.path_index || a.from != b.to || a.to != b.from) {
      return BL_SUCCESS;
    }

    // Most graphs have no sides like these, so only find the sizes now.
    if (_figure_sizes[0].is_empty()) {
      BL_PROPAGATE(find_figure_sizes(0));
      BL_PROPAGATE(find_figure_sizes(1));
    }

    double max_width = bl_min(max_width_of(a), max_width_of(b));
    BL_PROPAGATE(get_points(_a_points, a));
    BL_PROPAGATE(get_points(_b_points, b));

    if (_only_gaps && is_region()) {
      return BL_SUCCESS;
    }

    for (size_t i = 0, k = _b_points.size() - 1u; i < k; i++, k--) {
      Internal::swap(_b_points[i], _b_points[k]);
    }

    result_out = is_close_to(_a_points, _b_points, max_width) && is_close_to(_b_points, _a_points, max_width);
    return BL_SUCCESS;
  }

  //! Returns the largest width of a sliver that has this side.
  double max_width_of(const Side& side) const noexcept {
    double max_width = _max_width;
    for (uint32_t i = side.edge_start; i < side.edge_end; i++) {
      const CurveRef& ref = _graph.refs[_side_edges[i]];
      double figure_size = _figure_sizes[ref.path_index][_store.curve_of(ref).figure_index];
      max_width = bl_min(max_width, kMaxRelativeSliverWidth * figure_size);
    }
    return max_width;
  }

  [[nodiscard]]
  BLResult get_points(ArenaVector<BLPoint>& dst, const Side& side) noexcept {
    dst.clear();
    BL_PROPAGATE(dst.reserve(_allocator, side.edge_end - side.edge_start + 1u));

    dst.append_unsafe(_graph.nodes[side.from]);
    for (uint32_t i = side.edge_start; i < side.edge_end; i++) {
      dst.append_unsafe(_graph.nodes[_graph.edges[_side_edges[i]].to]);
    }

    return BL_SUCCESS;
  }

  //! Returns whether the result is inside of the loop, instead of around it.
  bool is_region() const noexcept {
    // Relative to a point of the loop, for precision.
    BLPoint origin = _a_points[0];
    double area = 0.0;

    auto add_area = [&](const ArenaVector<BLPoint>& points) noexcept {
      for (size_t i = 1; i < points.size(); i++) {
        area += cross(points[i - 1u] - origin, points[i] - origin);
      }
    };

    add_area(_a_points);
    add_area(_b_points);

    return area > 0.0;
  }

  //! Returns whether every point is close to the line through `line`, in the same order. Edges are not flattened again, as
  //! they are almost straight before stitching.
  static bool is_close_to(const ArenaVector<BLPoint>& points, const ArenaVector<BLPoint>& line, double max_distance) noexcept {
    double max_distance_sq = max_distance * max_distance;
    size_t i = 0;

    for (const BLPoint& p : points) {
      while (distance_squared_to_line(p, line[i], line[i + 1u]) > max_distance_sq) {
        if (++i + 1u >= line.size()) {
          return false;
        }
      }
    }

    return true;
  }

  //! Returns the squared distance to the closest point between `p0` and `p1`.
  static BL_INLINE double distance_squared_to_line(const BLPoint& p, const BLPoint& p0, const BLPoint& p1) noexcept {
    BLPoint v = p1 - p0;
    double length_sq = magnitude_squared(v);
    double t = length_sq > 0.0 ? dot(p - p0, v) / length_sq : 0.0;
    return length_squared(p, lerp(p0, p1, bl_clamp(t, 0.0, 1.0)));
  }
};

BLResult remove_slivers(ArenaAllocator* allocator, RefGraph& graph, const SnapRound::EdgeStore& store, double pixel_size, bool only_gaps) noexcept {
  return SliverRemover(allocator, graph, store, pixel_size, only_gaps).run();
}

// bl::Geometry::PathGraph - Curves
// ================================

//! Largest difference between two times that are the same.
static constexpr double kTimeEpsilon = 1e-10;

static BL_INLINE bool is_same_time(double a, double b) noexcept {
  return bl_abs(a - b) <= kTimeEpsilon;
}

static Curve reverse_curve(const Curve& curve) noexcept {
  Curve out = curve;
  size_t last = last_vertex_index(curve.type);

  for (size_t i = 0; i <= last; i++) {
    out.vtx[i] = curve.vtx[last - i];
  }

  return out;
}

//! Returns the part of a curve between two times. Always goes forward, the times are swapped if necessary.
static Curve split_curve_between(const Curve& curve, double t0, double t1) noexcept {
  if (t1 < t0) {
    Internal::swap(t0, t1);
  }

  Curve out {};
  out.type = curve.type;
  out.figure_index = curve.figure_index;

  switch (curve.type) {
    case CurveType::kLine:
      out.vtx[0] = lerp(curve.vtx[0], curve.vtx[1], t0);
      out.vtx[1] = lerp(curve.vtx[0], curve.vtx[1], t1);
      break;

    case CurveType::kQuad:
      quad_split_between(quad_ref(curve.vtx), quad_out(out.vtx), t0, t1);
      break;

    case CurveType::kCubic:
      cubic_split_between(cubic_ref(curve.vtx), cubic_out(out.vtx), t0, t1);
      break;

    case CurveType::kConic:
      conic_split_between(curve.conic(), conic_out(out.vtx, out.w), t0, t1);
      break;
  }

  return out;
}

static BL_INLINE BLPoint evaluate_curve(const Curve& curve, double t) noexcept {
  switch (curve.type) {
    case CurveType::kLine:
      return lerp(curve.vtx[0], curve.vtx[1], t);
    case CurveType::kQuad:
      return quad_evaluate_precise(quad_ref(curve.vtx), t);
    case CurveType::kConic:
      return eval_conic_precise(curve.vtx, curve.w, BLPoint(t, t));
    default:
      return cubic_evaluate_precise(cubic_ref(curve.vtx), t);
  }
}

static BL_INLINE BLPoint curve_derivative(const Curve& curve, double t) noexcept {
  switch (curve.type) {
    case CurveType::kLine:
      return curve.vtx[1] - curve.vtx[0];
    case CurveType::kQuad:
      return (lerp(curve.vtx[1], curve.vtx[2], t) - lerp(curve.vtx[0], curve.vtx[1], t)) * 2.0;
    case CurveType::kConic:
      return conic_derivative_at(curve.conic(), t);
    default:
      return cubic_derivative(curve.vtx, t);
  }
}

static BL_INLINE double size_of_box(const BLBox& box) noexcept { return bl_max(box.x1 - box.x0, box.y1 - box.y0); }

//! Returns a box around both ends of a curve.
static BL_INLINE BLBox box_of_ends(const Curve& curve) noexcept {
  BLPoint first = curve.first();
  BLPoint last = curve.last();
  return BLBox(bl_min(first.x, last.x), bl_min(first.y, last.y), bl_max(first.x, last.x), bl_max(first.y, last.y));
}

//! Returns the width or height of the bounding box of a curve, whichever is larger.
static double curve_size(const Curve& curve) noexcept {
  BLBox box = box_of_ends(curve);

  if (curve.type == CurveType::kQuad) {
    bound(box, quad_extrema_point(quad_ref(curve.vtx)));
  }
  else if (curve.type == CurveType::kCubic) {
    BLPoint extrema[2];
    cubic_extrema_points(cubic_ref(curve.vtx), extrema);
    bound(box, extrema[0]);
    bound(box, extrema[1]);
  }
  else if (curve.type == CurveType::kConic) {
    bound(box, conic_extrema_point(curve.vtx, curve.w));
  }

  return size_of_box(box);
}

// bl::Geometry::PathGraph - CurveFollower
// =======================================

//! Follows a curve along the pieces of other curves, for as long as they stay close to each other.
//!
//! Every piece is compared with the curve itself, so errors don't add up.
class CurveFollower {
public:
  //! Largest tolerance, relative to the size of the curve.
  static inline constexpr double kMaxRelativeTolerance = 1.0 / 16.0;

  //! Square of the cosine of the largest angle between a piece and the curve, 45 degrees.
  static inline constexpr double kMinCosineSq = 0.5;

  //! Number of steps when comparing the points of a conic with another curve. Neither can turn often enough to get away and
  //! back between two of them.
  static inline constexpr uint32_t kConicSteps = 8;

  //! Cubic or conic, all other curves are converted to a cubic.
  Curve _curve;
  double _tolerance_sq;

  //! `tolerance` is how far a piece may be from the curve. It's lowered for small curves, or everything would be close
  //! to them.
  BL_INLINE CurveFollower(const Curve& curve, double tolerance) noexcept
    : _curve(to_cubic_or_conic(curve)) {
    // The bounds are slow to compute, and only matter if the ends are close.
    if (kMaxRelativeTolerance * size_of_box(box_of_ends(curve)) < tolerance) {
      tolerance = bl_min(tolerance, kMaxRelativeTolerance * curve_size(curve));
    }
    _tolerance_sq = tolerance * tolerance;
  }

  //! Moves `t` from the time where `piece` starts to the time where it ends, or the opposite if going back. Returns
  //! false if the piece doesn't stay close to the curve, or has another direction.
  bool follow(const Curve& piece, double& t, bool is_forward) const noexcept {
    // Never move the other way, the piece may be shorter than the tolerance.
    double end = is_forward ? bl_max(closest_time_to(piece.last(), t), t)
                            : bl_min(closest_time_to(piece.first(), t), t);
    double t0 = bl_min(t, end);
    double t1 = bl_max(t, end);

    bool has_conic = is_conic() || piece.type == CurveType::kConic;
    if (!(has_conic ? are_points_close(piece, t0, t1) : are_cubics_close(piece, t0, t1))) {
      return false;
    }

    // Without the direction, the two sides of a thin shape are close too.
    if (!is_same_direction(piece, (t0 + t1) / 2.0)) {
      return false;
    }

    t = end;
    return true;
  }

  //! Returns whether the curve stays within the tolerance between two times.
  bool is_same_place(double t0, double t1) const noexcept {
    Curve part = split_curve_between(_curve, t0, t1);

    for (size_t i = 1; i <= last_vertex_index(part.type); i++) {
      if (!(length_squared(part.vtx[0], part.vtx[i]) <= _tolerance_sq)) {
        return false;
      }
    }

    return true;
  }

private:
  static BL_INLINE Curve to_cubic_or_conic(const Curve& curve) noexcept {
    if (curve.type == CurveType::kConic) {
      return curve;
    }

    Curve cubic {};
    cubic.type = CurveType::kCubic;
    curve_to_cubic(curve, cubic.vtx);
    return cubic;
  }

  BL_INLINE bool is_conic() const noexcept { return _curve.type == CurveType::kConic; }

  BL_INLINE double closest_time_to(const BLPoint& p, double t) const noexcept {
    return is_conic() ? closest_time(_curve.conic(), p, t) : closest_time(_curve.vtx, p, t);
  }

  //! Returns whether the curve between two times is close to a piece, if neither of them is a conic.
  bool are_cubics_close(const Curve& piece, double t0, double t1) const noexcept {
    BLPoint other[4];
    BLPoint part[4];
    curve_to_cubic(piece, other);
    cubic_split_between(cubic_ref(_curve.vtx), cubic_out(part), t0, t1);

    // Two cubics are never further apart than their control points.
    for (size_t i = 0; i < 4; i++) {
      if (magnitude_squared(part[i] - other[i]) > _tolerance_sq) {
        return false;
      }
    }

    return true;
  }

  //! The same if at least one of them is a conic. There is no such simple limit then, as equal shapes can have different
  //! times, so this compares points.
  bool are_points_close(const Curve& piece, double t0, double t1) const noexcept {
    for (uint32_t i = 0; i <= kConicSteps; i++) {
      double step = double(i) / double(kConicSteps);
      BLPoint p = evaluate_curve(piece, step);
      double t = bl_clamp(closest_time_to(p, lerp(t0, t1, step)), t0, t1);

      if (length_squared(p, evaluate_curve(_curve, t)) > _tolerance_sq) {
        return false;
      }
    }

    return true;
  }

  BL_INLINE bool is_same_direction(const Curve& piece, double t) const noexcept {
    // A piece without length has no direction, and is fine.
    BLPoint chord = piece.last() - piece.first();
    BLPoint derivative = curve_derivative(_curve, t);
    double cosine = dot(chord, derivative);
    return cosine >= 0.0 && cosine * cosine >= kMinCosineSq * magnitude_squared(chord) * magnitude_squared(derivative);
  }
};

// bl::Geometry::PathGraph - Stitching
// ===================================

//! Largest part of a curve that may be missing between two stitched pieces, in pixels.
//!
//! Pieces that collapse into a single pixel are dropped, so consecutive pieces don't always share the exact same time. A
//! few pixels leave room for the difference between the original curve and its flattened version.
static constexpr double kMaxStitchGap = 4.0;

//! How far a stitched curve may be from the pieces of the other path that it replaces, in pixels. Where two outlines
//! almost overlap, the result switches between them all the time.
static constexpr double kStitchTolerance = SnapRound::kMaxSliverWidth;

//! How far apart the vertices of equal curves may be, in pixels. Only leaves room for rounding errors.
static constexpr double kSameCurveEpsilon = 1e-8;

//! How far apart the weights of equal conics may be.
static constexpr double kSameWeightEpsilon = 1e-10;

//! Edge of the graph, with the part of an input curve that it refers to.
struct CurvePiece {
  uint32_t from;
  uint32_t to;
  //! Path that the curve belongs to.
  uint32_t path_index;
  //! Part of `curve`.
  TimeRange range;
  //! The whole input curve, in the direction of the edge.
  Curve curve;
};

//! Returns whether both are pieces of the same curve, or of equal ones, and traverse it in the same direction.
static BL_INLINE bool is_same_curve(const CurvePiece& a, const CurvePiece& b, double pixel_size) noexcept {
  if (a.curve.type != b.curve.type) {
    return false;
  }

  if (a.curve.type == CurveType::kConic && !(bl_abs(a.curve.w - b.curve.w) <= kSameWeightEpsilon)) {
    return false;
  }

  double epsilon = kSameCurveEpsilon * pixel_size;
  for (size_t i = 0; i <= last_vertex_index(a.curve.type); i++) {
    if (!(bl_abs(a.curve.vtx[i].x - b.curve.vtx[i].x) <= epsilon && bl_abs(a.curve.vtx[i].y - b.curve.vtx[i].y) <= epsilon)) {
      return false;
    }
  }

  return true;
}

//! Extends a piece along its input curve, for as long as the next pieces are part of that curve, or belong to the other
//! path and are close to it.
class PieceExtender {
public:
  BL_NONCOPYABLE(PieceExtender)

  struct End {
    double t;
    //! Whether the last piece is a part of the curve. Otherwise it's only close to it, and the time is an estimate.
    bool is_exact;
  };

  const CurvePiece& _piece;
  double _pixel_size;
  CurveFollower _follower;
  End _start;
  End _end;

  BL_INLINE PieceExtender(const CurvePiece& piece, double pixel_size) noexcept
    : _piece(piece),
      _pixel_size(pixel_size),
      _follower(piece.curve, kStitchTolerance * pixel_size),
      _start{piece.range.t0, true},
      _end{piece.range.t1, true} {}

  BL_INLINE TimeRange range() const noexcept { return TimeRange{_start.t, _end.t}; }

  //! Joins the next piece, or the previous one if going back. Returns false, without a change, if that's not possible.
  bool extend(const CurvePiece& next, bool is_forward) noexcept {
    End& end = is_forward ? _end : _start;

    if (is_same_curve(_piece, next, _pixel_size)) {
      if (!is_contiguous(end, is_forward ? next.range.t0 : next.range.t1, is_forward)) {
        return false;
      }

      end = End{is_forward ? next.range.t1 : next.range.t0, true};
      return true;
    }

    // Details within a path are never noise, only join what the other one adds.
    if (next.path_index == _piece.path_index) {
      return false;
    }

    if (!_follower.follow(split_curve_between(next.curve, next.range.t0, next.range.t1), end.t, is_forward)) {
      return false;
    }

    end.is_exact = false;
    return true;
  }

private:
  //! Returns whether a piece that starts at `t` continues the curve right after `end`.
  //!
  //! Sharing a node is not enough: if the operation drops the loop of a self-crossing curve, then the pieces before and
  //! after it are connected, but merging them would bring the loop back.
  bool is_contiguous(const End& end, double t, bool is_forward) const noexcept {
    if (is_same_time(end.t, t)) {
      return true;
    }

    // Going back in time is not a gap. In curves of a few pixels, this could otherwise connect the end of a curve to its
    // start.
    if (is_forward ? t < end.t : t > end.t) {
      return !end.is_exact && _follower.is_same_place(end.t, t);
    }

    return curve_size(split_curve_between(_piece.curve, end.t, t)) <= kMaxStitchGap * _pixel_size;
  }
};

//! Edge of the stitched graph, before its curve is split.
struct StitchedEdge {
  //! The piece whose curve is used.
  const CurvePiece* piece;
  //! Part of that curve.
  TimeRange range;
};

//! Consecutive pieces of a chain that a single curve can replace.
struct Run {
  StitchedEdge edge;
  //! Index of the last piece.
  size_t last;
};

//! Moves the corners of a stitched graph from the grid to where they are on the input curves: to the end of a curve, or to
//! where two of them cross.
//!
//! Otherwise the corners of a result are only almost on the curves they were cut from, which leaves thin pieces if it's
//! combined with those again.
class CornerRefiner {
public:
  BL_NONCOPYABLE(CornerRefiner)

  //! How far a corner may move from the grid to its accurate place, in pixels. Rounding and flattening move it by about
  //! one. If it's further away, it's another corner, or a crossing at a small angle.
  static inline constexpr double kMaxCornerError = 2.0;

  //! The same if curves of different paths cross there, as the error along them grows with `1 / sin(angle)`.
  //!
  //! Curves of the same path have to use the lower limit. If the other path cuts off the tip of a corner, then both
  //! sides of the tip end at the same node, and their crossing would bring it back.
  static inline constexpr double kMaxCrossingError = 100.0;

  //! Square of the sine of the smallest angle where that is used, 1 degree. At smaller ones, both sides of a tip can
  //! also come from different paths, if those are almost equal.
  static inline constexpr double kMinSineSqOfFarCrossing = 3e-4;

  //! The same, relative to the size of the smallest curve at the corner.
  static inline constexpr double kMaxRelativeCornerError = 1.0 / 16.0;

  //! Square of the sine of the smallest angle between two curves where their crossing is well defined, about 0.06 degrees.
  static inline constexpr double kMinSineSqOfCrossing = 1e-6;

  //! Curves cross close to where the search starts, so this converges in 2 or 3 steps.
  static inline constexpr uint32_t kMaxNewtonSteps = 8;

  //! Where an edge touches a node.
  struct End {
    StitchedEdge* edge;
    bool is_last;

    BL_INLINE const Curve& curve() const noexcept { return edge->piece->curve; }
    BL_INLINE double& time() const noexcept { return is_last ? edge->range.t1 : edge->range.t0; }
    BL_INLINE bool is_end_of_curve() const noexcept { return is_same_time(time(), is_last ? 1.0 : 0.0); }
    BL_INLINE const BLPoint& end_of_curve() const noexcept { return is_last ? curve().last() : curve().first(); }
  };

  ArenaAllocator* _allocator;
  Graph& _graph;
  ArenaVector<StitchedEdge>& _edges;
  double _pixel_size;
  //! All edges at the current node.
  ArenaVector<End> _ends;

  BL_INLINE CornerRefiner(ArenaAllocator* allocator, Graph& graph, ArenaVector<StitchedEdge>& edges, double pixel_size) noexcept
    : _allocator(allocator),
      _graph(graph),
      _edges(edges),
      _pixel_size(pixel_size) {}

  [[nodiscard]]
  BLResult run() noexcept {
    for (size_t i = 0; i < _graph.nodes.size(); i++) {
      _ends.clear();

      for (uint32_t edge_index : _graph.lists.incoming(uint32_t(i))) {
        BL_PROPAGATE(_ends.append(_allocator, End{&_edges[edge_index], true}));
      }

      for (uint32_t edge_index : _graph.lists.outgoing(uint32_t(i))) {
        BL_PROPAGATE(_ends.append(_allocator, End{&_edges[edge_index], false}));
      }

      BLPoint corner;
      if (find_corner(_graph.nodes[i], corner)) {
        _graph.nodes[i] = corner;
        for (const End& end : _ends) {
          move_end(end, corner);
        }
      }
    }

    return BL_SUCCESS;
  }

private:
  //! Returns whether a corner is close enough to `p`, where it was on the grid. `max_error` is in pixels.
  bool is_close(const BLPoint& corner, const BLPoint& p, double max_error) const noexcept {
    double error = length(corner, p);
    if (!(error <= max_error * _pixel_size)) {
      return false;
    }

    for (const End& end : _ends) {
      if (!(error <= kMaxRelativeCornerError * curve_size(end.curve()))) {
        return false;
      }
    }

    return true;
  }

  //! Returns whether a crossing of `a` and `b` is the accurate place of a corner. `sine_sq` is for the angle between
  //! them.
  bool is_corner(const End& a, const End& b, double sine_sq, const BLPoint& crossing, const BLPoint& p) const noexcept {
    if (is_close(crossing, p, kMaxCornerError)) {
      return true;
    }

    if (sine_sq < kMinSineSqOfFarCrossing ||
        a.edge->piece->path_index == b.edge->piece->path_index ||
        !is_close(crossing, p, kMaxCrossingError)) {
      return false;
    }

    for (const End& end : _ends) {
      if (!is_before_other_end(end, time_at(end, crossing))) {
        return false;
      }
    }

    return true;
  }

  bool find_corner(const BLPoint& p, BLPoint& corner_out) const noexcept {
    for (const End& end : _ends) {
      if (end.is_end_of_curve()) {
        corner_out = end.end_of_curve();
        if (is_close(corner_out, p, kMaxCornerError)) {
          return true;
        }
      }
    }

    // Some may be parts of the same curve, so take those that cross at the largest angle.
    const End* a = nullptr;
    const End* b = nullptr;
    double max_sine_sq = 0.0;

    for (size_t i = 0; i < _ends.size(); i++) {
      for (size_t j = i + 1u; j < _ends.size(); j++) {
        double sine_sq = sine_sq_between(_ends[i], _ends[j]);
        if (sine_sq > max_sine_sq) {
          max_sine_sq = sine_sq;
          a = &_ends[i];
          b = &_ends[j];
        }
      }
    }

    if (max_sine_sq < kMinSineSqOfCrossing) {
      return false;
    }

    return find_crossing(a->curve(), a->time(), b->curve(), b->time(), corner_out) &&
           is_corner(*a, *b, max_sine_sq, corner_out, p);
  }

  static double sine_sq_between(const End& a, const End& b) noexcept {
    BLPoint va = curve_derivative(a.curve(), a.time());
    BLPoint vb = curve_derivative(b.curve(), b.time());

    double c = cross(va, vb);
    double lengths_sq = magnitude_squared(va) * magnitude_squared(vb);
    return lengths_sq > 0.0 ? c * c / lengths_sq : 0.0;
  }

  //! Finds where two curves cross, close to the given times.
  static bool find_crossing(const Curve& a, double t, const Curve& b, double u, BLPoint& crossing_out) noexcept {
    bool are_lines = a.type == CurveType::kLine && b.type == CurveType::kLine;

    for (uint32_t i = 0; i < kMaxNewtonSteps; i++) {
      BLPoint va = curve_derivative(a, t);
      BLPoint vb = curve_derivative(b, u);

      double det = cross(va, vb);
      if (det == 0.0) {
        return false;
      }

      BLPoint distance = evaluate_curve(b, u) - evaluate_curve(a, t);
      double dt = cross(distance, vb) / det;
      double du = cross(distance, va) / det;

      t += dt;
      u += du;

      if (!(t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0)) {
        return false;
      }

      // Lines are done after a single step.
      if (are_lines || bl_max(bl_abs(dt), bl_abs(du)) <= SnapRound::kMinTimeStep) {
        crossing_out = evaluate_curve(a, t);
        return true;
      }
    }

    return false;
  }

  //! Returns the time of a curve that is the closest to a corner near its end.
  static double time_at(const End& end, const BLPoint& corner) noexcept {
    const Curve& curve = end.curve();
    if (curve.type == CurveType::kLine) {
      BLPoint direction = curve.last() - curve.first();
      return dot(corner - curve.first(), direction) / magnitude_squared(direction);
    }

    if (curve.type == CurveType::kConic) {
      return closest_time(curve.conic(), corner, end.time());
    }

    BLPoint cubic[4];
    curve_to_cubic(curve, cubic);
    return closest_time(cubic, corner, end.time());
  }

  //! Otherwise the edge would turn around if it ended at `t`.
  static BL_INLINE bool is_before_other_end(const End& end, double t) noexcept {
    const TimeRange& range = end.edge->range;
    return end.is_last ? t > range.t0 : t < range.t1;
  }

  //! Moves the end of an edge along its curve. Otherwise the control points would still be those of the old corner.
  void move_end(const End& end, const BLPoint& corner) const noexcept {
    // An edge can also reach the end of its curve because it replaces pieces of another one. If those cross at a small
    // angle, then the corner can be far away from there.
    if (end.is_end_of_curve() && length(corner, end.end_of_curve()) <= kMaxCornerError * _pixel_size) {
      return;
    }

    double t = time_at(end, corner);
    if (is_before_other_end(end, t)) {
      end.time() = t;
    }
  }
};

class Stitcher {
public:
  BL_NONCOPYABLE(Stitcher)

  ArenaAllocator* _allocator;
  CurveGraph& _dst;
  const RefGraph& _src;
  const SnapRound::EdgeStore& _store;
  double _pixel_size;

  //! Pieces of all chains, one after the other. Never moves, as edges refer to them.
  ArenaVector<CurvePiece> _pieces;
  ArenaVector<StitchedEdge> _edges;
  //! Node in `_dst` of each node in `_src`, or `kInvalidIndex` if it was not necessary so far.
  ArenaVector<uint32_t> _node_map;
  //! Pieces whose curve `find_longest_run()` tried.
  ArenaVector<const CurvePiece*> _tried;

  BL_INLINE Stitcher(ArenaAllocator* allocator, CurveGraph& dst, const RefGraph& src, const SnapRound::EdgeStore& store, double pixel_size) noexcept
    : _allocator(allocator),
      _dst(dst),
      _src(src),
      _store(store),
      _pixel_size(pixel_size) {}

  [[nodiscard]]
  BLResult run() noexcept {
    size_t edge_count = _src.edges.size();
    if (edge_count == 0) {
      return BL_SUCCESS;
    }

    BL_PROPAGATE(_pieces.reserve(_allocator, edge_count));
    BL_PROPAGATE(_edges.reserve(_allocator, edge_count));
    BL_PROPAGATE(_dst.nodes.reserve(_allocator, _src.nodes.size()));
    BL_PROPAGATE(_dst.edges.reserve(_allocator, edge_count));
    BL_PROPAGATE(_node_map.resize(_allocator, _src.nodes.size(), kInvalidIndex));

    ArenaBitSet<BLBitWord> visited;
    BL_PROPAGATE(visited.resize(_allocator, uint32_t(edge_count)));

    for (uint32_t i = 0; i < uint32_t(edge_count); i++) {
      if (edge_after(_src.edges[i].from) == kInvalidIndex) {
        BL_PROPAGATE(stitch_chain(visited, i, false));
      }
    }

    // Whatever is left has no start.
    for (uint32_t i = 0; i < uint32_t(edge_count); i++) {
      if (!visited.bit_at(i)) {
        BL_PROPAGATE(stitch_chain(visited, i, true));
      }
    }

    BL_PROPAGATE(_dst.update_lists(_allocator));
    BL_PROPAGATE(CornerRefiner(_allocator, _dst, _edges, _pixel_size).run());

    BL_PROPAGATE(_dst.curves.reserve(_allocator, _edges.size()));
    for (const StitchedEdge& edge : _edges) {
      Curve part = split_curve_between(edge.piece->curve, edge.range.t0, edge.range.t1);
      _dst.curves.append_unsafe(EdgeCurve{part.type, {part.vtx[1], part.vtx[2]}, part.w});
    }

    return BL_SUCCESS;
  }

private:
  //! Returns the edge after a node if that has one edge in and one out, otherwise `kInvalidIndex`. Nodes with more edges
  //! have to stay.
  BL_INLINE uint32_t edge_after(uint32_t node) const noexcept {
    Span<const uint32_t> outgoing = _src.lists.outgoing(node);
    return outgoing.size() == 1u && _src.lists.incoming(node).size() == 1u ? outgoing[0] : kInvalidIndex;
  }

  CurvePiece piece_of(uint32_t edge_index) const noexcept {
    const Edge& edge = _src.edges[edge_index];
    const CurveRef& ref = _src.refs[edge_index];

    TimeRange range = ref.range;
    if (ref.reversed) {
      return CurvePiece{edge.from, edge.to, ref.path_index, TimeRange{1.0 - range.t1, 1.0 - range.t0}, reverse_curve(_store.curve_of(ref))};
    }
    else {
      return CurvePiece{edge.from, edge.to, ref.path_index, range, _store.curve_of(ref)};
    }
  }

  //! Stitches consecutive edges without other edges at the nodes between them, starting with `edge_index`.
  //!
  //! `is_loop` is true if the chain ends where it starts, at such a node.
  [[nodiscard]]
  BLResult stitch_chain(ArenaBitSet<BLBitWord>& visited, uint32_t edge_index, bool is_loop) noexcept {
    size_t start = _pieces.size();
    while (edge_index != kInvalidIndex && !visited.bit_at(edge_index)) {
      visited.set_bit(edge_index);
      _pieces.append_unsafe(piece_of(edge_index));
      edge_index = edge_after(_pieces.last().to);
    }

    CurvePiece* pieces = _pieces.data() + start;
    size_t count = _pieces.size() - start;
    Run run;

    if (is_loop) {
      // Start where a run ends, or the first one could be split in two.
      BL_PROPAGATE(find_longest_run(run, pieces, count, 0));

      size_t first_count = run.last + 1u;
      if (first_count < count) {
        reverse_pieces(pieces, first_count);
        reverse_pieces(pieces + first_count, count - first_count);
        reverse_pieces(pieces, count);
      }
    }

    for (size_t first = 0; first < count; first = run.last + 1u) {
      BL_PROPAGATE(find_longest_run(run, pieces, count, first));

      uint32_t from;
      uint32_t to;
      BL_PROPAGATE(map_node(pieces[first].from, from));
      BL_PROPAGATE(map_node(pieces[run.last].to, to));
      BL_PROPAGATE(_dst.edges.append(_allocator, Edge{from, to}));
      BL_PROPAGATE(_edges.append(_allocator, run.edge));
    }

    return BL_SUCCESS;
  }

  static BL_INLINE void reverse_pieces(CurvePiece* pieces, size_t count) noexcept {
    for (size_t i = 0; i < count / 2u; i++) {
      Internal::swap(pieces[i], pieces[count - 1u - i]);
    }
  }

  [[nodiscard]]
  BL_INLINE BLResult map_node(uint32_t node, uint32_t& mapped_out) noexcept {
    uint32_t& mapped = _node_map[node];
    if (mapped == kInvalidIndex) {
      mapped = uint32_t(_dst.nodes.size());
      BL_PROPAGATE(_dst.nodes.append(_allocator, _src.nodes[node]));
    }

    mapped_out = mapped;
    return BL_SUCCESS;
  }

  //! Finds the longest run along the curve of the piece at `index`. Returns false if it doesn't reach back to `first`.
  bool find_run_along(Run& out, const CurvePiece* pieces, size_t count, size_t index, size_t first) const noexcept {
    PieceExtender extender(pieces[index], _pixel_size);

    for (size_t i = index; i > first; i--) {
      if (!extender.extend(pieces[i - 1u], false)) {
        return false;
      }
    }

    size_t last = index;
    while (last + 1u < count && extender.extend(pieces[last + 1u], true)) {
      last++;
    }

    out = Run{StitchedEdge{&pieces[index], extender.range()}, last};
    return true;
  }

  //! Finds the longest run that starts at `first`, along any of the curves in it.
  [[nodiscard]]
  BLResult find_longest_run(Run& best, const CurvePiece* pieces, size_t count, size_t first) noexcept {
    // Always succeeds, as there is nothing to go back to.
    find_run_along(best, pieces, count, first, first);

    // One further, as that curve may still include all pieces before it.
    _tried.clear();
    for (size_t i = first + 1u; i <= best.last + 1u && i < count; i++) {
      // Other curves of the same path can't include the first piece.
      if (pieces[i].path_index == pieces[first].path_index || was_tried(pieces[i])) {
        continue;
      }

      BL_PROPAGATE(_tried.append(_allocator, &pieces[i]));

      Run run;
      if (find_run_along(run, pieces, count, i, first) && run.last > best.last) {
        best = run;
      }
    }

    return BL_SUCCESS;
  }

  BL_INLINE bool was_tried(const CurvePiece& piece) const noexcept {
    for (const CurvePiece* tried : _tried) {
      if (is_same_curve(*tried, piece, _pixel_size)) {
        return true;
      }
    }

    return false;
  }
};

BLResult stitch_graph(ArenaAllocator* allocator, CurveGraph& dst, const RefGraph& src, const SnapRound::EdgeStore& store, double pixel_size) noexcept {
  return Stitcher(allocator, dst, src, store, pixel_size).run();
}

// bl::Geometry::PathGraph - Traversal
// ===================================

//! Largest rounding error to expect in a control point, relative to its coordinates. A few operations on doubles are off
//! by about 1e-15.
static constexpr double kTangentEpsilon = 1e-14;

//! Returns whether two vertices only differ by rounding, so that the direction between them is random.
//!
//! Relative to the coordinates as rounding errors are. An absolute epsilon also skips control points that matter if the
//! curve is tiny.
static BL_INLINE bool is_same_vertex(const BLPoint& a, const BLPoint& b) noexcept {
  double epsilon = kTangentEpsilon * bl_max(bl_abs(a.x), bl_abs(a.y), bl_abs(b.x), bl_abs(b.y));
  return bl_abs(a.x - b.x) <= epsilon && bl_abs(a.y - b.y) <= epsilon;
}

//! Finds figures of a graph.
//!
//! First finds chains, which are edges without branches between them. Then connects the chains at each junction.
class FigureFinder {
public:
  BL_NONCOPYABLE(FigureFinder)

  //! Edges without branches, in their direction.
  struct Chain {
    //! Range in `_chain_edges`.
    uint32_t edge_start;
    uint32_t edge_end;
    uint32_t start_node;
    uint32_t end_node;
    //! Chains before and after this one, or `kInvalidIndex` if there is none.
    uint32_t prev;
    uint32_t next;

    BL_INLINE bool is_closed() const noexcept { return start_node == end_node; }
  };

  //! End of a chain at a junction.
  struct EndPoint {
    uint32_t node;
    uint32_t chain_index;
    //! Whether the chain starts here, or ends.
    bool is_departure;
    //! Angle of the tangent of the chain, in its direction.
    double angle;
  };

  ArenaAllocator* _allocator;
  const CurveGraph& _graph;

  //! Edges of all chains, one after the other.
  ArenaVector<uint32_t> _chain_edges;
  ArenaVector<Chain> _chains;

  BL_INLINE FigureFinder(ArenaAllocator* allocator, const CurveGraph& graph) noexcept
    : _allocator(allocator),
      _graph(graph) {}

  [[nodiscard]]
  BLResult run(BLPathCore* dst) noexcept {
    BL_PROPAGATE(find_chains());
    BL_PROPAGATE(connect_chains());
    return append_figures(dst);
  }

private:
  BL_INLINE bool is_junction(uint32_t node) const noexcept {
    return _graph.lists.incoming(node).size() + _graph.lists.outgoing(node).size() != 2u;
  }

  [[nodiscard]]
  BLResult find_chains() noexcept {
    uint32_t edge_count = uint32_t(_graph.edges.size());

    ArenaBitSet<BLBitWord> visited;
    BL_PROPAGATE(visited.resize(_allocator, edge_count));
    BL_PROPAGATE(_chain_edges.reserve(_allocator, edge_count));

    for (uint32_t i = 0; i < edge_count; i++) {
      if (visited.bit_at(i)) {
        continue;
      }

      // Go back to the first edge of the chain. With one edge in and one out, there is only one way. If it leads back to
      // where it started, the chain is a loop, which can start anywhere.
      uint32_t first = i;
      while (!is_junction(_graph.edges[first].from)) {
        Span<const uint32_t> prev = _graph.lists.incoming(_graph.edges[first].from);
        if (prev.is_empty()) {
          break;
        }

        first = prev[0];
        if (first == i) {
          break;
        }
      }

      uint32_t start = uint32_t(_chain_edges.size());
      uint32_t start_node = _graph.edges[first].from;
      uint32_t end_node = start_node;

      for (uint32_t edge_index = first;;) {
        visited.set_bit(edge_index);
        _chain_edges.append_unsafe(edge_index);
        end_node = _graph.edges[edge_index].to;

        if (is_junction(end_node)) {
          break;
        }

        Span<const uint32_t> next = _graph.lists.outgoing(end_node);
        if (next.is_empty() || visited.bit_at(next[0])) {
          break;
        }
        edge_index = next[0];
      }

      BL_PROPAGATE(_chains.append(_allocator, Chain{start, uint32_t(_chain_edges.size()), start_node, end_node, kInvalidIndex, kInvalidIndex}));
    }

    return BL_SUCCESS;
  }

  //! Returns the angle of the tangent at the start or end of an edge, in its direction.
  //!
  //! Nodes are rounded to the snap rounding grid, but control points are not. So if a control point is within a few
  //! pixels of its node, the angle can be mostly rounding error. That rarely matters for how edges are paired, and never
  //! for the region.
  double tangent_angle(uint32_t edge_index, bool at_start) const noexcept {
    const Edge& edge = _graph.edges[edge_index];
    const EdgeCurve& curve = _graph.curves[edge_index];

    BLPoint vtx[4];
    size_t last = last_vertex_index(curve.type);

    vtx[0] = _graph.nodes[edge.from];
    for (size_t i = 1; i < last; i++) {
      vtx[i] = curve.control[i - 1];
    }
    vtx[last] = _graph.nodes[edge.to];

    // Use the first two vertices that differ, or the last pair if all are the same.
    size_t i = at_start ? size_t(0) : last - 1u;
    for (size_t k = 1; k < last && is_same_vertex(vtx[i], vtx[i + 1u]); k++) {
      i = at_start ? i + 1u : i - 1u;
    }

    BLPoint tangent = vtx[i + 1u] - vtx[i];
    return Math::atan2(tangent.y, tangent.x);
  }

  [[nodiscard]]
  BLResult connect_chains() noexcept {
    ArenaVector<EndPoint> end_points;
    BL_PROPAGATE(end_points.reserve(_allocator, _chains.size() * 2u));

    for (size_t i = 0; i < _chains.size(); i++) {
      const Chain& chain = _chains[i];
      if (chain.is_closed()) {
        continue;
      }

      double start_angle = tangent_angle(_chain_edges[chain.edge_start], true);
      double end_angle = tangent_angle(_chain_edges[chain.edge_end - 1u], false);
      end_points.append_unsafe(EndPoint{chain.start_node, uint32_t(i), true, start_angle});
      end_points.append_unsafe(EndPoint{chain.end_node, uint32_t(i), false, end_angle});
    }

    quick_sort(end_points.data(), end_points.size(), [](const EndPoint& a, const EndPoint& b) noexcept -> int {
      if (a.node != b.node) {
        return a.node < b.node ? -1 : 1;
      }
      return int(a.chain_index > b.chain_index) - int(a.chain_index < b.chain_index);
    });

    for (size_t start = 0; start < end_points.size();) {
      size_t end = start + 1u;
      while (end < end_points.size() && end_points[end].node == end_points[start].node) {
        end++;
      }

      connect_junction(end_points.data() + start, end - start);
      start = end;
    }

    return BL_SUCCESS;
  }

  //! Connects every arrival at a junction with the departure right next to it. There is nothing between them, so figures
  //! can't cross.
  BL_INLINE void connect_junction(const EndPoint* end_points, size_t count) noexcept {
    for (size_t i = 0; i < count; i++) {
      const EndPoint& arrival = end_points[i];
      if (arrival.is_departure) {
        continue;
      }

      double best_angle = Math::inf<double>();
      uint32_t best_index = kInvalidIndex;

      for (size_t k = 0; k < count; k++) {
        const EndPoint& departure = end_points[k];
        if (!departure.is_departure || _chains[departure.chain_index].prev != kInvalidIndex) {
          continue;
        }

        // Angle from the way back along the arrival. The smallest one is the sharpest turn.
        double angle = arrival.angle + Math::kPI - departure.angle;
        if (angle < 0.0) {
          angle += Math::kPI_MUL_2;
        }
        else if (angle >= Math::kPI_MUL_2) {
          angle -= Math::kPI_MUL_2;
        }

        if (angle < best_angle) {
          best_angle = angle;
          best_index = departure.chain_index;
        }
      }

      if (best_index != kInvalidIndex) {
        _chains[arrival.chain_index].next = best_index;
        _chains[best_index].prev = arrival.chain_index;
      }
    }
  }

  [[nodiscard]]
  BLResult append_figures(BLPathCore* dst) noexcept {
    // One move and close per figure, and there can't be more figures than chains.
    size_t byte_size = _chains.size() * (BLPath::MoveTo::kByteSize + BLPath::Close::kByteSize);
    for (const EdgeCurve& curve : _graph.curves) {
      byte_size += curve.type == CurveType::kConic ? BLPath::ConicTo::kByteSize
                                                   : last_vertex_index(curve.type) * sizeof(BLPoint) + 1u;
    }

    if (byte_size == 0) {
      return BL_SUCCESS;
    }

    ArenaBitSet<BLBitWord> visited;
    BL_PROPAGATE(visited.resize(_allocator, uint32_t(_chains.size())));

    PathAppender appender;
    BL_PROPAGATE(appender.begin_append(dst, byte_size));

    for (uint32_t i = 0; i < uint32_t(_chains.size()); i++) {
      if (visited.bit_at(i)) {
        continue;
      }

      // Trace backward to find the first chain, which is the one after this if it's a loop.
      uint32_t first = i;
      while (_chains[first].prev != kInvalidIndex && _chains[first].prev != i) {
        first = _chains[first].prev;
      }

      appender.move_to(_graph.nodes[_chains[first].start_node]);

      uint32_t chain_index = first;
      do {
        visited.set_bit(chain_index);
        append_chain(appender, _chains[chain_index]);
        chain_index = _chains[chain_index].next;
      } while (chain_index != kInvalidIndex && chain_index != first);

      if (chain_index == first || _chains[i].is_closed()) {
        appender.close();
      }
    }

    appender.done(dst);
    return BL_SUCCESS;
  }

  BL_INLINE void append_chain(PathAppender& appender, const Chain& chain) const noexcept {
    for (uint32_t i = chain.edge_start; i < chain.edge_end; i++) {
      uint32_t edge_index = _chain_edges[i];
      const EdgeCurve& curve = _graph.curves[edge_index];
      const BLPoint& end = _graph.nodes[_graph.edges[edge_index].to];

      switch (curve.type) {
        case CurveType::kLine:
          appender.line_to(end);
          break;

        case CurveType::kQuad:
          appender.quad_to(curve.control[0], end);
          break;

        case CurveType::kCubic:
          appender.cubic_to(curve.control[0], curve.control[1], end);
          break;

        case CurveType::kConic:
          appender.conic_to(curve.control[0], end, curve.weight);
          break;
      }
    }
  }
};

BLResult append_graph_to_path(ArenaAllocator* allocator, BLPathCore* dst, const CurveGraph& graph) noexcept {
  return FigureFinder(allocator, graph).run(dst);
}

} // {bl::Geometry::PathGraph}
