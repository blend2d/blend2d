// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_COMPRESSION_DEFLATE_DECODER_FAST_IMPL_P_H_INCLUDED
#define BLEND2D_COMPRESSION_DEFLATE_DECODER_FAST_IMPL_P_H_INCLUDED

#include <blend2d/axl/commons.h>
#include <blend2d/axl/mem_ops.h>
#include <blend2d/core/runtime_p.h>
#include <blend2d/compression/deflate_decoder_p.h>
#include <blend2d/compression/deflate_decoder_fast_p.h>
#include <blend2d/compression/deflate_decoder_utils_p.h>

//! \cond INTERNAL

namespace bl::Compression::Deflate::Fast {
namespace {

DecoderFastResult decode_impl(
  Decoder* ctx,
  uint8_t* dst_start,
  uint8_t* dst_ptr,
  uint8_t* dst_end,
  const uint8_t* src_ptr,
  const uint8_t* src_end
) noexcept {
  constexpr size_t kCopyRegSize = sizeof(CopyContext::Register);

  DecoderBits bits;
  bits.load_state(ctx);

  const DecodeTables& tables = ctx->tables;
  const auto& litlen_table = tables.litlen_decode_table;
  DecoderTableMask litlen_table_mask(ctx->_litlen_table_bits);
  DecoderTableMask offset_table_mask(ctx->_offset_table_bits);

  // A refill supplies a full physical word. The lookahead must fit after two short entries
  // or after one split match. A cold entry after a short copy gets a fresh refill.
  static_assert(2u * (kDecoderFusedTableBits + kMaxExtraOffsetBits) + kDecoderFusedTableBits <= axl::bit_size_of<BLBitWord>);
  static_assert(kMaxMatchBits + kDecoderFusedTableBits <= axl::bit_size_of<BLBitWord>);

  for (;;) {
    // Destination and source pointer conditions:
    //  - at least one full refill and 8 additional bytes must be available to enter the fast loop.
    //  - at least one full match must be possible for decoding one entry (thus `kMaxMatchLen + kDstBytesPerIter`).
    intptr_t src_remaining_iters = intptr_t(axl::ptr_byte_diff(src_ptr, src_end) >> kSrcBytesPerIterShift);
    intptr_t dst_remaining_iters = intptr_t(axl::ptr_byte_diff(dst_ptr, dst_end) >> kDstBytesPerIterShift);

    intptr_t batch_iters = bl_min(src_remaining_iters - intptr_t(kSrcMinScratchShifted),
                                  dst_remaining_iters - intptr_t(kDstMinScratchShifted));
    if (batch_iters <= intptr_t(kMinimumFastIterCount))
      break;

    // The short-copy flag shares the sign bit with the negative budget.
    int32_t safe_iters = -int32_t(bl_min(batch_iters - 1, intptr_t(INT32_MAX)));

    src_ptr += bits.refill_bit_word(axl::loadu_le<BLBitWord>(src_ptr));

    // Decode one entry ahead here.
    DecodeEntry64 entry = litlen_table[bits.extract(litlen_table_mask)];

    auto refill = [&]() noexcept {
      BL_ASSERT(axl::ptr_byte_diff(dst_ptr, dst_end) >= kDstBytesPerIter + kMaxMatchLen);
      BL_ASSERT(axl::ptr_byte_diff(src_ptr, src_end) >= kSrcBytesPerIter);

      src_ptr += bits.refill_bit_word(axl::loadu_le<BLBitWord>(src_ptr));
    };

    auto copy_short_entry = [&]() noexcept {
      uint32_t offset = DecoderUtils::match_distance(bits.bit_word, entry);
      bits.consumed(entry);

      uint32_t lit_count = entry.literal_count();
      uint32_t advance = entry.output_size();
      uint16_t literals = uint16_t(entry.value >> 8);

      entry = litlen_table[bits.extract(litlen_table_mask)];

      if (BL_UNLIKELY(offset > axl::ptr_byte_diff(dst_start, dst_ptr))) {
        // At the start of the stream, a literal's dummy source may precede the output.
        if (lit_count == 0u)
          return false;
        axl::storeu_le(dst_ptr, literals);
      }
      else {
        uint8_t* copy_dst = dst_ptr + lit_count;
        const uint8_t* match_ptr = copy_dst - offset;

        // A match overwrites the literal store. For literals, the copy only writes beyond
        // the logical end of the output, within the space reserved by the fast loop.
#if defined(BL_DECODER_USE_SWIZZLEV)
        // Read the history before the literal store, which a close 16-byte load can overlap.
        auto match = CopyContext::load_raw(match_ptr);
        if (offset < advance) {
          CopyContext match_ctx;
          match_ctx.init_repeat(offset);
          match = match_ctx.repeat(match);
        }
        axl::storeu_le(dst_ptr, literals);
        CopyContext::store_raw(copy_dst, match);
#else
        axl::storeu_le(dst_ptr, literals);
        if (offset >= DecodeEntry64::kShortCopySize) {
          copy_bitwords<DecodeEntry64::kShortCopySize>(copy_dst, match_ptr);
        }
        else {
          for (uint32_t i = 0; i < advance; i++)
            copy_dst[i] = match_ptr[i];
        }
#endif
      }

      dst_ptr += advance;
      safe_iters += int32_t((advance + (kDstBytesPerIter - 1u)) / kDstBytesPerIter);
      return true;
    };

    for (;;) {
      if (BL_LIKELY(entry.is_short_copy_with_iter(safe_iters))) {
        refill();
        if (BL_UNLIKELY(!copy_short_entry())) {
          goto ErrorInvalidData;
        }

        // No need to check `safe_iters`, because it contains one iteration less for exactly this case.
        if (entry.is_short_copy()) {
          if (BL_UNLIKELY(!copy_short_entry())) {
            goto ErrorInvalidData;
          }
          continue;
        }
      }

      if (safe_iters >= 0)
        break;

      refill();

      uint32_t length;
      uint32_t offset;

      if (entry.distance) {
        length = entry.match_length();
        offset = DecoderUtils::match_distance(bits.bit_word, entry);
        bits.consumed(entry);
        goto CopyMatch;
      }

      length = DecoderUtils::raw_payload(entry) + DecoderUtils::extract_extra(bits.bit_word, entry);

      if (BL_UNLIKELY(!DecoderUtils::is_off_or_len(entry))) {
        entry = litlen_table[length & 0x7FFFu];
        if (DecoderUtils::is_literal(entry)) {
          *dst_ptr++ = uint8_t(entry.value >> 8);
          bits.consumed(entry);
          entry = litlen_table[bits.extract(litlen_table_mask)];
          safe_iters++;
          continue;
        }

        if (BL_UNLIKELY(DecoderUtils::is_end_of_block(entry))) {
          bits.consumed(entry);
          if (BL_LIKELY(!DecoderUtils::is_end_of_block_invalid(entry)))
            goto BlockDone;
          else
            goto ErrorInvalidData;
        }

        length = DecoderUtils::raw_payload(entry) + DecoderUtils::extract_extra(bits.bit_word, entry);
      }

      bits.consumed(entry);

      {
        DecodeEntry32 offset_entry = tables.offset_decode_table[bits.extract(offset_table_mask)];
        offset = DecoderUtils::raw_payload(offset_entry) + DecoderUtils::extract_extra(bits.bit_word, offset_entry);

        if (BL_UNLIKELY(!DecoderUtils::is_off_or_len(offset_entry))) {
          offset_entry = tables.offset_decode_table[offset];
          offset = DecoderUtils::raw_payload(offset_entry) + DecoderUtils::extract_extra(bits.bit_word, offset_entry);

          if (BL_UNLIKELY(DecoderUtils::is_end_of_block(offset_entry))) {
            goto ErrorInvalidData;
          }
        }

        bits.consumed(offset_entry);
      }

CopyMatch:
      BL_ASSERT(axl::ptr_byte_diff(dst_ptr, dst_end) >= length + kDstBytesPerIter);
      size_t dst_size = axl::ptr_byte_diff(dst_start, dst_ptr);

      if (BL_UNLIKELY(offset > dst_size)) {
        goto ErrorInvalidData;
      }

      const uint8_t* match_ptr = dst_ptr - offset;
      CopyContext::Register r0 = CopyContext::load(match_ptr);

      uint8_t* copy_ptr = dst_ptr;
      dst_ptr += length;

      safe_iters += int32_t((length + (kDstBytesPerIter - 1)) / kDstBytesPerIter);

      if (BL_LIKELY(offset >= kCopyRegSize)) {
        CopyContext::store(copy_ptr, r0);

        r0 = CopyContext::load_raw(match_ptr + kCopyRegSize);
        entry = litlen_table[bits.extract(litlen_table_mask)];
        match_ptr += kCopyRegSize * 2u;

        CopyContext::store_raw(copy_ptr + kCopyRegSize, r0);
        copy_ptr += kCopyRegSize * 2u;

        BL_NOUNROLL
        while (copy_ptr < dst_ptr) {
          r0 = CopyContext::load_raw(match_ptr);
          CopyContext::store_raw(copy_ptr, r0);

          r0 = CopyContext::load_raw(match_ptr + kCopyRegSize);
          match_ptr += kCopyRegSize * 2u;

          CopyContext::store_raw(copy_ptr + kCopyRegSize, r0);
          copy_ptr += kCopyRegSize * 2u;
        }
      }
      else {
        CopyContext match_ctx;

        match_ctx.init_repeat(offset);
        r0 = match_ctx.repeat(r0);

        entry = litlen_table[bits.extract(litlen_table_mask)];

        CopyContext::store(copy_ptr, r0);
        copy_ptr += kCopyRegSize;

        if (copy_ptr < dst_ptr) {
          match_ctx.init_rotate(offset);

          BL_NOUNROLL
          do {
            r0 = match_ctx.rotate(r0);
            CopyContext::store(copy_ptr, r0);
            copy_ptr += kCopyRegSize;
          } while (copy_ptr < dst_ptr);
        }
      }
    }
  }

  bits.fix_length_after_fast_loop();
  bits.store_state(ctx);
  return DecoderFastResult{DecoderFastStatus::kOk, dst_ptr, src_ptr};

BlockDone:
  bits.fix_length_after_fast_loop();
  bits.store_state(ctx);
  return DecoderFastResult{DecoderFastStatus::kBlockDone, dst_ptr, src_ptr};

ErrorInvalidData:
  bits.fix_length_after_fast_loop();
  bits.store_state(ctx);
  return DecoderFastResult{DecoderFastStatus::kInvalidData, dst_ptr, src_ptr};
}

} // {anonymous}
} // {bl::Compression::Deflate::Fast}

//! \endcond

#endif // BLEND2D_COMPRESSION_DEFLATE_DECODER_FAST_IMPL_P_H_INCLUDED
