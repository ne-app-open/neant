// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <algorithm>

#include "KernelFakes.h"

namespace {

constexpr size_t   kBlockSize   = 128;
constexpr int32_t  kInitValue   = 0x5A;
constexpr uint8_t kSecretByte  = 0xEE;
constexpr int32_t  kZeroOut     = 1;
constexpr int32_t  kKeepContent = 0;

class CasHeapTest : public ::testing::Test {
protected:
	void SetUp() override { fakes::Reset(); }
	void TearDown() override { fakes::Reset(); }
};

bool FreedBlockContains(uint8_t value) {
	const auto& bytes = fakes::LastFreedBytes();
	return std::find(bytes.begin(), bytes.end(), value) != bytes.end();
}

TEST_F(CasHeapTest, AllocateZeroBytesReturnsUsableBlock) {
	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(0, 0));

	ASSERT_NE(ptr, nullptr) << "a zero-sized request must still return a block";
	ptr[0] = kSecretByte;

	CasDestroyHeap(ptr, kKeepContent);
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
	EXPECT_EQ(fakes::AssertFailureCount(), 0u) << "destroy reported a bad block";
}

TEST_F(CasHeapTest, AllocateIIFillsEveryByteWithInitValue) {
	auto* ptr = static_cast<uint8_t*>(CasAllocateHeapII(kBlockSize, 0, kInitValue));

	ASSERT_NE(ptr, nullptr);
	for (size_t i = 0; i < kBlockSize; ++i) {
		ASSERT_EQ(ptr[i], kInitValue) << "byte " << i << " was not initialized";
	}

	CasDestroyHeap(ptr, kKeepContent);
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
}

TEST_F(CasHeapTest, DestroyWithZeroOutClearsWholeBlockBeforeRelease) {
	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	CasDestroyHeap(ptr, kZeroOut);

	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
	EXPECT_FALSE(FreedBlockContains(kSecretByte)) << "zero_out left user data in the freed block";
}

TEST_F(CasHeapTest, DestroyWithoutZeroOutReleasesBlock) {
	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	CasDestroyHeap(ptr, kKeepContent);

	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
	EXPECT_TRUE(FreedBlockContains(kSecretByte)) << "zero_out=0 must not clear the block";
}

TEST_F(CasHeapTest, DestroyNullIsNoOp) {
	CasDestroyHeap(nullptr, kZeroOut);
	CasDestroyHeapII(nullptr, kZeroOut, kBlockSize);

	EXPECT_EQ(fakes::AssertFailureCount(), 0u) << "null must be ignored silently";
}

TEST_F(CasHeapTest, DestroyIIClearsRequestedPrefixOnly) {
	constexpr size_t kPrefix = kBlockSize / 2;

	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	CasDestroyHeapII(ptr, kZeroOut, kPrefix);

	const auto& freed = fakes::LastFreedBytes();
	ASSERT_GE(freed.size(), kBlockSize);
	const auto* user = freed.data() + (freed.size() - kBlockSize);

	for (size_t i = 0; i < kPrefix; ++i) ASSERT_EQ(user[i], 0) << "prefix byte " << i << " not cleared";
	for (size_t i = kPrefix; i < kBlockSize; ++i) {
		ASSERT_EQ(user[i], kSecretByte) << "byte " << i << " past zero_out_len was modified";
	}
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
}

TEST_F(CasHeapTest, DestroyIIClampsLengthToBlockSize) {
	constexpr size_t kOversized = kBlockSize * 64;

	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	CasDestroyHeapII(ptr, kZeroOut, kOversized);

	EXPECT_FALSE(FreedBlockContains(kSecretByte)) << "block not fully cleared";
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
	EXPECT_EQ(fakes::AssertFailureCount(), 0u);
}

TEST_F(CasHeapTest, DestroyIIWithoutZeroOutKeepsContent) {
	auto* ptr = static_cast<uint8_t*>(CasAllocateHeap(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	CasDestroyHeapII(ptr, kKeepContent, kBlockSize);

	EXPECT_TRUE(FreedBlockContains(kSecretByte)) << "zero_out=0 must not clear the block";
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
}

TEST_F(CasHeapTest, AllocateOverflowingSizeReturnsNull) {
	EXPECT_EQ(CasAllocateHeap(~static_cast<size_t>(0), 0), nullptr)
		<< "size + bookkeeping overflow must fail instead of wrapping";
	EXPECT_EQ(fakes::LiveHeapCount(), 0u);
}

}  // namespace

// END
