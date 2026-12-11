// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include <Ne/System/CAS.h>

#include "BaseDll+Heap.h"

/// @param sz size of block.
/// @param flags flags of block.
IMPORT_C VoidPtr CasAllocateHeap(SizeT sz, SInt32 flags) 
{ 
    return BaseHeapCreate(sz, flags); 
}

/// @brief Allocate heap block with additional parameter.
/// @param init byte value every byte of the block is set to.
IMPORT_C VoidPtr CasAllocateHeapII(SizeT sz, SInt32 flags, SInt32 init) 
{
    if (!sz) ++sz;
    VoidPtr ptr = BaseHeapCreate(sz, flags);
    
    if (ptr) MmFillMemory(ptr, sz, (UInt8)init);

    return ptr;
}

/// @brief Destroy heap block.
/// @param zero_out shall we zero-out the whole block before it is freed?
IMPORT_C Void CasDestroyHeap(_InOut VoidPtr ptr, SInt32 zero_out) 
{
    BaseHeapDestroy(ptr, zero_out != 0, kBaseHeapWholeBlock);
}

/// @param zero_out shall we zero-out the block before it is freed?
/// @param zero_out_len bytes to zero-out from the start; clamped to the block size.
IMPORT_C Void CasDestroyHeapII(_InOut VoidPtr ptr, SInt32 zero_out, SizeT zero_out_len) 
{
    BaseHeapDestroy(ptr, zero_out != 0, zero_out_len);
}

// END
