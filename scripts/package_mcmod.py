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


def default_config(root: Path) -> str:
    """The default settings, read out of the C++ header.

    The struct in include/dynbright/settings.hpp is the only place the defaults are
    written. Parsing it here means a package cannot ship a config file that disagrees with
    what the mod would write on first run.
    """
    header = (root / "include/dynbright/settings.hpp").read_text()
    body = header[header.index("struct Settings {") : header.index("};", header.index("struct Settings {"))]
    values: dict[str, object] = {}
    for kind, name, literal in re.findall(
        r"\b(float|bool|int|std::string)\s+(\w+)\s*=\s*([^;]+);", body
    ):
        if kind == "float":
            values[name] = float(literal.rstrip("f"))
        elif kind == "int":
            values[name] = int(literal)
        elif kind == "bool":
            values[name] = literal.strip() == "true"
        else:
            values[name] = literal.strip().strip('"')
    if len(values) < 10:
        raise SystemExit("could not read the settings defaults out of settings.hpp")
    # Same order the module writes, so a diff between the shipped file and a written one
    # is empty rather than a reordering.
    ordered = {key: values[key] for key in (
        "brightOverworld", "brightNether", "brightEnd", "brightCustom", "brightUnknown",
        "adaptive", "nightStrength", "fadeSeconds",
        "dimOverworld", "dimNether", "dimEnd", "dimCustom", "dimUnknown",
        "logToLogcat", "logToFile", "logLevel", "forceDimension", "forceClock",
    )}
    ordered = {"schema": 1, **ordered}
    # Minified to match what the mod writes on save, so the file does not change shape
    # the first time a setting is touched.
    return json.dumps(ordered, separators=(",", ":")) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--so", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument(
        "--icon",
        type=Path,
        help="package icon; assets/icon-128.png is used when this is omitted, because a "
             "512 px master is 300 KB of an archive that ships over mobile data",
    )
    parser.add_argument("--no-colour", action="store_true")
    args = parser.parse_args()
    use_colour = not args.no_colour and sys.stdout.isatty()

    root = Path(__file__).resolve().parent.parent
    try:
        lip = tomllib.loads((root / "lip.toml").read_text())
        versions = tomllib.loads((root / "versions.toml").read_text())
    except FileNotFoundError as missing:
        raise SystemExit(f"cannot package: {missing.filename} is missing") from None
    except tomllib.TOMLDecodeError as bad:
        raise SystemExit(f"cannot package: {bad}") from None
    for section, key in (("lip.toml", "id"), ("lip.toml", "version"), ("lip.toml", "info")):
        if key not in lip:
            raise SystemExit(f"cannot package: lip.toml has no '{key}'")
    if "supported" not in versions:
        raise SystemExit("cannot package: versions.toml has no 'supported' list")
    if not args.so.is_file():
        raise SystemExit(f"library not found: {args.so}")

    if args.icon is None:
        small = root / "assets" / "icon-128.png"
        if small.is_file():
            args.icon = small

    # A package without an icon installs with a blank tile, and nothing says why.
    if args.icon is None or not args.icon.is_file():
        raise SystemExit(
            f"icon not found: {args.icon}. Pass --icon assets/icon.png; a package without "
            f"one installs with a blank tile."
        )

    # The launcher only loads an Android arm64 library; anything else fails at load time
    # with no useful message.
    header = args.so.open("rb").read(20)
    if header[:4] != b"\x7fELF":
        raise SystemExit(f"{args.so.name} is not an ELF shared library")
    if header[18:20] != b"\xb7\x00":
        machine = int.from_bytes(header[18:20], "little")
        raise SystemExit(f"{args.so.name} is built for machine {machine}, not AArch64 (183)")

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
    # Level 9: the library is the bulk of the archive and deflate still gains on it,
    # while the icon is already-compressed pixels that gain nothing.
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as bundle:
        bundle.writestr("manifest.json", json.dumps(manifest, separators=(",", ":")))
        bundle.write(args.so, args.so.name)
        if args.icon and args.icon.is_file():
            bundle.write(args.icon, "icon.png")
        # Shipped so a user can edit settings before the first launch; the mod rewrites it
        # on first run if it is missing or unreadable.
        bundle.writestr("config.json", default_config(root))

    print(colour(f"packaged {archive.name}", CYAN, use_colour))
    print(f"  files     manifest.json, {args.so.name}, config.json" + (", icon.png" if "icon" in manifest else ""))
    print(f"  version   {manifest['version']}")
    print(f"  minecraft {', '.join(versions['supported'])}")
    print(f"  sha256    {digest}")
    print(colour(f"wrote {archive}", GREEN, use_colour))
    return 0


if __name__ == "__main__":
    sys.exit(main())
