// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_API_BUILD_COMPILER_CHECK_P_H_INCLUDED
#define BLEND2D_CORE_API_BUILD_COMPILER_CHECK_P_H_INCLUDED

// Block MSVC toolsets known to miscompile Blend2D. To reproduce the issue, temporarily disable this check in
// a test build, rebuild with an affected toolset, and run the unit tests.
#if defined(_MSC_FULL_VER) && defined(_MSC_BUILD) && !defined(__clang__)
  // MSVC 19.52.37029 through 19.52.37032 can miscompile Adler-32 and QOI code during loop unrolling.
  //  - https://developercommunity.microsoft.com/t/11187827
  //  - https://developercommunity.microsoft.com/t/11188466
  //  - https://developercommunity.microsoft.com/t/11188639
  //  - https://developercommunity.microsoft.com/t/11189683
  #if _MSC_FULL_VER >= 195237029 && _MSC_FULL_VER <= 195237032
    #error "[blend2d] This MSVC toolset miscompiles Blend2D. Use a toolset outside 19.52.37029 through 19.52.37032."
  #endif
#endif

#endif // BLEND2D_CORE_API_BUILD_COMPILER_CHECK_P_H_INCLUDED
