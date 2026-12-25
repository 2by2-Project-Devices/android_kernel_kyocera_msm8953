ccflags-y += -I $(srctree)/$(src)/inc
ccflags-y += -I $(srctree)/$(src)/linux-kernel-inc
ccflags-y += -I $(srctree)/$(src)/src

snd-soc-tfa98xx-v2-objs := src/tfa98xx.o
snd-soc-tfa98xx-v2-objs += src/tfa_container.o
snd-soc-tfa98xx-v2-objs += src/tfa_dsp.o
snd-soc-tfa98xx-v2-objs += src/tfa9890_init.o
snd-soc-tfa98xx-v2-objs += src/tfa9891_init.o
snd-soc-tfa98xx-v2-objs += src/tfa9888_init.o
snd-soc-tfa98xx-v2-objs += src/tfa9897_init.o
snd-soc-tfa98xx-v2-objs += src/tfa9887B_init.o
snd-soc-tfa98xx-v2-objs += src/tfa9887_init.o

obj-$(CONFIG_SND_SOC_TFA98XX_V2) += snd-soc-tfa98xx-v2.o
