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

load("@bazel_skylib//lib:collections.bzl", "collections")
load("@bazel_skylib//rules:common_settings.bzl", "string_flag")
load("@bazel_skylib//rules:common_settings.bzl", "bool_flag")

def generate_config_setting_bool(cfg_name, flag_name, enable_value, default_value):
    """
    generates config_setting with associated bool_flag and default value
    Args:
        cfg_name: flag name with cs_ as prefix
        flag_name: flag name by configuration
        enable_value: value to enable the config_setting
        default_value: default value
    """
    if default_value not in [0, 1, True, False]:
        default_value = False

    bool_flag(
        name = flag_name,
        build_setting_default = default_value,
    )

    native.config_setting(
        name = cfg_name,
        flag_values = {":"+flag_name: enable_value}
    )

def generate_config_setting_string(cfg_name, flag_name, flag_value, default_value, available_values):
    string_flag(
        name = flag_name,
        build_setting_default = default_value,
        values = available_values,
    )

    native.config_setting(
        name = cfg_name,
        flag_values = {":"+flag_name: flag_value}
    )


def generate_config_setting_multiple_string(cfg_name, flag_name, default_value, available_values):
    """
    generates multiple config_settings by array of params
    Args:
        cfg_name: flag name with cs_ as prefix for config_setting
        flag_name: string_flag name by configuration
        default_value: value to enable the config_setting
        available_values: list of values. For the corresponding config_setting,
        the value from the list also enables it.
    """
    string_flag(
        name = flag_name,
        build_setting_default = default_value,
        values = available_values,
    )

    for value in available_values:
        if value != "":
            native.config_setting(
                name = cfg_name +"_"+value,
                flag_values = {":"+flag_name: value}
            )
