// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/axl/mem_alloc.h>
#include <blend2d/core/image_p.h>

#include <initializer_list>

// Image - Tests
// =============

namespace bl::ImageTests {

constexpr uint32_t kTestImageSize = 256;

TEST_CASE(core_image_create_modify) {
  BLImage img0;
  BLImage img1;

  EXPECT_OK(img0.create(kTestImageSize, kTestImageSize, BL_FORMAT_PRGB32));
  EXPECT_OK(img1.create(kTestImageSize, kTestImageSize, BL_FORMAT_PRGB32));

  EXPECT_EQ(img0.width(), int(kTestImageSize));
  EXPECT_EQ(img0.height(), int(kTestImageSize));
  EXPECT_EQ(img0.format(), BL_FORMAT_PRGB32);

  EXPECT_EQ(img1.width(), int(kTestImageSize));
  EXPECT_EQ(img1.height(), int(kTestImageSize));
  EXPECT_EQ(img1.format(), BL_FORMAT_PRGB32);

  {
    BLImageData img_data0;
    BLImageData img_data1;

    EXPECT_OK(img0.make_mutable(&img_data0));
    EXPECT_OK(img1.make_mutable(&img_data1));

    EXPECT_EQ(img_data0.size.w, int(kTestImageSize));
    EXPECT_EQ(img_data0.size.h, int(kTestImageSize));
    EXPECT_EQ(img_data0.format, BL_FORMAT_PRGB32);

    EXPECT_EQ(img_data1.size.w, int(kTestImageSize));
    EXPECT_EQ(img_data1.size.h, int(kTestImageSize));
    EXPECT_EQ(img_data1.format, BL_FORMAT_PRGB32);

    // Direct memory manipulation.
    for (size_t y = 0; y < kTestImageSize; y++) {
      memset(static_cast<uint8_t*>(img_data0.pixel_data) + intptr_t(y) * img_data0.stride, int(y & 0xFF), kTestImageSize * 4);
      memset(static_cast<uint8_t*>(img_data1.pixel_data) + intptr_t(y) * img_data1.stride, int(y & 0xFF), kTestImageSize * 4);
    }
  }
  EXPECT_EQ(img0, img1);

  {
    BLImageData img_data0;
    EXPECT_OK(img0.make_mutable(&img_data0));

    for (size_t y = 0; y < kTestImageSize; y++) {
      uint32_t* line = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(img_data0.pixel_data) + intptr_t(y) * img_data0.stride);
      for (uint32_t x = 0; x < kTestImageSize; x++) {
        line[x] = uint32_t((x + y) & 0xFF) << 24;
      }
    }
  }
  img1 = img0;
  EXPECT_EQ(img0, img1);

  {
    BLImageData img_data0;
    BLImageData img_data1;

    EXPECT_OK(img0.make_mutable(&img_data0));
    EXPECT_OK(img1.make_mutable(&img_data1));

    EXPECT_NE(img_data0.pixel_data, img_data1.pixel_data);
    EXPECT_EQ(img0, img1);
  }
}

TEST_CASE(core_image_create_from_data) {
  struct ExternalDataInfo {
    void* external_data;
    size_t destroy_count;
  };

  void* external_data_ptr = axl::mem_alloc(kTestImageSize * kTestImageSize * 4);
  EXPECT_NE(external_data_ptr, nullptr);

  BLImage img;
  BLImageData img_data;

  // Test create_from_data() without a destroy handler.
  EXPECT_OK(img.create_from_data(kTestImageSize, kTestImageSize, BL_FORMAT_PRGB32, external_data_ptr, kTestImageSize * 4, BL_DATA_ACCESS_MODE_RW));
  EXPECT_EQ(img.width(), int(kTestImageSize));
  EXPECT_EQ(img.height(), int(kTestImageSize));
  EXPECT_EQ(img.format(), BL_FORMAT_PRGB32);

  EXPECT_OK(img.make_mutable(&img_data));
  EXPECT_EQ(img_data.size.w, int(kTestImageSize));
  EXPECT_EQ(img_data.size.h, int(kTestImageSize));
  EXPECT_EQ(img_data.format, BL_FORMAT_PRGB32);
  EXPECT_EQ(img_data.pixel_data, external_data_ptr);

  EXPECT_OK(img.reset());

  // Test create_from_data() with a destroy handler.
  ExternalDataInfo external_data_info {};

  auto destroy_func = []([[maybe_unused]] void* impl_ptr, void* external_data, void* user_data) noexcept -> void {
    ExternalDataInfo* info = static_cast<ExternalDataInfo*>(user_data);
    info->destroy_count++;
    info->external_data = external_data;
  };

  EXPECT_OK(img.create_from_data_mut(kTestImageSize, kTestImageSize, BL_FORMAT_PRGB32, external_data_ptr, kTestImageSize * 4, destroy_func, &external_data_info));
  EXPECT_EQ(img.width(), int(kTestImageSize));
  EXPECT_EQ(img.height(), int(kTestImageSize));
  EXPECT_EQ(img.format(), BL_FORMAT_PRGB32);

  EXPECT_OK(img.make_mutable(&img_data));
  EXPECT_EQ(img_data.size.w, int(kTestImageSize));
  EXPECT_EQ(img_data.size.h, int(kTestImageSize));
  EXPECT_EQ(img_data.format, BL_FORMAT_PRGB32);
  EXPECT_EQ(img_data.pixel_data, external_data_ptr);

  // Verify our info is zero initialized.
  EXPECT_EQ(external_data_info.external_data, nullptr);
  EXPECT_EQ(external_data_info.destroy_count, 0u);

  // Destroy the image, should call the destroy handler.
  EXPECT_OK(img.reset());

  // Verify the destroy handler was called once.
  EXPECT_EQ(external_data_info.external_data, external_data_ptr);
  EXPECT_EQ(external_data_info.destroy_count, 1u);

  axl::mem_free(external_data_ptr);
}

TEST_CASE(core_image_create_invalid_parameters) {
  uint8_t pixels[] = {0x11, 0x22, 0x33, 0x44};
  size_t destroy_count = 0;
  auto destroy_func = [](void*, void*, void* user_data) noexcept {
    ++*static_cast<size_t*>(user_data);
  };

  BLImage img;
  EXPECT_OK(img.create_from_data_const(2, 2, BL_FORMAT_A8, pixels + 2, -2, destroy_func, &destroy_count));

  EXPECT_EQ(img.create_from_data_mut(2, 2, BLFormat(UINT32_MAX), pixels, 2), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img.create_from_data_mut(2, 2, BL_FORMAT_A8, nullptr, 2), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img.create_from_data(2, 2, BL_FORMAT_A8, pixels, 2, BLDataAccessMode(2)), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img.create_from_data_const(2, 2, BL_FORMAT_A8, pixels + 2, -1), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img.create_from_data_const(2, 2, BL_FORMAT_A8, pixels + 2, INTPTR_MIN), BL_ERROR_IMAGE_TOO_LARGE);

  // The packed size fits the image limit, but the aligned stride makes the image too large.
  EXPECT_EQ(img.create(16383, 32768, BL_FORMAT_PRGB32), BL_ERROR_IMAGE_TOO_LARGE);

  BLImageData data;
  EXPECT_OK(img.get_data(&data));
  EXPECT_EQ(data.pixel_data, pixels + 2);
  EXPECT_EQ(data.stride, intptr_t(-2));
  EXPECT_EQ(data.size, BLSizeI(2, 2));
  EXPECT_EQ(data.format, BL_FORMAT_A8);
  EXPECT_EQ(destroy_count, 0u);

  BLImage copy;
  EXPECT_OK(copy.assign_deep(img));
  EXPECT_EQ(img, copy);
  EXPECT_OK(img.reset());
  EXPECT_EQ(destroy_count, 1u);
}

TEST_CASE(core_image_convert) {
  BLImage img0;
  BLImage img1;

  EXPECT_OK(img0.create(kTestImageSize, kTestImageSize, BL_FORMAT_PRGB32));
  EXPECT_OK(img1.create(kTestImageSize, kTestImageSize, BL_FORMAT_A8));

  EXPECT_EQ(img0.width(), int(kTestImageSize));
  EXPECT_EQ(img0.height(), int(kTestImageSize));
  EXPECT_EQ(img0.format(), BL_FORMAT_PRGB32);

  EXPECT_EQ(img1.width(), int(kTestImageSize));
  EXPECT_EQ(img1.height(), int(kTestImageSize));
  EXPECT_EQ(img1.format(), BL_FORMAT_A8);

  BLImageData img_data0;
  BLImageData img_data1;

  EXPECT_OK(img0.make_mutable(&img_data0));
  EXPECT_OK(img1.make_mutable(&img_data1));

  for (size_t y = 0; y < kTestImageSize; y++) {
    uint32_t* line0 = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(img_data0.pixel_data) + intptr_t(y) * img_data0.stride);
    uint8_t* line1 = static_cast<uint8_t*>(img_data1.pixel_data) + intptr_t(y) * img_data1.stride;

    for (uint32_t x = 0; x < kTestImageSize; x++) {
      line0[x] = uint32_t((x + y) & 0xFF) << 24;
      line1[x] = uint8_t((x + y) & 0xFF);
    }
  }

  EXPECT_EQ(img0.convert(BL_FORMAT_NONE), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img0.convert(BLFormat(BL_FORMAT_MAX_VALUE + 1u)), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img0.convert(BLFormat(UINT32_MAX)), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(img0.format(), BL_FORMAT_PRGB32);
  EXPECT_OK(img0.convert(BL_FORMAT_A8));
  EXPECT_TRUE(img0.equals(img1));

  BLImage empty;
  EXPECT_OK(empty.convert(BL_FORMAT_NONE));
  EXPECT_EQ(empty.convert(BL_FORMAT_A8), BL_ERROR_NOT_INITIALIZED);
}

TEST_CASE(core_image_scale_nearest) {
  const uint8_t samples[] = {10, 210, 30, 180};
  for (bool vertical : {false, true}) {
    BLImage src;
    BLImage dst;
    BLImageData data;
    EXPECT_OK(src.create_from_data_const(vertical ? 1 : 4, vertical ? 4 : 1, BL_FORMAT_A8, samples, vertical ? 1 : 4));
    EXPECT_OK(BLImage::scale(dst, src, vertical ? BLSizeI(1, 2) : BLSizeI(2, 1), BL_IMAGE_SCALE_FILTER_NEAREST));
    EXPECT_OK(dst.get_data(&data));
    const uint8_t* result = static_cast<const uint8_t*>(data.pixel_data);
    EXPECT_EQ(result[0], samples[1]);
    EXPECT_EQ(result[vertical ? data.stride : 1], samples[3]);

    EXPECT_EQ(BLImage::scale(dst, src, BLSizeI(65536, 1), BL_IMAGE_SCALE_FILTER_NEAREST), BL_ERROR_IMAGE_TOO_LARGE);
    EXPECT_EQ(dst.size(), vertical ? BLSizeI(1, 2) : BLSizeI(2, 1));
  }
}

TEST_CASE(core_image_scale_unaligned_external_pixels) {
  const uint32_t pixels[] = {0xFF112233u, 0xFF445566u, 0xFF778899u, 0xFFAABBCCu};
  alignas(uint32_t) uint8_t buffer[18]{};
  memcpy(buffer + 1, pixels, 8);
  memcpy(buffer + 10, pixels + 2, 8);

  BLImage src;
  BLImage dst;
  BLImageData data;
  EXPECT_OK(src.create_from_data_const(2, 2, BL_FORMAT_PRGB32, buffer + 10, -9));
  EXPECT_OK(BLImage::scale(dst, src, BLSizeI(2, 4), BL_IMAGE_SCALE_FILTER_NEAREST));
  EXPECT_OK(dst.get_data(&data));

  const uint8_t* result = static_cast<const uint8_t*>(data.pixel_data);
  for (intptr_t y = 0; y < 4; y++) {
    EXPECT_EQ(memcmp(result + y * data.stride, pixels + (y < 2 ? 2 : 0), 8), 0);
  }
}

TEST_CASE(core_image_scale_wide_filter) {
  for (bool vertical : {false, true}) {
    BLImage src(vertical ? 1 : 4096, vertical ? 4096 : 1, BL_FORMAT_A8);
    BLImage dst;
    BLImageData data;
    EXPECT_OK(src.make_mutable(&data));
    memset(data.pixel_data, 127, 4096);

    for (BLImageScaleFilter filter : {BL_IMAGE_SCALE_FILTER_NEAREST, BL_IMAGE_SCALE_FILTER_BILINEAR,
                                     BL_IMAGE_SCALE_FILTER_BICUBIC, BL_IMAGE_SCALE_FILTER_LANCZOS}) {
      EXPECT_OK(BLImage::scale(dst, src, vertical ? BLSizeI(1, 4) : BLSizeI(4, 1), filter));
      EXPECT_OK(dst.get_data(&data));
      const uint8_t* result = static_cast<const uint8_t*>(data.pixel_data);
      for (intptr_t i = 0; i < 4; i++) {
        EXPECT_EQ(result[i * (vertical ? data.stride : 1)], 127u);
      }
    }
  }
}

TEST_CASE(core_image_scale_narrow_lanczos) {
  const uint8_t samples[] = {127, 127, 127, 127};
  BLImage src;
  BLImage dst;
  BLImageData data;
  EXPECT_OK(src.create_from_data_const(1, 4, BL_FORMAT_A8, samples, 1));
  EXPECT_OK(BLImage::scale(dst, src, BLSizeI(1, 7), BL_IMAGE_SCALE_FILTER_LANCZOS));
  EXPECT_OK(dst.get_data(&data));
  const uint8_t* result = static_cast<const uint8_t*>(data.pixel_data);
  for (intptr_t y = 0; y < 7; y++) {
    EXPECT_EQ(result[y * data.stride], 127u);
  }
}

#if !defined(BL_BUILD_NO_CODECS)
TEST_CASE(core_image_read_reuses_storage_and_returns_metadata) {
  const uint8_t qoi[] = {
    'q', 'o', 'i', 'f', 0, 0, 0, 1, 0, 0, 0, 1, 4, 0,
    0xFF, 0x22, 0x33, 0x44, 0xFF, 0, 0, 0, 0, 0, 0, 0, 1
  };
  const size_t truncated_size = 15;

  BLImage image(2, 1, BL_FORMAT_A8);
  BLImageInfo info{};

#if !defined(BL_BUILD_NO_FILESYSTEM)
  info.size.reset(99, 99);
  EXPECT_NE(image.read_from_file_with_info("", &info), BL_SUCCESS);
  EXPECT_EQ(info.size, BLSizeI(0, 0));
#endif

  info.size.reset(99, 99);
  info.frame_count = 99;
  EXPECT_EQ(image.read_from_data_with_info(nullptr, sizeof(qoi), &info), BL_ERROR_INVALID_VALUE);
  EXPECT_EQ(info.size, BLSizeI(0, 0));
  EXPECT_EQ(info.frame_count, 0u);

  EXPECT_EQ(image.read_from_data_with_info(qoi, truncated_size, &info), BL_ERROR_DATA_TRUNCATED);
  EXPECT_EQ(info.size, BLSizeI(1, 1));
  EXPECT_EQ(info.frame_count, 1u);
  EXPECT_EQ(image.size(), BLSizeI(1, 1));
  EXPECT_EQ(image.format(), BL_FORMAT_PRGB32);

  BLImageData data;
  EXPECT_OK(image.get_data(&data));
  void* pixel_data = data.pixel_data;

  EXPECT_OK(image.read_from_data_with_info(qoi, sizeof(qoi), &info));
  EXPECT_EQ(info.size, BLSizeI(1, 1));
  EXPECT_EQ(image.format(), BL_FORMAT_PRGB32);
  EXPECT_OK(image.get_data(&data));
  EXPECT_EQ(data.pixel_data, pixel_data);
  EXPECT_EQ(*static_cast<const uint32_t*>(data.pixel_data), 0xFF223344u);
}
#endif

} // {bl::ImageTests}

#endif // BL_TEST
