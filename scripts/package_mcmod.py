#!/usr/bin/env python3
"""Assemble the .mcmod from a built library.

The .so is copied, never rebuilt, so the archive and the standalone artifact are
the same bytes.

Usage: package_mcmod.py --so <libDynamicBrightness.so> --out <dir> [--no-colour]
"""

from __future__ import annotations

import argparse
import hashlib
import re
import json
import sys
import tomllib
import zipfile
from pathlib import Path

GREEN = "\033[32m"
CYAN = "\033[36m"
RESET = "\033[0m"


def colour(text: str, code: str, enabled: bool) -> str:
    return f"{code}{text}{RESET}" if enabled else text


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--so", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--icon", type=Path)
    parser.add_argument("--no-colour", action="store_true")
    args = parser.parse_args()
    use_colour = not args.no_colour and sys.stdout.isatty()

    root = Path(__file__).resolve().parent.parent
    lip = tomllib.loads((root / "lip.toml").read_text())
    versions = tomllib.loads((root / "versions.toml").read_text())
    if not args.so.is_file():
        raise SystemExit(f"library not found: {args.so}")

    digest = hashlib.sha256(args.so.read_bytes()).hexdigest()
    # Every key here is read by something: the preloader reads type, entry, icon, name,
    # author and version; the launcher validates name as a folder name and reads
    # minecraft_versions. Nothing else is written, because an unread field is a field that
    # will drift from reality unnoticed.
    #
    # The launcher's folder-name pattern is [A-Za-z0-9][A-Za-z0-9._-]*, so a display name
    # with a space fails installation.
    name = lip["info"]["name"].replace(" ", "")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", name):
        raise SystemExit(f"'{name}' is not a valid mod folder name for the launcher")

    manifest = {
        "type": "preload-native",
        "name": name,
        "description": lip["info"]["description"],
        "author": "Priyanshu Raj",
        "version": lip["version"],
        "entry": args.so.name,
        # The launcher compares these against the game's four-part version string
        # (1.26.71.1), so a bare 1.26.71 never matches. It turns "*" into ".*" and
        # anchors the result, so "1.26.71.*" covers every build of that minor.
        "minecraft_versions": [f"{v}.*" for v in versions["supported"]],
    }
    if args.icon and args.icon.is_file():
        manifest["icon"] = "icon.png"

    args.out.mkdir(parents=True, exist_ok=True)
    archive = args.out / "DynamicBrightness.mcmod"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as bundle:
        bundle.writestr("manifest.json", json.dumps(manifest, separators=(",", ":")))
        bundle.write(args.so, args.so.name)
        if args.icon and args.icon.is_file():
            bundle.write(args.icon, "icon.png")

    print(colour(f"packaged {archive.name}", CYAN, use_colour))
    print(f"  version   {manifest['version']}")
    print(f"  minecraft {', '.join(versions['supported'])}")
    print(f"  sha256    {digest}")
    print(colour(f"wrote {archive}", GREEN, use_colour))
    return 0


if __name__ == "__main__":
    sys.exit(main())
