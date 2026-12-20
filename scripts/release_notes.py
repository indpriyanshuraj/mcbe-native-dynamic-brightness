#!/usr/bin/env python3
"""Print the changelog section for a version, for use as release notes.

Fails if the section is missing or empty: a release without notes is a release
nobody can read.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", required=True)
    parser.add_argument("--file", type=Path, default=Path("CHANGELOG.md"))
    args = parser.parse_args()

    text = args.file.read_text()
    version = args.version.lstrip("v")
    pattern = re.compile(rf"^## \[{re.escape(version)}\].*?$(.*?)(?=^## \[|\Z)", re.M | re.S)
    match = pattern.search(text)
    if match is None:
        print(f"no changelog section for {version}", file=sys.stderr)
        return 1
    body = match.group(1).strip()
    if not body:
        print(f"changelog section for {version} is empty", file=sys.stderr)
        return 1
    print(body)
    return 0


if __name__ == "__main__":
    sys.exit(main())
