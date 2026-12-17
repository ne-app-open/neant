// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#pragma once

#include <Ne/System/Detail/Config.h>

/// @brief Sized heap blocks shared by CAS and PAS.
/// @note libSystem has no way to query a heap block's size, so each block carries a
///       hidden header holding its size. Destroy can then honor zero_out without the
///       caller passing a length. Pointers returned here must be released through
///       BaseHeapDestroy (via CasDestroyHeap*, PasSbrkDestroy), never MmDestroyHeap.

/// @brief Pass as zero_len to clear the whole block.
inline constexpr SizeT kBaseHeapWholeBlock = static_cast<SizeT>(-1);

/// @brief Allocates @p sz usable bytes (at least one) preceded by a size header.
/// @return the usable region, or nullptr on failure or size overflow.
VoidPtr BaseHeapCreate(SizeT sz, SInt32 flags);

/// @brief Releases a block from BaseHeapCreate.
/// @param zero_len bytes to clear before release when @p zero_out is set; clamped to
///        the block size.
Void BaseHeapDestroy(VoidPtr ptr, Bool zero_out, SizeT zero_len);

// END
