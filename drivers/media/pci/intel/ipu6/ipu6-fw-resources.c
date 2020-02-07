// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2015 - 2019 Intel Corporation

#include <linux/err.h>
#include <linux/string.h>

#include "ipu-psys.h"
#include "ipu-fw-psys.h"

#if defined(CONFIG_VIDEO_INTEL_IPU6)
/* resources table */

/*
 * Cell types by cell IDs
 */
const u8 ipu_fw_psys_cell_types[IPU_FW_PSYS_N_CELL_ID] = {
	IPU_FW_PSYS_SP_CTRL_TYPE_ID,
	IPU_FW_PSYS_VP_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_OSA_TYPE_ID,
	IPU_FW_PSYS_ACC_OSA_TYPE_ID,
	IPU_FW_PSYS_ACC_OSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_PSA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* X2B_MD */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* ICA_MEDIUM */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* X2B_SVE_RGBIR */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* PAF */
	IPU_FW_PSYS_GDC_TYPE_ID,
	IPU_FW_PSYS_TNR_TYPE_ID,
};

const u16 ipu_fw_num_dev_channels[IPU_FW_PSYS_N_DEV_CHN_ID] = {
	IPU_FW_PSYS_DEV_CHN_DMA_EXT0_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_EXT1_READ_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_EXT1_WRITE_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_INTERNAL_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_ISA_MAX_SIZE,
};

const u16 ipu_fw_psys_mem_size[IPU_FW_PSYS_N_MEM_ID] = {
	IPU_FW_PSYS_VMEM0_MAX_SIZE,
	IPU_FW_PSYS_TRANSFER_VMEM0_MAX_SIZE,
	IPU_FW_PSYS_TRANSFER_VMEM1_MAX_SIZE,
	IPU_FW_PSYS_LB_VMEM_MAX_SIZE,
	IPU_FW_PSYS_BAMEM0_MAX_SIZE,
	IPU_FW_PSYS_DMEM0_MAX_SIZE,
	IPU_FW_PSYS_DMEM1_MAX_SIZE,
	IPU_FW_PSYS_DMEM2_MAX_SIZE,
	IPU_FW_PSYS_DMEM3_MAX_SIZE,
	IPU_FW_PSYS_PMEM0_MAX_SIZE
};

const u16 ipu_fw_psys_dfms[IPU_FW_PSYS_N_DEV_DFM_ID] = {
	IPU_FW_PSYS_DEV_DFM_BB_FULL_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_BB_EMPTY_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_ISL_FULL_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_ISL_EMPTY_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_LB_FULL_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_LB_EMPTY_PORT_ID_MAX_SIZE,
};

const u8
ipu_fw_psys_cell_mem[IPU_FW_PSYS_N_CELL_ID][IPU_FW_PSYS_N_MEM_TYPE_ID] = {
	{
		/* IPU_FW_PSYS_SP0_ID */
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_DMEM0_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_SP1_ID */
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_DMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_VP0_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_DMEM3_ID,
		IPU_FW_PSYS_VMEM0_ID,
		IPU_FW_PSYS_BAMEM0_ID,
		IPU_FW_PSYS_PMEM0_ID,
	},
	{
		/* IPU_FW_PSYS_ACC1_ID BNLM */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC2_ID DM */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC3_ID ACM */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC4_ID GTC YUV1 */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC5_ID OFS pin main */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC6_ID OFS pin display */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC7_ID OFS pin pp */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC8_ID GAMMASTAR */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC9_ID GLTM */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ACC10_ID XNR */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_ICA_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_LSC_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_DPC_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_SIS_A_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_SIS_B_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_B2B_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_B2R_ID and ISA_R2I_SIE */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_R2I_DS_A_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_R2I_DS_B_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_AWB_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_AE_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_AF_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_DOL_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_X2B_MD_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_ICA_MEDIUM_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_X2B_SVE_RGBIR_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_ISA_PAF_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_BB_ACC_GDC0_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{
		/* IPU_FW_PSYS_BB_ACC_TNR_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_TRANSFER_VMEM1_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	}
};
#elif defined(CONFIG_VIDEO_INTEL_IPU6SE)
/* resources table */

/*
 * Cell types by cell IDs
 */
const u8 ipu_fw_psys_cell_types[IPU_FW_PSYS_N_CELL_ID] = {
	IPU_FW_PSYS_SP_CTRL_TYPE_ID,
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_ICA_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_LSC_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_DPC_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_B2B_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_BNLM_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_DM_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_R2I_SIE_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_R2I_DS_A_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_R2I_DS_B_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_AWB_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_AE_ID */
	IPU_FW_PSYS_ACC_ISA_TYPE_ID, /* IPU_FW_PSYS_ISA_AF_ID*/
	IPU_FW_PSYS_ACC_ISA_TYPE_ID  /* PAF */
};

const u16 ipu_fw_num_dev_channels[IPU_FW_PSYS_N_DEV_CHN_ID] = {
	IPU_FW_PSYS_DEV_CHN_DMA_EXT0_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_EXT1_READ_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_EXT1_WRITE_MAX_SIZE,
	IPU_FW_PSYS_DEV_CHN_DMA_ISA_MAX_SIZE,
};

const u16 ipu_fw_psys_mem_size[IPU_FW_PSYS_N_MEM_ID] = {
	IPU_FW_PSYS_TRANSFER_VMEM0_MAX_SIZE,
	IPU_FW_PSYS_LB_VMEM_MAX_SIZE,
	IPU_FW_PSYS_DMEM0_MAX_SIZE,
	IPU_FW_PSYS_DMEM1_MAX_SIZE
};

const u16 ipu_fw_psys_dfms[IPU_FW_PSYS_N_DEV_DFM_ID] = {
	IPU_FW_PSYS_DEV_DFM_ISL_FULL_PORT_ID_MAX_SIZE,
	IPU_FW_PSYS_DEV_DFM_ISL_EMPTY_PORT_ID_MAX_SIZE
};

const u8
ipu_fw_psys_cell_mem[IPU_FW_PSYS_N_CELL_ID][IPU_FW_PSYS_N_MEM_TYPE_ID] = {
	{ /* IPU_FW_PSYS_SP0_ID */
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_DMEM0_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_ICA_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_LSC_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_DPC_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_B2B_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},

	{ /* IPU_FW_PSYS_ISA_BNLM_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_DM_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_R2I_SIE_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_R2I_DS_A_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_R2I_DS_B_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_AWB_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_AE_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_AF_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	},
	{ /* IPU_FW_PSYS_ISA_PAF_ID */
		IPU_FW_PSYS_TRANSFER_VMEM0_ID,
		IPU_FW_PSYS_LB_VMEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
		IPU_FW_PSYS_N_MEM_ID,
	}
};
#endif

static const struct ipu_fw_resource_definitions default_defs = {
	.cells = ipu_fw_psys_cell_types,
	.num_cells = IPU_FW_PSYS_N_CELL_ID,
	.num_cells_type = IPU_FW_PSYS_N_CELL_TYPE_ID,

	.dev_channels = ipu_fw_num_dev_channels,
	.num_dev_channels = IPU_FW_PSYS_N_DEV_CHN_ID,

	.num_ext_mem_types = IPU_FW_PSYS_N_DATA_MEM_TYPE_ID,
	.num_ext_mem_ids = IPU_FW_PSYS_N_MEM_ID,
	.ext_mem_ids = ipu_fw_psys_mem_size,

	.num_dfm_ids = IPU_FW_PSYS_N_DEV_DFM_ID,

	.dfms = ipu_fw_psys_dfms,

	.cell_mem_row = IPU_FW_PSYS_N_MEM_TYPE_ID,
	.cell_mem = &ipu_fw_psys_cell_mem[0][0],
};

const struct ipu_fw_resource_definitions *res_defs = &default_defs;

/********** Generic resource handling **********/

/*
 * Extension library gives byte offsets to its internal structures.
 * use those offsets to update fields. Without extension lib access
 * structures directly.
 */
int ipu_fw_psys_set_process_cell_id(struct ipu_fw_psys_process *ptr, u8 index,
				    u8 value)
{
	struct ipu_fw_psys_process_group *parent =
		(struct ipu_fw_psys_process_group *)((char *)ptr +
						      ptr->parent_offset);

	ptr->cells[index] = value;
	parent->resource_bitmap |= 1 << value;

	return 0;
}

u8 ipu_fw_psys_get_process_cell_id(struct ipu_fw_psys_process *ptr, u8 index)
{
	return ptr->cells[index];
}

int ipu_fw_psys_clear_process_cell(struct ipu_fw_psys_process *ptr)
{
	struct ipu_fw_psys_process_group *parent;
	u8 cell_id = ipu_fw_psys_get_process_cell_id(ptr, 0);
	int retval = -1;

	parent = (struct ipu_fw_psys_process_group *)((char *)ptr +
						       ptr->parent_offset);
	if ((1 << cell_id) != 0 &&
	    ((1 << cell_id) & parent->resource_bitmap)) {
		ipu_fw_psys_set_process_cell_id(ptr, 0, IPU_FW_PSYS_N_CELL_ID);
		parent->resource_bitmap &= ~(1 << cell_id);
		retval = 0;
	}

	return retval;
}

int ipu_fw_psys_set_proc_dev_chn(struct ipu_fw_psys_process *ptr, u16 offset,
				 u16 value)
{
	struct ipu_fw_psys_process_ext *pm_ext;
	u8 ps_ext_offset;

	ps_ext_offset = ptr->process_extension_offset;
	if (!ps_ext_offset)
		return -EINVAL;

	pm_ext = (struct ipu_fw_psys_process_ext *)((u8 *)ptr + ps_ext_offset);

	pm_ext->dev_chn_offset[offset] = value;

	return 0;
}

int ipu_fw_psys_set_proc_dfm_bitmap(struct ipu_fw_psys_process *ptr,
				    u16 id, u32 bitmap,
				    u32 active_bitmap)
{
	struct ipu_fw_psys_process_ext *pm_ext;
	u8 ps_ext_offset;

	ps_ext_offset = ptr->process_extension_offset;
	if (!ps_ext_offset)
		return -EINVAL;

	pm_ext = (struct ipu_fw_psys_process_ext *)((u8 *)ptr + ps_ext_offset);

	pm_ext->dfm_port_bitmap[id] = bitmap;
	pm_ext->dfm_active_port_bitmap[id] = active_bitmap;

	return 0;
}

int ipu_fw_psys_set_process_ext_mem(struct ipu_fw_psys_process *ptr,
				    u16 type_id, u16 mem_id, u16 offset)
{
	struct ipu_fw_psys_process_ext *pm_ext;
	u8 ps_ext_offset;

	ps_ext_offset = ptr->process_extension_offset;
	if (!ps_ext_offset)
		return -EINVAL;

	pm_ext = (struct ipu_fw_psys_process_ext *)((u8 *)ptr + ps_ext_offset);

	pm_ext->ext_mem_offset[type_id] = offset;
	pm_ext->ext_mem_id[type_id] = mem_id;

	return 0;
}

static struct ipu_fw_psys_program_manifest *
get_program_manifest(const struct ipu_fw_psys_program_group_manifest *manifest,
		     const unsigned int program_index)
{
	struct ipu_fw_psys_program_manifest *prg_manifest_base;
	u8 *program_manifest = NULL;
	u8 program_count;
	unsigned int i;

	program_count = manifest->program_count;

	prg_manifest_base = (struct ipu_fw_psys_program_manifest *)
		((char *)manifest + manifest->program_manifest_offset);
	if (program_index < program_count) {
		program_manifest = (u8 *)prg_manifest_base;
		for (i = 0; i < program_index; i++)
			program_manifest +=
				((struct ipu_fw_psys_program_manifest *)
				 program_manifest)->size;
	}

	return (struct ipu_fw_psys_program_manifest *)program_manifest;
}

int ipu_fw_psys_get_program_manifest_by_process(
	struct ipu_fw_generic_program_manifest *gen_pm,
	const struct ipu_fw_psys_program_group_manifest *pg_manifest,
	struct ipu_fw_psys_process *process)
{
	u32 program_id = process->program_idx;
	struct ipu_fw_psys_program_manifest *pm;
	struct ipu_fw_psys_program_manifest_ext *pm_ext;

	pm = get_program_manifest(pg_manifest, program_id);

	if (!pm)
		return -ENOENT;

	if (pm->program_extension_offset) {
		pm_ext = (struct ipu_fw_psys_program_manifest_ext *)
			((u8 *)pm + pm->program_extension_offset);

		gen_pm->dev_chn_size = pm_ext->dev_chn_size;
		gen_pm->dev_chn_offset = pm_ext->dev_chn_offset;
		gen_pm->ext_mem_size = pm_ext->ext_mem_size;
		gen_pm->ext_mem_offset = (u16 *)pm_ext->ext_mem_offset;
		gen_pm->is_dfm_relocatable = pm_ext->is_dfm_relocatable;
		gen_pm->dfm_port_bitmap = pm_ext->dfm_port_bitmap;
		gen_pm->dfm_active_port_bitmap =
			pm_ext->dfm_active_port_bitmap;
	}

	memcpy(gen_pm->cells, pm->cells, sizeof(pm->cells));
	gen_pm->cell_id = pm->cells[0];
	gen_pm->cell_type_id = pm->cell_type_id;

	return 0;
}
