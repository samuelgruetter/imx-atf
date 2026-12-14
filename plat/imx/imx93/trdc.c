/*
 * Copyright 2022-2023 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>

#include <common/bl_common.h>
#include <common/debug.h>
#include <lib/mmio.h>
#include <platform_def.h>
#if ADTF_TRDC_LOG
#include <drivers/nxp/trdc/adtf_trdc_log.h>
#endif

#include "trdc_config.h"

#define BLK_CTRL_NS_ANOMIX_BASE  0x44210000

#define ELE_MU_RSR	(S400_MU_BASE + 0x12c)
#define ELE_MU_TRx(i)	(S400_MU_BASE + 0x200 + (i) * 4)
#define ELE_MU_RRx(i)	(S400_MU_BASE + 0x280 + (i) * 4)
#define ELE_READ_FUSE_REQ	U(0x17970206)

struct trdc_mgr_info trdc_mgr_blks[] = {
	{ TRDC_A_BASE, 0, 0, 39, 40 },
	{ TRDC_W_BASE, 0, 0, 70, 71 },
	{ TRDC_W_BASE, 1, 0, 1, 2 },
	{ TRDC_N_BASE, 0, 1, 1, 2 },
};

unsigned int trdc_mgr_num = ARRAY_SIZE(trdc_mgr_blks);

struct trdc_config_info trdc_cfg_info[] = {
	{	TRDC_A_BASE,
		trdc_a_mbc_glbac, ARRAY_SIZE(trdc_a_mbc_glbac),
		trdc_a_mbc, ARRAY_SIZE(trdc_a_mbc),
		trdc_a_mrc_glbac, ARRAY_SIZE(trdc_a_mrc_glbac),
		trdc_a_mrc, ARRAY_SIZE(trdc_a_mrc)
	}, /* TRDC_A */
	{	TRDC_W_BASE,
		trdc_w_mbc_glbac, ARRAY_SIZE(trdc_w_mbc_glbac),
		trdc_w_mbc, ARRAY_SIZE(trdc_w_mbc),
		trdc_w_mrc_glbac, ARRAY_SIZE(trdc_w_mrc_glbac),
		trdc_w_mrc, ARRAY_SIZE(trdc_w_mrc)
	}, /* TRDC_W */
	{	TRDC_N_BASE,
		trdc_n_mbc_glbac, ARRAY_SIZE(trdc_n_mbc_glbac),
		trdc_n_mbc, ARRAY_SIZE(trdc_n_mbc),
		trdc_n_mrc_glbac, ARRAY_SIZE(trdc_n_mrc_glbac),
		trdc_n_mrc, ARRAY_SIZE(trdc_n_mrc)
	}, /* TRDC_N */
};

struct trdc_fused_module_info fuse_info[] = {
	{ 0x49010000, 19, 13, 1, 2, 16, 1 }, /* NPU, NICMIX, MBC1, MEM2, slot 16 */
	{ 0x49010000, 19, 13, 1, 3, 16, 1 }, /* NPU, NICMIX, MBC1, MEM3, slot 16 */
	{ 0x44270000, 19, 30, 0, 0, 58, 1 }, /* FLEXCAN1, AONMIX, MBC0, MEM0, slot 58 */
	{ 0x42460000, 19, 31, 0, 0, 91, 1 }, /* FLEXCAN2, WAKEUPMIX, MBC0, MEM0, slot 91 */
	{ 0x49010000, 20, 3, 0, 3, 16, 16 }, /* USB1, NICMIX, MBC0, MEM3, slot 16-31 */
	{ 0x49010000, 20, 4, 0, 3, 32, 16 }, /* USB2, NICMIX, MBC0, MEM3, slot 32-47 */
	{ 0x42460000, 20, 5, 1, 0, 9, 1   }, /* ENET1 (FEC), WAKEUPMIX, MBC1, MEM0, slot 9 */
	{ 0x42460000, 20, 6, 1, 0, 10, 1  }, /* ENET2 (eQOS), WAKEUPMIX, MBC1, MEM0, slot 10 */
	{ 0x49010000, 20, 10, 0, 2, 34, 1 }, /* PXP, NICMIX, MBC0, MEM2, slot 34 */
	{ 0x49010000, 20, 17, 0, 2, 32, 1 }, /* MIPI CSI NICMIX, MBC0, MEM2, slot 32 */
	{ 0x49010000, 20, 19, 0, 2, 33, 1 }, /* MIPI DSI NICMIX, MBC0, MEM2, slot 33 */
	{ 0x44270000, 21, 7, 0, 0, 83, 1  }, /* ADC1 AONMIX, MBC0, MEM0, slot 83 */
};

struct trdc_fuse_data fuse_data[] = {
	{ 19, 0 },
	{ 20, 0 },
	{ 21, 0 },
};

static uint32_t ele_read_common_fuse(uint32_t fuse_id)
{
	uint32_t msg, resp, val = 0;

	mmio_write_32(ELE_MU_TRx(0), ELE_READ_FUSE_REQ);
	mmio_write_32(ELE_MU_TRx(1), fuse_id);

	do {
		resp = mmio_read_32(ELE_MU_RSR);
	} while ((resp & 0x3) != 0x3);

	msg = mmio_read_32(ELE_MU_RRx(0));
	resp = mmio_read_32(ELE_MU_RRx(1));

	if ((resp & 0xff) == 0xd6)
		val = mmio_read_32(ELE_MU_RRx(2));

	VERBOSE("resp %x; %x; %x", msg, resp, val);

	return val;
}

static void trdc_fuse_init(void)
{
	uint32_t val, i;

	val = mmio_read_32(BLK_CTRL_NS_ANOMIX_BASE + 0x28);
	for (i = 0; i < ARRAY_SIZE(fuse_data); i++) {
		if (val & BIT(0)) /* OSCCA enabled */
			fuse_data[i].value = ele_read_common_fuse(fuse_data[i].fsb_index);
		else
			fuse_data[i].value = mmio_read_32(FSB_BASE + FSB_SHADOW_OFF
				+ (fuse_data[i].fsb_index << 2));
	}
}

uint32_t trdc_fuse_read(uint8_t word_index)
{
	uint32_t i;

	for (i = 0; i < ARRAY_SIZE(fuse_data); i++) {
		if (fuse_data[i].fsb_index == word_index)
			return fuse_data[i].value;
	}

	return 0;
}

/*
 * Domain IDs whose DRAM regions are logged: the Cortex-A55 cores (3), and
 * the DMA masters uSDHC1 (5), uSDHC2 (6), eDMA (7), "SoC masters" (10)
 * and USB (11), as in the comments of trdc_config.h.
 */
static const uint32_t trdc_log_dram_dids[] = { 3U, 5U, 6U, 7U, 10U, 11U };

static const char *const trdc_cfg_names[] = {
	"TRDC_A (AONMIX)", "TRDC_W (WAKEUPMIX)", "TRDC_N (NICMIX)",
};

/*
 * Base address of memory region checker (MRC) mrc_x of a TRDC, laid out
 * as in drivers/nxp/trdc/imx_trdc.c: all memory block checkers (MBCs)
 * first, 0x2000 bytes each, then the MRCs, 0x1000 bytes each.
 */
static uintptr_t trdc_log_mrc_base(uintptr_t trdc_base, uint32_t mrc_x)
{
	uint32_t hwcfg0 = mmio_read_32(trdc_base +
		offsetof(struct trdc_mgr, trdc_hwcfg0));

	return trdc_base + 0x10000 + 0x2000 * MBC_NUM(hwcfg0) +
		0x1000 * mrc_x;
}

/*
 * Prints the regions that MRC mrc_x of a TRDC has for domain did, as read
 * back from the hardware: address range, whether non-secure accesses are
 * allowed, and the global access control (GLBAC) they use, with its lock
 * bit.
 */
static void trdc_log_mrc_regions(const char *name, uintptr_t trdc_base,
				 uint32_t mrc_x, uint32_t did)
{
	uintptr_t mrc = trdc_log_mrc_base(trdc_base, mrc_x);
	struct mrc_rgn_dom *dom0 = (struct mrc_rgn_dom *)mrc;
	struct mrc_rgn_dom *dom = &((struct mrc_rgn_dom *)mrc)[did];
	uint32_t rgn_num = MRC_RGN_NUM(mmio_read_32(
		(uintptr_t)&dom0->mrc_glbcfg[0]));
	uint32_t r;

	for (r = 0U; r < rgn_num && r < MRC_REG_ALL; r++) {
		uint32_t w0 = mmio_read_32(
			(uintptr_t)&dom->rgn_desc_words[r][0]);
		uint32_t w1 = mmio_read_32(
			(uintptr_t)&dom->rgn_desc_words[r][1]);
		uint32_t glbac_id = w0 & 0x7U;
		uint32_t glbac = mmio_read_32(
			(uintptr_t)&dom0->memn_glbac[glbac_id]);

		if ((w1 & 0x1U) == 0U) {
			continue;
		}
		NOTICE("TRDC: %s MRC%u DID%u region %u: 0x%08x-0x%08x, %s, "
		       "GLBAC%u = 0x%08x%s\n", name, mrc_x, did, r,
		       w0 & ~0x3fffU, (w1 & ~0x3fffU) | 0x3fffU,
		       (w1 & 0x10U) != 0U ? "non-secure allowed" :
		       "secure only", glbac_id, glbac & GLBAC_SETTING_MASK,
		       (glbac & GLBAC_LOCK_MASK) != 0U ? " (locked)" : "");
	}
}

/* Prints a summary of the final TRDC setup, as read back from hardware. */
static void trdc_log_summary(void)
{
	unsigned int i;

	for (i = 0U; i < ARRAY_SIZE(trdc_cfg_info); i++) {
		uintptr_t base = trdc_cfg_info[i].trdc_base;
		uint32_t cr = mmio_read_32(base +
			offsetof(struct trdc_mgr, trdc_cr));
		uint32_t hwcfg0 = mmio_read_32(base +
			offsetof(struct trdc_mgr, trdc_hwcfg0));

		NOTICE("TRDC: %s at 0x%lx: %u MBCs (%s), %u MRCs (%s), "
		       "%u MBC and %u MRC config entries\n",
		       trdc_cfg_names[i], base,
		       MBC_NUM(hwcfg0), (cr & BIT(14)) != 0U ? "on" : "off",
		       MRC_NUM(hwcfg0), (cr & BIT(15)) != 0U ? "on" : "off",
		       trdc_cfg_info[i].num_mbc_cfg,
		       trdc_cfg_info[i].num_mrc_cfg);
	}

	NOTICE("TRDC: DRAM regions: %s\n", ADTF_TRDC_DRAM_SPLIT ?
	       "ADTF split (Linux, TF-A, shared)" : "NXP original");

	/* The DRAM, as seen by the Cortex-A55 cores and the DMA masters. */
	for (i = 0U; i < ARRAY_SIZE(trdc_log_dram_dids); i++) {
		trdc_log_mrc_regions(trdc_cfg_names[2], TRDC_N_BASE, 0U,
				     trdc_log_dram_dids[i]);
	}
}

void trdc_config(void)
{
	unsigned int i;

	trdc_fuse_init();

	if (ADTF_TRDC_LOG) {
		NOTICE("ADTF-LOG TRDC-BEGIN\n");
	}

	/* Set MTR to DID1 */
	trdc_mda_set_noncpu(TRDC_A_BASE, 4, false, 0x2, 0x2, 0x1, false);

	/* Set M33 to DID2*/
	trdc_mda_set_cpu(TRDC_A_BASE, 1, 0, 0x2, 0x0, 0x2, 0x0, 0x0, 0x0, false);

	/* Configure the access permission for TRDC MGR and MC slots */
	for (i = 0U; i < ARRAY_SIZE(trdc_mgr_blks); i++) {
		trdc_mgr_mbc_setup(&trdc_mgr_blks[i]);
	}

	/* Configure TRDC user settings from config table */
	for (i = 0U; i < ARRAY_SIZE(trdc_cfg_info); i++) {
		trdc_setup(&trdc_cfg_info[i]);
	}

	/* Configure the access permission for fused slots */
	for (i = 0; i < ARRAY_SIZE(fuse_info); i++) {
		trdc_mgr_fused_slot_setup(&fuse_info[i]);
	}

	/* Try to lock up TRDC MBC/MRC according to user settings from config table */
	for (i = 0; i < ARRAY_SIZE(trdc_cfg_info); i++) {
		trdc_try_lockup(&trdc_cfg_info[i]);
	}

	if (ADTF_TRDC_LOG) {
		NOTICE("ADTF-LOG TRDC-END\n");
	}

	trdc_log_summary();

	NOTICE("TRDC init done\n");
}

/*wakeup mix TRDC init */
void trdc_w_reinit(void)
{
	unsigned int i;

	/* config the access permission for the TRDC_W MGR and MC slot */
	trdc_mgr_mbc_setup(&trdc_mgr_blks[1]);

	trdc_mgr_mbc_setup(&trdc_mgr_blks[2]);

	/* config the TRDC user settting from the config table */
	trdc_setup(&trdc_cfg_info[1]);

	/* Configure the access permission for fused slots in wakeupmix TRDC */
	for (i = 0; i < ARRAY_SIZE(fuse_info); i++) {
		if (fuse_info[i].trdc_base == 0x42460000)
			trdc_mgr_fused_slot_setup(&fuse_info[i]);
	}

	/* Try to lock up TRDC MBC/MRC according to user settings from config table */
	trdc_try_lockup(&trdc_cfg_info[1]);
}

/*nic mix TRDC init */
void trdc_n_reinit(void)
{
	unsigned int i;

	/* config the access permission for the TRDC_N MGR and MC slot */
	trdc_mgr_mbc_setup(&trdc_mgr_blks[3]);

	/* config the TRDC user settting from the config table */
	trdc_setup(&trdc_cfg_info[2]);

	/* Configure the access permission for fused slots in nicmix TRDC */
	for (i = 0; i < ARRAY_SIZE(fuse_info); i++) {
		if (fuse_info[i].trdc_base == 0x49010000)
			trdc_mgr_fused_slot_setup(&fuse_info[i]);
	}

	/* Try to lock up TRDC MBC/MRC according to user settings from config table */
	trdc_try_lockup(&trdc_cfg_info[2]);
}
