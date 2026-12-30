// This file is part of Blend2D project <https://blend2d.com>
//
// See LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/blend2d.h>
#include <blend2d-testing/commons/zero_bench.h>
#include <blend2d-testing/resources/shape_data.h>

namespace bl::Benchmarks {

static constexpr int kImageSize = 1024;
static constexpr int kShapeSizes[] = {8, 16, 32, 64, 128, 256, 512, 1024};
static constexpr size_t kShapeSizeCount = sizeof(kShapeSizes) / sizeof(kShapeSizes[0]);

static constexpr BLRectI shape_rect(int size) noexcept {
  int offset = (kImageSize - size) / 2;
  return BLRectI(offset, offset, size, size);
}

enum class PathKind : uint32_t {
  kLine,
  kPolygon,
  kQuad,
  kQuadExtrema,
  kQuadDegenerate,
  kCubic,
  kCubicExtrema,
  kCubicInflection,
  kCubicDegenerate,
  kConic,
  kConicExtrema,
  kConicSmallWeight,
  kConicLargeWeight,
  kCircle,
  kRoundedRect,
  kButterfly,
  kFish,
  kDragon,
  kWorld
};

class ContextOpsBenchmark : public ZeroBench::Benchmark {
public:
  BLImage _image;
  BLContext _context;
  BLArray<BLPath> _paths[kShapeSizeCount];
  PathKind _kind;
  uint32_t _path_count;
  uint32_t _segment_count;
  uint32_t _thread_count;
  bool _oversized;
  bool _stroke;

  ContextOpsBenchmark(const char* name, PathKind kind, uint32_t path_count, uint32_t segment_count, bool oversized, uint32_t thread_count, bool stroke) noexcept
    : _kind(kind),
      _path_count(path_count),
      _segment_count(segment_count),
      _thread_count(thread_count),
      _oversized(oversized),
      _stroke(stroke || kind == PathKind::kLine) {
    BLString s;
    s.assign_format("%s%s", stroke ? "Stroke" : "Fill", name);

    set_label(0, s.data());
    set_label(1, oversized ? "Oversized" : "Within");
  }

  BLResult make_path(BLPath& path, int shape_size, BLRandom& random, BLRandom& control_random) const noexcept {
    double outset = _oversized ? double(shape_size) * 0.5 : 0.0;
    double size = double(shape_size) + outset * 2.0;
    double area_min = double(shape_rect(shape_size).x) - outset;
    double area_max = area_min + size;

    auto random_point = [&](double min, double max) noexcept -> BLPoint {
      double origin = area_min + min * size;
      double extent = (max - min) * size;
      return BLPoint{origin + random.next_double() * extent, origin + random.next_double() * extent};
    };

    // Opposite corners make every oversized path cross the clip, including single lines.
    // The margin keeps curve control points inside the generation area.
    constexpr double kMargin = 1.0 / 32.0;
    BLPoint start = random_point(kMargin, 0.25);
    BL_PROPAGATE(path.move_to(start));

    uint32_t segment_count = _kind == PathKind::kPolygon ? _segment_count - 1u : _segment_count;
    for (uint32_t i = 0; i < segment_count; i++) {
      BLPoint end = random_point(i + 1u == segment_count ? 0.75 : kMargin, 1.0 - kMargin);

      uint32_t flags = control_random.next_uint32();
      double sample = control_random.next_double();
      double bend = (0.0625 + sample * 0.125) * ((flags & 0x1u) ? -1.0 : 1.0);

      auto inside_box = [&](double tx, double ty) noexcept -> BLPoint {
        return BLPoint{start.x + (end.x - start.x) * tx, start.y + (end.y - start.y) * ty};
      };

      // Move one coordinate beyond the endpoint box, toward the edge of the
      // generation area. Use the same axis and side for both cubic controls.
      auto outside_box = [&](double t) noexcept -> BLPoint {
        auto beyond = [&](double a, double b) noexcept -> double {
          if (flags & 0x2u) {
            return (bl_min(a, b) + area_min) * 0.5;
          }

          return (bl_max(a, b) + area_max) * 0.5;
        };

        BLPoint p = inside_box(t, t);
        if (flags & 0x1u) {
          p.x = beyond(start.x, end.x);
        }
        else {
          p.y = beyond(start.y, end.y);
        }
        return p;
      };

      switch (_kind) {
        case PathKind::kLine:
        case PathKind::kPolygon:
          BL_PROPAGATE(path.line_to(end));
          break;

        case PathKind::kQuad:
          BL_PROPAGATE(path.quad_to(inside_box(0.5, 0.5 + bend), end));
          break;

        case PathKind::kQuadExtrema:
          BL_PROPAGATE(path.quad_to(outside_box(0.5), end));
          break;

        case PathKind::kQuadDegenerate:
          BL_PROPAGATE(path.quad_to(start, end));
          break;

        case PathKind::kCubic:
          BL_PROPAGATE(path.cubic_to(inside_box(0.25, 0.25 + bend), inside_box(0.75, 0.75 + bend), end));
          break;

        case PathKind::kCubicExtrema:
          BL_PROPAGATE(path.cubic_to(outside_box(0.25), outside_box(0.75), end));
          break;

        case PathKind::kCubicInflection:
          // Opposite offsets put the controls on opposite sides of the chord.
          BL_PROPAGATE(path.cubic_to(inside_box(0.25, 0.25 + bend), inside_box(0.75, 0.75 - bend), end));
          break;

        case PathKind::kCubicDegenerate:
          BL_PROPAGATE(path.cubic_to(start, end, end));
          break;

        case PathKind::kConic:
          BL_PROPAGATE(path.conic_to(inside_box(0.5, 0.5 + bend), end, 0.5 + sample * 1.5));
          break;

        case PathKind::kConicExtrema:
          BL_PROPAGATE(path.conic_to(outside_box(0.5), end, 0.5 + sample * 1.5));
          break;

        case PathKind::kConicSmallWeight:
          BL_PROPAGATE(path.conic_to(inside_box(0.5, 0.5 + bend), end, 0.0625 + sample * 0.1875));
          break;

        case PathKind::kConicLargeWeight:
          BL_PROPAGATE(path.conic_to(inside_box(0.5, 0.5 + bend), end, 4.0 + sample * 12.0));
          break;

        default:
          return BL_ERROR_INVALID_VALUE;
      }

      start = end;
    }

    return _kind == PathKind::kLine ? BL_SUCCESS : path.close();
  }

  static BLResult make_resource_path(BLPath& path, Resources::ShapeKind kind, double origin, double size) noexcept {
    Resources::ShapeData data = Resources::get_shape_data(kind);
    path = Resources::shape_to_path(data, size, size);
    if (path.control_data_size() != data.size) {
      return BL_ERROR_OUT_OF_MEMORY;
    }

    return path.translate(BLPoint(origin, origin));
  }

  BLResult make_shape(BLPath& path, int shape_size) const noexcept {
    double origin = double(shape_rect(shape_size).x);
    double size = double(shape_size);

    // Center oversized geometry on the clip corner so its outline crosses the clip.
    if (_oversized) {
      origin -= size;
      size *= 2.0;
    }

    switch (_kind) {
      case PathKind::kCircle: {
        double radius = size * 0.5;
        return path.add_circle(BLCircle(origin + radius, origin + radius, radius));
      }

      case PathKind::kRoundedRect: {
        double height = size * 0.75;
        return path.add_round_rect(BLRoundRect(origin, origin + (size - height) * 0.5, size, height, size * 0.125));
      }

      case PathKind::kButterfly:
        return make_resource_path(path, Resources::ShapeKind::kButterfly, origin, size);

      case PathKind::kFish:
        return make_resource_path(path, Resources::ShapeKind::kFish, origin, size);

      case PathKind::kDragon:
        return make_resource_path(path, Resources::ShapeKind::kDragon, origin, size);

      case PathKind::kWorld:
        return make_resource_path(path, Resources::ShapeKind::kWorld, origin, size);

      default:
        return BL_ERROR_INVALID_VALUE;
    }
  }

  BLResult setup() noexcept {
    for (size_t size_index = 0; size_index < kShapeSizeCount; size_index++) {
      int shape_size = kShapeSizes[size_index];
      BLArray<BLPath>& paths = _paths[size_index];

      if (_segment_count == 0) {
        BLPath path;
        BL_PROPAGATE(make_shape(path, shape_size));
        BL_PROPAGATE(paths.resize(_path_count, path));
        continue;
      }

      // Reuse the same normalized geometry at every size and across curve variants.
      BLRandom random(0x1234u);
      BLRandom control_random(0x5678u);
      for (size_t i = 0; i < _path_count; i++) {
        BLPath path;
        BL_PROPAGATE(make_path(path, shape_size, random, control_random));
        BL_PROPAGATE(paths.append(path));
      }
    }

    BLContextCreateInfo create_info {};
    create_info.thread_count = _thread_count;

    BL_PROPAGATE(_image.create(kImageSize, kImageSize, BL_FORMAT_PRGB32));
    BL_PROPAGATE(_context.begin(_image, &create_info));
    BL_PROPAGATE(_context.clear_all());
    return _context.flush(BL_CONTEXT_FLUSH_SYNC);
  }

  void prepare(ZeroBench::Context& ctx) override {
    BLResult result = setup();
    if (result != BL_SUCCESS) {
      ctx.make_failed(bl_result_as_string(result));
      teardown();
    }
  }

  BLResult render(const BLArray<BLPath>& paths) noexcept {
    constexpr BLRgba32 kColor(0xFF4078B0u);
    for (const BLPath& path : paths) {
      BL_PROPAGATE(_stroke ? _context.stroke_path(path, kColor) : _context.fill_path(path, kColor));
    }
    return _context.flush(BL_CONTEXT_FLUSH_SYNC);
  }

  BLResult render_sizes(ZeroBench::Context& ctx) noexcept {
    for (size_t i = 0; i < kShapeSizeCount; i++) {
      // Oversized shapes cross a size-matched clip even when they fit on the framebuffer.
      if (_oversized) {
        BL_PROPAGATE(_context.restore_clipping());
        BL_PROPAGATE(_context.clip_to_rect(shape_rect(kShapeSizes[i])));
      }

      ZeroBench::Timer timer;
      timer.start();
      BL_PROPAGATE(render(_paths[i]));
      ctx.set_value(uint32_t(i), timer.elapsed());
    }
    return BL_SUCCESS;
  }

  void run(ZeroBench::Context& ctx) override {
    BLResult result = render_sizes(ctx);
    ctx.end_now();

    if (result != BL_SUCCESS) {
      ctx.make_failed(bl_result_as_string(result));
    }
    else if (uint32_t flags = _context.accumulated_error_flags()) {
      ZeroLib::StringTmp<96> message;
      message.append_format("Rendering context error flags 0x%08X", unsigned(flags));
      ctx.make_failed(message.data());
    }
  }

  void teardown() override {
    _context.reset();
    _image.reset();
    for (BLArray<BLPath>& paths : _paths) {
      paths.reset();
    }
  }
};

} // {bl::Benchmarks}

int main(int argc, char* argv[]) {
  using namespace bl::Benchmarks;

  ZeroBench::Runner runner(argc, argv);
  const ZeroLib::CmdLine& cmd_line = runner.cmd_line();

  if (cmd_line.has_arg("--help")) {
    printf("Usage: bl_bench_context_ops [options]\n"
           "Reports median render times by shape size on a 1024x1024 framebuffer.\n"
           "  --path-count=<uint>        How many paths to render in a single run (default=1)\n"
           "  --thread-count=<uint>      Rendering thread count (default 0, synchronous)\n"
           "  --stroke                   Stroke paths (default operation is fill)\n"
           "  --run=<pattern>            Run matching benchmarks (for example '*Conic*')\n"
           "  --iter-count=<uint>        Number of measured batches per benchmark\n"
           "  --max-iter-count=<uint>    Limit the automatic batch count\n"
           "  --warm-up-iters=<uint>     Limit warmup batches\n"
           "  --warm-up-nanos=<uint>     Warmup time in nanoseconds (default 1000000)\n"
           "  --no-color                 Disable colored output\n"
           "  --help                     Show usage and terminate without doing any benchmarks\n");
    return 0;
  }

  uint32_t path_count = cmd_line.value_as_uint("--path-count", 1);
  uint32_t thread_count = bl_min<uint32_t>(cmd_line.value_as_uint("--thread-count", 0), BL_RUNTIME_MAX_THREAD_COUNT);
  bool stroke = cmd_line.has_arg("--stroke");

#define BL_CONTEXT_OPS_CASE(NAME, KIND, SEGMENT_COUNT) \
    ZeroBench::BenchmarkRef::make<ContextOpsBenchmark>(NAME, KIND, path_count, SEGMENT_COUNT, false, thread_count, stroke), \
    ZeroBench::BenchmarkRef::make<ContextOpsBenchmark>(NAME, KIND, path_count, SEGMENT_COUNT, true, thread_count, stroke)

#define BL_CONTEXT_OPS_CASES(NAME, KIND) \
    BL_CONTEXT_OPS_CASE(NAME "5", KIND, 5u), \
    BL_CONTEXT_OPS_CASE(NAME "10", KIND, 10u), \
    BL_CONTEXT_OPS_CASE(NAME "100", KIND, 100u)

  ZeroBench::BenchmarkRef benchmarks[] = {
    BL_CONTEXT_OPS_CASES("Poly", PathKind::kPolygon),

    BL_CONTEXT_OPS_CASES("Quad", PathKind::kQuad),
    BL_CONTEXT_OPS_CASES("QuadExtrema", PathKind::kQuadExtrema),
    BL_CONTEXT_OPS_CASES("QuadDegenerate", PathKind::kQuadDegenerate),

    BL_CONTEXT_OPS_CASES("Cubic", PathKind::kCubic),
    BL_CONTEXT_OPS_CASES("CubicExtrema", PathKind::kCubicExtrema),
    BL_CONTEXT_OPS_CASES("CubicInflection", PathKind::kCubicInflection),
    BL_CONTEXT_OPS_CASES("CubicDegenerate", PathKind::kCubicDegenerate),

    BL_CONTEXT_OPS_CASES("Conic", PathKind::kConic),
    BL_CONTEXT_OPS_CASES("ConicExtrema", PathKind::kConicExtrema),
    BL_CONTEXT_OPS_CASES("ConicSmallWeight", PathKind::kConicSmallWeight),
    BL_CONTEXT_OPS_CASES("ConicLargeWeight", PathKind::kConicLargeWeight),

    BL_CONTEXT_OPS_CASE("Circle", PathKind::kCircle, 0u),
    BL_CONTEXT_OPS_CASE("RoundedRect", PathKind::kRoundedRect, 0u),

    BL_CONTEXT_OPS_CASE("Butterfly", PathKind::kButterfly, 0u),
    BL_CONTEXT_OPS_CASE("Fish", PathKind::kFish, 0u),
    BL_CONTEXT_OPS_CASE("Dragon", PathKind::kDragon, 0u),
    BL_CONTEXT_OPS_CASE("World", PathKind::kWorld, 0u)
  };

#undef BL_CONTEXT_OPS_CASES
#undef BL_CONTEXT_OPS_CASE

  runner.set_label(1, "Clipping");

  for (size_t i = 0; i < kShapeSizeCount; i++) {
    int size = kShapeSizes[i];
    ZeroBench::StringTmp<32> heading;
    heading.append_format("%dx%d", size, size);
    runner.add_metric(heading, {
      .color = ZeroBench::kOtherDurationColor,
      .value_kind = ZeroBench::ValueKind::kDurationNano,
      .value_index = uint8_t(i),
      .aggregate = ZeroBench::Aggregate::kP50,
      .scale = ZeroBench::Scale::kDefault
    });
  }
  return runner.run(benchmarks);
}
