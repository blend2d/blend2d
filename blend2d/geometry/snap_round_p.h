// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_GEOMETRY_SNAP_ROUND_P_H_INCLUDED
#define BLEND2D_GEOMETRY_SNAP_ROUND_P_H_INCLUDED

#include <blend2d/axl/algorithm_p.h>
#include <blend2d/axl/arena_allocator_p.h>
#include <blend2d/axl/arena_vector_p.h>
#include <blend2d/axl/span_p.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/geometry/commons_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_geometry
//! \{

namespace bl::Geometry::SnapRound {

//! \name Constants
//! \{

//! An operation is always between two paths.
static constexpr uint32_t kPathCount = 2;

//! Index that refers to nothing.
static constexpr uint32_t kInvalidIndex = 0xFFFFFFFFu;

//! Minimum time between two splits of a curve.
static constexpr double kMinTimeStep = 1e-5;

//! Offset of the pixels, so that pixel (x, y) is centered on `(x - kPixelShiftX, y - kPixelShiftY)`.
//!
//! Edges between points on the grid often pass exactly through the corner of four pixels. Without the offset they would
//! touch all four, in no particular order. The components differ so that diagonals don't hit the corners either.
static constexpr double kPixelShiftX = 1e-6;
static constexpr double kPixelShiftY = 0.618e-6;

//! Maximum distance per axis between a point and the pixel it rounds to.
static constexpr double kPixelReach = 0.5 + 1e-6;

//! How far a point can be from the center of a pixel to be a pin, only has to allow for rounding errors.
static constexpr double kPinEpsilon = 1e-8;

//! Slivers are at most this wide everywhere, in pixels. The same as how far stitching may move an outline.
//!
//! Curves are flattened wherever another path is this close, see `EdgeStore::add_intersections()`.
static constexpr double kMaxSliverWidth = 4.0;

//! \}

//! \name Structs
//! \{

//! Curve type, see `last_vertex_index()`.
enum class CurveType : uint32_t {
  kLine = 1,
  kQuad = 2,
  kCubic = 3,
  kConic = 4
};

static BL_INLINE_CONSTEXPR size_t last_vertex_index(CurveType type) noexcept {
  return type == CurveType::kConic ? size_t(2) : size_t(type);
}

//! Curve of an input path, before it's split.
struct Curve {
  CurveType type;
  //! Index of the figure the curve is part of.
  uint32_t figure_index;
  //! Vertices, the ones after the last vertex are not initialized.
  BLPoint vtx[4];
  //! Weight of a conic, not used by other curves.
  double w;

  BL_INLINE_NODEBUG const BLPoint& first() const noexcept { return vtx[0]; }
  BL_INLINE_NODEBUG const BLPoint& last() const noexcept { return vtx[last_vertex_index(type)]; }

  //! Returns the curve as a conic, which it must be.
  BL_INLINE ConicRef conic() const noexcept {
    BL_ASSERT(type == CurveType::kConic);
    return conic_ref(vtx, w);
  }
};

struct TimeRange {
  double t0;
  double t1;
};

//! Refers to a curve of an input path, or to a part of it.
struct CurveRef {
  //! Index of the path, 0 or 1.
  uint32_t path_index;
  //! Index of the curve within the path.
  uint32_t curve_index;
  //! Non-zero if this refers to the reverse of the curve.
  uint32_t reversed;
  //! Part of the curve, in the direction of the curve even if this is reversed.
  TimeRange range;

  static BL_INLINE CurveRef make(uint32_t path_index, uint32_t curve_index, const TimeRange& range = TimeRange{0.0, 1.0}) noexcept {
    return CurveRef{path_index, curve_index, 0u, range};
  }
};

//! Line, or a quad, cubic, or conic that is monotonic in x and y, in pixels.
//!
//! Curves are monotonic up to rounding, so a small margin is necessary when relying on it.
struct Segment {
  CurveType type;
  //! Index of the cubic or conic in `EdgeStore`, only valid if this is one. They are large, and most are never needed.
  uint32_t stored_index;
  //! First vertex, control point of a quad, and last vertex.
  BLPoint vtx[3];
  //! The part of a curve this segment comes from.
  CurveRef ref;

  BL_INLINE_NODEBUG bool is_line() const noexcept { return type == CurveType::kLine; }
  BL_INLINE_NODEBUG const BLPoint& first() const noexcept { return vtx[0]; }
  BL_INLINE_NODEBUG const BLPoint& last() const noexcept { return vtx[2]; }
};

//! Cubic that is monotonic in x and y, in units of the input paths.
struct MonotonicCubic {
  Cubic<BLPoint> curve;
  //! How often to halve it until two quads are close enough to each part.
  uint32_t depth;
};

//! Conic that is monotonic in x and y, and so are all parts that are found by halving it. In units of the input paths.
struct MonotonicConic {
  Conic<BLPoint> curve;
  //! How often it can still be halved.
  uint32_t depth;
};

//! Part of a chain, see `EdgeStore` - some of its segments, or some of the lines that a quad is flattened into.
//!
//! Always goes from `p0` to `p1` without turning back in x or y, so these are also its bounds.
struct Piece {
  BLPoint p0;
  BLPoint p1;

  //! Range of segments.
  uint32_t first_segment;
  uint32_t end_segment;

  //! Range of lines, if there is only one segment and it's not a cubic or conic.
  uint32_t first_line;
  uint32_t end_line;
  //! Number of lines of the whole segment, or zero if it's not known yet.
  uint32_t line_count;

  //! Index of the first half, the second one is after it. `kInvalidIndex` if this was not split.
  uint32_t halves;

  //! Returns whether this is known to be a single line, which can't be split.
  BL_INLINE_NODEBUG bool is_line() const noexcept { return line_count != 0 && end_line - first_line == 1u; }
};

//! Line that replaces consecutive pieces of a chain.
struct Part {
  BLPoint p0;
  BLPoint p1;
  uint32_t first_piece;
  uint32_t last_piece;
};

//! Part of a curve between vertices that are on it, or all of it if there are none. May have twins, which are parts of the
//! same or the other path that are the same curve, up to rounding.
//!
//! Two parts are twins if, as cubics in pixels, and with one of them reversed if they go in opposite directions:
//!
//!   - Their ends round to the same pixels, as there would be a gap otherwise.
//!   - Each control point is at most `kMaxTwinDistance` away from its counterpart.
//!
//! Conics are only twins of other conics. They are compared as the cubics that are the closest to their shape, so their
//! times can be different.
//!
//! Parts are only compared to the first one of each group of twins, so two later ones can be up to twice as far apart.
//! Lines never have a `CurvePart`.
//!
//! Only the first one has segments, so that a curve that is shared is flattened once, instead of into lines that almost
//! overlap. Its edges count for all of its twins.
struct CurvePart {
  //! Reversed if it has the direction opposite to the first one.
  CurveRef ref;

  //! Range of segments, empty if this is not the first one.
  uint32_t first_segment;
  uint32_t end_segment;

  //! Index of the next twin. These form a ring - the last one leads back to the first, and a part without twins to itself.
  //! The order is arbitrary.
  uint32_t next_twin;

  //! Converts times if this is a part of a conic, see `time_ratio_of()`. 1 for other curves. Twins have the same shape, but
  //! can be parts of conics with other times.
  double time_ratio;

  //! Returns the same part of this one as `other` is of `first`. It's in the direction of the curve, as all edges are.
  CurveRef ref_to_twin(const CurvePart& first, const CurveRef& other) const noexcept;
};

//! Consecutive segments that go in the same direction, see `EdgeStore`.
struct Chain {
  //! Has a bit for each path that has this part of a curve.
  uint32_t path_mask;
  //! Index of the first `CurvePart` if this is within one that has twins, or `kInvalidIndex`.
  uint32_t curve_part;
};

//! Coordinates of a pixel, which don't always fit into 32 bits.
struct Pixel {
  int64_t x;
  int64_t y;

  BL_INLINE_NODEBUG bool operator==(const Pixel& other) const noexcept { return x == other.x && y == other.y; }
  BL_INLINE_NODEBUG bool operator!=(const Pixel& other) const noexcept { return !(*this == other); }
};

//! Start or end of a rounded edge, in pixels.
//!
//! Both points are integers, so `side_of()` is exact as long as all points it gets are within 2^26 pixels of each other.
struct SweepEvent {
  //! Point of the event.
  BLPoint p0;
  //! The other end of the edge.
  BLPoint p1;
  //! The part of a curve the edge comes from, always in the direction of the curve.
  CurveRef ref;
  //! Index of the edge, which both of its events share.
  uint32_t edge_index;
  //! 1 if the edge goes from left to right, -1 otherwise.
  int32_t winding;
  //! Whether this is the left end of the edge.
  bool is_left;

  //! Creates the event at the start of an edge from `start` to `end`, or at its end if `at_end` is true.
  static BL_INLINE SweepEvent make(const BLPoint& start, const BLPoint& end, const CurveRef& ref, uint32_t edge_index, bool at_end) noexcept {
    BL_ASSERT(start != end);

    bool left_to_right = start.x != end.x ? start.x < end.x : start.y < end.y;
    return SweepEvent{
      at_end ? end : start,
      at_end ? start : end,
      ref,
      edge_index,
      left_to_right ? 1 : -1,
      left_to_right != at_end
    };
  }
};

//! \}

//! \name Utilities
//! \{

//! Returns whether a curve can be split at `t`, which must not be at one of its ends, or almost.
static BL_INLINE_CONSTEXPR bool is_inner_time(double t) noexcept {
  return t > kMinTimeStep && t < 1.0 - kMinTimeStep;
}

//! Converts any curve except for a conic to a cubic, which has the same times.
static BL_INLINE void curve_to_cubic(const Curve& curve, BLPoint* out) noexcept {
  BL_ASSERT(curve.type != CurveType::kConic);

  out[0] = curve.first();
  out[3] = curve.last();

  switch (curve.type) {
    case CurveType::kLine:
      line_to_cubic(curve.vtx[0], curve.vtx[1], out[1], out[2]);
      break;

    case CurveType::kQuad:
      quad_to_cubic(curve.vtx[0], curve.vtx[1], curve.vtx[2], out[1], out[2]);
      break;

    case CurveType::kCubic:
    case CurveType::kConic: // Never reached.
      out[1] = curve.vtx[1];
      out[2] = curve.vtx[2];
      break;
  }
}

//! Not the same as `cubic_derivative_at()`, which rounds differently.
static BL_INLINE BLPoint cubic_derivative(const BLPoint* vtx, double t) noexcept {
  BLPoint v1 = vtx[1] - vtx[0];
  BLPoint v2 = vtx[2] - vtx[1];
  BLPoint v3 = vtx[3] - vtx[2];
  return lerp(lerp(v1, v2, t), lerp(v2, v3, t), t) * 3.0;
}

//! Returns the time that is the closest to `p`, in the same stretch of a cubic as `t`.
[[nodiscard]]
BL_HIDDEN double closest_time(const BLPoint* vtx, const BLPoint& p, double t) noexcept;

//! The same for a conic.
[[nodiscard]]
BL_HIDDEN double closest_time(ConicRef conic, const BLPoint& p, double t) noexcept;

//! Rounds a point to the pixel that contains it.
static BL_INLINE BLPoint round_to_pixel(const BLPoint& p) noexcept {
  return BLPoint(Math::floor(p.x + 0.5 + kPixelShiftX), Math::floor(p.y + 0.5 + kPixelShiftY));
}

//! Moves a point, in pixels, to the center of its pixel if it's almost there. Its pixel is a pin then.
static BL_INLINE BLPoint snap_to_pin(const BLPoint& p) noexcept {
  BLPoint rounded = round_to_pixel(p);
  return bl_abs(rounded.x - p.x) <= kPinEpsilon && bl_abs(rounded.y - p.y) <= kPinEpsilon ? rounded : p;
}

//! Returns which side of the line from `p0` through `p1` the point `p` is on - -1, 0, or 1, with the sign of the cross
//! product `(p1 - p0) x (p - p0)`.
//!
//! Swapping `p1` and `p` always gives the opposite, which sorting relies on. So this compares both products and never
//! subtracts them, as `cross()` would: with a fused multiply-add only one of them is rounded, and then equal segments
//! are before each other.
//!
//! There is no epsilon. It would have to scale with the grid, or segments on a fine grid end up in the wrong order.
static BL_INLINE int side_of(const BLPoint& p0, const BLPoint& p1, const BLPoint& p) noexcept {
  BLPoint v1 = p1 - p0;
  BLPoint v2 = p - p0;

  double a = v1.x * v2.y;
  double b = v1.y * v2.x;
  return int(a > b) - int(a < b);
}

//! Compares events by the order in which the sweep line visits them.
struct SweepEventQueueCompare {
  BL_INLINE int operator()(const SweepEvent& a, const SweepEvent& b) const noexcept {
    if (a.p0.x != b.p0.x) {
      return a.p0.x < b.p0.x ? -1 : 1;
    }

    if (a.p0.y != b.p0.y) {
      return a.p0.y < b.p0.y ? -1 : 1;
    }

    // Edges that end at a point are removed before others are added.
    if (a.is_left != b.is_left) {
      return a.is_left ? 1 : -1;
    }

    // Same point, sort by angle. Edges on the same line are sorted by path, and then by the order of the curves. Indexes
    // alone don't sort by path, as the edges of twins are next to each other, see `CurvePart`.
    int side = side_of(a.p0, a.p1, b.p1);
    if (side != 0) {
      return a.is_left ? -side : side;
    }

    if (a.ref.path_index != b.ref.path_index) {
      return a.ref.path_index < b.ref.path_index ? -1 : 1;
    }

    return int(a.edge_index > b.edge_index) - int(a.edge_index < b.edge_index);
  }
};

//! Returns whether the edge of `a` is before the edge of `b` where both cross the sweep line. Both must be left events.
static BL_INLINE bool is_before_in_status(const SweepEvent& a, const SweepEvent& b) noexcept {
  if (a.p0 == b.p0) {
    // Also covers equal edges, which are not before each other.
    return side_of(a.p0, a.p1, b.p1) > 0;
  }

  if (SweepEventQueueCompare{}(a, b) < 0) {
    return side_of(a.p0, a.p1, b.p0) > 0;
  }
  else {
    return side_of(b.p0, b.p1, a.p0) < 0;
  }
}

//! \}

//! Pixels that segments have to be snapped to.
class PixelSet {
public:
  BL_NONCOPYABLE(PixelSet)

  //! Pixels of points that already are at the center of a pixel.
  ArenaVector<Pixel> pins;
  //! Pixels of all other points, these can move the segments that pass through them.
  ArenaVector<Pixel> magnets;

  BL_INLINE PixelSet() noexcept {}

  //! Adds the pixel of an end point, which is in pixels and was moved by `snap_to_pin()`.
  [[nodiscard]]
  BLResult add_end_point(ArenaAllocator* allocator, const BLPoint& p) noexcept;

  //! Sorts all pixels and removes duplicates. A pixel that is both a pin and a magnet only remains a magnet.
  void sort_and_prune() noexcept;
};

//! Vertices of both paths, to find those that are on a curve.
//!
//! Lines of a flattened curve are up to about a pixel away from it, so they can miss the pixel of a vertex that is on the
//! curve. Then the curve would not be split there, and the result could run past the vertex and back. So curves are split
//! at such vertices before they are flattened.
class VertexIndex {
public:
  BL_NONCOPYABLE(VertexIndex)

  struct Split {
    double t;
    //! Not exactly on the curve.
    BLPoint vertex;
  };

  //! Sorted by x, then by y.
  ArenaVector<BLPoint> _by_x;
  //! The same vertices sorted by y, then by x. Otherwise curves above each other would all check every vertex. Most paths
  //! don't need it, so it's empty until enough candidates were checked to make up for sorting.
  ArenaVector<BLPoint> _by_y;
  //! Number of candidates that were checked, only counted until `_by_y` is used.
  size_t _checked_count = 0;

  BL_INLINE VertexIndex() noexcept {}

  //! Adds the vertices of closed figures, can only be called once.
  [[nodiscard]]
  BLResult init(ArenaAllocator* allocator, Span<const Curve> a, Span<const Curve> b) noexcept;

  //! Sets `dst` to the vertices that have either the x or the y of a box, whichever are fewer.
  [[nodiscard]]
  BLResult find_candidates(ArenaAllocator* allocator, Span<const BLPoint>& dst, const BLBox& box) noexcept;

  //! Replaces `dst` with the vertices up to `max_distance` away from a cubic, sorted by time. Leaves out those that are at
  //! its ends, or at the previous split.
  //!
  //! `is_start_shared` tells whether another vertex is up to `max_end_distance` away from the start of the cubic, and
  //! `is_end_shared` the same for its end. That distance can't be less than `max_distance`.
  [[nodiscard]]
  BLResult find_on(
    ArenaAllocator* allocator,
    ArenaVector<Split>& dst,
    CubicRef cubic,
    double max_distance,
    double max_end_distance,
    bool& is_start_shared,
    bool& is_end_shared) noexcept;

  //! The same for a conic.
  [[nodiscard]]
  BLResult find_on(
    ArenaAllocator* allocator,
    ArenaVector<Split>& dst,
    ConicRef conic,
    double max_distance,
    double max_end_distance,
    bool& is_start_shared,
    bool& is_end_shared) noexcept;
};

//! Where to split the curves of both paths, and which of them can be equal to another one.
class CurveSplits {
public:
  BL_NONCOPYABLE(CurveSplits)

  struct Entry {
    size_t start;
    size_t size;
    //! Whether something else is at the start or end, both only matter for curves without splits.
    bool is_start_shared;
    bool is_end_shared;

    //! Returns whether another curve, or a part of one, may have the same ends as this one or a part of it. Most curves
    //! don't, so there is no need to compare them.
    BL_INLINE_NODEBUG bool may_have_twin() const noexcept { return size != 0 || (is_start_shared && is_end_shared); }
  };

  //! Splits of all curves, sorted by time for each of them.
  ArenaVector<VertexIndex::Split> _splits;
  //! Entries of all curves of each path. Empty if there are only lines.
  ArenaVector<Entry> _entries[kPathCount];

  BL_INLINE CurveSplits() noexcept {}

  //! Can only be called once. No curve is split, or equal to another one, without it.
  [[nodiscard]]
  BLResult init(ArenaAllocator* allocator, Span<const Curve> a, Span<const Curve> b, double precision) noexcept;

  BL_INLINE const Entry& entry_of(uint32_t path_index, size_t curve_index) const noexcept { return _entries[path_index][curve_index]; }

  BL_INLINE Span<const VertexIndex::Split> splits_of(const Entry& entry) const noexcept {
    return Span<const VertexIndex::Split>(_splits.data() + entry.start, entry.size);
  }
};

//! Tolerances, all in units of the input paths except for the last one.
struct EdgeStoreOptions {
  //! Pixels per unit.
  double precision;
  //! Maximum distance between a cubic or conic and the quads that replace it.
  double simplify_tolerance;
  //! Quads that have a larger bounding box are split first.
  double split_quad_tolerance;
  //! Maximum distance between a quad and the lines that replace it, in pixels.
  double flatten_tolerance;
};

class TwinFinder;

//! Stores curves of both paths as segments, and decides how finely they are flattened.
//!
//! Consecutive segments of a curve that go in the same direction are a chain, and so is every line. A chain starts as a
//! single piece, and is only split where something else is close. What is left of it is replaced by a line, however far
//! from the curve that is, as nothing is in between. To split them, cubics and conics are replaced by quads.
//!
//! A chain is either within a `CurvePart` that has twins, or outside of all of them.
class EdgeStore {
public:
  BL_NONCOPYABLE(EdgeStore)

  //! \name Members
  //! \{

  struct PartRange {
    size_t start;
    size_t size;
  };

  ArenaAllocator* _allocator;
  EdgeStoreOptions _options;

  //! Curves of each path.
  Span<const Curve> _curves[kPathCount] {};
  //! Lines and monotonic curves of both paths. Halves of cubics and conics are added at the end once they are split.
  ArenaVector<Segment> _segments;
  //! Cubics that segments refer to.
  ArenaVector<MonotonicCubic> _cubics;
  //! Conics that segments refer to.
  ArenaVector<MonotonicConic> _conics;
  //! The first ones are the whole chains.
  ArenaVector<Piece> _pieces;
  //! The piece with the same index is the whole chain.
  ArenaVector<Chain> _chains;
  //! Only of curves that may have a twin, in the order of their segments.
  ArenaVector<CurvePart> _curve_parts;

  //! Parts of all chains.
  ArenaVector<Part> _parts;
  //! Parts of each chain.
  ArenaVector<PartRange> _part_ranges;

  PixelSet _pixels;

  //! \}

  BL_INLINE EdgeStore(ArenaAllocator* allocator, const EdgeStoreOptions& options) noexcept
    : _allocator(allocator),
      _options(options) {}

  //! \name Accessors
  //! \{

  BL_INLINE_NODEBUG Span<const Segment> segments() const noexcept { return _segments.as_span(); }
  BL_INLINE_NODEBUG Span<const Piece> pieces() const noexcept { return _pieces.as_span(); }

  //! Returns the number of chains, their index is also that of the piece that is the whole chain.
  BL_INLINE_NODEBUG size_t chain_count() const noexcept { return _chains.size(); }

  //! Returns all curves of an input path.
  BL_INLINE_NODEBUG Span<const Curve> curves_of(uint32_t path_index) const noexcept { return _curves[path_index]; }

  //! Returns the curve of an input path that `ref` refers to.
  BL_INLINE const Curve& curve_of(const CurveRef& ref) const noexcept {
    BL_ASSERT(ref.path_index < kPathCount);
    return _curves[ref.path_index].data()[ref.curve_index];
  }

  //! Returns a bit for each path that has the curve of a chain.
  BL_INLINE uint32_t path_mask_of(size_t chain_index) const noexcept { return _chains[chain_index].path_mask; }

  //! Calls `visit(first, twin)` for each twin of the `CurvePart` that a chain belongs to.
  template<typename Visitor>
  [[nodiscard]]
  BLResult visit_twins(size_t chain_index, const Visitor& visit) const noexcept {
    uint32_t first = _chains[chain_index].curve_part;
    if (first == kInvalidIndex) {
      return BL_SUCCESS;
    }

    for (uint32_t i = _curve_parts[first].next_twin; i != first; i = _curve_parts[i].next_twin) {
      BL_PROPAGATE(visit(_curve_parts[first], _curve_parts[i]));
    }
    return BL_SUCCESS;
  }

  //! Returns the part of a curve that a piece stands for.
  CurveRef ref_of(const Piece& piece) const noexcept;

  //! Returns the part of a curve that a line stands for.
  BL_INLINE CurveRef ref_of(const Part& part) const noexcept {
    CurveRef ref = ref_of(_pieces[part.first_piece]);
    if (part.first_piece != part.last_piece) {
      ref.range.t1 = ref_of(_pieces[part.last_piece]).range.t1;
    }
    return ref;
  }

  //! Returns how far a piece can be from the straight line between its ends, in pixels. Not exact, but never too small.
  double max_deviation(const Piece& piece) const noexcept;

  //! Returns the lines that a chain is replaced by, in order. Only valid after `add_intersections()`.
  BL_INLINE Span<const Part> parts_of(size_t chain_index) const noexcept {
    const PartRange& range = _part_ranges[chain_index];
    return Span<const Part>(_parts.data() + range.start, range.size);
  }

  //! \}

  //! \name Building
  //! \{

  //! Splits curves of both paths into segments, can only be called once.
  [[nodiscard]]
  BLResult init(Span<const Curve> a, Span<const Curve> b) noexcept;

  //! Splits a piece into halves unless it already was. `is_split` is false if that is not possible, as it's a line.
  //!
  //! \note References to pieces are not up to date anymore after this.
  [[nodiscard]]
  BL_INLINE BLResult split_piece(uint32_t piece_index, bool& is_split) noexcept {
    if (_pieces[piece_index].halves != kInvalidIndex) {
      is_split = true;
      return BL_SUCCESS;
    }
    return _split_new_piece(piece_index, is_split);
  }

  //! Splits chains where something is close to them, and replaces them by lines. Then adds the pixels of all points
  //! where these start, end, or cross each other, and sorts them. Can only be called once.
  [[nodiscard]]
  BLResult add_intersections() noexcept;

  //! \}

  //! \name Snap Rounding
  //! \{

  //! Rounds all lines to pixels, so that the resulting edges only meet at their end points. Creates two events per
  //! edge, sorted by `SweepEventQueueCompare`.
  //!
  //! Must be called after `add_intersections()`. `dst` must be empty, and uses the allocator of this store.
  [[nodiscard]]
  BLResult create_sweep_events(ArenaVector<SweepEvent>& dst) const noexcept;

  //! \}

  //! \name Internal
  //! \{

  //! Returns a point in pixels.
  BL_INLINE BLPoint _to_pixels(const BLPoint& p) const noexcept { return snap_to_pin(p * _options.precision); }

  //! Calls `visit(piece, piece_index)` for each piece within another one that was not split further, in order.
  template<typename Visitor>
  [[nodiscard]]
  BLResult _visit_pieces(uint32_t piece_index, const Visitor& visit) const noexcept {
    const Piece& piece = _pieces[piece_index];
    if (piece.halves == kInvalidIndex) {
      return visit(piece, piece_index);
    }

    uint32_t halves = piece.halves;
    BL_PROPAGATE(_visit_pieces(halves, visit));
    return _visit_pieces(halves + 1u, visit);
  }

  [[nodiscard]]
  BLResult _add_curves(uint32_t path_index, const CurveSplits& splits, TwinFinder& twins) noexcept;

  [[nodiscard]]
  BLResult _add_segment(CurveType type, const BLPoint& p0, const BLPoint& control, const BLPoint& p1, const CurveRef& ref, uint32_t stored_index = kInvalidIndex) noexcept;

  //! Adds a cubic, `p0` and `p1` are its ends in pixels.
  [[nodiscard]]
  BLResult _add_cubic(const MonotonicCubic& cubic, const BLPoint& p0, const BLPoint& p1, const CurveRef& ref) noexcept;

  //! The same for a conic.
  [[nodiscard]]
  BLResult _add_conic(const MonotonicConic& conic, const BLPoint& p0, const BLPoint& p1, const CurveRef& ref) noexcept;

  //! Finds all chains, and creates a piece for each of them.
  [[nodiscard]]
  BLResult _create_chains() noexcept;

  [[nodiscard]]
  BLResult _split_new_piece(uint32_t piece_index, bool& is_split) noexcept;

  //! Makes a piece that is a single cubic refer to two halves of it instead - either cubics, or quads if those are
  //! close enough. Takes a copy, as adding the halves moves the stored one.
  [[nodiscard]]
  BLResult _halve_cubic(Piece& piece, MonotonicCubic cubic) noexcept;

  //! The same for a conic. The halves are conics as well, or quads if those are close enough.
  [[nodiscard]]
  BLResult _halve_conic(Piece& piece, MonotonicConic conic) noexcept;

  //! Creates the parts of all chains - one for each piece that was not split further.
  [[nodiscard]]
  BLResult _create_parts() noexcept;

  //! Adds the pixels of all points where parts start or end.
  [[nodiscard]]
  BLResult _add_end_points() noexcept;

  //! \}
};

} // {bl::Geometry::SnapRound}

//! \}
//! \endcond

#endif // BLEND2D_GEOMETRY_SNAP_ROUND_P_H_INCLUDED
