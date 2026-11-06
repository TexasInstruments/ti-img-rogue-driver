########################################################################### ###
#@Copyright     Copyright (c) Imagination Technologies Ltd. All Rights Reserved
#@License       Dual MIT/GPLv2
#
# The contents of this file are subject to the MIT license as set out below.
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# Alternatively, the contents of this file may be used under the terms of
# the GNU General Public License Version 2 ("GPL") in which case the provisions
# of GPL are applicable instead of those above.
#
# If you wish to allow use of your version of this file only under the terms of
# GPL, and not to allow others to use your version of this file under the terms
# of the MIT license, indicate your decision by deleting the provisions above
# and replace them with the notice and other provisions required by GPL as set
# out in the file called "GPL-COPYING" included in this distribution. If you do
# not delete the provisions above, a recipient may use your version of this file
# under the terms of either the MIT license or GPL.
#
# This License is also included in this distribution in the file called
# "MIT-COPYING".
#
# EXCEPT AS OTHERWISE STATED IN A NEGOTIATED AGREEMENT: (A) THE SOFTWARE IS
# PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
# BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
# PURPOSE AND NONINFRINGEMENT; AND (B) IN NO EVENT SHALL THE AUTHORS OR
# COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
# IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
# CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
### ###########################################################################

# If a TARGET_PRODUCT is specified but not a TARGET_DEVICE, try to
# derive the TARGET_DEVICE from TARGET_PRODUCT.
#
ifeq ($(TARGET_DEVICE),)
override TARGET_DEVICE := \
 $(patsubst mini_%,%,$(patsubst full_%,%,$(TARGET_PRODUCT)))
endif

ifeq ($(TARGET_DEVICE),)
override TARGET_DEVICE := pc
endif

# TC 2:
RGX_BVNC ?= 1.82.4.5
# TC BONNIE:
#RGX_BVNC ?= 4.31.4.55

include ../config/preconfig.mk
include ../common/android/arch.mk
include ../common/android/features.mk

ifeq ($(NO_HARDWARE),1)
 PVR_SYSTEM := rgx_nohw
 # No Hardware is UMA
 SUPPORT_WRAP_EXTMEM := 1
 ifeq ($(PVR_ARCH),rogue)
  ION_DEFAULT_HEAP_NAME := \"ion_system_heap\"
 endif
else
 PVR_SYSTEM := rgx_linux_tc
 # System has no reliable path to system Memory
 SUPPORT_WRAP_EXTMEM := 0
 PVR_LDM_PLATFORM_PRE_REGISTERED := 1
 # Heap names should be defined as per the labels used in the kernel.
 # Kernels >=4.12, support heap query so we use heap names
 # to get the correct heap id.
 # For kernels <4.12, we use heap_id_mask defined in this Makefile.
 # Heap names defined here are for reference only.
 ION_DEFAULT_HEAP_NAME := \"tc-pdp\"

 # For kernel >= 5.4, dmabuf heap is supported.
 ifeq ($(PVR_ANDROID_HAS_LIBDMABUFHEAP),1)
 DMABUF_DEFAULT_HEAP_NAME := \"tc-pdp\"
 endif

 ION_DEFAULT_HEAP_ID_MASK := (1 << (ION_HEAP_TYPE_CUSTOM + 2))

 ifeq ($(PVR_ARCH),volcanic)
  TC_MEMORY_CONFIG ?= TC_MEMORY_HYBRID
  PVRSRV_APPHINT_DISABLECACHECOHERENCY := 1
 endif

 override TC_DISPLAY_MEM_SIZE := 384

 # kbuild can never build in tree directly, so hardcoding tc.ko to module is
 # appropriate here
 PVR_ANDROID_KBUILD_BUILD_FLAGS := CONFIG_POWERVR_TC=m
endif

ifeq ($(PVR_ARCH),volcanic)
 # Turn this on for out of the box vnc support
 #PVR_ANDROID_VNC ?= 1

 PVR_ANDROID_COMPOSERHAL ?= drm

 ifneq ($(NO_HARDWARE),1)
  ifeq ($(PVR_ANDROID_VNC),1)
   PVR_ANDROID_VNC_WIDTH ?= 240
   PVR_ANDROID_VNC_HEIGHT ?= 320
   PVR_ANDROID_VNC_PORT ?= 5900
  else ifeq ($(PVR_ANDROID_COMPOSERHAL),drm)
   ifeq ($(PVR_REMVIEW),1)
    SUPPORT_KMS := 1
    DISPLAY_CONTROLLER := drm_nulldisp
    PVR_DRM_MODESET_DRIVER_NAME := nulldisp
    PVR_ANDROID_VNC_WIDTH ?= 240
    PVR_ANDROID_VNC_HEIGHT ?= 320
    PVR_ANDROID_VNC_PORT ?= 5900
   else
    DISPLAY_CONTROLLER ?= drm_pdp
    PVR_DRM_MODESET_DRIVER_NAME := pdp
    PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE := 1
    PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_HEIGHT := 720
    PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_WIDTH := 1280
    # Default size of computer monitors
    PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_PHY_HEIGHT := 189
    PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_PHY_WIDTH := 336
   endif
  else
   ifeq ($(DISPLAY_CONTROLLER),)
    $(warning: DISPLAY_CONTROL is not set. ADF is deprecated.)
   endif
  endif
  KERNEL_COMPONENTS += tc $(DISPLAY_CONTROLLER)
 endif
else
 PVR_ANDROID_COMPOSERHAL ?= drm

 ifneq ($(NO_HARDWARE),1)
  ifeq ($(VIRTUAL_PLATFORM),1)
   ifeq ($(DISPLAY_CONTROLLER),)
     $(warning: DISPLAY_CONTROL is not set. ADF is deprecated.)
   endif
  else
   ifeq ($(PVR_ANDROID_COMPOSERHAL),drm)
    ifeq ($(PVR_REMVIEW),1)
     SUPPORT_KMS := 1
     DISPLAY_CONTROLLER := drm_nulldisp
     PVR_DRM_MODESET_DRIVER_NAME := nulldisp
     PVR_ANDROID_VNC_WIDTH ?= 240
     PVR_ANDROID_VNC_HEIGHT ?= 320
     PVR_ANDROID_VNC_PORT ?= 5900
    else
     DISPLAY_CONTROLLER ?= drm_pdp
     PVR_DRM_MODESET_DRIVER_NAME := pdp
     PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE := 1
     PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_HEIGHT := 720
     PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_WIDTH := 1280
     # Default size of computer monitors
     PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_PHY_HEIGHT := 189
     PVR_ANDROID_COMPOSERHAL_OVERRIDE_DEFAULT_MODE_PHY_WIDTH := 336
    endif
   else
    ifeq ($(DISPLAY_CONTROLLER),)
     $(warning DISPLAY_CONTROL is not set. ADF is deprecated.)
    endif
   endif
  endif
  KERNEL_COMPONENTS += tc $(DISPLAY_CONTROLLER)
 endif
endif

ifneq ($(PVR_ARCH),rogue)
 ifneq ($(PDUMP),1)
  ifdef SUPPORT_TRUSTED_DEVICE
   ifdef RGX_PREMAP_FW_HEAPS
    # The TEE_DDK's memstack has issue with premapping ranges that are not 2MB aligned,
    # so round down the size of each VM's carveout so that the carveout bases are aligned.
    TC_DISPLAY_MEM_SIZE := $(shell awk 'BEGIN{x=$(TC_DISPLAY_MEM_SIZE); p=1; while (p<x) p*=2; print p }')
   endif
   ifdef SUPPORT_SECURITY_VALIDATION
    # security validation doesn't use the TEE_DDK, instead it relies on a modified
    # driver to exercise the hardware functionality for validation purposes
   else
    KERNEL_COMPONENTS += tee_ddk
   endif
  endif
 endif
endif

ifeq ($(SUPPORT_RGX),0)
KERNEL_COMPONENTS := $(filter-out srvkm,$(KERNEL_COMPONENTS))
endif

ifeq ($(ARCH),i386)
ifeq ($(KERNEL_CC),clang)
DEVICE_MEMSETCPY_ALIGN_IN_BYTES := 8
endif
endif

# Turn this on to clear FBCDC memory in kernel mode
# PVR_ANDROID_DEFER_CLEAR needs to be turned off
#PVR_ANDROID_ION_FBCDC_ALLOC ?= 1

PVR_ANDROID_DEFER_CLEAR ?= 1
TC_FAKE_INTERRUPTS ?= 0

ifeq ($(SUPPORT_FAKE_SECURE_ION_HEAP),1)
  ION_SECURE_HEAP_ID_MASK := (1 << (ION_HEAP_TYPE_CUSTOM + 3))
  ION_SECURE_HEAP_NAME := \"tc-secure\"
  PVR_ANDROID_GRALLOC_ALLOC_SECURE := 1
endif

ifeq ($(call kernel-version-is-available),true)
 ifeq ($(call kernel-version-at-least,5,10),true)
  override SUPPORT_ION := 0
  SUPPORT_DMA_HEAP := 1
 endif
endif

# For PCI devices we require readback on device memory writes
PVRSRV_ENABLE_READBACK_ON_WRITES := 1

# Disable FP16
PVR_ANDROID_HAS_HAL_PIXEL_FORMAT_RGBA_FP16 := 0

VULKAN_DEVICE_TYPE ?= VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU

include ../config/core.mk
include ../common/android/extra_config.mk
include ../common/3rdparty.mk
include ../common/testchip.mk
include ../common/wrapextmem.mk

ifeq ($(PVR_ARCH),rogue)
 # For VP this needs to be external visible options
 $(eval $(call KernelConfigC,TC_APOLLO_ES2,))
endif
