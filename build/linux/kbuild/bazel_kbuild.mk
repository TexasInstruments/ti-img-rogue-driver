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

-include $(CONFIG_KERNEL_MK)

BAZEL_OUT=binary_bazel
CONFIG_BAZELRC=$(TOP)/$(BAZEL_OUT)/.config_kernel.bazelrc
USER_BAZELRC=$(TOP)/$(BAZEL_OUT)/.user.bazelrc
BAZEL_CONFIG_KERNEL_H := $(notdir $(CONFIG_KERNEL_H))
BAZEL_CONFIG_KERNEL_MK := $(notdir $(CONFIG_KERNEL_MK))

BAZEL_DDK_BRANCH := $(notdir $(TOP))
ifneq ($(BAZEL_DDK_BRANCH),MAIN)
	BAZEL_DDK_BRANCH := REL/$(BAZEL_DDK_BRANCH)
endif

ifneq ($(V),)
	BUILD_FLAG := --config=android --verbose_failures --sandbox_debug
else
	# flag 'warning' is filtered out due to below message, which is confusing
	# and seems to be the issue in bazel.
	# WARNING: The following configs were expanded more than once: [no_internet]
	BUILD_FLAG := --config=android \
		--ui_event_filters=fatal,error \
		--noshow_progress \
		--noshow_loading_progress
endif

$(foreach _m,$(KERNEL_COMPONENTS), \
	$(if $(INTERNAL_KBUILD_BAZEL_LABELPATH_$(_m)), \
	$(eval LABELPATHS_$(_m):=$(BAZEL_DDK_BRANCH)/$(INTERNAL_KBUILD_BAZEL_LABELPATH_$(_m))), \
	$(eval LABELPATHS_$(_m):=$(BAZEL_DDK_BRANCH))))

INTERNAL_KBUILD_OBJECTS = $(foreach _m,$(KERNEL_COMPONENTS), \
	$(if $(INTERNAL_KBUILD_OBJECTS_FOR_$(_m)), \
	$(INTERNAL_KBUILD_OBJECTS_FOR_$(_m)), \
	$(error BUG: Unknown kbuild module "$(_m)" should have been caught earlier)))

.PHONY: kbuild kbuild_clean kbuild_check kbuild_prepare

kbuild_check:
	@: $(if $(strip $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)),, \
		$(error PVR_ANDROID_BAZEL_DDK_WORKSPACE must be set))
	@: $(if $(filter $(realpath $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)/$(BAZEL_DDK_BRANCH)), \
		$(realpath $(TOP))),,\
		$(error Real paths must be the same: \
		$(realpath $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)/$(BAZEL_DDK_BRANCH)) vs $(realpath $(TOP))))

kbuild_clean:
	cd $(PVR_ANDROID_BAZEL_DDK_WORKSPACE) && tools/bazel clean
	$(if $(wildcard $(BAZEL_OUT)),$(RM) -rf $(BAZEL_OUT),)
	$(PYTHON3) build/bazel/overlay_bazel.py \
		--mode clean \
		--overlay build/bazel/overlay \
		--dest $(TOP)

#   Prepare input for bazel build.
#   The binary_bazel is the folder with output from makefile build and input for
#   bazel build.
kbuild_prepare: bridges kbuild_check
	$(if $(wildcard $(BAZEL_OUT)),$(RM) -rf $(BAZEL_OUT),)
	$(MKDIR) -p $(BAZEL_OUT)
	$(PYTHON3) build/bazel/overlay_bazel.py \
		--mode overlay \
		--overlay build/bazel/overlay \
		--dest $(TOP)
	$(MV) $(BAZEL_OUT)/BUILD.bazel $(BRIDGE_SOURCE_ROOT)/BUILD.bazel

#   Link bridge sources. $(TOP) for case in rogue_km package
	$(if $(wildcard $(OUT)/target_neutral/intermediates), \
		$(LN) -s $(OUT)/target_neutral/intermediates $(BAZEL_OUT)/$(PVR_ARCH), \
		$(LN) -s $(TOP)/generated/$(PVR_ARCH) $(BAZEL_OUT)/$(PVR_ARCH))

	$(LN) -s $(OUT)/$(BAZEL_CONFIG_KERNEL_H) $(BAZEL_OUT)/$(BAZEL_CONFIG_KERNEL_H)
	$(LN) -s $(OUT)/$(BAZEL_CONFIG_KERNEL_MK) $(BAZEL_OUT)/$(BAZEL_CONFIG_KERNEL_MK)

#   Link pvrversion.h to real locations. $(TOP) for case in rogue_km package.
	$(if $(wildcard $(OUT)/include/pvrversion.h), \
		$(LN) -s $(OUT)/include/pvrversion.h $(BAZEL_OUT)/pvrversion.h, \
		$(LN) -s $(TOP)/include/pvrversion.h $(BAZEL_OUT)/pvrversion.h)

#   INPUT_PATH can be either:
#     1. A file containing a list of sources described in KM_FILE_LIST_LOCATION
#     2. A directory inside the rogue_km package
#   If INPUT_PATH is KM_FILE_LIST_LOCATION, all paths in the file are converted
#   into the Bazel ALL_FILES array.
#   If INPUT_PATH is a directory, all valid source files under that directory
#   are converted into the Bazel ALL_FILES array.
#   Only file extensions accepted by ddk_module srcs are included.
	$(if $(V),,@) $(if $(wildcard $(KM_FILE_LIST_LOCATION)), \
		build/bazel/filelist_to_bazel.sh \
			$(KM_FILE_LIST_LOCATION) \
			$(BAZEL_OUT)/file-lists.bzl, \
		build/bazel/filelist_to_bazel.sh \
			$(TOP) \
			$(BAZEL_OUT)/file-lists.bzl)

#   Step in makefile build creates the config_kernel.mk. Convert them to
#   bazel configs to work in ddk kernel module build. Acceptable configs are
#   defined in config_to_bazelrc.sh#BOOL_ITEMS.
	$(if $(V),,@) build/bazel/config_to_bazelrc.sh \
		$(CONFIG_KERNEL_MK) $(CONFIG_BAZELRC) $(BAZEL_DDK_BRANCH)

#   Except configs from config_kernel.mk, users can customize configs in
#   .user.bazelrc. PVR_ANDROID_BAZEL_SUPPORT_PREBUILT_KERNEL is enabled to
#   indicate bazel build system to use prebuilt kernel images in
#   $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)/prebuilt.Otherwise, it depends on build
#   from ACK label directly. Need to set value 0 or 1 explicitly in bazelrc.
	$(ECHO) "build:android --//$(BAZEL_DDK_BRANCH):PVR_ANDROID_BAZEL_SUPPORT_PREBUILT_KERNEL=\
	$(if $(filter-out 0,$(strip $(PVR_ANDROID_BAZEL_SUPPORT_PREBUILT_KERNEL))),$(PVR_ANDROID_BAZEL_SUPPORT_PREBUILT_KERNEL),0)" > $(USER_BAZELRC)

#   Check if bazel label is present and queryable for each kernel module
	$(if $(V),,@) $(foreach _m,$(KERNEL_COMPONENTS), \
		cd $(PVR_ANDROID_BAZEL_DDK_WORKSPACE) && tools/bazel query --output=label --ui_event_filters=error \
		//$(LABELPATHS_$(_m)):$(_m) \
		|| { echo "ERROR: bazel query kernel module label '$(_m)' failed" >&2; exit 1; };)

kbuild: kbuild_prepare $(TARGET_PRIMARY_OUT)
ifneq ($(PVR_BUILD_DIR),pc_android)
	$(error bazel kernel module is not supported in $(PVR_BUILD_DIR))
endif
#   Run bazel command
	$(if $(V),@echo "Building kernel module by bazel: $(KERNEL_COMPONENTS)",)
	$(if $(V),,@) $(foreach _m,$(KERNEL_COMPONENTS), \
		cd $(PVR_ANDROID_BAZEL_DDK_WORKSPACE) && tools/bazel \
		--bazelrc=$(CONFIG_BAZELRC) --bazelrc=$(USER_BAZELRC) \
		build $(BUILD_FLAG) //$(LABELPATHS_$(_m)):$(_m) \
		&& echo "  BAZEL   " //$(LABELPATHS_$(_m)):$(_m) \
		|| exit $$?;)

#   copy kernel modules from bazel-bin/... to $(TARGET_PRIMARY_OUT)/
ifeq ($(BUILD),debug)
	$(if $(V),,@) $(foreach _m,$(KERNEL_COMPONENTS), \
		cp $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)/bazel-bin/$(LABELPATHS_$(_m))/$(_m)/unstripped/$(INTERNAL_KBUILD_OBJECTS_FOR_$(_m):.o=.ko) $(TARGET_PRIMARY_OUT); \
		echo "  CP      " $(TARGET_PRIMARY_OUT)/$(INTERNAL_KBUILD_OBJECTS_FOR_$(_m):.o=.ko);)
else
	$(if $(V),,@) $(foreach _m,$(KERNEL_COMPONENTS), \
		cp $(PVR_ANDROID_BAZEL_DDK_WORKSPACE)/bazel-bin/$(LABELPATHS_$(_m))/$(_m)/$(INTERNAL_KBUILD_OBJECTS_FOR_$(_m):.o=.ko) $(TARGET_PRIMARY_OUT); \
		echo "  CP      " $(TARGET_PRIMARY_OUT)/$(INTERNAL_KBUILD_OBJECTS_FOR_$(_m):.o=.ko);)
endif

#	Remove symbolic link to bazel overlay
	$(PYTHON3) build/bazel/overlay_bazel.py \
		--mode clean \
		--overlay build/bazel/overlay \
		--dest $(TOP)

kbuild_install: installkm
kbuild: install_script_km
