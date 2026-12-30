// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

// Include this private header first in Blend2D library sources. Unit-test sources get it through
// <blend2d/core/api_build_test_p.h>. Define build macros here or pass them on the compiler command line.

#ifndef BLEND2D_CORE_API_BUILD_P_H_INCLUDED
#define BLEND2D_CORE_API_BUILD_P_H_INCLUDED

// Build - Export
// ==============

//! \cond INTERNAL

//! Define `BL_BUILD_EXPORT` before including `api.h`, directly or indirectly. When building a shared library
//! on Windows, `BL_API` uses it to mark Blend2D's public functions and variables for DLL export.
#define BL_BUILD_EXPORT

//! \endcond

// Build - Configuration
// =====================

// #define BL_BUILD_NO_JIT
// -----------------------
//
// Disables the JIT pipeline generator. CMake does this automatically for unsupported target architectures.
// Set BLEND2D_NO_JIT=ON to disable the generator on a supported architecture.

//! \cond NEVER
// Fallback for build systems that have not disabled the JIT generator on an unsupported target architecture.
#if !(defined(BL_BUILD_NO_JIT)) && \
    !(defined(_M_X64)   || defined(__x86_64)  || defined(__x86_64__) || defined(__amd64__) || defined(__amd64) || \
      defined(_M_IX86)  || defined(__i386)    || defined(__i386__)   || \
      defined(_M_ARM64) || defined(__arm64)   || defined(__arm64__)  || defined(__aarch64__))
  #define BL_BUILD_NO_JIT
#endif
//! \endcond

// #define BL_BUILD_NO_TLS
// -----------------------
//
// Disables Blend2D's use of thread-local storage for targets where it is expensive or unavailable. For example,
// the unique ID generator then skips its per-thread cache. In CMake, set BLEND2D_NO_TLS=ON.

// #define BL_BUILD_NO_FUTEX
// -------------------------
//
// Disables native futex support and selects the portable synchronization implementation. In CMake, set
// BLEND2D_NO_FUTEX=ON. CI uses this option to exercise the portable path.

// #define BL_TRACE_OT_ALL          // Enable all available OpenType trace groups.
// #define BL_TRACE_OT_CFF          // Trace OpenType CFF and CFF2 ('CFF ', 'CFF2').
// #define BL_TRACE_OT_CORE         // Trace OpenType core     ('OS/2', 'head', 'maxp', 'post').
// #define BL_TRACE_OT_KERN         // Trace OpenType kerning  ('kern').
// #define BL_TRACE_OT_LAYOUT       // Trace OpenType layout   ('GDEF', 'GPOS', 'GSUB').
// #define BL_TRACE_OT_NAME         // Trace OpenType name     ('name').
//
// Enable these traces during development to inspect OpenType processing and diagnose errors.

// Build - Sanitizers
// ==================

#if defined(__SANITIZE_THREAD__)
extern "C" void __tsan_acquire(void *addr);
extern "C" void __tsan_release(void *addr);
#endif // __SANITIZE_THREAD__

// Build - Requirements
// ====================

//! \cond NEVER

// Suppress MSVC secure CRT deprecation warnings when compiling Blend2D. Set these macros before CRT declarations
// are pulled in by <blend2d/blend2d.h> or other headers.
#if defined(_MSC_VER)
  #if !defined(_CRT_SECURE_NO_DEPRECATE)
    #define _CRT_SECURE_NO_DEPRECATE
  #endif
  #if !defined(_CRT_SECURE_NO_WARNINGS)
    #define _CRT_SECURE_NO_WARNINGS
  #endif
#endif

#if defined(_WIN32)
  #if !defined(_WIN32_WINNT)
    #if !defined(BL_PLATFORM_UWP) && defined(WINAPI_FAMILY) && defined(__has_include)
      #if __has_include(<winapifamily.h>)
        #include <winapifamily.h>
        #if WINAPI_FAMILY == WINAPI_FAMILY_PC_APP
          #define BL_PLATFORM_UWP
        #endif
      #endif
    #endif

    #if defined(BL_PLATFORM_UWP)
      #define _WIN32_WINNT 0x0602 // Windows 8+ (CreateFile2, CreateFileMappingFromApp, ...)
    #else
      #define _WIN32_WINNT 0x0600 // Windows Vista+ (CONDITION_VARIABLE, ...)
    #endif
  #endif
#else
  // Always use 64-bit version of file-system APIs on POSIX platforms.
  #if defined(_FILE_OFFSET_BITS)
    #if _FILE_OFFSET_BITS != 64
      #warning "[blend2d] _FILE_OFFSET_BITS defined to unsupported value - correcting for building Blend2D source-code"
      #undef _FILE_OFFSET_BITS
      #define _FILE_OFFSET_BITS 64
    #endif
  #else
    #define _FILE_OFFSET_BITS 64
  #endif
#endif

// Enable GNU extensions in system headers on Linux for code such as filesystem and futex helpers.
#if defined(__linux__) && !defined(_GNU_SOURCE)
  #define _GNU_SOURCE
#endif

//! \endcond

// Build - Compiler Diagnostics
// ============================

//! \cond INTERNAL
//! \name Compiler Diagnostics
//! \{

// These macros wrap compiler-specific diagnostic pragmas to save and restore warning settings. Suppress selected
// warnings locally where the code deliberately triggers them, such as unused parameters in null implementations.
#if defined(__clang__)
  #define BL_DIAGNOSTIC_PUSH(...)              _Pragma("clang diagnostic push") __VA_ARGS__
  #define BL_DIAGNOSTIC_POP                    _Pragma("clang diagnostic pop")
  #define BL_DIAGNOSTIC_NO_UNUSED_PARAMETERS   _Pragma("clang diagnostic ignored \"-Wunused-parameter\"")
  #define BL_DIAGNOSTIC_NO_UNINIT_VAR_USED     _Pragma("clang diagnostic ignored \"-Wsometimes-uninitialized\"")
#elif defined(__GNUC__)
  #define BL_DIAGNOSTIC_PUSH(...)              _Pragma("GCC diagnostic push") __VA_ARGS__
  #define BL_DIAGNOSTIC_POP                    _Pragma("GCC diagnostic pop")
  #define BL_DIAGNOSTIC_NO_UNUSED_PARAMETERS   _Pragma("GCC diagnostic ignored \"-Wunused-parameter\"")
  #define BL_DIAGNOSTIC_NO_UNINIT_VAR_USED     _Pragma("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
#elif defined(_MSC_VER)
  #define BL_DIAGNOSTIC_PUSH(...)              __pragma(warning(push)) __VA_ARGS__
  #define BL_DIAGNOSTIC_POP                    __pragma(warning(pop))
  #define BL_DIAGNOSTIC_NO_UNUSED_PARAMETERS   __pragma(warning(disable: 4100))
  #define BL_DIAGNOSTIC_NO_UNINIT_VAR_USED     __pragma(warning(disable: 4701))
#endif

#if !defined(BL_DIAGNOSTIC_PUSH)
  #define BL_DIAGNOSTIC_PUSH(...)
  #define BL_DIAGNOSTIC_POP
  #define BL_DIAGNOSTIC_NO_UNUSED_PARAMETERS
  #define BL_DIAGNOSTIC_NO_UNINIT_VAR_USED
#endif

//! \}
//! \endcond

//! \cond NEVER

#if defined(__clang__)
  #pragma clang diagnostic warning "-Wattributes"
  #pragma clang diagnostic ignored "-Wunnamed-type-template-args"
  #pragma clang diagnostic ignored "-Wunused-function"
#elif defined(__GNUC__)
  #pragma GCC diagnostic warning "-Wattributes"
  #pragma GCC diagnostic ignored "-Wmaybe-uninitialized" // Unfortunately GCC emits lots of false positives.
  #pragma GCC diagnostic ignored "-Wunused-function"
  #if __GNUC__ <= 8
  #pragma GCC diagnostic ignored "-Wstrict-aliasing"     // Reports some cases that are perfectly fine.
  #endif
#elif defined(_MSC_VER)
  #pragma warning(disable: 4102) // Unreferenced label.
  #pragma warning(disable: 4127) // Conditional expression is constant.
  #pragma warning(disable: 4201) // Nameless struct/union.
  #pragma warning(disable: 4251) // Struct needs to have dll-interface.
  #pragma warning(disable: 4275) // Non dll-interface struct ... used.
  #pragma warning(disable: 4324) // Structure was padded due to alignment specifier.
  #pragma warning(disable: 4355) // This used in base member-init list.
  #pragma warning(disable: 4458) // declaration of 'X' hides class member.
  #pragma warning(disable: 4480) // Specifying underlying type for enum.
  #pragma warning(disable: 4505) // Unreferenced local function has been removed.
  #pragma warning(disable: 4582) // Constructor is not implicitly called.
  #pragma warning(disable: 4583) // Destructor is not implicitly called.
  #pragma warning(disable: 4714) // Function marked as __forceinline not inlined.
  #pragma warning(disable: 4800) // Forcing value to bool true or false.
#endif

//! \endcond

// Build - Include API
// ===================

#include <blend2d/core/api_build_compiler_check_p.h>
#include <blend2d/core/api.h>
#include <blend2d/core/api_impl.h>
#include <blend2d/core/api_internal_p.h>

#endif // BLEND2D_CORE_API_BUILD_P_H_INCLUDED
