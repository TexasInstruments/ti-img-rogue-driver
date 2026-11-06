#!/usr/bin/env python3
########################################################################### ###
#@Description   Generate All_FILES list that contains all sources to bazel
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
import sys
from pathlib import Path

def make_replacements(text, old, new):
	text = text.replace("//{}".format(old), "//{}".format(new))
	return text

def inplace_edit(path: Path, old: str, new: str):
	try:
		lines = path.read_text(encoding="utf-8", errors="surrogatepass").splitlines(keepends=True)
	except Exception as e:
		sys.stderr.write("Skipping {}: {}\n".format(path, e))
		return

	updated = [make_replacements(line, old, new) for line in lines]
	if lines != updated:
		path.write_text("".join(updated), encoding="utf-8", errors="surrogatepass")

def expand_files(files_or_dirs):
	"""Expand a mix of file and directory arguments into a list of file Paths."""
	paths = []
	for entry in files_or_dirs:
		p = Path(entry)
		if p.is_dir():
			for f in p.rglob("*"):
				if f.is_file():
					paths.append(f)
		elif p.is_file():
			paths.append(p)
		else:
			sys.stderr.write("Warning: {} does not exist\n".format(p))
	return paths

def main():
	p = argparse.ArgumentParser(
		prog="rename_branch.py",
		formatter_class=argparse.RawTextHelpFormatter,
		description="""\
Support python version 3.5
Replace label: //OLD/ -> //NEW/ and //OLD: -> //NEW:
The label names as below are static and need to be manually modified when
branching. This utility helps to rename labels. Examples of labels
corresponding to their branches:

//MAIN/include/rogue/rogue:include_headers
//REL/25.3/include/rogue:include_headers
//REL/6834292/rogue_km/include/rogue:include_headers

e.g., To rename from MAIN to REL/25.3 in labels, do:
$ cd $DDK_ROOT/build/bazel
$ python3 rename_branch.py MAIN REL/25.3 overlay config_to_bazelrc.sh
or
$ python3 rename_branch.py $(grep -Pom1 '^\s*#@Package\s*//\K\S+(?=:)' overlay/BUILD.bazel)  REL/25.3  overlay config_to_bazelrc.sh
""",
	)
	p.add_argument("old", help="Old branch label (e.g. MAIN)")
	p.add_argument("new", help="New branch label (e.g. REL/25.3)")
	p.add_argument("inputs", nargs="+", help="Files or directories to process")
	args = p.parse_args()
	if args.old == args.new:
		print("Doing nothing as args are the same {}, {}".format(args.old, args.new))
		return
	all_files = expand_files(args.inputs)

	for f in all_files:
		if f.suffix in (".bazel", ".bzl", ".sh"):
			inplace_edit(f, args.old, args.new)

if __name__ == "__main__":
	main()
