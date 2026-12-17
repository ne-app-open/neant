// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include <Ne/System/LWAS.h>
#include <SystemKit/Syscall.h>

/// @note UI system calls are required for LWAS support. Check lwas-* branches in nekrnl.

/// @brief Returned by the key state queries for an invalid key or a failed syscall.
static constexpr SInt32 kInvalidVKeyState = -1;

static Bool UsrIsVKeyInRange(const SInt32 key)
{
    return key >= 0 && key < LWAS_VKEY_COUNT;
}

/// @brief Issues a key state syscall, rejecting out-of-range keys and null replies.
static SInt32 UsrQueryVKeyState(const Char* syscall_name, SInt32 key)
{
    if (!UsrIsVKeyInRange(key)) return kInvalidVKeyState;

    SInt32* state = (SInt32*)nesys_syscall_arg_2(nesys_hash_64(syscall_name), (VoidPtr)&key);
    return state ? *state : kInvalidVKeyState;
}

/// @brief Is Virtual Key Down?
IMPORT_C SInt32 UsrGetVKeyDown(const SInt32 key)
{    
    return UsrQueryVKeyState("_UsrGetVKeyDown", key);
}

/// @brief Is Virtual Key?
IMPORT_C Bool UsrIsVKey(const SInt32 key)
{
    if (!UsrIsVKeyInRange(key)) return NO;
    return nesys_syscall_arg_2(nesys_hash_64("_UsrIsVKey"), (VoidPtr)&key) != nullptr;
}

/// @brief Is Virtual Key Up?
IMPORT_C SInt32 UsrGetVKeyUp(const SInt32 key)
{    
    return UsrQueryVKeyState("_UsrGetVKeyUp", key);
}

/// @note Could be a joystick, keyboard, touch input.
IMPORT_C SInt32 UsrGetInputType(Void)
{    
    SInt32* type = (SInt32*)nesys_syscall_arg_1(nesys_hash_64("_UsrGetInputType"));
    return type ? *type : kUserInputInvalid;
}

// END
