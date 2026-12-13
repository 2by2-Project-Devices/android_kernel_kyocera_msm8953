#
# This software is contributed or developed by KYOCERA Corporation.
# (C) 2015 KYOCERA Corporation
#

ccflags-y += -I$(src)			# needed for trace events

obj-y					+= ion/
obj-$(CONFIG_FIQ_DEBUGGER)		+= fiq_debugger/

obj-$(CONFIG_ANDROID_BINDER_IPC)	+= binder.o binder_alloc.o
obj-$(CONFIG_ANDROID_BINDER_IPC_SELFTEST) += binder_alloc_selftest.o
obj-$(CONFIG_ASHMEM)			+= ashmem.o
obj-$(CONFIG_ANDROID_KCJLOG)		+= kcjlog.o
obj-$(CONFIG_ANDROID_LOGGER)           += logger.o
obj-$(CONFIG_ANDROID_TIMED_OUTPUT)	+= timed_output.o
obj-$(CONFIG_ANDROID_TIMED_GPIO)	+= timed_gpio.o
obj-$(CONFIG_ANDROID_LOW_MEMORY_KILLER)	+= lowmemorykiller.o
obj-$(CONFIG_SYNC)			+= sync.o
obj-$(CONFIG_SW_SYNC)			+= sw_sync.o
obj-$(CONFIG_ONESHOT_SYNC)		+= oneshot_sync.o
obj-$(CONFIG_ANDROID_VSOC)		+= vsoc.o

ifeq ($(CONFIG_KC_DEBUGTOOL),y)
obj-y	+= vendorlogger.o
  ifeq ($(CONFIG_ANDROID_KCJLOG),y)
    CFLAGS_kcjlog.o += -DKC_LOG_CNFD_ENABLED
  endif
  ifeq ($(CONFIG_ANDROID_LOW_MEMORY_KILLER), y)
    CFLAGS_lowmemorykiller.o += -DDEBUG_LOWMEMKILLER_MONITOR
  endif
endif
