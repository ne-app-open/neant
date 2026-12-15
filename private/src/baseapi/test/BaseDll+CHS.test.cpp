// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include <cstddef>
#include <string>

#include "FKrnl.h"

namespace {

constexpr const char* kReadSyscall  = "_CHSReadConsole";
constexpr const char* kWriteSyscall = "_CHSWriteConsole";
constexpr size_t      kBufferSize   = 8;

class ChsConsoleTest : public ::testing::Test {
protected:
	void SetUp() override { fkrnl::Reset(); }
	void TearDown() override { fkrnl::Reset(); }

	char fBuffer[kBufferSize]{};
};

TEST_F(ChsConsoleTest, RequestLayoutMatchesKernelContract) {
	EXPECT_EQ(kBridgeChsIoRequestSize, sizeof(fkrnl::ChsIoRequest)) << "CHS_IO_REQUEST size changed";
	EXPECT_EQ(kBridgeChsIoBufferOffset, offsetof(fkrnl::ChsIoRequest, fBuffer));
	EXPECT_EQ(kBridgeChsIoSizeOffset, offsetof(fkrnl::ChsIoRequest, fBufferSz));
}

TEST_F(ChsConsoleTest, ReadReturnsAvailableBytes) {
	fkrnl::SetConsoleInput("abc");

	ASSERT_EQ(CHSReadConsole(fBuffer, kBufferSize), 3) << "must report the bytes the kernel delivered";
	EXPECT_EQ(std::string(fBuffer, 3), "abc");
}

TEST_F(ChsConsoleTest, ReadNeverExceedsBufferSize) {
	fkrnl::SetConsoleInput("abcdef");

	ASSERT_EQ(CHSReadConsole(fBuffer, 2), 2);
	EXPECT_EQ(std::string(fBuffer, 2), "ab");
	ASSERT_EQ(CHSReadConsole(fBuffer, 2), 2) << "the rest must stay queued";
	EXPECT_EQ(std::string(fBuffer, 2), "cd");
}

TEST_F(ChsConsoleTest, ReadReportsFailureOnNullReply) {
	fkrnl::SetConsoleFails(true);

	EXPECT_EQ(CHSReadConsole(fBuffer, kBufferSize), kBridgeCHSIoFailed);
}

TEST_F(ChsConsoleTest, ReadRejectsInvalidArgumentsWithoutSyscall) {
	EXPECT_EQ(CHSReadConsole(nullptr, kBufferSize), kBridgeCHSIoFailed) << "null buffer";
	EXPECT_EQ(CHSReadConsole(fBuffer, 0), kBridgeCHSIoFailed) << "zero size";
	EXPECT_EQ(fkrnl::SyscallCount(kReadSyscall), 0u);
}

TEST_F(ChsConsoleTest, WriteSendsBytesAndReturnsCount) {
	EXPECT_EQ(CHSWriteConsole("hi", 2), 2);
	EXPECT_EQ(fkrnl::ConsoleOutput(), "hi");
}

TEST_F(ChsConsoleTest, WriteReportsFailureOnNullReply) {
	fkrnl::SetConsoleFails(true);

	EXPECT_EQ(CHSWriteConsole("hi", 2), kBridgeCHSIoFailed);
}

TEST_F(ChsConsoleTest, WriteRejectsInvalidArgumentsWithoutSyscall) {
	EXPECT_EQ(CHSWriteConsole(nullptr, 2), kBridgeCHSIoFailed) << "null buffer";
	EXPECT_EQ(CHSWriteConsole("hi", 0), kBridgeCHSIoFailed) << "zero size";
	EXPECT_EQ(fkrnl::SyscallCount(kWriteSyscall), 0u);
}

}  // namespace

// END
