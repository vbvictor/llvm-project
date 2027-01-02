#!/usr/bin/env python3
#
# ===-----------------------------------------------------------------------===#
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#
# ===-----------------------------------------------------------------------===#

"""

Clang Static Analyzer Check Docs Checker
========================================

This wrapper script runs `gen-static-analyzer-docs.py` on a temporary copy of
the documentation and fails if the result differs from the committed files.
"""

import difflib
import glob
import os
import shutil
import subprocess
import sys
import tempfile
from typing import Dict, Final

ROOT_DIR: Final = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../..")
CHECKS_DIR: Final = "clang-tools-extra/docs/clang-tidy/checks"
GENERATOR: Final = f"{CHECKS_DIR}/gen-static-analyzer-docs.py"
GENERATOR_INPUTS: Final = (
    CHECKS_DIR,
    "clang/docs/analyzer",
    "clang/include/clang/StaticAnalyzer/Checkers",
)


def read_docs(root: str) -> Dict[str, str]:
    checks_dir = os.path.join(root, CHECKS_DIR)
    docs = {}
    for path in [
        os.path.join(checks_dir, "list.md"),
        *glob.glob(os.path.join(checks_dir, "clang-analyzer", "*.md")),
    ]:
        with open(path, "r", encoding="utf-8") as f:
            docs[os.path.relpath(path, root).replace(os.sep, "/")] = f.read()
    return docs


def generate_docs() -> Dict[str, str]:
    with tempfile.TemporaryDirectory() as temp_root:
        for path in GENERATOR_INPUTS:
            shutil.copytree(os.path.join(ROOT_DIR, path), os.path.join(temp_root, path))

        result = subprocess.run(
            [sys.executable, os.path.join(temp_root, GENERATOR)],
            # The generator relies on the default encoding.
            env={**os.environ, "PYTHONUTF8": "1"},
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            encoding="utf-8",
        )
        if result.returncode != 0:
            sys.exit(f"{result.stdout}\nerror: {GENERATOR} failed.")

        return read_docs(temp_root)


def main() -> int:
    committed = read_docs(ROOT_DIR)
    generated = generate_docs()
    if committed == generated:
        return 0

    for path in sorted(committed.keys() | generated.keys()):
        sys.stdout.writelines(
            difflib.unified_diff(
                committed.get(path, "").splitlines(True),
                generated.get(path, "").splitlines(True),
                f"a/{path}" if path in committed else "/dev/null",
                f"b/{path}" if path in generated else "/dev/null",
            )
        )
    sys.stdout.flush()

    sys.stderr.write(
        "\nerror: clang-tidy documentation of the Clang Static Analyzer checks is"
        " out of date.\n"
        "Fix it by running this command from the root of the repository"
        " (llvm-tblgen must be in PATH):\n\n"
        f'  PATH="build/bin:$PATH" python3 {GENERATOR}\n\n'
    )
    return 1


if __name__ == "__main__":
    sys.exit(main())
