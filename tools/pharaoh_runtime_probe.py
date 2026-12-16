"""Attach a reversible diagnostic tracer to the pinned original Pharaoh.exe.

Requires the Python ``frida`` package. The tool attaches to an existing process;
it never launches, resumes, stops or kills the game. Example:

    python -I tools/pharaoh_runtime_probe.py list
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json --seconds 15
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json \
        --set dialogScrollPosition=0 --seconds 5
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json \
        --action click:512,253,30 --action key:escape --seconds 1
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json \
        --action rclick:400,300 --action move:10,10 --action shot:orig.png

The cursor is virtual: while the agent is loaded the game's GetCursorPos calls
return the requested client point, so the real pointer never moves. shot:PATH
copies the game's RGB565 frame buffer into a PNG.

When the controller cannot reach an elevated game, bundle a step list for
the REA Frida backend; it runs once on load and reports `step` messages:

    python -I tools/pharaoh_runtime_probe.py bundle STEPS.json OUT.js

Steps: ["click",X,Y,FRAMES], ["rclick",X,Y,FRAMES], ["move",X,Y],
["key",NAME], ["frames",N], ["wait",MS], ["set",CELL,VALUE], ["snapshot"],
["shot",PATH.bmp].

Only names explicitly writable in pharaoh_runtime_agent.js can be changed. Every
write is restored before the script unloads, including when observation fails.
Input actions are restricted to the verified Pharaoh window and named keys.
"""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
import sys
import time

try:
    import frida
except ImportError:
    frida = None


def require_frida():
    if frida is None:
        raise RuntimeError(
            "The frida package is required: create a disposable environment and "
            "install frida, or use the bundle command with the REA Frida tools")


PINNED_SHA256 = "fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d"
AGENT = Path(__file__).with_name("pharaoh_runtime_agent.js")


def file_sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def process_image_path(pid: int) -> Path:
    query_limited_information = 0x1000
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
    kernel32.OpenProcess.restype = wintypes.HANDLE
    kernel32.QueryFullProcessImageNameW.argtypes = (
        wintypes.HANDLE, wintypes.DWORD, wintypes.LPWSTR,
        ctypes.POINTER(wintypes.DWORD))
    kernel32.QueryFullProcessImageNameW.restype = wintypes.BOOL
    kernel32.CloseHandle.argtypes = (wintypes.HANDLE,)
    kernel32.CloseHandle.restype = wintypes.BOOL
    process = kernel32.OpenProcess(query_limited_information, False, pid)
    if not process:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        capacity = wintypes.DWORD(32768)
        buffer = ctypes.create_unicode_buffer(capacity.value)
        if not kernel32.QueryFullProcessImageNameW(
                process, 0, buffer, ctypes.byref(capacity)):
            raise ctypes.WinError(ctypes.get_last_error())
        return Path(buffer.value)
    finally:
        kernel32.CloseHandle(process)


def matching_processes():
    return [process for process in frida.get_local_device().enumerate_processes()
            if process.name.lower() == "pharaoh.exe"]


def parse_write(text: str) -> tuple[str, int]:
    name, separator, value = text.partition("=")
    if not separator or not name:
        raise argparse.ArgumentTypeError("write must be NAME=VALUE")
    try:
        return name, int(value, 0)
    except ValueError as error:
        raise argparse.ArgumentTypeError("write value must be an integer") from error


def parse_action(text: str) -> tuple:
    kind, separator, value = text.partition(":")
    kind = kind.lower()
    if not separator:
        raise argparse.ArgumentTypeError(
            "action must be click:X,Y[,FRAMES], rclick:X,Y[,FRAMES], move:X,Y, "
            "key:NAME, frames:N, wait:SECONDS or shot:PATH")
    try:
        if kind == "shot" and value:
            return kind, Path(value)
        if kind == "move":
            x, y = (int(part, 0) for part in value.split(","))
            return kind, x, y
        if kind in ("click", "rclick"):
            parts = value.split(",")
            if len(parts) not in (2, 3):
                raise ValueError
            x, y = int(parts[0], 0), int(parts[1], 0)
            frames = int(parts[2], 0) if len(parts) == 3 else 1
            return kind, x, y, frames
        if kind == "key" and value:
            return kind, value
        if kind == "frames":
            return kind, int(value, 0)
        if kind == "wait":
            seconds = float(value)
            if seconds < 0 or seconds > 30:
                raise ValueError
            return kind, seconds
    except ValueError as error:
        raise argparse.ArgumentTypeError(f"invalid {kind} action: {value}") from error
    raise argparse.ArgumentTypeError(f"unsupported action: {kind}")


def capture_frame(api, target: Path) -> dict:
    """Copy the game's RGB565 frame buffer and store it as a PNG."""
    from PIL import Image
    target = target.resolve()
    target.parent.mkdir(parents=True, exist_ok=True)
    bitmap = target.with_suffix(".bmp")
    result = api.shot(str(bitmap))
    with Image.open(bitmap) as image:
        image.convert("RGB").save(target)
    bitmap.unlink()
    result.update({"path": str(target), "sha256": file_sha256(target)})
    return result


def execute_actions(api, actions: list[tuple]) -> list[dict]:
    results = []
    for action in actions:
        kind = action[0]
        if kind == "click":
            results.append({"kind": kind, "result": api.click(*action[1:], "left")})
        elif kind == "rclick":
            results.append({"kind": kind, "result": api.click(*action[1:], "right")})
        elif kind == "move":
            results.append({"kind": kind, "result": api.move(*action[1:])})
        elif kind == "shot":
            results.append({"kind": kind, "result": capture_frame(api, action[1])})
        elif kind == "key":
            results.append({"kind": kind, "result": api.key(action[1])})
        elif kind == "frames":
            results.append({"kind": kind, "result": api.frames(action[1])})
        else:
            time.sleep(action[1])
            results.append({"kind": kind, "seconds": action[1]})
    return results


def bundle(args) -> int:
    """Write an agent source that runs STEPS once when a host loads it."""
    steps = json.loads(args.steps.read_text(encoding="utf-8"))
    if not isinstance(steps, list) or not all(isinstance(step, list) and step
                                              for step in steps):
        raise RuntimeError("steps must be a JSON list of non-empty lists")
    source = ("globalThis.pharaohSteps = " + json.dumps(steps) + ";\n"
              + ("" if args.trace else "globalThis.pharaohQuiet = true;\n")
              + AGENT.read_text(encoding="utf-8"))
    args.output.write_text(source, encoding="utf-8", newline="\n")
    print(json.dumps({"steps": len(steps), "output": str(args.output)}))
    return 0


def observe(args) -> int:
    require_frida()
    module_path = process_image_path(args.pid)
    if module_path.name.lower() != "pharaoh.exe":
        raise RuntimeError("selected process is not Pharaoh.exe")
    observed_hash = file_sha256(module_path)
    if observed_hash != PINNED_SHA256:
        raise RuntimeError("selected Pharaoh.exe does not match the pinned SHA-256")

    device = frida.get_local_device()
    try:
        session = device.attach(args.pid)
    except frida.PermissionDeniedError as error:
        raise RuntimeError(
            "Frida cannot access Pharaoh.exe; run this controller at the same "
            "Windows integrity level as the game, or use the REA Frida tools") from error
    messages = []
    script = session.create_script(
        ("" if args.trace else "globalThis.pharaohQuiet = true;\n")
        + AGENT.read_text(encoding="utf-8"),
                                   name="LostTomb Pharaoh runtime probe")

    def on_message(message, data):
        entry = {"message": message}
        if data is not None:
            entry["data_sha256"] = hashlib.sha256(data).hexdigest()
            entry["data_bytes"] = len(data)
        messages.append(entry)

    writes = []
    actions = []
    loaded = False
    try:
        script.on("message", on_message)
        script.load()
        loaded = True
        api = script.exports_sync
        info = api.info()
        if os.path.normcase(os.path.abspath(info["modulePath"])) != os.path.normcase(
                os.path.abspath(module_path)):
            raise RuntimeError("attached module path changed during verification")
        before = api.snapshot()
        for name, value in args.set:
            writes.append(api.apply(name, value))
        actions = execute_actions(api, args.action)
        deadline = time.monotonic() + args.seconds
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                break
            time.sleep(min(0.1, remaining))
        after = api.snapshot()
    finally:
        try:
            if loaded:
                script.exports_sync.restore_all()
        finally:
            if loaded:
                script.unload()
            session.detach()

    report = {
        "format": 1, "original_executable_changed": False,
        "save_files_changed": False, "process_terminated": False,
        "pinned_sha256": PINNED_SHA256, "module": info,
        "before": before, "temporary_writes": writes,
        "input_actions": actions, "after": after,
        "messages": messages
    }
    args.output.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                           encoding="utf-8", newline="\n")
    print(json.dumps({"pid": args.pid, "events": after["events"],
                      "dropped": after["droppedEvents"],
                      "output": str(args.output)}, ensure_ascii=False))
    return 0


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("list")
    bundle_parser = commands.add_parser("bundle")
    bundle_parser.add_argument("steps", type=Path)
    bundle_parser.add_argument("output", type=Path)
    bundle_parser.add_argument("--trace", action="store_true",
                               help="keep image and rich-text draw events")
    observe_parser = commands.add_parser("observe")
    observe_parser.add_argument("pid", type=int)
    observe_parser.add_argument("output", type=Path)
    observe_parser.add_argument("--seconds", type=float, default=10.0)
    observe_parser.add_argument("--trace", action="store_true",
                                help="report image and rich-text draw events")
    observe_parser.add_argument("--set", action="append", type=parse_write, default=[])
    observe_parser.add_argument("--action", action="append", type=parse_action,
                                default=[])
    args = parser.parse_args(argv)
    if args.command == "bundle":
        return bundle(args)
    if args.command == "list":
        require_frida()
        for process in matching_processes():
            print(json.dumps({"pid": process.pid, "name": process.name}))
        return 0
    if args.seconds <= 0 or args.seconds > 300:
        parser.error("--seconds must be in (0, 300]")
    return observe(args)


if __name__ == "__main__":
    try:
        raise SystemExit(main(sys.argv[1:]))
    except (RuntimeError, OSError) as error:
        print(f"pharaoh_runtime_probe: {error}", file=sys.stderr)
        raise SystemExit(1)
