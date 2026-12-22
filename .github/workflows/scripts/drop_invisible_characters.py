#! /usr/bin/env python3
#                          __  __            _
#                       ___\ \/ /_ __   __ _| |_
#                      / _ \\  /| '_ \ / _` | __|
#                     |  __//  \| |_) | (_| | |_
#                      \___/_/\_\ .__/ \__,_|\__|
#                               |_| XML parser
#
# Copyright (c) 2026 Sebastian Pipping <sebastian@pipping.org>
# Licensed under the MIT license:
#
# Permission is  hereby granted,  free of charge,  to any  person obtaining
# a  copy  of  this  software   and  associated  documentation  files  (the
# "Software"),  to  deal in  the  Software  without restriction,  including
# without  limitation the  rights  to use,  copy,  modify, merge,  publish,
# distribute, sublicense, and/or sell copies of the Software, and to permit
# persons  to whom  the Software  is  furnished to  do so,  subject to  the
# following conditions:
#
# The above copyright  notice and this permission notice  shall be included
# in all copies or substantial portions of the Software.
#
# THE  SOFTWARE  IS  PROVIDED  "AS  IS",  WITHOUT  WARRANTY  OF  ANY  KIND,
# EXPRESS  OR IMPLIED,  INCLUDING  BUT  NOT LIMITED  TO  THE WARRANTIES  OF
# MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN
# NO EVENT SHALL THE AUTHORS OR  COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
# DAMAGES OR  OTHER LIABILITY, WHETHER  IN AN  ACTION OF CONTRACT,  TORT OR
# OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE
# USE OR OTHER DEALINGS IN THE SOFTWARE.

import re
import sys
from argparse import ArgumentParser

invisible_char = re.compile("[\u200b\u200c\u200d\u2060\ufeff]")

parser = ArgumentParser()
parser.add_argument("filenames", nargs="+", default=[])
filenames = parser.parse_args().filenames

all_files_good_already = True
for filename in filenames:
    with open(filename, encoding="utf-8") as f:
        lines = f.readlines()

    needs_fixing = False
    for i, line in enumerate(lines):
        fixed = re.sub(invisible_char, "", line)
        if fixed != line:
            needs_fixing = True
            annotated = re.sub(invisible_char, "<HERE>", line)
            print(f"{filename}:{i + 1}: {annotated}")
            lines[i] = fixed

    if needs_fixing:
        all_files_good_already = False
        with open(filename, "w", encoding="utf-8") as f:
            f.write("".join(lines))
        print(f"{filename} adjusted.")

if not all_files_good_already:
    sys.exit(1)

print(f"All good, {len(filenames)} file(s) checked, no invisible characters found.")
