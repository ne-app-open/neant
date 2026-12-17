// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <NullSrvKit/Defines.h>

SInt32 main(SInt32 argc, Char** argv) {
  LIBSYS_UNUSED(argc);
  LIBSYS_UNUSED(argv);

  auto ret = kErrorSuccess;
  PrintOut(nullptr, 
    "This server is a stub, please read the SDK at ne-app.eu for more information.");
  return ret;
}

// END
