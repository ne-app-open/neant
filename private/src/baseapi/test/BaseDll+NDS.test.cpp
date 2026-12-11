// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <gtest/gtest.h>

#include "BaseApiBridge.h"

#include "KernelFakes.h"

namespace {

constexpr const char* kMapSyscall   = "_NdsMapDrive";
constexpr const char* kUnmapSyscall = "_NdsUnmapDrive";

class NdsDriveTest : public ::testing::Test {
protected:
	void SetUp() override {
		fakes::Reset();
		NdsUnmapDrive();  // the mapped-drive state is process-wide.
		fakes::Reset();
		fakes::SetSyscallResult(kMapSyscall, &fDriveToken);
	}

	void TearDown() override {
		NdsUnmapDrive();
		fakes::Reset();
	}

	int fDriveToken{};
};

TEST_F(NdsDriveTest, MappingTwiceIssuesOneSyscall) {
	NdsMapDrive();
	NdsMapDrive();

	EXPECT_EQ(fakes::SyscallCount(kMapSyscall), 1u) << "an already mapped drive must not be remapped";
}

TEST_F(NdsDriveTest, DriveCanBeMappedAgainAfterUnmap) {
	NdsMapDrive();
	NdsUnmapDrive();
	NdsMapDrive();

	EXPECT_EQ(fakes::SyscallCount(kUnmapSyscall), 1u);
	EXPECT_EQ(fakes::SyscallCount(kMapSyscall), 2u) << "unmap must clear the mapped state";
}

TEST_F(NdsDriveTest, FailedMapIsRetried) {
	fakes::SetSyscallResult(kMapSyscall, nullptr);
	NdsMapDrive();
	fakes::SetSyscallResult(kMapSyscall, &fDriveToken);
	NdsMapDrive();

	EXPECT_EQ(fakes::SyscallCount(kMapSyscall), 2u) << "a failed map must not count as mapped";
}

}  // namespace

// END
