"""Lockstep tick tracing between the pinned original and LostTomb.

Used by ``tools/ui_dual_drive.py`` (step ``ticktrace N NAME [chunks]
[bisect]``) and on its own for a LostTomb-only determinism check:

    python -I tools/lockstep_trace.py selftrace CONTROL_DIR N NAME OUT_DIR

ticktrace hashes every saved chunk and every registered live cell (names
``tick.*``, ``simulation.*``, ``scene.*``, ``host.gameRandom*``) after each
tick, checks the rand() call count, the srand count and unused srand values,
and writes one JSON line per tick to NAME-trace.jsonl. With ``bisect`` it
keeps LostTomb's state before each tick; at the first divergent tick T it
restores that state in LostTomb (``cellload``), copies it into the original,
and runs the ten steps of the tick 0x004D7090 one at a time in both games
(``tickstep K`` / native calls), naming the first step whose cells differ.

selftrace runs N ticks in LostTomb twice from the same cell snapshot and
reports the first tick whose hashes, rand() seeds or srand values differ
(host nondeterminism, or state outside the registered cells).
"""

from __future__ import annotations

import json
from pathlib import Path
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))

# Registered (non-chunk) cells that a tick changes and that must match.
TICK_CELL_PREFIXES = ("tick.", "simulation.", "scene.", "host.gameRandom")
# Cells drawing also writes between ticks: the CRT rand() seed (animations;
# the next tick starts from LostTomb's logged seed) and the walker image
# direction scratch, and the shared scan cells (tile 0x00BC9768, its x/y and
# the adjacent flags) that UI code sets; bisection found no tick step in them.
FRAME_CELLS = {"scene.crtRandom", "tick.walkerDirection", "tick.scanTile",
               "tick.scanX", "tick.scanY", "tick.adjacentFlags"}

# The steps of SimulationTickRun 0x004D7090 (WindowsSimulationTickStep).
TICK_STEPS = (
    ("generator", None),                 # inline in 0x004D7090
    ("animation", 0x004CDC70),
    ("undo", 0x00485DC0),
    ("city", 0x00451C50),
    ("countdown", 0x004E7E40),
    ("floods", 0x004BE770),              # thiscall, receiver 0x00D05720
    ("walkers", 0x00489B70),
    ("monuments", 0x0041FF60),
    ("earthquakes", 0x0044BCA0),         # thiscall, receiver 0x00785D70
    ("victory", 0x004EA2C0),
)
CRT_SEED = 0x00604950
EDITOR_ACTIVE = 0x00605A3C
FLOOD_OBJECT, FLOOD_STATE = 0x00D05720, 0x00D386D4
EVENT_MANAGER = 0x00785D70
CURRENT_PLAYER, OSIRIS_FARMS, PLAYER_STRIDE = 0x00EAAC28, 0x00EA6208, 0x49D8


def dual():
    import ui_dual_drive
    return ui_dual_drive


def trace_ranges(listing: Path, chunks_only: bool = False) -> list:
    """(address, bytes, name) of the ranges a tick diff compares."""
    drive = dual()
    chunks, cells = [], []
    for text in listing.read_text(encoding="utf-8").splitlines():
        parts = text.split()
        if len(parts) < 3:
            continue
        address, size = int(parts[0], 0), int(parts[1], 0)
        if parts[2].startswith("chunk"):
            chunk = drive.chunk_names().get(address, parts[2])
            if chunk not in drive.FRAME_CHUNKS and chunk != "ChunkPlayerNames":
                chunks.append((address, size, chunk))
        elif not chunks_only and parts[2].startswith(TICK_CELL_PREFIXES) \
                and parts[2] not in FRAME_CELLS:
            cells.append((address, size, parts[2]))
    # A registered cell inside a hashed chunk is compared with the chunk.
    cells = [c for c in cells if not any(a <= c[0] and c[0] + c[1] <= a + s
                                         for a, s, _ in chunks)]
    return chunks + cells


def restored_hashes(restored, ranges: list, hash_list: Path, hash_out: Path) -> list:
    restored.send(f"cellhash {hash_list}|{hash_out}")
    blob = hash_out.read_bytes()
    return [int.from_bytes(blob[16 * i + 12:16 * i + 16], "little")
            for i in range(len(blob) // 16)]


def write_hash_list(path: Path, ranges: list) -> None:
    path.write_text("".join(f"0x{a:08X} {s}\n" for a, s, _ in ranges), encoding="utf-8")


def rand_calls(start: int, end: int) -> int:
    x, n = start, 0
    while x != end and n < 100000:
        x, n = (x * 214013 + 2531011) & 0xFFFFFFFF, n + 1
    return n


def tick_log(restored, start: int) -> list:
    """[seed, srands, end] per tick logged since byte `start` of game.log."""
    log = Path(restored.directory) / "game.log"
    with open(log, "rb") as source:
        source.seek(start)
        lines = source.read().decode("utf-8", errors="replace").splitlines()
    ticks = []
    for line in lines:
        if line.startswith("LostTomb: tick seed "):
            ticks.append([int(line.split()[-1], 16), [], None])
        elif line.startswith("LostTomb: tick srand ") and ticks:
            ticks[-1][1].append(int(line.split()[-1], 16))
        elif line.startswith("LostTomb: tick end seed ") and ticks:
            ticks[-1][2] = int(line.split()[-1], 16)
    return ticks


def log_size(restored) -> int:
    return (Path(restored.directory) / "game.log").stat().st_size


def poke_u32(original, address: int, value: int) -> None:
    original.api.pokebytes(address, (value & 0xFFFFFFFF).to_bytes(4, "little").hex())


def peek_u32(original, address: int) -> int:
    return int.from_bytes(bytes(original.api.peekbytes(address, 4)), "little")


def native_generator_step(original) -> None:
    """The inline generator advance at the start of 0x004D7090."""
    index = peek_u32(original, 0x00D3B1C4)
    poke_u32(original, 0x00D3B1C8 + 4 * index, peek_u32(original, 0x00D3B374))
    index += 1
    poke_u32(original, 0x00D3B1C4, 0 if index >= 100 else index)
    first, second = peek_u32(original, 0x00D3B384), peek_u32(original, 0x00D3B380)
    for _ in range(31):
        a = ((first >> 4) & 1) ^ (first & 1)
        b = ((second >> 4) & 1) ^ (second & 1)
        first >>= 1
        second >>= 1
        if a:
            first |= 0x40000000
        if b:
            second |= 0x40000000
    poke_u32(original, 0x00D3B384, first)
    poke_u32(original, 0x00D3B380, second)
    for address, value in ((0x00D3B370, first & 0x7FFF), (0x00D3B374, first & 0x7F),
                           (0x00D3B378, first & 7), (0x00D3B364, second & 0x7FFF),
                           (0x00D3B368, second & 0x7F), (0x00D3B36C, second & 7)):
        poke_u32(original, address, value)


def native_step(original, step: int, seed: int, srands: list) -> None:
    """Step `step` of 0x004D7090 in the original, starting from CRT `seed`."""
    if 3 <= step <= 5 and peek_u32(original, EDITOR_ACTIVE) != 0:
        return
    if step == 0:
        native_generator_step(original)
        return
    target = TICK_STEPS[step][1]
    if step in (5, 8):
        # thiscall on the agent thread: the queued srand values do not apply;
        # the CRT seed is written directly.
        poke_u32(original, CRT_SEED, seed)
        original.api.thiscall(target, FLOOD_OBJECT if step == 5 else EVENT_MANAGER)
        if step == 5 and peek_u32(original, FLOOD_STATE) == 3:
            cell = OSIRIS_FARMS + peek_u32(original, CURRENT_PLAYER) * PLAYER_STRIDE
            if peek_u32(original, cell) == 2:
                poke_u32(original, cell, 0)
        return
    original.api.tickseed(seed, srands)
    original.api.call(target, [])


def load_records(path: Path) -> list:
    blob, position, records = path.read_bytes(), 0, []
    while position + 12 <= len(blob):
        address, size, found = (int.from_bytes(blob[position + i:position + i + 4], "little")
                                for i in (0, 4, 8))
        records.append((address, size, found, blob[position + 12:position + 12 + size]))
        position += 12 + size
    return records


def write_records(original, records: list, skip=("ChunkPlayerNames",), names=None) -> int:
    """Write every differing run of LostTomb's dump into the original."""
    written = 0
    for address, size, found, data in records:
        if not found or (names and names.get(address) in skip):
            continue
        native = original.api.peekbytes(address, size)
        if native is None:
            continue
        native = bytes(native)
        differing = [i for i in range(size) if data[i] != native[i]]
        start = 0
        while start < len(differing):
            end = start
            while end + 1 < len(differing) and differing[end + 1] - differing[end] <= 16:
                end += 1
            first, last = differing[start], differing[end] + 1
            original.api.pokebytes(address + first, data[first:last].hex())
            start = end + 1
        written += bool(differing)
    return written


def differing_names(original, restored, ranges, hash_list, hash_out) -> list:
    mine = restored_hashes(restored, ranges, hash_list, hash_out)
    theirs = original.api.hashranges([[a, s] for a, s, _ in ranges])
    return [ranges[i][2] for i in range(min(len(mine), len(theirs)))
            if mine[i] != (theirs[i] & 0xFFFFFFFF)]


def bisect_tick(original, restored, images: Path, name: str, listing: Path,
                previous: Path, ranges: list) -> dict:
    """Restore the state before the divergent tick in both games and run its
    steps one at a time; return the first step after which cells differ."""
    drive = dual()
    hash_list, hash_out = images / f"{name}-bisect-hash.txt", images / f"{name}-bisect-hash.bin"
    write_hash_list(hash_list, ranges)
    restored.send(f"cellload {previous}")
    written = write_records(original, load_records(previous), names=drive.chunk_names())
    before = differing_names(original, restored, ranges, hash_list, hash_out)
    result = {"adopted_ranges": written, "differing_before": before[:40], "steps": []}
    if before:
        result["verdict"] = "state not equal after re-adopt"
        return result
    for step, (label, target) in enumerate(TICK_STEPS):
        start = log_size(restored)
        restored.send(f"tickstep {step}")
        logged = tick_log(restored, start)
        seed, srands = (logged[0][0], logged[0][1]) if logged else (peek_u32(original, CRT_SEED), [])
        native_step(original, step, seed, srands)
        names_now = differing_names(original, restored, ranges, hash_list, hash_out)
        record = {"step": step, "name": label,
                  "native": f"0x{target:08X}" if target else "inline 0x004D7090",
                  "srands": len(srands), "differing": names_now[:40]}
        result["steps"].append(record)
        if names_now:
            data = images / f"{name}-bisect-cells.bin"
            restored.send(f"cells {listing}|{data}")
            record["detail"] = drive.compare_cells(original, listing, data,
                                                   images / f"{name}-bisect-cells.json")
            result["verdict"] = f"first differing step {step} {label} {record['native']}"
            return result
    result["verdict"] = "no step differs (the divergence needs the frame or tick order)"
    return result


def tick_trace(original, restored, images: Path, words: list, number: int, report: dict) -> dict:
    """ticktrace N NAME [chunks] [bisect]."""
    drive = dual()
    limit, name = int(words[1], 0), words[2]
    options = set(words[3:])
    listing = images / f"{name}-cells.txt"
    restored.send(f"celllist {listing}")
    ranges = trace_ranges(listing, chunks_only="chunks" in options)
    hash_list, hash_out = images / f"{name}-hash.txt", images / f"{name}-hash.bin"
    write_hash_list(hash_list, ranges)
    previous = images / f"{name}-previous.bin"
    trace_path = images / f"{name}-trace.jsonl"
    entry = {"ticks": 0, "diverged": False, "ranges": len(ranges)}
    started = time.time()
    with open(trace_path, "w", encoding="utf-8", newline="\n") as trace:
        for tick in range(1, limit + 1):
            if "bisect" in options:
                restored.send(f"cells {listing}|{previous}")
            start = log_size(restored)
            restored.step(["tick", "1"])
            logged = tick_log(restored, start)
            seed, srands, end = logged[-1] if logged else (None, [], None)
            if seed is not None:
                original.api.tickseed(seed, srands)
            original.step(["tick", "1"])
            info = original.api.tickinfo()
            line = {"tick": tick, "seed": seed, "srands": srands}
            if seed is not None and end is not None:
                calls = [rand_calls(seed, end), rand_calls(seed, info["seed"] & 0xFFFFFFFF)]
                line["rand_calls"] = calls
                unused = info.get("unusedSrands", 0)
                if calls[0] != calls[1] or info["srands"] != len(srands) or unused:
                    rand = {"tick": tick, "restored_calls": calls[0], "original_calls": calls[1],
                            "restored_srands": len(srands), "original_srands": info["srands"],
                            "unused_srands": unused}
                    entry["rand"] = rand
                    report["findings"].append({"line": number, "kind": "rand", **rand})
                    trace.write(json.dumps(line) + "\n")
                    break
            mine = restored_hashes(restored, ranges, hash_list, hash_out)
            theirs = original.api.hashranges([[a, s] for a, s, _ in ranges])
            names = [ranges[i][2] for i in range(min(len(mine), len(theirs)))
                     if mine[i] != (theirs[i] & 0xFFFFFFFF)]
            line["differing"] = names
            trace.write(json.dumps(line) + "\n")
            entry.update({"ticks": tick, "diverged": bool(names), "names": names,
                          "seconds": round(time.time() - started, 1)})
            if names:
                data = images / f"{name}-cells.bin"
                restored.send(f"cells {listing}|{data}")
                entry["detail"] = drive.compare_cells(original, listing, data,
                                                      images / f"{name}-cells.json")
                if "bisect" in options:
                    entry["bisect"] = bisect_tick(original, restored, images, name,
                                                  listing, previous, ranges)
                report["findings"].append({"line": number, "kind": "ticktrace", **entry})
                break
    entry["trace"] = str(trace_path)
    return entry


def self_trace(restored, count: int, name: str, out: Path) -> dict:
    """Run COUNT ticks twice in LostTomb from one snapshot; compare per tick."""
    out.mkdir(parents=True, exist_ok=True)
    listing, snapshot = out / f"{name}-cells.txt", out / f"{name}-start.bin"
    restored.send(f"celllist {listing}")
    ranges = trace_ranges(listing)
    hash_list, hash_out = out / f"{name}-hash.txt", out / f"{name}-hash.bin"
    write_hash_list(hash_list, ranges)
    restored.send(f"cells {listing}|{snapshot}")
    runs = []
    for _ in range(2):
        restored.send(f"cellload {snapshot}")
        ticks = []
        for _tick in range(count):
            start = log_size(restored)
            restored.step(["tick", "1"])
            logged = tick_log(restored, start)
            seed, srands, end = logged[-1] if logged else (None, [], None)
            ticks.append({"seed": seed, "end": end, "srands": srands,
                          "hashes": restored_hashes(restored, ranges, hash_list, hash_out)})
        runs.append(ticks)
    result = {"ticks": count, "ranges": len(ranges), "deterministic": True}
    for tick, (a, b) in enumerate(zip(*runs), 1):
        names = [ranges[i][2] for i in range(min(len(a["hashes"]), len(b["hashes"])))
                 if a["hashes"][i] != b["hashes"][i]]
        seeds = (a["seed"], a["end"]) != (b["seed"], b["end"])
        srands = a["srands"] != b["srands"]
        if names or seeds or srands:
            result.update({"deterministic": False, "tick": tick, "differing": names[:40],
                           "seed_differs": seeds, "srand_values_differ": srands,
                           "srands": [a["srands"], b["srands"]]})
            break
    (out / f"{name}-selftrace.json").write_text(json.dumps(result, indent=1) + "\n",
                                                encoding="utf-8", newline="\n")
    return result


def main(argv: list) -> int:
    import argparse
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    self_parser = commands.add_parser("selftrace")
    self_parser.add_argument("control", type=Path)
    self_parser.add_argument("ticks", type=int)
    self_parser.add_argument("name")
    self_parser.add_argument("out", type=Path)
    args = parser.parse_args(argv)
    restored = dual().Restored(args.control)
    result = self_trace(restored, args.ticks, args.name, args.out.resolve())
    print(json.dumps(result)[:2000])
    return 0 if result["deterministic"] else 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
