// This file is part of Blend2D project <https://blend2d.com>
//
// See LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/blend2d.h>
#include <blend2d-testing/commons/zero_bench.h>

namespace bl::Benchmarks {

static constexpr int kImageSize = 256;

enum class PathKind : uint32_t {
  kLine,
  kPolygon,
  kQuad,
  kCubic,
  kConic
};

class ContextOpsBenchmark : public ZeroBench::Benchmark {
public:
  BLImage _image;
  BLContext _context;
  BLArray<BLPath> _paths;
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

  BLResult make_path(BLPath& path, BLRandom& random) const noexcept {
    double outset = _oversized ? double(kImageSize) * 0.5 : 0.0;
    double size = double(kImageSize) + outset * 2.0;

    auto random_point = [&](double min, double max) noexcept -> BLPoint {
      double origin = min * size - outset;
      double extent = (max - min) * size;
      return BLPoint{origin + random.next_double() * extent, origin + random.next_double() * extent};
    };

    // Opposite corners make every oversized path cross the clip, including single lines.
    // The margin keeps strokes and curve control points inside the clip in the in-bounds case.
    constexpr double kMargin = 1.0 / 32.0;
    BL_PROPAGATE(path.move_to(random_point(kMargin, 0.25)));

    uint32_t segment_count = _kind == PathKind::kPolygon ? _segment_count - 1u : _segment_count;
    for (uint32_t i = 0; i < segment_count; i++) {
      BLPoint end = random_point(i + 1u == segment_count ? 0.75 : kMargin, 1.0 - kMargin);

      switch (_kind) {
        case PathKind::kLine:
        case PathKind::kPolygon:
          BL_PROPAGATE(path.line_to(end));
          break;

        case PathKind::kQuad:
          BL_PROPAGATE(path.quad_to(random_point(kMargin, 1.0 - kMargin), end));
          break;

        case PathKind::kCubic: {
          BLPoint p1 = random_point(kMargin, 1.0 - kMargin);
          BLPoint p2 = random_point(kMargin, 1.0 - kMargin);
          BL_PROPAGATE(path.cubic_to(p1, p2, end));
          break;
        }

        case PathKind::kConic: {
          BLPoint control = random_point(kMargin, 1.0 - kMargin);
          double weight = 0.5 + random.next_double() * 1.5;
          BL_PROPAGATE(path.conic_to(control, end, weight));
          break;
        }
      }
    }

    return _kind == PathKind::kLine ? BL_SUCCESS : path.close();
  }

  BLResult setup() noexcept {
    BLRandom random(0x1234u);
    for (size_t i = 0; i < _path_count; i++) {
      BLPath path;
      BL_PROPAGATE(make_path(path, random));
      BL_PROPAGATE(_paths.append(path));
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

  BLResult render() noexcept {
    constexpr BLRgba32 kColor(0xFF4078B0u);
    for (const BLPath& path : _paths) {
      BL_PROPAGATE(_stroke ? _context.stroke_path(path, kColor) : _context.fill_path(path, kColor));
    }
    return _context.flush(BL_CONTEXT_FLUSH_SYNC);
  }

  void run(ZeroBench::Context& ctx) override {
    BLResult result = render();
    ctx.end_now();

    if (result != BL_SUCCESS) {
      ctx.make_failed(bl_result_as_string(result));
    }
    else if (uint32_t flags = _context.accumulated_error_flags()) {
      ZeroLib::StringTmp<96> message;
      message.append_format("Rendering context error flags 0x%08X", unsigned(flags));
      ctx.make_failed(message.data());
    }

    ctx.set_value(0, _path_count);
    ctx.set_value(1, _segment_count);
  }

  void teardown() override {
    _context.reset();
    _image.reset();
    _paths.reset();
  }
};

} // {bl::Benchmarks}

int main(int argc, char* argv[]) {
  using namespace bl::Benchmarks;

  ZeroBench::Runner runner(argc, argv);
  const ZeroLib::CmdLine& cmd_line = runner.cmd_line();

  if (cmd_line.has_arg("--help")) {
    printf("Usage: bl_bench_context_ops [options]\n"
           "  --path-count=<uint>        How many paths to render in a single run (default=1)\n"
           "  --thread-count=<uint>      Rendering thread count (default 0, synchronous)\n"
           "  --stroke                   Stroke paths (default operation is fill)\n"
           "  --run=<pattern>            Run matching benchmarks (for example 'Conic*')\n"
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

#define BL_CONTEXT_OPS_CASE(NAME, KIND, PATH_COUNT, SEGMENT_COUNT) \
    ZeroBench::BenchmarkRef::make<ContextOpsBenchmark>(NAME, KIND, PATH_COUNT, SEGMENT_COUNT, false, thread_count, stroke), \
    ZeroBench::BenchmarkRef::make<ContextOpsBenchmark>(NAME, KIND, PATH_COUNT, SEGMENT_COUNT, true, thread_count, stroke)

  ZeroBench::BenchmarkRef benchmarks[] = {
    BL_CONTEXT_OPS_CASE("Poly5"    , PathKind::kPolygon, path_count, 5u),
    BL_CONTEXT_OPS_CASE("Poly10"   , PathKind::kPolygon, path_count, 10u),
    BL_CONTEXT_OPS_CASE("Poly100"  , PathKind::kPolygon, path_count, 100u),
    BL_CONTEXT_OPS_CASE("Poly1000" , PathKind::kPolygon, path_count, 1000u),

    BL_CONTEXT_OPS_CASE("Quad5"    , PathKind::kQuad, path_count, 5u),
    BL_CONTEXT_OPS_CASE("Quad10"   , PathKind::kQuad, path_count, 10u),
    BL_CONTEXT_OPS_CASE("Quad100"  , PathKind::kQuad, path_count, 100u),
    BL_CONTEXT_OPS_CASE("Quad1000" , PathKind::kQuad, path_count, 1000u),

    BL_CONTEXT_OPS_CASE("Cubic5"   , PathKind::kCubic, path_count, 5u),
    BL_CONTEXT_OPS_CASE("Cubic10"  , PathKind::kCubic, path_count, 10u),
    BL_CONTEXT_OPS_CASE("Cubic100" , PathKind::kCubic, path_count, 100u),
    BL_CONTEXT_OPS_CASE("Cubic1000", PathKind::kCubic, path_count, 1000u),

    BL_CONTEXT_OPS_CASE("Conic5"   , PathKind::kConic, path_count, 5u),
    BL_CONTEXT_OPS_CASE("Conic10"  , PathKind::kConic, path_count, 10u),
    BL_CONTEXT_OPS_CASE("Conic100" , PathKind::kConic, path_count, 100u),
    BL_CONTEXT_OPS_CASE("Conic1000", PathKind::kConic, path_count, 1000u)
  };

#undef BL_CONTEXT_OPS_CASE

  runner.set_label(1, "Clipping");

  runner.add_metric("Path Count", {
    .color = ZeroBench::kDefaultMetricColor,
    .value_kind = ZeroBench::ValueKind::kCount,
    .value_index = 0,
    .aggregate = ZeroBench::Aggregate::kStatic,
    .scale = ZeroBench::Scale::kNone
  });
  runner.add_metric("Segment Count", {
    .color = ZeroBench::kDefaultMetricColor,
    .value_kind = ZeroBench::ValueKind::kCount,
    .value_index = 1,
    .aggregate = ZeroBench::Aggregate::kStatic,
    .scale = ZeroBench::Scale::kNone
  });
  runner.add_time_metrics();
  return runner.run(benchmarks);
}
