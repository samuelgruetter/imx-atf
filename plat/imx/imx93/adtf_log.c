/*
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

#include <arch_helpers.h>
#include <common/debug.h>
#include <lib/mmio.h>

#include "adtf_log.h"

#define ADTF_DESC_TYPE_MASK	ULL(0x3)
#define ADTF_DESC_TABLE		ULL(0x3)
#define ADTF_DESC_ADDR_MASK	ULL(0x0000fffffffff000)
/* A base table smaller than a page is aligned only to its own size. */
#define ADTF_TTBR_BADDR_MASK	ULL(0x0000fffffffffffe)

static void adtf_log_sysreg(const char *name, uint64_t value)
{
	NOTICE("ADTF-LOG SYSREG %s 0x%016llx\n", name,
	       (unsigned long long)value);
}

/*
 * Prints the non-zero descriptors of the translation table at table_pa,
 * which has num_entries entries at the given lookup level, and of all
 * tables it points to. The tables of TF-A are identity mapped, so they can
 * be read at their physical addresses.
 */
static void adtf_log_xlat_table(uint64_t table_pa, unsigned int level,
				unsigned int num_entries)
{
	unsigned int i;

	for (i = 0U; i < num_entries; i++) {
		uintptr_t desc_pa = (uintptr_t)(table_pa + 8U * i);
		uint64_t desc = mmio_read_64(desc_pa);

		if (desc == 0U) {
			continue;
		}
		NOTICE("ADTF-LOG XLAT 0x%08lx 0x%016llx\n", desc_pa,
		       (unsigned long long)desc);
		if (level < 3U &&
		    (desc & ADTF_DESC_TYPE_MASK) == ADTF_DESC_TABLE) {
			adtf_log_xlat_table(desc & ADTF_DESC_ADDR_MASK,
					    level + 1U, 512U);
		}
	}
}

void adtf_log_el3_mmu(void)
{
	uint64_t tcr = read_tcr_el3();
	unsigned int va_bits = 64U - (unsigned int)(tcr & 0x3fU);
	/* With 4KB pages, lookup level l resolves VA bits 12 + 9 * (3 - l). */
	unsigned int level = 3U - (va_bits - 12U - 1U) / 9U;
	unsigned int base_bits = va_bits - (12U + 9U * (3U - level));

	adtf_log_sysreg("CurrentEL", read_CurrentEl());
	adtf_log_sysreg("MPIDR_EL1", read_mpidr_el1());
	adtf_log_sysreg("SCTLR_EL3", read_sctlr_el3());
	adtf_log_sysreg("SCR_EL3", read_scr_el3());
	adtf_log_sysreg("TCR_EL3", tcr);
	adtf_log_sysreg("MAIR_EL3", read_mair_el3());
	adtf_log_sysreg("TTBR0_EL3", read_ttbr0_el3());
	adtf_log_sysreg("ID_AA64PFR0_EL1", read_id_aa64pfr0_el1());
	adtf_log_sysreg("ID_AA64MMFR0_EL1", read_id_aa64mmfr0_el1());
	adtf_log_sysreg("ID_AA64MMFR1_EL1", read_id_aa64mmfr1_el1());
	adtf_log_sysreg("ID_AA64MMFR2_EL1", read_id_aa64mmfr2_el1());

	NOTICE("ADTF-LOG XLAT-BASE level %u, %u entries\n", level,
	       1U << base_bits);
	adtf_log_xlat_table(read_ttbr0_el3() & ADTF_TTBR_BADDR_MASK, level,
			    1U << base_bits);
}
