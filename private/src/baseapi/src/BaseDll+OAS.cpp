// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <Comm/OSock.h>
#include <SystemKit/Syscall.h>

///////////////////////////////////////////////////////////////////////////////////////////

#ifndef kNullSock
#define kNullSock nullptr
#endif

///////////////////////////////////////////////////////////////////////////////////////////

/// @brief Stream creation contracts.
IMPORT_C OpenSocketT OsCreateStream(Void) { return kNullSock; }

IMPORT_C MultiplexerT OsCreateStreamMP(Void) { return kNullSock; }

/// @brief Stream close contract.
IMPORT_C Void OsCloseStream(VoidPtr, SInt32) {}

// EOF
