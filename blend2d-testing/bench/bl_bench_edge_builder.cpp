// This file is part of Blend2D project <https://blend2d.com>
//
// See LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>
#include <blend2d/core/random.h>
#include <blend2d/geometry/bezier_p.h>
#include <blend2d/raster/raster_context_ops_p.h>
#include <blend2d/raster/raster_context_p.h>
#include <blend2d-testing/commons/zero_bench.h>

#include <algorithm>

namespace bl::Benchmarks {

namespace {

constexpr int kWidth = 580;
constexpr int kHeight = 460;
constexpr uint32_t kMaxVertices = 2000;
constexpr uint32_t kMotionWarmupTicks = 12000;
constexpr uint32_t kFrameStep = 48;
constexpr uint32_t kMaxQualityFrames = 64;
constexpr uint32_t kReferenceSteps = 512;
constexpr uint32_t kCoverageErrorThreshold = 32;
constexpr BLRgba32 kWhite(0xFFFFFFFFu);
constexpr BLRgba32 kBlack(0xFF000000u);

struct Motion {
  BLPoint vertices[kMaxVertices];
  BLPoint steps[kMaxVertices];
  uint32_t size;

  explicit Motion(uint32_t vertex_count) noexcept
    : size(vertex_count) {
    // The demo seeds the vertices before its canvas has a size.
    BLRandom random(0x1234u);
    auto random_step = [&]() noexcept {
      double speed = random.next_double() * 0.5 + 0.05;
      return random.next_double() < 0.5 ? speed : -speed;
    };

    for (uint32_t i = 0; i < size; i++) {
      (void)random.next_double();
      (void)random.next_double();
      vertices[i].reset(0.0, 0.0);
      double dx = random_step();
      double dy = random_step();
      steps[i].reset(dx, dy);
    }
  }

  void advance(uint32_t ticks) noexcept {
    for (uint32_t tick = 0; tick < ticks; tick++) {
      for (uint32_t i = 0; i < size; i++) {
        BLPoint& vertex = vertices[i];
        BLPoint& step = steps[i];
        vertex.x += step.x;
        vertex.y += step.y;

        if (vertex.x <= 0.0 || vertex.x >= kWidth) {
          step.x = -step.x;
          vertex.x = bl_min(vertex.x + step.x, double(kWidth));
        }
        if (vertex.y <= 0.0 || vertex.y >= kHeight) {
          step.y = -step.y;
          vertex.y = bl_min(vertex.y + step.y, double(kHeight));
        }
      }
    }
  }
};

static BLResult make_demo_path(BLPath& path, const BLPoint* vertices, size_t count, bool cubic) noexcept {
  BL_PROPAGATE(path.move_to(vertices[0]));
  if (cubic) {
    for (size_t i = 3; i < count; i += 3) {
      BL_PROPAGATE(path.cubic_to(vertices[i - 2], vertices[i - 1], vertices[i]));
    }
  }
  else {
    for (size_t i = 2; i < count; i += 2) {
      BL_PROPAGATE(path.quad_to(vertices[i - 1], vertices[i]));
    }
  }
  return BL_SUCCESS;
}

template<typename Render>
static BLResult render_tiles(BLContext& context, uint32_t tiles, const Render& render) noexcept {
  if (tiles == 1) {
    return render();
  }

  for (int row = 0; row < int(tiles); row++) {
    int y0 = row * kHeight / int(tiles);
    int y1 = (row + 1) * kHeight / int(tiles);
    for (int col = 0; col < int(tiles); col++) {
      int x0 = col * kWidth / int(tiles);
      int x1 = (col + 1) * kWidth / int(tiles);
      BL_PROPAGATE(context.clip_to_rect(BLRectI(x0, y0, x1 - x0, y1 - y0)));
      BL_PROPAGATE(render());
      BL_PROPAGATE(context.restore_clipping());
    }
  }
  return BL_SUCCESS;
}

static BLResult fill_tiles(BLContext& context, const BLPath& path, uint32_t tiles) noexcept {
  return render_tiles(context, tiles, [&]() noexcept { return context.fill_path(path, kWhite); });
}

static BLResult render_demo_frame(BLImage& image, const BLPath& source, bool cubic, float tolerance, uint32_t tiles) noexcept {
  // QBLCanvas creates a fresh context for each frame and times context teardown.
  BLContext context;
  BL_PROPAGATE(context.begin(image));
  if (tolerance != bl_default_approximation_options.flatten_tolerance) {
    BL_PROPAGATE(context.set_flatten_tolerance(tolerance));
  }
  BL_PROPAGATE(context.fill_all(kBlack));
  BL_PROPAGATE(context.set_fill_rule(BL_FILL_RULE_EVEN_ODD));
  BL_PROPAGATE(context.set_fill_style(kWhite));
  BL_PROPAGATE(context.set_stroke_style(kWhite));

  {
    BLPath path;
    BL_PROPAGATE(make_demo_path(path, source.vertex_data(), source.vertex_count(), cubic));
    BL_PROPAGATE(render_tiles(context, tiles, [&]() noexcept { return context.fill_path(path); }));
  }
  return context.end();
}

static BLResult make_reference_path(BLPath& out, const BLPath& path, bool cubic) noexcept {
  BLPathIterator it(path);
  BL_PROPAGATE(out.move_to(it.vertex(0)));
  it.advance<BL_PATH_CMD_MOVE>();

  // Use the same densely sampled polyline on both branches. The last point
  // of each curve is also the first point of the next one.
  while (it.has_command()) {
    const BLPoint* points = it.vertex_ptr() - 1;
    if (cubic) {
      for (uint32_t i = 1; i <= kReferenceSteps; i++) {
        BL_PROPAGATE(out.line_to(Geometry::cubic_evaluate_precise(Geometry::cubic_ref(points), double(i) / kReferenceSteps)));
      }
      it.advance<BL_PATH_CMD_CUBIC>();
    }
    else {
      for (uint32_t i = 1; i <= kReferenceSteps; i++) {
        BL_PROPAGATE(out.line_to(Geometry::quad_evaluate_precise(Geometry::quad_ref(points), double(i) / kReferenceSteps)));
      }
      it.advance<BL_PATH_CMD_QUAD>();
    }
  }
  return BL_SUCCESS;
}

static BLResult make_reference_image(BLImage& image, const BLPath& path, bool cubic) noexcept {
  BLPath reference_path;
  BL_PROPAGATE(make_reference_path(reference_path, path, cubic));
  BL_PROPAGATE(image.create(kWidth, kHeight, BL_FORMAT_PRGB32));
  BLContext context;
  BL_PROPAGATE(context.begin(image));
  BL_PROPAGATE(context.set_fill_rule(BL_FILL_RULE_EVEN_ODD));
  BL_PROPAGATE(context.fill_all(kBlack));
  BL_PROPAGATE(context.fill_path(reference_path, kWhite));
  return context.end();
}

struct OutputCounts {
  uint64_t runs = 0;
  uint64_t chords = 0;

  void add(const RasterEngine::EdgeStorage<int>& storage) noexcept {
    for (uint32_t band = 0; band < storage.band_count(); band++) {
      const auto* edge = storage.band_edges()[band].first();
      while (edge) {
        runs++;
        chords += edge->count() - 1;
        edge = edge->next;
      }
    }
  }
};

struct CoverageError {
  uint64_t absolute_error = 0;
  uint64_t pixels_over_threshold = 0;
  uint32_t max_difference = 0;

  BLResult add(const BLImage& actual, const BLImage& reference) noexcept {
    BLImageData a {};
    BLImageData b {};
    BL_PROPAGATE(actual.get_data(&a));
    BL_PROPAGATE(reference.get_data(&b));
    for (int y = 0; y < kHeight; y++) {
      const auto* a_pixels = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(a.pixel_data) + a.stride * y);
      const auto* b_pixels = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(b.pixel_data) + b.stride * y);
      for (int x = 0; x < kWidth; x++) {
        uint32_t av = a_pixels[x] & 0xFFu;
        uint32_t bv = b_pixels[x] & 0xFFu;
        uint32_t difference = bl_max(av, bv) - bl_min(av, bv);
        absolute_error += difference;
        max_difference = bl_max(max_difference, difference);
        pixels_over_threshold += uint32_t(difference >= kCoverageErrorThreshold);
      }
    }
    return BL_SUCCESS;
  }
};

static double median(uint64_t* values, size_t count) noexcept {
  std::sort(values, values + count);
  return (double(values[(count - 1) / 2]) + double(values[count / 2])) * 0.5;
}

static BLResult run_benchmark(bool cubic, uint32_t vertex_count, uint32_t frame_count, uint32_t rounds, uint32_t tiles) noexcept {
  uint32_t quality_step = (frame_count - 1u) / kMaxQualityFrames + 1u;
  BLArray<BLPath> frames;
  BLArray<BLImage> references;
  Motion motion(vertex_count);
  // Give even the slowest vertices time to cross the framebuffer before sampling.
  motion.advance(kMotionWarmupTicks);
  for (uint32_t i = 0; i < frame_count; i++) {
    motion.advance(kFrameStep);
    BLPath path;
    BL_PROPAGATE(make_demo_path(path, motion.vertices, motion.size, cubic));
    BL_PROPAGATE(frames.append(path));

    if (i % quality_step == 0u) {
      BLImage reference;
      BL_PROPAGATE(make_reference_image(reference, path, cubic));
      BL_PROPAGATE(references.append(reference));
    }
  }

  BLImage image;
  BL_PROPAGATE(image.create(kWidth, kHeight, BL_FORMAT_PRGB32));
  BLContext context;
  BL_PROPAGATE(context.begin(image));
  BL_PROPAGATE(context.set_fill_rule(BL_FILL_RULE_EVEN_ODD));
  BL_PROPAGATE(context.fill_all(kBlack));
  BL_PROPAGATE(fill_tiles(context, frames[0], tiles));

  BLImage demo_image;
  BL_PROPAGATE(demo_image.create(kWidth, kHeight, BL_FORMAT_PRGB32));
  BL_PROPAGATE(render_demo_frame(demo_image, frames[0], cubic, bl_default_approximation_options.flatten_tolerance, tiles));

  auto* impl = context._impl<RasterEngine::RasterContextImpl>();
  auto& work = impl->sync_work_data;
  auto build_edges = [&](const BLPath& path) noexcept {
    return RasterEngine::add_filled_path_edges(&work, path.view(), impl->final_transform_fixed(), impl->final_transform_fixed_type());
  };

  BLImage untiled;
  BLContext untiled_context;
  if (tiles > 1) {
    BL_PROPAGATE(untiled.create(kWidth, kHeight, BL_FORMAT_PRGB32));
    BL_PROPAGATE(untiled_context.begin(untiled));
    BL_PROPAGATE(untiled_context.set_fill_rule(BL_FILL_RULE_EVEN_ODD));
  }

  constexpr float kTolerances[] = {0.0625f, 0.125f, 0.20f, 0.25f, 0.3125f, 0.375f, 0.4375f, 0.5f};
  for (float tolerance : kTolerances) {
    BL_PROPAGATE(context.set_flatten_tolerance(tolerance));
    if (tiles > 1) {
      BL_PROPAGATE(untiled_context.set_flatten_tolerance(tolerance));
    }
    BLArray<uint64_t> edge_times;
    BLArray<uint64_t> fill_times;
    BLArray<uint64_t> demo_times;
    for (uint32_t repeat = 0; repeat < rounds; repeat++) {
      for (const BLPath& path : frames) {
        uint64_t elapsed = 0;
        BL_PROPAGATE(render_tiles(context, tiles, [&]() noexcept {
          ZeroBench::Timer timer;
          timer.start();
          BLResult result = build_edges(path);
          elapsed += timer.elapsed();
          work.start_over();
          return result;
        }));
        BL_PROPAGATE(edge_times.append(elapsed));
      }
      for (const BLPath& path : frames) {
        BL_PROPAGATE(context.fill_all(kBlack));
        ZeroBench::Timer timer;
        timer.start();
        BLResult result = fill_tiles(context, path, tiles);
        uint64_t elapsed = timer.elapsed();
        BL_PROPAGATE(result);
        BL_PROPAGATE(fill_times.append(elapsed));
      }
      for (const BLPath& path : frames) {
        ZeroBench::Timer timer;
        timer.start();
        BLResult result = render_demo_frame(demo_image, path, cubic, tolerance, tiles);
        uint64_t elapsed = timer.elapsed();
        BL_PROPAGATE(result);
        BL_PROPAGATE(demo_times.append(elapsed));
      }
    }

    OutputCounts counts;
    CoverageError error;
    CoverageError tile_error;
    for (uint32_t i = 0; i < frame_count; i++) {
      BL_PROPAGATE(render_tiles(context, tiles, [&]() noexcept {
        BL_PROPAGATE(build_edges(frames[i]));
        counts.add(work.edge_storage);
        work.start_over();
        return BL_SUCCESS;
      }));
      if (i % quality_step == 0u) {
        BL_PROPAGATE(context.fill_all(kBlack));
        BL_PROPAGATE(fill_tiles(context, frames[i], tiles));
        BL_PROPAGATE(error.add(image, references[i / quality_step]));
        if (tiles > 1) {
          BL_PROPAGATE(untiled_context.fill_all(kBlack));
          BL_PROPAGATE(untiled_context.fill_path(frames[i], kWhite));
          BL_PROPAGATE(tile_error.add(image, untiled));
        }
      }
    }

    uint64_t* samples;
    BL_PROPAGATE(edge_times.make_mutable(&samples));
    double edge_median = median(samples, edge_times.size());
    BL_PROPAGATE(fill_times.make_mutable(&samples));
    double fill_median = median(samples, fill_times.size());
    BL_PROPAGATE(demo_times.make_mutable(&samples));
    double demo_median = median(samples, demo_times.size());

    double quality_frames = double(references.size());
    printf("%s,%.4f,%u,%u,%u,%zu,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f,%.2f,%u,%.3f,%.2f,%u\n",
           cubic ? "Cubic" : "Quad", double(tolerance), unsigned(vertex_count), unsigned(frame_count),
           unsigned(rounds), references.size(), edge_median / 1000.0, fill_median / 1000.0,
           demo_median / 1000.0, double(counts.runs) / frame_count,
           double(counts.chords) / frame_count, double(error.absolute_error) / (255.0 * quality_frames),
           double(error.pixels_over_threshold) / quality_frames, unsigned(tiles),
           double(tile_error.absolute_error) / (255.0 * quality_frames),
           double(tile_error.pixels_over_threshold) / quality_frames, unsigned(tile_error.max_difference));
  }
  return BL_SUCCESS;
}

} // {anonymous}

} // {bl::Benchmarks}

int main(int argc, char* argv[]) {
  using namespace bl::Benchmarks;
  ZeroLib::CmdLine cmd_line(argc, argv);
  if (cmd_line.has_arg("--help")) {
    printf("Usage: bl_bench_edge_builder [options]\n"
           "Replays Fill Quads and Fill Cubics from bl_demo_paths at 580x460 and writes CSV.\n"
           "Reports median edge-builder, path fill, and demo frame times in microseconds.\n"
           "Demo timing includes context setup/teardown, background fill, and path construction.\n"
           "Coverage error is the sum of absolute pixel differences in fully covered pixel equivalents.\n"
           "  --vertices=<uint>    Demo vertex count, 4 to 2000 (default 80)\n"
           "  --frames=<uint>      Number of sampled frames after a 12000-tick warmup (default 512, step 48)\n"
           "  --rounds=<uint>      Timing passes over the frames (default 5)\n"
           "  --tiles=<uint>       Tiles per axis, 1 to 32 (default 1)\n"
           "Tile error compares tiled output with a single fill of the same path.\n"
           "Edge time sums the edge builds across tiles. Fill time includes clip setup.\n");
    return 0;
  }

  uint32_t vertices = cmd_line.value_as_uint("--vertices", 80u);
  uint32_t frames = cmd_line.value_as_uint("--frames", 512u);
  uint32_t rounds = cmd_line.value_as_uint("--rounds", 5u);
  uint32_t tiles = cmd_line.value_as_uint("--tiles", 1u);
  if (vertices < 4u || vertices > kMaxVertices || frames == 0u || rounds == 0u || tiles == 0u || tiles > 32u) {
    fprintf(stderr, "Expected 4 to 2000 vertices, positive frame and round counts, and 1 to 32 tiles per axis.\n");
    return 1;
  }

  printf("shape,tolerance_px,vertices,frames,rounds,quality_frames,edge_median_us,fill_median_us,demo_median_us,"
         "mean_edge_runs,mean_line_segments,mean_coverage_error_px,mean_pixels_error_ge_32,"
         "tiles_per_axis,mean_tile_error_px,mean_tile_pixels_error_ge_32,max_tile_pixel_error\n");
  BLResult result = run_benchmark(false, vertices, frames, rounds, tiles);
  if (result == BL_SUCCESS) {
    result = run_benchmark(true, vertices, frames, rounds, tiles);
  }
  if (result != BL_SUCCESS) {
    fprintf(stderr, "Benchmark failed: %s\n", bl_result_as_string(result));
    return 1;
  }
  return 0;
}
