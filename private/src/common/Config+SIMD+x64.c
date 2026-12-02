// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

/// @file Config+SIMD+x64.c
/// @brief SIMD memcpy, memset and memcmp, exported with C linkage.
/// @note SSE2 is the required baseline. An AVX path is selected at runtime when
///       the CPU supports it and the OS has enabled YMM state (OSXSAVE + XCR0).
/// @note Define NE_SIMD_NO_AVX to force the SSE2 path only.
/// @note This file was designed to compile with Ant as well.

#include "SIMD+x64.h"

#ifdef __x86_64__

#ifndef NE_HALF_PTR_SZ_X2
#define NE_HALF_PTR_SZ_X2 (sizeof(__UINTPTR_TYPE__) * 4)
#endif

#ifndef NE_HALF_PTR_SZ
#define NE_HALF_PTR_SZ (sizeof(__UINTPTR_TYPE__) * 2)
#endif

/***********************************************************************************/
/// Scalar tails.
/***********************************************************************************/

/// @brief Byte-by-byte copy, used for heads and tails smaller than a vector.
/// @param d destination pointer.
/// @param s source pointer.
/// @param n number of bytes to copy.
SIMD_NO_BUILTIN static inline void sapi_copy_tail(uint8_t* d, const uint8_t* s, size_t n) {
  if (!d) return;
  if (!s) return;
  if (!n) return;
  
  while (n--) *d++ = *s++;
}

/// @brief Byte-by-byte fill, used for heads and tails smaller than a vector.
/// @param d destination pointer.
/// @param c fill byte.
/// @param n number of bytes to fill.
SIMD_NO_BUILTIN static inline void sapi_set_tail(uint8_t* d, const uint8_t c, size_t n) {
  if (!d) return;
  if (!n) return;
  
  while (n--) *d++ = c;
}

/// @brief Byte-by-byte compare, used for tails smaller than a vector.
/// @param a first buffer.
/// @param b second buffer.
/// @param n number of bytes to compare.
/// @return difference of the first mismatching bytes, or 0 if equal.
static inline int sapi_cmp_tail(const uint8_t* a, const uint8_t* b, size_t n) {
  if (!n) return 0;
  if (!a) return 0;
  if (!b) return 0;
  if (a == b) return 0;

  for (size_t i = 0; i < n; ++i) {
    if (a[i] != b[i]) return (int) a[i] - (int) b[i];
  }

  return 0;
}

/***********************************************************************************/
/// SSE2 implementations (16 bytes per step).
/***********************************************************************************/

/// @brief SSE2 memcpy: aligns dst to 16 bytes, then copies 64 bytes per iteration.
/// @param dst destination buffer.
/// @param src source buffer (any alignment).
/// @param n number of bytes to copy.
/// @return dst.
SIMD_NO_BUILTIN static void* sapi_memcpy_sse2(void* dst, 
  const void* src, size_t n) {
  if (!dst || !src) return dst;
  if (dst == src) return dst;
  if (!n) return dst;
  
  uint8_t*       d = (uint8_t*) dst;
  const uint8_t* s = (const uint8_t*) src;

  if (n < ((NE_HALF_PTR_SZ))) {
    sapi_copy_tail(d, s, n);

    return dst;
  }

  /// Align destination to 16 bytes.
  size_t head = (NE_HALF_PTR_SZ - ((uintptr_t) d & 15)) & 15;

  sapi_copy_tail(d, s, head);

  d += head;
  s += head;
  n -= head;

  while (n >= (NE_HALF_PTR_SZ_X2 * 2)) {
    __m128i x0 = _mm_loadu_si128((const __m128i*) (s + 0));
    __m128i x1 = _mm_loadu_si128((const __m128i*) (s + NE_HALF_PTR_SZ));
    __m128i x2 = _mm_loadu_si128((const __m128i*) (s + NE_HALF_PTR_SZ_X2));
    __m128i x3 = _mm_loadu_si128((const __m128i*) (s + 48));

    _mm_store_si128((__m128i*) (d + 0), x0);
    _mm_store_si128((__m128i*) (d + NE_HALF_PTR_SZ), x1);
    _mm_store_si128((__m128i*) (d + NE_HALF_PTR_SZ_X2), x2);
    _mm_store_si128((__m128i*) (d + 48), x3);

    d += 64;
    s += 64;
    n -= 64;
  }

  while (n >= NE_HALF_PTR_SZ) {
    _mm_store_si128((__m128i*) d, _mm_loadu_si128((const __m128i*) s));

    d += 16;
    s += 16;
    n -= 16;
  }

  sapi_copy_tail(d, s, n);

  return dst;
}

/// @brief SSE2 memset: aligns dst to 16 bytes, then fills 64 bytes per iteration.
/// @param dst destination buffer.
/// @param c fill value, truncated to a byte.
/// @param n number of bytes to fill.
/// @return dst.
SIMD_NO_BUILTIN static void* sapi_memset_sse2(void* dst, int c, size_t n) {
  uint8_t* d = (uint8_t*) dst;
  uint8_t  v = (uint8_t) c;

  if (n < NE_HALF_PTR_SZ) {
    sapi_set_tail(d, v, n);

    return dst;
  }

  /// Align destination to 16 bytes.
  size_t head = (NE_HALF_PTR_SZ - ((uintptr_t) d & 15)) & 15;

  sapi_set_tail(d, v, head);

  d += head;
  n -= head;

  __m128i x = _mm_set1_epi8((char) v);

  while (n >= 64) {
    _mm_store_si128((__m128i*) (d + 0), x);
    _mm_store_si128((__m128i*) (d + NE_HALF_PTR_SZ), x);
    _mm_store_si128((__m128i*) (d + NE_HALF_PTR_SZ_X2), x);
    _mm_store_si128((__m128i*) (d + 48), x);

    d += 64;
    n -= 64;
  }

  while (n >= NE_HALF_PTR_SZ) {
    _mm_store_si128((__m128i*) d, x);

    d += 16;
    n -= 16;
  }

  sapi_set_tail(d, v, n);

  return dst;
}

/// @brief SSE2 memcmp: compares 16 bytes per iteration and locates the first
///        mismatch with a movemask + count-trailing-zeros.
/// @param pa first buffer.
/// @param pb second buffer.
/// @param n number of bytes to compare.
/// @return difference of the first mismatching bytes, or 0 if equal.
static int sapi_memcmp_sse2(const void* pa, const void* pb, size_t n) {
  const uint8_t* a = (const uint8_t*) pa;
  const uint8_t* b = (const uint8_t*) pb;

  while (n >= NE_HALF_PTR_SZ) {
    __m128i  xa = _mm_loadu_si128((const __m128i*) a);
    __m128i  xb = _mm_loadu_si128((const __m128i*) b);
    unsigned eq = (unsigned) _mm_movemask_epi8(_mm_cmpeq_epi8(xa, xb));

    if (eq != 0xFFFFu) {
      unsigned i = (unsigned) __builtin_ctz(~eq & 0xFFFFu);

      return (int) a[i] - (int) b[i];
    }

    a += NE_HALF_PTR_SZ;
    b += NE_HALF_PTR_SZ;
    n -= NE_HALF_PTR_SZ;
  }

  return sapi_cmp_tail(a, b, n);
}

/***********************************************************************************/
/// AVX implementations (32 bytes per step).
/// @note Plain AVX only has 256-bit float ops, so integer compares stay 128-bit
///       (VEX-encoded) for memcmp; copies and fills use full YMM width.
/***********************************************************************************/

#ifndef NE_SIMD_NO_AVX

/// @brief AVX memcpy: aligns dst to 32 bytes, then copies 128 bytes per iteration.
/// @param dst destination buffer.
/// @param src source buffer (any alignment).
/// @param n number of bytes to copy; below 32 bytes the SSE2 path is used.
/// @return dst.
SIMD_AVX SIMD_NO_BUILTIN static void* sapi_memcpy_avx(void* dst, const void* src, size_t n) {
  if (!dst || !src) return dst;
  if (dst == src) return dst;
  if (!n) return dst;
  
  uint8_t*       d = (uint8_t*) dst;
  const uint8_t* s = (const uint8_t*) src;

  if (n < NE_HALF_PTR_SZ_X2) return sapi_memcpy_sse2(dst, src, n);

  /// Align destination to 32 bytes.
  size_t head = (NE_HALF_PTR_SZ_X2 - ((uintptr_t) d & 31)) & 31;

  sapi_copy_tail(d, s, head);

  d += head;
  s += head;
  n -= head;

  while (n >= 128) {
    __m256i y0 = _mm256_loadu_si256((const __m256i*) (s + 0));
    __m256i y1 = _mm256_loadu_si256((const __m256i*) (s + NE_HALF_PTR_SZ_X2));
    __m256i y2 = _mm256_loadu_si256((const __m256i*) (s + 64));
    __m256i y3 = _mm256_loadu_si256((const __m256i*) (s + 96));

    _mm256_store_si256((__m256i*) (d + 0), y0);
    _mm256_store_si256((__m256i*) (d + NE_HALF_PTR_SZ_X2), y1);
    _mm256_store_si256((__m256i*) (d + 64), y2);
    _mm256_store_si256((__m256i*) (d + 96), y3);

    d += 128;
    s += 128;
    n -= 128;
  }

  while (n >= NE_HALF_PTR_SZ_X2) {
    _mm256_store_si256((__m256i*) d, _mm256_loadu_si256((const __m256i*) s));

    d += 32;
    s += 32;
    n -= 32;
  }

  sapi_copy_tail(d, s, n);

  /// Avoid AVX->SSE transition penalties in the caller.
  _mm256_zeroupper();

  return dst;
}

/// @brief AVX memset: aligns dst to 32 bytes, then fills 128 bytes per iteration.
/// @param dst destination buffer.
/// @param c fill value, truncated to a byte.
/// @param n number of bytes to fill; below 32 bytes the SSE2 path is used.
/// @return dst.
SIMD_AVX SIMD_NO_BUILTIN static void* sapi_memset_avx(void* dst, int c, size_t n) {
  uint8_t* d = (uint8_t*) dst;
  uint8_t  v = (uint8_t) c;

  if (n < NE_HALF_PTR_SZ_X2) return sapi_memset_sse2(dst, c, n);

  /// Align destination to 32 bytes.
  size_t head = (NE_HALF_PTR_SZ_X2 - ((uintptr_t) d & 31)) & 31;

  sapi_set_tail(d, v, head);

  d += head;
  n -= head;

  __m256i y = _mm256_set1_epi8((char) v);

  while (n >= 128) {
    _mm256_store_si256((__m256i*) (d + 0), y);
    _mm256_store_si256((__m256i*) (d + NE_HALF_PTR_SZ_X2), y);
    _mm256_store_si256((__m256i*) (d + 64), y);
    _mm256_store_si256((__m256i*) (d + 96), y);

    d += 128;
    n -= 128;
  }

  while (n >= NE_HALF_PTR_SZ_X2) {
    _mm256_store_si256((__m256i*) d, y);

    d += 32;
    n -= 32;
  }

  sapi_set_tail(d, v, n);

  /// Avoid AVX->SSE transition penalties in the caller.
  _mm256_zeroupper();

  return dst;
}

#endif  // NE_SIMD_NO_AVX

/***********************************************************************************/
/// Runtime dispatch.
/***********************************************************************************/

#ifndef NE_SIMD_NO_AVX

/// @brief Checks whether AVX can be used.
/// @note Requires CPUID.1:ECX.AVX, CPUID.1:ECX.OSXSAVE, and XCR0 bits 1 (SSE)
///       and 2 (YMM) set by the OS.
/// @return 1 when AVX is usable, 0 otherwise.
static int sapi_has_avx(void) {
  uint32_t eax, ebx, ecx, edx;

  __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1), "c"(0));

  const uint32_t kOsxsave = 1u << 27;
  const uint32_t kAvx     = 1u << 28;

  if ((ecx & (kOsxsave | kAvx)) != (kOsxsave | kAvx)) return 0;

  uint32_t xcr0_lo, xcr0_hi;

  __asm__ volatile("xgetbv" : "=a"(xcr0_lo), "=d"(xcr0_hi) : "c"(0));

  (void) xcr0_hi;

  /// XCR0 bit 1 = SSE state, bit 2 = AVX (YMM) state.
  return (xcr0_lo & 0x6u) == 0x6u;
}

#endif  // NE_SIMD_NO_AVX

/// @brief Selects the AVX or SSE2 implementations and stores them in
///        kSimdMemcpy and kSimdMemset.
/// @note Idempotent; safe to call more than once.
static void sapi_resolve(void) {
#ifndef NE_SIMD_NO_AVX
  if (sapi_has_avx()) {
    kSimdMemset = sapi_memset_avx;
    kSimdMemcpy = sapi_memcpy_avx;

    return;
  }

  kSimdMemset = NULL;
  kSimdMemcpy = NULL;
#else
  kSimdMemset = sapi_memset_sse2;
  kSimdMemcpy = sapi_memcpy_sse2;
#endif
}

/***********************************************************************************/
/// C exports.
/***********************************************************************************/

/// @brief Copies n bytes from src to dst. Regions must not overlap.
/// @param dst destination buffer.
/// @param src source buffer.
/// @param n number of bytes to copy.
/// @return dst.
/// @note Returns dst untouched when dst or src is NULL, n is 0, or dst == src.
DDK_EXTERN void* memcpy(void* dst, const void* src, size_t n) {
  if (!dst || !src) return dst;
  if (!n || dst == src) return dst;

  if (!kSimdMemcpy) sapi_resolve();

  return kSimdMemcpy(dst, src, n);
}

/// @brief Fills n bytes of dst with the byte value c.
/// @param dst destination buffer.
/// @param c fill value, truncated to a byte.
/// @param n number of bytes to fill.
/// @return dst.
/// @note Returns dst untouched when dst is NULL or n is 0.
DDK_EXTERN void* memset(void* dst, int c, size_t n) {
  if (!dst || !n) return dst;

  if (!kSimdMemset) sapi_resolve();

  return kSimdMemset(dst, c, n);
}

/// @brief Compares n bytes of a and b as unsigned bytes.
/// @param a first buffer.
/// @param b second buffer.
/// @param n number of bytes to compare.
/// @return < 0, 0 or > 0 when a is less than, equal to or greater than b.
/// @note Returns 0 when n is 0 or a == b. A NULL buffer compares less than a
///       non-NULL one.
DDK_EXTERN int memcmp(const void* a, const void* b, size_t n) {
  if (!n || a == b) return 0;
  if (!a) return -1;
  if (!b) return 1;

  return sapi_memcmp_sse2(a, b, n);
}

#endif

// EOF
