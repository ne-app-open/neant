// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include <Ne/System/PAS.h>
#include <SystemKit/Syscall.h>

#include "BaseDll+Heap.h"

/// @param sz size of block.
/// @param flags flags of block.
IMPORT_C VoidPtr PasSbrk(SizeT sz, SInt32 flags)
{ 
    return BaseHeapCreate(sz, flags); 
}

/// @param zero_out shall we zero-out the whole block before it is freed?
IMPORT_C Void PasSbrkDestroy(VoidPtr ptr, SInt32 zero_out)
{
    BaseHeapDestroy(ptr, zero_out != 0, kBaseHeapWholeBlock);
}

//// EOF
