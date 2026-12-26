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

import math
import os
import shutil
import signal
import subprocess
import sys
import unittest

try:
    import resource
except ImportError:
    resource = None

from argparse import ArgumentParser
from enum import Enum
from tempfile import NamedTemporaryFile, TemporaryDirectory
from textwrap import dedent
from unittest import TestCase

g_dtd: bool = True
g_ge: bool = True
g_ns: bool = True


class ExitCode(Enum):
    SUCCESS = 0
    INTERNAL_ERROR = 1
    NOT_WELLFORMED = 2
    OUTPUT_ERROR = 3
    USAGE_ERROR = 4


def on_off(truth: bool) -> str:
    return "ON" if truth else "OFF"


def xmlwf(args: list[str], preexec_fn=None) -> tuple[ExitCode, str, str]:
    completed = subprocess.run(
        ["xmlwf", *args],
        capture_output=True,
        check=False,
        preexec_fn=preexec_fn,
        text=True,
    )
    return (
        ExitCode(completed.returncode),
        completed.stdout,
        completed.stderr,
    )


def xmlwf_wellformed_utf8_input(args: list[str]) -> tuple[int, str, str]:
    with NamedTemporaryFile(mode="w") as tf:
        smiley = "\U0001f600"
        print(f"<doc>{smiley}</doc>", file=tf.file)
        tf.flush()
        return xmlwf(args + [tf.name])


class XmlwfArgumentTest(TestCase):
    def assertTransformedTo(self, args: list[str], original: str, expected_output: str):
        with NamedTemporaryFile(mode="w") as tf, TemporaryDirectory() as directory:
            print(original, end="", file=tf.file)
            tf.flush()
            expected_filename = os.path.join(directory, os.path.basename(tf.name))
            self.assertFalse(os.path.exists(expected_filename))

            exit_code, stdout, stderr = xmlwf(args + ["-d", directory, tf.name])

            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(stderr, "")

            with open(expected_filename) as f:
                actual_output = f.read()
            self.assertEqual(actual_output, expected_output)

    def test_argument_a_for_maximum_amplification(self):
        threshold_bytes = 1024**2  # i.e. 1 MiB
        doc = (
            dedent("""
                <!DOCTYPE lolz [
                    <!ENTITY lol1 "lol">
                    <!ENTITY lol2 "&lol1;&lol1;&lol1;&lol1;&lol1;&lol1;&lol1;&lol1;&lol1;&lol1;">
                ]>
                <lolz>&lol2;</lolz>
            """)
            + threshold_bytes * " "  # to exceed the threshold
        )

        for maximum_amplication, expected_returncode, stdout_endswith in [
            (100.0, ExitCode.SUCCESS, ""),
            (
                1.0,
                ExitCode.NOT_WELLFORMED,
                "limit on input amplification factor (from DTD and entities) breached\n",
            ),
        ]:
            with (
                NamedTemporaryFile(mode="w") as tf,
            ):
                print(doc, end="", file=tf.file)
                tf.flush()

                exit_code, stdout, stderr = xmlwf(
                    [
                        "-a",
                        str(maximum_amplication),
                        "-b",
                        str(threshold_bytes),
                        tf.name,
                    ]
                )

                if g_ge:
                    self.assertEqual(exit_code, expected_returncode)
                    self.assertTrue(stdout.endswith(stdout_endswith))
                    self.assertEqual(stderr, "")
                else:
                    self.assertEqual(exit_code, ExitCode.SUCCESS)
                    self.assertEqual(stdout, "")
                    self.assertEqual(
                        stderr,
                        dedent("""\
                            Warning: Given amplification limit ignored, xmlwf has been compiled without DTD/GE support.
                            Warning: Given attack threshold ignored, xmlwf has been compiled without DTD/GE support.
                        """),
                    )

    def test_argument_b_for_bytes_threshold(self):
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-b", "0"])
        if g_ge:
            self.assertEqual(exit_code, ExitCode.INTERNAL_ERROR)
            self.assertEqual(stdout, "")
            self.assertTrue(stderr.endswith("out of memory\n"))
        else:
            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(
                stderr,
                dedent("""\
                    Warning: Given attack threshold ignored, xmlwf has been compiled without DTD/GE support.
                """),
            )

    def test_argument_c_for_copy_mode__standalone(self):
        doc = "<p:r xmlns:p='scheme://host.test/'/>"
        for args in (
            ["-c"],
            ["-n", "-c"],
            ["-c", "-n"],
        ):
            self.assertTransformedTo(args, doc, doc)

    def test_argument_c_for_copy_mode__doctype_without_internal_suibset(self):
        doc = "<!DOCTYPE doc><doc/>"
        self.assertTransformedTo(["-c"], doc, doc)

    def test_argument_c_for_copy_mode__doctype_with_public_and_system(self):
        doc = "<!DOCTYPE doc PUBLIC 'one' 'two'><doc/>"
        self.assertTransformedTo(["-c"], doc, doc)

    def test_argument_c_for_copy_mode__doctype_with_system(self):
        doc = "<!DOCTYPE doc SYSTEM 'one'><doc/>"
        self.assertTransformedTo(["-c"], doc, doc)

    def test_argument_c_for_copy_mode__nested(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            NamedTemporaryFile(mode="w") as tf3,
            NamedTemporaryFile(mode="w") as tf4,
            NamedTemporaryFile(mode="w") as tf5,
            TemporaryDirectory() as directory,
        ):
            print(
                dedent(f"""\
                    <?xml version='1.0' standalone='no'?>
                    <!DOCTYPE doc SYSTEM '{tf2.name}' [
                        <!ELEMENT doc (#PCDATA)>
                        <!ELEMENT a (#PCDATA)>
                        <!ENTITY ge1 SYSTEM '{tf3.name}'>
                        <!ENTITY % pe1 SYSTEM '{tf4.name}'>
                        %pe1;
                    ]>
                    <doc>&ge1;</doc>
                """),
                end="",
                file=tf1,
            )
            print(
                dedent(f"""\
                    <?xml encoding='utf-8'?>
                    <!ENTITY % pe2 SYSTEM '{tf5.name}'>
                    <!ELEMENT b (#PCDATA)>
                    %pe2;
                """),
                end="",
                file=tf2,
            )
            print(
                dedent("""\
                    <?xml encoding='utf-8'?><a>hello external!</a>
                """).rstrip(),
                end="",
                file=tf3,
            )
            print(
                dedent("""\
                    <?xml encoding='utf-8'?>
                    <!ELEMENT c (#PCDATA)>
                """).rstrip(),
                end="",
                file=tf4,
            )
            print(
                dedent("""\
                    <?xml encoding='utf-8'?>
                    <!ELEMENT d (#PCDATA)>
                """),
                end="",
                file=tf5,
            )
            for tf in (tf1, tf2, tf3, tf4, tf5):
                tf.flush()

            exit_code, stdout, stderr = xmlwf(
                ["-c", "-x", "-p", "-d", directory, tf1.name]
            )

            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(stderr, "")

            expected_filename = os.path.join(directory, os.path.basename(tf1.name))

            with open(expected_filename) as f:
                actual_output = f.read()

            self.assertEqual(
                dedent(f"""\
                    <?xml version='1.0' standalone='no'?>
                    <!DOCTYPE doc SYSTEM '{tf2.name}' [
                        <!ELEMENT doc (#PCDATA)>
                        <!ELEMENT a (#PCDATA)>
                        <!ENTITY ge1 SYSTEM '{tf3.name}'>
                        <!ENTITY % pe1 SYSTEM '{tf4.name}'>
                        %pe1;
                    ]>
                    <doc>&ge1;</doc>
                """),
                actual_output,
            )

    def test_argument_d_for_output_directory(self):
        self.assertTransformedTo([], "<doc/>", "<doc></doc>")

    def _prepare_fsize_limit(self, directory: str):
        if (
            resource is None
            or not hasattr(resource, "RLIMIT_FSIZE")
            or not hasattr(signal, "SIGXFSZ")
        ):
            self.skipTest("RLIMIT_FSIZE / SIGXFSZ not supported on this platform")

        blksize = getattr(os.stat(directory), "st_blksize", 4096)
        if blksize <= 0 or blksize > 1024 * 1024:
            blksize = 4096

        # Keep the file size limit well above gcov .gcda files written on exit,
        # and make it a multiple of both the filesystem block size and xmlwf's
        # 16 KiB setvbuf size so writes land cleanly on stdio buffer boundaries.
        unit = (blksize * 16384) // math.gcd(blksize, 16384)
        min_limit = 512 * 1024
        limit = ((max(min_limit, unit) + unit - 1) // unit) * unit

        soft, hard = resource.getrlimit(resource.RLIMIT_FSIZE)
        if (soft != resource.RLIM_INFINITY and soft < limit) or (
            hard != resource.RLIM_INFINITY and hard < limit
        ):
            self.skipTest("Existing RLIMIT_FSIZE is too low for test")

        def limit_fsize():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (limit, hard))

        return blksize, limit, limit_fsize

    def test_argument_d_for_output_directory__write_error(self):
        with TemporaryDirectory() as directory:
            blksize, limit, limit_fsize = self._prepare_fsize_limit(directory)

            # Test sizes at and 1 byte past common stdio buffer boundaries
            # beyond `limit`, which can leave the stdio buffer empty with
            # ferror(fp) set while fclose(fp) still returns 0.
            buffer_sizes = sorted({blksize, 16384})
            for mode_args in ([], ["-c"]):
                for buf_size in buffer_sizes:
                    for delta in (0, 1):
                        total = limit + buf_size + delta
                        payload = "<d>" + ("a" * (total - 7)) + "</d>"
                        with NamedTemporaryFile(mode="w") as tf:
                            tf.write(payload)
                            tf.flush()
                            expected_filename = os.path.join(
                                directory, os.path.basename(tf.name)
                            )

                            exit_code, stdout, stderr = xmlwf(
                                [*mode_args, "-d", directory, tf.name],
                                preexec_fn=limit_fsize,
                            )

                            self.assertEqual(exit_code, ExitCode.OUTPUT_ERROR)
                            self.assertEqual(stdout, "")
                            self.assertTrue(
                                stderr.startswith(f"{expected_filename}: "),
                                f"unexpected stderr: {stderr!r}",
                            )
                            self.assertFalse(stderr.endswith(": Success\n"))
                            self.assertFalse(os.path.exists(expected_filename))

            # Also verify meta mode (-m) reports output write errors cleanly.
            with NamedTemporaryFile(mode="w") as tf:
                tf.write("<d>" + ("a" * (limit + max(buffer_sizes))) + "</d>")
                tf.flush()
                expected_filename = os.path.join(directory, os.path.basename(tf.name))

                exit_code, stdout, stderr = xmlwf(
                    ["-m", "-d", directory, tf.name],
                    preexec_fn=limit_fsize,
                )

                self.assertEqual(exit_code, ExitCode.OUTPUT_ERROR)
                self.assertEqual(stdout, "")
                self.assertTrue(
                    stderr.startswith(f"{expected_filename}: "),
                    f"unexpected stderr: {stderr!r}",
                )
                self.assertFalse(stderr.endswith(": Success\n"))
                self.assertFalse(os.path.exists(expected_filename))

    def test_argument_d_for_output_directory__write_error_with_k(self):
        with TemporaryDirectory() as directory:
            blksize, limit, limit_fsize = self._prepare_fsize_limit(directory)
            buf_sizes = sorted({blksize, 16384})

            for buf_size in buf_sizes:
                for delta in (0, 1):
                    total = limit + buf_size + delta
                    payload = "<d>" + ("a" * (total - 7)) + "</d>"
                    for keep_going in (False, True):
                        with (
                            NamedTemporaryFile(mode="w") as tf1,
                            NamedTemporaryFile(mode="w") as tf2,
                        ):
                            tf1.write(payload)
                            tf1.flush()
                            tf2.write("<ok/>")
                            tf2.flush()

                            out1 = os.path.join(directory, os.path.basename(tf1.name))
                            out2 = os.path.join(directory, os.path.basename(tf2.name))
                            args = (["-k"] if keep_going else []) + [
                                "-d",
                                directory,
                                tf1.name,
                                tf2.name,
                            ]

                            exit_code, stdout, stderr = xmlwf(
                                args, preexec_fn=limit_fsize
                            )

                            self.assertEqual(exit_code, ExitCode.OUTPUT_ERROR)
                            self.assertEqual(stdout, "")
                            self.assertTrue(
                                stderr.startswith(f"{out1}: "),
                                f"unexpected stderr: {stderr!r}",
                            )
                            self.assertFalse(os.path.exists(out1))
                            if keep_going:
                                self.assertTrue(os.path.exists(out2))
                                with open(out2) as f:
                                    self.assertEqual(f.read(), "<ok></ok>")
                                os.remove(out2)
                            else:
                                self.assertFalse(os.path.exists(out2))

    def test_argument_d_for_output_directory__write_error_and_malformed(self):
        with TemporaryDirectory() as directory:
            blksize, limit, limit_fsize = self._prepare_fsize_limit(directory)
            for buf_size in sorted({blksize, 16384}):
                for delta in (0, 1):
                    total = limit + buf_size + delta
                    # Missing closing tag triggers both a buffered write error
                    # and a parse error written to stdout (which may touch errno).
                    payload = "<d>" + ("a" * (total - 3))
                    with NamedTemporaryFile(mode="w") as tf:
                        tf.write(payload)
                        tf.flush()
                        expected_filename = os.path.join(
                            directory, os.path.basename(tf.name)
                        )

                        exit_code, stdout, stderr = xmlwf(
                            ["-d", directory, tf.name],
                            preexec_fn=limit_fsize,
                        )

                        self.assertEqual(exit_code, ExitCode.OUTPUT_ERROR)
                        self.assertNotEqual(stdout, "")
                        self.assertTrue(
                            stderr.startswith(f"{expected_filename}: "),
                            f"unexpected stderr: {stderr!r}",
                        )
                        self.assertFalse(stderr.endswith(": Success\n"))
                        self.assertNotIn("Inappropriate ioctl", stderr)
                        self.assertFalse(os.path.exists(expected_filename))

    def test_argument_e_for_encoding(self):
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-e", "us-ascii"])
        self.assertEqual(exit_code, ExitCode.NOT_WELLFORMED)
        self.assertTrue(stdout.endswith("not well-formed (invalid token)\n"))
        self.assertEqual(stderr, "")

    def test_argument_g_for_getbuffer_size__invalid(self):
        exit_code, stdout, stderr = xmlwf(["-g", "0"])
        self.assertEqual(exit_code, ExitCode.USAGE_ERROR)
        self.assertEqual(stdout, "")
        self.assertTrue(stderr.startswith("invalid buffer size"))

    def test_argument_g_for_getbuffer_size__valid(self):
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-g", "1"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_h_for_help(self):
        exit_code, stdout, stderr = xmlwf(["-h"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertTrue(stderr.startswith("usage:"))

    def test_argument_help(self):
        exit_code, stdout, stderr = xmlwf(["-h"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertTrue(stderr.startswith("usage:"))

    def test_argument_k_for_keep_processing__enabled(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            TemporaryDirectory() as directory,
        ):
            print("malformed", file=tf1)
            print("<wellformed/>", file=tf2)
            tf1.flush()
            tf2.flush()

            exit_code, stdout, stderr = xmlwf(
                ["-k", "-d", directory, tf1.name, tf2.name]
            )

            self.assertEqual(exit_code, ExitCode.NOT_WELLFORMED)
            self.assertTrue(stdout.endswith("syntax error\n"))
            self.assertEqual(stderr, "")

            expected_filename_f1 = os.path.join(directory, os.path.basename(tf1.name))
            expected_filename_f2 = os.path.join(directory, os.path.basename(tf2.name))

            self.assertFalse(os.path.exists(expected_filename_f1))
            self.assertTrue(os.path.exists(expected_filename_f2))  # this is key

    def test_argument_k_for_keep_processing__disabled(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            TemporaryDirectory() as directory,
        ):
            print("malformed", file=tf1)
            print("<wellformed/>", file=tf2)
            tf1.flush()
            tf2.flush()

            exit_code, stdout, stderr = xmlwf(
                ["-d", directory, tf1.name, tf2.name]  # i.e. no "-k"
            )

            self.assertEqual(exit_code, ExitCode.NOT_WELLFORMED)
            self.assertTrue(stdout.endswith("syntax error\n"))
            self.assertEqual(stderr, "")

            expected_filename_f1 = os.path.join(directory, os.path.basename(tf1.name))
            expected_filename_f2 = os.path.join(directory, os.path.basename(tf2.name))

            self.assertFalse(os.path.exists(expected_filename_f1))
            self.assertFalse(os.path.exists(expected_filename_f2))  # this is key

    def test_argument_m_for_meta_mode(self):
        with NamedTemporaryFile(mode="w") as tf, TemporaryDirectory() as directory:
            print("<hello key1='value1' key2='value2'/>", file=tf)
            tf.flush()

            expected_filename = os.path.join(directory, os.path.basename(tf.name))
            self.assertFalse(os.path.exists(expected_filename))

            exit_code, stdout, stderr = xmlwf(["-m", "-d", directory, tf.name])

            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(stderr, "")

            with open(expected_filename) as f:
                actual_output = f.read()
            self.assertEqual(
                actual_output,
                dedent(f"""\
                    <document>
                    <starttag name="hello" uri="{tf.name}" byte="0" nbytes="36" line="1" col="0">
                    <attribute name="key1" value="value1"/>
                    <attribute name="key2" value="value2"/>
                    </starttag>
                    <endtag name="hello" uri="{tf.name}" byte="36" nbytes="0" line="1" col="36"/>
                    </document>
                """),
            )

    def test_argument_n_lower_for_namespace(self):
        self.assertTransformedTo(
            ["-n"],
            dedent("""
                <a:hello
                    a:key1='value11'
                    b:key1='value21'
                    xmlns:a='https://aaa.test/'
                    xmlns:b='https://bbb.test/'
                />
            """),
            "<n1:hello "
            'xmlns:n1="https://aaa.test/" '
            'n2:key1="value11" '
            'xmlns:n2="https://aaa.test/" '
            'n3:key1="value21" '
            'xmlns:n3="https://bbb.test/">'
            "</n1:hello>",
        )

    def test_argument_n_upper_for_doctype_and_notations(self):
        # NOTE: This is a mere smoke test
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-N"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_p_for_parameter_entities__with_x(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            TemporaryDirectory() as directory,
        ):
            print(f"<!DOCTYPE doc SYSTEM '{tf2.name}'><doc>&ge;</doc>", file=tf1)
            print("<!ENTITY ge 'hello external!'>", file=tf2)
            tf1.flush()
            tf2.flush()

            exit_code, stdout, stderr = xmlwf(["-p", "-x", "-d", directory, tf1.name])

            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(stderr, "")

            expected_filename = os.path.join(directory, os.path.basename(tf1.name))

            with open(expected_filename) as f:
                actual_output = f.read()

            if g_dtd:
                self.assertEqual(actual_output, "<doc>hello external!</doc>")
            else:
                self.assertEqual(actual_output, "<doc></doc>")

    def test_argument_q_for_quadratic_runtime_allowance(self):
        # NOTE: This test is rather superficial because there
        #       is no way of testing for qudaratic runtime easily
        #       and without making the tests slow
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-q"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_r_for_read_calls(self):
        # NOTE: This is a mere smoke test
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-r"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_s_for_standalone(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            TemporaryDirectory() as directory,
        ):
            print(f"<!DOCTYPE doc SYSTEM '{tf2.name}'><doc>&ge;</doc>", file=tf1)
            tf1.flush()

            exit_code, stdout, stderr = xmlwf(["-s", "-d", directory, tf1.name])

            self.assertEqual(exit_code, ExitCode.NOT_WELLFORMED)
            self.assertTrue(stdout.endswith("document is not standalone\n"))
            self.assertEqual(stderr, "")

    def test_argument_t_for_timing_only(self):
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-t"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_v_for_version(self):
        exit_code, stdout, stderr = xmlwf(["-v"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertTrue(stdout.startswith("xmlwf using expat_"))
        self.assertEqual(stderr, "")

    def test_argument_version(self):
        exit_code, stdout, stderr = xmlwf(["--version"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertTrue(stdout.startswith("xmlwf using expat_"))
        self.assertEqual(stderr, "")

    def test_argument_w_for_windows_code_page(self):
        # NOTE: This is a mere smoke test
        exit_code, stdout, stderr = xmlwf_wellformed_utf8_input(["-w"])
        self.assertEqual(exit_code, ExitCode.SUCCESS)
        self.assertEqual(stdout, "")
        self.assertEqual(stderr, "")

    def test_argument_x_for_external_entities(self):
        with (
            NamedTemporaryFile(mode="w") as tf1,
            NamedTemporaryFile(mode="w") as tf2,
            TemporaryDirectory() as directory,
        ):
            print(
                dedent(f"""
                    <!DOCTYPE doc [
                        <!ENTITY ge SYSTEM '{tf2.name}'>
                    ]>
                    <doc>&ge;</doc>
                """),
                file=tf1,
            )
            print("hello external!", end="", file=tf2)
            tf1.flush()
            tf2.flush()

            exit_code, stdout, stderr = xmlwf(["-x", "-d", directory, tf1.name])

            self.assertEqual(exit_code, ExitCode.SUCCESS)
            self.assertEqual(stdout, "")
            self.assertEqual(stderr, "")

            expected_filename = os.path.join(directory, os.path.basename(tf1.name))

            with open(expected_filename) as f:
                actual_output = f.read()

            if g_ge:
                self.assertEqual(actual_output, "<doc>hello external!</doc>")
            else:
                self.assertEqual(actual_output, "<doc>&amp;ge;</doc>")


if __name__ == "__main__":
    parser = ArgumentParser()
    parser.add_argument("--without-dtd", dest="dtd", default=True, action="store_false")
    parser.add_argument("--without-ge", dest="ge", default=True, action="store_false")
    parser.add_argument("--without-ns", dest="ns", default=True, action="store_false")

    config = parser.parse_args()

    sys.argv = sys.argv[:1]  # so that our arguments do not break `unittest.main` below

    g_dtd = config.dtd and config.ge
    g_ge = config.ge
    g_ns = config.ns

    print(
        dedent(f"""\
            Testing xmlwf from {shutil.which("xmlwf")}...

            Assumed Features:
              DTD support .............. {on_off(g_dtd)}
              General entities ......... {on_off(g_ge)}
              Namespace support ........ {on_off(g_ns)}
        """)
    )

    unittest.main(verbosity=2)
