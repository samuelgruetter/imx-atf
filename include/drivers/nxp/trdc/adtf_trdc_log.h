/*
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Logging for ADTF_TRDC_LOG=1: every mmio_write_32 of the file that
 * includes this header (after lib/mmio.h) is printed as
 *
 *   NOTICE:  ADTF-LOG W32 <address> <value>
 *
 * before it is done, so that the TRDC configuration that TF-A writes can be
 * replayed in a model of the SoC.
 */

#ifndef ADTF_TRDC_LOG_H
#define ADTF_TRDC_LOG_H

#include <stdint.h>

#include <common/debug.h>
#include <lib/mmio.h>

static inline void adtf_logged_mmio_write_32(uintptr_t addr, uint32_t value)
{
	NOTICE("ADTF-LOG W32 0x%08lx 0x%08x\n", addr, value);
	mmio_write_32(addr, value);
}

#define mmio_write_32 adtf_logged_mmio_write_32

#endif /* ADTF_TRDC_LOG_H */
