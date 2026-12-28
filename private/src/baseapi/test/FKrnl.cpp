// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include "FKrnl.h"

#include <cstdlib>
#include <cstring>
#include <map>

namespace fkrnl::api_details {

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

static uint64_t FkFNV1A(const char* s) {
	if (!s) return kFnvOffsetBasis;
	
	uint64_t hash = kFnvOffsetBasis;
	
	for (; *s; ++s) {
		hash ^= static_cast<uint8_t>(*s);
		hash *= kFnvPrime;
	}

	return hash;
}

static void* FkIssueSyscall(size_t id, void* arg) {
	++gSyscallCounts[id];

	if (id == FkFNV1A(kChsReadSyscall)) return ServeConsoleRead(static_cast<fkrnl::ChsIoRequest*>(arg));
	if (id == FkFNV1A(kChsWriteSyscall)) return ServeConsoleWrite(static_cast<fkrnl::ChsIoRequest*>(arg));

	auto it = gSyscallResults.find(id);
	return it == gSyscallResults.end() ? nullptr : it->second;
}

}  // namespace

namespace fkrnl {

void Reset() {
	for (auto& [ptr, size] : api_details::gLiveBlocks) 
	{
		if (ptr) std::free(ptr);
	}

	api_details::gLiveBlocks.clear();
	api_details::gLastFreed.clear();
	api_details::gAssertFailures = 0;
	api_details::gSyscallResults.clear();
	api_details::gSyscallCounts.clear();
	api_details::gConsoleInput.clear();
	api_details::gConsoleInputPos = 0;
	api_details::gConsoleOutput.clear();
	api_details::gConsoleFails = false;
}

size_t LiveHeapCount() { return api_details::gLiveBlocks.size(); }

const std::vector<uint8_t>& LastFreedBytes() { return api_details::gLastFreed; }

size_t AssertFailureCount() { return api_details::gAssertFailures; }

void SetSyscallResult(const std::string& name, void* result) {
	api_details::gSyscallResults[fkrnl::api_details::FkFNV1A(name.c_str())] = result;
}

size_t SyscallCount(const std::string& name) {
	auto it = api_details::gSyscallCounts.find(api_details::FkFNV1A(name.c_str()));
	return it == api_details::gSyscallCounts.end() ? 0 : it->second;
}

void SetConsoleInput(const std::string& input) {
	api_details::gConsoleInput    = input;
	api_details::gConsoleInputPos = 0;
}

const std::string& ConsoleOutput() { return api_details::gConsoleOutput; }

void SetConsoleFails(bool fails) { api_details::gConsoleFails = fails; }

}  // namespace fkrnl

IMPORT_C {

void* MmCreateHeap(uint64_t len, uint32_t) {
	void* ptr = std::malloc(len);
	if (ptr) fkrnl::api_details::gLiveBlocks[ptr] = len;
	return ptr;
}

int32_t MmDestroyHeap(void* heap) {
	auto it = fkrnl::api_details::gLiveBlocks.find(heap);
	if (it == fkrnl::api_details::gLiveBlocks.end()) {
		++fkrnl::api_details::gAssertFailures;
		return -1;
	}

	auto* bytes = static_cast<uint8_t*>(heap);
	fkrnl::api_details::gLastFreed.assign(bytes, bytes + it->second);

	std::memset(heap, fkrnl::api_details::kFreedPoison, it->second);
	std::free(heap);
	fkrnl::api_details::gLiveBlocks.erase(it);

	return 0;
}

int64_t MmStrLen(const char* str) { return static_cast<int64_t>(std::strlen(str)); }

void* MmFillMemory(void* dest, uint64_t len, uint8_t value) { return std::memset(dest, value, len); }

void* nesys_syscall_arg_1(size_t id) { return fkrnl::api_details::FkIssueSyscall(id, nullptr); }

void* nesys_syscall_arg_2(size_t id, void* arg) { return fkrnl::api_details::FkIssueSyscall(id, arg); }

uint64_t nesys_hash_64(const char* path) { return fkrnl::api_details::FkFNV1A(path); }

void _rtl_assert(bool expr, const char*) {
	if (!expr) ++fkrnl::api_details::gAssertFailures;
}

}  // IMPORT_C

// EOF
