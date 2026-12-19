"""Static check: one native Pharaoh.exe cell, one C storage.

Scans game/ for declarations annotated with a native address and reports

  multi-value   an address held by two or more by-value storages (struct
                fields, statics or locals; a pointer field is a binding and
                is not counted),
  chunk-copy    a by-value storage annotated with an address inside a saved
                chunk (SavedSceneNative.c/SavedGameSchema.c) outside the
                saved-scene storage itself,
  chunk-binding a `.field = Saved(s, ChunkX)` / `destinations[ChunkX]`
                binding whose field annotations all name an address outside
                ChunkX.

Known findings are kept in tools/dup_storage_baseline.json; the check fails
only on findings that are not in the baseline.

    python -I tools/dup_storage_check.py            # CI: exit 1 on new findings
    python -I tools/dup_storage_check.py --update   # rewrite the baseline
    python -I tools/dup_storage_check.py --list     # print every finding
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
BASELINE = Path(__file__).resolve().parent / "dup_storage_baseline.json"
SAVED_STORAGE_FILES = ("SavedScene", "SavedGame", "ChunkIo")

TYPE = r"(?:const\s+|volatile\s+|static\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_]\w*"
DECL = re.compile(r"^\s*(" + TYPE + r")\s+([^;()=]+?)(?:\s*=[^;]*)?;\s*/[*/]\s*(.*)$")
ADDRESS = re.compile(r"0x00([0-9A-Fa-f]{6})\b")
OPEN = re.compile(r"^\s*(?:typedef\s+)?struct\s+(\w+)\s*\{")
CLOSE = re.compile(r"^\s*\}\s*(\w+)?\s*;")
BIND = re.compile(r"\.(\w+)\s*=\s*(?:\([^()]*\)\s*)*(?:Saved\(\s*\w+\s*,\s*(Chunk\w+)\s*\)"
                  r"|[\w.>-]*destinations\[(Chunk\w+)\])")
SKIP_WORDS = {"return", "typedef", "else", "case", "goto", "enum"}


def chunk_ranges() -> list:
    native = (ROOT / "game/scenario/SavedSceneNative.c").read_text(encoding="utf-8")
    schema = (ROOT / "game/scenario/SavedGameSchema.c").read_text(encoding="utf-8")
    address = {m[0]: int(m[1], 16) for m in
               re.findall(r"\[(Chunk\w+)\]\s*=\s*(0x[0-9A-Fa-f]+)u?", native)}
    size = {}
    for m in re.finditer(r"\[(Chunk\w+)\]\s*=\s*\{\s*\w+\s*,\s*([^,]+),\s*([^}]+)\}", schema):
        try:
            size[m[1]] = int(m[2]) * int(m[3].strip(), 0)
        except ValueError:
            size[m[1]] = None  # sizeof(...): only the start address is known
    return [(a, a + (size.get(k) or 4), k) for k, a in address.items()]


def source_files() -> list:
    files = []
    for directory, _, names in os.walk(ROOT / "game"):
        files += [Path(directory) / n for n in names if n.endswith((".c", ".h"))]
    return sorted(files)


def declarations(files: list) -> list:
    out = []
    for path in files:
        rel = path.relative_to(ROOT).as_posix()
        owner, depth = None, 0
        for number, line in enumerate(path.read_text(encoding="utf-8", errors="replace")
                                      .splitlines(), 1):
            opened = OPEN.match(line)
            if opened and depth == 0:
                owner = opened[1]
            match = DECL.match(line)
            if match and match[1].split()[-1] not in SKIP_WORDS:
                addresses = ADDRESS.findall(match[3])
                names = [n.strip() for n in match[2].split(",")]
                for index, name in enumerate(names):
                    # One address per name, or one name: otherwise ambiguous.
                    if not name or not addresses or (
                            len(names) > 1 and len(addresses) != len(names)):
                        continue
                    pointer = name.startswith("*") or "(*" in name
                    base = re.sub(r"\[.*", "", name.lstrip("*")).strip()
                    if not re.fullmatch(r"[A-Za-z_]\w*", base):
                        continue
                    address = addresses[index if len(names) > 1 else 0]
                    out.append({"file": rel, "line": number, "owner": owner or "",
                                "name": base, "address": int(address, 16) | 0,
                                "pointer": pointer, "array": "[" in name,
                                "type": match[1], "local": depth > 0 and owner is None})
            depth += line.count("{") - line.count("}")
            if depth <= 0:
                depth, owner = 0, None
    return out


def findings() -> list:
    files = source_files()
    decls = declarations(files)
    ranges = chunk_ranges()
    result = []
    by_address = {}
    for d in decls:
        if not d["pointer"]:
            by_address.setdefault(d["address"], []).append(d)
    for address, group in sorted(by_address.items()):
        storages = sorted({f"{d['owner']}.{d['name']}@{d['file']}" for d in group})
        if len(storages) > 1:
            result.append({"kind": "multi-value", "address": f"0x{address:08X}",
                           "storages": storages})
    for d in decls:
        if d["pointer"] or d["file"].split("/")[-1].startswith(SAVED_STORAGE_FILES):
            continue
        hit = [k for lo, hi, k in ranges if lo <= d["address"] < hi]
        if hit:
            result.append({"kind": "chunk-copy", "address": f"0x{d['address']:08X}",
                           "chunk": hit[0], "storage": f"{d['owner']}.{d['name']}@{d['file']}"})
    pointer_fields = {}
    for d in decls:
        if d["pointer"] or d["array"]:
            pointer_fields.setdefault(d["name"], set()).add(d["address"])
    starts = {k: (lo, hi) for lo, hi, k in ranges}
    for path in files:
        if path.suffix != ".c":
            continue
        rel = path.relative_to(ROOT).as_posix()
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            for m in BIND.finditer(line):
                field, chunk = m[1], m[2] or m[3]
                if chunk not in starts or field not in pointer_fields:
                    continue
                lo, hi = starts[chunk]
                if not any(lo <= a < max(hi, lo + 4) for a in pointer_fields[field]):
                    result.append({"kind": "chunk-binding", "file": rel, "field": field,
                                   "chunk": chunk, "chunk_address": f"0x{lo:08X}",
                                   "field_addresses": sorted(f"0x{a:08X}"
                                                             for a in pointer_fields[field])[:6]})
    return result


def key(finding: dict) -> str:
    if finding["kind"] == "multi-value":
        return "multi-value " + finding["address"] + " " + " ".join(finding["storages"])
    if finding["kind"] == "chunk-copy":
        return "chunk-copy " + finding["address"] + " " + finding["storage"]
    return f"chunk-binding {finding['file']} .{finding['field']}={finding['chunk']}"


def main(argv: list) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--update", action="store_true", help="rewrite the baseline")
    parser.add_argument("--list", action="store_true", help="print every finding")
    args = parser.parse_args(argv)
    found = findings()
    keys = sorted({key(f) for f in found})
    if args.update:
        BASELINE.write_text(json.dumps({"format": 1, "findings": keys}, indent=1) + "\n",
                            encoding="utf-8", newline="\n")
        print(json.dumps({"baseline": str(BASELINE), "findings": len(keys)}))
        return 0
    known = set(json.loads(BASELINE.read_text(encoding="utf-8"))["findings"]) \
        if BASELINE.exists() else set()
    new = [k for k in keys if k not in known]
    gone = sorted(known - set(keys))
    if args.list:
        print("\n".join(keys))
    print(json.dumps({"findings": len(keys), "new": len(new), "resolved": len(gone)}))
    for k in new[:50]:
        print("NEW " + k)
    return 1 if new else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
