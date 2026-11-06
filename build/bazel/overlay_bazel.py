#!/usr/bin/env python3
########################################################################### ###
#@Description   Create symbolic link from DDK to overlay folder.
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

import argparse
import errno
import os

def argumentParser():
	p = argparse.ArgumentParser(
		prog="overlay_bazel.py",
		formatter_class=argparse.RawTextHelpFormatter,
		description="""\
Create symbolic links corresponding to an overlay folder.

This script sets up an overlay by linking files and directories
from the overlay path into the destination path. It is compatible
with Python2.7 and Python3.

Examples:
    python $DDK_ROOT/build/bazel/overlay_bazel.py \
        --mode overlay \
        --overlay $DDK_ROOT/build/bazel/overlay \
        --dest $DDK_ROOT
""",
	)
	p.add_argument("--mode", required=True,
	                help="clean: Unlink all soft links pointed to overlay.\n"
	                "overlay: Create soft links from overlay to corresponding folders")
	p.add_argument("--overlay", required=True,
	                help="All files in the path are symbolically linked in dest path")
	p.add_argument("--dest", required=True,
	                help="Create symbolic links under this path to overlay folder")
	p.add_argument("-v", "--verbose",
	               action="store_true",
	               help="Enable verbose output"
	)

	args = p.parse_args()
	if args.mode not in ("clean", "overlay"):
		raise ValueError("mode must be 'clean' or 'overlay' (got {!r})".format(args.mode))

	return args


def symlink(from_path, to_path):
	os.symlink(os.path.abspath(from_path), os.path.abspath(to_path))

def doOverlay(args):
	for overlayAbsDir, dirs, files in os.walk(args.overlay):
		overlayRelDir = os.path.relpath(overlayAbsDir, start=args.overlay)
		if os.path.isdir(os.path.join(args.overlay, overlayRelDir)):
			if not os.path.exists(os.path.join(args.dest, overlayRelDir)):
				os.mkdir(os.path.join(args.dest, overlayRelDir))
		for file in files:
			fileRelpath = os.path.join(overlayRelDir, file)
			if fileRelpath.endswith((".bazel", ".bzl")):
				if args.verbose:
					print("link:"+os.path.join(args.dest, fileRelpath))
				symlink(os.path.join(args.overlay, fileRelpath),
				        os.path.join(args.dest, fileRelpath))

def doClean(args):
	for overlayAbsPath, dirs, files in os.walk(args.overlay):
		overlayRelPath = os.path.relpath(overlayAbsPath, start=args.overlay)
		for file in files:
			fileRelpath = os.path.join(overlayRelPath, file)
			destFileAbsPath = os.path.join(args.dest, fileRelpath)
			if os.path.exists(destFileAbsPath) or os.path.islink(destFileAbsPath):
				if destFileAbsPath.endswith((".bazel", ".bzl")):
					if args.verbose:
						print("unlink:"+destFileAbsPath)
					os.unlink(destFileAbsPath)

def main(args):
	if args.mode == "overlay":
		doClean(args)
		doOverlay(args)
#		doClean(args)

	if args.mode == "clean":
		doClean(args)

if __name__ == "__main__":
	main(argumentParser())
