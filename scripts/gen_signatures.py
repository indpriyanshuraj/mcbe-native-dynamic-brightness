#!/usr/bin/env python3
"""Turn the signature and offset data files into a generated header.

Only the signatures this mod actually declares are compiled in, so the binary
carries no dead table. Run by the xmake `signatures` rule before compiling.

Exit codes: 0 ok, 1 malformed input, 2 missing input.
"""

from __future__ import annotations

import argparse
import re
import sys
import tomllib
from pathlib import Path

RESET = "\033[0m"
RED = "\033[31m"
GREEN = "\033[32m"
YELLOW = "\033[33m"
CYAN = "\033[36m"

MIN_PATTERN_BYTES = 8
MAX_WILDCARD_RATIO = 0.85


def colour(text: str, code: str, enabled: bool) -> str:
    return f"{code}{text}{RESET}" if enabled else text


def parse_pattern(pattern: str, source: Path) -> tuple[list[int], list[bool]]:
    tokens = pattern.split()
    if len(tokens) < MIN_PATTERN_BYTES:
        raise SystemExit(
            f"{source}: pattern has {len(tokens)} bytes, need at least {MIN_PATTERN_BYTES}"
        )
    values: list[int] = []
    wildcards: list[bool] = []
    for token in tokens:
        if token in ("?", "??"):
            values.append(0)
            wildcards.append(True)
        else:
            try:
                values.append(int(token, 16))
            except ValueError:
                raise SystemExit(
                    f"{source}: '{token}' is not a hex byte. Write two hex digits per byte "
                    f"(1E, not 0x1E) and a single '?' per wildcard."
                ) from None
            wildcards.append(False)
    ratio = wildcards.count(True) / len(wildcards)
    if ratio > MAX_WILDCARD_RATIO:
        raise SystemExit(f"{source}: {ratio:.0%} of the pattern is wildcards, too loose")
    return values, wildcards


def load_versions(root: Path) -> list[str]:
    data = tomllib.loads((root / "versions.toml").read_text())
    versions = data.get("supported", [])
    if not versions:
        raise SystemExit("versions.toml lists no supported versions")
    return versions


def pattern_for(entry: dict, version: str) -> tuple[str, int]:
    """A per-version override wins; otherwise the default applies to every version."""
    override = entry.get("overrides", {}).get(version)
    if override:
        return override.get("pattern", entry["pattern"]), override.get("anchor", entry.get("anchor", 0))
    return entry["pattern"], entry.get("anchor", 0)


def load_signatures(root: Path) -> list[dict]:
    found = []
    seen = set()
    for path in sorted((root / "signatures").glob("*.toml")):
        data = tomllib.loads(path.read_text())
        for field in ("id", "kind", "pattern"):
            if field not in data:
                raise SystemExit(f"{path}: missing '{field}'")
        if not isinstance(data.get("versions"), list):
            raise SystemExit(f"{path}: 'versions' must be a list of the builds it was verified on")
        if "overrides" in data and not isinstance(data["overrides"], dict):
            raise SystemExit(f"{path}: 'overrides' must be a table keyed by version")
        if data["id"] in seen:
            raise SystemExit(f"{path}: duplicate id '{data['id']}'")
        seen.add(data["id"])
        if data["kind"] not in ("function", "vtable", "data"):
            raise SystemExit(f"{path}: unknown kind '{data['kind']}'")
        data["_source"] = path
        data["_bytes"], data["_wildcards"] = parse_pattern(data["pattern"], path)
        found.append(data)
    if not found:
        raise SystemExit("no signature files found under signatures/")
    return found


def load_offsets(root: Path) -> list[dict]:
    path = root / "offsets" / "world.toml"
    if not path.is_file():
        return []
    return tomllib.loads(path.read_text()).get("offset", [])


def sanitise(version: str) -> str:
    """A C++ identifier fragment for a version string.

    Every non-alphanumeric becomes an underscore, so two different versions could collide
    (1.26.70 and 1-26-70 both become 1_26_70) and emit the same symbol twice. Callers check
    for that rather than trusting this to be injective.
    """
    return re.sub(r"[^0-9A-Za-z]", "_", version)


def available(entry: dict, version: str) -> bool:
    """A signature is available on the builds its `versions` list names."""
    return version in entry.get("versions", [])


def version_fingerprint(signatures: list[dict], offsets: list[dict], version: str) -> tuple:
    """Everything that decides behaviour for one build, absent signatures included."""
    patterns = tuple(
        (entry["id"],) + (pattern_for(entry, version) if available(entry, version) else ("", 0))
        for entry in signatures
    )
    # Offsets are always present; whether they are used depends on the signature that
    # reads them, not on the offset itself.
    values = tuple(offset_value(entry, version) for entry in offsets)
    return patterns, values


def offset_value(entry: dict, version: str) -> int:
    override = entry.get("overrides", {}).get(version)
    if override:
        return override.get("value", entry["value"])
    return entry["value"]


def group_versions(signatures: list[dict], offsets: list[dict], versions: list[str]) -> list[dict]:
    """Collapse builds that behave identically, and refuse builds that cannot be told apart.

    Two builds with the same patterns and the same offsets are one set: there is
    nothing to choose between them, so they share a label instead of pretending the
    newer one won. Two builds with the same patterns but different offsets are a
    build error, because at runtime nothing can distinguish them and picking either
    one is a guess that reads the wrong memory.
    """
    groups: dict[tuple, list[str]] = {}
    for version in versions:
        fingerprint = version_fingerprint(signatures, offsets, version)
        groups.setdefault(fingerprint, []).append(version)

    first_with_patterns: dict[tuple, list[str]] = {}
    for (patterns, values), members in groups.items():
        if patterns in first_with_patterns:
            raise SystemExit(
                f"{' and '.join(members)} and {' and '.join(first_with_patterns[patterns])} "
                f"have identical signature patterns but different offsets. At runtime nothing "
                f"can tell them apart, so one of them would read the wrong memory. Change a "
                f"pattern for one of the builds, or drop it from versions.toml."
            )
        first_with_patterns[patterns] = members

    ordered = []
    for (patterns, values), members in groups.items():
        ordered.append(
            {
                "label": " + ".join(members),
                "tag": sanitise(members[0]),
                "members": members,
                "patterns": patterns,
                "offsets": values,
            }
        )
    # Newest first, by the order given in versions.toml.
    ordered.sort(key=lambda group: versions.index(group["members"][0]))
    return ordered


def load_discriminators(root: Path) -> dict[str, list[str]]:
    """Optional per-version patterns that identify a build before anything is resolved.

    They live under a [discriminators] table in versions.toml, keyed by version. Without
    them the resolver falls back to the set that fully resolves, which is a weaker claim.
    """
    data = tomllib.loads((root / "versions.toml").read_text())
    table = data.get("discriminators", {})
    if not isinstance(table, dict):
        raise SystemExit("versions.toml: [discriminators] must be a table of version = [patterns]")
    return {str(version): list(patterns) for version, patterns in table.items()}


def emit_header(signatures: list[dict], offsets: list[dict], versions: list[str], out: Path,
                discriminators: dict[str, list[str]]) -> None:
    lines = [
        "// Generated by scripts/gen_signatures.py. Do not edit.",
        "#pragma once",
        "",
        "#include <array>",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <span>",
        "#include <string_view>",
        "",
        "namespace dynbright::generated {",
        "",
        "enum class SignatureId : std::uint16_t {",
    ]
    for entry in signatures:
        lines.append(f"    {entry['id']},")
    lines += [
        "    Count,",
        "};",
        "",
        "inline constexpr std::array<std::string_view,",
              "                             static_cast<std::size_t>(SignatureId::Count)>",
              "    kNames{{"]
    for entry in signatures:
        lines.append(f'        "{entry["id"]}",')
    lines += ["    }};", ""]

    # One table per distinct behaviour, so a pattern that differs between builds is a
    # data change rather than a code change.
    groups = group_versions(signatures, offsets, versions)

    # One pool of distinct patterns: two builds that share a pattern share its slot, so
    # it is compiled once and scanned once.
    pool: list[str] = []
    pool_index: dict[str, int] = {}

    def intern(pattern: str) -> int:
        if pattern not in pool_index:
            pool_index[pattern] = len(pool)
            pool.append(pattern)
        return pool_index[pattern]

    # An empty pattern means the signature does not exist on that build. It becomes a
    # sentinel rather than a pattern, so the resolver skips it and does not count it as
    # required.
    for group in groups:
        group["indices"] = [
            (sid, intern(pat) if pat else 0xFFFF, anchor)
            for (sid, pat, anchor) in group["patterns"]
        ]

    # Pre-compiled patterns. The ASCII form is a debugging aid that costs bytes and a
    # runtime parse; the binary form is what the scanner wants and it also lets the anchor
    # byte be chosen once, here, instead of being guessed at load.
    parsed = [parse_pattern(text, Path("pool")) for text in pool]

    blob: list[int] = []
    mask_bits: list[int] = []
    refs: list[dict] = []
    for (values, mask) in parsed:
        refs.append({"offset": len(blob), "length": len(values)})
        blob.extend(values)
        mask_bits.extend(mask)

    # Anchor: the literal byte that occurs least often across every pattern, so the search
    # starts on the rarest byte available rather than whichever came first. Ties go to the
    # earliest position, which keeps it deterministic.
    frequency: dict[int, int] = {}
    for (values, mask) in parsed:
        for value, keep in zip(values, mask):
            if keep:
                frequency[value] = frequency.get(value, 0) + 1

    for ref, (values, mask) in zip(refs, parsed):
        best, best_score = 0, None
        for index, (value, keep) in enumerate(zip(values, mask)):
            if not keep:
                continue
            score = frequency.get(value, 0)
            if best_score is None or score < best_score:
                best, best_score = index, score
        ref["anchor_offset"] = best
        ref["anchor_byte"] = values[best] if values else 0

    packed = bytearray((len(mask_bits) + 7) // 8)
    for index, keep in enumerate(mask_bits):
        if keep:
            packed[index // 8] |= 1 << (index % 8)

    lines.append("// Literal bytes, every position, wildcards stored as zero.")
    lines.append("inline constexpr std::array<std::uint8_t,")
    lines.append(f"                             {len(blob)}>")
    lines.append("    kPatternBytes{{")
    for index in range(0, len(blob), 16):
        lines.append("        " + ", ".join(f"0x{b:02X}" for b in blob[index:index + 16]) + ",")
    lines += ["    }};", ""]

    lines.append("// Bit per byte above: 1 means compare it, 0 means it is a wildcard.")
    lines.append("inline constexpr std::array<std::uint8_t,")
    lines.append(f"                             {len(packed)}>")
    lines.append("    kPatternMask{{")
    for index in range(0, len(packed), 16):
        lines.append("        " + ", ".join(f"0x{b:02X}" for b in packed[index:index + 16]) + ",")
    lines += ["    }};", ""]

    lines.append("struct PatternRef {")
    lines.append("    std::uint32_t offset;")
    lines.append("    std::uint16_t length;")
    lines.append("    std::uint16_t anchorOffset;")
    lines.append("    std::uint8_t anchorByte;")
    lines.append("    std::uint8_t reserved{};")
    lines.append("};")
    lines.append("")
    lines.append("inline constexpr std::array<PatternRef,")
    lines.append(f"                             {len(refs)}>")
    lines.append("    kPatterns{{")
    for ref in refs:
        lines.append(f'        {{{ref["offset"]}, {ref["length"]}, {ref["anchor_offset"]}, '
                     f'0x{ref["anchor_byte"]:02X}, 0}},')
    lines += ["    }};", ""]

    # Bucket index by anchor byte, precomputed: the scanner walks memory once and only
    # looks at the patterns whose anchor byte it just read.
    counts = [0] * 256
    for ref in refs:
        counts[ref["anchor_byte"]] += 1
    starts = [0] * 257
    for byte in range(256):
        starts[byte + 1] = starts[byte] + counts[byte]
    cursor = starts[:256]
    order = [0] * len(refs)
    for index, ref in enumerate(refs):
        byte = ref["anchor_byte"]
        order[cursor[byte]] = index
        cursor[byte] += 1

    lines.append("// CSR index: patterns whose anchor byte is b live in")
    lines.append("// kBucketOrder[kBucketStart[b] .. kBucketStart[b + 1]).")
    lines.append("inline constexpr std::array<std::uint16_t, 257> kBucketStart{{")
    for index in range(0, 257, 16):
        lines.append("        " + ", ".join(str(v) for v in starts[index:index + 16]) + ",")
    lines += ["    }};", ""]
    lines.append("inline constexpr std::array<std::uint8_t,")
    lines.append(f"                             {len(order)}>")
    lines.append("    kBucketOrder{{")
    for index in range(0, len(order), 16):
        lines.append("        " + ", ".join(str(v) for v in order[index:index + 16]) + ",")
    lines += ["    }};", ""]
    lines.append("// 0xFFFF in a SignatureEntry means the build has no such signature.")
    lines.append("inline constexpr std::uint16_t kAbsent = 0xFFFF;")
    lines.append("")
    lines.append("struct SignatureEntry {")
    lines.append("    SignatureId id;")
    lines.append("    std::uint16_t pattern;   // index into kPatterns")
    lines.append("    std::int32_t anchor;")
    lines.append("};")
    lines.append("")

    for group in groups:
        tag = group["tag"]
        lines.append(f"inline constexpr std::array<SignatureEntry,")
        lines.append(f"                             static_cast<std::size_t>(SignatureId::Count)>")
        lines.append(f"    kSet_{tag}{{{{")
        for (signature_id, index, anchor) in group["indices"]:
            lines.append(f"        {{SignatureId::{signature_id}, {index}, {anchor}}},")
        lines += ["    }};", ""]

    if offsets:
        lines += ["inline constexpr std::array<std::string_view, " + str(len(offsets)) + ">",
                  "    kOffsetNames{{"]
        for entry in offsets:
            lines.append(f'        "{entry["namespace"]}::{entry["name"]}",')
        lines += ["    }};", ""]
        for group in groups:
            tag = group["tag"]
            lines.append(f"inline constexpr std::array<std::size_t, {len(offsets)}> kOffsets_{tag}{{{{")
            for entry, value in zip(offsets, group["offsets"]):
                lines.append(f"    {value},  // {entry['namespace']}::{entry['name']}")
            lines += ["    }};", ""]

    # Discriminators: optional identifying patterns per build, interned into the pool.
    discriminator_indices: dict[str, list[int]] = {}
    for version, patterns in discriminators.items():
        discriminator_indices[version] = [intern(pattern) for pattern in patterns]
    lines.append("struct SignatureSet {")
    lines.append("    std::string_view version;")
    lines.append("    std::span<const SignatureEntry> entries;")
    lines.append("    std::span<const std::size_t> offsets;")
    lines.append("    std::span<const std::uint16_t> discriminators;")
    lines.append("};")
    lines.append("")
    lines.append("// Newest first: the resolver takes the first set that fully resolves.")
    lines.append("inline constexpr std::array<SignatureSet,")
    lines.append(f"                             {len(groups)}>")
    lines.append("    kSets{{")
    for group in groups:
        tag = group["tag"]
        ref = f", kOffsets_{tag}" if offsets else ", {}"
        disc = "{}"
        for member in group["members"]:
            if member in discriminator_indices:
                values = ", ".join(str(index) for index in discriminator_indices[member])
                lines.append(f"inline constexpr std::uint16_t kDisc_{tag}[] = {{{values}}};")
                disc = f"kDisc_{tag}"
                break
        lines.append(f'        {{"{group["label"]}", kSet_{tag}{ref}, {disc}}},')
    lines += ["    }};", ""]


    lines += ["}  // namespace dynbright::generated", ""]
    (out / "signatures_gen.hpp").write_text("\n".join(lines))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--no-colour", action="store_true")
    args = parser.parse_args()
    use_colour = not args.no_colour and sys.stdout.isatty()

    root = Path(__file__).resolve().parent.parent
    versions = load_versions(root)
    signatures = load_signatures(root)
    offsets = load_offsets(root)

    args.out.mkdir(parents=True, exist_ok=True)
    emit_header(signatures, offsets, versions, args.out, load_discriminators(root))

    print(colour(f"signatures: {len(signatures)} compiled in", CYAN, use_colour))
    print(colour(f"versions: {', '.join(versions)}", CYAN, use_colour))
    for group in group_versions(signatures, offsets, versions):
        shared = "" if len(group["members"]) == 1 else " (identical, shared)"
        print(f"  set {group['label']}{shared}")
    for entry in signatures:
        wildcards = entry["_wildcards"].count(True)
        total = len(entry["_wildcards"])
        note = colour("ok", GREEN, use_colour)
        if wildcards * 4 > total * 3:
            note = colour("loose", YELLOW, use_colour)
        print(
            f"  {entry['id']:<28} {total:>3} bytes  {wildcards:>2} wildcards  "
            f"{entry.get('verified_on', 'unverified'):<10} {note}"
        )
    if offsets:
        print(colour(f"offsets: {len(offsets)} compiled in", CYAN, use_colour))
    print(colour(f"wrote {args.out / 'signatures_gen.hpp'}", GREEN, use_colour))
    return 0


if __name__ == "__main__":
    sys.exit(main())
