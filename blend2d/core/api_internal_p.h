// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_API_INTERNAL_P_H_INCLUDED
#define BLEND2D_CORE_API_INTERNAL_P_H_INCLUDED

#include <blend2d/axl/mem_alloc.h>
#include <blend2d/core/api.h>
#include <blend2d/core/api_impl.h>
#include <blend2d/core/object_layer.h>

// C Headers
// =========

// List the C headers Blend2D uses throughout the library, including those already included by <api.h>.
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// C++ Headers
// ===========

// Low-level helpers such as Math::is_finite() use the C++ standard-library math overloads from <cmath>.
#include <cmath>
#include <limits>
#include <type_traits>

// Platform Specific Headers
// =========================

#if defined(_WIN32)
  //! \cond NEVER
  #if !defined(WIN32_LEAN_AND_MEAN)
    #define WIN32_LEAN_AND_MEAN
  #endif
  #if !defined(NOMINMAX)
    #define NOMINMAX
  #endif
  //! \endcond

  #include <windows.h>   // Required to build Blend2D on Windows.
  #include <synchapi.h>  // Synchronization primitives.
#endif

// Blend2D uses MSVC intrinsics throughout the library.
#ifdef _MSC_VER
  #include <intrin.h>
#endif

//! \cond INTERNAL
//! \addtogroup bl_globals
//! \{

// Build - Target Architecture & Optimizations
// ===========================================

//! \cond INTERNAL
//! \addtogroup blend2d_internal
//! \{

#if defined(__wasm64__)
  #define BL_TARGET_ARCH_WASM 64
#elif defined(__wasm32__) || defined(__wasm__)
  #define BL_TARGET_ARCH_WASM 32
#else
  #define BL_TARGET_ARCH_WASM 0
#endif

#if defined(_M_X64) || defined(__amd64) || defined(__amd64__) || defined(__x86_64) || defined(__x86_64__)
  #define BL_TARGET_ARCH_X86 64
#elif defined(_M_IX86) || defined(__i386) || defined(__i386__)
  #define BL_TARGET_ARCH_X86 32
#else
  #define BL_TARGET_ARCH_X86 0
#endif

#if defined(_M_ARM64) || defined(__ARM64__) || defined(__aarch64__)
  #define BL_TARGET_ARCH_ARM 64
#elif defined(_M_ARM) || defined(_M_ARMT) || defined(__arm__) || defined(__thumb__) || defined(__thumb2__)
  #define BL_TARGET_ARCH_ARM 32
#else
  #define BL_TARGET_ARCH_ARM 0
#endif

#if defined(_MIPS_ARCH_MIPS64) || defined(__mips64)
  #define BL_TARGET_ARCH_MIPS 64
#elif defined(_MIPS_ARCH_MIPS32) || defined(_M_MRX000) || defined(__mips) || defined(__mips__)
  #define BL_TARGET_ARCH_MIPS 32
#else
  #define BL_TARGET_ARCH_MIPS 0
#endif

// Set to 1 when Blend2D assumes 64-bit atomics are lock-free. This includes 64-bit targets and 32-bit x86,
// where Blend2D relies on CMPXCHG8B. The macro is 0 on other 32-bit targets.
#if BL_TARGET_ARCH_BITS >= 64 || BL_TARGET_ARCH_X86 != 0
  #define BL_TARGET_HAS_ATOMIC_64B 1
#else
  #define BL_TARGET_HAS_ATOMIC_64B 0
#endif

#if !defined(BL_BUILD_NO_JIT)
  #if BL_TARGET_ARCH_X86 != 0
    #define BL_JIT_ARCH_X86
  #elif BL_TARGET_ARCH_ARM == 64
    #define BL_JIT_ARCH_A64
  #endif
#endif // !BL_BUILD_NO_JIT

// BL_BUILD_OPT_* enables compiled SIMD variants. BL_TARGET_OPT_* describes the instruction sets available when
// compiling the current source file. The JIT detects the host CPU's features at runtime and can restrict them
// with a feature mask.
#if BL_TARGET_ARCH_X86
  #if defined(BL_BUILD_OPT_AVX512_V2) && !defined(BL_BUILD_OPT_AVX512)
    #define BL_BUILD_OPT_AVX512
  #endif
  #if defined(BL_BUILD_OPT_AVX512) && !defined(BL_BUILD_OPT_AVX2)
    #define BL_BUILD_OPT_AVX2
  #endif
  #if defined(BL_BUILD_OPT_AVX2) && !defined(BL_BUILD_OPT_AVX)
    #define BL_BUILD_OPT_AVX
  #endif
  #if defined(BL_BUILD_OPT_AVX) && !defined(BL_BUILD_OPT_SSE4_2)
    #define BL_BUILD_OPT_SSE4_2
  #endif
  #if defined(BL_BUILD_OPT_SSE4_2) && !defined(BL_BUILD_OPT_SSE4_1)
    #define BL_BUILD_OPT_SSE4_1
  #endif
  #if defined(BL_BUILD_OPT_SSE4_1) && !defined(BL_BUILD_OPT_SSSE3)
    #define BL_BUILD_OPT_SSSE3
  #endif
  #if defined(BL_BUILD_OPT_SSSE3) && !defined(BL_BUILD_OPT_SSE3)
    #define BL_BUILD_OPT_SSE3
  #endif
  #if defined(BL_BUILD_OPT_SSE3) && !defined(BL_BUILD_OPT_SSE2)
    #define BL_BUILD_OPT_SSE2
  #endif

  #if !defined(BL_TARGET_OPT_AVX512_V2) && (defined(__AVX512BITALG__)  && defined(__AVX512IFMA__) && defined(__AVX512VBMI__) && defined(__AVX512VBMI2__) && defined(__AVX512VNNI__) && defined(__GFNI__))
    #define BL_TARGET_OPT_AVX512_V2
  #endif
  #if !defined(BL_TARGET_OPT_AVX512) && (defined(__AVX512F__)  && defined(__AVX512BW__) && defined(__AVX512DQ__) && defined(__AVX512CD__) && defined(__AVX512VL__))
    #define BL_TARGET_OPT_AVX512
  #endif
  #if !defined(BL_TARGET_OPT_AVX2) && (defined(BL_TARGET_OPT_AVX512) || defined(__AVX2__))
    #define BL_TARGET_OPT_AVX2
  #endif
  #if !defined(BL_TARGET_OPT_AVX) && (defined(BL_TARGET_OPT_AVX2) || defined(__AVX__))
    #define BL_TARGET_OPT_AVX
  #endif
  #if !defined(BL_TARGET_OPT_SSE4_2) && (defined(BL_TARGET_OPT_AVX) || defined(__SSE4_2__))
    #define BL_TARGET_OPT_SSE4_2
  #endif
  #if !defined(BL_TARGET_OPT_SSE4_1) && (defined(BL_TARGET_OPT_SSE4_2) || defined(__SSE4_1__))
    #define BL_TARGET_OPT_SSE4_1
  #endif
  #if !defined(BL_TARGET_OPT_SSSE3) && (defined(BL_TARGET_OPT_SSE4_1) || defined(__SSSE3__))
    #define BL_TARGET_OPT_SSSE3
  #endif
  #if !defined(BL_TARGET_OPT_SSE3) && (defined(BL_TARGET_OPT_SSSE3) || defined(__SSE3__))
    #define BL_TARGET_OPT_SSE3
  #endif
  #if !defined(BL_TARGET_OPT_SSE2) && (defined(BL_TARGET_OPT_SSE3) || (BL_TARGET_ARCH_X86 == 64 || defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)))
    #define BL_TARGET_OPT_SSE2
  #endif
  #if defined(BL_TARGET_OPT_SSE2) || (BL_TARGET_ARCH_X86 == 64 || defined(__SSE__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1))
    #define BL_TARGET_OPT_SSE
  #endif

  #if !defined(BL_TARGET_OPT_BMI2) && defined(__BMI2__)
    #define BL_TARGET_OPT_BMI2
  #endif

  #if !defined(BL_TARGET_OPT_POPCNT) && (defined(__POPCNT__) || defined(BL_TARGET_OPT_SSE4_2))
    #define BL_TARGET_OPT_POPCNT
  #endif
#endif

#if BL_TARGET_ARCH_ARM && (BL_TARGET_ARCH_ARM == 64 || defined(__ARM_NEON__))
  #ifndef BL_TARGET_OPT_ASIMD
    #define BL_TARGET_OPT_ASIMD
  #endif // BL_TARGET_OPT_ASIMD
  #ifndef BL_BUILD_OPT_ASIMD
    #define BL_BUILD_OPT_ASIMD
  #endif // BL_BUILD_OPT_ASIMD
#endif

//! \}
//! \endcond

// C++ Compiler Support
// ====================

// In MSVC builds, these pragmas turn precise floating-point semantics off for selected math helpers and restore
// the previous settings afterward. Blend2D keeps its normal floating-point settings elsewhere.
//
// Helpers using these pragmas call the global C math functions directly, such as ::floor(), so MSVC can optimize
// the calls under the local settings.
#if defined(_MSC_VER) && !defined(__clang__)
  #define BL_PRAGMA_FAST_MATH_PUSH __pragma(float_control(precise, off, push))
  #define BL_PRAGMA_FAST_MATH_POP __pragma(float_control(pop))
#else
  #define BL_PRAGMA_FAST_MATH_PUSH
  #define BL_PRAGMA_FAST_MATH_POP
#endif

#if defined(__clang__) || defined(__has_attribute__)
  #define BL_CC_HAS_ATTRIBUTE(x) __has_attribute(x)
#else
  #define BL_CC_HAS_ATTRIBUTE(x) 0
#endif

//! \def BL_HIDDEN
//!
//! Applies hidden symbol visibility when supported. Use it for internal functions shared by several source
//! files that should stay outside the exported API.
#if defined(__GNUC__) && !defined(__MINGW32__)
  #define BL_HIDDEN __attribute__((__visibility__("hidden")))
#else
  #define BL_HIDDEN
#endif

//! \def BL_OPTIMIZE
//!
//! Requests `-O3` for the decorated function in non-debug builds when the compiler supports the optimization
//! attribute. Use it for functions that benefit from more aggressive optimization than the build normally applies.
#if !defined(BL_BUILD_DEBUG) && (BL_CC_HAS_ATTRIBUTE(__optimize__) || (!defined(__clang__) && defined(__GNUC__)))
  #define BL_OPTIMIZE __attribute__((__optimize__("O3")))
#else
  #define BL_OPTIMIZE
#endif

//! \def BL_NOINLINE
//!
//! Prevents the compiler from inlining a function when supported. Blend2D uses it for infrequently called
//! functions such as buffer reallocation helpers.
#if defined(__GNUC__)
  #define BL_NOINLINE __attribute__((__noinline__))
#elif defined(_MSC_VER)
  #define BL_NOINLINE __declspec(noinline)
#else
  #define BL_NOINLINE
#endif

//! \def BL_FLATTEN
//!
//! Either `__attribute__((flatten))` or nothing, if not supported.
#if defined(__GNUC__)
  #define BL_FLATTEN __attribute__((__flatten__))
#else
  #define BL_FLATTEN
#endif

//! \def BL_STDCALL
//!
//! Selects the `stdcall` calling convention where supported. Blend2D uses it for Windows API callbacks,
//! where it affects the calling convention on 32-bit x86.
#if defined(__GNUC__) && defined(__i386__) && !defined(__x86_64__)
  #define BL_STDCALL __attribute__((__stdcall__))
#elif defined(_MSC_VER)
  #define BL_STDCALL __stdcall
#else
  #define BL_STDCALL
#endif

//! \def BL_OPTIMIZED_CALL
//!
//! Empty placeholder for an internal calling-convention decorator.
#define BL_OPTIMIZED_CALL

//! \def BL_UNALIGNED_TYPE(TYPE, ALIGNMENT)
//!
//! Requests `ALIGNMENT` for `TYPE` using a compiler-specific type attribute. C++ `alignas` can only preserve
//! or increase a type's natural alignment. Blend2D uses this macro to declare SIMD types for unaligned memory
//! accesses. On GNU-compatible compilers it also applies the `may_alias` attribute.
#if defined(__GNUC__)
  #define BL_UNALIGNED_TYPE(TYPE, ALIGNMENT) __attribute__((__aligned__(ALIGNMENT))) __attribute__((__may_alias__)) TYPE
#elif defined(_MSC_VER)
  #define BL_UNALIGNED_TYPE(TYPE, ALIGNMENT) __declspec(align(ALIGNMENT)) TYPE
#else
  #define BL_UNALIGNED_TYPE(TYPE, ALIGNMENT) TYPE
#endif

//! \def BL_MAY_ALIAS
//!
//! Expands to `__attribute__((__may_alias__))` if supported.
#if defined(__GNUC__)
  #define BL_MAY_ALIAS __attribute__((__may_alias__))
#else
  #define BL_MAY_ALIAS
#endif

//! \def BL_NOUNROLL
//!
//! Applies Clang's `nounroll` pragma to the following loop.
#if defined(__clang__)
  #define BL_NOUNROLL _Pragma("nounroll")
#elif defined(__GNUC__) && (__GNUC__ >= 8)
  // GCC can emit "ignoring loop annotation" for #pragma GCC unroll 1 on some loops. Keep this macro empty
  // on GCC so callers can use it without introducing those warnings.
  #define BL_NOUNROLL
#else
  #define BL_NOUNROLL
#endif

//! \def BL_RUNTIME_INITIALIZER
//!
//! Gives the Blend2D runtime initializer an early initialization priority on supported compilers. This lets
//! the runtime initialize before ordinary static Blend2D objects in a statically linked application.
#if defined(__clang__) || (defined(__GNUC__) && !defined(__APPLE__))
  #define BL_RUNTIME_INITIALIZER __attribute__((init_priority(102)))
#else
  #define BL_RUNTIME_INITIALIZER
#endif

#if defined(BL_BUILD_DEBUG) && !defined(__OPTIMIZE__)
  #define BL_INLINE_IF_NOT_DEBUG
#else
  #define BL_INLINE_IF_NOT_DEBUG BL_INLINE
#endif

//! \def BL_API_IMPL
//!
//! Gives a C API function or variable C linkage and applies the platform's `BL_API` visibility annotations.
#define BL_API_IMPL extern "C" BL_API

#define BL_USING_DETAIL(detail_namespace) \
  using namespace bl; \
  using namespace detail_namespace

#define BL_STRINGIFY_WRAP(N) #N
#define BL_STRINGIFY(N) BL_STRINGIFY_WRAP(N)

// Internal C++ Macros
// ===================

//! \def BL_NONCOPYABLE
//!
//! Deletes a class's copy constructor and copy assignment operator.
#define BL_NONCOPYABLE(...)                                                   \
  __VA_ARGS__(const __VA_ARGS__& other) = delete;                             \
  __VA_ARGS__& operator=(const __VA_ARGS__& other) = delete;

//! \def BL_NOT_REACHED()
//!
//! Reports an assertion failure in debug builds. In release builds, tells the compiler that control flow
//! cannot reach this point.
#ifdef BL_BUILD_DEBUG
  #define BL_NOT_REACHED() bl_runtime_assertion_failure(__FILE__, __LINE__, "BL_NOT_REACHED()")
#elif defined(__GNUC__)
  #define BL_NOT_REACHED() __builtin_unreachable()
#else
  #define BL_NOT_REACHED() BL_ASSUME(0)
#endif

#if defined(_MSC_VER)
  #define BL_RESTRICT __restrict
#elif defined(__GNUC__)
  #define BL_RESTRICT __restrict__
#else
  #define BL_RESTRICT
#endif

#define BL_ARRAY_SIZE(X) uint32_t(sizeof(X) / sizeof(X[0]))
#define BL_OFFSET_OF(STRUCT, MEMBER) ((int)(offsetof(STRUCT, MEMBER)))

#define BL_PROPAGATE_(exp, cleanup)                                           \
  do {                                                                        \
    BLResult _result_to_propagate = (exp);                                    \
    if (BL_UNLIKELY(_result_to_propagate != BL_SUCCESS)) {                    \
      cleanup                                                                 \
      return _result_to_propagate;                                            \
    }                                                                         \
  } while (0)

//! Evaluates the expression once. Continues execution on `BL_RESULT_NOTHING` and returns any other result,
//! including `BL_SUCCESS`, from the enclosing function.
#define BL_PROPAGATE_IF_NOT_NOTHING(...)                                      \
  do {                                                                        \
    BLResult result_to_propagate = (__VA_ARGS__);                             \
    if (result_to_propagate != BL_RESULT_NOTHING) {                           \
      return result_to_propagate;                                             \
    }                                                                         \
  } while (0)

//! Defines class-specific `new` and `delete` operators using Blend2D's allocator and provides placement overloads.
#define BL_OVERRIDE_NEW_DELETE(TYPE)                                             \
  BL_INLINE void* operator new(size_t n) noexcept { return axl::mem_alloc(n); }  \
  BL_INLINE void  operator delete(void* p) noexcept { if (p) axl::mem_free(p); } \
                                                                                 \
  BL_INLINE void* operator new(size_t, const Internal::PlacementNew& p) noexcept { return p.ptr; } \
  BL_INLINE void  operator delete(void*, void*) noexcept {}

//! \def BL_DEFINE_ENUM_FLAGS(T)
//!
//! Defines operations for enumeration flags.
#ifdef _DOXYGEN
  #define BL_DEFINE_ENUM_FLAGS(T)
#else
  #define BL_DEFINE_ENUM_FLAGS(T)                                             \
    static BL_INLINE_CONSTEXPR T operator~(T a) noexcept {                    \
      return T(~std::underlying_type_t<T>(a));                                \
    }                                                                         \
                                                                              \
    static BL_INLINE_CONSTEXPR T operator|(T a, T b) noexcept {               \
      return T(std::underlying_type_t<T>(a) | std::underlying_type_t<T>(b));  \
    }                                                                         \
    static BL_INLINE_CONSTEXPR T operator&(T a, T b) noexcept {               \
      return T(std::underlying_type_t<T>(a) & std::underlying_type_t<T>(b));  \
    }                                                                         \
    static BL_INLINE_CONSTEXPR T operator^(T a, T b) noexcept {               \
      return T(std::underlying_type_t<T>(a) ^ std::underlying_type_t<T>(b));  \
    }                                                                         \
                                                                              \
    static BL_INLINE_CONSTEXPR T& operator|=(T& a, T b) noexcept {            \
      a = T(std::underlying_type_t<T>(a) | std::underlying_type_t<T>(b));     \
      return a;                                                               \
    }                                                                         \
    static BL_INLINE_CONSTEXPR T& operator&=(T& a, T b) noexcept {            \
      a = T(std::underlying_type_t<T>(a) & std::underlying_type_t<T>(b));     \
      return a;                                                               \
    }                                                                         \
    static BL_INLINE_CONSTEXPR T& operator^=(T& a, T b) noexcept {            \
      a = T(std::underlying_type_t<T>(a) ^ std::underlying_type_t<T>(b));     \
      return a;                                                               \
    }
#endif

// Internal Macros
// ===============

#define BL_RETURN_ERROR_IF_NULL(ptr)                \
  do {                                              \
    if (BL_UNLIKELY(!(ptr))) {                      \
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY); \
    }                                               \
  } while (0)

#define BL_RETURN_ERROR_IF_NULL_(ptr, ...)          \
  do {                                              \
    if (BL_UNLIKELY(!(ptr))) {                      \
      __VA_ARGS__                                   \
      return bl_make_error(BL_ERROR_OUT_OF_MEMORY); \
    }                                               \
  } while (0)

// Internal Constants
// ==================

// Target CPU Properties Known at Compile Time
// -------------------------------------------

//! Assumed CPU cache-line size, in bytes. Blend2D uses it for alignment and padding, such as for shared
//! synchronization state.
static constexpr uint32_t BL_CACHE_LINE_SIZE = 64;

// Blend2D Limits and System Allocator Properties
// ----------------------------------------------

//! Host memory allocator overhead (estimated).
static constexpr uint32_t BL_ALLOC_OVERHEAD = uint32_t(sizeof(void*)) * 4u;
//! Conservative lower bound for host memory allocator alignment, in bytes.
static constexpr uint32_t BL_ALLOC_ALIGNMENT = 8u;

//! Fixed number of bytes added when expanding a container's requested allocation size. This allows an empty
//! container to grow and reduces early reallocations in small containers. The expansion caps the final size at
//! the maximum implementation size.
static constexpr uint32_t BL_ALLOC_GROWTH_ADDEND = 64;

//! Requested allocation size where the proportional growth term drops to 50% (128 KiB).
static constexpr uint32_t BL_ALLOC_GROWTH_LIMIT_50 = 1u << 17;
//! Requested allocation size where the proportional growth term drops to 25% (4 MiB).
static constexpr uint32_t BL_ALLOC_GROWTH_LIMIT_25 = 1u << 22;

// Alloc Hints Used by Blend2D Containers
// --------------------------------------

//! Minimum number of points at which Blend2D checks the matrix type to select a specialized transform.
static constexpr uint32_t BL_MATRIX_TYPE_MINIMUM_SIZE = 16u;

//! Maximum number of faces Blend2D accepts in a single font collection.
static constexpr uint32_t BL_FONT_DATA_MAX_FACE_COUNT = 256u;

//! Internal result indicating that an attempted \ref BLPixelConverter setup did not apply. Both generic and
//! optimized initializers use it to let the caller try another conversion path.
//!
//! \note Handle this result internally before returning a result to the application.
static constexpr BLResult BL_RESULT_NOTHING = BLResult(0xFFFFFFFFu);

// Internal C++ Structs
// ====================

template<typename T>
struct BLResultOr {
  BLResult _result;
  T _value;

  BL_INLINE_NODEBUG BLResultOr(BLResult result) noexcept
    : _result(result) {}

  BL_INLINE_NODEBUG BLResultOr(BLResult result, T value) noexcept
    : _result(result),
      _value(value) {}

  BL_INLINE_NODEBUG BLResultOr(T value) noexcept
    : _result(BL_SUCCESS),
      _value(value) {}

  BL_INLINE_NODEBUG bool ok() const noexcept { return _result == BL_SUCCESS; }
  BL_INLINE_NODEBUG BLResult result() const noexcept { return _result; }

  BL_INLINE_NODEBUG T& value() noexcept { return _value; }
  BL_INLINE_NODEBUG const T& value() const noexcept { return _value; }

  BL_INLINE_NODEBUG T& operator()() noexcept { return _value; }
  BL_INLINE_NODEBUG const T& operator()() const noexcept { return _value; }
};

// Internal C++ Functions
// ======================

template<typename T>
static BL_INLINE_CONSTEXPR bool bl_test_flag(const T& x, const T& y) noexcept {
  return (std::underlying_type_t<T>(x) & std::underlying_type_t<T>(y)) != std::underlying_type_t<T>(0);
}

static BL_INLINE_NODEBUG BLResult bl_combine_result(BLResult r1, BLResult r2) noexcept {
  return BLResult(static_cast<uint32_t>(r1) | static_cast<uint32_t>(r2));
}

// Miscellaneous Internals
// =======================

static BL_INLINE_NODEBUG void bl_prefetch_w(const void* p) { (void)p; }

namespace bl::axl {

BL_INLINE_NODEBUG void* operator_new(size_t n) noexcept { return axl::mem_alloc(n); }
BL_INLINE_NODEBUG void operator_delete(void* p) noexcept { if (p) axl::mem_free(p); }

} // {bl::axl}

//! \}
//! \endcond

#endif // BLEND2D_CORE_API_INTERNAL_P_H_INCLUDED
