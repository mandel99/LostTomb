"""Attach a reversible diagnostic tracer to the pinned original Pharaoh.exe.

Requires the Python ``frida`` package. The tool attaches to an existing process;
it never launches, resumes, stops or kills the game. Example:

    python -I tools/pharaoh_runtime_probe.py list
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json --seconds 15
    python -I tools/pharaoh_runtime_probe.py observe PID OUT.json \
        --set dialogScrollPosition=0 --seconds 5

Only names explicitly writable in pharaoh_runtime_agent.js can be changed. Every
write is restored before the script unloads, including when observation fails.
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
except ImportError as error:
    raise SystemExit(
        "The frida package is required: create a disposable environment and "
        "install frida, or use the REA Frida session tools.") from error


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


def observe(args) -> int:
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
    script = session.create_script(AGENT.read_text(encoding="utf-8"),
                                   name="LostTomb Pharaoh runtime probe")

    def on_message(message, data):
        entry = {"message": message}
        if data is not None:
            entry["data_sha256"] = hashlib.sha256(data).hexdigest()
            entry["data_bytes"] = len(data)
        messages.append(entry)

    writes = []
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
        "before": before, "temporary_writes": writes, "after": after,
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
    observe_parser = commands.add_parser("observe")
    observe_parser.add_argument("pid", type=int)
    observe_parser.add_argument("output", type=Path)
    observe_parser.add_argument("--seconds", type=float, default=10.0)
    observe_parser.add_argument("--set", action="append", type=parse_write, default=[])
    args = parser.parse_args(argv)
    if args.command == "list":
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
