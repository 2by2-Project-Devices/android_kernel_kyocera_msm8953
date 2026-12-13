#
# This software is contributed or developed by KYOCERA Corporation.
# (C) 2016 KYOCERA Corporation
# (C) 2017 KYOCERA Corporation
#
# Makefile for kernel SPMI framework.
#
obj-$(CONFIG_MSM_SPMI)			+= spmi.o spmi-resources.o
obj-$(CONFIG_MSM_SPMI_PMIC_ARB)		+= spmi-pmic-arb.o
obj-$(CONFIG_MSM_QPNP_INT)		+= qpnp-int.o

ifdef CONFIG_DEBUG_FS
obj-$(CONFIG_MSM_SPMI)			+= spmi-dbgfs.o
endif

ifeq ($(CONFIG_KC_DEBUGTOOL),y)
  ifeq ($(CONFIG_MSM_QPNP_INT), y)
    CFLAGS_qpnp-int.o += -DKC_BATTERY_LOG_ENABLED
  endif
endif
