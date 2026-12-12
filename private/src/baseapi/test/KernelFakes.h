// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

/// @file KernelFakes.h
/// @brief Host replacements for the libSystem calls baseapi depends on
///        (MmCreateHeap, MmDestroyHeap, MmFillMemory, nesys_syscall_*, _rtl_assert).
/// @note Heap calls are backed by malloc and tracked, so tests can check leaks and
///       what a block held at the moment it was freed.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fakes {

/// @brief Mirror of CHS_IO_REQUEST (CHSKit/Console.h); layout is checked by a test.
struct ChsIoRequest final {
	char*  fBuffer;
	size_t fBufferSz;
};

/// @brief Clears all recorded state. Call from each test's SetUp.
void Reset();

/// @brief Number of heap blocks currently allocated through MmCreateHeap.
size_t LiveHeapCount();

/// @brief Bytes of the most recently freed block, captured just before release.
const std::vector<uint8_t>& LastFreedBytes();

/// @brief Number of failed MUST_PASS checks since the last Reset.
size_t AssertFailureCount();

/// @brief Makes the syscall named @p name return @p result.
void SetSyscallResult(const std::string& name, void* result);

/// @brief Number of times the syscall named @p name was issued.
size_t SyscallCount(const std::string& name);

/// @brief Scripts what "_CHSReadConsole" returns. Reads fail (null reply) once drained.
void SetConsoleInput(const std::string& input);

/// @brief Everything written through "_CHSWriteConsole" since the last Reset.
const std::string& ConsoleOutput();

/// @brief Makes both console syscalls reply null.
void SetConsoleFails(bool fails);

/// @brief Byte that MmDestroyHeap writes over a block before freeing it.
inline constexpr uint8_t kFreedPoison = 0xDD;

}  // namespace fakes

// END
