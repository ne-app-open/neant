// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#pragma once

#include <Ne/System/CAS.h>
#include <SystemKit/Err.h>
#include <Ne/System/LWAS.h>

/***********************************************************************************/
/// @brief NeAnt Console API.
/***********************************************************************************/

#ifndef kNeConsoleMaxTitleSz
#define kNeConsoleMaxTitleSz 128
#endif

struct _SHARED CHS_CONSOLE _FINAL {
  PHLWAS  fHandle;       // LWAS window handle for this console
  VoidPtr fWindowPtr;    // opaque window backing pointer (passed to UsrCreateWindow)
  SizeT   fWindowSz;     // size of fWindowPtr region

  SInt32  fFlags;        // runtime state flags (open, fullscreen, etc.)
  SInt32  fHostID;       // ties back to the host service instance
  SInt32  fKind;         // console kind (e.g. system vs user console)

  Char    fTitle[kNeConsoleMaxTitleSz];   // display title, e.g. "Ne.app Console"
  SizeT   fTitleSz;
};

#ifndef kCHSStartupBanner
#define kCHSStartupBanner "The Ne.app CHS Service.\nCopyright 2026 (c) Ne.app, all rights reserved."
#endif

IMPORT_C SInt32 CHSOpenConsole(Void);
IMPORT_C SInt32 CHSCloseConsole(Void);

///////////////////////////////////////////////////////////////////

IMPORT_C SInt32 CHSHandleListenII(Void);
IMPORT_C SInt32 CHSHandleListen(Void);

///////////////////////////////////////////////////////////////////

/// @brief Returned by CHSReadConsole and CHSWriteConsole on failure.
#ifndef kCHSIoFailed
#define kCHSIoFailed (-1)
#endif

/// @brief Argument of the "_CHSReadConsole" and "_CHSWriteConsole" syscalls.
/// @note The kernel replies with a pointer to the SizeT count of bytes transferred, or
///       nullptr on failure. Reads are raw: the console does not echo them.
struct _SHARED CHS_IO_REQUEST _FINAL {
  Char* fBuffer;
  SizeT fBufferSz;
};

/// @brief Writes buf_sz bytes to the console.
/// @return bytes written, or kCHSIoFailed.
IMPORT_C SInt32 CHSWriteConsole(_Input const Char* buf, _Input SizeT buf_sz);

/// @brief Reads up to buf_sz bytes from the console, without echo.
/// @return bytes read, or kCHSIoFailed.
IMPORT_C SInt32 CHSReadConsole(_Output Char* buf, _Input SizeT buf_sz);

// EOF
