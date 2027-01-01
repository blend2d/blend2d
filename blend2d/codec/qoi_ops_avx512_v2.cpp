// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_p.h>
#if !defined(BL_BUILD_NO_CODECS) && BL_TARGET_ARCH_BITS >= 64 && defined(BL_TARGET_OPT_AVX512_V2)

#include <blend2d/axl/commons.h>
#include <blend2d/axl/mem_ops.h>
#include <blend2d/codec/qoi_ops_p.h>
#include <blend2d/simd/simd_p.h>
#include <blend2d/tables/tables_p.h>

namespace bl::Qoi {

static constexpr uint32_t kPixelBufferSize = 2048;
static constexpr uint32_t kPixelGroupSize = 64;
static constexpr uint32_t kRLEMatch = kQoiOpDiff | 0x2Au;
static_assert(kPixelBufferSize >= kPixelGroupSize);

// Codecs - Qoi - Encoder - Ops
// ============================

template<bool HasAlpha>
static BL_INLINE uint8_t* qoi_encode_data_32_avx512_v2(uint8_t* BL_RESTRICT dst_data, uint32_t w, uint32_t h, const uint8_t* BL_RESTRICT src_data, intptr_t src_stride) noexcept {
  // AVX-512 optimizations cannot be used on tiny images or vertical stripes.
  BL_ASSERT(w >= 16u);
  BL_ASSERT(h > 0u);

  constexpr uint32_t kOpsBulkSize = HasAlpha ? 16 : 32;

  struct alignas(64) Scratch {
    uint32_t buckets[64] {};
    alignas(64) uint32_t pixels[kPixelBufferSize + kOpsBulkSize];
    alignas(64) uint8_t run_lengths[kPixelBufferSize + kOpsBulkSize];
    alignas(64) uint32_t encoded_ops[kPixelBufferSize];
    alignas(64) uint8_t encoded_lengths[kPixelBufferSize];
    alignas(64) uint8_t hashes[kPixelBufferSize];
  };

  Scratch buf;
  uint32_t prev_run_len = 0;

  // BulkPixelReader src{src_data, w, w, static_cast<intptr_t>(h - 1u), src_stride - intptr_t(w) * 4};
  size_t horz_remaining = w;
  size_t width = w;
  intptr_t vert_remaining = static_cast<intptr_t>(h - 1u);
  intptr_t stride_gap = src_stride - intptr_t(w) * 4;

  __m512i dg_shuffle     = _mm512_broadcast_i32x4(_mm_setr_epi32(int(0x80018001u), int(0x80058005u), int(0x80098009u), int(0x800D800Du)));
  __m512i rgb_shuffle    = _mm512_broadcast_i32x4(_mm_setr_epi32(int(0x00010280u), int(0x04050680u), int(0x08090A80u), int(0x0C0D0E80u)));
  __m512i luma_shuffle   = _mm512_broadcast_i32x4(_mm_setr_epi32(int(0x80020001u), int(0x80060405u), int(0x800A0809u), int(0x800E0C0Du)));
  __m512i u32_00000001   = _mm512_set1_epi32(static_cast<int>(0x00000001u));
  __m512i u32_00020202   = _mm512_set1_epi32(static_cast<int>(0x00020202u));
  __m512i u32_00082008   = _mm512_set1_epi32(static_cast<int>(0x00082008u));
  __m512i u32_00100401   = _mm512_set1_epi32(static_cast<int>(0x00100401u));
  __m512i u32_FFF0C0F0   = _mm512_set1_epi32(static_cast<int>(0xFFF0C0F0u));
  __m512i u32_FFFCFCFC   = _mm512_set1_epi32(static_cast<int>(0xFFFCFCFCu));
  __m512i u32_0B030507   = _mm512_set1_epi32(static_cast<int>(0x0B030507u));
  __m512i u32_10000001   = _mm512_set1_epi32(static_cast<int>(0x10000001u));
  __m512i alpha_mask     = _mm512_set1_epi32(static_cast<int>(0xFF000000u));
  __m512i hash_mask      = _mm512_set1_epi32(static_cast<int>(kQoiHashMask));
  __m512i op_diff_byte   = _mm512_set1_epi32(static_cast<int>(kQoiOpDiff));
  __m512i op_luma_byte   = _mm512_set1_epi32(static_cast<int>(kQoiOpLuma));
  __m512i op_rgb_byte    = _mm512_set1_epi32(static_cast<int>(kQoiOpRGB));
  __m512i previous_pixel = alpha_mask;

  // Carry the source predecessor separately from the straight-alpha opcode predecessor.
  __m512i prev_bulk = alpha_mask;

  __m512i rle_positions = _mm512_setr_epi32(0x03020100, 0x07060504, 0x0B0A0908, 0x0F0E0D0C,
                                            0x13121110, 0x17161514, 0x1B1A1918, 0x1F1E1D1C,
                                            0x23222120, 0x27262524, 0x2B2A2928, 0x2F2E2D2C,
                                            0x33323130, 0x37363534, 0x3B3A3938, 0x3F3E3D3C);

  // With alpha, gather opcode bits 6, 7, and 0 into a 3-bit lookup index. Without alpha, the two class bits
  // map directly to lengths 1, 2, and 4 with an XOR bias of 7.
  __m512i code_len_matrix = _mm512_set1_epi64(int64_t(HasAlpha ? 0x4080010000000000u : 0x8040C00000000000u));

  // Indices 1 and 5 are DIFF, 2 and 6 are LUMA, 3 is RGB, and 7 is RGBA.
  [[maybe_unused]] __m512i code_len_table = _mm512_set1_epi64(0x0502010104020101u);
  [[maybe_unused]] __m512i r_shuffle = _mm512_broadcast_i32x4(_mm_setr_epi32(int(0x80808002u), int(0x80808006u), int(0x8080800Au), int(0x8080800Eu)));
  [[maybe_unused]] __m512i g_shuffle = _mm512_broadcast_i32x4(_mm_setr_epi32(int(0x80808001u), int(0x80808005u), int(0x80808009u), int(0x8080800Du)));

  [[maybe_unused]] __m512i byte_mask = _mm512_set1_epi32(static_cast<int>(0xFFu));
  [[maybe_unused]] __m512i alpha_pred = _mm512_set1_epi32(static_cast<int>(0xFF000000u - 1u));

  for (;;) {
    uint32_t count = 0;

    uint32_t fast_case = 1;

    BL_NOUNROLL
    do {
      uint32_t* pixels_dst = buf.pixels + count;
      __m512i p0, p1, p2;
      __m512i c0, c1, c2, c3;
      __mmask16 rle0, rle1, rle2, rle3;

      auto fix_channels = [](__m512i pix, [[maybe_unused]] __m512i alpha_mask) noexcept {
        if constexpr (HasAlpha) {
          return pix;
        }
        else {
          return _mm512_or_si512(pix, alpha_mask);
        }
      };

      // Keep pixel zero even when it continues a run from the preceding group.
      size_t n = 0;
      if (horz_remaining >= kPixelGroupSize) {
        horz_remaining -= kPixelGroupSize;
        p0 = fix_channels(_mm512_loadu_si512(src_data + 0u), alpha_mask);
        rle0 = _mm512_cmpneq_epi32_mask(p0, _mm512_alignr_epi32(p0, prev_bulk, 15));
        fast_case &= static_cast<uint32_t>(rle0);

        p1 = fix_channels(_mm512_loadu_si512(src_data + 64u), alpha_mask);
        rle1 = _mm512_cmpneq_epi32_mask(p1, _mm512_alignr_epi32(p1, p0, 15));
        rle0 |= 0x0001u;

        p2 = fix_channels(_mm512_loadu_si512(src_data + 128u), alpha_mask);
        prev_bulk = fix_channels(_mm512_loadu_si512(src_data + 192u), alpha_mask);
        src_data += kPixelGroupSize * 4u;

        if (axl::bool_and(horz_remaining == 0u, vert_remaining > 0)) {
          vert_remaining--;
          horz_remaining = width;
          src_data += stride_gap;
        }
        n = kPixelGroupSize;
      }
      else {
        constexpr uint32_t kFullMask = 0xFFFFu;

        size_t part;
        uint32_t mask;
        __m512i p3;

        p1 = _mm512_setzero_si512();
        p2 = _mm512_setzero_si512();
        p3 = _mm512_setzero_si512();

#define LOAD_16_PIXELS(dst_pix)                                                                                 \
        part = axl::min<size_t>(horz_remaining, 16u);                                                           \
        mask = _bzhi_u32(kFullMask, static_cast<uint32_t>(part));                                               \
        dst_pix = _mm512_maskz_loadu_epi32(static_cast<__mmask16>(mask), src_data);                             \
                                                                                                                \
        if (horz_remaining == part) {                                                                           \
          mask ^= kFullMask;                                                                                    \
                                                                                                                \
          if (BL_UNLIKELY(vert_remaining <= 0)) {                                                               \
            horz_remaining = 0u;                                                                                \
            n += part;                                                                                          \
            goto loader_done;                                                                                   \
          }                                                                                                     \
                                                                                                                \
          src_data += stride_gap;                                                                               \
          dst_pix = _mm512_mask_expandloadu_epi32(dst_pix, static_cast<__mmask16>(mask), src_data + part * 4u); \
                                                                                                                \
          vert_remaining--;                                                                                     \
          horz_remaining += width;                                                                              \
        }                                                                                                       \
                                                                                                                \
        src_data += 16 * 4u;                                                                                    \
        n += 16;                                                                                                \
        horz_remaining -= 16

        LOAD_16_PIXELS(p0);
        LOAD_16_PIXELS(p1);
        LOAD_16_PIXELS(p2);
        LOAD_16_PIXELS(p3);
#undef LOAD_16_PIXELS
loader_done:
        p0 = fix_channels(p0, alpha_mask);
        rle0 = _mm512_cmpneq_epi32_mask(p0, _mm512_alignr_epi32(p0, prev_bulk, 15));
        fast_case &= static_cast<uint32_t>(rle0);

        p1 = fix_channels(p1, alpha_mask);
        rle1 = _mm512_cmpneq_epi32_mask(p1, _mm512_alignr_epi32(p1, p0, 15));
        rle0 |= 0x0001u;

        p2 = fix_channels(p2, alpha_mask);
        prev_bulk = fix_channels(p3, alpha_mask);
      }

      c0 = _mm512_maskz_compress_epi32(rle0, p0);
      c1 = _mm512_maskz_compress_epi32(rle1, p1);
      _mm512_storeu_epi32(pixels_dst, c0);
      pixels_dst += static_cast<uint32_t>(_mm_popcnt_u32(rle0));

      rle2 = _mm512_cmpneq_epi32_mask(p2, _mm512_alignr_epi32(p2, p1, 15));
      rle3 = _mm512_cmpneq_epi32_mask(prev_bulk, _mm512_alignr_epi32(prev_bulk, p2, 15));

      // Bound a continuation to 48 pixels. A synthetic lane 48 also needs the slow writer.
      __mmask16 split_run = __mmask16(rle0 == 0x0001u);
      fast_case &= static_cast<uint32_t>(~split_run | rle3);
      rle3 |= split_run;

      c2 = _mm512_maskz_compress_epi32(rle2, p2);
      c3 = _mm512_maskz_compress_epi32(rle3, prev_bulk);

      _mm512_storeu_epi32(pixels_dst, c1);
      pixels_dst += static_cast<uint32_t>(_mm_popcnt_u32(rle1));

      uint32_t pop_2 = static_cast<uint32_t>(_mm_popcnt_u32(rle2));
      uint64_t rle_starts = _bzhi_u64((static_cast<uint64_t>(rle0) <<  0) |
                                      (static_cast<uint64_t>(rle1) << 16) |
                                      (static_cast<uint64_t>(rle2) << 32) |
                                      (static_cast<uint64_t>(rle3) << 48), n);

      uint32_t compressed_pixel_count = static_cast<uint32_t>(_mm_popcnt_u64(rle_starts));

      _mm512_storeu_epi32(pixels_dst, c2);
      uint64_t rle_ends = (rle_starts >> 1) | (uint64_t(1) << (n - 1u));

      // Compress start and inclusive end positions in parallel. Their difference
      // plus one gives the number of original pixels represented by each entry.
      __m512i first = _mm512_maskz_compress_epi8(__mmask64(rle_starts), rle_positions);
      __m512i last = _mm512_maskz_compress_epi8(__mmask64(rle_ends), rle_positions);
      __m512i lengths = _mm512_sub_epi8(last, first);

      _mm512_storeu_epi8(buf.run_lengths + count, lengths);
      _mm512_storeu_epi32(pixels_dst + pop_2, c3);

      count += compressed_pixel_count;
    } while (horz_remaining != 0u && count <= kPixelBufferSize - kPixelGroupSize);

    // Dummy stores to make tools happy about reading past `pixels + count` in the loop below. The store is
    // otherwise unneeded as pixels past end are never serialized to the destination - it's just to avoid a
    // tail loop and/or masked fetches. Note that `alpha_mask` is arbitrary as its content is irrelevant.
    _mm512_storeu_epi32(buf.pixels + count +  0, alpha_mask);
    if (!HasAlpha) {
      _mm512_storeu_epi32(buf.pixels + count + 16, alpha_mask);
    }

    // Instructions are already in stream byte order. Prepare their lengths as well: DIFF is one byte, LUMA
    // two, and RGB four. DIFF(0, 0, 0) identifies retained group starts that repeat their predecessor.
    BL_ASSUME(count > 0u);
    uint32_t i = 0;

    BL_NOUNROLL
    do {
      if constexpr (HasAlpha) {
        constexpr int kRound = _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC;

        __m512i p0 = _mm512_load_epi32(buf.pixels + i);
        __m512i a0_check = _mm512_sub_epi32(p0, u32_00000001);
        __m512i a0 = _mm512_srli_epi32(p0, 24);

        if (_mm512_cmplt_epu32_mask(a0_check, alpha_pred) != 0) {
          // Bias exact half ties upward to match integer unpremultiplication.
          __m512 scale = _mm512_div_ps(_mm512_set1_ps(255.0001f), _mm512_cvtepi32_ps(_mm512_max_epi32(a0, u32_00000001)));

          a0 = _mm512_slli_epi32(a0, 24);
          __m512i r0 = _mm512_shuffle_epi8(p0, r_shuffle);
          __m512i g0 = _mm512_shuffle_epi8(p0, g_shuffle);
          __m512i b0 = _mm512_and_si512(p0, byte_mask);

          r0 = _mm512_cvt_roundps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(r0), scale), kRound);
          g0 = _mm512_cvt_roundps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(g0), scale), kRound);
          b0 = _mm512_cvt_roundps_epi32(_mm512_mul_ps(_mm512_cvtepi32_ps(b0), scale), kRound);

          r0 = _mm512_slli_epi32(r0, 16);
          g0 = _mm512_slli_epi32(g0, 8);
          p0 = _mm512_or_si512(_mm512_or_si512(b0, g0), _mm512_or_si512(r0, a0));
        }

        __m512i d0 = _mm512_sub_epi8(p0, _mm512_alignr_epi32(p0, previous_pixel, 15));
        __m512i dg0 = _mm512_shuffle_epi8(d0, dg_shuffle);
        __m512i diff0 = _mm512_add_epi8(d0, u32_00020202);
        __m512i luma0 = _mm512_add_epi8(_mm512_sub_epi8(d0, dg0), u32_00082008);
        __m512i code0 = _mm512_shuffle_epi8(p0, rgb_shuffle);

        __mmask16 argb_mask0 = _mm512_test_epi32_mask(d0, alpha_mask);
        __mmask16 luma_mask0 = _mm512_testn_epi32_mask(luma0, u32_FFF0C0F0);

        luma0 = _mm512_shuffle_epi8(luma0, luma_shuffle);
        code0 = _mm512_or_si512(code0, op_rgb_byte);
        __mmask16 diff_mask0 = _mm512_testn_epi32_mask(diff0, u32_FFFCFCFC);

        luma0 = _mm512_madd_epi16(luma0, u32_10000001);
        diff0 = _mm512_dpbusd_epi32(op_diff_byte, diff0, u32_00100401);
        code0 = _mm512_mask_or_epi32(code0, argb_mask0, code0, u32_00000001);

        __m512i hashes0 = _mm512_dpbusd_epi32(_mm512_setzero_si512(), p0, u32_0B030507);
        code0 = _mm512_mask_or_epi32(code0, luma_mask0, luma0, op_luma_byte);
        hashes0 = _mm512_and_si512(hashes0, hash_mask);

        // Mixed RGB, LUMA, and DIFF codes.
        code0 = _mm512_mask_mov_epi32(code0, diff_mask0, diff0);
        _mm_store_si128(reinterpret_cast<__m128i*>(buf.hashes + i +  0u), _mm512_cvtepi32_epi8(hashes0));
        __m512i lengths0 = _mm512_gf2p8affine_epi64_epi8(code0, code_len_matrix, 0);
        _mm512_store_epi32(buf.encoded_ops + i +  0u, code0);

        lengths0 = _mm512_shuffle_epi8(code_len_table, lengths0);
        _mm_store_si128(reinterpret_cast<__m128i*>(buf.encoded_lengths + i +  0u), _mm512_cvtepi32_epi8(lengths0));

        previous_pixel = p0;
        i += 16u;
      }
      else {
        __m512i p0 = _mm512_load_epi32(buf.pixels + i +  0u);
        __m512i p1 = _mm512_load_epi32(buf.pixels + i + 16u);

        __m512i d0 = _mm512_sub_epi8(p0, _mm512_alignr_epi32(p0, previous_pixel, 15));
        __m512i d1 = _mm512_sub_epi8(p1, _mm512_alignr_epi32(p1, p0, 15));

        __m512i dg0 = _mm512_shuffle_epi8(d0, dg_shuffle);
        __m512i dg1 = _mm512_shuffle_epi8(d1, dg_shuffle);

        __m512i diff0 = _mm512_add_epi8(d0, u32_00020202);
        __m512i diff1 = _mm512_add_epi8(d1, u32_00020202);

        __m512i luma0 = _mm512_add_epi8(_mm512_sub_epi8(d0, dg0), u32_00082008);
        __m512i luma1 = _mm512_add_epi8(_mm512_sub_epi8(d1, dg1), u32_00082008);

        __m512i code0 = _mm512_shuffle_epi8(p0, rgb_shuffle);
        __m512i code1 = _mm512_shuffle_epi8(p1, rgb_shuffle);

        // Check the biased BGRA deltas before the packing shuffle drops alpha and swaps B and G.
        __mmask16 luma_mask0 = _mm512_testn_epi32_mask(luma0, u32_FFF0C0F0);
        __mmask16 luma_mask1 = _mm512_testn_epi32_mask(luma1, u32_FFF0C0F0);

        luma0 = _mm512_shuffle_epi8(luma0, luma_shuffle);
        luma1 = _mm512_shuffle_epi8(luma1, luma_shuffle);

        code0 = _mm512_or_si512(code0, op_rgb_byte);
        code1 = _mm512_or_si512(code1, op_rgb_byte);

        __mmask16 diff_mask0 = _mm512_testn_epi32_mask(diff0, u32_FFFCFCFC);
        __mmask16 diff_mask1 = _mm512_testn_epi32_mask(diff1, u32_FFFCFCFC);

        luma0 = _mm512_madd_epi16(luma0, u32_10000001);
        luma1 = _mm512_madd_epi16(luma1, u32_10000001);

        diff0 = _mm512_dpbusd_epi32(op_diff_byte, diff0, u32_00100401);
        diff1 = _mm512_dpbusd_epi32(op_diff_byte, diff1, u32_00100401);

        __m512i hashes0 = _mm512_dpbusd_epi32(_mm512_setzero_si512(), p0, u32_0B030507);
        __m512i hashes1 = _mm512_dpbusd_epi32(_mm512_setzero_si512(), p1, u32_0B030507);

        code0 = _mm512_mask_or_epi32(code0, luma_mask0, luma0, op_luma_byte);
        code1 = _mm512_mask_or_epi32(code1, luma_mask1, luma1, op_luma_byte);

        hashes0 = _mm512_and_si512(hashes0, hash_mask);
        hashes1 = _mm512_and_si512(hashes1, hash_mask);

        // Mixed RGB, LUMA, and DIFF codes.
        code0 = _mm512_mask_mov_epi32(code0, diff_mask0, diff0);
        code1 = _mm512_mask_mov_epi32(code1, diff_mask1, diff1);

        _mm_store_si128(reinterpret_cast<__m128i*>(buf.hashes + i +  0u), _mm512_cvtepi32_epi8(hashes0));
        _mm_store_si128(reinterpret_cast<__m128i*>(buf.hashes + i + 16u), _mm512_cvtepi32_epi8(hashes1));

        __m512i lengths0 = _mm512_gf2p8affine_epi64_epi8(code0, code_len_matrix, 7);
        __m512i lengths1 = _mm512_gf2p8affine_epi64_epi8(code1, code_len_matrix, 7);

        _mm512_store_epi32(buf.encoded_ops + i +  0u, code0);
        _mm512_store_epi32(buf.encoded_ops + i + 16u, code1);

        _mm_store_si128(reinterpret_cast<__m128i*>(buf.encoded_lengths + i +  0u), _mm512_cvtepi32_epi8(lengths0));
        _mm_store_si128(reinterpret_cast<__m128i*>(buf.encoded_lengths + i + 16u), _mm512_cvtepi32_epi8(lengths1));

        previous_pixel = p1;
        i += 32u;
      }
    } while (i < count);

    if constexpr (HasAlpha) {
      previous_pixel = _mm512_permutexvar_epi32(_mm512_set1_epi32(static_cast<int>((count - 1u) % 16u)), previous_pixel);
    }
    else {
      previous_pixel = _mm512_set1_epi32(static_cast<int>(buf.pixels[count - 1u]));
    }

    // The caller reserves 4-5 bytes per source pixel (depending on pixel format) and 8 bytes padding, thus
    // it's guaranteed that there is always at least 12-13 bytes available at any time, which is more than
    // each iteration writes (single encoded operation followed by a tentative QOI_OP_RUN).
#if defined(__GNUC__)
    {
      // Bias the array bases so the index reaches zero at the end of the batch.
      intptr_t writer_index = -static_cast<intptr_t>(count);
      uint8_t* bytes_base = reinterpret_cast<uint8_t*>(&buf) + count;
      uint8_t* dwords_base = reinterpret_cast<uint8_t*>(&buf) + size_t(count) * 4u;
      uint32_t hash;
      uint32_t op;
      uint32_t p;
      uint32_t op_len;

      // The common path updates the bucket before selecting the opcode and length. Emit separate fast and slow
      // loops. Only the slow loop includes the continuation handler. Both writers use the caller's output padding.
      asm volatile (
        "test{l %k[fast], %k[fast]| %k[fast], %k[fast]}\n\t"
        "jz .Lqoi_write_%=_1\n\t"
        ".irp handle_rle, 0, 1\n\t"
        ".p2align 6\n\t"
        ".Lqoi_write_%=_\\handle_rle:\n\t"
        "movz{bl %c[hashes](%[bytes_base],%[i]), %k[hash]|x %k[hash], byte ptr [%[bytes_base] + %[i] + %c[hashes]]}\n\t"
        "mov{l %c[encoded_ops](%[dwords_base],%[i],4), %k[op]| %k[op], dword ptr [%[dwords_base] + %[i]*4 + %c[encoded_ops]]}\n\t"
        "mov{l %c[pixels](%[dwords_base],%[i],4), %k[p]| %k[p], dword ptr [%[dwords_base] + %[i]*4 + %c[pixels]]}\n\t"
        ".if \\handle_rle\n\t"
        "cmp{l %[repeat], %k[op]| %k[op], %[repeat]}\n\t"
        "je .Lqoi_repeat_%=\n\t"
        ".endif\n\t"
        "cmp{l %k[p], %c[buckets](%[src],%q[hash],4)| dword ptr [%[src] + %q[hash]*4 + %c[buckets]], %k[p]}\n\t"
        "mov{l %k[p], %c[buckets](%[src],%q[hash],4)| dword ptr [%[src] + %q[hash]*4 + %c[buckets]], %k[p]}\n\t"
        "movz{bl %c[runs](%[bytes_base],%[i]), %k[prev]|x %k[prev], byte ptr [%[bytes_base] + %[i] + %c[runs]]}\n\t"
        "movz{bl %c[lengths](%[bytes_base],%[i]), %k[len]|x %k[len], byte ptr [%[bytes_base] + %[i] + %c[lengths]]}\n\t"
        ".if %c[alpha]\n\t"
        "mov{l %k[p], 1(%[dst])| dword ptr [%[dst] + 1], %k[p]}\n\t"
        ".endif\n\t"
        "cmove{l %k[hash], %k[op]| %k[op], %k[hash]}\n\t"
        "cmove{l %k[one], %k[len]| %k[len], %k[one]}\n\t"
        "mov{l %k[op], (%[dst])| dword ptr [%[dst]], %k[op]}\n\t"
        // Only the low byte is stored. A negative displacement keeps the LEA short.
        "lea{l %c[run_bias](%q[prev]), %k[op]| %k[op], [%q[prev] + %c[run_bias]]}\n\t"
        "mov{b %b[op], (%[dst],%q[len])| byte ptr [%[dst] + %q[len]], %b[op]}\n\t"
        "cmp{l $1, %k[prev]| %k[prev], 1}\n\t"
        // Include a RUN byte in the advance when the pending run is nonzero.
        "sbb{l $-1, %k[len]| %k[len], -1}\n\t"
        "add{q %q[len], %[dst]| %[dst], %q[len]}\n\t"
        ".Lqoi_next_%=_\\handle_rle:\n\t"
        "inc{q %[i]| %[i]}\n\t"
        "jne .Lqoi_write_%=_\\handle_rle\n\t"
        "jmp .Lqoi_end_%=\n\t"
        ".if \\handle_rle\n\t"
        // Rewind over the pending RUN byte and merge it with this continuation.
        ".Lqoi_repeat_%=:\n\t"
        "movz{bl %c[runs](%[bytes_base],%[i]), %k[p]|x %k[p], byte ptr [%[bytes_base] + %[i] + %c[runs]]}\n\t"
        "cmp{l $1, %k[prev]| %k[prev], 1}\n\t"
        "adc{q $-1, %[dst]| %[dst], -1}\n\t"
        "lea{l 1(%q[prev],%q[p]), %k[prev]| %k[prev], [%q[prev] + %q[p] + 1]}\n\t"
        "cmp{l %[max_run], %k[prev]| %k[prev], %[max_run]}\n\t"
        "jbe .Lqoi_remainder_%=\n\t"
        "mov{b %[full_run], (%[dst])| byte ptr [%[dst]], %[full_run]}\n\t"
        "inc{q %[dst]| %[dst]}\n\t"
        "sub{l %[max_run], %k[prev]| %k[prev], %[max_run]}\n\t"
        ".Lqoi_remainder_%=:\n\t"
        "lea{l %c[run_bias](%q[prev]), %k[op]| %k[op], [%q[prev] + %c[run_bias]]}\n\t"
        "mov{b %b[op], (%[dst])| byte ptr [%[dst]], %b[op]}\n\t"
        "inc{q %[dst]| %[dst]}\n\t"
        "xor{l %k[op], %k[op]| %k[op], %k[op]}\n\t"
        "cmp{l %[max_run], %k[prev]| %k[prev], %[max_run]}\n\t"
        "cmove{l %k[op], %k[prev]| %k[prev], %k[op]}\n\t"
        "jmp .Lqoi_next_%=_\\handle_rle\n\t"
        ".endif\n\t"
        ".endr\n\t"
        ".Lqoi_end_%=:\n\t"
        : [dst] "+&r"(dst_data), [prev] "+&r"(prev_run_len), [i] "+&r"(writer_index),
          [hash] "=&r"(hash), [op] "=&r"(op), [p] "=&r"(p), [len] "=&r"(op_len)
        : [src] "r"(&buf), [bytes_base] "r"(bytes_base), [dwords_base] "r"(dwords_base), [one] "r"(1u),
          [alpha] "i"(HasAlpha), [fast] "r"(fast_case),
          [buckets] "i"(offsetof(Scratch, buckets)), [pixels] "i"(offsetof(Scratch, pixels)),
          [runs] "i"(offsetof(Scratch, run_lengths)), [encoded_ops] "i"(offsetof(Scratch, encoded_ops)),
          [lengths] "i"(offsetof(Scratch, encoded_lengths)), [hashes] "i"(offsetof(Scratch, hashes)),
          [repeat] "i"(kRLEMatch), [run_bias] "i"(int(kQoiOpRun) - 1 - 256),
          [max_run] "i"(kQoiMaxRunLen), [full_run] "i"(kQoiOpRun + kQoiMaxRunLen - 1u)
        : "cc", "memory"
      );
    }
#else
    if (fast_case) {
      for (i = 0; i < count; i++) {
        uint32_t hash = buf.hashes[i];
        uint32_t bucket = buf.buckets[hash];

        uint32_t op = buf.encoded_ops[i];
        uint32_t p = buf.pixels[i];
        uint32_t n = buf.run_lengths[i];
        size_t op_len = buf.encoded_lengths[i];

        buf.buckets[hash] = p;

        // This effectively writes a single-byte alpha, which is only used by QOI_OP_RGBA. If it's not, the byte is not used.
        if constexpr (HasAlpha) {
          axl::storeu_u32_le(dst_data + 1, p);
        }

        if (bucket == p) {
          op = hash;
          op_len = 1u;
        }

        axl::storeu_u32_le(dst_data, op);
        prev_run_len = n;
        n += kQoiOpRun - 1u;

        dst_data[op_len] = uint8_t(n);
        dst_data += op_len + static_cast<size_t>(prev_run_len != 0);
      }
    }
    else {
      for (i = 0; i < count; i++) {
        uint32_t hash = buf.hashes[i];
        uint32_t bucket = buf.buckets[hash];

        uint32_t op = buf.encoded_ops[i];
        uint32_t p = buf.pixels[i];
        uint32_t n = buf.run_lengths[i];

        if (BL_LIKELY(op != kRLEMatch)) {
          size_t op_len = buf.encoded_lengths[i];

          buf.buckets[hash] = p;

          // This effectively writes a single-byte alpha, which is only used by QOI_OP_RGBA. If it's not, the byte is not used.
          if constexpr (HasAlpha) {
            axl::storeu_u32_le(dst_data + 1, p);
          }

          if (bucket == p) {
            op = hash;
            op_len = 1u;
          }

          axl::storeu_u32_le(dst_data, op);
          prev_run_len = n;
          n += kQoiOpRun - 1u;

          dst_data[op_len] = uint8_t(n);
          dst_data += op_len + static_cast<size_t>(prev_run_len != 0);
        }
        else {
          // At most 48 pixels join a pending run of at most 61 pixels, so two RUN bytes suffice.
          dst_data -= prev_run_len != 0u;
          n += prev_run_len + 1u;

          if (n > kQoiMaxRunLen) {
            *dst_data++ = uint8_t(kQoiOpRun + kQoiMaxRunLen - 1u);
            n -= kQoiMaxRunLen;
          }

          *dst_data++ = uint8_t(kQoiOpRun - 1u + n);
          prev_run_len = n == kQoiMaxRunLen ? 0u : n;
        }
      }
    }
#endif

    if (horz_remaining == 0u) {
      break;
    }
  }

  return dst_data;
}

uint8_t* qoi_encode_data_xrgb32_avx512_v2(uint8_t* BL_RESTRICT dst_data, uint32_t w, uint32_t h, const uint8_t* BL_RESTRICT src_data, intptr_t src_stride) noexcept {
  return qoi_encode_data_32_avx512_v2<false>(dst_data, w, h, src_data, src_stride);
}

uint8_t* qoi_encode_data_prgb32_avx512_v2(uint8_t* BL_RESTRICT dst_data, uint32_t w, uint32_t h, const uint8_t* BL_RESTRICT src_data, intptr_t src_stride) noexcept {
  return qoi_encode_data_32_avx512_v2<true>(dst_data, w, h, src_data, src_stride);
}

} // {bl::Qoi}

#endif // !BL_BUILD_NO_CODECS && BL_TARGET_ARCH_BITS >= 64 && BL_TARGET_OPT_AVX512_V2
