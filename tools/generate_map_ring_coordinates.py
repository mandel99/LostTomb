#!/usr/bin/env python3
"""Generate typed ring-coordinate constants from saved REA byte Evidence."""

from __future__ import annotations

import json
import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BUNDLE = ROOT / "evidence" / "rea-map-ring-050.json"
OUTPUT = ROOT / "game" / "map" / "map_ring_coordinates.inc"
EXPECTED_EXE_SHA256 = (
    "fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d"
)


def records() -> dict[int, bytes]:
    bundle = json.loads(BUNDLE.read_text(encoding="utf-8-sig"))
    artifacts = bundle.get("artifacts", [])
    if not any(item.get("digest", {}).get("sha256") == EXPECTED_EXE_SHA256
               for item in artifacts):
        raise ValueError("REA evidence does not identify the pinned Pharaoh EXE")
    data: dict[int, bytes] = {}
    for record in bundle.get("records", []):
        if record.get("operation") != "read_bytes":
            continue
        result = record.get("normalized_result") or {}
        address = int(result.get("address", "0"), 16)
        raw = bytes.fromhex(result.get("bytes_hex", ""))
        if not result.get("complete") or len(raw) != result.get("returned_bytes"):
            raise ValueError(f"incomplete REA byte evidence at {address:#010x}")
        data[address] = raw
    if 0x5C9B00 not in data or 0x5C9BA8 not in data or 0x5C9EE0 not in data:
        raise ValueError("REA evidence is missing a required ring data range")
    return data


def main() -> None:
    data = records()
    counts_blob = data[0x5C9B00]
    ring_counts = struct.unpack_from("<42h", counts_blob)
    distance_counts = ring_counts[:12]
    size_counts = [ring_counts[12 + size * 6:18 + size * 6]
                   for size in range(5)]
    if distance_counts != tuple(8 * distance for distance in range(1, 13)):
        raise ValueError("unexpected native distance ring count table")
    expected_size_counts = tuple(
        tuple(4 * (size + 3 + 2 * distance) for distance in range(6))
        for size in range(5)
    )
    if tuple(size_counts) != expected_size_counts:
        raise ValueError("unexpected native building ring count table")

    coordinate_bytes = bytearray()
    for address, payload in sorted(data.items()):
        if address in (0x5C9BA8, 0x5C9EE0):
            coordinate_bytes.extend(payload)
    required_bytes = sum(map(sum, size_counts)) * 2
    if len(coordinate_bytes) < required_bytes:
        raise ValueError("saved REA coordinate bytes are shorter than native counts")
    coordinate_bytes = coordinate_bytes[:required_bytes]

    lines = [
        "/* Generated only from rea-map-ring-050.json, pinned EXE SHA-256 "
        + EXPECTED_EXE_SHA256 + ". */",
    ]
    lines.append("")

    cursor = 0
    size_lists: list[list[str]] = [[] for _ in range(5)]
    for size, counts in enumerate(size_counts):
        for distance, count in enumerate(counts):
            name = f"pharaoh_ring_size_{size + 2}_distance_{distance + 1}"
            pairs = [struct.unpack_from("<bb", coordinate_bytes, cursor + i * 2)
                     for i in range(count)]
            cursor += count * 2
            lines.append(f"static const PharaohRingTile {name}[{count}] = {{")
            for start in range(0, count, 8):
                chunk = pairs[start:start + 8]
                lines.append("    " + ", ".join(
                    f"{{ {x}, {y} }}" for x, y in chunk
                ) + ",")
            lines += ["};", ""]
            size_lists[size].append(
                f"{{ {name}, {count} }}"
            )

    lines.append("static const PharaohRingCoordinateList")
    lines.append("    pharaoh_building_ring_coordinates[5][6] = {")
    for entries in size_lists:
        lines.append("    { " + ", ".join(entries) + " },")
    lines += ["};", ""]

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"wrote {OUTPUT.relative_to(ROOT).as_posix()}: "
          f"{cursor} bytes, 30 typed coordinate tables")


if __name__ == "__main__":
    main()
