// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app.
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-open/neant

/// @file BaseDll+ConIO+Scan.cpp
/// @brief cscanf: formatted console input.
/// @note libSystem has no scanf engine to forward to, so this implements the subset
///       conio programs use: %d %u %x %c %s %%, field widths and '*' suppression.
///       Consumed input is echoed, as with getche.

#include <stdarg.h>

#include "BaseDll+ConIO.h"

enum ConScanResult
{
    kConScanOk,
    kConScanMismatch,
    kConScanInputFailure,
};

static constexpr SizeT  kConScanUnlimited = static_cast<SizeT>(-1);
static constexpr SInt32 kConScanBase10    = 10;
static constexpr SInt32 kConScanBase16    = 16;
static constexpr SInt32 kConNotADigit     = -1;

/// @brief Reads the bytes of one field, stopping once its width is used up.
struct ConFieldReader final
{
    SizeT fRemaining;
    Bool  fFailed;

    /// @return the next byte, or kConEof when the width is used up or input failed.
    SInt32 Next()
    {
        if (!fRemaining) return kConEof;

        SInt32 c = ConReadByte(YES);
        if (c == kConEof)
        {
            fFailed = YES;
            return kConEof;
        }

        --fRemaining;
        return c;
    }

    /// @brief Returns a byte the field did not accept to the stream.
    Void Back(SInt32 c)
    {
        if (c == kConEof) return;

        ConUnreadByte(c);
        ++fRemaining;
    }
};

static Bool ConIsSpace(SInt32 c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static SInt32 ConDigitValue(SInt32 c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;

    return kConNotADigit;
}

static ConScanResult ConSkipSpace(Void)
{
    for (;;)
    {
        SInt32 c = ConReadByte(YES);
        if (c == kConEof) return kConScanInputFailure;

        if (!ConIsSpace(c))
        {
            ConUnreadByte(c);
            return kConScanOk;
        }
    }
}

static ConScanResult ConMatchLiteral(Char expected)
{
    SInt32 c = ConReadByte(YES);
    if (c == kConEof) return kConScanInputFailure;

    if (c != (UInt8)expected)
    {
        ConUnreadByte(c);
        return kConScanMismatch;
    }

    return kConScanOk;
}

/// @brief Reads an optionally signed integer; base 16 also accepts a 0x prefix.
static ConScanResult ConScanInteger(SizeT width, SInt32 base, UInt64* value, Bool* negative)
{
    ConFieldReader reader = {width ? width : kConScanUnlimited, NO};
    SizeT          digits = 0;

    *value    = 0;
    *negative = NO;

    SInt32 c = reader.Next();

    if (c == '-' || c == '+')
    {
        *negative = (c == '-');
        c = reader.Next();
    }

    if (base == kConScanBase16 && c == '0')
    {
        ++digits;
        c = reader.Next();
        if (c == 'x' || c == 'X') c = reader.Next();
    }

    for (; c != kConEof; c = reader.Next())
    {
        SInt32 digit = ConDigitValue(c);
        if (digit == kConNotADigit || digit >= base) break;

        *value = *value * base + digit;
        ++digits;
    }

    reader.Back(c);

    if (!digits) return reader.fFailed ? kConScanInputFailure : kConScanMismatch;

    return kConScanOk;
}

/// @brief Reads non-whitespace bytes into out (if given) and terminates it.
static ConScanResult ConScanString(SizeT width, Char* out)
{
    ConFieldReader reader = {width ? width : kConScanUnlimited, NO};
    SizeT          len    = 0;

    SInt32 c = reader.Next();
    for (; c != kConEof && !ConIsSpace(c); c = reader.Next())
    {
        if (out) out[len] = (Char)c;
        ++len;
    }

    reader.Back(c);

    if (!len) return kConScanInputFailure;
    if (out) out[len] = 0;

    return kConScanOk;
}

/// @brief Reads exactly count bytes, whitespace included, into out (if given).
static ConScanResult ConScanChars(SizeT count, Char* out)
{
    for (SizeT i = 0; i < count; ++i)
    {
        SInt32 c = ConReadByte(YES);
        if (c == kConEof) return kConScanInputFailure;

        if (out) out[i] = (Char)c;
    }

    return kConScanOk;
}

static ConScanResult ConScanNumber(Char conv, SizeT width, Bool suppress, va_list* args)
{
    ConScanResult result = ConSkipSpace();
    if (result != kConScanOk) return result;

    UInt64 value    = 0;
    Bool   negative = NO;
    SInt32 base     = conv == 'x' ? kConScanBase16 : kConScanBase10;

    result = ConScanInteger(width, base, &value, &negative);
    if (result != kConScanOk || suppress) return result;

    if (negative) value = 0 - value;

    if (conv == 'd')
        *va_arg(*args, SInt32*) = (SInt32)value;
    else
        *va_arg(*args, UInt32*) = (UInt32)value;

    return kConScanOk;
}

static ConScanResult ConScanConversion(Char conv, SizeT width, Bool suppress, va_list* args)
{
    switch (conv)
    {
    case 'd':
    case 'u':
    case 'x':
        return ConScanNumber(conv, width, suppress, args);
    case 's':
    {
        ConScanResult result = ConSkipSpace();
        if (result != kConScanOk) return result;

        return ConScanString(width, suppress ? nullptr : va_arg(*args, Char*));
    }
    case 'c':
        return ConScanChars(width ? width : 1, suppress ? nullptr : va_arg(*args, Char*));
    default:
        return kConScanMismatch;
    }
}

/// @return fields assigned, or kConEof if input failed before the first assignment.
IMPORT_C SInt32 cscanf(Char* fmt, ...)
{
    if (!fmt) return kConEof;

    va_list args;
    va_start(args, fmt);

    SInt32        assigned = 0;
    ConScanResult result   = kConScanOk;

    for (const Char* f = fmt; *f && result == kConScanOk; ++f)
    {
        if (ConIsSpace(*f))
        {
            result = ConSkipSpace();
            continue;
        }

        if (*f != '%')
        {
            result = ConMatchLiteral(*f);
            continue;
        }

        ++f;

        if (*f == '%')
        {
            result = ConMatchLiteral('%');
            continue;
        }

        Bool suppress = (*f == '*');
        if (suppress) ++f;

        SizeT width = 0;
        for (; *f >= '0' && *f <= '9'; ++f) width = width * kConScanBase10 + (*f - '0');

        if (!*f)
        {
            result = kConScanMismatch;
            break;
        }

        result = ConScanConversion(*f, width, suppress, &args);
        if (result == kConScanOk && !suppress) ++assigned;
    }

    va_end(args);

    if (result == kConScanInputFailure && !assigned) return kConEof;

    return assigned;
}

// END
