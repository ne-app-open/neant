// SPDX-License-Identifier: Apache-2.0
// Copyright 2026, Amlal El Mahrouss (amlal@nekernel.org)
// Licensed under the Apache License, Version 2.0 (see LICENSE file)
// Official repository: https://github.com/ne-app-eu/src

#include <stdbool.h>
#include <Ne/Drivers/DDS.h>

static struct ddk_guard_type* kIrqGuard = NULL;

/// @todo AMLALE: Lock specific IRQs.

DDK_EXTERN void ddk_lock_irq(void) {
  if (!kIrqGuard) kIrqGuard = (struct ddk_guard_type*) kalloc(sizeof(struct ddk_guard_type));

  if (!kIrqGuard) ddk_sanity_check();

  // MUST_PASS(kIrqGuard);
  ddk_guard_zone(kIrqGuard);

#ifdef __NEOSKRNL__
  ke_call_dispatch("IrqLockInterrupts", 1, kIrqGuard, sizeof(struct ddk_guard_type));
#else
  ke_call_dispatch("RtlIrqLockInterrupts", 1, kIrqGuard, sizeof(struct ddk_guard_type));
#endif
}

/// @brief unlock interrupts, in other words resume them.
DDK_EXTERN void ddk_unlock_irq(void) {
  if (!kIrqGuard) return;

#ifdef __NEOSKRNL__
  ke_call_dispatch("IrqUnlockInterrupts", 1, 
    kIrqGuard, 
    sizeof(struct ddk_guard_type));
#else
  ke_call_dispatch("RtlIrqUnlockInterrupts", 1, 
    kIrqGuard, 
    sizeof(struct ddk_guard_type));
#endif
}

//////////////////////////////////////////////////////////////////////////////////////////

/// @brief LockAt IRQ APIs

//////////////////////////////////////////////////////////////////////////////////////////

DDK_EXTERN void ddk_lock_irq_at(const int32_t irq) {
  if (!kIrqGuard) kIrqGuard = (struct ddk_guard_type*) kalloc(sizeof(struct ddk_guard_type));

  if (!kIrqGuard) ddk_sanity_check();

  // MUST_PASS(kIrqGuard);
  ddk_guard_zone(kIrqGuard);

  struct ddk_unlock_info {
    struct ddk_guard_type* guard__;
    int32_t irq__;
  } info;

  info.guard__ = kIrqGuard;
  info.irq__ = irq;

  ke_call_dispatch("IrqLockInterruptsAt", 1, 
    &info, 
    sizeof(struct ddk_unlock_info));
}

/// @brief unlock interrupts, in other words resume them.
DDK_EXTERN void ddk_unlock_irq_at(const int32_t irq) {
  if (!kIrqGuard) return;

  struct ddk_unlock_info {
    struct ddk_guard_type* guard__;
    int32_t irq__;
  } info;

  info.guard__ = kIrqGuard;
  info.irq__ = irq;

  ke_call_dispatch("IrqUnlockInterruptsAt", 1, 
    &info, 
    sizeof(struct ddk_unlock_info));
}

// EOF
