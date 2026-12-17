// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include "FKrnl.h"

namespace {

constexpr const char* kMapSyscall   = "_NdsMapDrive";
constexpr const char* kUnmapSyscall = "_NdsUnmapDrive";

class NdsDriveTest : public ::testing::Test {
protected:
	void SetUp() override {
		fkrnl::Reset();
		NdsUnmapDrive();  // the mapped-drive state is process-wide.
		fkrnl::Reset();
		fkrnl::SetSyscallResult(kMapSyscall, &fDriveToken);
	}

	void TearDown() override {
		NdsUnmapDrive();
		fkrnl::Reset();
	}

	int fDriveToken{};
};

TEST_F(NdsDriveTest, MappingTwiceIssuesOneSyscall) {
	NdsMapDrive();
	NdsMapDrive();

	EXPECT_EQ(fkrnl::SyscallCount(kMapSyscall), 1u) << "an already mapped drive must not be remapped";
}

TEST_F(NdsDriveTest, DriveCanBeMappedAgainAfterUnmap) {
	NdsMapDrive();
	NdsUnmapDrive();
	NdsMapDrive();

	EXPECT_EQ(fkrnl::SyscallCount(kUnmapSyscall), 1u);
	EXPECT_EQ(fkrnl::SyscallCount(kMapSyscall), 2u) << "unmap must clear the mapped state";
}

TEST_F(NdsDriveTest, FailedMapIsRetried) {
	fkrnl::SetSyscallResult(kMapSyscall, nullptr);
	NdsMapDrive();
	fkrnl::SetSyscallResult(kMapSyscall, &fDriveToken);
	NdsMapDrive();

	EXPECT_EQ(fkrnl::SyscallCount(kMapSyscall), 2u) << "a failed map must not count as mapped";
}

}  // namespace

// END
