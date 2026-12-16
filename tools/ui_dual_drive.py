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
        else:
            raise ValueError(f"unsupported restored step: {' '.join(words)}")

    def shot(self, path: Path) -> None:
        bitmap = path.with_suffix(".bmp")
        self.send("capture " + str(bitmap.resolve()))
        diagnostic_control.bmp_to_png(str(bitmap), str(path))
        bitmap.unlink()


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
            elif words[0] != "expect":
                entry["original"] = original.step(words)
                entry["restored"] = restored.step(words)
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
