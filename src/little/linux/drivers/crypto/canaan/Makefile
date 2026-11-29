# SPDX-License-Identifier: GPL-2.0
#
# Canaan AES-GCM Makefile
#
obj-$(CONFIG_CRYPTO_DEV_KENDRYTE_CRYP) += kendryte_crypto.o
kendryte_crypto-objs := kendryte-aes.o

obj-$(CONFIG_CRYPTO_DEV_KENDRYTE_HASH) += kendryte_hash.o
kendryte_hash-objs := kendryte-hash.o

obj-$(CONFIG_CRYPTO_DEV_KENDRYTE_RSA) += kendryte_rsa.o
kendryte_rsa-objs := kendryte-rsa.o

# Add include paths for header files
mkfile_path := $(abspath $(lastword $(MAKEFILE_LIST)))
src := $(patsubst %Makefile, %, $(mkfile_path))
ccflags-y += -I$(src)
ccflags-y += -I$(src)/puf_fw
ccflags-y += -I$(src)/puf_fw/pufs_cmac
ccflags-y += -I$(src)/puf_fw/pufs_common
ccflags-y += -I$(src)/puf_fw/pufs_crypto
ccflags-y += -I$(src)/puf_fw/pufs_dma
ccflags-y += -I$(src)/puf_fw/pufs_ecc
ccflags-y += -I$(src)/puf_fw/pufs_ecp
ccflags-y += -I$(src)/puf_fw/pufs_hmac
ccflags-y += -I$(src)/puf_fw/pufs_ka
ccflags-y += -I$(src)/puf_fw/pufs_kdf
ccflags-y += -I$(src)/puf_fw/pufs_rt
ccflags-y += -I$(src)/puf_fw/pufs_sm2
ccflags-y += -I$(src)/puf_fw/pufs_sp38a
ccflags-y += -I$(src)/puf_fw/pufs_sp38c
ccflags-y += -I$(src)/puf_fw/pufs_sp38d
ccflags-y += -I$(src)/puf_fw/pufs_sp38e
ccflags-y += -I$(src)/puf_fw/pufs_sp90a
ccflags-y += -std=gnu99 -Wno-declaration-after-statement -Wno-int-conversion

obj-$(CONFIG_CRYPTO_DEV_KENDRYTE_PUF) += kendryte_puf.o
kendryte_puf-objs := puf_fw/drv_pufs.o \
         puf_fw/pufs_cmac/pufs_cmac.o \
         puf_fw/pufs_common/pufs_common.o puf_fw/pufs_common/pufs_internal.o \
         puf_fw/pufs_crypto/pufs_crypto.o \
         puf_fw/pufs_dma/pufs_dma_desc.o puf_fw/pufs_dma/pufs_dma.o \
         puf_fw/pufs_ecc/pufs_ecc.o \
         puf_fw/pufs_ecp/pufs_ecp.o puf_fw/pufs_ecp/pufs_ecp_mprog.o \
         puf_fw/pufs_hmac/pufs_hmac.o \
         puf_fw/pufs_ka/pufs_ka.o \
         puf_fw/pufs_kdf/pufs_kdf.o \
         puf_fw/pufs_rt/pufs_rt_cde.o puf_fw/pufs_rt/pufs_rt.o \
         puf_fw/pufs_sm2/pufs_sm2.o \
         puf_fw/pufs_sp38a/pufs_sp38a.o puf_fw/pufs_sp38c/pufs_sp38c.o puf_fw/pufs_sp38d/pufs_sp38d.o puf_fw/pufs_sp38e/pufs_sp38e.o \
         puf_fw/pufs_sp90a/pufs_sp90a.o

