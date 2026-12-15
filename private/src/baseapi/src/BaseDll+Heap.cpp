// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include "BaseDll+Heap.h"

/// @brief "NEHEAPSZ" in ASCII; marks a live block from BaseHeapCreate.
static constexpr UInt64 kBaseHeapMagic = 0x4E45484541505A53;
static constexpr UInt16 kHeapPadLen = 8;

/// @brief Stored right before the usable region. 16 bytes, so the region keeps the
///        16-byte alignment that MmCreateHeap returns.
struct BASE_HEAP_HEADER _FINAL
{
    SizeT  fSize{};
    UInt64 fMagic{};
    UInt8  fPad[kHeapPadLen] = {};
};

typedef BASE_HEAP_HEADER* PBASE_HEAP_HEADER;

static_assert(sizeof(BASE_HEAP_HEADER) == (16 + kHeapPadLen), "header must preserve 16-byte alignment");

static BASE_HEAP_HEADER* 
	BaseHeapHeaderOf(VoidPtr ptr)
{
    return reinterpret_cast<BASE_HEAP_HEADER*>(
		    static_cast<UInt8*>(ptr) - sizeof(BASE_HEAP_HEADER));
}

VoidPtr BaseHeapCreate(SizeT sz, SInt32 flags)
{
    if (!sz) ++sz;
    if (sz > static_cast<SizeT>(-1) - sizeof(BASE_HEAP_HEADER)) return nullptr;

    auto* header = static_cast<BASE_HEAP_HEADER*>(MmCreateHeap(sz + sizeof(BASE_HEAP_HEADER), flags));
    if (!header) return nullptr;

    header->fSize  = sz;
    header->fMagic = kBaseHeapMagic;

    return header + 1;
}

Void BaseHeapDestroy(VoidPtr ptr, Bool zero_out, SizeT zero_len)
{
    if (!ptr) return;

    BASE_HEAP_HEADER* header = BaseHeapHeaderOf(ptr);

    MUST_PASS(header->fMagic == kBaseHeapMagic);
    if (header->fMagic != kBaseHeapMagic) return;

    if (zero_out)
    {
        SizeT len = zero_len < header->fSize ? zero_len : header->fSize;
        MmFillMemory(ptr, len, 0);
    }

    header->fMagic = 0;
    MmDestroyHeap(header);
}

// EOF

