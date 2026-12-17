// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#pragma once

#ifndef NE_CONIO_COMPAT
#define NE_CONIO_COMPAT 1
#endif

#include <CHSKit/Console.h>
#include <Ne/ConIO.h>

/// @brief Internal console byte stream shared by the conio functions.

/// @brief conio's EOF: returned on input or output failure.
inline constexpr SInt32 kConEof = -1;

/// @brief Reads one byte, taking a pushed-back byte first.
/// @param echo write the byte back to the console. A pushed-back byte was already
///        echoed when it was first read, so it is not echoed again.
/// @return the byte as 0..255, or kConEof if reading or echoing failed.
SInt32 ConReadByte(Bool echo);

/// @brief Pushes one byte back; the next ConReadByte returns it. Holds one byte.
Void ConUnreadByte(SInt32 c);

/// @brief Writes all of buf.
/// @return YES when every byte was written.
Bool ConWriteAll(const Char* buf, SizeT len);

// END
