// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#pragma once

#ifndef __SIMDLIB__
#define __SIMDLIB__ 1
#endif

#include <stdbool.h>
#include <Ne/Drivers/DDS.h>

#include <emmintrin.h>
#include <immintrin.h>

#if !defined(__SSE2__)
#error "Config+SIMD.c: SSE2 is required."
#endif

/// @brief Prevents GCC from turning our own loops back into calls to memcpy/memset.
/// @note Clang has no 'optimize' attribute; rely on -fno-builtin there.
#if defined(__GNUC__) && !defined(__clang__)
#define SIMD_NO_BUILTIN ATTRIBUTE(optimize("no-tree-loop-distribute-patterns"))
#else
#define SIMD_NO_BUILTIN
#endif

/// @brief Compiles the annotated function with AVX enabled, regardless of -march.
#define SIMD_AVX ATTRIBUTE(target("avx"))

/// @brief Copies n bytes from src to dst. Regions must not overlap.
/// @param dst destination buffer.
/// @param src source buffer.
/// @param n number of bytes to copy.
/// @return dst.
DDK_EXTERN void* memcpy(void* dst, const void* src, size_t n);

/// @brief Fills n bytes of dst with the byte value c.
/// @param dst destination buffer.
/// @param c fill value, truncated to a byte.
/// @param n number of bytes to fill.
/// @return dst.
DDK_EXTERN void* memset(void* dst, int c, size_t n);

/// @brief Compares n bytes of a and b as unsigned bytes.
/// @param a first buffer.
/// @param b second buffer.
/// @param n number of bytes to compare.
/// @return < 0, 0 or > 0 when a is less than, equal to or greater than b.
DDK_EXTERN int memcmp(const void* a, const void* b, size_t n);

#ifdef __SIMDLIB_INTERNAL__

//////////////// @internal Internal uses only.

/// @brief memcpy implementation signature, used for runtime dispatch.
typedef void* (*simdlib_memcpy_fn)(void*, const void*, size_t);

/// @brief memset implementation signature, used for runtime dispatch.
typedef void* (*simdlib_memset_fn)(void*, int, size_t);

/// @brief Selected memcpy implementation (SSE2 or AVX); NULL until first call.
static inline simdlib_memcpy_fn kSimdMemcpy = NULL;

/// @brief Selected memset implementation (SSE2 or AVX); NULL until first call.
static inline simdlib_memset_fn kSimdMemset = NULL;

#endif

// EOF
