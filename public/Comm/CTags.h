// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Ne.app, all rights reserved.

#pragma once

/// AUTHOR: Amlal El Mahrouss.
/// BRIEF: Internal Class Tags API for NeANT.

#include <Ne/OS.h>
#include <Ne/System/CAS.h>

#ifndef _CTAGS_API
#define _CTAGS_API 202701
#endif

#ifdef __cplusplus

inline UInt32 constexpr kTagLen = 128;

struct TagManifest_ final
{
  Char f_TagName[kTagLen]{};
  SizeT f_TagOff{};
  SizeT f_TagFlags{};
  SizeT f_TagSz{};
};

#else

#ifndef NE_TAG_LEN
#define NE_TAG_LEN (128)
#endif

struct TagManifest_
{
  Char f_TagName[NE_TAG_LEN];
  SizeT f_TagOff;
  SizeT f_TagFlags;
  SizeT f_TagSz;
};

#endif

typedef TagManifest_ TagManifest1;
typedef TagManifest_ ITagManifest1;

// EOF
