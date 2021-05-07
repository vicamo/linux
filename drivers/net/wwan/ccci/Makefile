# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_CCCI) += ccci.o

CURR_DIR := $(srctree)/$(src)

ccci-objs += \
       ./mtk_pci.o \
       ./mtk_isr.o \
       ./mtk_pci_ext.o \
       ./mtk_pci_drv.o \
       ./mtk_pci_rescan.o \
       ./mhccif/mhccif.o \
       ./m8x75/mtk_pcie_mac.o

# ccci_util
ccci-objs += ./ccci_util/ccci_util_lib_main.o \
             ./ccci_util/ccci_util_lib_sys.o \
             ./ccci_util/ccci_private_log.o
# ccmni
ccci-objs += ./ccmni/ccmni.o
# ccci_core
ccci-objs += ./ccci_core/ccci_bm.o \
             ./ccci_core/ccci_core.o \
             ./ccci_core/modem_sys.o \
             ./ccci_core/modem_sys_1.o\
             ./ccci_core/md_sys1_platform.o
# fsm
ccci-objs += ./fsm/ccci_fsm.o \
             ./fsm/ccci_fsm_ee.o \
             ./fsm/ccci_fsm_monitor.o \
             ./fsm/ccci_fsm_poller.o \
             ./fsm/mdee_dumper_v3.o
# hif
ccci-objs += ./hif/ccci_hif.o \
             ./hif/ccci_hif_cldma.o \
             ./hif/ccci_hw_driver/ccci_driver.o \
             ./hif/ccci_hif_dpmaif.o \
             ./hif/ccci_hw_driver/dpmaif_drv.o \
             ./hif/ccci_hw_driver/ccci_driver_cldma.o \
             ./hif/ccci_hif_mhccif.o \
             ./hif/ccci_hw_driver/ccci_driver_mhccif.o
# port
ccci-objs += ./port/port_cfg.o \
             ./port/port_char.o \
             ./port/port_ctlmsg.o \
             ./port/port_proxy.o \
             ./port/port_poller.o \
             ./port/port_tty.o
# ccci_tty
ccci-objs += ./ccci_tty/ccci_tty.o
