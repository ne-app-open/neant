// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

/// @file SIMD+x64.test.cpp
/// @brief Checks the SIMD memcpy/memset/memcmp against byte-wise reference behavior.
/// @note Both the AVX-dispatching and the SSE2-only builds are exercised. Sizes and
///       offsets sweep across every head/body/tail split of the 16-, 32-, 64- and
///       128-byte loops.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#ifndef IMPORT_C
#define IMPORT_C extern "C"
#endif

IMPORT_C {
void* neant_avx_memcpy(void*, const void*, size_t);
void* neant_avx_memset(void*, int, size_t);
int   neant_avx_memcmp(const void*, const void*, size_t);

void* neant_sse2_memcpy(void*, const void*, size_t);
void* neant_sse2_memset(void*, int, size_t);
int   neant_sse2_memcmp(const void*, const void*, size_t);
}

namespace Tests {

constexpr size_t  kMaxSweepSize   = 300;
constexpr size_t  kMaxOffset      = 33;
constexpr size_t  kGuardSize      = 64;
constexpr size_t  kLargeSize      = (1u << 20) + 7;
constexpr uint8_t kGuardByte      = 0xCD;
constexpr uint8_t kFillByte       = 0xAB;
constexpr size_t  kCompareMaxSize = 130;

struct SimdApi {
	const char* name;
	void* (*copy)(void*, const void*, size_t);
	void* (*fill)(void*, int, size_t);
	int (*compare)(const void*, const void*, size_t);
};

const SimdApi kAvxApi{"AVX", neant_avx_memcpy, neant_avx_memset, neant_avx_memcmp};
const SimdApi kSse2Api{"SSE2", neant_sse2_memcpy, neant_sse2_memset, neant_sse2_memcmp};

uint8_t PatternByte(size_t i) { return static_cast<uint8_t>((i * 131u + 7u) & 0xFFu); }

/// @brief A buffer with guard regions on both sides to detect out-of-bounds writes.
class GuardedBuffer {
public:
	explicit GuardedBuffer(size_t size) : fStorage(size + 2 * kGuardSize, kGuardByte), fSize(size) {}

	uint8_t* Data() { return fStorage.data() + kGuardSize; }

	bool GuardsIntact() const {
		for (size_t i = 0; i < kGuardSize; ++i) {
			if (fStorage[i] != kGuardByte) return false;
			if (fStorage[kGuardSize + fSize + i] != kGuardByte) return false;
		}
		return true;
	}

private:
	std::vector<uint8_t> fStorage;
	size_t               fSize;
};

int Sign(int v) { return (v > 0) - (v < 0); }

class SimdTest : public ::testing::TestWithParam<SimdApi> {};

TEST_P(SimdTest, MemcpyMatchesReferenceForAllSizesAndAlignments) {
	const SimdApi& api = GetParam();

	for (size_t src_off = 0; src_off <= kMaxOffset; src_off += 3) {
		for (size_t dst_off = 0; dst_off <= kMaxOffset; dst_off += 5) {
			for (size_t n = 0; n <= kMaxSweepSize; ++n) {
				std::vector<uint8_t> src(n + src_off);
				for (size_t i = 0; i < src.size(); ++i) src[i] = PatternByte(i);

				GuardedBuffer dst(n + dst_off);
				uint8_t*      out = dst.Data() + dst_off;

				void* ret = api.copy(out, src.data() + src_off, n);

				ASSERT_EQ(ret, out) << "memcpy must return dst (n=" << n << ")";
				for (size_t i = 0; i < n; ++i) {
					ASSERT_EQ(out[i], src[src_off + i])
						<< "byte " << i << " differs, n=" << n << " src_off=" << src_off
						<< " dst_off=" << dst_off;
				}
				ASSERT_TRUE(dst.GuardsIntact())
					<< "memcpy wrote out of bounds, n=" << n << " dst_off=" << dst_off;
			}
		}
	}
}

TEST_P(SimdTest, MemcpyCopiesLargeBuffer) {
	const SimdApi& api = GetParam();

	std::vector<uint8_t> src(kLargeSize);
	for (size_t i = 0; i < src.size(); ++i) src[i] = PatternByte(i);

	GuardedBuffer dst(kLargeSize);
	api.copy(dst.Data(), src.data(), kLargeSize);

	EXPECT_EQ(0, std::memcmp(dst.Data(), src.data(), kLargeSize)) << "large copy is corrupted";
	EXPECT_TRUE(dst.GuardsIntact()) << "large copy wrote out of bounds";
}

TEST_P(SimdTest, MemcpyWithNullPointerReturnsDstWithoutWriting) {
	const SimdApi& api = GetParam();
	uint8_t        byte = kGuardByte;

	EXPECT_EQ(api.copy(&byte, nullptr, 1), &byte) << "null src must return dst";
	EXPECT_EQ(byte, kGuardByte) << "null src must not write";
	EXPECT_EQ(api.copy(nullptr, &byte, 1), nullptr) << "null dst must return dst";
}

TEST_P(SimdTest, MemsetMatchesReferenceForAllSizesAndAlignments) {
	const SimdApi& api = GetParam();

	for (size_t off = 0; off <= kMaxOffset; ++off) {
		for (size_t n = 0; n <= kMaxSweepSize; ++n) {
			GuardedBuffer buf(n + off);
			uint8_t*      out = buf.Data() + off;

			void* ret = api.fill(out, kFillByte, n);

			ASSERT_EQ(ret, out) << "memset must return dst (n=" << n << ")";
			for (size_t i = 0; i < n; ++i) {
				ASSERT_EQ(out[i], kFillByte) << "byte " << i << " not filled, n=" << n << " off=" << off;
			}
			ASSERT_TRUE(buf.GuardsIntact()) << "memset wrote out of bounds, n=" << n << " off=" << off;
		}
	}
}

TEST_P(SimdTest, MemsetTruncatesFillValueToByte) {
	const SimdApi& api = GetParam();
	constexpr int  kWideValue = 0x1FF;
	constexpr int  kNegative  = -1;

	GuardedBuffer buf(kMaxSweepSize);

	api.fill(buf.Data(), kWideValue, kMaxSweepSize);
	for (size_t i = 0; i < kMaxSweepSize; ++i) ASSERT_EQ(buf.Data()[i], 0xFF) << "0x1FF must store 0xFF";

	api.fill(buf.Data(), 0, kMaxSweepSize);
	api.fill(buf.Data(), kNegative, kMaxSweepSize);
	for (size_t i = 0; i < kMaxSweepSize; ++i) ASSERT_EQ(buf.Data()[i], 0xFF) << "-1 must store 0xFF";

	EXPECT_TRUE(buf.GuardsIntact());
}

TEST_P(SimdTest, MemsetFillsLargeBuffer) {
	const SimdApi& api = GetParam();
	GuardedBuffer  buf(kLargeSize);

	api.fill(buf.Data(), kFillByte, kLargeSize);

	for (size_t i = 0; i < kLargeSize; ++i) ASSERT_EQ(buf.Data()[i], kFillByte) << "byte " << i;
	EXPECT_TRUE(buf.GuardsIntact());
}

TEST_P(SimdTest, MemcmpReturnsZeroForEqualBuffers) {
	const SimdApi& api = GetParam();

	for (size_t n = 0; n <= kCompareMaxSize; ++n) {
		std::vector<uint8_t> a(n), b(n);
		for (size_t i = 0; i < n; ++i) a[i] = b[i] = PatternByte(i);

		ASSERT_EQ(api.compare(a.data(), b.data(), n), 0) << "equal buffers, n=" << n;
	}
}

TEST_P(SimdTest, MemcmpFindsFirstMismatchAtEveryPosition) {
	const SimdApi& api = GetParam();

	for (size_t n = 1; n <= kCompareMaxSize; ++n) {
		for (size_t pos = 0; pos < n; ++pos) {
			std::vector<uint8_t> a(n, 0x10), b(n, 0x10);
			a[pos] = 0x20;
			if (pos + 1 < n) b[pos + 1] = 0xFF;  // a later difference must not win.

			ASSERT_GT(api.compare(a.data(), b.data(), n), 0) << "a > b, n=" << n << " pos=" << pos;
			ASSERT_LT(api.compare(b.data(), a.data(), n), 0) << "b < a, n=" << n << " pos=" << pos;
		}
	}
}

TEST_P(SimdTest, MemcmpComparesBytesAsUnsigned) {
	const SimdApi& api = GetParam();
	const uint8_t  high[1] = {0x80};
	const uint8_t  low[1]  = {0x01};

	EXPECT_EQ(Sign(api.compare(high, low, 1)), 1) << "0x80 must compare above 0x01";
	EXPECT_EQ(Sign(api.compare(low, high, 1)), -1) << "0x01 must compare below 0x80";
}

TEST_P(SimdTest, MemcmpIgnoresBytesPastLength) {
	const SimdApi& api = GetParam();
	const uint8_t  a[4] = {1, 2, 3, 4};
	const uint8_t  b[4] = {1, 2, 3, 9};

	EXPECT_EQ(api.compare(a, b, 0), 0) << "n=0 compares nothing";
	EXPECT_EQ(api.compare(a, b, 3), 0) << "difference past n must be ignored";
}

INSTANTIATE_TEST_SUITE_P(Variants, SimdTest, ::testing::Values(kAvxApi, kSse2Api),
                         [](const ::testing::TestParamInfo<SimdApi>& info) {
	                         return std::string(info.param.name);
                         });

}  // namespace

// END
