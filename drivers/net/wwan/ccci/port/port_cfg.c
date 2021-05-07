// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include "../ccci_core/ccci_config.h"
#include "../hif/ccci_hif.h"
#include "port_cfg.h"
#include "ccci_port.h"

#define DATA_AT_CMD_Q	5

static struct port_t md1_ccci_ports[] = {
	{CCCI_UART2_TX, CCCI_UART2_RX, DATA_AT_CMD_Q, DATA_AT_CMD_Q, 0xFF,
	 0xFF, HIF_PATH_CTRL, PORT_F_WITH_CHAR_NODE, &tty_port_ops, 0, "ttyC0",},
	{CCCI_MD_LOG_TX, CCCI_MD_LOG_RX, 7, 7, 7, 7, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 2, "ttyCMdLog",},
	{CCCI_LB_IT_TX, CCCI_LB_IT_RX, 0, 0, 0xFF, 0xFF, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 3, "ccci_lb_it",},
	{CCCI_MIPC_TX, CCCI_MIPC_RX, 2, 2, 0, 0, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &tty_port_ops, 1, "ttyCMIPC0",},
	{CCCI_SAP_LBIT_TX, CCCI_SAP_LBIT_RX, 0, 0, 0, 0, HIF_PATH_CTRL_1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 5, "ccci_sap_lb_it",},
	{CCCI_SAP_GNSS_TX, CCCI_SAP_GNSS_RX, 0, 0, 0, 0, HIF_PATH_CTRL_1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 6, "ccci_sap_gnss",},
	{CCCI_SAP_META_TX, CCCI_SAP_META_RX, 1, 1, 0, 0, HIF_PATH_CTRL_1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 7, "ccci_sap_meta",},
	{CCCI_SAP_LOG_TX, CCCI_SAP_LOG_RX, 2, 2, 0, 0, HIF_PATH_CTRL_1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 8, "ccci_sap_log",},
	{CCCI_SAP_ADB_TX, CCCI_SAP_ADB_RX, 3, 3, 0, 0, HIF_PATH_CTRL_1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 9, "ccci_sap_adb",},
	{CCCI_MBIM_TX, CCCI_MBIM_RX, 2, 2, 0, 0, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 10, "ttyCMBIM0",},
	{CCCI_UART1_TX, CCCI_UART1_RX, 1, 1, 1, 1, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 11, "ttyCMdMeta",},
	{CCCI_SAP_MINIDUMP_NOTIFY_TX, CCCI_SAP_MINIDUMP_NOTIFY_RX, 5, 5, 0xFF,
	 0xFF, HIF_PATH_CTRL_1, 0, &char_port_ops, 12, DEVICE_MINIDUMP_NOTIFY_PORT_NAME,},
	{CCCI_DSS0_TX, CCCI_DSS0_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 13, "ttyCMBIMDSS0",},
	{CCCI_DSS1_TX, CCCI_DSS1_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 14, "ttyCMBIMDSS1",},
	{CCCI_DSS2_TX, CCCI_DSS2_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 15, "ttyCMBIMDSS2",},
	{CCCI_DSS3_TX, CCCI_DSS3_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 16, "ttyCMBIMDSS3",},
	{CCCI_DSS4_TX, CCCI_DSS4_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 17, "ttyCMBIMDSS4",},
	{CCCI_DSS5_TX, CCCI_DSS5_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 18, "ttyCMBIMDSS5",},
	{CCCI_DSS6_TX, CCCI_DSS6_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 19, "ttyCMBIMDSS6",},
	{CCCI_DSS7_TX, CCCI_DSS7_RX, 3, 3, 3, 3, HIF_PATH_CTRL,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 20, "ttyCMBIMDSS7",},
	{CCCI_CONTROL_TX, CCCI_CONTROL_RX, 0, 0, 0, 0, HIF_PATH_CTRL,
	 0, &ctl_port_ops, 0xFF, "ccci_ctrl",},
	{CCCI_STATUS_TX, CCCI_STATUS_RX, 0, 0, 0, 0, HIF_PATH_CTRL,
	 0, &poller_port_ops, 0xFF, "ccci_poll",},
	{CCCI_SAP_CONTROL_TX, CCCI_SAP_CONTROL_RX, 0, 0, 0, 0, HIF_PATH_CTRL_1,
	 0, &ctl_port_ops, 0xFF, "ccci_sap_ctrl",},
};

static struct port_t md1_ccci_early_ports[] = {
	{0xFFFF, 0xFFFF, 0, 0, 0, 0, HIF_PATH_CTRL_1, PORT_F_WITH_CHAR_NODE | PORT_F_RAW_DATA,
		&char_port_ops, 1, "brom_download",},
	{0xFFFF, 0xFFFF, 1, 1, 1, 1, HIF_PATH_CTRL_1, PORT_F_WITH_CHAR_NODE | PORT_F_RAW_DATA,
		&char_port_ops, 0, DEVICE_POST_DUMP_PORT_NAME,},/* Dump Port for Exception Flow */
};

int port_get_cfg(int md_id, struct port_t **ports,
		 enum port_cfg_id cfg_id)
{
	int port_number;

	switch (md_id) {
	case MD_SYS1:
		switch (cfg_id) {
		case PORT_CFG0:
			*ports = md1_ccci_ports;
			port_number = ARRAY_SIZE(md1_ccci_ports);
			break;
		case PORT_CFG1:
			*ports = md1_ccci_early_ports;
			port_number = ARRAY_SIZE(md1_ccci_early_ports);
			break;
		default:
			*ports = md1_ccci_ports;
			port_number = ARRAY_SIZE(md1_ccci_ports);
			MTK_PR_NOTICE(PORT,
				      "Bad port config id %d\n", cfg_id);
			break;
		}
		break;
	default:
		*ports = NULL;
		port_number = 0;
		MTK_PR_ERR(PORT, "Bad modem id %d\n", md_id);
		break;
	}
	return port_number;
}
