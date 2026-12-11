// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <cstddef>
#include <string>

#include "KernelFakes.h"

namespace {

constexpr const char* kReadSyscall  = "_CHSReadConsole";
constexpr const char* kWriteSyscall = "_CHSWriteConsole";
constexpr size_t      kBufferSize   = 8;

class ChsConsoleTest : public ::testing::Test {
protected:
	void SetUp() override { fakes::Reset(); }
	void TearDown() override { fakes::Reset(); }

	char fBuffer[kBufferSize]{};
};

TEST_F(ChsConsoleTest, RequestLayoutMatchesKernelContract) {
	EXPECT_EQ(kBridgeChsIoRequestSize, sizeof(fakes::ChsIoRequest)) << "CHS_IO_REQUEST size changed";
	EXPECT_EQ(kBridgeChsIoBufferOffset, offsetof(fakes::ChsIoRequest, fBuffer));
	EXPECT_EQ(kBridgeChsIoSizeOffset, offsetof(fakes::ChsIoRequest, fBufferSz));
}

TEST_F(ChsConsoleTest, ReadReturnsAvailableBytes) {
	fakes::SetConsoleInput("abc");

	ASSERT_EQ(CHSReadConsole(fBuffer, kBufferSize), 3) << "must report the bytes the kernel delivered";
	EXPECT_EQ(std::string(fBuffer, 3), "abc");
}

TEST_F(ChsConsoleTest, ReadNeverExceedsBufferSize) {
	fakes::SetConsoleInput("abcdef");

	ASSERT_EQ(CHSReadConsole(fBuffer, 2), 2);
	EXPECT_EQ(std::string(fBuffer, 2), "ab");
	ASSERT_EQ(CHSReadConsole(fBuffer, 2), 2) << "the rest must stay queued";
	EXPECT_EQ(std::string(fBuffer, 2), "cd");
}

TEST_F(ChsConsoleTest, ReadReportsFailureOnNullReply) {
	fakes::SetConsoleFails(true);

	EXPECT_EQ(CHSReadConsole(fBuffer, kBufferSize), kBridgeCHSIoFailed);
}

TEST_F(ChsConsoleTest, ReadRejectsInvalidArgumentsWithoutSyscall) {
	EXPECT_EQ(CHSReadConsole(nullptr, kBufferSize), kBridgeCHSIoFailed) << "null buffer";
	EXPECT_EQ(CHSReadConsole(fBuffer, 0), kBridgeCHSIoFailed) << "zero size";
	EXPECT_EQ(fakes::SyscallCount(kReadSyscall), 0u);
}

TEST_F(ChsConsoleTest, WriteSendsBytesAndReturnsCount) {
	EXPECT_EQ(CHSWriteConsole("hi", 2), 2);
	EXPECT_EQ(fakes::ConsoleOutput(), "hi");
}

TEST_F(ChsConsoleTest, WriteReportsFailureOnNullReply) {
	fakes::SetConsoleFails(true);

	EXPECT_EQ(CHSWriteConsole("hi", 2), kBridgeCHSIoFailed);
}

TEST_F(ChsConsoleTest, WriteRejectsInvalidArgumentsWithoutSyscall) {
	EXPECT_EQ(CHSWriteConsole(nullptr, 2), kBridgeCHSIoFailed) << "null buffer";
	EXPECT_EQ(CHSWriteConsole("hi", 0), kBridgeCHSIoFailed) << "zero size";
	EXPECT_EQ(fakes::SyscallCount(kWriteSyscall), 0u);
}

}  // namespace

// END
