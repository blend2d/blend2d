// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>
#include <blend2d/axl/algorithm_p.h>
#include <blend2d/core/array.h>
#include <blend2d/core/path_on_path_p.h>
#include <blend2d/core/path_p.h>
#include <blend2d/core/runtime_p.h>

namespace bl::PathOnPathDetail {

static constexpr unsigned kMaxFitDepth = 20;

// Bound the work for any one input curve, independently of the size of the path.
static constexpr size_t kMaxCurveSpans = 65536;

struct PathInfo {
  bool has_curves = false;
  bool normalize_weights = false;
};

static BLResult validate_path(BLPathView view, PathInfo& info) noexcept {
  PathIterator it(view);
  size_t remaining_vertices = view.vertex_count;
  bool open = false;

  while (it.has_command()) {
    BLPathCmd cmd = it.command();
    switch (cmd) {
      case BL_PATH_CMD_MOVE:
        open = true;
        break;

      case BL_PATH_CMD_LINE:
      case BL_PATH_CMD_QUAD:
      case BL_PATH_CMD_CONIC:
      case BL_PATH_CMD_CUBIC:
      case BL_PATH_CMD_CLOSE:
        if (!open) {
          return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
        }
        open = cmd != BL_PATH_CMD_CLOSE;
        break;

      default:
        return bl_make_error(BL_ERROR_CORRUPTED_PATH_DATA);
    }

    size_t vertex_count = PathDetail::vertex_count_of_cmd(cmd);
    if (vertex_count > remaining_vertices) {
      return bl_make_error(BL_ERROR_CORRUPTED_PATH_DATA);
    }

    for (size_t i = 0; i < vertex_count; i++) {
      if (!Math::is_finite(it.vertex(i))) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
    }

    remaining_vertices -= vertex_count;
    info.has_curves |= cmd == BL_PATH_CMD_CUBIC;
    if (cmd == BL_PATH_CMD_CONIC) {
      if (it.remaining_control_size() < BLPath::ConicTo::kControlSize ||
          it.location().control_rev[-ptrdiff_t(BLPath::ConicTo::kControlSize - 1)] != BL_PATH_CMD_CONIC) {
        return bl_make_error(BL_ERROR_CORRUPTED_PATH_DATA);
      }
      double weight = it.weight();
      bool regular = weight > 0.0 && Math::is_finite(weight);
      info.has_curves |= regular;
      info.normalize_weights |= !regular;
      it.advance<BL_PATH_CMD_CONIC>();
    }
    else {
      it.advance_non_conic(cmd);
    }
  }

  return remaining_vertices == 0 ? BL_SUCCESS : bl_make_error(BL_ERROR_CORRUPTED_PATH_DATA);
}

// Only exceptional weights need a copy. Resolve the limiting geometry before the affine fast
// path and clipping, so a zero-weight control cannot affect bounds or reappear in the output.
static BLResult normalize_conics(BLPathView view, BLPath& dst) noexcept {
  for (PathIterator it(view); it.has_command();) {
    BLPathCmd cmd = it.command();
    switch (cmd) {
      case BL_PATH_CMD_MOVE: BL_PROPAGATE(dst.move_to(it.vertex(0))); break;
      case BL_PATH_CMD_LINE: BL_PROPAGATE(dst.line_to(it.vertex(0))); break;
      case BL_PATH_CMD_QUAD: BL_PROPAGATE(dst.quad_to(it.vertex(0), it.vertex(1))); break;
      case BL_PATH_CMD_CUBIC: BL_PROPAGATE(dst.cubic_to(it.vertex(0), it.vertex(1), it.vertex(2))); break;
      case BL_PATH_CMD_CLOSE: BL_PROPAGATE(dst.close()); break;
      case BL_PATH_CMD_CONIC: {
        double w = it.weight();
        if (w <= 0.0) {
          BL_PROPAGATE(dst.line_to(it.vertex(1)));
        }
        else if (!Math::is_finite(w)) {
          BL_PROPAGATE(dst.line_to(it.vertex(0)));
          BL_PROPAGATE(dst.line_to(it.vertex(1)));
        }
        else {
          BL_PROPAGATE(dst.conic_to(it.vertex(0), it.vertex(1), w));
        }
        it.advance<BL_PATH_CMD_CONIC>();
        continue;
      }
      default: BL_NOT_REACHED();
    }
    it.advance_non_conic(cmd);
  }
  return BL_SUCCESS;
}

// Visits a validated path, including explicit closing edges.
template<typename Sink>
static BLResult walk_path(BLPathView view, Sink& sink) noexcept {
  PathIterator it(view);
  BLPoint start{};

  while (it.has_command()) {
    const BLPoint* points = it.vertex_ptr();
    switch (it.command()) {
      case BL_PATH_CMD_MOVE:
        start = points[0];
        BL_PROPAGATE(sink.move_to(start, it));
        it.advance<BL_PATH_CMD_MOVE>();
        break;

      case BL_PATH_CMD_LINE:
        BL_PROPAGATE(sink.line_to(points[-1], points[0]));
        it.advance<BL_PATH_CMD_LINE>();
        break;

      case BL_PATH_CMD_QUAD:
        BL_PROPAGATE(sink.quad_to(Geometry::quad_ref(points - 1)));
        it.advance<BL_PATH_CMD_QUAD>();
        break;

      case BL_PATH_CMD_CONIC:
      case BL_PATH_CMD_CUBIC:
        if constexpr (requires { sink.cubic_to(Geometry::cubic_ref(points - 1)); }) {
          if (it.command() == BL_PATH_CMD_CONIC) {
            BL_PROPAGATE(sink.conic_to(Geometry::conic_ref(points - 1, it.weight())));
            it.advance<BL_PATH_CMD_CONIC>();
          }
          else {
            BL_PROPAGATE(sink.cubic_to(Geometry::cubic_ref(points - 1)));
            it.advance<BL_PATH_CMD_CUBIC>();
          }
          break;
        }
        else {
          BL_NOT_REACHED();
        }

      case BL_PATH_CMD_CLOSE:
        if (points[-1] != start) {
          BL_PROPAGATE(sink.line_to(points[-1], start));
        }
        BL_PROPAGATE(sink.close());
        it.advance<BL_PATH_CMD_CLOSE>();
        break;

      default:
        BL_NOT_REACHED();
    }
  }

  return BL_SUCCESS;
}

static BL_INLINE BLPoint unit(const BLPoint& v) noexcept {
  return v / Math::hypot(v.x, v.y);
}

// Inverts X on a monotonic line or quad. Normalize the equation by its X span before solving.
static double parameter_at_x(Geometry::QuadRef quad, bool is_line, double x) noexcept {
  double width = quad[2].x - quad[0].x;
  double d = (x - quad[0].x) / width;
  if (is_line || d <= 0.0 || d >= 1.0) {
    return d;
  }

  double a = bl_clamp((quad[1].x - quad[0].x) / width, 0.0, 1.0);
  double b = 1.0 - a;
  return d / (a + Math::sqrt(Math::lerp(a * a, b * b, d)));
}

template<typename Callback>
static BLResult split_at_x_extremum(Geometry::QuadRef quad, const Callback& callback) noexcept {
  if (!Math::is_finite(quad[0], quad[1], quad[2])) {
    return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
  }

  double d0 = quad[1].x - quad[0].x;
  double d1 = quad[2].x - quad[1].x;
  if ((d0 < 0.0 && d1 > 0.0) || (d0 > 0.0 && d1 < 0.0)) {
    Geometry::Quad before, after;
    Geometry::quad_split(quad, before, after, d0 / (d0 - d1));
    before[1].x = after[1].x = before[2].x;
    BL_PROPAGATE(callback(Geometry::quad_ref(before)));
    return callback(Geometry::quad_ref(after));
  }
  return callback(quad);
}

struct Spine;

// Use dyadic subdivision so the error is re-evaluated on each sub-curve. On the spine,
// also check tangent error at the scale of the original curve. On a monotone source
// piece the approximation must stay between its endpoints, even at coarse tolerances.
template<typename Sink>
struct CurveSimplifier {
  Sink& sink;
  double tolerance;
  double scale;
  static constexpr bool kIsSpine = std::is_same_v<Sink, Spine>;
  size_t remaining = kMaxCurveSpans;

  bool tangent_fits(BLPoint a, BLPoint b) const noexcept {
    if (Geometry::is_zero(a) || Geometry::is_zero(b)) {
      return true;
    }
    return Geometry::length_squared(unit(a), unit(b)) * scale * scale <= tolerance * tolerance;
  }

  BLResult emit(Geometry::QuadRef quad) noexcept {
    if (remaining == 0) {
      return bl_make_error(BL_ERROR_DATA_TOO_LARGE);
    }
    remaining--;
    if constexpr (!kIsSpine) {
      double a = quad[0].x;
      double b = quad[2].x;
      Geometry::Quad q(quad.vtx);
      q[1].x = bl_clamp(q[1].x, bl_min(a, b), bl_max(a, b));
      return sink.quad_to(q);
    }
    else {
      return sink.append_quad(quad);
    }
  }

  BLResult cubic(Geometry::CubicRef curve, unsigned depth = 0) noexcept {
    if (Geometry::magnitude_squared(Geometry::cubic_identity(curve)) <= Math::square(54.0 * tolerance)) {
      BLPoint q[5];
      Geometry::approximate_cubic_with_two_quads(curve, q);
      if (!kIsSpine ||
          (tangent_fits(q[2] - q[0], Geometry::cubic_derivative_at(curve, 0.25)) &&
           tangent_fits(q[4] - q[2], Geometry::cubic_derivative_at(curve, 0.75)))) {
        BL_PROPAGATE(emit(Geometry::quad_ref(q)));
        return emit(Geometry::quad_ref(q + 2));
      }
    }
    if (depth == kMaxFitDepth) {
      return bl_make_error(BL_ERROR_DATA_TOO_LARGE);
    }
    Geometry::Cubic a, b;
    Geometry::cubic_split(curve, a, b);
    BL_PROPAGATE(cubic(a, depth + 1));
    return cubic(b, depth + 1);
  }

  BLResult conic(Geometry::ConicRef curve, unsigned depth = 0) noexcept {
    BLPoint v0 = curve[1] - curve[0];
    BLPoint v1 = curve[2] - curve[1];
    double k = (curve.w - 1.0) / (curve.w + 1.0);
    // Compare the rational and polynomial derivatives at 1/4 and 3/4. The
    // middle coefficient of the rational derivative numerator is independent of w.
    BLPoint mid = (v0 + v1) * 3.0;
    if (Geometry::magnitude_squared((v1 - v0) * (k * 0.25)) <= tolerance * tolerance &&
        (!kIsSpine ||
         (tangent_fits(v0 * 3.0 + v1, (v0 * 9.0 + v1) * curve.w + mid) &&
          tangent_fits(v1 * 3.0 + v0, (v1 * 9.0 + v0) * curve.w + mid)))) {
      return emit(Geometry::quad_ref(curve.vtx));
    }
    if (depth == kMaxFitDepth) {
      return bl_make_error(BL_ERROR_DATA_TOO_LARGE);
    }
    Geometry::Conic a, b;
    Geometry::conic_split(curve, a, b);
    BL_PROPAGATE(conic(a, depth + 1));
    return conic(b, depth + 1);
  }
};

struct SpineSpan {
  double end_length;
  double length;
  uint32_t figure_index;
  bool is_line;
};

struct Spine {
  BLApproximationOptions approx_options;
  BLArray<SpineSpan> spans;
  BLArray<BLPoint> points;
  BLArray<size_t> figure_starts;
  bool starts_figure = true;
  size_t curve_start = 0;

  BL_INLINE BLResult move_to(const BLPoint&, const PathIterator&) noexcept {
    starts_figure = true;
    return BL_SUCCESS;
  }

  BL_INLINE BLResult close() noexcept { return BL_SUCCESS; }

  BL_INLINE double boundary(size_t region) const noexcept {
    return region == 0 ? 0.0 : spans[region - 1].end_length;
  }

  BL_INLINE Geometry::QuadRef quad_at(size_t index) const noexcept {
    return Geometry::quad_ref(points.data() + index * 3);
  }

  static BL_INLINE BLPoint start_tangent(Geometry::QuadRef quad, bool is_line) noexcept {
    return is_line ? quad[1] : unit(Geometry::quad_start_tangent(quad));
  }

  static BL_INLINE BLPoint end_tangent(Geometry::QuadRef quad, bool is_line) noexcept {
    return is_line ? quad[1] : unit(Geometry::quad_end_tangent(quad));
  }

  BLResult add_span(Geometry::QuadRef quad, double length, bool is_line) noexcept {
    double start_length = boundary(spans.size());
    double end_length = start_length + length;
    if (!Math::is_finite(end_length)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }
    if (end_length == start_length) {
      return BL_SUCCESS;
    }

    if (starts_figure) {
      BL_PROPAGATE(figure_starts.append(spans.size() + 1));
      starts_figure = false;
    }

    BL_PROPAGATE(points.append(quad[0], quad[1], quad[2]));
    return spans.append(SpineSpan{end_length, length, uint32_t(figure_starts.size() - 1), is_line});
  }

  BLResult line_to(const BLPoint& a, const BLPoint& b) noexcept {
    BLPoint d = b - a;
    double length = Math::hypot(d.x, d.y);
    if (length == 0.0) {
      return BL_SUCCESS;
    }

    // A line stores its unit tangent in the unused control slot.
    if (!starts_figure && spans.last().is_line && points.last() == a) {
      size_t index = spans.size() - 1;
      BLPoint prev = a - points[index * 3];
      if (Geometry::cross(prev, d) == 0.0 && Geometry::dot(prev, d) > 0.0) {
        SpineSpan span = spans[index];
        span.length += length;
        span.end_length = boundary(index) + span.length;
        if (!Math::is_finite(span.end_length)) {
          return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
        }
        BL_PROPAGATE(points.replace(index * 3 + 2, b));
        return spans.replace(index, span);
      }
    }

    BLPoint quad[3] = {a, d / length, b};
    return add_span(Geometry::quad_ref(quad), length, true);
  }

  BLResult quad_to(Geometry::QuadRef quad) noexcept {
    curve_start = spans.size();
    return append_quad(quad);
  }

  BLResult append_quad(Geometry::QuadRef quad) noexcept {
    Geometry::Quad remaining(quad.vtx);
    double max_angle = double(approx_options.offset_parameter);

    // A very small requested angle can otherwise exhaust the span budget before
    // even reaching the first bend. Reversals are handled by a single exact split.
    if (max_angle < Math::kPI / double(kMaxCurveSpans)) {
      BLPoint a = quad[1] - quad[0];
      BLPoint b = quad[2] - quad[1];
      double cross = bl_abs(Geometry::cross(a, b));
      if (cross != 0.0 && Math::atan2(cross, Geometry::dot(a, b)) > max_angle * double(kMaxCurveSpans)) {
        return bl_make_error(BL_ERROR_DATA_TOO_LARGE);
      }
    }

    for (;;) {
      if (spans.size() - curve_start >= kMaxCurveSpans) {
        return bl_make_error(BL_ERROR_DATA_TOO_LARGE);
      }
      if (!Math::is_finite(remaining[0], remaining[1], remaining[2])) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }

      // Arc-length quadrature needs pieces with a bounded change of tangent.
      double t = Geometry::quad_parameter_at_angle(remaining, max_angle);
      if (t >= 1.0) {
        return add_span(remaining, Geometry::quad_length(remaining), false);
      }
      if (!(t > 0.0)) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }

      Geometry::Quad before, after;
      Geometry::quad_split(remaining, before, after, t);
      if (Geometry::cross(remaining[1] - remaining[0], remaining[2] - remaining[1]) == 0.0) {
        // At a collinear reversal, keep the stationary endpoint exact on both pieces.
        before[1] = before[2];
        after[1] = after[0];
      }
      if (after[0] == remaining[0] && after[1] == remaining[1]) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }

      BL_PROPAGATE(add_span(before, Geometry::quad_length(before), false));
      remaining = after;
    }
  }

  BLResult cubic_to(Geometry::CubicRef c) noexcept {
    curve_start = spans.size();
    double scale = Geometry::length(c[0], c[1]) + Geometry::length(c[1], c[2]) + Geometry::length(c[2], c[3]);
    CurveSimplifier<Spine> simplify{*this, double(approx_options.simplify_tolerance), scale};
    return simplify.cubic(c);
  }

  BLResult conic_to(Geometry::ConicRef c) noexcept {
    // Collinear conics may reverse, and the reversal depends on the weight.
    // Split at the rational extremum before approximating any tangents.
    BLPoint a = c[1] - c[0];
    BLPoint b = c[2] - c[1];
    if (Geometry::cross(a, b) == 0.0) {
      if (Geometry::dot(a, b) < 0.0) {
        if (c.w + 1.0 == c.w) {
          BL_PROPAGATE(line_to(c[0], c[1]));
          return line_to(c[1], c[2]);
        }
        auto dc = Geometry::conic_derivative_coefficients(c.vtx, c.w);
        double roots[2];
        size_t count = bl_abs(a.x) >= bl_abs(a.y)
          ? Math::quad_roots(roots, dc.a.x, dc.b.x, dc.c.x, Math::kAfter0, Math::kBefore1)
          : Math::quad_roots(roots, dc.a.y, dc.b.y, dc.c.y, Math::kAfter0, Math::kBefore1);
        if (count) {
          BLPoint p = Geometry::eval_conic_precise(c.vtx, c.w, BLPoint(roots[0], roots[0]));
          BL_PROPAGATE(line_to(c[0], p));
          return line_to(p, c[2]);
        }
      }
      return line_to(c[0], c[2]);
    }

    curve_start = spans.size();
    double scale = Geometry::length(c[0], c[1]) + Geometry::length(c[1], c[2]);
    CurveSimplifier<Spine> simplify{*this, double(approx_options.simplify_tolerance), scale};
    return simplify.conic(c);
  }

  // Region zero and the region after the last span are the tangent extensions.
  size_t region_at(double x) const noexcept {
    if (x < 0.0) {
      return 0;
    }

    size_t lo = 0;
    size_t hi = spans.size();
    while (lo < hi) {
      size_t mid = lo + (hi - lo) / 2;
      if (x < spans[mid].end_length) {
        hi = mid;
      }
      else {
        lo = mid + 1;
      }
    }
    return lo + 1;
  }

  size_t figure_of_region(size_t region) const noexcept {
    size_t index = bl_clamp(region, size_t(1), spans.size()) - 1;
    return spans[index].figure_index;
  }

  size_t figure_at(double x) const noexcept { return figure_of_region(region_at(x)); }

  BLPoint map(const BLPoint& p, size_t region) const noexcept {
    size_t index = bl_clamp(region, size_t(1), spans.size()) - 1;
    const SpineSpan& span = spans[index];
    auto quad = quad_at(index);
    double start_length = boundary(index);
    double end_length = span.end_length;

    if (p.x <= start_length || region == 0) {
      BLPoint tangent = start_tangent(quad, span.is_line);
      return quad[0] + tangent * (p.x - start_length) + Geometry::normal(tangent) * p.y;
    }

    if (p.x >= end_length || region > spans.size()) {
      BLPoint tangent = end_tangent(quad, span.is_line);
      return quad[2] + tangent * (p.x - end_length) + Geometry::normal(tangent) * p.y;
    }

    double u = (p.x - start_length) / (end_length - start_length);
    if (span.is_line) {
      BLPoint tangent = quad[1];
      return Math::lerp(quad[0], quad[2], u) + Geometry::normal(tangent) * p.y;
    }

    double t = Geometry::quad_parameter_at_length(quad, u * span.length, span.length);
    BLPoint direction = t <= 0.0 ? Geometry::quad_start_tangent(quad) :
                        t >= 1.0 ? Geometry::quad_end_tangent(quad) : Math::lerp(quad[1] - quad[0], quad[2] - quad[1], t);
    BLPoint tangent = unit(direction);
    return Geometry::quad_evaluate_precise(quad, t) + Geometry::normal(tangent) * p.y;
  }
};

} // {bl::PathOnPathDetail}

namespace bl {

struct PathOnPathPrivateImpl final : public BLPathOnPathImpl {
  PathOnPathDetail::Spine prepared_spine;
};

} // {bl}

namespace bl::PathOnPathDetail {

// Construct the default spine and its arrays after their runtime defaults are ready.
using EternalImpl = ObjectLayer::EternalImpl<PathOnPathPrivateImpl>;
alignas(EternalImpl) static uint8_t null_impl_storage[sizeof(EternalImpl)];

BLResult free_object(PathOnPathPrivateImpl* impl) noexcept {
  bl_path_destroy(&impl->spine);
  bl_call_dtor(*impl);
  return ObjectLayer::dealloc_impl(impl);
}

struct PathBuilder {
  const Spine& spine;
  double tolerance_sq;
  BLPoint origin;
  bool flat_corners;

  BLPath& mapped;
  size_t first_region = 0;
  size_t last_region_limit = SIZE_MAX;
  bool split_figures = false;
  size_t last_region = SIZE_MAX;

  // The first and last regions of an emitted contour can differ when its seam is at a corner.
  size_t start_region = SIZE_MAX;
  BLPoint start_point{};

  size_t region_at(double x) const noexcept {
    if (last_region != SIZE_MAX &&
        (last_region == 0 || x >= spine.boundary(last_region - 1)) &&
        (last_region > spine.spans.size() || x < spine.boundary(last_region))) {
      return last_region;
    }
    return bl_clamp(spine.region_at(x), first_region, last_region_limit);
  }

  // At a boundary, look past any initial vertical edges to find the side of
  // the first non-vertical piece. A move without a segment is right-continuous.
  size_t initial_region(double x, PathIterator it) const noexcept {
    size_t region = region_at(x);
    if (region > first_region && x == spine.boundary(region - 1)) {
      double start_x = it.vertex(0).x;
      it.advance<BL_PATH_CMD_MOVE>();
      while (it.has_command() && !it.is_move_to() && !it.is_close()) {
        BLPathCmd cmd = it.command();
        for (size_t i = 0; i < PathDetail::vertex_count_of_cmd(cmd); i++) {
          if (it.vertex(i).x != start_x) {
            return region - size_t(it.vertex(i).x < start_x);
          }
        }
        it.advance_non_conic(cmd);
      }
    }
    return region;
  }

  BLResult move_to(const BLPoint& point, const PathIterator& it) noexcept {
    start_point = point + origin;
    start_region = initial_region(start_point.x, it);
    last_region = start_region;
    BLPoint dst = spine.map(start_point, start_region);
    if (!Math::is_finite(dst)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }
    return mapped.move_to(dst);
  }

  BLResult close() noexcept {
    if (start_region != SIZE_MAX && start_region != last_region) {
      BL_PROPAGATE(bridge_to(start_point, spine.map(start_point, start_region), start_region));
    }
    return mapped.close();
  }

  BLResult line_to(const BLPoint& p0, const BLPoint& p1) noexcept {
    BLPoint a = p0 + origin;
    BLPoint b = p1 + origin;
    BLPoint points[3] = {a, Math::lerp(a, b), b};
    return warp_monotonic(Geometry::quad_ref(points), true);
  }

  BLResult quad_to(Geometry::QuadRef input) noexcept {
    BLPoint points[3] = {input[0] + origin, input[1] + origin, input[2] + origin};
    return split_at_x_extremum(Geometry::quad_ref(points), [&](Geometry::QuadRef quad) noexcept {
      return warp_monotonic(quad, false);
    });
  }

  BLPoint last_vertex() const noexcept { return mapped.vertex_data()[mapped.vertex_count() - 1]; }

  BLResult append_arc_piece(double offset, const BLPoint& center, const BLPoint& n0, const BLPoint& n1, const BLPoint& dst) noexcept {
    double denom = 1.0 + Geometry::dot(n0, n1);
    BLPoint control = center + ((n0 + n1) / denom) * offset;
    if (!Math::is_finite(control, dst)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    return mapped.conic_to(control, dst, Math::sqrt(denom * 0.5));
  }

  BLResult bridge_to(const BLPoint& p, const BLPoint& dst, size_t region) noexcept {
    if (!Math::is_finite(dst)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    size_t from = last_region;
    last_region = region;
    if (from == SIZE_MAX || (split_figures && spine.figure_of_region(from) != spine.figure_of_region(region))) {
      return mapped.move_to(dst);
    }

    BLPoint start = last_vertex();
    if (start == dst) {
      return BL_SUCCESS;
    }

    size_t boundary = bl_min(from, region);
    size_t next = bl_max(from, region);
    if (!flat_corners && p.y != 0.0 && boundary != 0 && boundary < spine.spans.size() && next == boundary + 1 &&
        p.x == spine.boundary(boundary)) {
      auto before = spine.quad_at(boundary - 1);
      auto after = spine.quad_at(boundary);
      BLPoint center = before[2];
      if (center == after[0]) {
        BLPoint incoming = Geometry::normal(Spine::end_tangent(before, spine.spans[boundary - 1].is_line));
        BLPoint outgoing = Geometry::normal(Spine::start_tangent(after, spine.spans[boundary].is_line));
        double turn = Geometry::cross(incoming, outgoing);
        double dot = Geometry::dot(incoming, outgoing);
        if (dot > 0.0 && bl_abs(turn) <= Math::epsilon<double>() * 32.0 &&
            Geometry::length_squared(start, dst) <= tolerance_sq) {
          return BL_SUCCESS;
        }

        bool forward = from == boundary;
        BLPoint n0 = forward ? incoming : outgoing;
        BLPoint n1 = forward ? outgoing : incoming;
        if (dot < 0.0) {
          // Split sweeps over 90 degrees at the angular bisector. Pick a consistent side at a reversal
          // so traversing the same cusp backwards traces the same semicircle.
          BLPoint mid = unit(Geometry::normal(incoming - outgoing));
          if (turn < 0.0) {
            mid = -mid;
          }
          BL_PROPAGATE(append_arc_piece(p.y, center, n0, mid, center + mid * p.y));
          return append_arc_piece(p.y, center, mid, n1, dst);
        }
        return append_arc_piece(p.y, center, n0, n1, dst);
      }
    }

    // Use a straight bridge for flat corners.
    return Geometry::length_squared(start, dst) > tolerance_sq ? mapped.line_to(dst) : BL_SUCCESS;
  }

  BLResult warp_monotonic(Geometry::QuadRef quad, bool is_line) noexcept {
    if (!Math::is_finite(quad[2].x - quad[0].x)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    size_t region = region_at(quad[0].x);
    size_t end_region = region_at(quad[2].x);

    // Choose the side containing the segment interior. A mere touch must not emit a join.
    // Vertical pieces stay on the side they reached.
    if (region > first_region && quad[0].x == spine.boundary(region - 1)) {
      if (quad[0].x > quad[2].x) {
        region--;
      }
      else if (quad[0].x == quad[2].x && (last_region == SIZE_MAX ? start_region : last_region) == region - 1) {
        region--;
        end_region--;
      }
    }
    if (quad[0].x < quad[2].x && end_region > first_region && quad[2].x == spine.boundary(end_region - 1)) {
      end_region--;
    }

    if (region == end_region) {
      return warp_span(quad, is_line, region);
    }

    bool forward = region <= end_region;
    double t0 = 0.0;
    BLPoint p0 = quad[0];

    // Fitting within one spine span ensures a short segment cannot fall between samples.
    while (region != end_region) {
      double x = spine.boundary(forward ? region : region - 1);
      double t1 = bl_clamp(parameter_at_x(quad, is_line, x), t0, 1.0);

      if (t1 > t0) {
        Geometry::Quad part;
        Geometry::quad_split_between(quad, part, t0, t1);
        part[0] = p0;
        part[2].x = x;
        BL_PROPAGATE(warp_span(part, is_line, region));
        p0 = part[2];
        t0 = t1;
      }

      region = forward ? region + 1 : region - 1;
    }

    if (t0 < 1.0) {
      Geometry::Quad part;
      Geometry::quad_split_after(quad, part, t0);
      part[0] = p0;
      return warp_span(part, is_line, end_region);
    }

    return BL_SUCCESS;
  }

  BLResult warp_span(Geometry::QuadRef quad, bool is_line, size_t region) noexcept {
    // A continuous piece in the same region already starts at the last mapped vertex.
    if (region != last_region) {
      BL_PROPAGATE(bridge_to(quad[0], spine.map(quad[0], region), region));
      if (start_region == SIZE_MAX) {
        start_region = region;
        start_point = quad[0];
      }
    }
    BLPoint p1 = spine.map(quad[2], region);
    if (!Math::is_finite(p1)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    // The map on a line or an extension is affine. Transform the control directly.
    if (region == 0 || region > spine.spans.size() || spine.spans[region - 1].is_line) {
      if (is_line) {
        return mapped.line_to(p1);
      }
      BLPoint cp = spine.map(quad[1], region);
      if (!Math::is_finite(cp)) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
      return mapped.quad_to(cp, p1);
    }
    return fit(quad, is_line, region, last_vertex(), p1, 0);
  }

  BLResult fit(Geometry::QuadRef quad, bool is_line, size_t region, const BLPoint& p0, const BLPoint& p1,
               unsigned depth, const BLPoint* midpoint = nullptr) noexcept {
    auto sample = [&](double t) noexcept -> BLPoint {
      BLPoint src = is_line ? Math::lerp(quad[0], quad[2], t) : Geometry::quad_evaluate_precise(quad, t);
      return spine.map(src, region);
    };

    BLPoint p25 = sample(0.25);
    BLPoint p50 = midpoint ? *midpoint : sample(0.50);
    BLPoint p75 = sample(0.75);

    if (!Math::is_finite(p25, p50, p75)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    // Compare points at matching parameters to preserve collinear curves that double back.
    BLPoint mid = Math::lerp(p0, p1);
    if (is_line &&
        Geometry::length_squared(p25, Math::lerp(p0, mid)) <= tolerance_sq &&
        Geometry::length_squared(p50, mid) <= tolerance_sq &&
        Geometry::length_squared(p75, Math::lerp(mid, p1)) <= tolerance_sq) {
      return mapped.line_to(p1);
    }

    // Fit a quad through the warped endpoints and midpoint.
    BLPoint cp = p50 + (p50 - mid);
    BLPoint fitted[3] = {p0, cp, p1};
    auto fitted_quad = Geometry::quad_ref(fitted);

    if (Math::is_finite(cp) &&
        Geometry::length_squared(p25, Geometry::quad_evaluate_precise(fitted_quad, 0.25)) <= tolerance_sq &&
        Geometry::length_squared(p75, Geometry::quad_evaluate_precise(fitted_quad, 0.75)) <= tolerance_sq) {
      return mapped.quad_to(cp, p1);
    }

    if (depth == kMaxFitDepth) {
      return is_line ? mapped.line_to(p1) : mapped.quad_to(mid, p1);
    }

    Geometry::Quad before, after;
    Geometry::quad_split(quad, before, after);
    // The quarter samples become the midpoints of the children.
    BL_PROPAGATE(fit(before, is_line, region, p0, p50, depth + 1, &p25));
    return fit(after, is_line, region, p50, p1, depth + 1, &p75);
  }
};

struct SourceFigure {
  BLPathView view;
  double min_x;
  double max_x;
  bool closed;
};

static SourceFigure next_source_figure(PathIterator& it, double offset_x) noexcept {
  PathIterator::Location start = it.location();
  double min_x = it.vertex(0).x;
  double max_x = min_x;
  bool closed = false;

  do {
    BLPathCmd cmd = it.command();
    size_t vertex_count = PathDetail::vertex_count_of_cmd(cmd);
    for (size_t i = 0; i < vertex_count; i++) {
      double x = it.vertex(i).x;
      min_x = bl_min(min_x, x);
      max_x = bl_max(max_x, x);
    }

    closed = cmd == BL_PATH_CMD_CLOSE;
    it.advance_non_conic(cmd);
  } while (!closed && it.has_command() && !it.is_move_to());

  BLPathPosition end = it.position_from(start);
  return SourceFigure{
    {start.vertex_data, start.control_rev + 1, end.vertex_offset, end.control_offset},
    min_x + offset_x,
    max_x + offset_x,
    closed
  };
}

// Convert source curves in translated coordinates so that a split endpoint has exactly
// the same X as its spine boundary. Splitting after simplification can change topology.
struct QuadraticPath {
  BLPath path;
  const Spine& spine;
  BLPoint origin;
  double tolerance;

  BLResult move_to(const BLPoint& p, const PathIterator&) noexcept { return path.move_to(p + origin); }
  BLResult line_to(const BLPoint&, const BLPoint& p) noexcept { return path.line_to(p + origin); }
  BLResult close() noexcept { return path.close(); }

  BLResult quad_to(Geometry::QuadRef q) noexcept {
    return path.quad_to(q[1] + origin, q[2] + origin);
  }

  struct Output {
    BLPath& path;

    BLResult quad_to(Geometry::QuadRef q) noexcept {
      if (!Math::is_finite(q[0], q[1], q[2])) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
      return path.quad_to(q[1], q[2]);
    }
  };

  // Solve X(t) - x in Bernstein form. For a conic, multiply by the positive
  // denominator first. The last two De Casteljau values also give the derivative.
  template<typename Curve>
  static double crossing_parameter(const Curve& curve, double x) noexcept {
    constexpr size_t degree = Curve::kVertexCount - 1;
    double a = curve[0].x - x;
    double b = curve[1].x - x;
    double c = curve[2].x - x;
    double d = curve[degree].x - x;
    if constexpr (degree == 2) {
      b *= curve.w;
    }

    double lo = 0.0;
    double hi = 1.0;
    double t = a / (a - d);
    for (unsigned i = 0;; i++) {
      double u = Math::lerp(a, b, t);
      double v = Math::lerp(b, c, t);
      if constexpr (degree == 3) {
        u = Math::lerp(u, v, t);
        v = Math::lerp(v, Math::lerp(c, d, t), t);
      }
      double value = Math::lerp(u, v, t);
      if (value == 0.0) {
        return t;
      }
      if ((value < 0.0) == (a < 0.0)) {
        lo = t;
      }
      else {
        hi = t;
      }

      // Safeguard Newton near stationary points. Fall back to the bracket
      // whenever the derivative is too small or convergence stalls.
      double next = (lo + hi) * 0.5;
      if (i < 10 && v != u) {
        double candidate = t - value / (double(degree) * (v - u));
        if (candidate == t) {
          return t;
        }
        if (candidate > lo && candidate < hi) {
          next = candidate;
        }
      }
      if (next == lo || next == hi) {
        return next;
      }
      t = next;
    }
  }

  template<typename Curve>
  BLResult monotone(Curve curve, CurveSimplifier<Output>& simplify) noexcept {
    constexpr size_t last = Curve::kVertexCount - 1;
    auto emit = [&](Curve& part) noexcept -> BLResult {
      if constexpr (last == 3) {
        return simplify.cubic(part);
      }
      else {
        return simplify.conic(part);
      }
    };

    if (!Math::is_finite(curve[last].x - curve[0].x)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }
    double end = curve[last].x;
    bool forward = curve[0].x < end;
    size_t region = spine.region_at(curve[0].x);
    while (forward ? region <= spine.spans.size() : region != 0) {
      double x = spine.boundary(forward ? region : region - 1);
      region = forward ? region + 1 : region - 1;
      if (forward ? x >= end : x <= end) {
        break;
      }
      if (x == curve[0].x) {
        continue;
      }

      double t = crossing_parameter(curve, x);
      Curve before, after;
      if constexpr (last == 3) {
        Geometry::cubic_split(curve, before, after, t);
      }
      else {
        Geometry::conic_split(curve, before, after, t);
      }
      before[last].x = after[0].x = x;
      BL_PROPAGATE(emit(before));
      curve = after;
    }
    return emit(curve);
  }

  BLResult cubic_to(Geometry::CubicRef input) noexcept {
    Geometry::Cubic curve(input.vtx);
    for (BLPoint& p : curve.vtx) {
      p += origin;
    }

    Output output{path};
    CurveSimplifier<Output> simplify{output, tolerance, 0.0};
    BLPoint parts[10];
    BLPoint* end = Geometry::cubic_split_with_options<Geometry::CubicSplitOptions::kExtremaX>(curve, parts);
    if (end == parts) {
      return monotone(curve, simplify);
    }
    for (BLPoint* p = parts; p < end; p += 3) {
      BL_PROPAGATE(monotone(Geometry::Cubic<BLPoint>(p), simplify));
    }
    return BL_SUCCESS;
  }

  BLResult conic_to(Geometry::ConicRef input) noexcept {
    // Bound the products used by the homogeneous extrema and crossing solvers.
    // The midpoint split normalizes first and takes the square root of the weight.
    if (input.w + 1.0 == input.w) {
      Geometry::Conic a, b;
      Geometry::conic_split(input, a, b);
      BL_PROPAGATE(conic_to(a));
      return conic_to(b);
    }

    Geometry::Conic curve(input.vtx, input.w);
    for (BLPoint& p : curve.vtx) {
      p += origin;
    }

    Output output{path};
    CurveSimplifier<Output> simplify{output, tolerance, 0.0};
    BLPoint parts[5];
    double weights[2];
    BLPoint* end = Geometry::split_conic_to_spline<Geometry::ConicSplitOptions::kExtremaX>(curve.vtx, curve.w, parts, weights);
    if (end == parts) {
      return monotone(curve, simplify);
    }
    BL_PROPAGATE(monotone(Geometry::Conic<BLPoint>(parts, weights[0]), simplify));
    return monotone(Geometry::Conic<BLPoint>(parts + 2, weights[1]), simplify);
  }
};

// A closed contour can intersect the strip in several disconnected components. Keep
// its directed edges and pair exits with entrances in Y order on each clip plane.
// Each resulting cycle can then be stroked without retracing a cap across a gap.
struct ClippedContour {
  struct Edge {
    size_t next;
    bool is_line;
  };

  struct Cut {
    double y;
    size_t edge;
    bool entering;
    bool right;
  };

  BLArray<BLPoint> points;
  BLArray<Edge> edges;
  BLArray<Cut> cuts;

  BLResult append(Geometry::QuadRef q, bool is_line) noexcept {
    BL_PROPAGATE(points.append(q[0], q[1], q[2]));
    return edges.append(Edge{edges.size() + 1, is_line});
  }

  BLResult finish(PathBuilder& warp, double max_x) noexcept {
    if (edges.is_empty()) {
      return BL_SUCCESS;
    }
    Edge* data;
    BL_PROPAGATE(edges.make_mutable(&data));
    data[edges.size() - 1].next = 0;
    for (size_t i = 0; i < edges.size(); i++) {
      size_t next = data[i].next;
      BLPoint a = points[i * 3 + 2];
      BLPoint b = points[next * 3];
      if (a != b) {
        BL_PROPAGATE(cuts.append(Cut{a.y, i, false, a.x == max_x}, Cut{b.y, next, true, b.x == max_x}));
      }
    }

    if (!cuts.is_empty()) {
      Cut* sorted;
      BL_PROPAGATE(cuts.make_mutable(&sorted));
      quick_sort(sorted, cuts.size(), [](const Cut& a, const Cut& b) noexcept {
        if (a.right != b.right) {
          return a.right ? 1 : -1;
        }
        return CompareOp{}(a.y, b.y);
      });

      // For simple contours crossings alternate. A stack also preserves the directed
      // winding contribution of nested crossings on self-intersecting contours.
      size_t n = 0;
      for (size_t i = 0; i < cuts.size(); i++) {
        Cut a = sorted[i];
        if (n && sorted[n - 1].entering != a.entering && sorted[n - 1].right == a.right) {
          Cut b = sorted[--n];
          data[a.entering ? b.edge : a.edge].next = a.entering ? a.edge : b.edge;
        }
        else {
          sorted[n++] = a;
        }
      }
      if (n) {
        return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
      }
    }

    for (size_t i = 0; i < edges.size(); i++) {
      if (data[i].next == SIZE_MAX) {
        continue;
      }
      warp.last_region = SIZE_MAX;
      warp.start_region = SIZE_MAX;
      size_t j = i;
      do {
        size_t next = data[j].next;
        data[j].next = SIZE_MAX;
        auto q = Geometry::quad_ref(points.data() + j * 3);
        BL_PROPAGATE(warp.warp_monotonic(q, data[j].is_line));
        BLPoint p = points[next * 3];
        if (q[2] != p) {
          BL_PROPAGATE(warp.line_to(q[2], p));
        }
        j = next;
      } while (j != i);
      BL_PROPAGATE(warp.close());
    }
    return BL_SUCCESS;
  }
};

// Clips a source figure against one spine figure's X interval before warping the retained pieces.
struct SourceClipper {
  PathBuilder& warp;
  BLPoint origin;
  double min_x;
  double max_x;
  ClippedContour* contour;

  BLPoint last{};
  bool continues = false;

  BLResult move_to(const BLPoint& p, const PathIterator& it) noexcept {
    if (!contour) {
      warp.start_region = warp.initial_region(p.x + origin.x, it);
    }
    return BL_SUCCESS;
  }

  BLResult line_to(const BLPoint& a, const BLPoint& b) noexcept {
    BLPoint p0 = a + origin;
    BLPoint p1 = b + origin;
    BLPoint points[3] = {p0, Math::lerp(p0, p1), p1};
    return clip_monotonic(Geometry::quad_ref(points), true);
  }

  BLResult quad_to(Geometry::QuadRef input) noexcept {
    BLPoint points[3] = {input[0] + origin, input[1] + origin, input[2] + origin};
    return split_at_x_extremum(Geometry::quad_ref(points), [&](Geometry::QuadRef quad) noexcept {
      return clip_monotonic(quad, false);
    });
  }

  BLResult close() noexcept {
    BL_ASSERT(contour != nullptr);
    return contour->finish(warp, max_x);
  }

  BLResult emit(Geometry::QuadRef quad, bool is_line, bool uncut_end) noexcept {
    if (contour) {
      // Caps are reconstructed below. Keeping a boundary-only excursion here would
      // reintroduce a dangling edge on the side without any interior.
      if (quad[0].x == quad[2].x && (quad[0].x == min_x || quad[0].x == max_x)) {
        return BL_SUCCESS;
      }
      return contour->append(quad, is_line);
    }

    if (!continues || last != quad[0]) {
      warp.last_region = SIZE_MAX;
    }
    BL_PROPAGATE(warp.warp_monotonic(quad, is_line));
    last = quad[2];
    continues = uncut_end;
    return BL_SUCCESS;
  }

  BLResult clip_monotonic(Geometry::QuadRef quad, bool is_line) noexcept {
    double a = quad[0].x;
    double b = quad[2].x;
    if (!Math::is_finite(quad[0], quad[2], b - a)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }

    double x0 = bl_clamp(a, min_x, max_x);
    double x1 = bl_clamp(b, min_x, max_x);
    if (x0 == a && x1 == b) {
      return emit(quad, is_line, true);
    }
    if (x0 == x1) {
      continues = false;
      return BL_SUCCESS;
    }

    double t0 = a == x0 ? 0.0 : parameter_at_x(quad, is_line, x0);
    double t1 = b == x1 ? 1.0 : parameter_at_x(quad, is_line, x1);
    if (t0 >= t1) {
      continues = false;
      return BL_SUCCESS;
    }

    Geometry::Quad part;
    Geometry::quad_split_between(quad, part, t0, t1);
    part[0].x = x0;
    part[2].x = x1;
    continues &= a == x0;
    return emit(Geometry::quad_ref(part), is_line, b == x1);
  }
};

static BLResult warp_clipped_path(
  BLPath& mapped,
  BLPathView source,
  const Spine& spine,
  const BLPoint& origin,
  double tolerance,
  bool flat_corners,
  bool clip_source
) noexcept {
  size_t figure_count = spine.figure_starts.size();
  double spine_length = spine.boundary(spine.spans.size());

  PathIterator it(source);
  while (it.has_command()) {
    SourceFigure figure = next_source_figure(it, origin.x);

    if (clip_source && (figure.max_x < 0.0 || figure.min_x > spine_length)) {
      continue;
    }

    if (!figure.closed) {
      // Open figures can be split as they are traversed, preserving the order of the surviving pieces.
      PathBuilder warp{spine, tolerance * tolerance, BLPoint{}, flat_corners, mapped, 0, SIZE_MAX, figure_count > 1};
      if (figure.view.vertex_count == 1) {
        BL_PROPAGATE(warp.move_to(figure.view.vertex_data[0] + origin, PathIterator(figure.view)));
      }
      else {
        double min_x = clip_source ? 0.0 : -Math::inf<double>();
        double max_x = clip_source ? spine_length : Math::inf<double>();
        SourceClipper clipper{warp, origin, min_x, max_x, nullptr};
        BL_PROPAGATE(walk_path(figure.view, clipper));
      }
      continue;
    }

    size_t last_figure = spine.figure_at(figure.max_x);
    for (size_t index = spine.figure_at(figure.min_x); index <= last_figure; index++) {
      bool first = index == 0;
      bool last = index + 1 == figure_count;
      size_t first_region = spine.figure_starts[index];
      size_t last_region = last ? spine.spans.size() : spine.figure_starts[index + 1] - 1;
      double min_x = first && !clip_source ? -Math::inf<double>() : spine.boundary(first_region - 1);
      double max_x = last && !clip_source ? Math::inf<double>() : spine.boundary(last_region);

      // A closed contour merely touching the interval contributes no area on this side.
      if (figure.min_x < figure.max_x && (figure.max_x <= min_x || figure.min_x >= max_x)) {
        continue;
      }

      PathBuilder warp{spine, tolerance * tolerance, origin, flat_corners, mapped,
                       first && !clip_source ? 0 : first_region, last && !clip_source ? last_region + 1 : last_region};
      if (figure.min_x >= min_x && figure.max_x <= max_x) {
        BL_PROPAGATE(walk_path(figure.view, warp));
      }
      else {
        warp.origin.reset();
        ClippedContour contour;
        SourceClipper clipper{warp, origin, min_x, max_x, &contour};
        BL_PROPAGATE(walk_path(figure.view, clipper));
      }
    }
  }
  return BL_SUCCESS;
}

static bool fits_in_interval(BLPathView source, double origin_x, double end_x) noexcept {
  for (size_t i = 0; i < source.vertex_count; i++) {
    double x = source.vertex_data[i].x + origin_x;
    if (!(x >= 0.0 && x <= end_x)) {
      return false;
    }
  }

  return true;
}

static BLResult map_affine(BLPath& mapped, BLPathView source, const Spine& spine, const BLPoint& origin) noexcept {
  BLPoint base(0.0, 0.0);
  BLPoint tangent(1.0, 0.0);
  if (!spine.spans.is_empty()) {
    base = spine.points[0];
    tangent = spine.points[1];
  }

  BLPoint normal = Geometry::normal(tangent);
  bool is_translation = tangent == BLPoint(1.0, 0.0);
  BLPoint* vertices;
  uint8_t* controls;
  BL_PROPAGATE(mapped.add_uninitialized(source.vertex_count, source.control_data_size, &vertices, &controls));
  memcpy(controls - source.control_data_size, source.control_data_rev - source.control_data_size, source.control_data_size);

  for (size_t i = 0; i < source.vertex_count; i++) {
    BLPoint p = source.vertex_data[i] + origin;
    BLPoint dst = is_translation ? base + p : base + tangent * p.x + normal * p.y;
    if (!Math::is_finite(dst)) {
      return bl_make_error(BL_ERROR_INVALID_GEOMETRY);
    }
    vertices[i] = dst;
  }

  return BL_SUCCESS;
}

} // {bl::PathOnPathDetail}

// PathOnPath - API
// ================

BL_API_IMPL BLResult bl_path_on_path_init(BLPathOnPathCore* self) noexcept {
  return bl::ObjectLayer::init_object(self);
}

BL_API_IMPL BLResult bl_path_on_path_init_move(BLPathOnPathCore* self, BLPathOnPathCore* other) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(other));
  return bl::ObjectLayer::move_object(self, other);
}

BL_API_IMPL BLResult bl_path_on_path_init_weak(BLPathOnPathCore* self, const BLPathOnPathCore* other) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(other));
  return bl::ObjectLayer::copy_object(self, other);
}

BL_API_IMPL BLResult bl_path_on_path_destroy(BLPathOnPathCore* self) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(self));
  return bl::ObjectLayer::release_object(self);
}

BL_API_IMPL BLResult bl_path_on_path_reset(BLPathOnPathCore* self) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(self));
  return bl::ObjectLayer::reset_object(self);
}

BL_API_IMPL BLResult bl_path_on_path_assign_move(BLPathOnPathCore* self, BLPathOnPathCore* other) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(self));
  BL_ASSERT(bl::ObjectLayer::is_object_valid(other));
  return bl::ObjectLayer::assign_object_move(self, other);
}

BL_API_IMPL BLResult bl_path_on_path_assign_weak(BLPathOnPathCore* self, const BLPathOnPathCore* other) noexcept {
  BL_ASSERT(bl::ObjectLayer::is_object_valid(self));
  BL_ASSERT(bl::ObjectLayer::is_object_valid(other));
  return bl::ObjectLayer::assign_object_weak(self, other);
}

BL_API_IMPL BLResult bl_path_on_path_create(BLPathOnPathCore* self, const BLPathCore* spine, const BLApproximationOptions* approx_options) noexcept {
  BL_USING_DETAIL(bl::PathOnPathDetail);
  BL_ASSERT(ObjectLayer::is_object_valid(self));
  BL_ASSERT(ObjectLayer::is_object_valid(spine));

  BLPathView spine_view = spine->dcast().view();
  PathInfo info;
  BL_PROPAGATE(validate_path(spine_view, info));

  if (!approx_options && spine_view.control_data_size == 0) {
    return ObjectLayer::reset_object(self);
  }

  const BLApproximationOptions& options = approx_options ? *approx_options : bl_default_approximation_options;
  if (!Math::is_finite(options.simplify_tolerance, options.offset_parameter) ||
      options.simplify_tolerance <= 0.0f || options.offset_parameter <= 0.0f) {
    return bl_make_error(BL_ERROR_INVALID_VALUE);
  }

  BLPathOnPath prepared;
  BL_PROPAGATE(ObjectLayer::alloc_impl_t<PathOnPathPrivateImpl>(&prepared, BL_OBJECT_TYPE_PATH_ON_PATH));
  PathOnPathPrivateImpl* impl = ObjectLayer::get_impl(&prepared);
  bl_call_ctor(*impl);
  impl->prepared_spine.approx_options = options;
  BL_PROPAGATE(bl_path_init_weak(&impl->spine, spine));

  BLPath normalized;
  if (info.normalize_weights) {
    BL_PROPAGATE(normalize_conics(spine_view, normalized));
    spine_view = normalized.view();
  }
  BL_PROPAGATE(walk_path(spine_view, impl->prepared_spine));
  return ObjectLayer::assign_object_move<BLPathOnPathCore>(self, &prepared);
}

BL_API_IMPL BLResult bl_path_on_path_apply(const BLPathOnPathCore* self, BLPathCore* dst, const BLPathCore* src, const BLPoint* origin, BLPathOnPathFlags flags) noexcept {
  BL_USING_DETAIL(bl::PathOnPathDetail);
  BL_ASSERT(ObjectLayer::is_object_valid(self));
  BL_ASSERT(ObjectLayer::is_object_valid(dst));
  BL_ASSERT(ObjectLayer::is_object_valid(src));

  if (!Math::is_finite(*origin)) {
    return bl_make_error(BL_ERROR_INVALID_VALUE);
  }

  BLPathView src_view = src->dcast().view();
  PathInfo info;
  BL_PROPAGATE(validate_path(src_view, info));
  if (src_view.control_data_size == 0) {
    return BL_SUCCESS;
  }

  const Spine& spine = ObjectLayer::get_impl(self)->prepared_spine;
  bool clip_source = (flags & BL_PATH_ON_PATH_CLIP_SOURCE) != 0;
  if (clip_source && spine.spans.is_empty()) {
    return BL_SUCCESS;
  }

  BLPath normalized;
  if (info.normalize_weights) {
    BL_PROPAGATE(normalize_conics(src_view, normalized));
    src = &normalized;
    src_view = normalized.view();
  }

  if (spine.spans.is_empty() && *origin == BLPoint(0.0, 0.0)) {
    return bl_path_add_path(dst, src);
  }

  BLPath mapped;
  bool single_line = spine.spans.size() == 1 && spine.spans[0].is_line;
  if (spine.spans.is_empty() || (single_line && (!clip_source || fits_in_interval(src_view, origin->x, spine.spans[0].end_length)))) {
    // An affine map preserves the original commands, including cubic and rational conic segments.
    BL_PROPAGATE(map_affine(mapped, src_view, spine, *origin));
  }
  else {
    double tolerance = double(spine.approx_options.simplify_tolerance);
    bool flat_corners = (flags & BL_PATH_ON_PATH_FLAT_CORNERS) != 0;

    BLPoint offset = *origin;
    QuadraticPath quadratics{BLPath{}, spine, offset, tolerance};
    if (info.has_curves) {
      BL_PROPAGATE(quadratics.path.reserve(bl_path_get_byte_size(src)));
      BL_PROPAGATE(walk_path(src_view, quadratics));
      src = &quadratics.path;
      src_view = quadratics.path.view();
      offset.reset();
    }

    BL_PROPAGATE(mapped.reserve(bl_path_get_byte_size(src)));
    if (clip_source || spine.figure_starts.size() > 1) {
      BL_PROPAGATE(warp_clipped_path(mapped, src_view, spine, offset, tolerance, flat_corners, clip_source));
    }
    else {
      PathBuilder builder{spine, tolerance * tolerance, offset, flat_corners, mapped};
      BL_PROPAGATE(walk_path(src_view, builder));
    }
  }

  // Commit only after warping succeeds, including when source and destination alias.
  if (mapped.is_empty()) {
    return BL_SUCCESS;
  }
  if (PathDetail::is_empty(dst)) {
    return bl_path_assign_move(dst, &mapped);
  }
  return bl_path_add_path(dst, &mapped);
}

// PathOnPath - Runtime Registration
// =================================

void bl_path_on_path_rt_init(BLRuntimeContext*) noexcept {
  BL_USING_DETAIL(bl::PathOnPathDetail);
  constexpr BLObjectType type = BL_OBJECT_TYPE_PATH_ON_PATH;

  auto* null_impl = new (Internal::PlacementNew{null_impl_storage}) EternalImpl{};
  null_impl->impl.prepared_spine.approx_options = bl_default_approximation_options;
  bl_path_init(&null_impl->impl.spine);
  ObjectLayer::init_dyn(&bl_object_defaults[type], type, 0, &null_impl->impl);
}
