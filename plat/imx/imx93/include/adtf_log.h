/*
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef ADTF_LOG_H
#define ADTF_LOG_H

/*
 * Prints the EL3 translation regime that TF-A has just enabled: the system
 * registers that a model of the MMU needs, and all non-zero descriptors of
 * the translation tables, as "ADTF-LOG SYSREG <name> <value>" and
 * "ADTF-LOG XLAT <descriptor address> <descriptor>" lines. Only used with
 * ADTF_TRDC_LOG=1.
 */
void adtf_log_el3_mmu(void);

#endif /* ADTF_LOG_H */
