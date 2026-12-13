#
# Makefile for MMC/SD card drivers
#
# This software is contributed or developed by KYOCERA Corporation.
# (C) 2016 KYOCERA Corporation

obj-$(CONFIG_MMC_BLOCK)		+= mmc_block.o
mmc_block-objs			:= block.o queue.o
obj-$(CONFIG_MMC_TEST)		+= mmc_test.o

obj-$(CONFIG_SDIO_UART)		+= sdio_uart.o

obj-$(CONFIG_MMC_BLOCK_TEST)		+= mmc_block_test.o

obj-$(CONFIG_MMC_KC_ECC_CHECK) += detect_ecc_err_client.o
