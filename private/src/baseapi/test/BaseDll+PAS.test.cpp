// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <algorithm>

#include "KernelFakes.h"

namespace {

constexpr size_t   kBlockSize   = 256;
constexpr uint8_t kSecretByte  = 0xEE;
constexpr int32_t  kZeroOut     = 1;
constexpr int32_t  kKeepContent = 0;

class PasSbrkTest : public ::testing::Test {
protected:
	void SetUp() override { fakes::Reset(); }
	void TearDown() override { fakes::Reset(); }
};

bool FreedBlockContains(uint8_t value) {
	const auto& bytes = fakes::LastFreedBytes();
	return std::find(bytes.begin(), bytes.end(), value) != bytes.end();
}

TEST_F(PasSbrkTest, ZeroSizeReturnsUsableBlock) {
	auto* ptr = static_cast<uint8_t*>(PasSbrk(0, 0));

	ASSERT_NE(ptr, nullptr) << "a zero-sized request must still return a block";
	ptr[0] = kSecretByte;

	PasSbrkDestroy(ptr, kKeepContent);
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
}

TEST_F(PasSbrkTest, DestroyWithZeroOutClearsWholeBlock) {
	auto* ptr = static_cast<uint8_t*>(PasSbrk(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	PasSbrkDestroy(ptr, kZeroOut);

	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
	EXPECT_FALSE(FreedBlockContains(kSecretByte)) << "zero_out left user data in the freed block";
}

TEST_F(PasSbrkTest, DestroyWithoutZeroOutKeepsContent) {
	auto* ptr = static_cast<uint8_t*>(PasSbrk(kBlockSize, 0));
	ASSERT_NE(ptr, nullptr);
	std::fill(ptr, ptr + kBlockSize, kSecretByte);

	PasSbrkDestroy(ptr, kKeepContent);

	EXPECT_TRUE(FreedBlockContains(kSecretByte)) << "zero_out=0 must not clear the block";
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "block leaked";
}

TEST_F(PasSbrkTest, DestroyNullIsNoOp) {
	PasSbrkDestroy(nullptr, kZeroOut);
	EXPECT_EQ(fakes::AssertFailureCount(), 0u);
}

}  // namespace

// END
