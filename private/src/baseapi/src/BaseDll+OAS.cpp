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

namespace Details {
/// @brief OpenSocket internal param struct for this unit.
struct IOASSocketParams _FINAL {
  SInt32       f_Magic{};
  SInt32       f_Type{};
  SInt32       f_Flags{};
  OpenSocketT  f_Socket{};
  MultiplexerT f_MPParent{};
};

typedef IOASSocketParams* IOASSocketParamsPtr;
typedef IOASSocketParams& IOASSocketParamsRef;

///////////////////////////////////////////////////////////////////////////////////////////

/// @brief Stream creation contracts.
OpenSocketT OsCreateStream(Void) {
  return nesys_syscall_arg_1(nesys_hash_64("_OsCreateStream"));
}

MultiplexerT OsCreateStreamMP(Void) {
  return nesys_syscall_arg_1(nesys_hash_64("_OsCreateStreamMP"));
}

/// @brief Stream close contract.
Void OsCloseStream(VoidPtr s1, SInt32 s2) {
  nesys_syscall_arg_3(nesys_hash_64("_OsCreateStream"), s1, &s2);
}

IOASSocketParams* OsGetSocketParams() {
	return (IOASSocketParams*)nesys_syscall_arg_1(nesys_hash_64("CurrentSocketParams"));
}
}  // namespace Details

///////////////////////////////////////////////////////////////////////////////////////////

/// @brief Stream creation contracts.
IMPORT_C OpenSocketT OsCreateStream(Void) {
  return Details::OsCreateStream();
}

IMPORT_C MultiplexerT OsCreateStreamMP(Void) {
  return Details::OsCreateStreamMP();
}

/// @brief Stream close contract.
IMPORT_C Void OsCloseStream(VoidPtr p, SInt32 f) {
  Details::OsCloseStream(p, f);
}

// EOF
