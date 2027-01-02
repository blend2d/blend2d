// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>

#include <blend2d/axl/math_p.h>
#include <blend2d/geometry/snap_round_p.h>

namespace bl::Geometry::SnapRound {

// bl::Geometry::SnapRound - Constants
// ===================================

//! Minimum flattening tolerance, in pixels.
static constexpr double kMinFlattenTolerance = 1e-6;

//! Prevents running out of memory for huge quads.
static constexpr double kMaxQuadSplits = 1024;
static constexpr double kMaxFlattenSteps = 1024;

//! Halving a cubic this many times is enough for errors of 1e10 times the tolerance. Prevents running out of memory for
//! more than that.
static constexpr uint32_t kMaxCubicDepth = 12;

//! Halving a conic divides the error of a quad by about 16, so this is only reached if the tolerance is too small for the
//! precision of a double.
static constexpr uint32_t kMaxConicDepth = 12;

//! How far apart two pieces have to be to replace them by lines, in pixels per axis. Otherwise a pixel of one could
//! touch the line of the other, which would then be split somewhere else than the curve.
static constexpr double kMinGap = 2.0 * kPixelReach;

//! The same between different paths. Slivers between them are found by comparing the points of both sides, so close
//! ones need all of them. A bit larger than the widest sliver, and than how far stitching goes.
static constexpr double kMinGapBetweenPaths = kMaxSliverWidth + kMinGap;

//! Largest number of parts that are joined into one line. Every try goes over all points again.
static constexpr size_t kMaxJoinedParts = 64;

//! Largest number of parts that are skipped if joining them fails several times in a row.
static constexpr size_t kMaxSkippedParts = 8;

//! Segments are parallel if the cross product of their directions is smaller. This is an area, so it also covers
//! segments that are nearly parallel or very short. Those are at most about 1e-5 pixels apart where they cross, so
//! rounding their end points is enough.
static constexpr double kParallelEpsilon = 1e-10;

//! An axis that changes less than this is constant when intersecting a segment with a pixel.
static constexpr double kConstantAxisEpsilon = 1e-12;

//! How far a pin can be from a segment that goes through it, in pixels. Has to allow for end points with fewer digits than
//! a double, not just for rounding errors.
static constexpr double kMaxPinDistance = 1e-3;

//! How far a vertex can be from a curve that is split at it, in pixels. Has to allow for vertices that were rounded to a
//! few digits. If it's too large, the splits move curves that are only close to each other.
static constexpr double kMaxVertexDistance = 0.1;

//! How far apart the control points of twins can be, in pixels, see `CurvePart`.
static constexpr double kMaxTwinDistance = 0.5;

//! Curves are halved this many times to find where a vertex is close to them, before using Newton's method.
static constexpr uint32_t kMaxVertexSearchDepth = 5;

//! Vertices are also sorted by y after checking this many candidates for each of them. Checks are cheap, so with less
//! than that, sorting takes longer than it saves for shapes that are spread evenly.
static constexpr size_t kMaxChecksPerVertex = 512;

//! Guesses for Newton's method are close, so it converges in 2 or 3 steps.
static constexpr uint32_t kMaxNewtonSteps = 8;

//! Radix sort is not worth it for fewer items, as it always has to go over all of its counters.
static constexpr size_t kMinRadixSortSize = 1024;

// bl::Geometry::SnapRound - Utilities
// ===================================

static BL_INLINE bool is_lexicographically_less(const BLPoint& a, const BLPoint& b) noexcept {
  return a.x != b.x ? a.x < b.x : a.y < b.y;
}

//! Only for finding pixels, use `side_of()` for anything that has to be consistent.
static BL_INLINE double signed_area(const BLPoint& p0, const BLPoint& p1, const BLPoint& p) noexcept {
  return cross(p1 - p0, p - p0);
}

static BL_INLINE BLBox box_from_corners(const BLPoint& p0, const BLPoint& p1) noexcept {
  return BLBox(bl_min(p0.x, p1.x), bl_min(p0.y, p1.y), bl_max(p0.x, p1.x), bl_max(p0.y, p1.y));
}

static BL_INLINE BLBox expand_box(const BLBox& box, double d) noexcept {
  return BLBox(box.x0 - d, box.y0 - d, box.x1 + d, box.y1 + d);
}

//! Unlike `BLBox::contains()` this includes all borders.
static BL_INLINE bool box_contains(const BLBox& box, const BLPoint& p) noexcept {
  return p.x >= box.x0 && p.x <= box.x1 && p.y >= box.y0 && p.y <= box.y1;
}

static BL_INLINE BLBox quad_bounding_box(QuadRef quad) noexcept {
  BLBox box = box_from_corners(quad[0], quad[2]);
  bound(box, quad_extrema_point(quad));
  return box;
}

//! Overloads for code that handles cubics and conics alike. All other curves can be converted to cubics.
static BL_INLINE BLPoint evaluate(CubicRef cubic, double t) noexcept { return cubic_evaluate_precise(cubic, t); }
static BL_INLINE BLPoint evaluate(ConicRef conic, double t) noexcept { return eval_conic_precise(conic.vtx, conic.w, BLPoint(t, t)); }

static BL_INLINE BLPoint derivative_at(CubicRef cubic, double t) noexcept { return cubic_derivative(cubic.vtx, t); }
static BL_INLINE BLPoint derivative_at(ConicRef conic, double t) noexcept { return conic_derivative_at(conic, t); }

static BL_INLINE const BLPoint& last_vertex(CubicRef cubic) noexcept { return cubic.vtx[3]; }
static BL_INLINE const BLPoint& last_vertex(ConicRef conic) noexcept { return conic.vtx[2]; }

//! Returns the ratio for `convert_time()` from times within a part of a conic, to times of that part as its own conic.
static BL_INLINE double time_ratio_of(ConicRef conic, const TimeRange& range) noexcept {
  return Math::sqrt(conic_weight_at(conic.w, range.t1) / conic_weight_at(conic.w, range.t0));
}

//! The inverse of the ratio converts a time back. Keeps 0 and 1 exactly.
static BL_INLINE double convert_time(double t, double ratio) noexcept {
  // Without the check, times of other curves would be rounded.
  return ratio == 1.0 ? t : t * ratio / (t * ratio + (1.0 - t));
}

//! Returns the time of a curve, given the time `t` of its part as its own curve. Only conics are not linear.
static BL_INLINE double time_in_curve(const Curve& curve, const TimeRange& range, double t) noexcept {
  double ratio = curve.type == CurveType::kConic ? time_ratio_of(curve.conic(), range) : 1.0;
  return lerp(range.t0, range.t1, convert_time(t, 1.0 / ratio));
}

template<typename CurveT>
static BL_INLINE double closest_time_t(const CurveT& curve, const BLPoint& p, double t) noexcept {
  for (uint32_t i = 0; i < kMaxNewtonSteps; i++) {
    BLPoint derivative = derivative_at(curve, t);
    double speed_sq = magnitude_squared(derivative);
    if (speed_sq == 0.0) {
      break;
    }

    double next = bl_clamp(t + dot(p - evaluate(curve, t), derivative) / speed_sq, 0.0, 1.0);
    bool is_done = bl_abs(next - t) <= kMinTimeStep;

    t = next;
    if (is_done) {
      break;
    }
  }

  return t;
}

double closest_time(const BLPoint* vtx, const BLPoint& p, double t) noexcept { return closest_time_t(cubic_ref(vtx), p, t); }
double closest_time(ConicRef conic, const BLPoint& p, double t) noexcept { return closest_time_t(conic, p, t); }

//! Sorts by the `uint64_t` that `key_of` returns for an item. Items with the same key stay in order.
//!
//! Much faster than comparing for many items, as the outcome of most comparisons is unpredictable. The old items and all
//! counters remain in the arena.
template<typename T, typename KeyOf>
[[nodiscard]]
static BLResult radix_sort(ArenaAllocator* allocator, ArenaVector<T>& items, const KeyOf& key_of) noexcept {
  constexpr uint32_t kDigitBits = 11;
  constexpr size_t kDigitCount = size_t(1) << kDigitBits;
  // Enough for 64 bits.
  constexpr uint32_t kPassCount = 6;

  size_t size = items.size();
  if (size == 0) {
    return BL_SUCCESS;
  }

  auto digit_of = [](uint64_t key, uint32_t pass) noexcept { return size_t(key >> (pass * kDigitBits)) & (kDigitCount - 1u); };

  // How often every digit occurs, for all passes at once.
  ArenaVector<size_t> counts;
  BL_PROPAGATE(counts.resize(allocator, kPassCount * kDigitCount, 0u));
  for (const T& item : items) {
    uint64_t key = key_of(item);
    for (uint32_t pass = 0; pass < kPassCount; pass++) {
      counts[pass * kDigitCount + digit_of(key, pass)]++;
    }
  }

  ArenaVector<T> sorted;
  BL_PROPAGATE(sorted.resize(allocator, size, T{}));

  // Sort by one digit at a time, starting with the lowest.
  for (uint32_t pass = 0; pass < kPassCount; pass++) {
    size_t* offsets = counts.data() + pass * kDigitCount;
    if (offsets[digit_of(key_of(items[0]), pass)] == size) {
      // All have the same digit, like 0 if keys are small.
      continue;
    }

    size_t offset = 0;
    for (size_t i = 0; i < kDigitCount; i++) {
      size_t count = offsets[i];
      offsets[i] = offset;
      offset += count;
    }

    for (const T& item : items) {
      sorted[offsets[digit_of(key_of(item), pass)]++] = item;
    }

    items.swap(sorted);
  }

  return BL_SUCCESS;
}

// bl::Geometry::SnapRound - VertexIndex
// =====================================

static BL_INLINE int compare_points(const BLPoint& a, const BLPoint& b) noexcept {
  return int(is_lexicographically_less(b, a)) - int(is_lexicographically_less(a, b));
}

static BL_INLINE bool is_within_distance(const BLPoint& a, const BLPoint& b, double max_distance) noexcept {
  return length_squared(a, b) <= Math::square(max_distance);
}

//! Returns the part of `sorted` that has a coordinate from `min` to `max`.
static BL_INLINE Span<const BLPoint> find_between(const ArenaVector<BLPoint>& sorted, double BLPoint::*axis, double min, double max) noexcept {
  size_t first = lower_bound(sorted.data(), sorted.size(), min, [axis](const BLPoint& p, double value) noexcept -> bool {
    return p.*axis < value;
  });
  size_t count = lower_bound(sorted.data() + first, sorted.size() - first, max, [axis](const BLPoint& p, double value) noexcept -> bool {
    return p.*axis <= value;
  });
  return Span<const BLPoint>(sorted.data() + first, count);
}

//! Returns a box around the control points, which the curve never leaves.
static BL_INLINE BLBox control_box(CubicRef cubic, double margin) noexcept {
  BLBox box = box_from_corners(cubic.vtx[0], cubic.vtx[3]);
  bound(box, cubic.vtx[1]);
  bound(box, cubic.vtx[2]);
  return expand_box(box, margin);
}

static BL_INLINE BLBox control_box(ConicRef conic, double margin) noexcept {
  BLBox box = box_from_corners(conic.vtx[0], conic.vtx[2]);
  bound(box, conic.vtx[1]);
  return expand_box(box, margin);
}

//! Calls `visit` with a time in every part of a cubic that may be close to `p`.
template<typename Visitor>
static BLResult visit_parts_near(CubicRef part, const BLPoint& p, double max_distance, const Visitor& visit, double t0 = 0.0, double t1 = 1.0, uint32_t depth = 0) noexcept {
  if (!box_contains(control_box(part, max_distance), p)) {
    return BL_SUCCESS;
  }

  double middle = (t0 + t1) * 0.5;
  if (depth == kMaxVertexSearchDepth) {
    return visit(middle);
  }

  Cubic<BLPoint> a;
  Cubic<BLPoint> b;
  cubic_split(part, cubic_out(a), cubic_out(b));

  BL_PROPAGATE(visit_parts_near(cubic_ref(a), p, max_distance, visit, t0, middle, depth + 1));
  return visit_parts_near(cubic_ref(b), p, max_distance, visit, middle, t1, depth + 1);
}

//! The same for a conic, which only needs a single time.
template<typename Visitor>
static BL_INLINE BLResult visit_parts_near(ConicRef conic, const BLPoint& p, double, const Visitor& visit) noexcept {
  BLPoint chord = conic[2] - conic[0];
  double a = dot(p - conic[0], chord);
  double c = dot(conic[2] - p, chord);

  if (a > 0.0 && c > 0.0) {
    // A line that crosses the chord at a right angle also crosses the conic once, where `c * u^2 + 2 * b * u = a` for
    // `u = t / (1 - t)`.
    double b = conic.w * dot(conic[1] - p, chord);
    return visit(a / (a + b + Math::sqrt(b * b + a * c)));
  }

  // The areas of the triangles between `p`, the control point, and each end have a ratio of `t^2 : (1 - t)^2`. Not precise
  // enough for a conic that is almost straight, but those don't get here.
  double s0 = Math::sqrt(bl_abs(cross(conic[0] - p, conic[1] - p)));
  double s1 = Math::sqrt(bl_abs(cross(conic[1] - p, conic[2] - p)));
  return visit(s0 / (s0 + s1));
}

BLResult VertexIndex::init(ArenaAllocator* allocator, Span<const Curve> a, Span<const Curve> b) noexcept {
  BL_ASSERT(_by_x.is_empty());
  BL_PROPAGATE(_by_x.reserve(allocator, a.size() + b.size()));

  // Every curve starts where another one ends.
  Span<const Curve> paths[kPathCount] = { a, b };
  for (Span<const Curve> curves : paths) {
    for (size_t i = 0; i < curves.size(); i++) {
      _by_x.append_unsafe(curves[i].first());
    }
  }

  quick_sort(_by_x.data(), _by_x.size(), compare_points);
  return BL_SUCCESS;
}

BLResult VertexIndex::find_candidates(ArenaAllocator* allocator, Span<const BLPoint>& dst, const BLBox& box) noexcept {
  Span<const BLPoint> in_x = find_between(_by_x, &BLPoint::x, box.x0, box.x1);

  if (_by_y.is_empty()) {
    _checked_count += in_x.size();
    if (_checked_count <= kMaxChecksPerVertex * _by_x.size()) {
      dst = in_x;
      return BL_SUCCESS;
    }

    BL_PROPAGATE(_by_y.append_data(allocator, _by_x.data(), _by_x.size()));
    quick_sort(_by_y.data(), _by_y.size(), [](const BLPoint& a, const BLPoint& b) noexcept -> int {
      return compare_points(BLPoint(a.y, a.x), BLPoint(b.y, b.x));
    });
  }

  Span<const BLPoint> in_y = find_between(_by_y, &BLPoint::y, box.y0, box.y1);
  dst = in_x.size() <= in_y.size() ? in_x : in_y;
  return BL_SUCCESS;
}

template<typename CurveT>
static BLResult find_vertices_on(
  VertexIndex& index,
  ArenaAllocator* allocator,
  ArenaVector<VertexIndex::Split>& dst,
  const CurveT& curve,
  double max_distance,
  double max_end_distance,
  bool& is_start_shared,
  bool& is_end_shared) noexcept {

  BL_ASSERT(max_end_distance >= max_distance);
  using Split = VertexIndex::Split;
  dst.clear();

  const BLPoint& first = curve.vtx[0];
  const BLPoint& last = last_vertex(curve);

  // Vertices at both ends, including those of the curve itself.
  size_t start_count = 0;
  size_t end_count = 0;

  BLBox box = control_box(curve, max_end_distance);
  Span<const BLPoint> candidates;
  BL_PROPAGATE(index.find_candidates(allocator, candidates, box));

  for (size_t i = 0; i < candidates.size(); i++) {
    BLPoint vertex = candidates[i];
    if (!box_contains(box, vertex)) {
      continue;
    }

    start_count += size_t(is_within_distance(vertex, first, max_end_distance));
    end_count += size_t(is_within_distance(vertex, last, max_end_distance));

    if (is_within_distance(vertex, first, max_distance) ||
        is_within_distance(vertex, last, max_distance)) {
      continue;
    }

    // More than once if the curve crosses itself there.
    BL_PROPAGATE(visit_parts_near(curve, vertex, max_distance, [&](double guess) noexcept -> BLResult {
      double t = closest_time_t(curve, vertex, guess);
      if (!is_inner_time(t) || !is_within_distance(vertex, evaluate(curve, t), max_distance)) {
        return BL_SUCCESS;
      }
      return dst.append(allocator, Split{t, vertex});
    }));
  }

  quick_sort(dst.data(), dst.size(), [](const Split& a, const Split& b) noexcept -> int {
    return a.t != b.t ? (a.t < b.t ? -1 : 1) : compare_points(a.vertex, b.vertex);
  });

  // The same split can be found from several guesses, and others may be almost equal to it. Only keep both if the curve
  // leaves the place in between.
  size_t count = 0;
  for (size_t i = 0; i < dst.size(); i++) {
    Split split = dst[i];
    if (count != 0) {
      const Split& previous = dst[count - 1];
      if (split.t - previous.t <= kMinTimeStep ||
          (is_within_distance(previous.vertex, split.vertex, max_distance) &&
           is_within_distance(previous.vertex, evaluate(curve, (previous.t + split.t) * 0.5), max_distance))) {
        continue;
      }
    }
    dst[count++] = split;
  }
  dst.truncate(count);

  is_start_shared = start_count > 1u;
  is_end_shared = end_count > 1u;
  return BL_SUCCESS;
}

BLResult VertexIndex::find_on(
  ArenaAllocator* allocator,
  ArenaVector<Split>& dst,
  CubicRef cubic,
  double max_distance,
  double max_end_distance,
  bool& is_start_shared,
  bool& is_end_shared) noexcept {

  return find_vertices_on(*this, allocator, dst, cubic, max_distance, max_end_distance, is_start_shared, is_end_shared);
}

BLResult VertexIndex::find_on(
  ArenaAllocator* allocator,
  ArenaVector<Split>& dst,
  ConicRef conic,
  double max_distance,
  double max_end_distance,
  bool& is_start_shared,
  bool& is_end_shared) noexcept {

  return find_vertices_on(*this, allocator, dst, conic, max_distance, max_end_distance, is_start_shared, is_end_shared);
}

// bl::Geometry::SnapRound - CurveSplits
// =====================================

BLResult CurveSplits::init(ArenaAllocator* allocator, Span<const Curve> a, Span<const Curve> b, double precision) noexcept {
  BL_ASSERT(_splits.is_empty());

  VertexIndex vertices;
  BL_PROPAGATE(vertices.init(allocator, a, b));

  Span<const Curve> paths[kPathCount] = { a, b };
  ArenaVector<VertexIndex::Split> found;

  for (uint32_t path_index = 0; path_index < kPathCount; path_index++) {
    Span<const Curve> curves = paths[path_index];
    ArenaVector<Entry>& entries = _entries[path_index];
    BL_PROPAGATE(entries.reserve(allocator, curves.size()));

    for (size_t i = 0; i < curves.size(); i++) {
      Entry entry{_splits.size(), 0, false, false};

      if (curves[i].type != CurveType::kLine) {
        auto find_on = [&](const auto& curve) noexcept -> BLResult {
          return vertices.find_on(
            allocator,
            found,
            curve,
            kMaxVertexDistance / precision,
            kMaxTwinDistance / precision,
            entry.is_start_shared,
            entry.is_end_shared);
        };

        if (curves[i].type == CurveType::kConic) {
          BL_PROPAGATE(find_on(curves[i].conic()));
        }
        else {
          BLPoint cubic[4];
          curve_to_cubic(curves[i], cubic);
          BL_PROPAGATE(find_on(cubic_ref(cubic)));
        }

        BL_PROPAGATE(_splits.append_data(allocator, found.data(), found.size()));
        entry.size = found.size();
      }

      entries.append_unsafe(entry);
    }
  }

  if (_splits.is_empty()) {
    return BL_SUCCESS;
  }

  // Vertices on a curve are shared with the parts that it's split into.
  ArenaVector<BLPoint> on_curves;
  BL_PROPAGATE(on_curves.reserve(allocator, _splits.size()));
  for (const VertexIndex::Split& split : _splits) {
    on_curves.append_unsafe(split.vertex);
  }
  quick_sort(on_curves.data(), on_curves.size(), compare_points);

  auto is_on_curve = [&](const BLPoint& p) noexcept -> bool {
    size_t index = lower_bound(on_curves.data(), on_curves.size(), p, is_lexicographically_less);
    return index < on_curves.size() && on_curves[index] == p;
  };

  for (uint32_t path_index = 0; path_index < kPathCount; path_index++) {
    Span<const Curve> curves = paths[path_index];
    for (size_t i = 0; i < curves.size(); i++) {
      Entry& entry = _entries[path_index][i];
      if (entry.size != 0 || curves[i].type == CurveType::kLine) {
        continue;
      }

      // Both are necessary.
      entry.is_start_shared = entry.is_start_shared || is_on_curve(curves[i].first());
      entry.is_end_shared = entry.is_end_shared || (entry.is_start_shared && is_on_curve(curves[i].last()));
    }
  }

  return BL_SUCCESS;
}

// bl::Geometry::SnapRound - PixelSet
// ==================================

//! Adds a pixel unless it's the same as the last one. Connected segments share an end point, so this skips almost half
//! of the pixels before they have to be sorted.
static BL_INLINE BLResult add_pixel(ArenaAllocator* allocator, ArenaVector<Pixel>& pixels, const Pixel& pixel) noexcept {
  if (!pixels.is_empty() && pixels.last() == pixel) {
    return BL_SUCCESS;
  }

  return pixels.append(allocator, pixel);
}

BLResult PixelSet::add_end_point(ArenaAllocator* allocator, const BLPoint& p) noexcept {
  BLPoint rounded = round_to_pixel(p);
  return add_pixel(allocator, rounded == p ? pins : magnets, Pixel{int64_t(rounded.x), int64_t(rounded.y)});
}

static BL_INLINE int compare_pixels(const Pixel& a, const Pixel& b) noexcept {
  if (a.x != b.x) {
    return a.x < b.x ? -1 : 1;
  }

  return int(a.y > b.y) - int(a.y < b.y);
}

void PixelSet::sort_and_prune() noexcept {
  quick_sort(magnets.data(), magnets.size(), compare_pixels);
  quick_sort(pins.data(), pins.size(), compare_pixels);

  size_t magnet_count = 0;
  for (size_t i = 0; i < magnets.size(); i++) {
    if (magnet_count == 0 || magnets[magnet_count - 1] != magnets[i]) {
      magnets[magnet_count++] = magnets[i];
    }
  }
  magnets.truncate(magnet_count);

  size_t pin_count = 0;
  size_t magnet_index = 0;
  for (size_t i = 0; i < pins.size(); i++) {
    Pixel pin = pins[i];
    while (magnet_index < magnet_count && compare_pixels(magnets[magnet_index], pin) < 0) {
      magnet_index++;
    }

    bool is_magnet = magnet_index < magnet_count && magnets[magnet_index] == pin;
    if (!is_magnet && (pin_count == 0 || pins[pin_count - 1] != pin)) {
      pins[pin_count++] = pin;
    }
  }
  pins.truncate(pin_count);
}

// bl::Geometry::SnapRound - TwinFinder
// ====================================

CurveRef CurvePart::ref_to_twin(const CurvePart& first, const CurveRef& other) const noexcept {
  const TimeRange& from = first.ref.range;
  const TimeRange& to = ref.range;

  // Equal times have to stay equal, so that what is connected stays that way.
  auto time_at = [&](double t) noexcept -> double {
    double part = (t - from.t0) / (from.t1 - from.t0);
    part = convert_time(part, first.time_ratio);
    part = ref.reversed ? 1.0 - part : part;
    part = convert_time(part, 1.0 / time_ratio);
    return lerp(to.t0, to.t1, part);
  };

  TimeRange range{time_at(other.range.t0), time_at(other.range.t1)};
  if (ref.reversed) {
    Internal::swap(range.t0, range.t1);
  }

  return CurveRef{ref.path_index, ref.curve_index, other.reversed, range};
}

//! Finds parts of curves that are equal, see `CurvePart`.
class TwinFinder {
public:
  BL_NONCOPYABLE(TwinFinder)

  //! First one of a group of twins, or a part that has none so far.
  struct FirstPart {
    //! Index of the `CurvePart`.
    uint32_t part_index;
    //! Index of the next one in the same bucket, or `kInvalidIndex`.
    uint32_t next;
    bool is_conic;
    //! Vertices as a cubic, in pixels.
    BLPoint vtx[4];
  };

  EdgeStore& _store;
  ArenaVector<FirstPart> _first_parts;
  //! Index of the last `FirstPart` of each bucket, by a hash of the pixels of its ends.
  ArenaVector<uint32_t> _buckets;

  BL_INLINE explicit TwinFinder(EdgeStore& store) noexcept
    : _store(store) {}

  //! Allocates memory for all parts of curves that may have a twin, so that `add_part()` can't fail.
  [[nodiscard]]
  BLResult init(const CurveSplits& splits) noexcept {
    size_t part_count = 0;
    for (const ArenaVector<CurveSplits::Entry>& entries : splits._entries) {
      for (const CurveSplits::Entry& entry : entries) {
        part_count += entry.may_have_twin() ? entry.size + 1u : size_t(0);
      }
    }

    if (part_count == 0) {
      return BL_SUCCESS;
    }

    if (BL_UNLIKELY(part_count >= kInvalidIndex)) {
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
    }

    size_t bucket_count = axl::align_up_power_of_2(part_count);
    BL_PROPAGATE(_store._curve_parts.reserve(_store._allocator, part_count));
    BL_PROPAGATE(_first_parts.reserve(_store._allocator, part_count));
    return _buckets.resize(_store._allocator, bucket_count, kInvalidIndex);
  }

  //! Always adds a `CurvePart`, without segments so far. Returns whether it needs any - not if it's a twin of an earlier
  //! one, which it's linked to.
  //!
  //! Twins are added too, as their curve has to be known later, and as they mark the gap that they leave between the
  //! segments of their own curve.
  BL_INLINE bool add_part(CubicRef part, const CurveRef& ref) noexcept { return add_part_as_cubic(part, ref, false, 1.0); }

  BL_INLINE bool add_part(ConicRef part, const CurveRef& ref) noexcept {
    BLPoint cubic[4] = { part.vtx[0], BLPoint(), BLPoint(), part.vtx[2] };
    conic_to_cubic(part.vtx[0], part.vtx[1], part.vtx[2], part.w, cubic[1], cubic[2]);
    return add_part_as_cubic(cubic_ref(cubic), ref, true, time_ratio_of(_store.curve_of(ref).conic(), ref.range));
  }

  //! Ends the last part that was added, after its segments.
  BL_INLINE void end_part() noexcept { _store._curve_parts.last().end_segment = uint32_t(_store._segments.size()); }

private:
  bool add_part_as_cubic(CubicRef part, const CurveRef& ref, bool is_conic, double time_ratio) noexcept {
    ArenaVector<CurvePart>& parts = _store._curve_parts;
    uint32_t index = uint32_t(parts.size());
    uint32_t segment_index = uint32_t(_store._segments.size());
    parts.append_unsafe(CurvePart{ref, segment_index, segment_index, index, time_ratio});

    FirstPart added;
    added.part_index = index;
    added.is_conic = is_conic;
    BLPoint reversed[4];
    for (size_t i = 0; i < 4; i++) {
      added.vtx[i] = _store._to_pixels(part.vtx[i]);
      reversed[3u - i] = added.vtx[i];
    }

    // Different curves can have the same ends, so the control points still have to be compared.
    uint32_t& bucket = _buckets[bucket_of(added.vtx)];
    for (uint32_t i = bucket; i != kInvalidIndex; i = _first_parts[i].next) {
      const FirstPart& first = _first_parts[i];
      if (first.is_conic != is_conic) {
        continue;
      }

      bool is_same = are_twins(first.vtx, added.vtx);

      if (is_same || are_twins(first.vtx, reversed)) {
        parts[index].ref.reversed = uint32_t(!is_same);
        Internal::swap(parts[index].next_twin, parts[first.part_index].next_twin);
        return false;
      }
    }

    added.next = bucket;
    bucket = uint32_t(_first_parts.size());
    _first_parts.append_unsafe(added);
    return true;
  }

  //! The same for all points that are equal, also for 0.0 and -0.0.
  static BL_INLINE uint64_t hash_of(const BLPoint& p) noexcept {
    uint64_t hash = std::bit_cast<uint64_t>(p.x + 0.0) * 0x9E3779B97F4A7C15u;
    hash = (hash ^ (hash >> 32)) + std::bit_cast<uint64_t>(p.y + 0.0);
    hash *= 0xD6E8FEB86659FD93u;
    return hash ^ (hash >> 32);
  }

  //! The same for both directions.
  BL_INLINE size_t bucket_of(const BLPoint* vtx) const noexcept {
    uint64_t hash = hash_of(round_to_pixel(vtx[0])) + hash_of(round_to_pixel(vtx[3]));
    return size_t(hash & uint64_t(_buckets.size() - 1u));
  }

  static BL_INLINE bool are_twins(const BLPoint* a, const BLPoint* b) noexcept {
    for (size_t i = 0; i < 4; i++) {
      if (!is_within_distance(a[i], b[i], kMaxTwinDistance)) {
        return false;
      }
    }
    return round_to_pixel(a[0]) == round_to_pixel(b[0]) && round_to_pixel(a[3]) == round_to_pixel(b[3]);
  }
};

// bl::Geometry::SnapRound - CurveSplitter
// =======================================

//! Approximates a cubic by two quads. They meet at the middle of the cubic.
static BL_INLINE void approximate_with_two_quads(CubicRef cubic, Quad<BLPoint>& a, Quad<BLPoint>& b) noexcept {
  BLPoint c0 = lerp(cubic.vtx[0], cubic.vtx[1], 0.75);
  BLPoint c1 = lerp(cubic.vtx[3], cubic.vtx[2], 0.75);
  BLPoint mid = lerp(c0, c1, 0.5);

  a = Quad<BLPoint>(cubic.vtx[0], c0, mid);
  b = Quad<BLPoint>(mid, c1, cubic.vtx[3]);
}

//! Returns how often to halve a cubic, so that two quads are close enough to each part.
//!
//! The error is proportional to the third difference of the vertices, which is the same all along the cubic. So it's as
//! large in both halves, and halving always divides it by 8.
static uint32_t cubic_depth(CubicRef cubic, double tolerance) noexcept {
  Quad<BLPoint> quad0;
  Quad<BLPoint> quad1;
  approximate_with_two_quads(cubic, quad0, quad1);

  // The error has to be measured inside of the halves, as the middle is exact. The largest one is at 2/3 of a half, and
  // it's 32/27 of the one measured here.
  double error0_sq = length_squared(cubic_evaluate_precise(cubic, 0.25), quad_evaluate_precise(quad_ref(quad0), 0.5));
  double error1_sq = length_squared(cubic_evaluate_precise(cubic, 0.75), quad_evaluate_precise(quad_ref(quad1), 0.5));

  double error_sq = bl_max(error0_sq, error1_sq);
  double tolerance_sq = Math::square(tolerance);

  uint32_t depth = 0;
  while (error_sq > tolerance_sq && depth < kMaxCubicDepth) {
    error_sq /= 64.0;
    depth++;
  }
  return depth;
}

//! Returns whether all vertices go in one direction, in both x and y. Then so do those of both halves, and of the quads
//! that approximate them.
static BL_INLINE bool is_control_polygon_monotonic(CubicRef cubic) noexcept {
  auto is_monotonic = [](double a, double b, double c, double d) noexcept {
    return (a <= b && b <= c && c <= d) || (a >= b && b >= c && c >= d);
  };
  return is_monotonic(cubic.vtx[0].x, cubic.vtx[1].x, cubic.vtx[2].x, cubic.vtx[3].x) &&
         is_monotonic(cubic.vtx[0].y, cubic.vtx[1].y, cubic.vtx[2].y, cubic.vtx[3].y);
}

//! Halves a cubic that has a depth of at least 1.
static BL_INLINE void split_monotonic_cubic(const MonotonicCubic& cubic, MonotonicCubic& a, MonotonicCubic& b) noexcept {
  cubic_split(cubic_ref(cubic.curve), cubic_out(a.curve), cubic_out(b.curve));
  a.depth = cubic.depth - 1u;
  b.depth = cubic.depth - 1u;
}

//! Returns whether all parts of a conic that are found by halving it are monotonic in x and y, which means that the control
//! point is between the ends. The quads that replace them have the same vertices.
static BL_INLINE bool is_monotonic_when_halved(ConicRef conic) noexcept {
  auto is_between = [](double a, double b, double c) noexcept { return (a <= b && b <= c) || (a >= b && b >= c); };
  return is_between(conic[0].x, conic[1].x, conic[2].x) &&
         is_between(conic[0].y, conic[1].y, conic[2].y);
}

//! Returns whether a conic is about `tolerance` away from the quad with the same vertices, or less.
static BL_INLINE bool is_conic_close_to_quad(ConicRef conic, double tolerance) noexcept {
  // The distance in the middle, times two as it's not always the largest one.
  double k = 0.5 * (conic.w - 1.0) / (conic.w + 1.0);
  BLPoint bend = (conic[0] - conic[1]) + (conic[2] - conic[1]);
  return magnitude_squared(bend * k) <= Math::square(tolerance);
}

//! Halves a conic that has a depth of at least 1.
static BL_INLINE void split_monotonic_conic(const MonotonicConic& conic, MonotonicConic& a, MonotonicConic& b) noexcept {
  conic_split(conic_ref(conic.curve), conic_out(a.curve), conic_out(b.curve));
  a.depth = conic.depth - 1u;
  b.depth = conic.depth - 1u;
}

//! Splits quads, cubics, and conics into monotonic ones and adds them to `EdgeStore`.
class CurveSplitter {
public:
  BL_NONCOPYABLE(CurveSplitter)

  EdgeStore& _store;
  uint32_t _path_index;
  uint32_t _curve_index;

  BL_INLINE CurveSplitter(EdgeStore& store, uint32_t path_index, uint32_t curve_index) noexcept
    : _store(store),
      _path_index(path_index),
      _curve_index(curve_index) {}

  [[nodiscard]]
  BLResult add_monotonic_quad(QuadRef quad, double t0, double t1) noexcept {
    if (quad[0] == quad[2]) {
      return BL_SUCCESS;
    }

    // However short it is, its end points may round to different pixels, and then leaving it out would be a gap.
    CurveRef ref = CurveRef::make(_path_index, _curve_index, TimeRange{t0, t1});
    return _store._add_segment(CurveType::kQuad, _store._to_pixels(quad[0]), quad[1] * _store._options.precision, _store._to_pixels(quad[2]), ref);
  }

  //! Adds a quad as 1 to 3 monotonic quads. `t0` and `t1` are its times in the curve it's part of.
  [[nodiscard]]
  BLResult add_quad(QuadRef quad, double t0, double t1) noexcept {
    // Start, up to one extremum per axis, and end.
    double splits[4] = { 0.0 };
    size_t count = 1;

    BLPoint num = quad[0] - quad[1];
    BLPoint den = quad[0] - 2.0 * quad[1] + quad[2];

    // An axis that changes linearly has no extremum. An epsilon would be too large for small curves.
    auto add_extremum = [&](double n, double d) noexcept {
      if (d == 0.0) {
        return;
      }

      double t = n / d;
      if (is_inner_time(t)) {
        splits[count++] = t;
      }
    };

    add_extremum(num.x, den.x);
    add_extremum(num.y, den.y);

    if (count == 1) {
      return add_monotonic_quad(quad, t0, t1);
    }

    if (count == 3) {
      if (splits[1] > splits[2]) {
        Internal::swap(splits[1], splits[2]);
      }

      if (splits[2] - splits[1] < kMinTimeStep) {
        count--;
      }
    }

    splits[count++] = 1.0;

    // Every part starts exactly where the last one ended, its own start may be rounded differently.
    BLPoint from = quad[0];
    double from_t = t0;

    for (size_t i = 0; i + 1 < count; i++) {
      Quad<BLPoint> part;
      quad_split_between(quad, quad_out(part), splits[i], splits[i + 1]);
      part = Quad<BLPoint>(from, part[1], part[2]);

      double to_t = time_in_curve(curve(), TimeRange{t0, t1}, splits[i + 1]);
      BL_PROPAGATE(add_monotonic_quad(quad_ref(part), from_t, to_t));

      from = part[2];
      from_t = to_t;
    }

    return BL_SUCCESS;
  }

  //! Splits large quads into pieces first. `start_t` and `end_t` are the times of `quad` in the curve it's part of.
  [[nodiscard]]
  BLResult add_large_quad(QuadRef quad, double start_t, double end_t) noexcept {
    double tolerance = _store._options.split_quad_tolerance;
    double diagonal_sq = quad_bounding_box_diagonal_squared(quad);

    if (diagonal_sq < Math::square(tolerance)) {
      return add_quad(quad, start_t, end_t);
    }

    // Clamp before the cast, huge quads don't fit into an integer.
    double split_count_d = Math::ceil(Math::sqrt(diagonal_sq) / tolerance);
    uint32_t split_count = uint32_t(bl_clamp(split_count_d, 2.0, kMaxQuadSplits));

    // Split what is left every time instead of the original quad, so the end of a piece is the start of the next one.
    Quad<BLPoint> rest(quad);
    double t0 = 0.0;

    for (uint32_t i = 1; i < split_count; i++) {
      double t1 = double(i) / double(split_count);

      Quad<BLPoint> piece;
      Quad<BLPoint> next;
      quad_split(quad_ref(rest), quad_out(piece), quad_out(next), (t1 - t0) / (1.0 - t0));

      BL_PROPAGATE(add_quad(quad_ref(piece), lerp(start_t, end_t, t0), lerp(start_t, end_t, t1)));

      rest = next;
      t0 = t1;
    }

    return add_quad(quad_ref(rest), lerp(start_t, end_t, t0), end_t);
  }

  //! Adds a cubic as parts that are monotonic in x and y - cubics where all vertices go in one direction, and quads
  //! where the cubic turns.
  //!
  //! All parts are found by halving. So the quads are the same, however much of a cubic is left to be split later.
  [[nodiscard]]
  BLResult add_cubic(const MonotonicCubic& cubic, double t0, double t1) noexcept {
    CubicRef curve = cubic_ref(cubic.curve);

    if (is_control_polygon_monotonic(curve)) {
      const BLPoint& p0 = curve.vtx[0];
      const BLPoint& p1 = curve.vtx[3];
      if (p0 == p1) {
        return BL_SUCCESS;
      }

      CurveRef ref = CurveRef::make(_path_index, _curve_index, TimeRange{t0, t1});
      return _store._add_cubic(cubic, _store._to_pixels(p0), _store._to_pixels(p1), ref);
    }

    double t_mid = (t0 + t1) * 0.5;
    if (cubic.depth > 0) {
      MonotonicCubic a;
      MonotonicCubic b;
      split_monotonic_cubic(cubic, a, b);

      BL_PROPAGATE(add_cubic(a, t0, t_mid));
      return add_cubic(b, t_mid, t1);
    }

    Quad<BLPoint> quad0;
    Quad<BLPoint> quad1;
    approximate_with_two_quads(curve, quad0, quad1);

    BL_PROPAGATE(add_quad(quad_ref(quad0), t0, t_mid));
    return add_quad(quad_ref(quad1), t_mid, t1);
  }

  //! Adds a conic as parts that are monotonic in x and y - conics that stay so when they are halved, and otherwise quads,
  //! once they are close enough.
  //!
  //! All parts are found by halving. So the quads are the same, however much of a conic is left to be split later.
  [[nodiscard]]
  BLResult add_conic(const MonotonicConic& conic, double t0, double t1) noexcept {
    ConicRef part = conic_ref(conic.curve);

    if (is_monotonic_when_halved(part)) {
      if (part[0] == part[2]) {
        return BL_SUCCESS;
      }

      CurveRef ref = CurveRef::make(_path_index, _curve_index, TimeRange{t0, t1});
      return _store._add_conic(conic, _store._to_pixels(part[0]), _store._to_pixels(part[2]), ref);
    }

    if (conic.depth == 0 || is_conic_close_to_quad(part, _store._options.simplify_tolerance)) {
      return add_quad(quad_ref(part.vtx), t0, t1);
    }

    MonotonicConic a;
    MonotonicConic b;
    split_monotonic_conic(conic, a, b);

    double t_mid = time_in_curve(curve(), TimeRange{t0, t1}, 0.5);
    BL_PROPAGATE(add_conic(a, t0, t_mid));
    return add_conic(b, t_mid, t1);
  }

  //! Adds the parts of a quad, cubic, or conic between `splits`. They start and end at the vertices, so that both round to the same
  //! pixel.
  //!
  //! `twins` is null if the curve can't have any, otherwise parts that have an earlier twin are left out.
  [[nodiscard]]
  BLResult add_curve(const Curve& curve, Span<const VertexIndex::Split> splits, TwinFinder* twins) noexcept {
    double t0 = 0.0;
    BLPoint from = curve.first();

    for (size_t i = 0; i <= splits.size(); i++) {
      bool is_last = i == splits.size();
      double t1 = is_last ? 1.0 : splits[i].t;
      BLPoint to = is_last ? curve.last() : splits[i].vertex;
      CurveRef ref = CurveRef::make(_path_index, _curve_index, TimeRange{t0, t1});

      if (curve.type == CurveType::kQuad) {
        Quad<BLPoint> part(curve.vtx[0], curve.vtx[1], curve.vtx[2]);
        if (!splits.is_empty()) {
          quad_split_between(quad_ref(curve.vtx), quad_out(part), t0, t1);
          part = Quad<BLPoint>(from, part[1], to);
        }

        bool is_needed = true;
        if (twins) {
          BLPoint cubic[4];
          cubic[0] = part[0];
          cubic[3] = part[2];
          quad_to_cubic(part[0], part[1], part[2], cubic[1], cubic[2]);
          is_needed = twins->add_part(cubic_ref(cubic), ref);
        }

        if (is_needed) {
          BL_PROPAGATE(add_large_quad(quad_ref(part), t0, t1));
        }
      }
      else if (curve.type == CurveType::kConic) {
        Conic<BLPoint> part(curve.vtx, curve.w);
        if (!splits.is_empty()) {
          conic_split_between(curve.conic(), conic_out(part), t0, t1);
          part.vtx[0] = from;
          part.vtx[2] = to;
        }

        if (!twins || twins->add_part(conic_ref(part), ref)) {
          BL_PROPAGATE(add_conic(MonotonicConic{part, kMaxConicDepth}, t0, t1));
        }
      }
      else {
        Cubic<BLPoint> part(curve.vtx[0], curve.vtx[1], curve.vtx[2], curve.vtx[3]);
        if (!splits.is_empty()) {
          cubic_split_between(cubic_ref(curve.vtx), cubic_out(part), t0, t1);
          part = Cubic<BLPoint>(from, part[1], part[2], to);
        }

        if (!twins || twins->add_part(cubic_ref(part), ref)) {
          uint32_t depth = cubic_depth(cubic_ref(part), _store._options.simplify_tolerance);
          BL_PROPAGATE(add_cubic(MonotonicCubic{part, depth}, t0, t1));
        }
      }

      if (twins) {
        twins->end_part();
      }

      t0 = t1;
      from = to;
    }

    return BL_SUCCESS;
  }

private:
  BL_INLINE const Curve& curve() const noexcept { return _store.curves_of(_path_index)[_curve_index]; }

  static BL_INLINE double quad_bounding_box_diagonal_squared(QuadRef quad) noexcept {
    BLBox box = quad_bounding_box(quad);
    return length_squared(BLPoint(box.x0, box.y0), BLPoint(box.x1, box.y1));
  }
};

// bl::Geometry::SnapRound - EdgeStore
// ===================================

static bool has_curves(Span<const Curve> curves) noexcept {
  for (size_t i = 0; i < curves.size(); i++) {
    if (curves[i].type != CurveType::kLine) {
      return true;
    }
  }
  return false;
}

BLResult EdgeStore::init(Span<const Curve> a, Span<const Curve> b) noexcept {
  BL_ASSERT(_segments.is_empty());

  _curves[0] = a;
  _curves[1] = b;

  // Only curves are split at vertices, so nothing looks for them if there are only lines.
  CurveSplits splits;
  TwinFinder twins(*this);
  if (has_curves(a) || has_curves(b)) {
    BL_PROPAGATE(splits.init(_allocator, a, b, _options.precision));
    BL_PROPAGATE(twins.init(splits));
  }

  BL_PROPAGATE(_segments.reserve(_allocator, a.size() + b.size()));
  for (uint32_t path_index = 0; path_index < kPathCount; path_index++) {
    BL_PROPAGATE(_add_curves(path_index, splits, twins));
  }

  return _create_chains();
}

BLResult EdgeStore::_add_curves(uint32_t path_index, const CurveSplits& splits, TwinFinder& twins) noexcept {
  Span<const Curve> curves = _curves[path_index];
  if (BL_UNLIKELY(curves.size() >= kInvalidIndex)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }

  for (size_t i = 0; i < curves.size(); i++) {
    const Curve& curve = curves[i];

    if (curve.type == CurveType::kLine) {
      // Compared before scaling, which can make different points equal.
      if (curve.vtx[0] != curve.vtx[1]) {
        BLPoint p0 = _to_pixels(curve.vtx[0]);
        BLPoint p1 = _to_pixels(curve.vtx[1]);
        BL_PROPAGATE(_add_segment(CurveType::kLine, p0, p1, p1, CurveRef::make(path_index, uint32_t(i))));
      }
      continue;
    }

    const CurveSplits::Entry& entry = splits.entry_of(path_index, i);
    TwinFinder* curve_twins = entry.may_have_twin() ? &twins : nullptr;
    BL_PROPAGATE(CurveSplitter(*this, path_index, uint32_t(i)).add_curve(curve, splits.splits_of(entry), curve_twins));
  }

  return BL_SUCCESS;
}

BLResult EdgeStore::_add_segment(CurveType type, const BLPoint& p0, const BLPoint& control, const BLPoint& p1, const CurveRef& ref, uint32_t stored_index) noexcept {
  if (BL_UNLIKELY(_segments.size() >= kInvalidIndex - 1u)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }
  return _segments.append(_allocator, Segment{type, stored_index, {p0, control, p1}, ref});
}

BLResult EdgeStore::_add_cubic(const MonotonicCubic& cubic, const BLPoint& p0, const BLPoint& p1, const CurveRef& ref) noexcept {
  // Every cubic has a segment, so its index fits if that of the segment does.
  uint32_t cubic_index = uint32_t(_cubics.size());
  BL_PROPAGATE(_cubics.append(_allocator, cubic));
  return _add_segment(CurveType::kCubic, p0, p1, p1, ref, cubic_index);
}

BLResult EdgeStore::_add_conic(const MonotonicConic& conic, const BLPoint& p0, const BLPoint& p1, const CurveRef& ref) noexcept {
  if (conic.depth == 0 || is_conic_close_to_quad(conic_ref(conic.curve), _options.simplify_tolerance)) {
    return _add_segment(CurveType::kQuad, p0, conic.curve[1] * _options.precision, p1, ref);
  }

  uint32_t conic_index = uint32_t(_conics.size());
  BL_PROPAGATE(_conics.append(_allocator, conic));
  return _add_segment(CurveType::kConic, p0, p1, p1, ref, conic_index);
}

//! Direction of a segment, per axis: -1, 0, or 1.
struct Direction {
  int x;
  int y;

  static BL_INLINE Direction of(const Segment& segment) noexcept {
    BLPoint d = segment.last() - segment.first();
    return Direction{int(d.x > 0.0) - int(d.x < 0.0), int(d.y > 0.0) - int(d.y < 0.0)};
  }

  //! Adds the next segment. Returns false, without a change, if that turns back.
  BL_INLINE bool join(const Direction& next) noexcept {
    if (x * next.x < 0 || y * next.y < 0) {
      return false;
    }

    x = x != 0 ? x : next.x;
    y = y != 0 ? y : next.y;
    return true;
  }
};

BLResult EdgeStore::_create_chains() noexcept {
  size_t segment_count = _segments.size();
  BL_PROPAGATE(_chains.reserve(_allocator, segment_count));

  // Halving a few curves should not have to move all of them.
  constexpr size_t kMinSpace = 64;
  BL_PROPAGATE(_pieces.reserve(_allocator, segment_count * 2u + kMinSpace));
  if (!_cubics.is_empty() || !_conics.is_empty()) {
    BL_PROPAGATE(_segments.reserve(_allocator, segment_count * 2u + kMinSpace));
    BL_PROPAGATE(_cubics.reserve(_allocator, _cubics.size() * 2u + kMinSpace));
  }
  if (!_conics.is_empty()) {
    BL_PROPAGATE(_conics.reserve(_allocator, _conics.size() * 2u + kMinSpace));
  }

  // The next curve part with twins, or the one that `first` is in. Those that are not the first one have no segments, but
  // chains must not go on over the gap that they leave.
  size_t part_index = 0;

  for (size_t first = 0, end = 0; first < segment_count; first = end) {
    while (part_index < _curve_parts.size() &&
           (_curve_parts[part_index].next_twin == part_index || _curve_parts[part_index].end_segment <= first)) {
      part_index++;
    }

    size_t limit = segment_count;
    bool is_in_part = false;
    if (part_index < _curve_parts.size()) {
      const CurvePart& part = _curve_parts[part_index];
      is_in_part = part.first_segment <= first;
      limit = is_in_part ? part.end_segment : part.first_segment;
    }

    const Segment& segment = _segments[first];
    Direction direction = Direction::of(segment);

    end = first + 1u;
    while (!segment.is_line() && end < limit) {
      const Segment& next = _segments[end];
      if (next.ref.path_index != segment.ref.path_index ||
          next.ref.curve_index != segment.ref.curve_index ||
          !direction.join(Direction::of(next))) {
        break;
      }
      end++;
    }

    uint32_t line_count = segment.is_line() ? 1u : 0u;
    Piece piece{segment.first(), _segments[end - 1u].last(), uint32_t(first), uint32_t(end), 0u, line_count, line_count, kInvalidIndex};
    _pieces.append_unsafe(piece);

    uint32_t path_mask = 1u << segment.ref.path_index;
    _chains.append_unsafe(Chain{path_mask, is_in_part ? uint32_t(part_index) : kInvalidIndex});
    BL_PROPAGATE(visit_twins(_chains.size() - 1u, [&](const CurvePart&, const CurvePart& twin) noexcept -> BLResult {
      path_mask |= 1u << twin.ref.path_index;
      return BL_SUCCESS;
    }));
    _chains.last().path_mask = path_mask;
  }

  return BL_SUCCESS;
}

CurveRef EdgeStore::ref_of(const Piece& piece) const noexcept {
  CurveRef ref = _segments[piece.first_segment].ref;

  if (piece.end_segment - piece.first_segment > 1u) {
    ref.range.t1 = _segments[piece.end_segment - 1u].ref.range.t1;
  }
  else if (piece.line_count > 1u) {
    double step = 1.0 / double(piece.line_count);
    TimeRange range = ref.range;

    if (piece.first_line > 0u) {
      ref.range.t0 = time_in_curve(curve_of(ref), range, double(piece.first_line) * step);
    }

    if (piece.end_line < piece.line_count) {
      ref.range.t1 = time_in_curve(curve_of(ref), range, double(piece.end_line) * step);
    }
  }

  return ref;
}

double EdgeStore::max_deviation(const Piece& piece) const noexcept {
  if (piece.is_line()) {
    return 0.0;
  }

  // Only for rounding errors, as ends are moved to the center of their pixel.
  constexpr double kMargin = 1e-6;

  if (piece.end_segment - piece.first_segment == 1u && _segments[piece.first_segment].type == CurveType::kQuad) {
    // Furthest in the middle. Parts of a quad only differ in their length.
    const BLPoint* vtx = _segments[piece.first_segment].vtx;
    double part = piece.line_count == 0u ? 1.0 : double(piece.end_line - piece.first_line) / double(piece.line_count);
    BLPoint bend = vtx[0] - vtx[1] * 2.0 + vtx[2];
    return 0.25 * part * part * magnitude(bend) + kMargin;
  }

  // Curves stay within their control points.
  BLPoint d = piece.p1 - piece.p0;
  // Times the length of the line.
  double furthest = 0.0;
  auto add = [&](const BLPoint& p) noexcept { furthest = bl_max(furthest, bl_abs(cross(d, p - piece.p0))); };

  for (uint32_t i = piece.first_segment; i < piece.end_segment; i++) {
    const Segment& segment = _segments[i];
    add(segment.last());

    if (segment.type == CurveType::kQuad) {
      add(segment.vtx[1]);
    }
    else if (segment.type == CurveType::kCubic) {
      const Cubic<BLPoint>& curve = _cubics[segment.stored_index].curve;
      add(curve[1] * _options.precision);
      add(curve[2] * _options.precision);
    }
    else if (segment.type == CurveType::kConic) {
      add(_conics[segment.stored_index].curve[1] * _options.precision);
    }
  }

  return furthest / magnitude(d) + kMargin;
}

//! Returns the number of lines, at uniform time steps, that approximate a quad.
static uint32_t flatten_step_count(QuadRef quad, double tolerance) noexcept {
  double acceleration_sq = magnitude_squared(quad[0] - 2.0 * quad[1] + quad[2]);
  if (acceleration_sq <= Math::square(kMinFlattenTolerance)) {
    return 1;
  }

  // A line over a time step `dt` is off by `|acceleration| * dt^2 / 4`.
  double max_step = Math::sqrt((4.0 * bl_max(tolerance, kMinFlattenTolerance)) / Math::sqrt(acceleration_sq));

  // Clamp before the cast, huge quads don't fit into an integer.
  return uint32_t(bl_clamp(Math::ceil(1.0 / max_step), 1.0, kMaxFlattenSteps));
}

//! Splits a reference to a part of `curve` where both halves of that part meet.
static BL_INLINE void halve_ref(const Curve& curve, const CurveRef& ref, CurveRef& a, CurveRef& b) noexcept {
  double t_mid = time_in_curve(curve, ref.range, 0.5);
  a = ref;
  b = ref;
  a.range.t1 = t_mid;
  b.range.t0 = t_mid;
}

BLResult EdgeStore::_halve_conic(Piece& piece, MonotonicConic conic) noexcept {
  CurveRef ref0;
  CurveRef ref1;
  const CurveRef& ref = _segments[piece.first_segment].ref;
  halve_ref(curve_of(ref), ref, ref0, ref1);

  MonotonicConic a;
  MonotonicConic b;
  split_monotonic_conic(conic, a, b);

  uint32_t first_segment = uint32_t(_segments.size());
  BLPoint middle = _to_pixels(b.curve[0]);
  BL_PROPAGATE(_add_conic(a, piece.p0, middle, ref0));
  BL_PROPAGATE(_add_conic(b, middle, piece.p1, ref1));

  piece.first_segment = first_segment;
  piece.end_segment = first_segment + 2u;
  return BL_SUCCESS;
}

BLResult EdgeStore::_halve_cubic(Piece& piece, MonotonicCubic cubic) noexcept {
  CurveRef ref0;
  CurveRef ref1;
  const CurveRef& ref = _segments[piece.first_segment].ref;
  halve_ref(curve_of(ref), ref, ref0, ref1);

  uint32_t first_segment = uint32_t(_segments.size());
  if (cubic.depth > 0) {
    MonotonicCubic a;
    MonotonicCubic b;
    split_monotonic_cubic(cubic, a, b);

    BLPoint middle = _to_pixels(b.curve[0]);
    BL_PROPAGATE(_add_cubic(a, piece.p0, middle, ref0));
    BL_PROPAGATE(_add_cubic(b, middle, piece.p1, ref1));
  }
  else {
    // Monotonic as well, see `is_control_polygon_monotonic()`.
    Quad<BLPoint> quad0;
    Quad<BLPoint> quad1;
    approximate_with_two_quads(cubic_ref(cubic.curve), quad0, quad1);

    BLPoint middle = _to_pixels(quad1[0]);
    BL_PROPAGATE(_add_segment(CurveType::kQuad, piece.p0, quad0[1] * _options.precision, middle, ref0));
    BL_PROPAGATE(_add_segment(CurveType::kQuad, middle, quad1[1] * _options.precision, piece.p1, ref1));
  }

  piece.first_segment = first_segment;
  piece.end_segment = first_segment + 2u;
  return BL_SUCCESS;
}

BLResult EdgeStore::_split_new_piece(uint32_t piece_index, bool& is_split) noexcept {
  is_split = false;

  Piece& piece = _pieces[piece_index];
  if (piece.is_line()) {
    return BL_SUCCESS;
  }

  if (piece.end_segment - piece.first_segment == 1u) {
    const Segment& segment = _segments[piece.first_segment];
    if (segment.type == CurveType::kCubic) {
      BL_PROPAGATE(_halve_cubic(piece, _cubics[segment.stored_index]));
    }
    else if (segment.type == CurveType::kConic) {
      BL_PROPAGATE(_halve_conic(piece, _conics[segment.stored_index]));
    }
  }

  Piece first = piece;
  Piece second = piece;
  uint32_t segment_count = piece.end_segment - piece.first_segment;

  if (segment_count > 1u) {
    uint32_t middle = piece.first_segment + segment_count / 2u;
    first.end_segment = middle;
    second.first_segment = middle;
    first.p1 = _segments[middle - 1u].last();
  }
  else {
    QuadRef quad = quad_ref(_segments[piece.first_segment].vtx);
    if (piece.line_count == 0u) {
      piece.line_count = flatten_step_count(quad, _options.flatten_tolerance);
      piece.end_line = piece.line_count;
      if (piece.is_line()) {
        return BL_SUCCESS;
      }

      first = piece;
      second = piece;
    }

    uint32_t middle = piece.first_line + (piece.end_line - piece.first_line) / 2u;
    first.end_line = middle;
    second.first_line = middle;
    first.p1 = snap_to_pin(quad_evaluate_precise(quad, double(middle) * (1.0 / double(piece.line_count))));
  }
  second.p0 = first.p1;

  size_t halves = _pieces.size();
  if (BL_UNLIKELY(halves >= kInvalidIndex - 2u)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }

  piece.halves = uint32_t(halves);
  BL_PROPAGATE(_pieces.append(_allocator, first));
  BL_PROPAGATE(_pieces.append(_allocator, second));

  is_split = true;
  return BL_SUCCESS;
}

BLResult EdgeStore::_create_parts() noexcept {
  BL_PROPAGATE(_parts.reserve(_allocator, _pieces.size()));
  BL_PROPAGATE(_part_ranges.reserve(_allocator, chain_count()));

  for (size_t i = 0; i < chain_count(); i++) {
    size_t start = _parts.size();
    BL_PROPAGATE(_visit_pieces(uint32_t(i), [&](const Piece& piece, uint32_t piece_index) noexcept -> BLResult {
      _parts.append_unsafe(Part{piece.p0, piece.p1, piece_index, piece_index});
      return BL_SUCCESS;
    }));
    _part_ranges.append_unsafe(PartRange{start, _parts.size() - start});
  }

  return BL_SUCCESS;
}

BLResult EdgeStore::_add_end_points() noexcept {
  for (size_t i = 0; i < chain_count(); i++) {
    BL_PROPAGATE(_pixels.add_end_point(_allocator, _pieces[i].p0));
    for (const Part& part : parts_of(i)) {
      BL_PROPAGATE(_pixels.add_end_point(_allocator, part.p1));
    }
  }

  return BL_SUCCESS;
}

// bl::Geometry::SnapRound - Intersections
// =======================================

//! Finds the point where two lines cross.
//!
//! Only meant for finding pixels to split at. All end points are pixels already, so crossings at or very near an end
//! point may be missed. For the same reason parallel lines never cross, even if they overlap.
static bool intersect_lines(const BLPoint& a0, const BLPoint& a1, const BLPoint& b0, const BLPoint& b1, BLPoint& out) noexcept {
  // These can only meet at the shared end point, or overlap.
  if (a0 == b0 || a0 == b1 || a1 == b0 || a1 == b1) {
    return false;
  }

  // Written so that NaN is rejected as well.
  auto crossing_time = [](double area0, double area1, double& t) noexcept {
    double den = area1 - area0;
    if (bl_abs(den) <= kParallelEpsilon) {
      return false;
    }

    t = -area0 / den;
    return t >= 0.0 && t <= 1.0;
  };

  double t;
  if (!crossing_time(signed_area(b0, b1, a0), signed_area(b0, b1, a1), t)) {
    return false;
  }

  double u;
  if (!crossing_time(signed_area(a0, a1, b0), signed_area(a0, a1, b1), u)) {
    return false;
  }

  out = lerp(lerp(a0, a1, t), lerp(b0, b1, u), 0.5);
  return true;
}

//! Returns whether two boxes are at most `gap` apart in both x and y.
static BL_INLINE bool is_within_gap(const BLBox& a, const BLBox& b, double gap) noexcept {
  return a.x0 - b.x1 <= gap && b.x0 - a.x1 <= gap && a.y0 - b.y1 <= gap && b.y0 - a.y1 <= gap;
}

static BL_INLINE BLBox piece_bounding_box(const Piece& piece) noexcept { return box_from_corners(piece.p0, piece.p1); }

static BL_INLINE double manhattan_length(const BLPoint& v) noexcept { return bl_abs(v.x) + bl_abs(v.y); }

//! Line that replaces several connected ones, along with the area in between. They all go in the same direction, so the
//! ends are also the bounds.
class JoinedLine {
public:
  BLPoint _p0;
  BLPoint _p1;
  BLBox _box;

  //! Normal of the line, as long as the line itself.
  BLPoint _normal;
  //! Range of the distances of all points to the line, times its length.
  double _low = 0.0;
  double _high = 0.0;

  BL_INLINE JoinedLine(const BLPoint* points, size_t count) noexcept
    : _p0(points[0]),
      _p1(points[count - 1u]),
      _box(box_from_corners(_p0, _p1)),
      _normal(_p0.y - _p1.y, _p1.x - _p0.x) {
    for (size_t i = 1; i + 1u < count; i++) {
      double d = dot(_normal, points[i] - _p0);
      _low = bl_min(_low, d);
      _high = bl_max(_high, d);
    }
  }

  //! Returns whether the bounds are within `gap` of those from `q0` to `q1`.
  BL_INLINE bool is_near_bounds(const BLPoint& q0, const BLPoint& q1, double gap) const noexcept {
    return is_within_gap(box_from_corners(q0, q1), _box, gap);
  }

  //! Finds the range of `parts` that can be within `gap`. The chain goes in `direction`, and so do all of its parts.
  BL_INLINE void find_near(Span<const Part> parts, const BLPoint& direction, double gap, size_t& start_out, size_t& end_out) const noexcept {
    // Along the axis where fewer are likely to be near.
    bool is_x = bl_abs(_normal.y) >= bl_abs(_normal.x);
    double BLPoint::*axis = is_x ? &BLPoint::x : &BLPoint::y;

    double sign = direction.*axis >= 0.0 ? 1.0 : -1.0;
    double axis_min = is_x ? _box.x0 : _box.y0;
    double axis_max = is_x ? _box.x1 : _box.y1;
    double from = (sign > 0.0 ? axis_min : -axis_max) - gap;
    double to = (sign > 0.0 ? axis_max : -axis_min) + gap;

    size_t start = lower_bound(parts.data(), parts.size(), from, [&](const Part& part, double value) noexcept -> bool {
      return sign * (part.p1.*axis) < value;
    });
    start_out = start;
    end_out = start + lower_bound(parts.data() + start, parts.size() - start, to, [&](const Part& part, double value) noexcept -> bool {
      return sign * (part.p0.*axis) <= value;
    });
  }

  //! Returns whether the area is further than `gap` from a line, in x or y. Can miss that at the corners.
  bool is_apart(const BLPoint& q0, const BLPoint& q1, double gap) const noexcept {
    if (!is_near_bounds(q0, q1, gap)) {
      return true;
    }

    double d0 = dot(_normal, q0 - _p0);
    double d1 = dot(_normal, q1 - _p0);
    double reach = gap * manhattan_length(_normal);
    if (bl_min(d0, d1) - _high > reach || _low - bl_max(d0, d1) > reach) {
      return true;
    }

    // The same with the normal of the other line.
    BLPoint normal(q0.y - q1.y, q1.x - q0.x);
    double length_sq = magnitude_squared(_normal);
    if (length_sq == 0.0) {
      return false;
    }

    double e0 = dot(normal, _p0 - q0);
    double e1 = dot(normal, _p1 - q0);
    double scale = dot(normal, _normal) / length_sq;
    double low = bl_min(_low * scale, _high * scale);
    double high = bl_max(_low * scale, _high * scale);
    double other_reach = gap * manhattan_length(normal);
    return bl_min(e0, e1) + low > other_reach || bl_max(e0, e1) + high < -other_reach;
  }
};

//! Finds where chains cross, also those of the same path, and adds the pixels of these points as magnets. This is the
//! first step of snap rounding. Nothing is rounded or cut at the crossings yet, see `EdgeStore::create_sweep_events()`.
//!
//! Flattening all curves first would create many lines that are not close to anything. So this does both at the same time:
//!
//!   1. A sweep line from left to right finds the chains with bounds that are close to each other.
//!   2. Those are halved until each piece is either a single line, or far enough from the other chain. Only single lines
//!      are intersected.
//!   3. Halving leaves more pieces than needed, so they are joined again where a straight line is still far enough from
//!      everything else.
//!
//! Far enough means that no pixel of one chain can touch a line of the other, which would then be split where the curve is
//! not. Different paths have to be further apart, as removing slivers compares the points of both sides.
//!
//! Chains of the same path that meet at a vertex and leave it in opposite directions can't cross anywhere else. They are
//! only split where a point of one is close to the other, or every vertex of a smooth outline would be surrounded by tiny
//! lines.
class IntersectionFinder {
public:
  BL_NONCOPYABLE(IntersectionFinder)

  //! Refers to no junction.
  static inline constexpr size_t kNoJunction = SIZE_MAX;

  //! Left or right end of a chain. As small as possible, to sort them fast.
  struct EndPoint {
    double x;
    uint32_t chain_index;
    bool is_left;
  };

  //! Chain that crosses the sweep line, with its vertical bounds.
  struct ActiveChain {
    double y0;
    double y1;
    uint32_t chain_index;
  };

  //! Where two chains of a path meet, and leave in opposite directions.
  struct Junction {
    uint32_t a;
    uint32_t b;
    BLPoint p;
  };

  //! Chain that is close to another one.
  struct Neighbor {
    //! The chain that this is a neighbor of.
    uint32_t chain_index;
    uint32_t other_index;
    //! How far to stay away from it.
    double gap;
    //! Index of the junction between them, or `kNoJunction`.
    size_t junction_index;
  };

  EdgeStore& _store;
  ArenaAllocator* _allocator;

  ArenaVector<Neighbor> _neighbors;
  ArenaVector<Junction> _junctions;
  //! Only reused to not allocate it again.
  ArenaVector<BLPoint> _points;

  BL_INLINE explicit IntersectionFinder(EdgeStore& store) noexcept
    : _store(store),
      _allocator(store._allocator) {}

  [[nodiscard]]
  BLResult run() noexcept {
    ArenaVector<EndPoint> queue;
    BL_PROPAGATE(create_queue(queue));

    // In no particular order, so that adding and removing is fast.
    ArenaVector<ActiveChain> active;
    // Index into `active` by chain, only valid if it's active.
    ArenaVector<uint32_t> active_indexes;
    BL_PROPAGATE(active_indexes.resize(_allocator, _store.chain_count(), 0u));

    // This goes over all active chains every single time, which is slow if there are thousands.
    for (const EndPoint& end_point : queue) {
      uint32_t chain_index = end_point.chain_index;

      if (end_point.is_left) {
        BLBox box = piece_bounding_box(piece(chain_index));
        double y0 = box.y0;
        double y1 = box.y1 + kMinGapBetweenPaths;

        for (const ActiveChain& other : active) {
          // Both cross the sweep line, so they always overlap in x.
          if (y0 < other.y1 && other.y0 < y1) {
            BL_PROPAGATE(find_crossings(chain_index, other.chain_index));
          }
        }

        active_indexes[chain_index] = uint32_t(active.size());
        BL_PROPAGATE(active.append(_allocator, ActiveChain{y0, y1, chain_index}));
      }
      else {
        // Remove it by moving the last one to its place.
        uint32_t active_index = active_indexes[chain_index];
        ActiveChain last = active.last();
        active[active_index] = last;
        active_indexes[last.chain_index] = active_index;
        active.truncate(active.size() - 1u);
      }
    }

    // Splitting a chain adds points, which can be close to the next one.
    bool is_split;
    do {
      is_split = false;
      for (const Junction& junction : _junctions) {
        BL_PROPAGATE(separate(junction, is_split));
      }
    } while (is_split);

    BL_PROPAGATE(_store._create_parts());
    return join_parts();
  }

private:
  BL_INLINE const Piece& piece(uint32_t piece_index) const noexcept { return _store._pieces[piece_index]; }

  [[nodiscard]]
  BLResult create_queue(ArenaVector<EndPoint>& queue) const noexcept {
    size_t chain_count = _store.chain_count();
    BL_PROPAGATE(queue.reserve(_allocator, chain_count * 2u));

    // First all left end points and then all others, both sorted by chain. Radix sort relies on this, as it keeps the order
    // of those with the same x.
    for (size_t i = 0; i < chain_count; i++) {
      const Piece& chain = piece(uint32_t(i));
      queue.append_unsafe(EndPoint{bl_min(chain.p0.x, chain.p1.x), uint32_t(i), true});
    }

    // Chains stay active for a bit longer, to also find those that are only close.
    for (size_t i = 0; i < chain_count; i++) {
      const Piece& chain = piece(uint32_t(i));
      queue.append_unsafe(EndPoint{bl_max(chain.p0.x, chain.p1.x) + kMinGapBetweenPaths, uint32_t(i), false});
    }

    if (queue.size() >= kMinRadixSortSize) {
      return radix_sort(_allocator, queue, [](const EndPoint& end_point) noexcept -> uint64_t {
        // Integers with the same order as the doubles, adding zero changes -0 to 0.
        constexpr uint64_t kSign = uint64_t(1) << 63;
        uint64_t bits = std::bit_cast<uint64_t>(end_point.x + 0.0);
        return (bits & kSign) != 0u ? ~bits : bits | kSign;
      });
    }

    quick_sort(queue.data(), queue.size(), [](const EndPoint& a, const EndPoint& b) noexcept -> int {
      if (a.x != b.x) {
        return a.x < b.x ? -1 : 1;
      }

      if (a.is_left != b.is_left) {
        return a.is_left ? -1 : 1;
      }

      return int(a.chain_index > b.chain_index) - int(a.chain_index < b.chain_index);
    });

    return BL_SUCCESS;
  }

  //! Finds the point that both chains start or end at, if they are in different quadrants around it. So they can't meet
  //! anywhere else.
  static bool find_junction(const Piece& a, const Piece& b, BLPoint& out) noexcept {
    const BLPoint* a_ends[2] = { &a.p0, &a.p1 };
    const BLPoint* b_ends[2] = { &b.p0, &b.p1 };

    for (size_t i = 0; i < 2; i++) {
      for (size_t k = 0; k < 2; k++) {
        const BLPoint& p = *a_ends[i];
        if (p != *b_ends[k]) {
          continue;
        }

        BLPoint da = *a_ends[1u - i] - p;
        BLPoint db = *b_ends[1u - k] - p;
        if ((da.x < 0.0 && db.x > 0.0) || (da.x > 0.0 && db.x < 0.0) ||
            (da.y < 0.0 && db.y > 0.0) || (da.y > 0.0 && db.y < 0.0)) {
          out = p;
          return true;
        }
      }
    }

    return false;
  }

  //! Returns whether `other` stays further than `gap` away from the straight line that `piece` is on or next to, all of
  //! it on the same side.
  bool is_beside(const Piece& piece, const Piece& other, double gap) const noexcept {
    // Distances are times the length of the line.
    BLPoint d = piece.p1 - piece.p0;
    double from = cross(d, other.p0 - piece.p0);
    double to = cross(d, other.p1 - piece.p0);
    double distance = bl_min(bl_abs(from), bl_abs(to)) - gap * manhattan_length(d);

    // Most are, so don't look at the curves for them.
    if (distance <= 0.0 || (from > 0.0) != (to > 0.0)) {
      return false;
    }

    double deviation = _store.max_deviation(piece) + _store.max_deviation(other);
    return distance * distance > deviation * deviation * magnitude_squared(d);
  }

  //! Returns whether two pieces can be within `gap` of each other. Long diagonal ones have large bounds, but are not
  //! close to most of what is inside of them.
  //!
  //! Only looks along `b`, so that should not be the one that was just halved. Also looking along `a` rarely finds more,
  //! and takes longer where outlines are almost equal.
  BL_INLINE bool are_close(const Piece& a, const BLBox& a_box, const Piece& b, const BLBox& b_box, double gap) const noexcept {
    return is_within_gap(a_box, b_box, gap) && !is_beside(b, a, gap);
  }

  //! Finds all crossings of two chains.
  [[nodiscard]]
  BLResult find_crossings(uint32_t a, uint32_t b) noexcept {
    const Piece& chain_a = piece(a);
    const Piece& chain_b = piece(b);

    if (chain_a.is_line() && chain_b.is_line()) {
      return add_line_intersection(chain_a, chain_b);
    }

    // Twins make them part of both paths.
    bool is_same_path = _store.path_mask_of(a) == _store.path_mask_of(b);
    double gap = is_same_path ? kMinGap : kMinGapBetweenPaths;
    BLBox a_box = piece_bounding_box(chain_a);
    BLBox b_box = piece_bounding_box(chain_b);

    if (!are_close(chain_a, a_box, chain_b, b_box, gap)) {
      return BL_SUCCESS;
    }

    size_t junction_index = kNoJunction;
    BLPoint p;
    if (is_same_path && find_junction(chain_a, chain_b, p)) {
      junction_index = _junctions.size();
      BL_PROPAGATE(_junctions.append(_allocator, Junction{a, b, p}));
    }

    // Only for `join_parts()`, and a single line has nothing to join.
    if (!chain_a.is_line()) {
      BL_PROPAGATE(_neighbors.append(_allocator, Neighbor{a, b, gap, junction_index}));
    }
    if (!chain_b.is_line()) {
      BL_PROPAGATE(_neighbors.append(_allocator, Neighbor{b, a, gap, junction_index}));
    }

    return junction_index == kNoJunction ? intersect_pieces(a, a_box, b, b_box, gap) : BLResult(BL_SUCCESS);
  }

  //! Finds all crossings of two pieces that are within `gap` of each other. Splits them until every part is either a
  //! single line, or further away than that from all parts of the other one.
  [[nodiscard]]
  BLResult intersect_pieces(uint32_t a, const BLBox& a_box, uint32_t b, const BLBox& b_box, double gap) noexcept {
    // Halve the longest one if it's not a single line, otherwise the other one.
    bool split_a = size_of(a_box) >= size_of(b_box);
    bool is_split;
    BL_PROPAGATE(_store.split_piece(split_a ? a : b, is_split));

    if (!is_split) {
      split_a = !split_a;
      BL_PROPAGATE(_store.split_piece(split_a ? a : b, is_split));
    }

    if (!is_split) {
      return is_within_gap(a_box, b_box, 0.0) ? add_line_intersection(piece(a), piece(b)) : BLResult(BL_SUCCESS);
    }

    uint32_t halves = piece(split_a ? a : b).halves;
    uint32_t other = split_a ? b : a;
    const BLBox& other_box = split_a ? b_box : a_box;

    for (uint32_t half = halves; half < halves + 2u; half++) {
      BLBox box = piece_bounding_box(piece(half));
      if (are_close(piece(half), box, piece(other), other_box, gap)) {
        BL_PROPAGATE(intersect_pieces(half, box, other, other_box, gap));
      }
    }

    return BL_SUCCESS;
  }

  static BL_INLINE double size_of(const BLBox& box) noexcept { return bl_max(box.x1 - box.x0, box.y1 - box.y0); }

  [[nodiscard]]
  BL_INLINE BLResult add_line_intersection(const Piece& a, const Piece& b) noexcept {
    BLPoint p;
    if (!intersect_lines(a.p0, a.p1, b.p0, b.p1, p)) {
      return BL_SUCCESS;
    }

    BLPoint rounded = round_to_pixel(p);
    return add_pixel(_allocator, _store._pixels.magnets, Pixel{int64_t(rounded.x), int64_t(rounded.y)});
  }

  //! Splits both chains where a point of one is close to a line of the other. Sets `is_split` if it did.
  [[nodiscard]]
  BLResult separate(const Junction& junction, bool& is_split) noexcept {
    BLPoint pixel = round_to_pixel(junction.p);

    for (uint32_t i = 0; i < 2; i++) {
      uint32_t from = i == 0 ? junction.a : junction.b;
      uint32_t to = i == 0 ? junction.b : junction.a;
      BLBox box = piece_bounding_box(piece(to));

      _points.clear();
      BL_PROPAGATE(_store._visit_pieces(from, [&](const Piece& part, uint32_t) noexcept -> BLResult {
        const BLPoint ends[2] = { part.p0, part.p1 };
        for (const BLPoint& p : ends) {
          // Consecutive parts share a point.
          if (!_points.is_empty() && _points.last() == p) {
            continue;
          }

          // Both chains have a vertex in the pixel of the junction.
          if (is_within_gap(box, box_from_corners(p, p), kMinGap) && round_to_pixel(p) != pixel) {
            BL_PROPAGATE(_points.append(_allocator, p));
          }
        }
        return BL_SUCCESS;
      }));

      for (const BLPoint& p : _points) {
        BL_PROPAGATE(split_near(to, p, is_split));
      }
    }

    return BL_SUCCESS;
  }

  //! Splits all parts of a piece that are close to `p`. Sets `is_split` if any of them was not split before.
  [[nodiscard]]
  BLResult split_near(uint32_t piece_index, const BLPoint& p, bool& is_split) noexcept {
    if (!is_within_gap(piece_bounding_box(piece(piece_index)), box_from_corners(p, p), kMinGap)) {
      return BL_SUCCESS;
    }

    bool is_new = piece(piece_index).halves == kInvalidIndex;
    bool has_halves;
    BL_PROPAGATE(_store.split_piece(piece_index, has_halves));
    if (!has_halves) {
      return BL_SUCCESS;
    }

    is_split |= is_new;
    uint32_t halves = piece(piece_index).halves;
    BL_PROPAGATE(split_near(halves, p, is_split));
    return split_near(halves + 1u, p, is_split);
  }

  //! Halving leaves a trail of ever smaller pieces towards everything that is close. Joins those that a single line can
  //! replace - nothing else may be between it and the lines that it replaces, or within the gap around that.
  [[nodiscard]]
  BLResult join_parts() noexcept {
    size_t count = 0;
    for (size_t i = 0; i < _neighbors.size(); i++) {
      if (_store.parts_of(_neighbors[i].chain_index).size() >= 2u) {
        _neighbors[count++] = _neighbors[i];
      }
    }
    _neighbors.truncate(count);

    if (count == 0) {
      return BL_SUCCESS;
    }

    // Counting sort by chain, all starts are one chain ahead until all neighbors are placed.
    size_t chain_count = _store.chain_count();
    ArenaVector<size_t> starts;
    ArenaVector<Neighbor> sorted;
    BL_PROPAGATE(starts.resize(_allocator, chain_count + 2u, 0u));
    BL_PROPAGATE(sorted.resize(_allocator, count, Neighbor{}));

    for (const Neighbor& neighbor : _neighbors) {
      starts[size_t(neighbor.chain_index) + 2u]++;
    }
    for (size_t i = 1; i < starts.size(); i++) {
      starts[i] += starts[i - 1];
    }
    for (const Neighbor& neighbor : _neighbors) {
      sorted[starts[size_t(neighbor.chain_index) + 1u]++] = neighbor;
    }

    for (size_t i = 0; i < chain_count; i++) {
      Neighbor* neighbors = sorted.data() + starts[i];
      size_t size = starts[i + 1] - starts[i];
      if (size == 0) {
        continue;
      }

      quick_sort(neighbors, size, [](const Neighbor& a, const Neighbor& b) noexcept -> int {
        return int(a.other_index > b.other_index) - int(a.other_index < b.other_index);
      });
      BL_PROPAGATE(join_parts_of(uint32_t(i), Span<const Neighbor>(neighbors, size)));
    }

    return BL_SUCCESS;
  }

  [[nodiscard]]
  BLResult join_parts_of(uint32_t chain_index, Span<const Neighbor> neighbors) noexcept {
    EdgeStore::PartRange& range = _store._part_ranges[chain_index];
    Part* parts = _store._parts.data() + range.start;
    size_t part_count = range.size;

    _points.clear();
    BL_PROPAGATE(_points.reserve(_allocator, part_count + 1u));
    _points.append_unsafe(parts[0].p0);
    for (size_t i = 0; i < part_count; i++) {
      _points.append_unsafe(parts[i].p1);
    }

    // What was in the way is most likely also in the way of the next one.
    Obstacle last_obstacle{0, 0};

    // Single lines are already close to something. If that goes on for long, as with outlines that are almost equal,
    // joining them always fails. So skip more of them after every failure.
    size_t failure_count = 0;
    size_t skip_count = 0;
    size_t count = 0;

    for (size_t first = 0, last = 0; first < part_count; first = last + 1u) {
      last = first;

      bool are_single = first + 1u < part_count && is_single_line(parts[first]) && is_single_line(parts[first + 1u]);
      if (are_single && skip_count > 0) {
        skip_count--;
      }
      else {
        while (last + 1u < part_count && last - first + 1u < kMaxJoinedParts &&
               can_join(JoinedLine(_points.data() + first, last - first + 3u), neighbors, last_obstacle)) {
          last++;
        }

        failure_count = are_single && last == first ? failure_count + 1u : 0u;
        skip_count = bl_min(failure_count, kMaxSkippedParts);
      }

      // Neighbors have to see this from now on.
      parts[count++] = Part{_points[first], _points[last + 1u], parts[first].first_piece, parts[last].last_piece};
    }

    range.size = count;
    return BL_SUCCESS;
  }

  //! Part of a neighbor.
  struct Obstacle {
    size_t neighbor_index;
    size_t part_index;
  };

  BL_INLINE bool is_single_line(const Part& part) const noexcept {
    return part.first_piece == part.last_piece && piece(part.first_piece).is_line();
  }

  bool is_apart(const JoinedLine& line, const Neighbor& neighbor, const Part& other) const noexcept {
    if (neighbor.junction_index == kNoJunction) {
      return line.is_apart(other.p0, other.p1, neighbor.gap);
    }

    // They can't cross, but no point may be close to the line. Both have one in the pixel of the junction.
    BLPoint pixel = round_to_pixel(_junctions[neighbor.junction_index].p);
    return (round_to_pixel(other.p0) == pixel || line.is_apart(other.p0, other.p0, neighbor.gap)) &&
           (round_to_pixel(other.p1) == pixel || line.is_apart(other.p1, other.p1, neighbor.gap));
  }

  //! Returns whether `line` can replace what it was made of. Tries `obstacle` first, and changes it to what is in the
  //! way.
  bool can_join(const JoinedLine& line, Span<const Neighbor> neighbors, Obstacle& obstacle) const noexcept {
    const Neighbor& last = neighbors[obstacle.neighbor_index];
    if (!is_apart(line, last, _store.parts_of(last.other_index)[obstacle.part_index])) {
      return false;
    }

    for (size_t i = 0; i < neighbors.size(); i++) {
      const Neighbor& neighbor = neighbors[i];
      const Piece& whole = piece(neighbor.other_index);
      if (!line.is_near_bounds(whole.p0, whole.p1, neighbor.gap)) {
        continue;
      }

      Span<const Part> others = _store.parts_of(neighbor.other_index);
      size_t start;
      size_t end;
      line.find_near(others, whole.p1 - whole.p0, neighbor.gap, start, end);

      for (size_t k = start; k < end; k++) {
        if (!is_apart(line, neighbor, others[k])) {
          obstacle = Obstacle{i, k};
          return false;
        }
      }
    }

    return true;
  }
};

BLResult EdgeStore::add_intersections() noexcept {
  BL_PROPAGATE(IntersectionFinder(*this).run());
  BL_PROPAGATE(_add_end_points());
  _pixels.sort_and_prune();
  return BL_SUCCESS;
}

// bl::Geometry::SnapRound - PixelIndex
// ====================================

//! Finds the pixels near a line.
//!
//! Pixels are put in columns, and sorted by y in each column. In every column that a line passes through, it only has to
//! look at the y range that it has there. Looking at its whole bounding box is much slower for long diagonal lines.
//!
//! Columns are divided into rows, to find the start of a y range fast. Most lines are short, so finding their pixels
//! takes longer than visiting them.
class PixelIndex {
public:
  BL_NONCOPYABLE(PixelIndex)

  struct Item {
    BLPoint p;
    //! It's a magnet otherwise.
    bool is_pin;
  };

  //! Divides a range into bands of the same size - as many as there would be pixels in each, if all bands had the same
  //! number of them.
  struct Bands {
    double min = 0.0;
    double size = 1.0;
    double inverse_size = 1.0;
    double last = 0.0;

    BL_INLINE void init(double min_value, double max_value, size_t pixel_count) noexcept {
      min = min_value;
      size = bl_max(1.0, Math::ceil((max_value - min_value + 1.0) / Math::sqrt(double(pixel_count))));
      inverse_size = 1.0 / size;
      last = (max_value - min_value) * inverse_size;
    }

    BL_INLINE size_t count() const noexcept { return size_t(last) + 1u; }
    BL_INLINE double start_of(size_t index) const noexcept { return min + size * double(index); }

    //! Returns the band that contains `value`, or the closest one. Never decreases if `value` increases, which matters
    //! more than rounding at the borders.
    BL_INLINE size_t index_of(double value) const noexcept {
      return size_t(int64_t(bl_clamp((value - min) * inverse_size, 0.0, last)));
    }
  };

  //! Sorted by cell, then by y.
  ArenaVector<Item> _items;
  //! Index of the first item of each cell, and the end.
  ArenaVector<size_t> _starts;
  Bands _columns;
  Bands _rows;

  BL_INLINE PixelIndex() noexcept {}

  //! No pixel can be in `pixels` twice.
  [[nodiscard]]
  BLResult init(ArenaAllocator* allocator, const PixelSet& pixels) noexcept {
    size_t count = pixels.magnets.size() + pixels.pins.size();
    if (count == 0) {
      return BL_SUCCESS;
    }

    auto for_each = [&](auto&& f) noexcept {
      for (const Pixel& pixel : pixels.magnets) {
        f(Item{BLPoint(double(pixel.x), double(pixel.y)), false});
      }

      for (const Pixel& pixel : pixels.pins) {
        f(Item{BLPoint(double(pixel.x), double(pixel.y)), true});
      }
    };

    BLBox box(Math::inf<double>(), Math::inf<double>(), -Math::inf<double>(), -Math::inf<double>());
    for_each([&](const Item& item) noexcept { bound(box, item.p); });

    _columns.init(box.x0, box.x1, count);
    _rows.init(box.y0, box.y1, count);

    // Counting sort by cell, all starts are one cell ahead until all items are placed.
    size_t cell_count = _columns.count() * _rows.count();
    BL_PROPAGATE(_starts.resize(allocator, cell_count + 2u, 0u));
    BL_PROPAGATE(_items.resize(allocator, count, Item{}));

    for_each([&](const Item& item) noexcept { _starts[cell_of(item.p) + 2u]++; });
    for (size_t i = 1; i < _starts.size(); i++) {
      _starts[i] += _starts[i - 1];
    }
    for_each([&](const Item& item) noexcept { _items[_starts[cell_of(item.p) + 1u]++] = item; });
    _starts.truncate(cell_count + 1u);

    for (size_t cell = 0; cell < cell_count; cell++) {
      size_t start = _starts[cell];
      size_t size = _starts[cell + 1] - start;

      if (size > 1) {
        quick_sort(_items.data() + start, size, [](const Item& a, const Item& b) noexcept -> int {
          return int(a.p.y > b.p.y) - int(a.p.y < b.p.y);
        });
      }
    }

    return BL_SUCCESS;
  }

  //! Calls `visit(item)` for all pixels that the line between `p0` and `p1` touches and for some that it doesn't, in no
  //! particular order.
  template<typename Visitor>
  [[nodiscard]]
  BL_INLINE BLResult visit_near(const BLPoint& p0, const BLPoint& p1, Visitor&& visit) const noexcept {
    if (_items.is_empty()) {
      return BL_SUCCESS;
    }

    // Has to be larger than the rounding errors of `intersect_line_with_pixel()`, which are relative to the length.
    BLBox exact_box = box_from_corners(p0, p1);
    double reach = kPixelReach + 0.01 + 1e-8 * ((exact_box.x1 - exact_box.x0) + (exact_box.y1 - exact_box.y0));
    BLBox box = expand_box(exact_box, reach);

    size_t first = _columns.index_of(box.x0);
    size_t last = _columns.index_of(box.x1);

    if (first == last) {
      return visit_column(first, box, box.y0, box.y1, visit);
    }

    // Almost vertical lines can touch all of their y range in any column.
    BLPoint d = p1 - p0;
    bool is_vertical = bl_abs(d.x) < kConstantAxisEpsilon;
    double inverse_dx = is_vertical ? 0.0 : 1.0 / d.x;

    for (size_t column = first; column <= last; column++) {
      double y0 = box.y0;
      double y1 = box.y1;

      if (!is_vertical) {
        // Part of the line that can touch pixels of this column.
        double column_x0 = _columns.start_of(column) - reach;
        double column_x1 = column_x0 + _columns.size + 2.0 * reach;
        double line_y0 = p0.y + d.y * bl_clamp((column_x0 - p0.x) * inverse_dx, 0.0, 1.0);
        double line_y1 = p0.y + d.y * bl_clamp((column_x1 - p0.x) * inverse_dx, 0.0, 1.0);

        y0 = bl_max(y0, bl_min(line_y0, line_y1) - reach);
        y1 = bl_min(y1, bl_max(line_y0, line_y1) + reach);
      }

      BL_PROPAGATE(visit_column(column, box, y0, y1, visit));
    }

    return BL_SUCCESS;
  }

private:
  //! Cells of the same column are next to each other.
  BL_INLINE size_t cell_of(const BLPoint& p) const noexcept {
    return _columns.index_of(p.x) * _rows.count() + _rows.index_of(p.y);
  }

  //! Visits the pixels of a column from `y0` to `y1`.
  template<typename Visitor>
  [[nodiscard]]
  BL_INLINE BLResult visit_column(size_t column, const BLBox& box, double y0, double y1, Visitor&& visit) const noexcept {
    if (y0 > y1) {
      return BL_SUCCESS;
    }

    size_t cell = column * _rows.count();
    size_t first = cell + _rows.index_of(y0);
    size_t last = cell + _rows.index_of(y1);

    // All pixels of the rows after the first one are below `y0`.
    size_t start = _starts[first];
    size_t end = _starts[last + 1];
    size_t i = start + lower_bound(_items.data() + start, _starts[first + 1] - start, y0, [](const Item& item, double y) noexcept -> bool {
      return item.p.y < y;
    });

    for (; i < end && _items[i].p.y <= y1; i++) {
      const Item& item = _items[i];
      if (item.p.x >= box.x0 && item.p.x <= box.x1) {
        BL_PROPAGATE(visit(item));
      }
    }

    return BL_SUCCESS;
  }
};

// bl::Geometry::SnapRound - SegmentRounder
// ========================================

//! Edge between two pixels.
struct RoundedEdge {
  BLPoint p0;
  BLPoint p1;
  CurveRef ref;
};

//! Finds the part of a line that is inside of a pixel, and returns the time in its middle.
static BL_INLINE bool intersect_line_with_pixel(const BLPoint& p0, const BLPoint& p1, const BLPoint& pixel, double& t_out) noexcept {
  double t_min = 0.0;
  double t_max = 1.0;

  auto clip_axis = [&](double origin, double delta, double center) noexcept -> bool {
    double lo = center - 0.5;
    double hi = center + 0.5;

    if (bl_abs(delta) < kConstantAxisEpsilon) {
      return origin >= lo && origin <= hi;
    }

    double inverse_delta = 1.0 / delta;
    double ta = (lo - origin) * inverse_delta;
    double tb = (hi - origin) * inverse_delta;

    t_min = bl_max(t_min, bl_min(ta, tb));
    t_max = bl_min(t_max, bl_max(ta, tb));

    // No tolerance: times are relative to the length, so for long lines even a tiny one is more than the offset of the
    // pixels. A line that ends on the border of a pixel would also visit the one next to it.
    return t_min <= t_max;
  };

  // The center has to match `round_to_pixel()`.
  if (!clip_axis(p0.x, p1.x - p0.x, pixel.x - kPixelShiftX) || !clip_axis(p0.y, p1.y - p0.y, pixel.y - kPixelShiftY)) {
    return false;
  }

  t_out = (t_min + t_max) / 2.0;
  return true;
}

//! Rounds lines to pixels, and splits them at the magnets and pins they have to go through.
class SegmentRounder {
public:
  BL_NONCOPYABLE(SegmentRounder)

  //! Time and pixel at which a line is split.
  struct Split {
    double t;
    BLPoint p;
  };

  //! Part of a line, along with the range of pins that can be on it.
  struct PendingPart {
    Split from;
    Split to;
    size_t first_pin;
    size_t end_pin;
  };

  ArenaAllocator* _allocator;
  const PixelIndex& _pixel_index;
  ArenaVector<RoundedEdge>& _dst;

  //! Current line, in pixels.
  BLPoint _p0 {};
  BLPoint _p1 {};
  CurveRef _ref {};

  //! Splits of the current line at magnets, including its rounded end points.
  ArenaVector<Split> _splits;
  //! All pins that the current line touches, sorted by time.
  ArenaVector<Split> _pins;
  //! Parts of the current line that may still have to be split at pins.
  ArenaVector<PendingPart> _pending;

  BL_INLINE SegmentRounder(ArenaAllocator* allocator, const PixelIndex& pixel_index, ArenaVector<RoundedEdge>& dst) noexcept
    : _allocator(allocator),
      _pixel_index(pixel_index),
      _dst(dst) {}

  [[nodiscard]]
  BLResult add_line(const BLPoint& p0, const BLPoint& p1, const CurveRef& ref) noexcept {
    _p0 = p0;
    _p1 = p1;
    _ref = ref;

    BLPoint r0 = round_to_pixel(p0);
    BLPoint r1 = round_to_pixel(p1);

    _splits.clear();
    _pins.clear();
    BL_PROPAGATE(_splits.append(_allocator, Split{0.0, r0}));

    // The intersection has rounding errors that are relative to the length, so magnets also have to be within reach.
    BLBox box = expand_box(box_from_corners(p0, p1), kPixelReach);

    BL_PROPAGATE(_pixel_index.visit_near(p0, p1, [&](const PixelIndex::Item& item) noexcept -> BLResult {
      // End points first, as most lines only have their own near them. Lines are never split at those, also if they are
      // pins.
      if (item.p == r0 || item.p == r1 || (!item.is_pin && !box_contains(box, item.p))) {
        return BL_SUCCESS;
      }

      double t;
      if (!intersect_line_with_pixel(p0, p1, item.p, t)) {
        return BL_SUCCESS;
      }

      return (item.is_pin ? _pins : _splits).append(_allocator, Split{t, item.p});
    }));

    // Magnets are used as they are. The line may only graze the pixel, and then its own point can round to a neighbour.
    quick_sort(_splits.data() + 1, _splits.size() - 1u, compare_splits);
    quick_sort(_pins.data(), _pins.size(), compare_splits);

    BL_PROPAGATE(_splits.append(_allocator, Split{1.0, r1}));

    // Both are sorted by time, so each part only has to look at the pins within it.
    size_t end_pin = 0;
    for (size_t i = 0; i + 1 < _splits.size(); i++) {
      const Split& from = _splits[i];
      const Split& to = _splits[i + 1];

      size_t first_pin = end_pin;
      while (first_pin < _pins.size() && _pins[first_pin].t <= from.t) {
        first_pin++;
      }

      end_pin = first_pin;
      while (end_pin < _pins.size() && _pins[end_pin].t < to.t) {
        end_pin++;
      }

      BL_PROPAGATE(add_part(PendingPart{from, to, first_pin, end_pin}));
    }

    return BL_SUCCESS;
  }

private:
  static BL_INLINE int compare_splits(const Split& a, const Split& b) noexcept {
    return a.t != b.t ? (a.t < b.t ? -1 : 1) : compare_points(a.p, b.p);
  }

  //! Adds the rounded version of a part of the current line.
  //!
  //! Rounding must not move the line over a pin, so any pin that would change sides becomes a vertex. Always taking the
  //! furthest one first leaves the others on the side they were on. Pins on the rounded line are split at as well, so
  //! that edges only touch at end points.
  //!
  //! So are pins on the current line itself. Another line that ends there may overlap this one, and rounding would leave
  //! a gap between them.
  //!
  //! None of them may be left out, however many there are. Otherwise the line overlaps others that are split there, and
  //! the result has open figures. A long line along a flattened curve can have hundreds.
  [[nodiscard]]
  BLResult add_part(const PendingPart& whole) noexcept {
    if (whole.first_pin == whole.end_pin) {
      return add_edge(whole.from, whole.to);
    }

    // The next part along the line is the last one. Every split uses up a pin, so this ends.
    _pending.clear();
    BL_PROPAGATE(_pending.append(_allocator, whole));

    while (!_pending.is_empty()) {
      PendingPart part = _pending.pop();
      if (part.from.p == part.to.p) {
        continue;
      }

      size_t furthest = part.end_pin;
      double max_area = -1.0;

      for (size_t i = part.first_pin; i < part.end_pin; i++) {
        double area;
        if (!is_split_at(part, _pins[i], area)) {
          continue;
        }

        // Ties need a rule that is the same for both directions of a line.
        if (area > max_area || (area == max_area && is_lexicographically_less(_pins[i].p, _pins[furthest].p))) {
          max_area = area;
          furthest = i;
        }
      }

      if (furthest == part.end_pin) {
        BL_PROPAGATE(add_edge(part.from, part.to));
        continue;
      }

      if (max_area == 0.0) {
        // All of them are on the rounded part, so it's split at each. Doing that one at a time would be quadratic.
        Split last = part.from;
        for (size_t i = part.first_pin; i < part.end_pin; i++) {
          double area;
          if (_pins[i].t > last.t && is_split_at(part, _pins[i], area)) {
            BL_PROPAGATE(add_edge(last, _pins[i]));
            last = _pins[i];
          }
        }
        BL_PROPAGATE(add_edge(last, part.to));
        continue;
      }

      const Split& pin = _pins[furthest];
      BL_PROPAGATE(_pending.append(_allocator, PendingPart{pin, part.to, furthest + 1u, part.end_pin}));
      BL_PROPAGATE(_pending.append(_allocator, PendingPart{part.from, pin, part.first_pin, furthest}));
    }

    return BL_SUCCESS;
  }

  //! Returns whether a part has to be split at a pin. `area_out` is twice the area between both.
  BL_INLINE bool is_split_at(const PendingPart& part, const Split& pin, double& area_out) const noexcept {
    if (pin.t <= part.from.t || pin.t >= part.to.t || pin.p == part.from.p || pin.p == part.to.p ||
        !box_contains(expand_box(box_from_corners(part.from.p, part.to.p), 1.0), pin.p)) {
      return false;
    }

    double before = signed_area(_p0, _p1, pin.p);
    double after = signed_area(part.from.p, part.to.p, pin.p);
    area_out = bl_abs(after);

    // Areas are distances times the length.
    double max_area_on_line_sq = Math::square(kMaxPinDistance) * length_squared(_p0, _p1);
    return !(Math::square(before) > max_area_on_line_sq && before * after > 0.0);
  }

  [[nodiscard]]
  BL_INLINE BLResult add_edge(const Split& from, const Split& to) noexcept {
    if (from.p == to.p) {
      return BL_SUCCESS;
    }

    CurveRef ref = _ref;
    ref.range = TimeRange{lerp(_ref.range.t0, _ref.range.t1, from.t), lerp(_ref.range.t0, _ref.range.t1, to.t)};
    return _dst.append(_allocator, RoundedEdge{from.p, to.p, ref});
  }
};

// bl::Geometry::SnapRound - Sweep Events
// ======================================

//! Creates both events of every edge in the order of `SweepEventQueueCompare`.
//!
//! Comparing events is slow for large queues, as the outcome is unpredictable. But points are integers, so they can
//! be packed into integers and radix sorted. What is left to compare are the few events at the same point.
//!
//! Events are large and there are two per edge, so they are only created once their order is known.
[[nodiscard]]
static BLResult create_sorted_events(ArenaAllocator* allocator, ArenaVector<SweepEvent>& dst, Span<const RoundedEdge> edges) noexcept {
  struct Key {
    //! X in the high bits, y in the low ones.
    uint64_t point;
    size_t event_index;
  };

  if (edges.is_empty()) {
    return BL_SUCCESS;
  }

  if (BL_UNLIKELY(edges.size() >= kInvalidIndex)) {
    return bl_make_error(BL_ERROR_OUT_OF_MEMORY);
  }

  const RoundedEdge* edge_data = edges.data();
  size_t event_count = edges.size() * 2u;
  BL_PROPAGATE(dst.reserve(allocator, event_count));

  // Event `i` is part of edge `i / 2`, and it's at its end if `i` is odd.
  auto add_event = [&](size_t i) noexcept {
    const RoundedEdge& edge = edge_data[i / 2u];
    dst.append_unsafe(SweepEvent::make(edge.p0, edge.p1, edge.ref, uint32_t(i / 2u), (i & 1u) != 0u));
  };

  auto sort_by_comparison = [&]() noexcept -> BLResult {
    for (size_t i = 0; i < event_count; i++) {
      add_event(i);
    }

    quick_sort(dst.data(), dst.size(), SweepEventQueueCompare{});
    return BL_SUCCESS;
  };

  if (event_count < kMinRadixSortSize) {
    return sort_by_comparison();
  }

  BLBox box = box_from_corners(edge_data[0].p0, edge_data[0].p1);
  for (size_t i = 1; i < edges.size(); i++) {
    bound(box, edge_data[i].p0);
    bound(box, edge_data[i].p1);
  }

  // Both coordinates have to fit into 64 bits.
  constexpr double kMaxRange = 4294967295.0;
  if (box.x1 - box.x0 > kMaxRange || box.y1 - box.y0 > kMaxRange) {
    return sort_by_comparison();
  }

  uint32_t y_bits = std::bit_width(uint64_t(box.y1 - box.y0));

  ArenaVector<Key> keys;
  BL_PROPAGATE(keys.reserve(allocator, event_count));

  for (size_t i = 0; i < event_count; i++) {
    const RoundedEdge& edge = edge_data[i / 2u];
    const BLPoint& p = (i & 1u) != 0u ? edge.p1 : edge.p0;
    keys.append_unsafe(Key{(uint64_t(p.x - box.x0) << y_bits) | uint64_t(p.y - box.y0), i});
  }

  BL_PROPAGATE(radix_sort(allocator, keys, [](const Key& key) noexcept -> uint64_t { return key.point; }));

  for (size_t start = 0; start < event_count;) {
    size_t end = start;
    while (end < event_count && keys[end].point == keys[start].point) {
      add_event(keys[end++].event_index);
    }

    quick_sort(dst.data() + start, end - start, SweepEventQueueCompare{});
    start = end;
  }

  return BL_SUCCESS;
}

BLResult EdgeStore::create_sweep_events(ArenaVector<SweepEvent>& dst) const noexcept {
  BL_ASSERT(dst.is_empty());

  PixelIndex pixel_index;
  BL_PROPAGATE(pixel_index.init(_allocator, _pixels));

  // Usually two edges cross at a magnet, which splits both.
  ArenaVector<RoundedEdge> edges;
  BL_PROPAGATE(edges.reserve(_allocator, _pieces.size() + _pixels.magnets.size() * 2u));

  SegmentRounder rounder(_allocator, pixel_index, edges);

  for (size_t i = 0; i < chain_count(); i++) {
    size_t start = edges.size();
    for (const Part& part : parts_of(i)) {
      BL_PROPAGATE(rounder.add_line(part.p0, part.p1, ref_of(part)));
    }

    // Twins have the same edges.
    size_t end = edges.size();
    BL_PROPAGATE(visit_twins(i, [&](const CurvePart& first, const CurvePart& twin) noexcept -> BLResult {
      for (size_t k = start; k < end; k++) {
        RoundedEdge edge = edges[k];
        edge.ref = twin.ref_to_twin(first, edge.ref);
        if (twin.ref.reversed) {
          Internal::swap(edge.p0, edge.p1);
        }
        BL_PROPAGATE(edges.append(_allocator, edge));
      }
      return BL_SUCCESS;
    }));
  }

  return create_sorted_events(_allocator, dst, edges.as_span());
}

} // {bl::Geometry::SnapRound}
