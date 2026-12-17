// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

/// @file BaseApiBridge.cpp
/// @brief Compiled against the real NeAnt headers and exports their layout and enum
///        values with C linkage. The nekrnl headers conflict with the hosted C++
///        headers GoogleTest needs, so tests read the values from here instead of
///        including Ne/System/*.h directly.

#define NE_CONIO_COMPAT 1

#include <CHSKit/Console.h>
#include <Ne/ConIO.h>
#include <Ne/System/LWAS.h>

#include "BaseApiBridge.h"

IMPORT_C const SizeT  kBridgeLHandleSize        = sizeof(struct LHANDLE);
IMPORT_C const SInt32 kBridgeVKeyA              = LWAS_VKEY_A;
IMPORT_C const SInt32 kBridgeVKeySpace          = LWAS_VKEY_SPACE;
IMPORT_C const SInt32 kBridgeVKeyCount          = LWAS_VKEY_COUNT;
IMPORT_C const SInt32 kBridgeUserInputInvalid   = kUserInputInvalid;
IMPORT_C const SInt32 kBridgeUserInputKeyboard  = kUserInputKeyboard;

IMPORT_C const SInt32 kBridgeCHSIoFailed        = kCHSIoFailed;
IMPORT_C const SizeT  kBridgeChsIoRequestSize   = sizeof(struct CHS_IO_REQUEST);
IMPORT_C const SizeT  kBridgeChsIoBufferOffset  = __builtin_offsetof(struct CHS_IO_REQUEST, fBuffer);
IMPORT_C const SizeT  kBridgeChsIoSizeOffset    = __builtin_offsetof(struct CHS_IO_REQUEST, fBufferSz);

IMPORT_C Void BridgeCorruptWindowMagic(struct LHANDLE* wnd) { wnd->fMagic = 0; }

// END
