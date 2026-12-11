// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <vector>

#include "KernelFakes.h"

namespace {

constexpr const char* kIsVKeySyscall     = "_UsrIsVKey";
constexpr const char* kVKeyDownSyscall   = "_UsrGetVKeyDown";
constexpr const char* kVKeyUpSyscall     = "_UsrGetVKeyUp";
constexpr const char* kInputTypeSyscall  = "_UsrGetInputType";
constexpr int32_t      kInvalidKeyResult  = -1;
constexpr int32_t      kKeyPressed        = 1;

class LwasTest : public ::testing::Test {
protected:
	void SetUp() override { fakes::Reset(); }
	void TearDown() override { fakes::Reset(); }

	std::vector<char> fDss = std::vector<char>(kBridgeLHandleSize);
};

/***********************************************************************************/
/// Windows.
/***********************************************************************************/

TEST_F(LwasTest, CreateWindowReturnsHandleForValidLength) {
	size_t len = kBridgeLHandleSize;

	struct LHANDLE* wnd = UsrCreateWindow(fDss.data(), &len);

	ASSERT_NE(wnd, nullptr) << "a length of sizeof(LHANDLE) must create a window";
	UsrDestroyWindow(wnd);
}

TEST_F(LwasTest, CreateWindowRejectsInvalidArguments) {
	size_t zero  = 0;
	size_t small = kBridgeLHandleSize - 1;
	size_t ok    = kBridgeLHandleSize;

	EXPECT_EQ(UsrCreateWindow(fDss.data(), &zero), nullptr) << "zero length";
	EXPECT_EQ(UsrCreateWindow(fDss.data(), &small), nullptr) << "length below sizeof(LHANDLE)";
	EXPECT_EQ(UsrCreateWindow(nullptr, &ok), nullptr) << "null dss";
	EXPECT_EQ(UsrCreateWindow(fDss.data(), nullptr), nullptr) << "null length";
	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "rejected calls must not allocate";
}

TEST_F(LwasTest, DestroyValidWindowReleasesItWithoutAssertFailure) {
	size_t           len = kBridgeLHandleSize;
	struct LHANDLE* wnd = UsrCreateWindow(fDss.data(), &len);
	ASSERT_NE(wnd, nullptr);

	UsrDestroyWindow(wnd);

	EXPECT_EQ(fakes::LiveHeapCount(), 0u) << "window leaked";
	EXPECT_EQ(fakes::AssertFailureCount(), 0u) << "a valid window must destroy cleanly";
}

TEST_F(LwasTest, DestroyWindowWithBadMagicFailsAssertAndKeepsMemory) {
	size_t           len = kBridgeLHandleSize;
	struct LHANDLE* wnd = UsrCreateWindow(fDss.data(), &len);
	ASSERT_NE(wnd, nullptr);

	BridgeCorruptWindowMagic(wnd);
	UsrDestroyWindow(wnd);

	EXPECT_EQ(fakes::AssertFailureCount(), 1u) << "a corrupted handle must fail MUST_PASS";
	EXPECT_EQ(fakes::LiveHeapCount(), 1u) << "a corrupted handle must not be freed";
}

TEST_F(LwasTest, DestroyNullWindowIsNoOp) {
	UsrDestroyWindow(nullptr);
	EXPECT_EQ(fakes::AssertFailureCount(), 0u);
}

/***********************************************************************************/
/// Virtual keys.
/***********************************************************************************/

TEST_F(LwasTest, FirstKeyCodeIsAValidKey) {
	int32_t pressed = kKeyPressed;
	fakes::SetSyscallResult(kIsVKeySyscall, &pressed);
	fakes::SetSyscallResult(kVKeyDownSyscall, &pressed);
	fakes::SetSyscallResult(kVKeyUpSyscall, &pressed);

	EXPECT_TRUE(UsrIsVKey(kBridgeVKeyA)) << "kBridgeVKeyA is 0 and must not be rejected";
	EXPECT_EQ(UsrGetVKeyDown(kBridgeVKeyA), kKeyPressed);
	EXPECT_EQ(UsrGetVKeyUp(kBridgeVKeyA), kKeyPressed);
}

TEST_F(LwasTest, OutOfRangeKeysAreRejectedWithoutSyscall) {
	constexpr int32_t kBelowRange = -1;
	const int32_t     kAboveRange = kBridgeVKeyCount;

	for (int32_t key : {kBelowRange, kAboveRange}) {
		EXPECT_FALSE(UsrIsVKey(key)) << "key " << key;
		EXPECT_EQ(UsrGetVKeyDown(key), kInvalidKeyResult) << "key " << key;
		EXPECT_EQ(UsrGetVKeyUp(key), kInvalidKeyResult) << "key " << key;
	}

	EXPECT_EQ(fakes::SyscallCount(kIsVKeySyscall), 0u);
	EXPECT_EQ(fakes::SyscallCount(kVKeyDownSyscall), 0u);
	EXPECT_EQ(fakes::SyscallCount(kVKeyUpSyscall), 0u);
}

TEST_F(LwasTest, NullSyscallResultIsReportedAsInvalid) {
	EXPECT_FALSE(UsrIsVKey(kBridgeVKeySpace));
	EXPECT_EQ(UsrGetVKeyDown(kBridgeVKeySpace), kInvalidKeyResult) << "must not dereference null";
	EXPECT_EQ(UsrGetVKeyUp(kBridgeVKeySpace), kInvalidKeyResult) << "must not dereference null";
	EXPECT_EQ(UsrGetInputType(), kBridgeUserInputInvalid) << "must not dereference null";
}

TEST_F(LwasTest, InputTypeIsForwardedFromKernel) {
	int32_t type = kBridgeUserInputKeyboard;
	fakes::SetSyscallResult(kInputTypeSyscall, &type);

	EXPECT_EQ(UsrGetInputType(), kBridgeUserInputKeyboard);
}

}  // namespace

// END
