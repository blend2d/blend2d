// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if !defined(BL_BUILD_NO_CODECS) && defined(BL_TEST)

#include <blend2d/axl/mem_ops.h>
#include <blend2d/core/array.h>
#include <blend2d/core/context.h>
#include <blend2d/core/image.h>
#include <blend2d/core/image_codec.h>
#include <blend2d/core/image_decoder.h>
#include <blend2d/core/image_encoder.h>
#include <blend2d/core/random.h>
#include <blend2d/core/runtime_p.h>
#include <blend2d/core/string.h>
#include <blend2d/codec/qoi_ops_p.h>

#include <blend2d-testing/commons/image_diff.h>

// Codecs - Tests
// ==============

namespace bl::Codecs::Tests {

static void render_simple_image(BLImage& image, BLRandom& rnd, uint32_t cmd_count) noexcept {
  BLContext ctx(image);
  ctx.clear_all();

  double w = image.width();
  double h = image.height();
  double s = bl_min(w, h);

  for (uint32_t i = 0; i < cmd_count; i++) {
    uint32_t shape = rnd.next_uint32() & 0x3u;
    BLRgba32 color = BLRgba32(rnd.next_uint32() | 0xFF000000u);

    ctx.set_fill_style(color);

    switch (shape) {
      case 0: {
        double x0 = rnd.next_double() * w;
        double y0 = rnd.next_double() * h;
        double x1 = rnd.next_double() * w;
        double y1 = rnd.next_double() * h;

        double rx = bl_min(x0, x1);
        double ry = bl_min(y0, y1);
        double rw = bl_max(x0, x1) - rx;
        double rh = bl_max(y0, y1) - ry;

        ctx.fill_rect(rx, ry, rw, rh);
        break;
      }

      case 1: {
        double x0 = rnd.next_double() * w;
        double y0 = rnd.next_double() * h;
        double x1 = rnd.next_double() * w;
        double y1 = rnd.next_double() * h;
        double x2 = rnd.next_double() * w;
        double y2 = rnd.next_double() * h;

        ctx.fill_triangle(x0, y0, x1, y1, x2, y2);
        break;
      }

      case 2: {
        double cx = rnd.next_double() * w;
        double cy = rnd.next_double() * h;
        double r = rnd.next_double() * s;

        ctx.fill_circle(cx, cy, r);
        break;
      }

      case 3: {
        double cx = rnd.next_double() * w;
        double cy = rnd.next_double() * h;
        double r = rnd.next_double() * s;
        double start = rnd.next_double() * 3;
        double sweep = rnd.next_double() * 6;

        ctx.fill_pie(cx, cy, r, start, sweep);
        break;
      }
    }
  }
}

struct TestOptions {
  uint32_t compression_level = 0xFFFFFFFFu;

  BL_INLINE bool has_compression_level() const noexcept { return compression_level != 0xFFFFFFFFu; }
};

static void log_roundtrip_failure_data(const BLImage& image, const BLArray<uint8_t>& encoded_data) noexcept {
  // Keep small failing cases reproducible without depending on filesystem access in CI.
  constexpr size_t kMaxDumpSize = 4096u;
  if (encoded_data.size() <= kMaxDumpSize) {
    BLString hex;
    for (uint8_t byte : encoded_data) {
      hex.append_format("%02X", uint32_t(byte));
    }
    TEST_LOG("EncodedData=%s", hex.data());
  }

  BLImageData data;
  if (image.get_data(&data) == BL_SUCCESS) {
    size_t row_size = size_t(data.size.w) * (data.format == BL_FORMAT_A8 ? 1u : 4u);
    if (row_size && size_t(data.size.h) <= kMaxDumpSize / row_size) {
      BLString hex;
      const uint8_t* row = static_cast<const uint8_t*>(data.pixel_data);
      for (int y = 0; y < data.size.h; y++, row += data.stride) {
        for (size_t x = 0; x < row_size; x++) {
          hex.append_format("%02X", uint32_t(row[x]));
        }
      }
      TEST_LOG("SourcePixels=%s", hex.data());
    }
  }
}

static void test_encoding_decoding_random_images(BLSizeI size, BLFormat fmt, BLImageCodec& codec, BLRandom& rnd, uint32_t test_count, uint32_t cmd_count, const TestOptions& test_options) noexcept {
  for (uint32_t i = 0; i < test_count; i++) {
    BLImage image1;

    EXPECT_OK(image1.create(size.w, size.h, fmt));
    render_simple_image(image1, rnd, cmd_count);

    BLImageEncoder encoder;
    EXPECT_OK(codec.create_encoder(&encoder));

    if (test_options.has_compression_level()) {
      EXPECT_OK(encoder.set_property("compression", BLVar(test_options.compression_level)));
    }

    BLArray<uint8_t> encoded_data;
    EXPECT_OK(encoder.write_frame(encoded_data, image1)).message(
      "Codec=%s Size=%dx%d Format=%u Compression=%u Iteration=%u",
      codec.name().data(), size.w, size.h, uint32_t(fmt), test_options.compression_level, i);

    BLImageDecoder decoder;
    EXPECT_OK(codec.create_decoder(&decoder));

    BLImage image2;
    EXPECT_OK(decoder.read_frame(image2, encoded_data)).message(
      "Codec=%s Size=%dx%d Format=%u Compression=%u Iteration=%u EncodedSize=%zu",
      codec.name().data(), size.w, size.h, uint32_t(fmt), test_options.compression_level, i, encoded_data.size());

    ImageUtils::DiffInfo diff_info = ImageUtils::diff_info(image1, image2);
    if (diff_info.max_diff != 0u) {
      log_roundtrip_failure_data(image1, encoded_data);
    }
    EXPECT_EQ(diff_info.max_diff, 0u).message(
      "Codec=%s Size=%dx%d Format=%u Compression=%u Iteration=%u EncodedSize=%zu",
      codec.name().data(), size.w, size.h, uint32_t(fmt), test_options.compression_level, i, encoded_data.size());
  }
}

static constexpr BLSizeI image_codec_test_sizes[] = {
  { 1, 1 },
  { 1, 2 },
  { 2, 2 },
  { 3, 3 },
  { 4, 4 },
  { 5, 4 },
  { 6, 6 },
  { 1, 7 },
  { 7, 1 },
  { 11, 13 },
  { 15, 15 },
  { 16, 15 },
  { 99, 54 },
  { 132, 23 },
  { 301, 299 }
};

TEST_CASE(codec_bmp_roundtrip) {
  static constexpr uint32_t kCmdCount = 10;
  static constexpr uint32_t kTestCount = 64;

  BLImageCodec codec;
  EXPECT_OK(codec.find_by_name("BMP"));

  for (BLSizeI image_size : image_codec_test_sizes) {
    BLString param;
    param.append_format("%dx%d", image_size.w, image_size.h);

    if (test_runner.test_variation(param.data(), param.size())) {
      BLRandom rnd(0x123456789ABCDEFu ^ (uint64_t(image_size.w) << 13) ^ (uint64_t(image_size.h) << 29));
      TestOptions test_options{};

      test_encoding_decoding_random_images(image_size, BL_FORMAT_XRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
      test_encoding_decoding_random_images(image_size, BL_FORMAT_PRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
    }
  }
}

TEST_CASE(codec_png_roundtrip) {
  static constexpr uint32_t kCmdCount = 10;
  static constexpr uint32_t kTestCount = 32;

  BLImageCodec codec;
  EXPECT_OK(codec.find_by_name("PNG"));

  for (BLSizeI image_size : image_codec_test_sizes) {
    BLString param;
    param.append_format("%dx%d", image_size.w, image_size.h);

    if (test_runner.test_variation(param.data(), param.size())) {
      for (uint32_t compression_level = 0; compression_level <= 12; compression_level++) {
        BLRandom rnd(0x123456789ABCDEFu ^ (uint64_t(image_size.w) << 13) ^ (uint64_t(image_size.h) << 29));
        TestOptions test_options{.compression_level = compression_level};

        test_encoding_decoding_random_images(image_size, BL_FORMAT_XRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
        test_encoding_decoding_random_images(image_size, BL_FORMAT_PRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
      }
    }
  }
}

TEST_CASE(codec_qoi_roundtrip) {
  static constexpr uint32_t kCmdCount = 10;
  static constexpr uint32_t kTestCount = 64;

  BLImageCodec codec;
  EXPECT_OK(codec.find_by_name("QOI"));

  for (BLSizeI image_size : image_codec_test_sizes) {
    BLString param;
    param.append_format("%dx%d", image_size.w, image_size.h);

    if (test_runner.test_variation(param.data(), param.size())) {
      BLRandom rnd(0x123456789ABCDEFu ^ (uint64_t(image_size.w) << 13) ^ (uint64_t(image_size.h) << 29));
      TestOptions test_options{};

      test_encoding_decoding_random_images(image_size, BL_FORMAT_XRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
      test_encoding_decoding_random_images(image_size, BL_FORMAT_PRGB32, codec, rnd, kTestCount, kCmdCount, test_options);
    }
  }
}

#if BL_TARGET_ARCH_BITS >= 64 && defined(BL_BUILD_OPT_AVX512_V2)

static constexpr size_t kQoiTestGuardSize = 64u;
static constexpr uint8_t kQoiTestGuardValue = 0xA7u;

static uint8_t* qoi_test_allocate(BLArray<uint8_t>& array, size_t size) noexcept {
  uint8_t* data = nullptr;
  EXPECT_OK(array.append_uninitialized(size, &data));
  memset(data, kQoiTestGuardValue, size);
  return data;
}

static void qoi_test_guard(const uint8_t* data, size_t size) noexcept {
  for (size_t i = 0; i < size; i++) {
    EXPECT_EQ(data[i], kQoiTestGuardValue).message("QOI encoder guard overwritten at byte %zu", i);
  }
}

// Parse the payload independently of Blend2D's decoder and hash implementation.
// This also rejects trailing records, runs past the image, and RGBA in XRGB data.
static void qoi_test_decode(const uint8_t* encoded, const uint8_t* end, uint32_t w, uint32_t h, const uint8_t* src, intptr_t stride) noexcept {
  uint32_t buckets[64] {};
  uint32_t pixel = 0xFF000000u;
  size_t remaining = size_t(w) * h;
  uint32_t x = 0;
  uint32_t y = 0;

  while (remaining) {
    EXPECT_LT(encoded, end);
    uint32_t op = *encoded++;
    uint32_t count = 1;
    if (op == Qoi::kQoiOpRGB) {
      EXPECT_GE(size_t(end - encoded), size_t(3));
      pixel = 0xFF000000u | (uint32_t(encoded[0]) << 16) | (uint32_t(encoded[1]) << 8) | encoded[2];
      encoded += 3;
    }
    else {
      EXPECT_NE(op, uint32_t(Qoi::kQoiOpRGBA));
      uint32_t tag = op & 0xC0u;
      if (tag == Qoi::kQoiOpIndex) {
        pixel = buckets[op];
      }
      else if (tag == Qoi::kQoiOpRun) {
        count = (op & 0x3Fu) + 1u;
      }
      else {
        int32_t dr;
        int32_t dg;
        int32_t db;
        if (tag == Qoi::kQoiOpDiff) {
          dr = int32_t((op >> 4) & 3u) - 2;
          dg = int32_t((op >> 2) & 3u) - 2;
          db = int32_t(op & 3u) - 2;
        }
        else {
          EXPECT_LT(encoded, end);
          uint32_t op2 = *encoded++;
          dg = int32_t(op & 0x3Fu) - 32;
          dr = dg + int32_t(op2 >> 4) - 8;
          db = dg + int32_t(op2 & 0xFu) - 8;
        }
        uint32_t r = uint8_t(int32_t((pixel >> 16) & 255u) + dr);
        uint32_t g = uint8_t(int32_t((pixel >> 8) & 255u) + dg);
        uint32_t b = uint8_t(int32_t(pixel & 255u) + db);
        pixel = 0xFF000000u | (r << 16) | (g << 8) | b;
      }
    }

    EXPECT_LE(size_t(count), remaining);
    uint32_t hash = (((pixel >> 16) & 255u) * 3u + ((pixel >> 8) & 255u) * 5u +
                     (pixel & 255u) * 7u + (pixel >> 24) * 11u) & 63u;
    buckets[hash] = pixel;
    remaining -= count;

    do {
      uint32_t expected = axl::loadu_u32(src + intptr_t(y) * stride + size_t(x) * 4u) | 0xFF000000u;
      EXPECT_EQ(pixel, expected).message("QOI decode mismatch: W=%u H=%u Stride=%zd Pixel=%u,%u", w, h, stride, x, y);
      if (++x == w) {
        x = 0;
        y++;
      }
    } while (--count);
  }
  EXPECT_EQ(encoded, end);
}

static void qoi_test_encode_xrgb32(uint32_t w, uint32_t h, const uint8_t* src, intptr_t stride, uint32_t alignment) noexcept {
  BLArray<uint8_t> scalar_storage;
  BLArray<uint8_t> simd_storage;

  size_t bound = size_t(w) * h * 4u;
  uint8_t* scalar_base = qoi_test_allocate(scalar_storage, bound + kQoiTestGuardSize * 2u);
  // Allow the SIMD encoder's speculative RUN byte, which the caller overwrites with the end marker.
  uint8_t* simd_base = qoi_test_allocate(simd_storage, bound + 1u + kQoiTestGuardSize * 2u + alignment);
  uint8_t* scalar = scalar_base + kQoiTestGuardSize;
  uint8_t* simd = simd_base + kQoiTestGuardSize + alignment;
  uint8_t* scalar_end = Qoi::qoi_encode_data_xrgb32(scalar, w, h, src, stride);
  uint8_t* simd_end = Qoi::qoi_encode_data_xrgb32_avx512_v2(simd, w, h, src, stride);

  EXPECT_GE(simd_end, simd);
  EXPECT_LE(size_t(simd_end - simd), bound);

  EXPECT_EQ(size_t(simd_end - simd), size_t(scalar_end - scalar))
    .message("QOI encoded size mismatch: W=%u H=%u Stride=%zd Alignment=%u", w, h, stride, alignment);

  EXPECT_EQ(memcmp(simd, scalar, size_t(scalar_end - scalar)), 0)
    .message("QOI encoded stream mismatch: W=%u H=%u Stride=%zd Alignment=%u", w, h, stride, alignment);

  qoi_test_decode(simd, simd_end, w, h, src, stride);
  qoi_test_guard(scalar_base, kQoiTestGuardSize);
  qoi_test_guard(scalar + bound, kQoiTestGuardSize);
  qoi_test_guard(simd_base, kQoiTestGuardSize + alignment);
  qoi_test_guard(simd + bound + 1u, kQoiTestGuardSize);
}

// Coordinates are linear, so all patterns continue across scanlines.
static uint32_t qoi_test_pixel(size_t index, uint32_t pattern, BLRandom& rnd) noexcept {
  switch (pattern) {
    case 0:
      return 0u;
    case 1:
      return 0x123456u;
    case 2:
      return uint32_t(index / 63u) * 0x132719u;
    case 3:
      return rnd.next_uint32();
    case 4: {
      // Distinct colors with colliding hashes, interleaved with index hits.
      static const uint32_t palette[] = { 0u, 0x102030u, 0x17202Du, 0xFFEEDD, 0xFF00FFu, 0x010101u, 0x102030u };
      return palette[index % BL_ARRAY_SIZE(palette)];
    }
    case 5:
      // DIFF range edges and wraparound at 0/255 in every channel.
      return (uint32_t(uint8_t(index)) << 16) | (uint32_t(uint8_t(0u - index)) << 8) | uint8_t(0u - index * 2u);
    case 6:
      // LUMA range edges and residuals, including wraparound.
      return (uint32_t(uint8_t(index * 38u)) << 16) | (uint32_t(uint8_t(index * 31u)) << 8) | uint8_t(index * 23u);
    case 7:
      // One ordinary pixel followed by a pair, with many short runs.
      return uint32_t((index * 2u + 1u) / 3u) * 0x173359u;
    default: {
      // Every DIFF triple, followed by LUMA's valid ranges and their immediate
      // neighbors, with source components near the modulo-256 boundaries.
      static const uint32_t bases[] = { 0u, 1u, 127u, 128u, 254u, 255u };
      static const int32_t greens[] = { -33, -32, -31, -3, -2, -1, 0, 1, 2, 30, 31, 32 };
      static const int32_t residuals[] = { -9, -8, -7, 0, 6, 7, 8 };
      uint32_t pair = uint32_t(index / 2u);
      uint32_t base = bases[pair / 652u % BL_ARRAY_SIZE(bases)];
      if (!(index & 1u)) {
        return base * 0x010101u;
      }
      uint32_t delta = pair % 652u;
      int32_t dr;
      int32_t dg;
      int32_t db;
      if (delta < 64u) {
        dr = int32_t((delta >> 4) & 3u) - 2;
        dg = int32_t((delta >> 2) & 3u) - 2;
        db = int32_t(delta & 3u) - 2;
      }
      else {
        delta -= 64u;
        dg = greens[delta / 49u];
        dr = dg + residuals[delta / 7u % 7u];
        db = dg + residuals[delta % 7u];
      }
      return (uint32_t(uint8_t(int32_t(base) + dr)) << 16) |
             (uint32_t(uint8_t(int32_t(base) + dg)) << 8) | uint8_t(int32_t(base) + db);
    }
  }
}

static void qoi_test_xrgb32_image(uint32_t w, uint32_t h, uint32_t pattern, uint32_t layout,
                                size_t run_start = 0u, size_t run_length = 0u) noexcept {
  size_t row_bytes = size_t(w) * 4u;
  size_t stride = row_bytes + (layout ? 28u : 0u);
  size_t offset = (w + pattern * 7u) % 16u * 4u;

  BLArray<uint8_t> source;
  BLArray<uint8_t> snapshot;

  uint8_t* base = qoi_test_allocate(source, stride * h + kQoiTestGuardSize * 2u + offset);
  uint8_t* pixels = base + kQoiTestGuardSize + offset;
  intptr_t signed_stride = intptr_t(stride);

  if (layout == 2u) {
    pixels += stride * (h - 1u);
    signed_stride = -signed_stride;
  }

  BLRandom rnd(0x95DA971BA8334243u);
  size_t index = 0;
  for (uint32_t y = 0; y < h; y++) {
    uint8_t* row = pixels + intptr_t(y) * signed_stride;
    for (uint32_t x = 0; x < w; x++, index++) {
      uint32_t pixel = qoi_test_pixel(index, pattern, rnd);
      if (run_length && ((run_start && index == run_start - 1u) ||
                         (index >= run_start && index - run_start < run_length))) {
        pixel = run_start ? 0x123456u : 0u;
      }
      // X must not affect matching, hashing, or delta encoding.
      pixel = (pixel & 0x00FFFFFFu) | (rnd.next_uint32() & 0xFF000000u);
      axl::storeu_u32(row + size_t(x) * 4u, pixel);
    }
  }
  EXPECT_OK(snapshot.append_data(source.data(), source.size()));

  qoi_test_encode_xrgb32(w, h, pixels, signed_stride, (w + pattern * 11u) % 64u);
  EXPECT_EQ(memcmp(source.data(), snapshot.data(), source.size()), 0);
}

TEST_CASE(codec_qoi_xrgb32_avx512_v2) {
  if (!bl_runtime_has_avx512_v2(&bl_runtime_context)) {
    return;
  }

  static const uint32_t widths[] = { 16, 17, 18, 31, 32, 33, 47, 48, 49, 63, 64, 65,
                                     127, 128, 129, 255, 256, 257, 1023, 1024, 1025 };
  static const uint32_t heights[] = { 1, 2, 5 };
  for (uint32_t w : widths) {
    for (uint32_t h : heights) {
      for (uint32_t layout = 0; layout < 3; layout++) {
        for (uint32_t pattern = 0; pattern < 9; pattern++) {
          qoi_test_xrgb32_image(w, h, pattern, layout);
        }
      }
    }
  }

  // Repeated input needs over 60000 pixels to fill the compressed pixel buffer,
  // while nonrepeated input reaches its boundary after about 1024 pixels.
  for (uint32_t pattern = 0; pattern < 9; pattern++) {
    for (uint32_t layout = 0; layout < 3; layout++) {
      qoi_test_xrgb32_image(1025, 129, pattern, layout);
    }
  }

  static const uint32_t run_starts[] = { 0, 1, 15, 16, 17, 47, 48, 49, 63, 64, 65, 1023, 1024, 1025 };
  static const uint32_t run_lengths[] = { 1, 2, 15, 16, 17, 47, 48, 49, 61, 62, 63, 64, 65, 123, 124, 125, 1023, 1024, 1025, 2048 };

  for (uint32_t run_start : run_starts) {
    for (uint32_t run_length : run_lengths) {
      for (uint32_t layout = 0; layout < 3; layout++) {
        uint32_t h = (run_start + run_length + 33u) / 17u + 1u;
        qoi_test_xrgb32_image(17, h, 3, layout, run_start, run_length);
      }
    }
  }
}

static void qoi_test_encode_prgb32(uint32_t w, uint32_t h, const uint8_t* src, intptr_t stride, uint32_t alignment) noexcept {
  size_t bound = size_t(w) * h * 5u;
  BLArray<uint8_t> scalar_storage;
  BLArray<uint8_t> simd_storage;
  uint8_t* scalar_base = qoi_test_allocate(scalar_storage, bound + kQoiTestGuardSize * 2u);
  uint8_t* simd_base = qoi_test_allocate(simd_storage, bound + Qoi::kQoiEndMarkerSize + kQoiTestGuardSize * 2u + alignment);
  uint8_t* scalar = scalar_base + kQoiTestGuardSize;
  uint8_t* simd = simd_base + kQoiTestGuardSize + alignment;
  uint8_t* scalar_end = Qoi::qoi_encode_data_prgb32(scalar, w, h, src, stride);
  uint8_t* simd_end = Qoi::qoi_encode_data_prgb32_avx512_v2(simd, w, h, src, stride);

  EXPECT_GE(simd_end, simd);
  EXPECT_LE(size_t(simd_end - simd), bound);
  EXPECT_EQ(size_t(simd_end - simd), size_t(scalar_end - scalar)).message(
    "QOI PRGB encoded size mismatch: W=%u H=%u Stride=%zd Alignment=%u", w, h, stride, alignment);
  EXPECT_EQ(memcmp(simd, scalar, size_t(scalar_end - scalar)), 0).message(
    "QOI PRGB encoded stream mismatch: W=%u H=%u Stride=%zd Alignment=%u", w, h, stride, alignment);

  qoi_test_guard(scalar_base, kQoiTestGuardSize);
  qoi_test_guard(scalar + bound, kQoiTestGuardSize);
  qoi_test_guard(simd_base, kQoiTestGuardSize + alignment);

  // The eight-byte operation store may touch up to three bytes of the reserved QOI end marker.
  qoi_test_guard(simd + bound + 3u, kQoiTestGuardSize + Qoi::kQoiEndMarkerSize - 3u);

  memset(simd_end, 0, Qoi::kQoiEndMarkerSize);
  simd_end[Qoi::kQoiEndMarkerSize - 1u] = 1;

  BLArray<uint8_t> decoded_storage;
  uint8_t* decoded = qoi_test_allocate(decoded_storage, size_t(w) * h * 4u);
  EXPECT_OK(Qoi::qoi_decode_data(decoded, intptr_t(w) * 4, w, h, simd, simd_end + Qoi::kQoiEndMarkerSize, true));

  for (uint32_t y = 0; y < h; y++) {
    EXPECT_EQ(memcmp(decoded + size_t(y) * w * 4u, src + intptr_t(y) * stride, size_t(w) * 4u), 0)
      .message("QOI PRGB roundtrip mismatch: W=%u H=%u Stride=%zd Row=%u", w, h, stride, y);
  }
}

static uint32_t qoi_test_prgb32_pixel(size_t index, uint32_t pattern, BLRandom& rnd) noexcept {
  switch (pattern) {
    case 0:
      return 0u;
    case 1:
      return 0xFF000000u;
    case 2:
      return 0x80402010u;
    case 4:
      // Alpha-only transitions must never become DIFF(0, 0, 0) runs.
      return uint32_t(index & 255u) << 24;
    case 5:
      // Every pixel unpremultiplies to white, with alpha still changing.
      return uint32_t(index & 255u) * 0x01010101u;
    case 8:
    case 9:
      return 0xFF000000u | (qoi_test_pixel(index, pattern == 8 ? 5u : 8u, rnd) & 0x00FFFFFFu);
    case 10: {
      // Index hits across alpha changes, transparent black, and colliding alpha hashes.
      static const uint32_t palette[] = { 0u, 0xFF000000u, 0x80000000u, 0xC0000000u,
                                         0x01010101u, 0x80402010u, 0u, 0x80000000u };
      return palette[index % BL_ARRAY_SIZE(palette)];
    }
    default: {
      uint32_t p = pattern == 11 ? uint32_t(index / 63u) * 0x132719u : rnd.next_uint32();
      uint32_t a = pattern == 6 ? 254u + uint32_t(index & 1u) : pattern == 7 ? 128u : p >> 24;
      uint32_t r = ((p >> 16) & 255u) % (a + 1u);
      uint32_t g = ((p >> 8) & 255u) % (a + 1u);
      uint32_t b = (p & 255u) % (a + 1u);
      return (a << 24) | (r << 16) | (g << 8) | b;
    }
  }
}

static void qoi_test_prgb32_image(
  uint32_t w, uint32_t h, uint32_t pattern, uint32_t layout,
  size_t run_start = 0u, size_t run_length = 0u, uint32_t run_pixel = 0u
) noexcept {
  size_t stride = size_t(w) * 4u + (layout ? 28u : 0u);
  size_t offset = (w + pattern * 7u) % 16u * 4u;
  BLArray<uint8_t> source;
  BLArray<uint8_t> snapshot;
  uint8_t* base = qoi_test_allocate(source, stride * h + kQoiTestGuardSize * 2u + offset);
  uint8_t* pixels = base + kQoiTestGuardSize + offset;
  intptr_t signed_stride = intptr_t(stride);
  if (layout == 2u) {
    pixels += stride * (h - 1u);
    signed_stride = -signed_stride;
  }

  BLRandom rnd(0xD55C3176A258841Fu);
  size_t index = 0;
  for (uint32_t y = 0; y < h; y++) {
    uint8_t* row = pixels + intptr_t(y) * signed_stride;
    for (uint32_t x = 0; x < w; x++, index++) {
      uint32_t pixel = qoi_test_prgb32_pixel(index, pattern, rnd);
      if (run_length && ((run_start && index == run_start - 1u) || (index >= run_start && index - run_start < run_length))) {
        pixel = run_pixel;
      }
      axl::storeu_u32(row + size_t(x) * 4u, pixel);
    }
  }
  EXPECT_OK(snapshot.append_data(source.data(), source.size()));
  qoi_test_encode_prgb32(w, h, pixels, signed_stride, (w + pattern * 11u) % 64u);
  EXPECT_EQ(memcmp(source.data(), snapshot.data(), source.size()), 0);
}

TEST_CASE(codec_qoi_prgb32_avx512_v2) {
  if (!bl_runtime_has_avx512_v2(&bl_runtime_context)) {
    return;
  }

  static const uint32_t widths[] = { 16, 17, 18, 31, 32, 33, 47, 48, 49, 63, 64, 65,
                                     127, 128, 129, 255, 256, 257, 1023, 1024, 1025 };
  static const uint32_t heights[] = { 1, 2, 5 };
  for (uint32_t w : widths) {
    for (uint32_t h : heights) {
      for (uint32_t layout = 0; layout < 3; layout++) {
        for (uint32_t pattern = 0; pattern < 12; pattern++) {
          qoi_test_prgb32_image(w, h, pattern, layout);
        }
      }
    }
  }

  for (uint32_t pattern = 0; pattern < 12; pattern++) {
    for (uint32_t layout = 0; layout < 3; layout++) {
      qoi_test_prgb32_image(1025, 129, pattern, layout);
    }
  }

  static const uint32_t run_starts[] = { 0, 1, 15, 16, 17, 31, 32, 33, 63, 64, 65, 1023, 1024, 1025 };
  static const uint32_t run_lengths[] = { 1, 2, 31, 32, 33, 61, 62, 63, 64, 65, 123, 124, 125, 1023, 1024, 1025, 2048 };
  static const uint32_t run_pixels[] = { 0u, 0xFF000000u, 0x80402010u };
  for (uint32_t run_start : run_starts) {
    for (uint32_t run_length : run_lengths) {
      for (uint32_t run_pixel : run_pixels) {
        for (uint32_t layout = 0; layout < 3; layout++) {
          uint32_t h = (run_start + run_length + 33u) / 17u + 1u;
          qoi_test_prgb32_image(17, h, 3, layout, run_start, run_length, run_pixel);
        }
      }
    }
  }

  uint32_t pixels[256 * 257 / 2];

  // Fill one compaction batch, then repeat its last translucent pixel in the next batch.
  constexpr uint32_t kBatchSize = 2048u;
  constexpr uint32_t kBatchTestWidth = kBatchSize + 16u;
  for (uint32_t i = 0; i < kBatchTestWidth; i++) {
    pixels[i] = (i & 1u) ? 0x80302010u : 0x80402010u;
  }
  pixels[kBatchSize] = pixels[kBatchSize - 1u];
  qoi_test_encode_prgb32(kBatchTestWidth, 1, reinterpret_cast<const uint8_t*>(pixels), intptr_t(kBatchTestWidth) * 4, 0);

  // Cover every valid component/alpha pair with distinct RGB channels and both alpha directions.
  for (uint32_t reverse = 0; reverse < 2; reverse++) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < 256; i++) {
      uint32_t a = reverse ? 255u - i : i;
      for (uint32_t c = 0; c <= a; c++) {
        pixels[count++] = (a << 24) | (c << 16) | ((a - c) << 8) | (c / 2u);
      }
    }
    qoi_test_encode_prgb32(count, 1, reinterpret_cast<const uint8_t*>(pixels), intptr_t(count) * 4, reverse);
  }
}

#endif // BL_BUILD_OPT_AVX512_V2

} // {bl::Codecs::Tests}

#endif // !BL_BUILD_NO_CODECS && BL_TEST
