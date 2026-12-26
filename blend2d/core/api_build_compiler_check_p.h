// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

// Prevent compilation of Blend2D by MSVC compilers that generate wrong code. This prevents users from ending up
// with broken binaries. Users who want to see can uncomment this section and run unit tests themselves.
#if defined(_MSC_FULL_VER) && defined(_MSC_BUILD)
  // MSVC 19.52.37029.0 to 19.52.37032.X (broken loop unrolling, breaks adler32, qoi, breaks everything ...)
  //  - https://developercommunity.microsoft.com/t/11187827
  //  - https://developercommunity.microsoft.com/t/11188466
  //  - https://developercommunity.microsoft.com/t/11188639
  //  - https://developercommunity.microsoft.com/t/11189683
  #if _MSC_FULL_VER >= 195237029 && _MSC_FULL_VER <= 195237032
    #error "[blend2d] This MSVC compiler is buggy and generates seriously broken Blend2D binaries."
  #endif
#endif
