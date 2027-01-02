#!/usr/bin/env python3
"""Compare validated saved C99 images with the host C compiler and the SDK driver."""

import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

PACKAGE = Path(__file__).resolve().parent.parent
TOOLS = PACKAGE.parents[1] / "tools/frontend_package.py"


def native_output(package, output, source="tests/main.c"):
    with tempfile.TemporaryDirectory(prefix="c99-oracle-", dir=output) as temporary:
        program = Path(temporary) / "main"
        subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O2", "-fno-builtin",
                        *(["-pthread"] if source.startswith("tests/pthread_") else []),
                        str(package / source), "-o", str(program)], check=True)
        return subprocess.check_output([str(program)], text=True)


def pthread_workers_output(package, output):
    return native_output(package, output, "tests/pthread_workers.c")


def pthread_futex_output(package, output):
    return native_output(package, output, "tests/pthread_futex.c")


def pthread_tls_output(package, output):
    return native_output(package, output, "tests/pthread_tls.c")


def pthread_stack_output(package, output):
    return "pthread stack ok\n"


def pthread_child_output(package, output):
    return native_output(package, output, "tests/pthread_child.c")


def main_args_output(package, output):
    return native_output(package, output, "tests/main_args.c")


def static_values_output(package, output):
    return ("types 6 6 6 6\n"
            "calls 17 23 31 32\n"
            "initialized 6 6 41 42\n"
            "deferred 6 6 51 52\n"
            "copied 6 6 43 42\n"
            "mixed 7 3.5 2 44 8.25\n"
            "order 1 2 12 zero 1 text 1\n"
            "names first second\n")


def boolean_values_output(package, output):
    return "1 1 1 1\n3 1 1 1\n"


def adjacent_strings_output(package, output):
    return native_output(package, output, "tests/adjacent_strings.c")


def constant_tables_output(package, output):
    return native_output(package, output, "tests/constant_tables.c")


def function_results_output(package, output):
    return native_output(package, output, "tests/function_results.c")


def real_texts_output(package, output):
    return native_output(package, output, "tests/real_texts.c")


def line_input_output(package, output):
    return native_output(package, output, "tests/line_input.c")


def wide_locale_output(package, output):
    return native_output(package, output, "tests/wide_locale.c")


def time_r_output(package, output):
    return native_output(package, output, "tests/time_r.c")


def errno_output(package, output):
    return native_output(package, output, "tests/errno_values.c")


def sys_wait_output(package, output):
    return native_output(package, output, "tests/sys_wait.c")


def fork_child_output(package, output):
    return native_output(package, output, "tests/fork_child.c")


def child_signal_output(package, output):
    return native_output(package, output, "tests/child_signal.c")


def tcp_loopback_output(package, output):
    return native_output(package, output, "tests/tcp_loopback.c")


def getrandom_output(package, output):
    return native_output(package, output, "tests/getrandom.c")


def pidfd_output(package, output):
    return native_output(package, output, "tests/pidfd.c")


def spawn_child_output(package, output):
    return native_output(package, output, "tests/spawn_child.c")


def process_path_output(package, output):
    return native_output(package, output, "tests/process_path.c")


def peer_credentials_output(package, output):
    return native_output(package, output, "tests/peer_credentials.c")


def pipe_size_output(package, output):
    return native_output(package, output, "tests/pipe_size.c")


def sys_types_output(package, output):
    return native_output(package, output, "tests/sys_types.c")


def short_moves_output(package, output):
    return "0 wrong\n"


def numbered_fibers_output(package, output):
    return "outside 0\nfirst 1\n115 turns, 115, raised 13\n"


def sha256_blocks_output(package, output):
    # The state after five blocks, without the padding that a digest adds.
    several = "0dc69d9f1d00563ed68296e8013464e9f435df2489a98453c3366bf6e431b534"
    return "\n".join([hashlib.sha256(b"abc").hexdigest() + "0" * 8] + [several + "0" * 8] * 3) + "\n"


FIXTURES = (("c99-frontend", "tests/main.c", native_output),
            ("c99-pthread-workers", "tests/pthread_workers.c", pthread_workers_output),
            ("c99-pthread-futex", "tests/pthread_futex.c", pthread_futex_output),
            ("c99-pthread-tls", "tests/pthread_tls.c", pthread_tls_output),
            ("c99-pthread-stack", "tests/pthread_stack.c", pthread_stack_output),
            ("c99-pthread-child", "tests/pthread_child.c", pthread_child_output),
            ("c99-main-args", "tests/main_args.c", main_args_output),
            ("c99-line-input", "tests/line_input.c", line_input_output),
            ("c99-wide-locale", "tests/wide_locale.c", wide_locale_output),
            ("c99-time-r", "tests/time_r.c", time_r_output),
            ("c99-errno", "tests/errno_values.c", errno_output),
            ("c99-sys-types", "tests/sys_types.c", sys_types_output),
            ("c99-process-path", "tests/process_path.c", process_path_output),
            ("c99-pipe-size", "tests/pipe_size.c", pipe_size_output),
            ("c99-peer-credentials", "tests/peer_credentials.c", peer_credentials_output),
            ("c99-tcp-loopback", "tests/tcp_loopback.c", tcp_loopback_output),
            ("c99-getrandom", "tests/getrandom.c", getrandom_output),
            ("c99-pidfd", "tests/pidfd.c", pidfd_output),
            ("c99-fork-child", "tests/fork_child.c", fork_child_output),
            ("c99-child-signal", "tests/child_signal.c", child_signal_output),
            ("c99-spawn-child", "tests/spawn_child.c", spawn_child_output),
            ("c99-sys-wait", "tests/sys_wait.c", sys_wait_output),
            ("c99-static-values", "tests/static_values.c", static_values_output),
            ("c99-boolean-values", "tests/boolean_values.c", boolean_values_output),
            ("c99-adjacent-strings", "tests/adjacent_strings.c", adjacent_strings_output),
            ("c99-constant-tables", "tests/constant_tables.c", constant_tables_output),
            ("c99-function-results", "tests/function_results.c", function_results_output),
            ("c99-real-texts", "tests/real_texts.c", real_texts_output),
            ("c99-sha256-blocks", "tests/sha256_blocks.c", sha256_blocks_output),
            ("c99-short-moves", "tests/short_moves.c", short_moves_output),
            ("c99-numbered-fibers", "tests/numbered_fibers.c", numbered_fibers_output))


def tools():
    module = {"__name__": "frontend_package", "__file__": str(TOOLS)}
    exec(compile(TOOLS.read_bytes(), str(TOOLS), "exec"), module)
    return module


def verify(compiler, runner, validator, package, output, env):
    return tools()["verify_fixtures"](package, FIXTURES, compiler, runner, validator,
                                      output, env)


if __name__ == "__main__":
    tools()["sdk_driver_main"](PACKAGE, FIXTURES, __doc__)
