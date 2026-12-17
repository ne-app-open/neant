// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include <CHSKit/Console.h>
#include <SystemKit/Syscall.h>

/// @note Client side of the console: an application is not running inside consolehost,
///       so its reads and writes go through the kernel, which routes them to the
///       console host. See CHS_IO_REQUEST for the syscall contract.

/// @brief Largest transfer whose byte count still fits the SInt32 return value.
static constexpr SizeT kCHSIoMaxTransfer = 0x7FFFFFFF;

static SInt32 CHSTransfer(const Char* syscall_name, Char* buf, SizeT buf_sz)
{
    if (!buf || !buf_sz || buf_sz > kCHSIoMaxTransfer) return kCHSIoFailed;

    struct CHS_IO_REQUEST request = {buf, buf_sz};
    SizeT* transferred = (SizeT*)nesys_syscall_arg_2(nesys_hash_64(syscall_name), (VoidPtr)&request);

    if (!transferred || *transferred > buf_sz) return kCHSIoFailed;

    return (SInt32)*transferred;
}

IMPORT_C SInt32 CHSWriteConsole(_Input const Char* buf, _Input SizeT buf_sz)
{
    /// The request type is shared with reads; the kernel only reads from it here.
    return CHSTransfer("_CHSWriteConsole", (Char*)buf, buf_sz);
}

IMPORT_C SInt32 CHSReadConsole(_Output Char* buf, _Input SizeT buf_sz)
{
    return CHSTransfer("_CHSReadConsole", buf, buf_sz);
}

// END
