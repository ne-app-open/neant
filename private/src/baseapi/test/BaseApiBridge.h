// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

/// @file BaseApiBridge.h
/// @brief baseapi entry points and header constants, declared with standard types
///        so test files can use them without including the nekrnl headers.
/// @note Keep the prototypes in sync with public/Ne/System/{CAS,PAS,NDS,LWAS}.h,
///       public/Ne/ConIO.h and consolehost/CHSKit/Console.h. The bridge includes those
///       headers too, so a type mismatch fails to compile there.

#pragma once

#include <cstddef>
#include <cstdint>

struct LHANDLE;

extern "C" {

void* CasAllocateHeap(size_t sz, int32_t flags);
void* CasAllocateHeapII(size_t sz, int32_t flags, int32_t init);
void  CasDestroyHeap(void* ptr, int32_t zero_out);
void  CasDestroyHeapII(void* ptr, int32_t zero_out, size_t zero_out_len);

void* PasSbrk(size_t sz, int32_t flags);
void  PasSbrkDestroy(void* ptr, int32_t zero_out);

void NdsMapDrive(void);
void NdsUnmapDrive(void);

struct LHANDLE* UsrCreateWindow(void* dss, size_t* dss_len);
void            UsrDestroyWindow(struct LHANDLE* wnd);
int32_t         UsrGetVKeyUp(const int32_t key);
int32_t         UsrGetVKeyDown(const int32_t key);
bool            UsrIsVKey(const int32_t key);
int32_t         UsrGetInputType(void);

int32_t CHSWriteConsole(const char* buf, size_t buf_sz);
int32_t CHSReadConsole(char* buf, size_t buf_sz);

int32_t cscanf(char* fmt, ...);
int32_t getch(void);
int32_t getche(void);
char*   cgets(char* s);
void    clrscr(void);
int32_t cputs(const char* s);

extern const size_t  kBridgeLHandleSize;
extern const int32_t kBridgeVKeyA;
extern const int32_t kBridgeVKeySpace;
extern const int32_t kBridgeVKeyCount;
extern const int32_t kBridgeUserInputInvalid;
extern const int32_t kBridgeUserInputKeyboard;
extern const int32_t kBridgeCHSIoFailed;
extern const size_t  kBridgeChsIoRequestSize;
extern const size_t  kBridgeChsIoBufferOffset;
extern const size_t  kBridgeChsIoSizeOffset;

/// @brief Overwrites the handle's magic so destroy sees a corrupted handle.
void BridgeCorruptWindowMagic(struct LHANDLE* wnd);

}  // extern "C"

// END
