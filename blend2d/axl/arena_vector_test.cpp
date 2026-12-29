// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#include <blend2d/core/api_build_test_p.h>
#if defined(BL_TEST)

#include <blend2d/axl/arena_allocator_p.h>
#include <blend2d/axl/arena_vector_p.h>

// bl::ArenaVector - Tests
// =======================

namespace bl::Tests {

// Larger than the largest struct that BLArray supports.
struct LargeItem {
  uint64_t values[12];
};

TEST_CASE(support_arena_vector) {
  ArenaAllocator allocator(4096);

  TEST_LOG("Default constructed vector has no data");
  {
    ArenaVector<uint32_t> v;
    EXPECT_TRUE(v.is_empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
    EXPECT_EQ(v.data(), nullptr);
    EXPECT_EQ(v.begin(), v.end());
  }

  TEST_LOG("Append / Insert / Remove");
  {
    ArenaVector<uint32_t> v;
    EXPECT_OK(v.insert(&allocator, 0, 2));
    EXPECT_OK(v.insert(&allocator, 0, 0));
    EXPECT_OK(v.insert(&allocator, 1, 1));
    EXPECT_OK(v.append(&allocator, 3));

    EXPECT_EQ(v.size(), 4u);
    for (uint32_t i = 0; i < 4; i++) {
      EXPECT_EQ(v[i], i);
    }

    v.remove_at(1);
    EXPECT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0], 0u);
    EXPECT_EQ(v[1], 2u);
    EXPECT_EQ(v[2], 3u);

    EXPECT_EQ(v.pop(), 3u);
    v.remove_at(1);
    EXPECT_EQ(v.size(), 1u);
    EXPECT_EQ(v.first(), 0u);
    EXPECT_EQ(v.last(), 0u);
  }

  TEST_LOG("Growing with other allocations in between");
  {
    constexpr size_t kCount = 10000;
    ArenaVector<LargeItem> a;
    ArenaVector<uint8_t> b;

    for (size_t i = 0; i < kCount; i++) {
      LargeItem item {};
      item.values[0] = i;
      item.values[11] = ~uint64_t(i);
      EXPECT_OK(a.append(&allocator, item));
      EXPECT_OK(b.append(&allocator, uint8_t(i & 0xFFu)));
    }

    EXPECT_EQ(a.size(), kCount);
    EXPECT_EQ(b.size(), kCount);

    for (size_t i = 0; i < kCount; i++) {
      EXPECT_EQ(a[i].values[0], i);
      EXPECT_EQ(a[i].values[11], ~uint64_t(i));
      EXPECT_EQ(b[i], uint8_t(i & 0xFFu));
    }
  }

  TEST_LOG("Growing in place if it was the last allocation");
  {
    ArenaAllocator local_allocator(4096);
    ArenaVector<uint32_t> v;

    EXPECT_OK(v.append(&local_allocator, 42));
    const uint32_t* data = v.data();

    EXPECT_OK(v.reserve(&local_allocator, 100));
    EXPECT_EQ(v.data(), data);
    EXPECT_EQ(v.capacity(), 100u);

    // The memory between must be owned by the vector.
    uint32_t* other = local_allocator.alloc_t<uint32_t>();
    EXPECT_NE(other, nullptr);
    EXPECT_GE(other, data + 100);

    EXPECT_OK(v.reserve(&local_allocator, 101));
    EXPECT_NE(v.data(), data);
    EXPECT_EQ(v[0], 42u);
  }

  TEST_LOG("Items that are part of the vector");
  {
    ArenaVector<uint32_t> v;
    for (uint32_t i = 0; i < 1000; i++) {
      EXPECT_OK(v.append(&allocator, i == 0 ? 7u : v[0]));
    }
    v[999] = 9;
    EXPECT_OK(v.insert(&allocator, 0, v[999]));
    EXPECT_EQ(v[0], 9u);
    EXPECT_EQ(v[1], 7u);
    EXPECT_EQ(v.last(), 9u);
  }

  TEST_LOG("Resize / Truncate / Clear / Swap");
  {
    ArenaVector<uint32_t> a;
    EXPECT_OK(a.resize(&allocator, 5, 1));
    EXPECT_OK(a.resize(&allocator, 8, 2));
    EXPECT_EQ(a[4], 1u);
    EXPECT_EQ(a[5], 2u);
    EXPECT_EQ(a[7], 2u);

    a.truncate(100);
    EXPECT_EQ(a.size(), 8u);
    a.truncate(6);
    EXPECT_EQ(a.size(), 6u);

    ArenaVector<uint32_t> b;
    EXPECT_OK(b.append_data(&allocator, a.data(), a.size()));
    EXPECT_OK(b.append_data(&allocator, nullptr, 0));
    EXPECT_TRUE(b.as_span() == a.as_span());

    size_t capacity = a.capacity();
    a.clear();
    EXPECT_TRUE(a.is_empty());
    EXPECT_EQ(a.capacity(), capacity);

    a.swap(b);
    EXPECT_EQ(a.size(), 6u);
    EXPECT_TRUE(b.is_empty());

    ArenaVector<uint32_t> c(Internal::move(a));
    EXPECT_EQ(c.size(), 6u);
    EXPECT_EQ(a.data(), nullptr);
  }

  TEST_LOG("Large allocations of small items don't break the ones after them");
  {
    for (size_t n = 2000; n < 2008; n++) {
      ArenaAllocator small_allocator(1024);
      ArenaVector<uint32_t> small_items;
      ArenaVector<double> large_items;

      EXPECT_OK(small_items.resize(&small_allocator, n, 0u));
      EXPECT_OK(large_items.resize(&small_allocator, 8, 0.0));
      EXPECT_LE(small_allocator.ptr(), small_allocator.end());
    }
  }

  TEST_LOG("Sizes that overflow are reported, and don't change the vector");
  {
    ArenaVector<LargeItem> v;
    EXPECT_OK(v.append(&allocator, LargeItem{}));
    EXPECT_EQ(v.reserve(&allocator, SIZE_MAX), BL_ERROR_OUT_OF_MEMORY);
    EXPECT_EQ(v.reserve(&allocator, SIZE_MAX / sizeof(LargeItem) + 1u), BL_ERROR_OUT_OF_MEMORY);
    EXPECT_EQ(v.size(), 1u);
  }
}

} // {bl::Tests}

#endif // BL_TEST
