"""Drive the pinned original Pharaoh.exe and LostTomb.exe with the same steps.

The original is controlled through the reversible Frida agent
(tools/pharaoh_runtime_agent.js, virtual cursor and framebuffer capture); the
restored game through its diagnostic control file (tools/diagnostic_control.py).
After every step both current windows are compared; `shot` steps compare both
frames. Every mismatch is appended to the run report as a finding.

    python -I tools/ui_dual_drive.py run PID CONTROL_DIR STEPS.txt REPORT.json
        [--images DIR] [--threshold 24] [--tolerance 0]

The original must run at the controller's integrity level; launch it with
__COMPAT_LAYER=RunAsInvoker when the installation carries RUNASADMIN. The
restored game must already run under diagnostic_control.py start CONTROL_DIR.

Step lines (``#`` starts a comment):
    click X Y [FRAMES]      left click at client X,Y
    rclick X Y [FRAMES]     right click
    move X Y                move the cursor without a button
    key NAME                key press (escape, enter, f1, a, 1, ...)
    frames N                run N frames
    skip                    ordinary click that ends videos (no forced frame)
    shot NAME [X0,Y0,X1,Y1] capture and compare both frames (optional crop)
    expect WINDOW           record a finding unless both show this window id
    note TEXT               copy TEXT into the report
    orig ...                run the rest of the line on the original only
    restored ...            run the rest of the line on the restored game only
    tick N                  N simulation ticks 0x004D7090 (pause stays on)
    sync                    tick the game that is behind to the same tick
    adopt NAME              write LostTomb's differing saved chunks of dump
                            NAME into the original (same starting state)
    ticktrace N NAME        tick both one at a time; stop at the first tick
                            after which a saved chunk differs
    cells NAME [LIST]       compare the bytes of native ranges in both games:
                            LIST lines "address bytes name elementSize";
                            without LIST, every range LostTomb can resolve
    cellcheck NAME          LostTomb's native cell registry conflicts
Original-only extras: ``set CELL VALUE`` (writable agent cells only).
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import diagnostic_control  # noqa: E402
import pharaoh_runtime_probe as probe  # noqa: E402

VIRTUAL_KEYS = {
    "backspace": 0x08, "tab": 0x09, "enter": 0x0D, "escape": 0x1B,
    "space": 0x20, "pageup": 0x21, "pagedown": 0x22, "end": 0x23,
    "home": 0x24, "left": 0x25, "up": 0x26, "right": 0x27, "down": 0x28,
    "insert": 0x2D, "delete": 0x2E,
    **{f"f{number}": 0x6F + number for number in range(1, 13)},
}


def virtual_key(name: str) -> int:
    name = name.lower()
    if name in VIRTUAL_KEYS:
        return VIRTUAL_KEYS[name]
    if len(name) == 1 and name.isalnum():
        return ord(name.upper())
    raise ValueError(f"unsupported key: {name}")


class Original:
    def __init__(self, pid: int):
        import frida
        module_path = probe.process_image_path(pid)
        if probe.file_sha256(module_path) != probe.PINNED_SHA256:
            raise RuntimeError("the original does not match the pinned SHA-256")
        self.session = frida.get_local_device().attach(pid)
        source = ("globalThis.pharaohQuiet = true;\n"
                  + probe.AGENT.read_text(encoding="utf-8"))
        self.script = self.session.create_script(source, name="LostTomb dual drive")
        self.script.on("message", lambda message, data: None)
        self.script.load()
        self.api = self.script.exports_sync

    def close(self):
        try:
            self.api.restore_all()
            self.script.unload()
        finally:
            self.session.detach()

    def window(self) -> int:
        return self.api.read("currentWindow")

    def step(self, words: list[str]):
        kind = words[0]
        if kind in ("click", "rclick"):
            frames = int(words[3]) if len(words) > 3 else 10
            return self.api.click(int(words[1]), int(words[2]), frames,
                                  "left" if kind == "click" else "right")
        if kind == "drag":
            return self.api.drag(*[int(w) for w in words[1:6]])
        if kind == "move":
            result = self.api.move(int(words[1]), int(words[2]))
            self.api.frames(2)
            return result
        if kind == "key":
            result = self.api.key(words[1])
            self.api.frames(5)
            return result
        if kind == "skip":
            return self.api.skip()
        if kind == "frames":
            remaining, result = int(words[1]), None
            while remaining > 0:
                result = self.api.frames(min(remaining, 120))
                remaining -= 120
            return result
        if kind == "set":
            return self.api.apply(words[1], int(words[2], 0))
        if kind == "message":
            # message N [A0 A1 POPUP]: CityMessagePost 0x004E0CF0 (cdecl:
            # message, argument0, argument1, parameters NULL, forcePopup).
            values = [int(word, 0) for word in words[1:]] + [0, 0, 0]
            result = self.api.call(0x004E0CF0, [values[0], values[1], values[2], 0, values[3]])
            self.api.frames(5)
            return result
        if kind == "tooltips":
            # Mouse help mode 0x00E38EAC (settings record 0x00E38E58 + 0x54).
            return self.api.poke(0x00E38EAC, int(words[1], 0))
        if kind == "filter":
            # Message filter 0x00E38EF0 (bit 1: flood predictions as warnings).
            return self.api.poke(0x00E38EF0, int(words[1], 0))
        if kind == "flood":
            # Flood object 0x00D05720: state +0x32FB4, floodplain +0x32FBC;
            # FloodManagerGetFloodQuality 0x004BD590 on its settings +0x32C40.
            return {"state": self.api.peek(0x00D05720 + 0x32FB4, 4),
                    "floodplain": self.api.peek(0x00D05720 + 0x32FBC, 1) & 0xFF,
                    "quality": self.api.thiscall(0x004BD590, 0x00D05720 + 0x32C40)}
        if kind == "tick":
            # tick N: SimulationTickRun 0x004D7090 N times on the window
            # thread (the pause byte stays set, so the frame gate adds none).
            result = None
            for _ in range(int(words[1], 0)):
                result = self.api.call(0x004D7090, [])
            return result
        if kind == "call":
            result = self.api.call(int(words[1], 0), [int(word, 0) for word in words[2:]])
            self.api.frames(5)
            return result
        raise ValueError(f"unsupported original step: {' '.join(words)}")

    def shot(self, path: Path) -> None:
        bitmap = path.with_suffix(".bmp")
        self.api.shot(str(bitmap))
        from PIL import Image
        with Image.open(bitmap) as image:
            image.convert("RGB").save(path)
        bitmap.unlink()


class Restored:
    def __init__(self, directory: Path):
        self.directory = str(directory.resolve())
        if not os.path.exists(os.path.join(self.directory, "control.txt.ack")):
            raise RuntimeError("start the restored game with diagnostic_control.py start")

    def send(self, *commands: str):
        diagnostic_control.send(self.directory, list(commands))

    def window(self) -> int:
        path = os.path.join(self.directory, "state.json")
        self.send("state " + path)
        with open(path, encoding="utf-8") as source:
            return json.load(source)["window"]

    def step(self, words: list[str]):
        kind = words[0]
        if kind in ("click", "rclick"):
            frames = int(words[3]) if len(words) > 3 else 10
            self.send(f"{kind} {words[1]} {words[2]}", f"wait {frames}")
        elif kind == "drag":
            x0, y0, x1, y1, steps = (int(w) for w in words[1:6])
            self.send(f"mouse {x0} {y0} 0", "wait 1", f"mouse {x0} {y0} 1")
            for i in range(1, steps + 1):
                self.send(f"mouse {round(x0 + (x1 - x0) * i / steps)} "
                          f"{round(y0 + (y1 - y0) * i / steps)} 1", "wait 1")
            self.send(f"mouse {x1} {y1} 0", "wait 3")
        elif kind == "move":
            self.send(f"mouse {words[1]} {words[2]} 0", "wait 2")
        elif kind == "key":
            # The original receives posted key messages through its message
            # loop, where TranslateMessage adds WM_CHAR; the diagnostic `key`
            # command sends WM_KEYDOWN/UP directly, so add the character.
            commands = [f"key {virtual_key(words[1])}"]
            if len(words[1]) == 1 and words[1].isalnum():
                commands.append(f"char {words[1].lower()}")
            self.send(*commands, "wait 5")
        elif kind == "frames":
            self.send(f"wait {int(words[1])}")
        elif kind == "skip":
            self.send("click 512 384", "wait 5")
        elif kind == "tooltips":
            self.send(f"tooltips {int(words[1], 0)}")
        elif kind == "filter":
            self.send(f"filter {int(words[1], 0)}")
        elif kind == "flood":
            self.send("flood")
            log = os.path.join(self.directory, "game.log")
            with open(log, encoding="latin-1") as source:
                line = [text for text in source if text.startswith("LostTomb: flood ")][-1]
            values = line.split()
            return {"state": int(values[3]), "floodplain": int(values[5]),
                    "quality": int(values[7])}
        elif kind == "tick":
            self.send(f"tick {int(words[1], 0)}")
        elif kind == "message":
            values = [int(word, 0) for word in words[1:]] + [0, 0, 0]
            self.send(f"message {values[0]} {values[1]} {values[2]} {values[3]}", "wait 5")
        else:
            raise ValueError(f"unsupported restored step: {' '.join(words)}")

    def log_tail(self, size: int = 8192) -> list:
        """The last lines of game.log (it grows by thousands of lines)."""
        with open(Path(self.directory) / "game.log", "rb") as log:
            log.seek(0, 2)
            log.seek(max(0, log.tell() - size))
            return log.read().decode("utf-8", errors="replace").splitlines()[1:]

    def last_tick_seed(self, prefix: str = "tick seed ") -> int | None:
        """The rand() seed LostTomb logged at the start (or end) of its last tick."""
        for line in reversed(self.log_tail()):
            if line.startswith("LostTomb: " + prefix):
                return int(line.split()[-1], 16)
        return None

    def last_tick_srands(self) -> list:
        """Frame times LostTomb's last tick gave to srand, in order."""
        values = []
        for line in reversed(self.log_tail()):
            if line.startswith("LostTomb: tick seed "):
                break
            if line.startswith("LostTomb: tick srand "):
                values.append(int(line.split()[-1], 16))
        return values[::-1]

    def cell(self, address: int, size: int, work: Path) -> bytes | None:
        """Bytes LostTomb keeps for one native range (None if unresolved)."""
        listing, data = work / "cell-query.txt", work / "cell-query.bin"
        listing.write_text(f"0x{address:08X} {size}\n", encoding="utf-8")
        self.send(f"cells {listing}|{data}")
        blob = data.read_bytes()
        found = int.from_bytes(blob[8:12], "little")
        return blob[12:12 + size] if found else None

    def shot(self, path: Path) -> None:
        bitmap = path.with_suffix(".bmp")
        self.send("capture " + str(bitmap.resolve()))
        diagnostic_control.bmp_to_png(str(bitmap), str(path))
        bitmap.unlink()


def changed_box(base: Path, image: Path, crop, threshold: int):
    """Bounding box and pixel count of what changed from a game's own baseline."""
    from PIL import Image, ImageChops
    with Image.open(base) as left, Image.open(image) as right:
        mask = ImageChops.difference(left.convert("RGB").crop(crop), right.convert("RGB").crop(crop))
        mask = mask.convert("L").point(lambda value: 255 if value > threshold else 0)
        box = mask.getbbox()
        count = sum(1 for value in mask.get_flattened_data() if value) if box else 0
    return {"box": list(box) if box else None, "pixels": count}


def same_change(left: dict, right: dict, slack: int = 4) -> bool:
    """Equal highlight behavior: both unchanged, or boxes within SLACK pixels."""
    if (left["pixels"] < 20) != (right["pixels"] < 20):
        return False
    if left["pixels"] < 20:
        return True
    return all(abs(a - b) <= slack for a, b in zip(left["box"], right["box"]))


CHUNK_NAMES = None
# Saved chunks the original changes every frame, also while paused (tile
# animation images and their frame cells), so a tick diff skips them.
FRAME_CHUNKS = {"ChunkImages", "ChunkBuildingDamage"}
TOTAL_DAYS, DAY_TICK, TICKS_PER_DAY = 0x0078D7C8, 0x0078D7CC, 51


def absolute_tick(read) -> int:
    """Total days 0x0078D7C8 and the day tick 0x0078D7CC (0..50); they are
    separate saved chunks, so each is read on its own."""
    days, tick = (int.from_bytes(bytes(read(address, 4)), "little")
                  for address in (TOTAL_DAYS, DAY_TICK))
    return days * TICKS_PER_DAY + tick


def seeded_ticks(original, restored, count: int) -> dict:
    """Tick both games COUNT ticks one at a time; the original starts each
    tick from LostTomb's rand() seed and srand frame times, so CRT random
    draws (flood quality, events) stay the same in both."""
    # LostTomb runs all COUNT ticks in one command and logs each tick's seed
    # and srand values; the original then replays them tick by tick.
    log = Path(restored.directory) / "game.log"
    start = log.stat().st_size
    restored.step(["tick", str(count)])
    with open(log, "rb") as source:
        source.seek(start)
        lines = source.read().decode("utf-8", errors="replace").splitlines()
    ticks = []
    for line in lines:
        if line.startswith("LostTomb: tick seed "):
            ticks.append([int(line.split()[-1], 16), []])
        elif line.startswith("LostTomb: tick srand ") and ticks:
            ticks[-1][1].append(int(line.split()[-1], 16))
    for seed, srands in ticks:
        original.api.tickseed(seed, srands)
        original.api.call(0x004D7090, [])
    return {"ticks": count, "unseeded": count - len(ticks)}


def sync_ticks(original, restored, work: Path, limit: int = 100000) -> dict:
    """Tick the game that is behind until both are at the same simulation tick."""
    history = []
    for _ in range(64):
        left = absolute_tick(original.api.peekbytes)
        right = absolute_tick(lambda address, size: restored.cell(address, size, work))
        history.append([left, right])
        if left == right or abs(left - right) > limit:
            break
        # Halve the gap: never overshoot when the estimate is off.
        count = max(1, abs(left - right) // 2)
        if left < right:
            original.step(["tick", str(count)])
        else:
            restored.step(["tick", str(count)])
    return {"original": history[-1][0], "restored": history[-1][1],
            "synced": history[-1][0] == history[-1][1], "rounds": len(history)}


def chunk_names() -> dict:
    """Native address -> saved chunk name, from SavedSceneNative.c."""
    global CHUNK_NAMES
    if CHUNK_NAMES is None:
        import re
        source = Path(__file__).resolve().parents[1] / "game" / "scenario" / "SavedSceneNative.c"
        CHUNK_NAMES = {int(address, 16): name for name, address in re.findall(
            r"\[(Chunk\w+)\]\s*=\s*0x([0-9A-Fa-f]+)u", source.read_text(encoding="utf-8"))}
    return CHUNK_NAMES


def compare_cells(original, listing: Path, data: Path, out: Path) -> dict:
    """Compare LostTomb's dump of native ranges with the original's bytes."""
    names, sizes = {}, {}
    for line in listing.read_text(encoding="utf-8").splitlines():
        words = line.split()
        if len(words) >= 2:
            key = (int(words[0], 0), int(words[1], 0))
            names[key] = words[2] if len(words) > 2 else ""
            sizes[key] = int(words[3], 0) if len(words) > 3 else 1
    blob, position, ranges = data.read_bytes(), 0, []
    saved = bytearray()  # the original's bytes in the same record format
    while position + 12 <= len(blob):
        address, size, found = (int.from_bytes(blob[position + i:position + i + 4], "little")
                                for i in (0, 4, 8))
        restored = blob[position + 12:position + 12 + size]
        position += 12 + size
        name = names.get((address, size), "")
        name = chunk_names().get(address, name) if name.startswith("chunk") else name
        native = original.api.peekbytes(address, size)
        saved += address.to_bytes(4, "little") + size.to_bytes(4, "little")
        saved += (native is not None).to_bytes(4, "little") + (native or bytes(size))
        entry = {"address": f"0x{address:08X}", "bytes": size, "name": name}
        if not found or native is None:
            entry["missing"] = "restored" if not found else "original"
            ranges.append(entry)
            continue
        element = max(1, sizes.get((address, size), 1))
        differing = [i for i in range(size) if native[i] != restored[i]]
        if differing:
            elements = sorted({i // element for i in differing})
            entry.update({"differing_bytes": len(differing), "element_size": element,
                          "differing_elements": len(elements), "first_elements": elements[:20],
                          "first_offsets": differing[:12]})
        ranges.append(entry)
    data.with_name(data.stem + "-original.bin").write_bytes(bytes(saved))
    out.write_text(json.dumps({"ranges": ranges}, indent=1) + "\n", encoding="utf-8")
    changed = [r for r in ranges if "differing_bytes" in r or "missing" in r]
    return {"ranges": len(ranges), "differing": len(changed),
            "names": [r["name"] for r in changed][:40], "report": str(out)}


def read_records(path: Path) -> dict:
    """address -> (found, bytes) from a cells dump."""
    blob, position, records = path.read_bytes(), 0, {}
    while position + 12 <= len(blob):
        address, size, found = (int.from_bytes(blob[position + i:position + i + 4], "little")
                                for i in (0, 4, 8))
        records[address] = (found, blob[position + 12:position + 12 + size])
        position += 12 + size
    return records


# Host cells outside the saved chunks that hold one native state and that a
# lockstep run must start from: the CRT rand() seed 0x00604950 and the game
# generator 0x00D3B364 with its pool 0x00D3B1C8/index 0x00D3B1C4.
ADOPT_CELLS = {"scene.crtRandom", "host.gameRandom", "host.gameRandomPool",
               "host.gameRandomPoolIndex", "simulation.serviceDecayCounter",
               "simulation.criminalTick"}


def adopt_cells(original, images: Path, name: str, keep=("ChunkPlayerNames",),
                only=()) -> dict:
    """Write LostTomb's bytes of every differing saved chunk of dump NAME
    into the original, so both continue from the same saved state; ONLY
    limits it to the named ranges (e.g. scene.crtRandom)."""
    report = json.loads((images / f"{name}-cells.json").read_text(encoding="utf-8"))
    records, written = read_records(images / f"{name}-cells.bin"), []
    for entry in report["ranges"]:
        if "differing_bytes" not in entry or entry["name"] in keep or not (
                entry["name"].startswith("Chunk") or entry["name"] in ADOPT_CELLS):
            continue
        if only and entry["name"] not in only:
            continue
        address = int(entry["address"], 16)
        found, data = records[address]
        native = bytes(original.api.peekbytes(address, len(data)))
        # Write only the differing runs (gaps up to 16 bytes joined): a whole
        # chunk is several MB.
        differing = [i for i in range(len(data)) if data[i] != native[i]]
        start = 0
        while start < len(differing):
            end = start
            while end + 1 < len(differing) and differing[end + 1] - differing[end] <= 16:
                end += 1
            first, last = differing[start], differing[end] + 1
            original.api.pokebytes(address + first, data[first:last].hex())
            start = end + 1
        written.append(entry["name"])
    return {"adopted": written}


def compare_images(original: Path, restored: Path, crop, threshold: int) -> dict:
    from PIL import Image, ImageChops
    with Image.open(original) as left_image, Image.open(restored) as right_image:
        left, right = left_image.convert("RGB"), right_image.convert("RGB")
    if left.size != right.size:
        return {"same_size": False, "original_size": list(left.size),
                "restored_size": list(right.size)}
    if crop:
        left, right = left.crop(crop), right.crop(crop)
    difference = ImageChops.difference(left, right).convert("L")
    mask = difference.point(lambda value: 255 if value > threshold else 0)
    histogram = mask.histogram()
    total = left.width * left.height
    return {"same_size": True, "crop": list(crop) if crop else None,
            "different_pixels": histogram[255],
            "different_fraction": histogram[255] / total,
            "bounding_box": list(mask.getbbox()) if mask.getbbox() else None}


def run(args) -> int:
    images = (args.images or args.report.with_suffix("")).resolve()
    images.mkdir(parents=True, exist_ok=True)
    original = Original(args.pid)
    restored = Restored(args.control)
    report = {"format": 1, "steps_file": str(args.steps), "pid": args.pid,
              "pinned_sha256": probe.PINNED_SHA256, "threshold": args.threshold,
              "tolerance": args.tolerance, "steps": [], "findings": []}
    try:
        for number, line in enumerate(args.steps.read_text(encoding="utf-8").splitlines(), 1):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            words = line.split()
            entry = {"line": number, "step": line}
            if words[0] == "note":
                entry["note"] = line[5:]
            elif words[0] == "orig":
                entry["original"] = original.step(words[1:])
            elif words[0] == "restored":
                entry["restored"] = restored.step(words[1:])
            elif words[0] == "shot":
                name = words[1]
                crop = tuple(int(v) for v in words[2].split(",")) if len(words) > 2 else None
                left, right = images / f"{name}-original.png", images / f"{name}-restored.png"
                original.shot(left)
                restored.shot(right)
                entry["comparison"] = compare_images(left, right, crop, args.threshold)
                entry["images"] = [str(left), str(right)]
                comparison = entry["comparison"]
                if (not comparison["same_size"] or
                        comparison["different_fraction"] > args.tolerance):
                    report["findings"].append({"line": number, "kind": "pixels",
                                               "shot": name, **comparison})
            elif words[0] == "cells":
                name = words[1]
                if len(words) > 2:
                    listing = Path(words[2]).resolve()
                else:
                    listing = images / f"{name}-cells.txt"
                    restored.send(f"celllist {listing}")
                data = images / f"{name}-cells.bin"
                restored.send(f"cells {listing}|{data}")
                entry["cells"] = compare_cells(original, listing, data,
                                               images / f"{name}-cells.json")
                if entry["cells"]["differing"]:
                    report["findings"].append({"line": number, "kind": "cells", **entry["cells"]})
            elif words[0] == "adopt":
                entry["adopt"] = adopt_cells(original, images, words[1], only=tuple(words[2:]))
            elif words[0] == "ticktrace":
                # ticktrace N NAME: tick both games one at a time; after each
                # tick compare FNV-1a hashes of every saved chunk (computed
                # in each game) and dump the bytes only for the first tick
                # after which a chunk differs.
                limit, name = int(words[1], 0), words[2]
                listing = images / f"{name}-cells.txt"
                restored.send(f"celllist {listing}")
                ranges = []
                for text in listing.read_text(encoding="utf-8").splitlines():
                    parts = text.split()
                    if len(parts) > 2 and parts[2].startswith("chunk"):
                        address, size = int(parts[0], 0), int(parts[1], 0)
                        chunk = chunk_names().get(address, parts[2])
                        if chunk not in FRAME_CHUNKS and chunk != "ChunkPlayerNames":
                            ranges.append((address, size, chunk))
                hash_list = images / f"{name}-hash.txt"
                hash_list.write_text("".join(f"0x{a:08X} {s}\n" for a, s, _ in ranges),
                                     encoding="utf-8")
                hash_out = images / f"{name}-hash.bin"
                entry["ticktrace"] = {"ticks": 0, "diverged": False, "ranges": len(ranges)}
                started = time.time()
                for tick in range(1, limit + 1):
                    # LostTomb first: it logs its rand() seed at the tick's
                    # start and the frame times its srand calls take, which
                    # the original's tick then uses.
                    restored.step(["tick", "1"])
                    seed = restored.last_tick_seed()
                    srands = restored.last_tick_srands()
                    if seed is not None:
                        original.api.tickseed(seed, srands)
                    original.step(["tick", "1"])
                    info = original.api.tickinfo()
                    end = restored.last_tick_seed("tick end seed ")
                    if seed is not None and end is not None:
                        calls = []
                        for value in (end, info["seed"] & 0xFFFFFFFF):
                            x, n = seed, 0
                            while x != value and n < 100000:
                                x, n = (x * 214013 + 2531011) & 0xFFFFFFFF, n + 1
                            calls.append(n)
                        if calls[0] != calls[1] or info["srands"] != len(srands):
                            entry["rand"] = {"tick": tick, "restored_calls": calls[0],
                                             "original_calls": calls[1],
                                             "restored_srands": len(srands),
                                             "original_srands": info["srands"]}
                            report["findings"].append({"line": number, "kind": "rand",
                                                       **entry["rand"]})
                            break
                    restored.send(f"cellhash {hash_list}|{hash_out}")
                    blob = hash_out.read_bytes()
                    mine = [int.from_bytes(blob[16 * i + 12:16 * i + 16], "little")
                            for i in range(len(blob) // 16)]
                    theirs = original.api.hashranges([[a, s] for a, s, _ in ranges])
                    names = [ranges[i][2] for i in range(min(len(mine), len(theirs)))
                             if mine[i] != (theirs[i] & 0xFFFFFFFF)]
                    entry["ticktrace"] = {"ticks": tick, "diverged": bool(names), "names": names,
                                          "ranges": len(ranges),
                                          "seconds": round(time.time() - started, 1)}
                    if names:
                        data = images / f"{name}-cells.bin"
                        restored.send(f"cells {listing}|{data}")
                        entry["ticktrace"]["detail"] = compare_cells(
                            original, listing, data, images / f"{name}-cells.json")
                        report["findings"].append({"line": number, "kind": "ticktrace",
                                                   **entry["ticktrace"]})
                        break
            elif words[0] == "poke":
                # poke ADDR HEX: the same bytes into both games by native address.
                address, data = int(words[1], 16), words[2]
                original.api.pokebytes(address, data)
                for first in range(0, len(data), 160):
                    restored.send(f"pokebytes 0x{address + first // 2:08X} {data[first:first + 160]}")
                entry["poke"] = {"address": words[1], "bytes": len(data) // 2,
                                 "restored": restored.cell(address, len(data) // 2, images) == bytes.fromhex(data)}
                print(f"   poke {words[1]} {len(data) // 2} bytes {entry['poke']['restored']}")
            elif words[0] == "eventfire":
                # eventfire I [TICKS [seeded]]: move scenario event I (0x00785D74 +
                # I*124) to the next month in both games, then tick both
                # TICKS (800 is a month) when it was moved. The clock is not
                # moved: skipping days leaves the two games' flood sweeps apart.
                import struct
                index = int(words[1], 0)
                base = 0x00785D74 + index * 124
                count = struct.unpack("<i", bytes(original.api.peekbytes(0x00785D70, 4)))[0]
                record = bytes(original.api.peekbytes(base, 124))
                year = original.api.peek(0x0078D7BC, 4)
                month = original.api.peek(0x0078D7C0, 4)
                start = original.api.peek(0x007848D8, 2)
                kind, flags = record[2], struct.unpack("<I", record[40:44])[0]
                info = {"index": index, "count": count, "type": kind, "flags": flags,
                        "year": year, "month": month, "start": start,
                        "same": restored.cell(base, 124, images) == record}
                # skip=K or only=K (last word) leaves out or keeps event kind K,
                # so invasions that end a city can run after the other events.
                filt = words[-1] if words[-1].split("=")[0] in ("skip", "only") else ""
                if filt:
                    words = words[:-1]
                    mode, k = filt.split("=")
                    if (kind == int(k, 0)) != (mode == "only"):
                        info["filtered"] = filt
                        flags |= 0x11
                if index < count and not flags & 0x11:
                    next_month, next_year = (month + 1) % 12, year + (month == 11)
                    writes = [(base + 3, bytes([next_month])),
                              (base + 20, struct.pack("<h", next_year - start))]
                    for address, data in writes:
                        original.api.pokebytes(address, data.hex())
                        restored.send(f"pokebytes 0x{address:08X} {data.hex()}")
                    info["fired"] = True
                    if len(words) > 3 and words[3] == "seeded":
                        info["ticks"] = seeded_ticks(original, restored, int(words[2], 0))
                    elif len(words) > 2:
                        original.step(["tick", words[2]])
                        restored.step(["tick", words[2]])
                entry["event"] = info
                print(f"   event {info}")
            elif words[0] == "buildings":
                # buildings PATH: LostTomb lists id type size x y screenX screenY.
                restored.send("buildings " + " ".join(words[1:]))
            elif words[0] == "buildmenu":
                # Rebuild the build menu 0x00404350 and sidebar 0x004051A0 in both.
                original.api.call(0x00404350, [])
                original.api.call(0x004051A0, [])
                restored.send("buildmenu")
            elif words[0] == "seeded":
                entry["seeded"] = seeded_ticks(original, restored, int(words[1], 0))
            elif words[0] == "sync":
                entry["sync"] = sync_ticks(original, restored, images)
                if not entry["sync"]["synced"]:
                    report["findings"].append({"line": number, "kind": "sync", **entry["sync"]})
            elif words[0] == "cellcheck":
                out = images / f"{words[1]}-cellcheck.txt"
                restored.send(f"cellcheck {out}")
                conflicts = [text for text in out.read_text(encoding="utf-8").splitlines()
                             if text.startswith("conflict ")]
                entry["cellcheck"] = conflicts
                if conflicts:
                    report["findings"].append({"line": number, "kind": "cellcheck",
                                               "conflicts": conflicts})
            elif words[0] in ("hover", "press"):
                # hover|press X0 Y0 X1 Y1 STEP NAME [CROP]: move (hover) or
                # click (press) over a grid. Each game is compared with its own
                # baseline (cursor at the crop corner) and the changed regions
                # (highlights, opened windows) are compared between the games,
                # so static rendering differences do not flag every point.
                x0, y0, x1, y1, step = (int(v) for v in words[1:6])
                name = words[6]
                crop = tuple(int(v) for v in words[7].split(",")) if len(words) > 7 else (0, 0, 1024, 768)
                # Optional settle frames after each move (tooltips wait for real time).
                settle = int(words[8]) if len(words) > 8 else 0
                base = [images / f"{name}-base-original.png", images / f"{name}-base-restored.png"]
                for side, path in zip((original, restored), base):
                    side.step(["move", str(crop[0] + 2), str(crop[1] + 2)])
                    side.shot(path)
                mismatches = []
                for y in range(y0, y1 + 1, step):
                    for x in range(x0, x1 + 1, step):
                        action = ["move", str(x), str(y)] if words[0] == "hover" else ["click", str(x), str(y), "3"]
                        original.step(action)
                        restored.step(action)
                        if settle:
                            time.sleep(settle / 60)
                            original.step(["frames", str(settle)])
                            restored.step(["frames", str(settle)])
                        left, right = images / f"{name}-original.png", images / f"{name}-restored.png"
                        original.shot(left)
                        restored.shot(right)
                        changed = [changed_box(base[0], left, crop, args.threshold),
                                   changed_box(base[1], right, crop, args.threshold)]
                        point_windows = [original.window(), restored.window()]
                        if not same_change(changed[0], changed[1]) or point_windows[0] != point_windows[1]:
                            kept = images / f"{name}-{x}-{y}"
                            left.replace(kept.with_name(kept.name + "-original.png"))
                            right.replace(kept.with_name(kept.name + "-restored.png"))
                            mismatches.append({"x": x, "y": y, "windows": point_windows,
                                               "changed": changed})
                        if words[0] == "press" and point_windows[0] != point_windows[1]:
                            raise RuntimeError(f"press {x},{y} left windows {point_windows}")
                entry["mismatches"] = mismatches
                if mismatches:
                    report["findings"].append({"line": number, "kind": words[0], "name": name,
                                               "points": mismatches})
                print(f"   {words[0]} {name}: {len(mismatches)} mismatching points")
            elif words[0] != "expect":
                entry["original"] = original.step(words)
                entry["restored"] = restored.step(words)
                if words[0] == "flood" and entry["original"] != entry["restored"]:
                    report["findings"].append({"line": number, "kind": "values", "step": line,
                                               "original": entry["original"],
                                               "restored": entry["restored"]})
                if words[0] == "flood":
                    print(f"   original {entry['original']} restored {entry['restored']}")
            windows = [original.window(), restored.window()]
            entry["windows"] = windows
            if words[0] == "expect":
                expected = int(words[1], 0)
                if windows != [expected, expected]:
                    report["findings"].append({"line": number, "kind": "expected-window",
                                               "expected": expected, "windows": windows})
            elif windows[0] != windows[1]:
                report["findings"].append({"line": number, "kind": "window",
                                           "step": line, "windows": windows})
            report["steps"].append(entry)
            print(f"{number}: {line} -> windows {windows[0]}/{windows[1]}"
                  + (f" diff {entry['comparison'].get('different_fraction', 'size'):.4f}"
                     if "comparison" in entry and entry["comparison"]["same_size"] else ""))
    finally:
        original.close()
        args.report.write_text(json.dumps(report, indent=2) + "\n",
                               encoding="utf-8", newline="\n")
    print(json.dumps({"steps": len(report["steps"]),
                      "findings": len(report["findings"]),
                      "report": str(args.report)}))
    return 0


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    run_parser = commands.add_parser("run")
    run_parser.add_argument("pid", type=int)
    run_parser.add_argument("control", type=Path)
    run_parser.add_argument("steps", type=Path)
    run_parser.add_argument("report", type=Path)
    run_parser.add_argument("--images", type=Path)
    run_parser.add_argument("--threshold", type=int, default=24)
    run_parser.add_argument("--tolerance", type=float, default=0.0)
    args = parser.parse_args(argv)
    return run(args)


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
