// This file is part of Blend2D project <https://blend2d.com>
//
// See blend2d.h or LICENSE.md for license and copyright information
// SPDX-License-Identifier: Zlib

#ifndef BLEND2D_CORE_API_IMPL_H_INCLUDED
#define BLEND2D_CORE_API_IMPL_H_INCLUDED

#include <blend2d/core/api.h>
#include <blend2d/core/object.h>
#include <blend2d/core/object_layer.h>

#include <atomic>

// Blend2D uses atomic operations extensively for reference counting and caching. Within the library, use the
// bl::Atomic helpers in <blend2d/threading/atomic_p.h> to keep the memory-ordering rules in one place.

#endif // BLEND2D_CORE_API_IMPL_H_INCLUDED
