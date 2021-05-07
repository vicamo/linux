# SPDX-License-Identifier: GPL-2.0

PLATDIR=./M8X75
MODULENAME := ccci

obj-$(CONFIG_CCCI) += $(MODULENAME).o

CURR_DIR := $(srctree)/$(src)

$(MODULENAME)-objs += \
	./mtk-pci.o \
	./mtk-isr.o \
	./mtk-pci-ext.o \
	./mtk-pci-drv.o \
	./mtk-pci-rescan.o \
	./mhccif/mhccif.o \
	$(PLATDIR)/mtk-pcie-mac.o

# ccci_util objects
$(MODULENAME)-objs += ./ccci_util/ccci_util_lib_main.o \
						./ccci_util/ccci_util_lib_sys.o \
						./ccci_util/ccci_private_log.o
# ccmni objects
$(MODULENAME)-objs += ./ccmni/ccmni.o
# ccci_core
$(MODULENAME)-objs += ./ccci_core/ccci_bm.o \
						./ccci_core/ccci_core.o \
						./ccci_core/modem_sys.o \
						./ccci_core/modem_sys_1.o\
						./ccci_core/md_sys1_platform.o
# fsm
$(MODULENAME)-objs += ./fsm/ccci_fsm.o \
						./fsm/ccci_fsm_ee.o \
						./fsm/ccci_fsm_monitor.o \
						./fsm/ccci_fsm_poller.o \
						./fsm/mdee_dumper_v3.o
# hif
$(MODULENAME)-objs +=  ./hif/ccci_hif.o \
						./hif/ccci_hif_cldma.o \
						./hif/ccci_hw_driver/ccci_driver.o \
						./hif/ccci_hif_dpmaif.o \
						./hif/ccci_hw_driver/dpmaif_drv.o \
						./hif/ccci_hw_driver/ccci_driver_cldma.o \
						./hif/ccci_hif_mhccif.o \
						./hif/ccci_hw_driver/ccci_driver_mhccif.o
# port
$(MODULENAME)-objs += ./port/port_cfg.o \
						./port/port_char.o \
						./port/port_ctlmsg.o \
						./port/port_proxy.o \
						./port/port_poller.o \
						./port/port_tty.o
# ccci_tty
$(MODULENAME)-objs += ./ccci_tty/ccci_tty.o
# util
$(MODULENAME)-objs += ./mtk_util_log.o

# include folders
INCLUDE_DIRS += -I$(CURR_DIR)/mhccif/
INCLUDE_DIRS += -I$(CURR_DIR)/
INCLUDE_DIRS += -I$(CURR_DIR)/$(PLATDIR)/
INCLUDE_DIRS += -I$(CURR_DIR)/ccci_util/
INCLUDE_DIRS += -I$(CURR_DIR)/ccci_tty/
INCLUDE_DIRS += -I$(CURR_DIR)/ccmni/
INCLUDE_DIRS += -I$(CURR_DIR)/ccci_core/
INCLUDE_DIRS += -I$(CURR_DIR)/fsm/
INCLUDE_DIRS += -I$(CURR_DIR)/hif/
INCLUDE_DIRS += -I$(CURR_DIR)/hif/ccci_hw_driver/
INCLUDE_DIRS += -I$(CURR_DIR)/port/

# compile parameter
ccflags-y += $(INCLUDE_DIRS)
