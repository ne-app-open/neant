// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include "FKrnl.h"

#include <cstdlib>
#include <cstring>
#include <map>

namespace {

/// @brief Byte that MmDestroyHeap writes over a block before freeing it.
constexpr uint8_t kFreedPoison = 0xDD;

constexpr const char* kChsReadSyscall  = "_CHSReadConsole";
constexpr const char* kChsWriteSyscall = "_CHSWriteConsole";

constexpr uint64_t kFnvOffsetBasis = 14695981039346656037ull;
constexpr uint64_t kFnvPrime       = 1099511628211ull;

std::map<void*, size_t>     gLiveBlocks;
std::vector<uint8_t>        gLastFreed;
size_t                      gAssertFailures = 0;
std::map<uint64_t, void*>   gSyscallResults;
std::map<uint64_t, size_t>  gSyscallCounts;
std::string                 gConsoleInput;
size_t                      gConsoleInputPos = 0;
std::string                 gConsoleOutput;
bool                        gConsoleFails = false;
size_t                      gConsoleReply = 0;

uint64_t Fnv1a(const char* s) {
	uint64_t hash = kFnvOffsetBasis;
	for (; *s; ++s) {
		hash ^= static_cast<uint8_t>(*s);
		hash *= kFnvPrime;
	}
	return hash;
}

/// @brief Kernel side of "_CHSReadConsole": hands out scripted input, null when drained.
void* ServeConsoleRead(fkrnl::ChsIoRequest* req) {
	if (gConsoleFails || gConsoleInputPos >= gConsoleInput.size()) return nullptr;

	size_t available = gConsoleInput.size() - gConsoleInputPos;
	gConsoleReply    = available < req->fBufferSz ? available : req->fBufferSz;

	std::memcpy(req->fBuffer, gConsoleInput.data() + gConsoleInputPos, gConsoleReply);
	gConsoleInputPos += gConsoleReply;

	return &gConsoleReply;
}

/// @brief Kernel side of "_CHSWriteConsole": records everything written.
void* ServeConsoleWrite(fkrnl::ChsIoRequest* req) {
	if (gConsoleFails) return nullptr;

	gConsoleOutput.append(req->fBuffer, req->fBufferSz);
	gConsoleReply = req->fBufferSz;

	return &gConsoleReply;
}

void* IssueSyscall(size_t id, void* arg) {
	++gSyscallCounts[id];

	if (id == Fnv1a(kChsReadSyscall)) return ServeConsoleRead(static_cast<fkrnl::ChsIoRequest*>(arg));
	if (id == Fnv1a(kChsWriteSyscall)) return ServeConsoleWrite(static_cast<fkrnl::ChsIoRequest*>(arg));

	auto it = gSyscallResults.find(id);
	return it == gSyscallResults.end() ? nullptr : it->second;
}

}  // namespace

namespace fkrnl {

void Reset() {
	for (auto& [ptr, size] : gLiveBlocks) std::free(ptr);
	gLiveBlocks.clear();
	gLastFreed.clear();
	gAssertFailures = 0;
	gSyscallResults.clear();
	gSyscallCounts.clear();
	gConsoleInput.clear();
	gConsoleInputPos = 0;
	gConsoleOutput.clear();
	gConsoleFails = false;
}

size_t LiveHeapCount() { return gLiveBlocks.size(); }

const std::vector<uint8_t>& LastFreedBytes() { return gLastFreed; }

size_t AssertFailureCount() { return gAssertFailures; }

void SetSyscallResult(const std::string& name, void* result) {
	gSyscallResults[Fnv1a(name.c_str())] = result;
}

size_t SyscallCount(const std::string& name) {
	auto it = gSyscallCounts.find(Fnv1a(name.c_str()));
	return it == gSyscallCounts.end() ? 0 : it->second;
}

void SetConsoleInput(const std::string& input) {
	gConsoleInput    = input;
	gConsoleInputPos = 0;
}

const std::string& ConsoleOutput() { return gConsoleOutput; }

void SetConsoleFails(bool fails) { gConsoleFails = fails; }

}  // namespace fkrnl

extern "C" {

void* MmCreateHeap(uint64_t len, uint32_t) {
	void* ptr = std::malloc(len);
	if (ptr) gLiveBlocks[ptr] = len;
	return ptr;
}

int32_t MmDestroyHeap(void* heap) {
	auto it = gLiveBlocks.find(heap);
	if (it == gLiveBlocks.end()) {
		++gAssertFailures;
		return -1;
	}

	auto* bytes = static_cast<uint8_t*>(heap);
	gLastFreed.assign(bytes, bytes + it->second);

	std::memset(heap, fkrnl::kFreedPoison, it->second);
	std::free(heap);
	gLiveBlocks.erase(it);

	return 0;
}

int64_t MmStrLen(const char* str) { return static_cast<int64_t>(std::strlen(str)); }

void* MmFillMemory(void* dest, uint64_t len, uint8_t value) { return std::memset(dest, value, len); }

void* nesys_syscall_arg_1(size_t id) { return IssueSyscall(id, nullptr); }

void* nesys_syscall_arg_2(size_t id, void* arg) { return IssueSyscall(id, arg); }

uint64_t nesys_hash_64(const char* path) { return Fnv1a(path); }

void _rtl_assert(bool expr, const char*) {
	if (!expr) ++gAssertFailures;
}

}  // extern "C"

// END
