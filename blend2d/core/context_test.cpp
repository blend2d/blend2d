// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/core/context_p.h>
#include <blend2d/core/gradient_p.h>
#include <blend2d/core/image_p.h>
#include <blend2d/core/pattern_p.h>
#include <blend2d/geometry/bezier_p.h>

#include <initializer_list>

// Context - Tests
// ===============

namespace bl::ContextTests {

TEST_CASE(core_context_async_target_copy) {
  const BLRgba32 background(0xFF204060u);
  const BLRgba32 foreground(0x80402010u);
  const BLRectI rect(7, 3, 113, 111);

  BLImage original(131, 117, BL_FORMAT_PRGB32);
  BLContext init(original);
  EXPECT_OK(init.fill_all(background));
  EXPECT_OK(init.end());

  BLImage expected;
  EXPECT_OK(expected.assign_deep(original));

  BLContext sync(expected);
  EXPECT_OK(sync.fill_rect(rect, foreground));
  EXPECT_OK(sync.end());

  BLContextCreateInfo options{};
  options.thread_count = 4;
  options.flags = BL_CONTEXT_CREATE_FLAG_ISOLATED_THREAD_POOL;

  BLImage target = original;
  BLContext ctx;

  EXPECT_OK(ctx.begin(target, options));
  EXPECT_EQ(ctx.thread_count(), 4u);
  EXPECT_NE(ObjectLayer::get_impl(&target), ObjectLayer::get_impl(&original));

  EXPECT_OK(ctx.fill_rect(rect, foreground));
  EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
  EXPECT_TRUE(target.equals(expected));
  EXPECT_OK(ctx.end());

  // A copy-only batch keeps external source pixels alive until the commands finish.
  constexpr int kWidth = 67;
  constexpr int kHeight = 73;
  constexpr int kStride = 71;

  uint32_t pixels[kHeight][kStride];
  for (int y = 0; y < kHeight; y++) {
    for (int x = 0; x < kStride; x++) {
      pixels[y][x] = uint32_t(y * kStride + x) * 0x01010101u;
    }
  }

  uint32_t destroy_count = 0;
  auto destroy_func = [](void*, void*, void* user_data) noexcept {
    ++*static_cast<uint32_t*>(user_data);
  };

  EXPECT_OK(target.create_from_data_const(kWidth, kHeight, BL_FORMAT_XRGB32, pixels[kHeight - 1],
                                          -intptr_t(sizeof(pixels[0])), destroy_func, &destroy_count));
  EXPECT_OK(expected.assign_deep(target));

  EXPECT_OK(ctx.begin(target, options));
  EXPECT_EQ(ctx.thread_count(), 4u);
  EXPECT_EQ(destroy_count, 0u);

  EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_NO_FLAGS));
  EXPECT_EQ(destroy_count, 0u);

  EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
  EXPECT_EQ(destroy_count, 1u);
  EXPECT_TRUE(target.equals(expected));

  EXPECT_OK(ctx.end());
  EXPECT_EQ(destroy_count, 1u);

  // The queued copy reads the shared source after a write from another attached context.
  BLContext writer(original);
  EXPECT_TRUE(ObjectLayer::is_impl_mutable(ObjectLayer::get_impl(&original)));
  target = original;

  EXPECT_OK(ctx.begin(target, options));
  EXPECT_NE(ObjectLayer::get_impl(&target), ObjectLayer::get_impl(&original));
  EXPECT_OK(writer.fill_all(BLRgba32(0xFF112233u)));
  EXPECT_OK(ctx.end());
  EXPECT_OK(writer.end());

  EXPECT_TRUE(target.equals(original));
}

TEST_CASE(core_context_state) {
  BLImage img(256, 256, BL_FORMAT_PRGB32);
  BLContext ctx(img);

  // Prepare non-solid styles.
  BLGradient gradient;
  EXPECT_OK(gradient.create(BLLinearGradientValues(0.0, 0.0, 0.0, 100.0)));
  EXPECT_OK(gradient.add_stop(0.0, BLRgba32(0x00000000u)));
  EXPECT_OK(gradient.add_stop(1.0, BLRgba32(0xFF0000FFu)));

  BLImage image(16, 16, BL_FORMAT_PRGB32);
  BLPattern pattern(image);

  TEST_LOG("Testing state management of global composition options");
  {
    EXPECT_OK(ctx.set_comp_op(BL_COMP_OP_SRC_ATOP));
    EXPECT_OK(ctx.set_global_alpha(0.5));

    EXPECT_EQ(ctx.comp_op(), BL_COMP_OP_SRC_ATOP);
    EXPECT_EQ(ctx.global_alpha(), 0.5);

    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.set_comp_op(BL_COMP_OP_MULTIPLY));
    EXPECT_OK(ctx.set_global_alpha(0.9));
    EXPECT_EQ(ctx.comp_op(), BL_COMP_OP_MULTIPLY);
    EXPECT_EQ(ctx.global_alpha(), 0.9);
    EXPECT_OK(ctx.restore());

    EXPECT_EQ(ctx.comp_op(), BL_COMP_OP_SRC_ATOP);
    EXPECT_EQ(ctx.global_alpha(), 0.5);

    EXPECT_OK(ctx.set_comp_op(BL_COMP_OP_SRC_OVER));
    EXPECT_OK(ctx.set_global_alpha(1.0));
  }

  TEST_LOG("Testing state management of global, fill, and stroke alpha values");
  {
    EXPECT_OK(ctx.set_global_alpha(0.5));
    EXPECT_OK(ctx.set_fill_alpha(0.3));
    EXPECT_OK(ctx.set_stroke_alpha(0.4));

    EXPECT_EQ(ctx.global_alpha(), 0.5);
    EXPECT_EQ(ctx.fill_alpha(), 0.3);
    EXPECT_EQ(ctx.stroke_alpha(), 0.4);

    EXPECT_OK(ctx.save());

    EXPECT_OK(ctx.set_global_alpha(1.0));
    EXPECT_OK(ctx.set_fill_alpha(0.7));
    EXPECT_OK(ctx.set_stroke_alpha(0.8));

    EXPECT_EQ(ctx.global_alpha(), 1.0);
    EXPECT_EQ(ctx.fill_alpha(), 0.7);
    EXPECT_EQ(ctx.stroke_alpha(), 0.8);

    EXPECT_OK(ctx.restore());

    EXPECT_EQ(ctx.global_alpha(), 0.5);
    EXPECT_EQ(ctx.fill_alpha(), 0.3);
    EXPECT_EQ(ctx.stroke_alpha(), 0.4);

    EXPECT_OK(ctx.set_global_alpha(0.1));
    EXPECT_OK(ctx.set_fill_alpha(1.0));
    EXPECT_OK(ctx.set_stroke_alpha(0.9));

    EXPECT_EQ(ctx.global_alpha(), 0.1);
    EXPECT_EQ(ctx.fill_alpha(), 1.0);
    EXPECT_EQ(ctx.stroke_alpha(), 0.9);
  }

  TEST_LOG("Testing state management of styles (Rgba, Rgba32, Rgba64)");
  {
    BLRgba32 rgba32;
    BLRgba64 rgba64;

    // Initial style.
    BLRgba fill_color(0.1f, 0.2f, 0.3f, 0.4f);
    BLRgba stroke_color(0.5f, 0.6f, 0.7f, 0.8f);

    EXPECT_OK(ctx.set_fill_style(fill_color));
    EXPECT_OK(ctx.set_stroke_style(stroke_color));

    BLVar fill_style_var;
    BLVar stroke_style_var;

    EXPECT_OK(ctx.get_fill_style(fill_style_var));
    EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

    EXPECT_TRUE(fill_style_var.is_rgba());
    EXPECT_TRUE(stroke_style_var.is_rgba());

    EXPECT_EQ(fill_style_var.as<BLRgba>(), fill_color);
    EXPECT_EQ(stroke_style_var.as<BLRgba>(), stroke_color);

    // Save and change the style.
    {
      EXPECT_OK(ctx.save());
      BLRgba new_fill_color(0.9f, 0.8f, 0.7f, 0.6f);
      BLRgba new_stroke_color(0.7f, 0.6f, 0.5f, 0.4f);

      EXPECT_OK(ctx.set_fill_style(new_fill_color));
      EXPECT_OK(ctx.set_stroke_style(new_stroke_color));

      EXPECT_OK(ctx.get_fill_style(fill_style_var));
      EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

      EXPECT_TRUE(fill_style_var.is_rgba());
      EXPECT_TRUE(stroke_style_var.is_rgba());

      EXPECT_EQ(fill_style_var.as<BLRgba>(), new_fill_color);
      EXPECT_EQ(stroke_style_var.as<BLRgba>(), new_stroke_color);

      EXPECT_OK(ctx.set_fill_style(BLRgba32(0xFFEEDDCCu)));
      EXPECT_OK(ctx.set_stroke_style(BLRgba64(0x9999AAAABBBBCCCCu)));

      EXPECT_OK(ctx.get_fill_style(fill_style_var));
      EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

      EXPECT_TRUE(fill_style_var.is_rgba32());
      EXPECT_TRUE(stroke_style_var.is_rgba64());

      EXPECT_OK(fill_style_var.to_rgba32(&rgba32));
      EXPECT_OK(stroke_style_var.to_rgba64(&rgba64));

      EXPECT_EQ(rgba32, BLRgba32(0xFFEEDDCCu));
      EXPECT_EQ(rgba64, BLRgba64(0x9999AAAABBBBCCCCu));
      EXPECT_OK(ctx.restore());
    }

    // Now we should observe the initial style that was active before save().
    EXPECT_OK(ctx.get_fill_style(fill_style_var));
    EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

    EXPECT_TRUE(fill_style_var.is_rgba());
    EXPECT_TRUE(stroke_style_var.is_rgba());

    EXPECT_EQ(fill_style_var.as<BLRgba>(), fill_color);
    EXPECT_EQ(stroke_style_var.as<BLRgba>(), stroke_color);
  }

  TEST_LOG("Testing state management of styles (Rgba32, Gradient)");
  {
    BLRgba32 rgba32;

    BLVar fill_style_var;
    BLVar stroke_style_var;

    // Initial style.
    EXPECT_OK(ctx.set_fill_style(gradient));
    EXPECT_OK(ctx.set_stroke_style(BLRgba32(0x44332211u)));

    EXPECT_OK(ctx.get_fill_style(fill_style_var));
    EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

    EXPECT_TRUE(fill_style_var.is_gradient());
    EXPECT_TRUE(stroke_style_var.is_rgba32());

    EXPECT_EQ(fill_style_var.as<BLGradient>(), gradient);
    EXPECT_OK(stroke_style_var.to_rgba32(&rgba32));
    EXPECT_EQ(rgba32, BLRgba32(0x44332211u));

    // Save and change the style.
    {
      EXPECT_OK(ctx.save());
      EXPECT_OK(ctx.set_fill_style(BLRgba32(0xFFFFFFFFu)));
      EXPECT_OK(ctx.set_stroke_style(BLRgba32(0x00000000u)));

      EXPECT_OK(ctx.get_fill_style(fill_style_var));
      EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

      EXPECT_TRUE(fill_style_var.is_rgba32());
      EXPECT_TRUE(stroke_style_var.is_rgba32());

      EXPECT_OK(fill_style_var.to_rgba32(&rgba32));
      EXPECT_EQ(rgba32, BLRgba32(0xFFFFFFFFu));

      EXPECT_OK(stroke_style_var.to_rgba32(&rgba32));
      EXPECT_EQ(rgba32, BLRgba32(0x00000000u));
      EXPECT_OK(ctx.restore());
    }

    // Now we should observe the initial style that was active before save().
    EXPECT_OK(ctx.get_fill_style(fill_style_var));
    EXPECT_OK(ctx.get_stroke_style(stroke_style_var));

    EXPECT_TRUE(fill_style_var.is_gradient());
    EXPECT_TRUE(stroke_style_var.is_rgba32());

    EXPECT_EQ(fill_style_var.as<BLGradient>(), gradient);
    EXPECT_OK(stroke_style_var.to_rgba32(&rgba32));
    EXPECT_EQ(rgba32, BLRgba32(0x44332211u));
  }

  TEST_LOG("Testing fill and stroke style swapping (Rgba32)");
  {
    BLRgba32 a(0xFF000000u);
    BLRgba32 b(0xFFFFFFFFu);

    double alpha_a = 0.5;
    double alpha_b = 0.7;

    BLVar va;
    BLVar vb;

    BLRgba32 va_rgba32;
    BLRgba32 vb_rgba32;

    EXPECT_OK(ctx.set_fill_style(a));
    EXPECT_OK(ctx.set_stroke_style(b));

    ctx.set_fill_alpha(alpha_a);
    ctx.set_stroke_alpha(alpha_b);

    // Swap styles twice - first time to swap, second time to revert the swap.
    for (uint32_t i = 0; i < 2; i++) {
      for (uint32_t j = 0; j < 2; j++) {
        BLContextStyleSwapMode mode = BLContextStyleSwapMode(j);

        EXPECT_OK(ctx.swap_styles(mode));
        EXPECT_OK(ctx.get_fill_style(va));
        EXPECT_OK(ctx.get_stroke_style(vb));

        EXPECT_TRUE(va.is_rgba32());
        EXPECT_TRUE(vb.is_rgba32());
        EXPECT_OK(va.to_rgba32(&va_rgba32));
        EXPECT_OK(vb.to_rgba32(&vb_rgba32));

        Internal::swap(a, b);
        EXPECT_EQ(a, va_rgba32);
        EXPECT_EQ(b, vb_rgba32);

        if (mode == BL_CONTEXT_STYLE_SWAP_MODE_STYLES_WITH_ALPHA) {
          Internal::swap(alpha_a, alpha_b);
          EXPECT_EQ(ctx.fill_alpha(), alpha_a);
          EXPECT_EQ(ctx.stroke_alpha(), alpha_b);
        }
      }
    }
  }

  TEST_LOG("Testing fill and stroke style swapping (Gradient, Pattern)");
  {
    BLVar va;
    BLVar vb;

    EXPECT_OK(ctx.set_fill_style(gradient));
    EXPECT_OK(ctx.set_stroke_style(pattern));

    // First swap.
    EXPECT_OK(ctx.swap_styles(BL_CONTEXT_STYLE_SWAP_MODE_STYLES));
    EXPECT_OK(ctx.get_fill_style(va));
    EXPECT_OK(ctx.get_stroke_style(vb));

    EXPECT_TRUE(va.is_pattern());
    EXPECT_TRUE(vb.is_gradient());

    EXPECT_EQ(va.as<BLPattern>(), pattern);
    EXPECT_EQ(vb.as<BLGradient>(), gradient);

    // Second swap.
    EXPECT_OK(ctx.swap_styles(BL_CONTEXT_STYLE_SWAP_MODE_STYLES));
    EXPECT_OK(ctx.get_fill_style(va));
    EXPECT_OK(ctx.get_stroke_style(vb));

    EXPECT_TRUE(va.is_gradient());
    EXPECT_TRUE(vb.is_pattern());

    EXPECT_EQ(va.as<BLGradient>(), gradient);
    EXPECT_EQ(vb.as<BLPattern>(), pattern);
  }

  TEST_LOG("Testing state management of fill options");
  {
    BLFillRule initial_fill_rule = ctx.fill_rule();

    EXPECT_OK(ctx.save());

    EXPECT_OK(ctx.set_fill_rule(BL_FILL_RULE_EVEN_ODD));
    EXPECT_EQ(ctx.fill_rule(), BL_FILL_RULE_EVEN_ODD);

    EXPECT_OK(ctx.set_fill_rule(BL_FILL_RULE_NON_ZERO));
    EXPECT_EQ(ctx.fill_rule(), BL_FILL_RULE_NON_ZERO);

    EXPECT_OK(ctx.set_fill_rule(
      initial_fill_rule == BL_FILL_RULE_NON_ZERO
        ? BL_FILL_RULE_EVEN_ODD
        : BL_FILL_RULE_NON_ZERO));
    EXPECT_OK(ctx.restore());

    EXPECT_EQ(ctx.fill_rule(), initial_fill_rule);
  }

  TEST_LOG("Testing state management of stroke options");
  {
    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.set_stroke_start_cap(BL_STROKE_CAP_BUTT));
    EXPECT_OK(ctx.set_stroke_end_cap(BL_STROKE_CAP_SQUARE));
    EXPECT_OK(ctx.set_stroke_miter_limit(4.0f));

    EXPECT_OK(ctx.set_stroke_miter_limit(8.0f));
    EXPECT_EQ(ctx.stroke_miter_limit(), 8.0f);

    EXPECT_OK(ctx.set_stroke_caps(BL_STROKE_CAP_ROUND));
    EXPECT_EQ(ctx.stroke_start_cap(), BL_STROKE_CAP_ROUND);
    EXPECT_EQ(ctx.stroke_end_cap(), BL_STROKE_CAP_ROUND);

    EXPECT_OK(ctx.restore());
    EXPECT_EQ(ctx.stroke_miter_limit(), 4.0f);
    EXPECT_EQ(ctx.stroke_start_cap(), BL_STROKE_CAP_BUTT);
    EXPECT_EQ(ctx.stroke_end_cap(), BL_STROKE_CAP_SQUARE);
    EXPECT_OK(ctx.restore());

    BLArray<float> dashes;
    dashes.append(1.0f, 2.0f, 3.0f, 4.0f);

    EXPECT_OK(ctx.save());

    EXPECT_OK(ctx.set_stroke_width(2.0f));
    EXPECT_EQ(ctx.stroke_width(), 2.0f);

    EXPECT_OK(ctx.set_stroke_miter_limit(10.0f));
    EXPECT_EQ(ctx.stroke_miter_limit(), 10.0f);

    EXPECT_OK(ctx.set_stroke_join(BL_STROKE_JOIN_ROUND));
    EXPECT_EQ(ctx.stroke_join(), BL_STROKE_JOIN_ROUND);

    EXPECT_OK(ctx.set_stroke_start_cap(BL_STROKE_CAP_ROUND_REV));
    EXPECT_EQ(ctx.stroke_start_cap(), BL_STROKE_CAP_ROUND_REV);

    EXPECT_OK(ctx.set_stroke_end_cap(BL_STROKE_CAP_TRIANGLE_REV));
    EXPECT_EQ(ctx.stroke_end_cap(), BL_STROKE_CAP_TRIANGLE_REV);

    EXPECT_OK(ctx.set_stroke_dash_array(dashes));
    EXPECT_EQ(ctx.stroke_dash_array(), dashes.span());

    EXPECT_OK(ctx.set_stroke_dash_offset(5.0f));
    EXPECT_EQ(ctx.stroke_dash_offset(), 5.0f);

    BLStrokeOptions opt = ctx.stroke_options();
    EXPECT_EQ(opt, ctx.stroke_options());
    EXPECT_EQ(opt.width(), 2.0f);
    EXPECT_EQ(opt.miter_limit(), 10.0f);
    EXPECT_EQ(opt.join(), BL_STROKE_JOIN_ROUND);
    EXPECT_EQ(opt.start_cap(), BL_STROKE_CAP_ROUND_REV);
    EXPECT_EQ(opt.end_cap(), BL_STROKE_CAP_TRIANGLE_REV);
    EXPECT_EQ(opt.cap_by_position(BL_STROKE_CAP_POSITION_START), BL_STROKE_CAP_ROUND_REV);
    EXPECT_EQ(opt.cap_by_position(BL_STROKE_CAP_POSITION_END), BL_STROKE_CAP_TRIANGLE_REV);
    EXPECT_EQ(opt.dash_array(), dashes.span());
    EXPECT_EQ(opt.dash_offset(), 5.0f);

    EXPECT_OK(ctx.restore());

    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.set_stroke_options(opt));
    EXPECT_EQ(ctx.stroke_width(), 2.0f);
    EXPECT_EQ(ctx.stroke_miter_limit(), 10.0f);
    EXPECT_EQ(ctx.stroke_join(), BL_STROKE_JOIN_ROUND);
    EXPECT_EQ(ctx.stroke_start_cap(), BL_STROKE_CAP_ROUND_REV);
    EXPECT_EQ(ctx.stroke_end_cap(), BL_STROKE_CAP_TRIANGLE_REV);
    EXPECT_EQ(ctx.stroke_dash_array(), dashes.span());
    EXPECT_EQ(ctx.stroke_dash_offset(), 5.0f);

    BLStrokeOptions opt2 = ctx.stroke_options();
    EXPECT_EQ(opt, opt2);

    EXPECT_TRUE(opt2.has_dash_array());
    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.reset_stroke_dash_array());
    EXPECT_TRUE(ctx.stroke_dash_array().is_empty());
    EXPECT_FALSE(ctx.stroke_options().has_dash_array());
    EXPECT_OK(ctx.reset_stroke_dash_array());
    EXPECT_OK(ctx.restore());
    EXPECT_EQ(ctx.stroke_dash_array(), dashes.span());

    EXPECT_OK(ctx.restore());
  }

  TEST_LOG("Testing state management of transformations");
  {
    BLMatrix2D transform = BLMatrix2D::make_scaling(2.0);
    EXPECT_OK(ctx.apply_transform(transform));
    EXPECT_EQ(ctx.user_transform(), transform);
    EXPECT_EQ(ctx.meta_transform(), BLMatrix2D::make_identity());

    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.user_to_meta());
    EXPECT_EQ(ctx.meta_transform(), transform);
    EXPECT_EQ(ctx.user_transform(), BLMatrix2D::make_identity());
    EXPECT_OK(ctx.restore());

    EXPECT_EQ(ctx.user_transform(), transform);
    EXPECT_EQ(ctx.meta_transform(), BLMatrix2D::make_identity());

    EXPECT_OK(ctx.reset_transform());
    EXPECT_EQ(ctx.user_transform(), BLMatrix2D::make_identity());
  }
}

TEST_CASE(core_context_stroke_options_lifetime) {
  const float dashes[] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f };
  BLStrokeOptions options;

  EXPECT_OK(options.set_dash_array(dashes, BL_ARRAY_SIZE(dashes)));
  EXPECT_TRUE(options._d.is_dynamic());

  const BLStrokeOptionsImpl* impl = options._d.impl<BLStrokeOptionsImpl>();
  EXPECT_EQ(ObjectLayer::get_impl_ref_count(impl), 1u * ObjectLayer::kImplRCScale);

  BLImage target(16, 16, BL_FORMAT_PRGB32);
  BLContext ctx;

  EXPECT_OK(ctx.begin(target));
  EXPECT_OK(ctx.set_stroke_options(options));
  EXPECT_EQ(ObjectLayer::get_impl_ref_count(impl), 2u * ObjectLayer::kImplRCScale);

  EXPECT_OK(ctx.save());
  EXPECT_OK(ctx.set_stroke_width(2.0f));
  EXPECT_EQ(ObjectLayer::get_impl_ref_count(impl), 3u * ObjectLayer::kImplRCScale);

  EXPECT_OK(ctx.end());
  EXPECT_EQ(ObjectLayer::get_impl_ref_count(impl), 1u * ObjectLayer::kImplRCScale);
}

static void render_curve_test_path(
  BLImage& dst, const BLPath& path, const BLRect& clip, uint32_t thread_count, float tolerance,
  BLFillRule fill_rule = BL_FILL_RULE_NON_ZERO, bool stroke = false) noexcept {

  EXPECT_OK(dst.create(64, 64, BL_FORMAT_PRGB32));
  BLContextCreateInfo options{};
  options.thread_count = thread_count;

  BLContext ctx;
  EXPECT_OK(ctx.begin(dst, options));
  EXPECT_OK(ctx.clear_all());
  EXPECT_OK(ctx.clip_to_rect(clip));
  EXPECT_OK(ctx.set_flatten_tolerance(tolerance));
  EXPECT_OK(ctx.set_fill_rule(fill_rule));
  if (stroke) {
    EXPECT_OK(ctx.set_stroke_width(2.0));
    EXPECT_OK(ctx.stroke_path(path, BLRgba32(0xFFFFFFFFu)));
  }
  else {
    EXPECT_OK(ctx.fill_path(path, BLRgba32(0xFFFFFFFFu)));
  }
  EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
  EXPECT_EQ(ctx.accumulated_error_flags(), 0u);
  EXPECT_OK(ctx.end());
}

TEST_CASE(core_context_fill_curves_with_x_extrema) {
  BLPath curves[3];
  EXPECT_OK(curves[0].move_to(20.0, 8.0));
  EXPECT_OK(curves[0].quad_to(60.0, 32.0, 20.0, 56.0));
  EXPECT_OK(curves[0].close());
  EXPECT_OK(curves[1].move_to(20.0, 8.0));
  EXPECT_OK(curves[1].cubic_to(60.0, 24.0, 60.0, 40.0, 20.0, 56.0));
  EXPECT_OK(curves[1].close());
  EXPECT_OK(curves[2].move_to(50.0, 8.0));
  EXPECT_OK(curves[2].cubic_to(50.0, 32.0, 36.0, 56.0, 20.0, 56.0));
  EXPECT_OK(curves[2].close());

  const BLRect clips[] = {BLRect(0, 0, 64, 64), BLRect(0, 0, 37, 64)};
  for (size_t i = 0; i < BL_ARRAY_SIZE(curves); i++) {
    BLPath reversed;
    EXPECT_OK(reversed.add_reversed_path(curves[i]));
    const BLPath* directions[] = {&curves[i], &reversed};

    for (const BLPath* path : directions) {
      for (const BLRect& clip : clips) {
        BLImage image;
        render_curve_test_path(image, *path, clip, 0, 0.2f);
        BLImageData data;
        EXPECT_OK(image.get_data(&data));
        const uint8_t* scanline = static_cast<const uint8_t*>(data.pixel_data) + 32 * data.stride;
        const uint32_t* pixels = reinterpret_cast<const uint32_t*>(scanline);

        EXPECT_EQ(pixels[17], 0u);
        EXPECT_EQ(pixels[54], 0u);
        if (i < 2) {
          // Both curves turn to the right of their endpoints at x=20. The cubic reaches x=50.
          EXPECT_EQ(pixels[34], 0xFFFFFFFFu);
          EXPECT_EQ(pixels[45], i == 1 && clip.w > 45.0 ? 0xFFFFFFFFu : 0u);
        }
        else {
          EXPECT_EQ(pixels[36], 0xFFFFFFFFu);
          EXPECT_EQ(pixels[40], clip.w > 40.0 ? 0xFFFFFFFFu : 0u);
        }
      }
    }
  }
}

TEST_CASE(core_context_curve_flattening_with_clip) {
  constexpr uint32_t kMaxDiff = 3;

  BLPath curves[3];
  EXPECT_OK(curves[0].move_to(12, 8));
  EXPECT_OK(curves[0].quad_to(52, 21, 28, 56));
  EXPECT_OK(curves[1].move_to(12, 8));
  EXPECT_OK(curves[1].cubic_to(56, 12, 47, 49, 18, 56));
  EXPECT_OK(curves[2].move_to(12, 8));
  EXPECT_OK(curves[2].conic_to(55, 19, 23, 56, 1.25));

  const BLRect full_clip(0, 0, 64, 64);
  // This excludes some control points while containing the visible curves.
  const BLRect hull_clip(0, 0, 45, 64);
  const BLRect tiles[] = {{0, 0, 24, 32}, {24, 0, 40, 32}, {0, 32, 24, 32}, {24, 32, 40, 32}};
  const uint32_t thread_counts[] = {0, 2};

  for (size_t i = 0; i < BL_ARRAY_SIZE(curves); i++) {
    EXPECT_OK(curves[i].close());
    BLPath reversed;
    EXPECT_OK(reversed.add_reversed_path(curves[i]));
    const BLPath* directions[] = {&curves[i], &reversed};
    for (const BLPath* path : directions) {
      for (uint32_t threads : thread_counts) {
        for (bool stroke : {false, true}) {
          BLImage full, clipped;
          render_curve_test_path(full, *path, full_clip, threads, 0.25f, BL_FILL_RULE_NON_ZERO, stroke);
          if (!stroke) {
            render_curve_test_path(clipped, *path, hull_clip, threads, 0.25f);
            EXPECT_TRUE(full.equals(clipped)).message("curve=%zu, threads=%u", i, threads);
          }

          BLImageData full_data;
          EXPECT_OK(full.get_data(&full_data));
          for (const BLRect& tile : tiles) {
            render_curve_test_path(clipped, *path, tile, threads, 0.25f, BL_FILL_RULE_NON_ZERO, stroke);
            BLImageData clipped_data;
            EXPECT_OK(clipped.get_data(&clipped_data));

            uint32_t max_difference = 0;
            for (int y = int(tile.y); y < int(tile.y + tile.h); y++) {
              const auto* full_row = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(full_data.pixel_data) + y * full_data.stride);
              const auto* clipped_row = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(clipped_data.pixel_data) + y * clipped_data.stride);
              for (int x = int(tile.x); x < int(tile.x + tile.w); x++) {
                uint32_t a = full_row[x] & 0xFFu;
                uint32_t b = clipped_row[x] & 0xFFu;
                max_difference = bl_max(max_difference, bl_max(a, b) - bl_min(a, b));
              }
            }

            // Clipping an individual line introduces another fixed-point rounding step.
            EXPECT_LE(max_difference, kMaxDiff)
              .message("curve=%zu, threads=%u, stroke=%u, tile=(%g, %g)", i, threads, unsigned(stroke), tile.x, tile.y);
          }
        }
      }
    }
  }
}

TEST_CASE(core_context_fill_conic_extreme_weights) {
  const BLPoint start(8.0, 52.0);
  const BLPoint control(31.0, 5.0);
  const BLPoint end(57.0, 48.0);
  const BLPoint tail(62.0, 60.0);

  BLPath polyline;
  EXPECT_OK(polyline.move_to(start));
  EXPECT_OK(polyline.line_to(control));
  EXPECT_OK(polyline.line_to(end));
  EXPECT_OK(polyline.line_to(tail));
  EXPECT_OK(polyline.close());

  const double weights[] = {Math::nan<double>(), Math::inf<double>(), -Math::inf<double>(), -1.0, 1e20, axl::max_value<double>()};
  const uint32_t thread_counts[] = {0, 2};
  const BLRect clips[] = {BLRect(0, 0, 64, 64), BLRect(15, 11, 34, 41)};

  for (uint32_t thread_count : thread_counts) {
    for (const BLRect& clip : clips) {
      BLImage expected;
      render_curve_test_path(expected, polyline, clip, thread_count, 0.25f);

      for (double weight : weights) {
        BLPath conic;
        EXPECT_OK(conic.move_to(start));
        EXPECT_OK(conic.conic_to(control, end, weight));
        EXPECT_OK(conic.line_to(tail));
        EXPECT_OK(conic.close());

        BLImage actual;
        render_curve_test_path(actual, conic, clip, thread_count, 0.25f);
        EXPECT_TRUE(actual.equals(expected))
          .message("weight=%g, thread_count=%u, clip=(%g, %g, %g, %g)", weight, thread_count, clip.x, clip.y, clip.w, clip.h);
      }
    }
  }
}

static void add_reference_conic_quads(BLPath& path, Geometry::ConicRef curve, uint32_t depth) noexcept {
  if (depth == 0) {
    EXPECT_OK(path.quad_to(curve[1], curve[2]));
    return;
  }

  Geometry::Conic<BLPoint> left, right;
  Geometry::conic_split(curve, Geometry::conic_out(left), Geometry::conic_out(right));
  add_reference_conic_quads(path, Geometry::conic_ref(left), depth - 1);
  add_reference_conic_quads(path, Geometry::conic_ref(right), depth - 1);
}

TEST_CASE(core_context_fill_conic_subdivision) {
  const BLPoint curves[][3] = {
    {{8.0, 52.0}, {31.0, 5.0}, {57.0, 48.0}},
    {{8.0, 52.0}, {32.0, 5.0}, {56.0, 52.0}},
    {{9.0, 9.0}, {43.0, 9.0}, {43.0, 51.0}},
    {{43.0, 51.0}, {43.0, 9.0}, {9.0, 9.0}}
  };
  const BLRect clip(0, 0, 64, 64);
  const struct {
    double weight;
    float tolerance;
    uint32_t depth;
  } cases[] = {
    {1.0, 0.25f, 0},
    {1.03125, 0.25f, 1},
    // At depth five the first curve's estimated error still exceeds the tolerance, exercising the cap.
    {2.0, 0.01f, 5}
  };

  for (size_t i = 0; i < BL_ARRAY_SIZE(curves); i++) {
    const BLPoint* points = curves[i];
    for (const auto& test : cases) {
      BLPath conic;
      EXPECT_OK(conic.move_to(points[0]));
      EXPECT_OK(conic.conic_to(points[1], points[2], test.weight));
      EXPECT_OK(conic.close());

      BLPath quads;
      EXPECT_OK(quads.move_to(points[0]));
      add_reference_conic_quads(quads, Geometry::conic_ref(points, test.weight), test.depth);
      EXPECT_OK(quads.close());

      BLImage actual, expected;
      render_curve_test_path(actual, conic, clip, 0, test.tolerance);
      render_curve_test_path(expected, quads, clip, 0, test.tolerance);
      EXPECT_TRUE(actual.equals(expected)).message(
        "curve=%zu, weight=%g, tolerance=%g, expected_quads=%u", i, test.weight, double(test.tolerance), 1u << test.depth);
    }
  }
}

TEST_CASE(core_context_stroke_simplify_tolerance) {
  constexpr double kRadius = 48.0;
  constexpr float kWidth = 4.0f;
  const float default_tolerance = bl_default_approximation_options.simplify_tolerance;

  auto render = [&](BLImage& image, double scale, uint32_t thread_count, float expected_tolerance) noexcept {
    EXPECT_OK(image.create(128, 128, BL_FORMAT_A8));
    BLContextCreateInfo options{};
    options.thread_count = thread_count;

    BLContext ctx;
    EXPECT_OK(ctx.begin(image, options));
    EXPECT_OK(ctx.clear_all());
    EXPECT_OK(ctx.set_transform(BLMatrix2D(scale, 0.0, 0.0, scale, 64.0, 64.0)));
    EXPECT_EQ(ctx.approximation_options().simplify_tolerance, expected_tolerance).message("scale=%g", scale);

    // Cancel the transform in the input circle and stroke width so the device geometry is always the same.
    EXPECT_OK(ctx.set_stroke_width(float(double(kWidth) / scale)));
    EXPECT_OK(ctx.stroke_circle(0.0, 0.0, kRadius / scale, BLRgba32(0xFFFFFFFFu)));
    EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
    EXPECT_EQ(ctx.accumulated_error_flags(), BL_CONTEXT_ERROR_NO_FLAGS);
    EXPECT_OK(ctx.end());
  };

  BLImage reference;
  render(reference, 1.0, 0, default_tolerance);

  for (uint32_t thread_count : {0u, 2u}) {
    for (double scale : {0.25, 0.5, 2.0, 4.0}) {
      BLImage image;
      render(image, scale, thread_count, default_tolerance);
    }

    for (double scale : {1.0 / 512.0, 0.125, 8.0, 512.0}) {
      BLImage image;
      render(image, scale, thread_count, float(double(default_tolerance) / scale));
      EXPECT_TRUE(image.equals(reference)).message("scale=%g, thread_count=%u", scale, thread_count);
    }
  }
}

TEST_CASE(core_context_stroke_simplify_tolerance_restore) {
  constexpr double kRadius = 48.0;
  const BLRgba32 color(0xFFFFFFFFu);
  const float default_tolerance = bl_default_approximation_options.simplify_tolerance;
  const float default_flatten_tolerance = bl_default_approximation_options.flatten_tolerance;

  BLImage expected(384, 128, BL_FORMAT_A8);
  {
    BLContext ctx(expected);
    EXPECT_OK(ctx.clear_all());
    for (double x : {64.0, 192.0, 320.0}) {
      EXPECT_OK(ctx.set_transform(BLMatrix2D::make_translation(x, 64.0)));
      EXPECT_OK(ctx.set_stroke_width(x == 192.0 ? 8.0f : 1.0f));
      EXPECT_OK(ctx.set_flatten_tolerance(x == 192.0 ? 0.1f : default_flatten_tolerance));
      EXPECT_OK(ctx.stroke_circle(0.0, 0.0, kRadius, color));
    }
    EXPECT_OK(ctx.end());
  }

  for (uint32_t thread_count : {0u, 2u}) {
    BLImage image(384, 128, BL_FORMAT_A8);
    BLContextCreateInfo options{};
    options.thread_count = thread_count;

    BLContext ctx;
    EXPECT_OK(ctx.begin(image, options));
    EXPECT_OK(ctx.clear_all());
    EXPECT_OK(ctx.set_stroke_width(1.0f));
    EXPECT_OK(ctx.translate(64.0, 64.0));
    EXPECT_OK(ctx.stroke_circle(0.0, 0.0, kRadius, color));

    EXPECT_OK(ctx.save());
    EXPECT_OK(ctx.set_transform(BLMatrix2D(8.0, 0.0, 0.0, 8.0, 192.0, 64.0)));
    EXPECT_EQ(ctx.approximation_options().simplify_tolerance, default_tolerance / 8.0f);
    EXPECT_OK(ctx.set_flatten_tolerance(0.1f));
    // Reuse the same stroke width so only the transform change can invalidate the stroke snapshot.
    EXPECT_OK(ctx.stroke_circle(0.0, 0.0, kRadius / 8.0, color));
    EXPECT_OK(ctx.restore());
    EXPECT_EQ(ctx.approximation_options().simplify_tolerance, default_tolerance);
    EXPECT_EQ(ctx.flatten_tolerance(), default_flatten_tolerance);
    EXPECT_OK(ctx.translate(256.0, 0.0));
    EXPECT_OK(ctx.stroke_circle(0.0, 0.0, kRadius, color));

    EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
    EXPECT_EQ(ctx.accumulated_error_flags(), BL_CONTEXT_ERROR_NO_FLAGS);
    EXPECT_OK(ctx.end());
    EXPECT_TRUE(image.equals(expected)).message("thread_count=%u", thread_count);
  }
}

TEST_CASE(core_context_stroke_simplify_tolerance_transform_order) {
  const float default_tolerance = bl_default_approximation_options.simplify_tolerance;
  // A shear with a maximum stretch of sqrt(17) + 4.
  const BLMatrix2D transform(1.0, 0.0, 8.0, 1.0, 0.0, 0.0);
  const float adjusted_tolerance = float(double(default_tolerance) / (Math::sqrt(17.0) + 4.0));

  BLImage image(32, 32, BL_FORMAT_A8);
  BLContext ctx(image);
  EXPECT_OK(ctx.set_transform(transform));
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, adjusted_tolerance);
  EXPECT_OK(ctx.save());

  BLStrokeOptions stroke_options;
  EXPECT_OK(stroke_options.set_transform_order(BL_STROKE_TRANSFORM_ORDER_BEFORE));
  EXPECT_OK(ctx.set_stroke_options(stroke_options));
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, default_tolerance);
  EXPECT_OK(ctx.save());
  EXPECT_OK(ctx.user_to_meta());
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, adjusted_tolerance);
  EXPECT_OK(ctx.restore());
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, default_tolerance);
  EXPECT_OK(ctx.restore());
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, adjusted_tolerance);

  EXPECT_OK(ctx.set_stroke_transform_order(BL_STROKE_TRANSFORM_ORDER_BEFORE));
  EXPECT_EQ(ctx.approximation_options().simplify_tolerance, default_tolerance);
  EXPECT_OK(ctx.end());
}

TEST_CASE(core_context_fill_curve_reversals) {
  BLPath curves[4];

  // The cubic has a zero-length chord but encloses an area.
  EXPECT_OK(curves[0].move_to(24, 25));
  EXPECT_OK(curves[0].cubic_to(2, 1, 46, 1, 24, 25));
  EXPECT_OK(curves[0].close());

  EXPECT_OK(curves[1].move_to(14, 26));
  EXPECT_OK(curves[1].quad_to(24, 2, 34, 26));
  EXPECT_OK(curves[1].quad_to(24, 45, 14, 26));
  EXPECT_OK(curves[1].close());

  EXPECT_OK(curves[2].move_to(14, 26));
  EXPECT_OK(curves[2].conic_to(24, 2, 34, 26, 3.0));
  EXPECT_OK(curves[2].conic_to(24, 45, 14, 26, 3.0));
  EXPECT_OK(curves[2].close());

  // Only the second of these four cubics crosses the clip.
  EXPECT_OK(curves[3].move_to(16, 10));
  EXPECT_OK(curves[3].cubic_to(19, 5, 28, 5, 32, 10));
  EXPECT_OK(curves[3].cubic_to(58, 12, 58, 30, 32, 32));
  EXPECT_OK(curves[3].cubic_to(28, 37, 19, 37, 16, 32));
  EXPECT_OK(curves[3].cubic_to(12, 28, 12, 14, 16, 10));
  EXPECT_OK(curves[3].close());

  const BLPointI inside[] = {{24, 13}, {24, 26}, {24, 13}, {39, 20}};
  const BLPointI outside[] = {{24, 4}, {24, 13}, {24, 4}, {40, 20}};
  const BLRect clips[] = {{0, 0, 64, 64}, {0, 0, 64, 64}, {0, 0, 64, 64}, {8, 4, 32, 38}};
  const uint32_t thread_counts[] = {0, 2};
  const BLFillRule fill_rules[] = {BL_FILL_RULE_NON_ZERO, BL_FILL_RULE_EVEN_ODD};

  for (size_t i = 0; i < BL_ARRAY_SIZE(curves); i++) {
    BLPath doubled;
    EXPECT_OK(doubled.add_path(curves[i]));
    EXPECT_OK(doubled.add_path(curves[i]));

    for (uint32_t thread_count : thread_counts) {
      for (BLFillRule fill_rule : fill_rules) {
        BLImage image;
        render_curve_test_path(image, doubled, clips[i], thread_count, 0.2f, fill_rule);

        BLImageData data;
        EXPECT_OK(image.get_data(&data));
        auto pixel_at = [&](const BLPointI& pt) noexcept {
          const uint8_t* row = static_cast<const uint8_t*>(data.pixel_data) + pt.y * data.stride;
          return reinterpret_cast<const uint32_t*>(row)[pt.x];
        };
        EXPECT_EQ(pixel_at(inside[i]), fill_rule == BL_FILL_RULE_NON_ZERO ? 0xFFFFFFFFu : 0u);
        EXPECT_EQ(pixel_at(outside[i]), 0u);
      }
    }
  }
}

static void check_invalid_geometry_rendering(BLGeometryType type, const void* geometry, bool stroke, uint32_t thread_count) noexcept {
  const BLRgba32 color(0xFFFFFFFFu);
  const BLRgba32 marker_color(0xFF8F8F8Fu);
  const BLRectI clip(4, 4, 24, 24);
  const BLRectI marker(30, 30, 1, 1);

  BLImage image(32, 64, BL_FORMAT_PRGB32);
  BLContextCreateInfo options{};
  options.thread_count = thread_count;

  BLContext ctx;
  EXPECT_OK(ctx.begin(image, options));
  EXPECT_OK(ctx.clear_all());
  EXPECT_OK(ctx.clip_to_rect(clip));
  EXPECT_OK(ctx.set_stroke_width(2.0f));

  BLResult result = stroke ? ctx.stroke_geometry(type, geometry, color) : ctx.fill_geometry(type, geometry, color);
  EXPECT_TRUE(result == BL_SUCCESS || result == BL_ERROR_INVALID_GEOMETRY);
  EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));

  BLContextErrorFlags errors = ctx.accumulated_error_flags();
  EXPECT_TRUE(errors == BL_CONTEXT_ERROR_NO_FLAGS || errors == BL_CONTEXT_ERROR_FLAG_INVALID_GEOMETRY);

  // Verify that a subsequent draw works and that rejected geometry leaves no partial coverage.
  EXPECT_OK(ctx.restore_clipping());
  EXPECT_OK(ctx.fill_rect(marker, marker_color));
  EXPECT_OK(ctx.end());

  BLImageData data;
  EXPECT_OK(image.get_data(&data));

  bool rejected = result == BL_ERROR_INVALID_GEOMETRY || errors == BL_CONTEXT_ERROR_FLAG_INVALID_GEOMETRY;
  for (int y = 0; y < image.height(); y++) {
    const uint8_t* row = static_cast<const uint8_t*>(data.pixel_data) + y * data.stride;
    const uint32_t* pixels = reinterpret_cast<const uint32_t*>(row);
    for (int x = 0; x < image.width(); x++) {
      if (rejected || x < clip.x || x >= clip.x + clip.w || y < clip.y || y >= clip.y + clip.h) {
        uint32_t expected_color = x == marker.x && y == marker.y ? marker_color.value : 0u;
        EXPECT_EQ(pixels[x], expected_color)
          .message("pixel at [%d, %d] outside of clip-box is 0x%08X, but expected is 0x%08X (rejected=%s)",
            x, y, pixels[x], expected_color, rejected ? "true" : "false");
      }
    }
  }
}

static constexpr double non_finite_coordinates[] = {Math::nan<double>(), Math::inf<double>(), -Math::inf<double>()};
static constexpr double extreme_coordinates[] = {1e200, -1e200, axl::max_value<double>(), -axl::max_value<double>()};

static void test_context_geometry_coordinates(BLSpan<const double> input_values, bool stroke) noexcept {
  const uint32_t thread_counts[] = {0, 2};

  for (double input_value : input_values) {
    for (unsigned variation = 0; variation < 8; variation++) {
      BLPath prefix;
      EXPECT_OK(prefix.move_to(6.0, 6.0));
      EXPECT_OK(prefix.line_to(10.0, 20.0));
      EXPECT_OK(prefix.line_to(6.0, 22.0));

      // Keep an edge inside the clip before introducing an invalid endpoint or control point.
      BLPath line(prefix), quad(prefix), conic(prefix), cubic(prefix);
      BLPoint vertices[] = {{6.0, 6.0}, {10.0, 20.0}, {6.0, 22.0}, {16.0, 400.0}};

      switch (variation) {
        case 0:
          EXPECT_OK(line.line_to(input_value, 100.0));
          EXPECT_OK(quad.quad_to(input_value, 12.0, 17.0, 20.0));
          EXPECT_OK(conic.conic_to(input_value, 25.0, 17.0, 20.0, 0.75));
          EXPECT_OK(cubic.cubic_to(input_value, 25.0, -128.0, 122.0, 127.0, 230.0));
          break;

        case 1:
          EXPECT_OK(line.line_to(100.0, input_value));
          EXPECT_OK(quad.quad_to(12.0, input_value, 17.0, 20.0));
          EXPECT_OK(conic.conic_to(25.0, input_value, 17.0, 20.0, 0.75));
          EXPECT_OK(cubic.cubic_to(25.0, input_value, 18.0, 12.0, 17.0, 20.0));
          break;

        case 2:
          EXPECT_OK(line.line_to(input_value, 100.0));
          EXPECT_OK(quad.quad_to(4.0, 12.0, input_value, 20.0));
          EXPECT_OK(conic.conic_to(14.3, 25.0, input_value, 20.0, 0.75));
          EXPECT_OK(cubic.cubic_to(14.3, 25.0, input_value, 122.0, 127.0, 230.0));
          break;

        case 3:
          EXPECT_OK(line.line_to(input_value, 100.0));
          EXPECT_OK(quad.quad_to(33.0, 12.0, 17.0, input_value));
          EXPECT_OK(conic.conic_to(14.3, 25.0, 20.0, input_value, 0.75));
          EXPECT_OK(cubic.cubic_to(14.3, 25.0, 122.0, input_value, 127.0, 230.0));
          break;

        case 4:
          EXPECT_OK(line.line_to(input_value, 100.0));
          EXPECT_OK(quad.quad_to(33.0, 12.0, 17.0, input_value));
          EXPECT_OK(conic.conic_to(14.3, 25.0, 20.0, input_value, 0.75));
          EXPECT_OK(cubic.cubic_to(14.3, 25.0, 122.0, 33.0, input_value, 230.0));
          break;

        case 5:
          EXPECT_OK(line.line_to(input_value, 100.0));
          EXPECT_OK(quad.quad_to(33.0, 12.0, 17.0, input_value));
          EXPECT_OK(conic.conic_to(14.3, 25.0, 20.0, 54.0, input_value));
          EXPECT_OK(cubic.cubic_to(14.3, 25.0, 122.0, 33.0, 125.0, input_value));
          break;

        case 6:
          EXPECT_OK(line.line_to(input_value, input_value));
          EXPECT_OK(quad.quad_to(input_value, 12.0, 17.0, input_value));
          EXPECT_OK(conic.conic_to(input_value, 25.0, 17.0, input_value, 0.75));
          EXPECT_OK(cubic.cubic_to(input_value, 25.0, input_value, 122.0, 127.0, 230.0));
          break;

        case 7:
          EXPECT_OK(line.line_to(100.0, input_value));
          EXPECT_OK(quad.quad_to(12.0, input_value, input_value, 20.0));
          EXPECT_OK(conic.conic_to(25.0, input_value, 17.0, 20.0, input_value));
          EXPECT_OK(cubic.cubic_to(25.0, input_value, input_value, 12.0, 17.0, 20.0));
          break;
      }

      if (variation & 1) {
        vertices[variation / 2u].x = input_value;
      }
      else {
        vertices[variation / 2u].y = input_value;
      }

      const BLSpan<const BLPoint> polygon{vertices, BL_ARRAY_SIZE(vertices)};
      const struct {
        const char* name;
        BLGeometryType type;
        const void* data;
      } geometries[] = {
        {"line", BL_GEOMETRY_TYPE_PATH_D, &line},
        {"quad", BL_GEOMETRY_TYPE_PATH_D, &quad},
        {"conic", BL_GEOMETRY_TYPE_PATH_D, &conic},
        {"cubic", BL_GEOMETRY_TYPE_PATH_D, &cubic},
        {"polygon", BL_GEOMETRY_TYPE_POLYGON_D, &polygon}
      };

      for (const auto& geometry : geometries) {
        for (uint32_t thread_count : thread_counts) {
          TEST_LOG("%s %s (invalid_value=%g, thread_count=%u)",
                  stroke ? "Stroke" : "Fill", geometry.name, input_value, thread_count);
          check_invalid_geometry_rendering(geometry.type, geometry.data, stroke, thread_count);
        }
      }
    }
  }
}

TEST_CASE(core_context_fill_invalid_geometry) {
  test_context_geometry_coordinates({non_finite_coordinates, BL_ARRAY_SIZE(non_finite_coordinates)}, false);
}

TEST_CASE(core_context_fill_extreme_geometry) {
  test_context_geometry_coordinates({extreme_coordinates, BL_ARRAY_SIZE(extreme_coordinates)}, false);
}

TEST_CASE(core_context_stroke_invalid_geometry) {
  test_context_geometry_coordinates({non_finite_coordinates, BL_ARRAY_SIZE(non_finite_coordinates)}, true);
}

TEST_CASE(core_context_stroke_extreme_geometry) {
  test_context_geometry_coordinates({extreme_coordinates, BL_ARRAY_SIZE(extreme_coordinates)}, true);
}

TEST_CASE(core_context_extreme_geometry_clipping) {
  const double distances[] = {1e12, 1e100};
  const uint32_t thread_counts[] = {0, 2};
  const BLRectI clip(4, 4, 24, 24);
  const BLRgba32 color(0xFFFFFFFFu);

  BLImage expected(32, 32, BL_FORMAT_PRGB32);
  {
    BLContext ctx(expected);
    EXPECT_OK(ctx.clear_all());
    EXPECT_OK(ctx.fill_rect(BLRectI(4, 8, 24, 8), color));
    EXPECT_OK(ctx.fill_rect(BLRectI(4, 21, 24, 2), color));
    EXPECT_OK(ctx.end());
  }

  for (double distance : distances) {
    for (uint32_t thread_count : thread_counts) {
      BLImage image(32, 32, BL_FORMAT_PRGB32);
      BLContextCreateInfo options{};
      options.thread_count = thread_count;

      BLContext ctx;
      EXPECT_OK(ctx.begin(image, options));
      EXPECT_OK(ctx.clear_all());
      EXPECT_OK(ctx.clip_to_rect(clip));
      EXPECT_OK(ctx.set_stroke_width(2.0f));

      BLPath rect;
      EXPECT_OK(rect.add_rect(BLRect(-distance, 8.0, distance * 2.0, 8.0)));
      EXPECT_OK(ctx.fill_path(rect, color));
      EXPECT_OK(ctx.stroke_line(-distance, 22.0, distance, 22.0, color));
      EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
      EXPECT_EQ(ctx.accumulated_error_flags(), BL_CONTEXT_ERROR_NO_FLAGS);
      EXPECT_OK(ctx.end());
      EXPECT_TRUE(image.equals(expected)).message("distance=%g, thread_count=%u", distance, thread_count);
    }
  }
}

// NOTE: The purpose of these tests is to see whether the render call is clipped properly and that there is no out
// of bounds access or a failed assertion. The tests on CI are run with sanitizers so NaNs, Infs, and other extremely
// high numbers are great to verify whether we are not hitting UB in places where FetchData is initialized.
TEST_CASE(core_context_blit_fill_clip) {
  BLImage img(256, 256, BL_FORMAT_PRGB32);
  BLContext ctx(img);

  const double kNaN = Math::nan<double>();
  const double kInf = Math::inf<double>();

  int cw = int(ctx.target_width());
  int ch = int(ctx.target_height());
  int sw = 23;
  int sh = 23;
  BLImage sprite(sw, sh, BL_FORMAT_PRGB32);

  {
    BLContext sctx(sprite);
    sctx.fill_all(BLRgba32(0xFFFFFFFF));
  }

  BLMatrix2D matrix_data[] = {
    BLMatrix2D::make_identity(),
    BLMatrix2D::make_translation(11.3, 11.9),
    BLMatrix2D::make_scaling(100.0, 100.0),
    BLMatrix2D::make_scaling(-100.0, -100.0),
    BLMatrix2D::make_scaling(1, 0.000001),
    BLMatrix2D::make_scaling(0.000001, 1),
    BLMatrix2D::make_scaling(0.000001, 0.000001),
    BLMatrix2D::make_scaling(1e-20, 1e-20),
    BLMatrix2D::make_scaling(1e-100, 1e-100),
  };

  BLPointI pointi_data[] = {
    BLPointI(        0,         0),
    BLPointI(        0,        -1),
    BLPointI(       -1,         0),
    BLPointI(       -1,        -1),
    BLPointI(        0,    ch - 1),
    BLPointI(   cw - 1,         0),
    BLPointI(   cw - 1,    ch - 1),
    BLPointI(        0,   -sh + 1),
    BLPointI(  -sw + 1,         0),
    BLPointI(  -sw + 1,   -sh + 1),
    BLPointI(INT32_MIN,         0),
    BLPointI(INT32_MIN,        -1),
    BLPointI(        0, INT32_MIN),
    BLPointI(       -1, INT32_MIN),
    BLPointI(INT32_MIN, INT32_MIN),
    BLPointI(INT32_MAX,         0),
    BLPointI(INT32_MAX,        -1),
    BLPointI(        0, INT32_MAX),
    BLPointI(       -1, INT32_MAX),
    BLPointI(INT32_MAX, INT32_MAX)
  };

  BLPoint pointd_data[] = {
    BLPoint(       0.0,       0.0),
    BLPoint(       0.0,       0.3),
    BLPoint(       0.3,       0.0),
    BLPoint(       0.3,       0.3),
    BLPoint(       0.0,       100),
    BLPoint(       100,       0.0),
    BLPoint(       100,       100),
    BLPoint(       0.0,  -sh+1e-1),
    BLPoint(       0.0,  -sh+1e-2),
    BLPoint(       0.0,  -sh+1e-3),
    BLPoint(       0.0,  -sh+1e-4),
    BLPoint(       0.0,  -sh+1e-5),
    BLPoint(       0.0,  -sh+1e-6),
    BLPoint(       0.0,  -sh+1e-7),
    BLPoint(         0,     -sh+1),
    BLPoint(  -sw+1e-1,       0.0),
    BLPoint(  -sw+1e-2,       0.0),
    BLPoint(  -sw+1e-3,       0.0),
    BLPoint(  -sw+1e-4,       0.0),
    BLPoint(  -sw+1e-5,       0.0),
    BLPoint(  -sw+1e-6,       0.0),
    BLPoint(  -sw+1e-7,       0.0),
    BLPoint(     -sw+1,         0),
    BLPoint(         0,    ch-0.1),
    BLPoint(         0,   ch-0.01),
    BLPoint(         0,  ch-0.001),
    BLPoint(         0, ch-0.0001),
    BLPoint(         0,ch-0.00001),
    BLPoint(    cw-0.1,         0),
    BLPoint(   cw-0.01,         0),
    BLPoint(  cw-0.001,         0),
    BLPoint( cw-0.0001,         0),
    BLPoint(cw-0.00001,         0),
    BLPoint(cw-0.00001,ch-0.00001),
    BLPoint(   -1000.0,       0.0),
    BLPoint(-1000000.0,       0.0),
    BLPoint(       0.0,   -1000.0),
    BLPoint(       0.0,-1000000.0),
    BLPoint(   -1000.0,   -1000.0),
    BLPoint(-1000000.0,-1000000.0),
    BLPoint(     -1e50,     -1e50),
    BLPoint(    -1e100,    -1e100),
    BLPoint(    -1e200,    -1e200),
    BLPoint(      1e50,      1e50),
    BLPoint(     1e100,     1e100),
    BLPoint(     1e200,     1e200),
    BLPoint(      kInf,       0.0),
    BLPoint(       0.0,      kInf),
    BLPoint(      kInf,      kInf),
    BLPoint(     -kInf,       0.0),
    BLPoint(       0.0,     -kInf),
    BLPoint(     -kInf,     -kInf),
    BLPoint(      kNaN,       0.0),
    BLPoint(       0.0,      kNaN),
    BLPoint(      kNaN,      kNaN)
  };

  BLSizeI sizei_data[] = {
    BLSizeI(       sw,       sh),
    BLSizeI(   sw / 2,   sh / 2),
    BLSizeI(        1,        1),
    BLSizeI(        0,        0),
    BLSizeI(        0,INT32_MIN),
    BLSizeI(INT32_MIN,        0),
    BLSizeI(INT32_MIN,INT32_MIN),
    BLSizeI(        0,INT32_MAX),
    BLSizeI(INT32_MAX,        0),
    BLSizeI(INT32_MAX,INT32_MAX)
  };

  BLSize sized_data[] = {
    BLSize(       sw,       sh),
    BLSize(   sw / 2,   sh / 2),
    BLSize(      1.0,      1.0),
    BLSize(      0.0,      0.0),
    BLSize(      0.0,       sh),
    BLSize(       sw,      0.0),
    BLSize(      0.1,      0.1),
    BLSize(  0.00001,       sh),
    BLSize(       sw,  0.00001),
    BLSize(  0.00001,  0.00001),
    BLSize(0.0000001,0.0000001),
    BLSize( -0.00001,       sh),
    BLSize(       sw, -0.00001),
    BLSize( -0.00001, -0.00001),
    BLSize(       sw,     1e40),
    BLSize(       sw,     1e80),
    BLSize(       sw,    1e120),
    BLSize(       sw,    1e160),
    BLSize(       sw,    1e200),
    BLSize(     1e40,       sh),
    BLSize(     1e80,       sh),
    BLSize(    1e120,       sh),
    BLSize(    1e160,       sh),
    BLSize(    1e200,       sh),
    BLSize(     kInf,       sh),
    BLSize(     kInf,       sh),
    BLSize(     kInf,     kInf),
    BLSize(       sw,    -kInf),
    BLSize(    -kInf,       sh),
    BLSize(    -kInf,    -kInf),
    BLSize(       sw,     kNaN),
    BLSize(     kNaN,       sh),
    BLSize(     kNaN,     kNaN)
  };

  TEST_LOG("Testing fill clipping");

  ctx.clear_all();

  for (size_t i = 0; i < BL_ARRAY_SIZE(matrix_data); i++) {
    ctx.set_transform(matrix_data[i]);
    ctx.set_fill_style(BLRgba32(0xFFFFFFFF));

    for (size_t j = 0; j < BL_ARRAY_SIZE(pointi_data); j++) {
      for (size_t k = 0; k < BL_ARRAY_SIZE(sizei_data); k++) {
        ctx.fill_rect(BLRectI(pointi_data[j].x, pointi_data[j].y, sizei_data[k].w, sizei_data[k].h));
      }
    }

    for (size_t j = 0; j < BL_ARRAY_SIZE(pointd_data); j++) {
      for (size_t k = 0; k < BL_ARRAY_SIZE(sized_data); k++) {
        ctx.fill_rect(BLRect(pointd_data[j].x, pointd_data[j].y, sized_data[k].w, sized_data[k].h));
      }
    }
  }

  TEST_LOG("Testing blit clipping");

  ctx.clear_all();

  for (size_t i = 0; i < BL_ARRAY_SIZE(matrix_data); i++) {
    ctx.set_transform(matrix_data[i]);

    for (size_t j = 0; j < BL_ARRAY_SIZE(pointi_data); j++) {
      ctx.blit_image(pointi_data[j], sprite);
      for (size_t k = 0; k < BL_ARRAY_SIZE(sizei_data); k++) {
        ctx.blit_image(BLRectI(pointi_data[j].x, pointi_data[j].y, sizei_data[k].w, sizei_data[k].h), sprite);
      }
    }

    for (size_t j = 0; j < BL_ARRAY_SIZE(pointd_data); j++) {
      ctx.blit_image(pointd_data[j], sprite);
      for (size_t k = 0; k < BL_ARRAY_SIZE(sized_data); k++) {
        ctx.blit_image(BLRect(pointd_data[j].x, pointd_data[j].y, sized_data[k].w, sized_data[k].h), sprite);
      }
    }
  }
}

TEST_CASE(core_context_blit_fractional_clip) {
  const uint32_t src_pixels[2][4] = {
    {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu},
    {0xFF00FF00u, 0xFFFF0000u, 0xFFFFFF00u, 0xFF0000FFu}
  };
  BLImage src;
  EXPECT_OK(src.create_from_data_const(4, 2, BL_FORMAT_PRGB32, src_pixels, sizeof(src_pixels[0])));

  const uint32_t thread_counts[] = {0, 2};
  for (uint32_t thread_count : thread_counts) {
    BLImage dst(6, 2, BL_FORMAT_PRGB32);
    BLContextCreateInfo options{};
    options.thread_count = thread_count;

    BLContext ctx;
    EXPECT_OK(ctx.begin(dst, options));
    EXPECT_OK(ctx.clear_all());
    EXPECT_OK(ctx.clip_to_rect(BLRect(2.5, 0.0, 2.0, 2.0)));
    EXPECT_OK(ctx.blit_image(BLPoint(1.0, 0.0), src));
    EXPECT_OK(ctx.end());

    BLImageData data;
    EXPECT_OK(dst.get_data(&data));
    const uint32_t* pixels = static_cast<const uint32_t*>(data.pixel_data);
    // The clip covers half of the green and white pixels and all of the blue pixel.
    EXPECT_EQ(pixels[1], 0u);
    EXPECT_EQ(pixels[2], 0x7F007F00u);
    EXPECT_EQ(pixels[3], 0xFF0000FFu);
    EXPECT_EQ(pixels[4], 0x7F7F7F7Fu);
    EXPECT_EQ(pixels[5], 0u);

    // The next scanline must pick up the second source row at the same X offset.
    const uint32_t* next_row = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(data.pixel_data) + data.stride);
    EXPECT_EQ(next_row[2], 0x7F7F0000u);
    EXPECT_EQ(next_row[3], 0xFFFFFF00u);
    EXPECT_EQ(next_row[4], 0x7F00007Fu);
  }
}

TEST_CASE(core_context_mask_lifetime) {
  uint8_t pixels[64];
  memset(pixels, 0xFF, sizeof(pixels));

  auto destroy_func = []([[maybe_unused]] void* impl_ptr, [[maybe_unused]] void* external_data, void* user_data) noexcept {
    ++*static_cast<uint32_t*>(user_data);
  };

  BLGradient gradient;
  EXPECT_OK(gradient.create(BLLinearGradientValues(0.0, 0.0, 8.0, 8.0)));
  EXPECT_OK(gradient.add_stop(0.0, BLRgba32(0xFFFF0000u)));
  EXPECT_OK(gradient.add_stop(1.0, BLRgba32(0xFF0000FFu)));

  for (uint32_t thread_count = 0; thread_count <= 2; thread_count++) {
    BLContextCreateInfo create_info{};
    create_info.thread_count = thread_count;
    create_info.command_queue_limit = 1024;

    for (uint32_t read_only = 0; read_only <= 1; read_only++) {
      BLDataAccessMode access_mode = read_only ? BL_DATA_ACCESS_MODE_RO : BL_DATA_ACCESS_MODE_RW;

      for (uint32_t use_gradient = 0; use_gradient <= 1; use_gradient++) {
        TEST_LOG("Testing mask lifetime (thread_count=%u, read_only=%u, gradient=%u)", thread_count, read_only, use_gradient);

        // More than 256 commands exercise both multiple cleanup bit words and linked command queues.
        {
          uint32_t destroy_count = 0;
          BLImage target(16, 16, BL_FORMAT_PRGB32);
          BLImage mask;
          EXPECT_OK(mask.create_from_data(8, 8, BL_FORMAT_A8, pixels, 8, access_mode, destroy_func, &destroy_count));
          size_t initial_ref_count = ObjectLayer::get_impl_ref_count(ObjectLayer::get_impl(&mask));

          BLContext ctx;
          EXPECT_OK(ctx.begin(target, create_info));
          if (use_gradient)
            EXPECT_OK(ctx.set_fill_style(gradient));
          else
            EXPECT_OK(ctx.set_fill_style(BLRgba32(0xFFFFFFFFu)));

          for (uint32_t batch = 0; batch < 2; batch++) {
            for (uint32_t i = 0; i < 257; i++) {
              if (i & 1)
                EXPECT_OK(ctx.fill_mask(BLPoint(0.0, 0.0), mask));
              else
                EXPECT_OK(ctx.fill_mask(BLPointI(0, 0), mask));
            }
            EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
            EXPECT_EQ(ObjectLayer::get_impl_ref_count(ObjectLayer::get_impl(&mask)), initial_ref_count);
            EXPECT_EQ(destroy_count, 0u);
          }

          EXPECT_OK(ctx.end());
          EXPECT_EQ(ObjectLayer::get_impl_ref_count(ObjectLayer::get_impl(&mask)), initial_ref_count);
          EXPECT_OK(mask.reset());
          EXPECT_EQ(destroy_count, 1u);
        }

        // The caller can release the mask before an explicit flush, end(), or context destruction.
        for (uint32_t finish_mode = 0; finish_mode < 3; finish_mode++) {
          uint32_t destroy_count = 0;
          BLImage target(16, 16, BL_FORMAT_PRGB32);
          {
            BLImage mask;
            EXPECT_OK(mask.create_from_data(8, 8, BL_FORMAT_A8, pixels, 8, access_mode, destroy_func, &destroy_count));
            BLContext ctx;
            EXPECT_OK(ctx.begin(target, create_info));
            if (use_gradient)
              EXPECT_OK(ctx.set_fill_style(gradient));
            else
              EXPECT_OK(ctx.set_fill_style(BLRgba32(0xFFFFFFFFu)));

            for (uint32_t i = 0; i < 3; i++)
              EXPECT_OK(ctx.fill_mask(BLPointI(0, 0), mask));
            EXPECT_OK(mask.reset());
            EXPECT_EQ(destroy_count, thread_count ? 0u : 1u);

            if (finish_mode == 0)
              EXPECT_OK(ctx.flush(BL_CONTEXT_FLUSH_SYNC));
            else if (finish_mode == 1)
              EXPECT_OK(ctx.end());

            if (finish_mode != 2)
              EXPECT_EQ(destroy_count, 1u);
          }
          EXPECT_EQ(destroy_count, 1u);

          BLImageData target_data;
          EXPECT_OK(target.get_data(&target_data));
          EXPECT_EQ(*static_cast<const uint32_t*>(target_data.pixel_data) >> 24, 0xFFu);
        }
      }
    }
  }

  // Releasing the last mask reference must defer destruction while another context is still writing to it.
  for (uint32_t thread_count = 1; thread_count <= 2; thread_count++) {
    uint32_t destroy_count = 0;
    BLImage target(16, 16, BL_FORMAT_PRGB32);
    BLImage mask;
    EXPECT_OK(mask.create_from_data_mut(8, 8, BL_FORMAT_A8, pixels, 8, destroy_func, &destroy_count));
    BLContext mask_writer(mask);
    EXPECT_OK(mask_writer.fill_all(BLRgba32(0xFFFFFFFFu)));

    BLContextCreateInfo create_info{};
    create_info.thread_count = thread_count;
    BLContext ctx;
    EXPECT_OK(ctx.begin(target, create_info));
    EXPECT_OK(ctx.fill_mask(BLPointI(0, 0), mask, BLRgba32(0xFFFFFFFFu)));
    EXPECT_OK(mask.reset());
    EXPECT_EQ(destroy_count, 0u);
    EXPECT_OK(ctx.end());
    EXPECT_EQ(destroy_count, 0u);
    EXPECT_OK(mask_writer.end());
    EXPECT_EQ(destroy_count, 1u);
  }
}

} // {bl::ContextTests}

#endif // BL_TEST
