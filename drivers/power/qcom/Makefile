#
# This software is contributed or developed by KYOCERA Corporation.
# (C) 2016 KYOCERA Corporation
# (C) 2017 KYOCERA Corporation
#
obj-$(CONFIG_MSM_PM)		+= msm-pm.o pm-data.o
obj-$(CONFIG_MSM_IDLE_STATS)	+= lpm-stats.o
obj-$(CONFIG_MSM_NOPM)		+= no-pm.o
obj-$(CONFIG_PM)                += pm-boot.o
obj-$(CONFIG_APSS_CORE_EA)	+= msm-core.o debug_core.o
obj-$(CONFIG_MSM_APM)		+= apm.o

ifeq ($(CONFIG_KC_DEBUGTOOL),y)
  ifeq ($(CONFIG_MSM_PM), y)
    CFLAGS_msm-pm.o += -DKC_BATTERY_LOG_ENABLED
  endif
endif
