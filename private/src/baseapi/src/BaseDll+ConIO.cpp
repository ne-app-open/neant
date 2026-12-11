// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

#include "BaseDll+ConIO.h"

/// @brief Bytes before the string in a cgets buffer: s[0] = capacity, s[1] = length.
static constexpr SizeT kCgetsHeaderSz = 2;

static constexpr Char kBackspace = '\b';
static constexpr Char kDelete    = 0x7F;

static constexpr Char kEraseSequence[] = "\b \b";
static constexpr Char kClearSequence[] = "\x1b[1;1H\x1b[2J";

static SInt32 kConPushback = kConEof;

SInt32 ConReadByte(Bool echo)
{
    if (kConPushback != kConEof)
    {
        SInt32 c = kConPushback;
        kConPushback = kConEof;
        return c;
    }

    Char ch = 0;
    if (CHSReadConsole(&ch, 1) != 1) return kConEof;
    if (echo && !ConWriteAll(&ch, 1)) return kConEof;

    return (UInt8)ch;
}

Void ConUnreadByte(SInt32 c)
{
    kConPushback = c;
}

Bool ConWriteAll(const Char* buf, SizeT len)
{
    return CHSWriteConsole(buf, len) == (SInt32)len;
}

IMPORT_C SInt32 getch(Void)
{
    return ConReadByte(NO);
}

IMPORT_C SInt32 getche(Void)
{
    return ConReadByte(YES);
}

/// @return the last character written, 0 for an empty string, or kConEof on failure.
IMPORT_C SInt32 cputs(const Char* s)
{
    if (!s) return kConEof;

    SizeT len = (SizeT)MmStrLen(s);
    if (!len) return 0;

    if (!ConWriteAll(s, len)) return kConEof;

    return (UInt8)s[len - 1];
}

IMPORT_C Void clrscr(Void)
{
    ConWriteAll(kClearSequence, sizeof(kClearSequence) - 1);
}

/// @brief Reads a line in the conio layout: s[0] holds the buffer capacity, s[1]
///        receives the length, and the string starts at s + 2. At most s[0] - 1
///        characters are read so the terminator fits. Typed characters are echoed,
///        backspace erases, and CR or LF ends the line (not stored).
/// @return s + 2, or nullptr on invalid arguments or input failure.
IMPORT_C Char* cgets(Char* s)
{
    if (!s || (UInt8)s[0] == 0) return nullptr;

    const SizeT capacity = (UInt8)s[0] - 1;
    Char*       out      = s + kCgetsHeaderSz;
    SizeT       len      = 0;

    while (len < capacity)
    {
        SInt32 c = ConReadByte(NO);
        if (c == kConEof) return nullptr;

        if (c == '\r' || c == '\n') break;

        if (c == kBackspace || c == kDelete)
        {
            if (!len) continue;
            if (!ConWriteAll(kEraseSequence, sizeof(kEraseSequence) - 1)) return nullptr;

            --len;
            continue;
        }

        out[len] = (Char)c;
        if (!ConWriteAll(&out[len], 1)) return nullptr;

        ++len;
    }

    out[len] = 0;
    s[1] = (Char)len;

    return out;
}

// END
