// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_GEOMETRY_INTERSECT_P_H_INCLUDED
#define BLEND2D_GEOMETRY_INTERSECT_P_H_INCLUDED

#include <blend2d/axl/fixedarray_p.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/geometry/commons_p.h>

//! \cond INTERNAL
//! \addtogroup blend2d_geometry
//! \{

namespace bl::Geometry {

//! \name Curve Intersection Operations
//!
//! Curve Intersection Primitives
//! -----------------------------
//!
//! These primitives intersect two parametric operands and the PRIMARY output is the parameter pair on the two
//! operands (`t` on operand 0, `t`/`s` on operand 1). A curve-preserving boolean engine splits the operands at
//! those parameters (via `quad_split_between`) to produce exact sub-curves; the intersection point itself is
//! secondary and only used for snapping/reconciliation.
//!
//! \{

//! Epsilon used to classify isolated intersections (endpoint/tangency tests) and to detect degenerate overlaps.
static constexpr double kIntersectEpsilon = 1e-9;

//! How two parametric primitives meet at an isolated intersection.
enum class IntersectionKind : uint32_t {
  kCross    = 0,  //!< Transversal crossing (distinct tangents) — winding flips here.
  kTangent  = 1,  //!< Tangential contact (parallel tangents, even-multiplicity root) — winding does NOT flip.
  kEndpoint = 2   //!< Contact at a curve endpoint (t at 0 or 1 on either operand).
};

//! A single isolated intersection between two parametric primitives.
struct CurveIntersection {
  double t0;              //!< Parameter on operand 0, in [0, 1].
  double t1;              //!< Parameter on operand 1, unrestricted for an infinite line.
  BLPoint point;          //!< Reconciled contact point — caller stamps this into both split halves.
  IntersectionKind kind;  //!< Contact classification.
  int32_t cross_sign;     //!< sign(cross(tangent0, tangent1)): +1/-1 for kCross, 0 for kTangent.
};

//! A coincident arc shared by both operands, monotone on each operand.
struct CurveOverlap {
  double t0_min, t0_max;  //!< Shared sub-range on operand 0.
  double t1_min, t1_max;  //!< Shared sub-range on operand 1.
  bool opposite;          //!< Arcs traverse the shared range in opposite directions.
};

//! Each collinear quadratic may reverse once, giving at most two monotone spans per operand.
struct CurveIntersectionResult {
  FixedArray<CurveIntersection, 4> hits;
  FixedArray<CurveOverlap, 4> overlaps;

  BL_INLINE void reset() noexcept { hits.clear(); overlaps.clear(); }
};

//! \name Shared Classification
//! \{

//! Returns true if parameter `t` lies on a curve endpoint (within `epsilon`).
static BL_INLINE bool is_endpoint_param(double t, double epsilon) noexcept {
  return (t <= epsilon) | (t >= 1.0 - epsilon);
}

//! Classifies an isolated intersection from the operand tangents at the hit, then appends it to `out.hits`.
//!
//! `tg0` and `tg1` are the (unnormalized) tangents of operand 0 and operand 1 at the intersection. The
//! `endpoint` flag is set by the caller when either parameter lies on a curve endpoint (t==0 or t==1); it
//! wins over the cross/tangent decision but `cross_sign` is still recorded so winding can be resolved.
static BL_INLINE void intersect_classify_and_append(CurveIntersectionResult& out, double t0, double t1,
                                                    const BLPoint& point, const BLPoint& tg0, const BLPoint& tg1,
                                                    bool endpoint, double epsilon) noexcept {
  double cr = cross(tg0, tg1);

  // Tangential when the tangents are (near-)parallel relative to their magnitudes.
  double mag = magnitude_squared(tg0) * magnitude_squared(tg1);
  bool tangent = bl_abs(cr) <= epsilon * Math::sqrt(mag);

  CurveIntersection hit;
  hit.t0 = t0;
  hit.t1 = t1;
  hit.point = point;
  hit.cross_sign = tangent ? int32_t(0) : (cr > 0.0 ? int32_t(1) : int32_t(-1));
  hit.kind = endpoint ? IntersectionKind::kEndpoint
                      : (tangent ? IntersectionKind::kTangent : IntersectionKind::kCross);

  if (out.hits.size() < out.hits.capacity()) {
    out.hits.append(hit);
  }
}

//! \}

//! \name Quad/Line Intersection
//! \{

namespace Intersect_ {

// A collinear quadratic may cover the same interval twice. Split once at the stationary
// point and retain the original t range and normalized scalar control of each traversal.
struct LineSpan {
  double t0, t1;
  double s0, s1;
  double control;

  BL_INLINE double parameter(double u) const noexcept {
    if (u <= 0.0)
      return t0;
    if (u >= 1.0)
      return t1;
    return lerp(t0, t1, quad_invert_monotone(control, u));
  }
};

static BL_INLINE size_t line_spans(LineSpan spans[2], double start, double control, double end) noexcept {
  double a = control - start;
  double b = end - control;
  if ((a < 0.0 && b > 0.0) || (a > 0.0 && b < 0.0)) {
    double t = a / (a - b);
    double peak = lerp(start, control, t);
    spans[0] = {0.0, t, start, peak, 1.0};
    spans[1] = {t, 1.0, peak, end, 0.0};
    return 2;
  }
  spans[0] = {0.0, 1.0, start, end, start == end ? 0.0 : a / (end - start)};
  return 1;
}

// Clip each traversal independently, inverting the quadratic projection at both boundaries.
static BL_INLINE void quad_line_overlap(QuadRef quad, const BLPoint& l0, const BLPoint& d, double d_len2,
                                        bool segment, CurveIntersectionResult& out, double epsilon) noexcept {
  LineSpan spans[2];
  size_t count = line_spans(spans, dot(quad[0] - l0, d) / d_len2,
                                  dot(quad[1] - l0, d) / d_len2,
                                  dot(quad[2] - l0, d) / d_len2);
  for (size_t i = 0; i < count; i++) {
    const LineSpan& span = spans[i];
    double lo = bl_min(span.s0, span.s1);
    double hi = bl_max(span.s0, span.s1);
    if (segment) {
      lo = bl_max(lo, 0.0);
      hi = bl_min(hi, 1.0);
      if (lo > hi) {
        continue;
      }
    }

    bool opposite = span.s1 < span.s0;
    double ds = span.s1 - span.s0;
    double t0 = ds == 0.0 ? span.t0 : span.parameter(((opposite ? hi : lo) - span.s0) / ds);
    if (lo == hi) {
      // A point curve or a single contact with a segment endpoint. Count a reversal only once.
      if (out.hits.is_empty() || out.hits.back().t0 != t0) {
        intersect_classify_and_append(out, t0, lo, quad_evaluate_precise(quad, t0), d, d, true, epsilon);
      }
      continue;
    }

    double t1 = span.parameter(((opposite ? lo : hi) - span.s0) / ds);
    out.overlaps.append({t0, t1, lo, hi, opposite});
  }
}

} // {Intersect_}

//! Intersects a quadratic with a segment or an infinite line. Only a segment has endpoints
//! and restricts the line parameter to [0, 1]. A zero-length line has no direction.
static BL_INLINE void quad_line_intersect(QuadRef quad, const BLPoint& l0, const BLPoint& l1, bool segment,
                                          CurveIntersectionResult& out, double epsilon = kIntersectEpsilon) noexcept {
  out.reset();
  BLPoint d = l1 - l0;
  double d_len2 = magnitude_squared(d);
  if (d_len2 == 0.0) {
    return;
  }

  QuadCoefficients qc = quad_coefficients(quad);
  BLPoint n = normal(d);
  double a = dot(n, qc.a);
  double b = dot(n, qc.b);
  double c = dot(n, qc.c - l0);
  // Moving the defining points along an infinite line must not change its tolerance.
  double tol = epsilon * Math::sqrt(d_len2) * (1.0 + magnitude(qc.a) + magnitude(qc.b));
  if (bl_abs(a) <= tol && bl_abs(b) <= tol && bl_abs(c) <= tol) {
    Intersect_::quad_line_overlap(quad, l0, d, d_len2, segment, out, epsilon);
    return;
  }

  double roots[2];
  size_t count = Math::quad_roots(roots, a, b, c, 0.0, 1.0);
  for (size_t i = 0; i < count; i++) {
    double t = roots[i];
    // quad_roots() clamps a negative discriminant to zero. Reject roots with a large residual.
    if (bl_abs(Math::madd(Math::madd(a, t, b), t, c)) > tol) {
      continue;
    }

    BLPoint p = quad_evaluate_precise(quad, t);
    double s = dot(p - l0, d) / d_len2;
    if (segment) {
      if (s < -epsilon || s > 1.0 + epsilon) {
        continue;
      }
      s = bl_clamp(s, 0.0, 1.0);
    }
    bool endpoint = is_endpoint_param(t, epsilon) || (segment && is_endpoint_param(s, epsilon));
    intersect_classify_and_append(out, t, s, p, qc.a * (2.0 * t) + qc.b, d, endpoint, epsilon);
  }
}

//! Returns the isolated parameter pairs, excluding overlapping spans.
static BL_INLINE size_t quad_line_intersect_params(QuadRef quad, const BLPoint& l0, const BLPoint& l1,
                                                   bool segment, double t_out[2], double s_out[2]) noexcept {
  CurveIntersectionResult result;
  quad_line_intersect(quad, l0, l1, segment, result);
  for (size_t i = 0; i < result.hits.size(); i++) {
    t_out[i] = result.hits[i].t0;
    s_out[i] = result.hits[i].t1;
  }
  return result.hits.size();
}

//! \}

//! \name Quad/Quad Intersection
//! \{

namespace Intersect_ {

//! Computes the control-point bounding box of a quad.
static BL_INLINE BLBox quad_control_box(const Quad<BLPoint>& q) noexcept {
  return BLBox(
    bl_min(bl_min(q.vtx[0].x, q.vtx[1].x), q.vtx[2].x),
    bl_min(bl_min(q.vtx[0].y, q.vtx[1].y), q.vtx[2].y),
    bl_max(bl_max(q.vtx[0].x, q.vtx[1].x), q.vtx[2].x),
    bl_max(bl_max(q.vtx[0].y, q.vtx[1].y), q.vtx[2].y));
}

//! Squared length of a box diagonal.
static BL_INLINE double box_diagonal_squared(const BLBox& box) noexcept {
  double dx = box.x1 - box.x0;
  double dy = box.y1 - box.y0;
  return dx * dx + dy * dy;
}

//! Returns true if two boxes overlap when both are inflated by `margin`.
static BL_INLINE bool boxes_overlap(const BLBox& a, const BLBox& b, double margin) noexcept {
  return (a.x1 + margin >= b.x0) & (b.x1 + margin >= a.x0) &
         (a.y1 + margin >= b.y0) & (b.y1 + margin >= a.y0);
}

// A(t) = a*t^2 + b*t + c has t = cross(a, A(t)-c) / cross(a, b).
// If B(u) traces the same parabola then t = start + step*u. Verify all three vector
// coefficients of A(start + step*u) against B(u) before clipping the two parameter ranges.
static BL_INLINE bool shared_parabola(const QuadCoefficients& a, const QuadCoefficients& b, double det,
                                      double epsilon, double& start, double& step) noexcept {
  BLPoint delta = b.c - a.c;
  start = cross(a.a, delta) / det;
  step = cross(a.a, b.b) / det;
  double tol_sq = Math::square(epsilon) * bl_max(magnitude_squared(b.a), magnitude_squared(b.b));
  return step != 0.0 &&
         magnitude_squared(a.a * (step * step) - b.a) <= tol_sq &&
         magnitude_squared((a.a * (2.0 * start) + a.b) * step - b.b) <= tol_sq &&
         magnitude_squared((a.a * start + a.b) * start - delta) <= tol_sq;
}

// Reduce a line-like second operand to one or two finite line segments. Map each segment's
// local parameters back to the original quadratic, including both traversals of a reversal.
static BL_INLINE size_t intersect_linear_quad(QuadRef a, QuadRef b, double ta[4], double tb[4],
                                              FixedArray<CurveOverlap, 4>& overlaps, double epsilon, bool swap) noexcept {
  if (swap) {
    axl::swap(ta, tb);
  }

  BLPoint d = b[2] - b[0];
  if (is_zero(d)) {
    d = b[1] - b[0];
  }
  if (is_zero(d)) {
    // A point has no direction. Solve along the axis with the larger variation and check both coordinates.
    QuadCoefficients q = quad_coefficients(a);
    BLPoint c = q.c - b[0];
    BLPoint extent = bl_max(bl_abs(q.a), bl_abs(q.b));
    bool use_x = extent.x > extent.y;
    double scale = bl_max(extent.x, extent.y);
    if (scale == 0.0) {
      ta[0] = tb[0] = 0.0;
      return size_t(is_zero(c));
    }
    double roots[2];
    size_t n = use_x ? Math::quad_roots(roots, q.a.x, q.b.x, c.x, 0.0, 1.0)
                     : Math::quad_roots(roots, q.a.y, q.b.y, c.y, 0.0, 1.0);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
      if (length_squared(quad_evaluate_precise(a, roots[i]), b[0]) <= Math::square(epsilon * scale)) {
        ta[count] = roots[i];
        tb[count++] = 0.0;
      }
    }
    return count;
  }

  bool use_x = bl_abs(d.x) > bl_abs(d.y);
  LineSpan spans[2];
  size_t n = use_x ? line_spans(spans, b[0].x, b[1].x, b[2].x)
                   : line_spans(spans, b[0].y, b[1].y, b[2].y);
  size_t count = 0;
  for (size_t i = 0; i < n; i++) {
    const LineSpan& span = spans[i];
    CurveIntersectionResult result;
    quad_line_intersect(a, quad_evaluate_precise(b, span.t0), quad_evaluate_precise(b, span.t1), true, result, epsilon);
    for (size_t j = 0; j < result.hits.size(); j++) {
      double t = result.hits[j].t0;
      double u = span.parameter(result.hits[j].t1);
      bool duplicate = false;
      for (size_t k = 0; k < count; k++) {
        duplicate |= bl_abs(t - ta[k]) <= epsilon && bl_abs(u - tb[k]) <= epsilon;
      }
      if (!duplicate) {
        ta[count] = t;
        tb[count++] = u;
      }
    }
    for (size_t j = 0; j < result.overlaps.size(); j++) {
      CurveOverlap o = result.overlaps[j];
      o.t1_min = span.parameter(o.t1_min);
      o.t1_max = span.parameter(o.t1_max);
      if (swap) {
        axl::swap(o.t0_min, o.t1_min);
        axl::swap(o.t0_max, o.t1_max);
      }
      overlaps.append(o);
    }
  }
  return count;
}

//! Refines an intersection candidate by Newton iteration on `F(t, u) = A(t) - B(u) = 0`.
//!
//! On a true tangency the Jacobian `[A'(t), -B'(u)]` is singular, so a plain Newton step explodes. We keep the
//! lowest-residual iterate seen and, when the Jacobian is near-singular, fall back to a damped gradient step
//! (Gauss-Newton with `J^T`) which still drives the residual down along the well-conditioned direction.
//!
//! `geo_tol` is a geometric (distance) tolerance: the candidate is accepted when the best residual magnitude is
//! within `geo_tol`. `t`/`u` are updated in place to the best iterate.
static BL_INLINE bool quad_quad_newton(QuadRef a, QuadRef b, double& t, double& u, double geo_tol) noexcept {
  QuadDerivativeCoefficients da = quad_derivative_coefficients(a);
  QuadDerivativeCoefficients db = quad_derivative_coefficients(b);

  double best_t = t;
  double best_u = u;
  double best_res = magnitude_squared(quad_evaluate_precise(a, t) - quad_evaluate_precise(b, u));

  double geo_tol_sq = geo_tol * geo_tol;
  double det_eps = bl_max(geo_tol, 1e-30);

  for (uint32_t iter = 0; iter < 24; iter++) {
    BLPoint f = quad_evaluate_precise(a, t) - quad_evaluate_precise(b, u);

    // Jacobian columns: `A'(t)` and `-B'(u)`.
    BLPoint ja = da.a * t + da.b;
    BLPoint jb = db.a * u + db.b;  // B'(u); the Jacobian's second column is `-jb`.

    // J = [ ja.x  -jb.x ]   solve `J * [dt, du]^T = -f`.
    //     [ ja.y  -jb.y ]
    double det = Math::msub(ja.x, -jb.y, ja.y * -jb.x);

    double dt, du;
    if (bl_abs(det) > det_eps) {
      double inv = 1.0 / det;
      dt = (-f.x * -jb.y - (-f.y) * -jb.x) * inv;
      du = (ja.x * -f.y - ja.y * -f.x) * inv;
    }
    else {
      // Near-singular (tangency): damped gradient step `-alpha * J^T * f` along the conditioned direction.
      double g0 = dot(ja, f);      // d(0.5|f|^2)/dt
      double g1 = -dot(jb, f);     // d(0.5|f|^2)/du
      double denom = magnitude_squared(ja) + magnitude_squared(jb);
      double alpha = denom > 1e-30 ? 1.0 / denom : 0.0;
      dt = -alpha * g0;
      du = -alpha * g1;
    }

    t = bl_clamp(t + dt, 0.0, 1.0);
    u = bl_clamp(u + du, 0.0, 1.0);

    double res = magnitude_squared(quad_evaluate_precise(a, t) - quad_evaluate_precise(b, u));
    if (res < best_res) {
      best_res = res;
      best_t = t;
      best_u = u;
    }

    if (res <= geo_tol_sq) {
      break;
    }
  }

  t = best_t;
  u = best_u;
  return best_res <= geo_tol_sq;
}

//! A sub-curve over a parameter sub-range, used by the subdivision work stack.
struct SubQuad {
  Quad<BLPoint> q;  //!< Control points of the sub-curve.
  double t0, t1;    //!< Parameter sub-range on the original curve.
};

} // {Intersect_}

//! Quad × quad intersection kernel using bbox-pruned recursive subdivision followed by Newton refinement.
//!
//! Returns the number of intersection candidates [0..4]. Writes the parameter on `a` into `ta_out` and the
//! parameter on `b` into `tb_out`.
//!
//! Shared arcs are reported separately from isolated parameter pairs.
static BL_INLINE size_t quad_quad_intersect_params(QuadRef a, QuadRef b, double ta_out[4], double tb_out[4],
                                                   double epsilon, FixedArray<CurveOverlap, 4>& overlaps) noexcept {
  using namespace Intersect_;
  overlaps.clear();

  QuadCoefficients qa = quad_coefficients(a);
  QuadCoefficients qb = quad_coefficients(b);
  double det = cross(qa.a, qa.b);
  if (det == 0.0) {
    return intersect_linear_quad(b, a, ta_out, tb_out, overlaps, epsilon, true);
  }
  if (cross(qb.a, qb.b) == 0.0) {
    return intersect_linear_quad(a, b, ta_out, tb_out, overlaps, epsilon, false);
  }

  double start, step;
  if (shared_parabola(qa, qb, det, epsilon, start, step)) {
    double end = start + step;
    double lo = bl_max(bl_min(start, end), 0.0);
    double hi = bl_min(bl_max(start, end), 1.0);
    double tol = epsilon * bl_min(1.0, bl_abs(step));
    if (lo > hi + tol) {
      return 0;
    }
    if (hi - lo <= tol) {
      ta_out[0] = bl_clamp((lo + hi) * 0.5, 0.0, 1.0);
      tb_out[0] = bl_clamp((ta_out[0] - start) / step, 0.0, 1.0);
      return 1;
    }
    double u0 = bl_clamp((lo - start) / step, 0.0, 1.0);
    double u1 = bl_clamp((hi - start) / step, 0.0, 1.0);
    overlaps.append({lo, hi, bl_min(u0, u1), bl_max(u0, u1), step < 0.0});
    return 0;
  }

  // Geometric convergence tolerance derived from the operands' extents.
  BLBox box_a0 = quad_control_box(Quad<BLPoint>(a.vtx[0], a.vtx[1], a.vtx[2]));
  BLBox box_b0 = quad_control_box(Quad<BLPoint>(b.vtx[0], b.vtx[1], b.vtx[2]));
  double extent = Math::sqrt(bl_max(box_diagonal_squared(box_a0), box_diagonal_squared(box_b0)));
  double converge_tol = bl_max(extent * 1e-7, 1e-12);
  double converge_tol_sq = converge_tol * converge_tol;
  double overlap_margin = converge_tol;

  // Converged candidates are grouped into geometric clusters on the fly. Each cluster accumulates the running
  // sum of its members' parameters so its centroid (the seed for Newton) is computed over ALL members — this
  // is what makes a tangency (which yields a large, symmetric spread of overlapping sub-boxes) refine to its
  // true contact instead of an arbitrary cluster edge. Clusters are keyed by the geometric point of `a` at the
  // candidate's `ta`, since distinct intersections are well separated geometrically.
  struct Cluster {
    double ta_sum, tb_sum;  //!< Running sums of member parameters.
    BLPoint point;          //!< Representative point (first member) used for cluster matching.
    uint32_t n;             //!< Member count.
  };

  constexpr size_t kMaxClusters = 8;
  Cluster clusters[kMaxClusters];
  size_t cluster_count = 0;

  double cluster_radius = bl_max(extent * 1e-3, 1e-7);
  double cluster_radius_sq = cluster_radius * cluster_radius;

  // Explicit work stack for subdivision.
  constexpr size_t kStackCapacity = 200;
  SubQuad stack_a[kStackCapacity];
  SubQuad stack_b[kStackCapacity];

  stack_a[0].q.assign_curve(a.vtx[0], a.vtx[1], a.vtx[2]);
  stack_a[0].t0 = 0.0;
  stack_a[0].t1 = 1.0;
  stack_b[0].q.assign_curve(b.vtx[0], b.vtx[1], b.vtx[2]);
  stack_b[0].t0 = 0.0;
  stack_b[0].t1 = 1.0;
  size_t sp = 1;

  uint32_t processed = 0;
  constexpr uint32_t kMaxProcessed = 200000;

  while (sp != 0 && processed < kMaxProcessed) {
    processed++;
    sp--;
    SubQuad sa = stack_a[sp];
    SubQuad sb = stack_b[sp];

    BLBox bba = quad_control_box(sa.q);
    BLBox bbb = quad_control_box(sb.q);

    if (!boxes_overlap(bba, bbb, overlap_margin)) {
      continue;
    }

    double diag_a_sq = box_diagonal_squared(bba);
    double diag_b_sq = box_diagonal_squared(bbb);

    // Converged, or out of stack space: record a candidate at the sub-curves' parameter midpoints, merging it
    // into a geometric cluster.
    if ((diag_a_sq <= converge_tol_sq && diag_b_sq <= converge_tol_sq) || sp + 2 > kStackCapacity) {
      double ta_mid = (sa.t0 + sa.t1) * 0.5;
      double tb_mid = (sb.t0 + sb.t1) * 0.5;
      BLPoint pt = quad_evaluate_precise(a, ta_mid);

      bool merged = false;
      for (size_t k = 0; k < cluster_count; k++) {
        if (magnitude_squared(pt - clusters[k].point) <= cluster_radius_sq) {
          clusters[k].ta_sum += ta_mid;
          clusters[k].tb_sum += tb_mid;
          clusters[k].n++;
          merged = true;
          break;
        }
      }

      if (!merged && cluster_count < kMaxClusters) {
        clusters[cluster_count].ta_sum = ta_mid;
        clusters[cluster_count].tb_sum = tb_mid;
        clusters[cluster_count].point = pt;
        clusters[cluster_count].n = 1;
        cluster_count++;
      }
      continue;
    }

    // Split the curve with the larger bounding box at its mid-parameter, keeping the parameter sub-ranges.
    if (diag_a_sq >= diag_b_sq) {
      double tm = (sa.t0 + sa.t1) * 0.5;
      Quad<BLPoint> left, right;
      quad_split(quad_ref(sa.q), quad_out(left), quad_out(right));

      stack_a[sp].q = left;  stack_a[sp].t0 = sa.t0; stack_a[sp].t1 = tm;
      stack_b[sp] = sb;
      sp++;
      stack_a[sp].q = right; stack_a[sp].t0 = tm; stack_a[sp].t1 = sa.t1;
      stack_b[sp] = sb;
      sp++;
    }
    else {
      double tm = (sb.t0 + sb.t1) * 0.5;
      Quad<BLPoint> left, right;
      quad_split(quad_ref(sb.q), quad_out(left), quad_out(right));

      stack_a[sp] = sa;
      stack_b[sp].q = left;  stack_b[sp].t0 = sb.t0; stack_b[sp].t1 = tm;
      sp++;
      stack_a[sp] = sa;
      stack_b[sp].q = right; stack_b[sp].t0 = tm; stack_b[sp].t1 = sb.t1;
      sp++;
    }
  }

  // Refine each cluster centroid with Newton iteration. The centroid of a (symmetric) tangency spread sits on
  // the true contact, so refinement converges even though the per-iterate Jacobian is singular there. A final
  // geometric dedup guards against two clusters collapsing onto the same refined root.
  double refine_tol = bl_max(extent * 1e-9, 1e-12);
  double merge_tol = bl_max(extent * 1e-5, 1e-9);
  double merge_tol_sq = merge_tol * merge_tol;

  size_t count = 0;
  for (size_t i = 0; i < cluster_count; i++) {
    double ta = clusters[i].ta_sum / double(clusters[i].n);
    double tb = clusters[i].tb_sum / double(clusters[i].n);

    quad_quad_newton(a, b, ta, tb, refine_tol);

    // Accept only if the refined points actually coincide (rejects spurious clusters where the curves merely
    // came close but never met).
    BLPoint pa = quad_evaluate_precise(a, ta);
    BLPoint pb = quad_evaluate_precise(b, tb);
    if (magnitude_squared(pa - pb) > merge_tol_sq) {
      continue;
    }

    bool merged = false;
    for (size_t j = 0; j < count; j++) {
      BLPoint pj = quad_evaluate_precise(a, ta_out[j]);
      if (magnitude_squared(pa - pj) <= merge_tol_sq) {
        merged = true;
        break;
      }
    }

    if (!merged && count < 4) {
      ta_out[count] = ta;
      tb_out[count] = tb;
      count++;
    }
  }

  return count;
}

//! Classified quad × quad intersection.
//!
//! Reports isolated hits and each coincident span in the original parameter domains.
static BL_INLINE void quad_quad_intersect(QuadRef a, QuadRef b, CurveIntersectionResult& out,
                                          double epsilon = kIntersectEpsilon) noexcept {
  out.hits.clear();
  double ta[4];
  double tb[4];
  size_t count = quad_quad_intersect_params(a, b, ta, tb, epsilon, out.overlaps);

  QuadDerivativeCoefficients da = quad_derivative_coefficients(a);
  QuadDerivativeCoefficients db = quad_derivative_coefficients(b);

  for (size_t i = 0; i < count; i++) {
    BLPoint pa = quad_evaluate_precise(a, ta[i]);
    BLPoint pb = quad_evaluate_precise(b, tb[i]);
    BLPoint point = lerp(pa, pb, 0.5);

    BLPoint tg0 = da.a * ta[i] + da.b;
    BLPoint tg1 = db.a * tb[i] + db.b;

    bool endpoint = is_endpoint_param(ta[i], epsilon) || is_endpoint_param(tb[i], epsilon);
    intersect_classify_and_append(out, ta[i], tb[i], point, tg0, tg1, endpoint, epsilon);
  }
}

//! \}

//! \}

} // {bl::Geometry}

//! \}
//! \endcond

#endif // BLEND2D_GEOMETRY_INTERSECT_P_H_INCLUDED
