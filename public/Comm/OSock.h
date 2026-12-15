// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#pragma once

#ifndef _OPENSOCKET_API
#define _OPENSOCKET_API 202611
#endif

/// @author Amlal El Mahrouss
/// @brief The OpenSocket specifications.

#include <Ne/OS.h>
#include <Ne/System/CAS.h>

///////////////////////////////////////////////////////////////////////////////////////////

/// @brief A socket in OpenSocket is capable of handling a single connection request.
typedef VoidPtr OpenSocketT;

/// @brief A multiplexer is capable of handling multiple connection requests at once.
typedef VoidPtr MultiplexerT;

///////////////////////////////////////////////////////////////////////////////////////////

enum { kOSNoBlock = 711, kOSAsync, kOSInvalid = 0 };

IMPORT_C OpenSocketT OsOpenIO(SInt32);
IMPORT_C MultiplexerT OsOpenIOMp(SInt32);

IMPORT_C Void OsCloseIO(OpenSocketT);
IMPORT_C Void OsCloseIOMp(MultiplexerT);

IMPORT_C SInt32 OsLastError(Void);

///////////////////////////////////////////////////////////////////////////////////////////

// EOF
