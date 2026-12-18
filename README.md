# LostTomb

**Work in progress: a C reconstruction of Pharaoh + Cleopatra 2.1.**

LostTomb rebuilds the behaviour of the 1999-2000 game in readable C, one
function at a time, from the pinned original `Pharaoh.exe` (GOG release).
Every translated function names its original address, and its behaviour is
checked against the original x86 code under emulation. The Windows x86 build
starts the game, plays the intro, runs the menus and loads missions. City
rendering, overlays, the sidebar, advisors and much of the simulation are
in place. Crashes, graphical glitches and missing behaviour are still
expected.

## Download and run

Tagged builds publish `LostTomb.exe` in
[Releases](https://github.com/mandel99/LostTomb/releases).

1. Place `LostTomb.exe` in your own Pharaoh + Cleopatra 2.1 installation,
   next to `Pharaoh.inf`, `Language.inf` and the `Data` directory.
2. Keep the installation's supporting files and media DLLs there.
3. Run `LostTomb.exe`.

The original EXE is not needed, but the original game data is. This project
does not distribute game data, music, videos, original executables or
third-party DLLs. Test on a copy of your installation and saves.

## Keyboard shortcuts and debug mode

These findings come from the pinned original `Pharaoh.exe` and its C
reconstruction. Unless a row says otherwise, LostTomb behaves the same.

### Shortcuts of the original game

| Keys | Where | Effect |
| --- | --- | --- |
| F1-F4 | city | Centre the view on bookmark 1-4 |
| Ctrl+F1-F4 | city | Store the current view as bookmark 1-4 |
| left Alt+1, left Alt+2 | city window only | Save a screenshot to `shot1.bmp` or `shot2.bmp` in the game directory (24-bit BMP, overwritten each time). Windows beeps because the game passes the key on to the default window handling. |
| Ctrl+Alt+C | city window only | Open the cheat prompt. The first confirmed entry enables cheats and shows a warning. |
| Ctrl+Alt+F | city window only, campaign loaded | Unlock every mission and save the player profile |
| F5 | windowed | Centre the window |
| F6 | | Switch between window and full screen (also the Options full-screen row) |
| F7-F9 | | Display modes |
| F12 | city | Minimap: toggle between the visible area and the whole map |
| Esc | | Quit prompt |
| Alt+X, Alt+Z, Alt+D | | Quit prompt, flood editor refresh, extra camera bounds |

Both the original and LostTomb start in a window; F6 switches to full screen
and back.

Both screenshot keys need the real Alt key. On a Czech (or any AltGr)
keyboard the right Alt is AltGr, which Windows sends as Ctrl+Alt, so
AltGr+1 does not take a screenshot.

The virtual-key codes do not depend on the keyboard layout: the top-row
digits are `VK_1`..`VK_0` on the Czech QWERTZ, QWERTY and programmer
layouts as on US English.

### Debug mode

The original game cannot enter debug mode. Its debug lock is a byte that
the executable initialises to "locked" and never writes. No key, command-line
switch or setting clears it, so the debug keys below and the three debug-only
cheats (`mockattack1`, `mockattack2`, `framecounter`) are unreachable in the
original. Every other cheat of the prompt works without debug mode.

LostTomb adds the command-line switch `-debug` (or `/debug`), which clears
that lock:

```
LostTomb.exe -debug
```

| Keys | Where | Effect | Source |
| --- | --- | --- | --- |
| Ctrl+G | city | Choose the god (0-4) | original |
| Ctrl+H | city | Choose the level (1-3) | original |
| Ctrl+J | city | Choose the effect (0-4) | original |
| Ctrl+K | city | Cast the chosen god effect | original |
| Ctrl+A | any window except name entry, with a player | Unlock every mission and save the player profile. In the city window the same press also toggles "every building allowed". | original |
| NumPad2 | any | Step the debug grid overlay | original |
| Ctrl+1 | city | Walker info panel | LostTomb |
| Ctrl+2 | city | City info panel | LostTomb |
| Ctrl+3 | city | Evolution info panel | LostTomb |
| Ctrl+4 | city | Building info panel | LostTomb |

The info panels exist in the original but have no keys there; their titles
still name F1-F4. LostTomb binds them to Ctrl+1-4, which the original leaves
unused, so F1-F4 stay bookmarks.

Ctrl+A in debug mode, Ctrl+Alt+F and winning or advancing a mission write
`Save/<player>.dat`. Back up the profile before you test them.

## Repository layout

| Path | Contents |
| --- | --- |
| `game/` | The reconstruction, by subsystem (`building/`, `city/`, `map/`, `rendering/`, `ui/`, `walker/`, `platform/` for the Windows host, ...). Each header lies next to its source. |
| `resources/` | Icon, cursors and version resource (`LostTomb.rc`) |
| `tests/` | Focused offline tests (CTest) |
| `tools/` | Reverse-engineering, coverage and verification tools |
| `tools/unicorn_diff/` | Native/C comparison harness ([README](tools/unicorn_diff/README.md)) |
| `evidence/` | Saved REA/Ghidra evidence, `function-map.json` and verification records |
| `function-map.csv` | One row per mapped function: address, name, source, translation and Unicorn verdict |
| `docs/` | Design notes, such as [startup to menu](docs/startup-to-menu.md) |
| `NEXT.md` | Working notes: current findings and open items |

Until December 2026 the repository also held `restore/`, an older tree of
generated C, IL and migration inputs. That tree served as the evidence source
for this reconstruction and was removed. It remains in the Git history; the
last commit that has it is `545b8d38`.

## Build

Requirements:

- Windows with Visual Studio 2022 or newer and the C++ desktop workload
- a Windows SDK
- CMake 3.25 or newer (the copy bundled with Visual Studio works)

The target is always **x86/Win32**.

```powershell
.\build.ps1
```

This writes `build/bootstrap-vs2022-win32/Release/LostTomb.exe` and prints its
size and SHA-256 without running it. The build needs neither the original EXE
nor game data. All warnings are errors.

To build and run the tests:

```powershell
cmake -S . -B build/tests -G "Visual Studio 17 2022" -A Win32
cmake --build build/tests --config Release
ctest --test-dir build/tests -C Release --output-on-failure
```

## How functions are reconstructed and verified

1. **Evidence.** REA and Ghidra (`tools/ghidra/`) provide function bounds,
   instructions, references and data layouts of the pinned EXE.
   `tools/decompilation_cache.py` answers from saved evidence before a
   decompiler is asked again.
2. **Translation.** The C keeps the native control flow and data widths. State
   is passed in typed context structs instead of absolute addresses. Each
   member comments the native global it reads.
3. **Naming.** Functions and variables use ClassMethod PascalCase names where
   the class and method are known, otherwise names after their behaviour. Texts
   follow the original English game texts.
4. **Unicorn comparison.** `tools/unicorn_diff/lt_diff.py` runs the original
   routine and the compiled C side by side under Unicorn on the same random
   memory states. It compares memory writes, return values, callee calls and
   their arguments:

   ```powershell
   python tools/unicorn_diff/lt_diff.py prepare --addresses 0x004CB0B0
   python tools/unicorn_diff/lt_diff.py run --cases 60
   python -I tools/function_map_csv.py
   ```

   The last command records the verdicts in `function-map.csv`. Per-function
   settings are in `tools/unicorn_diff/spec.json`, and explained differences
   are in `triage.json`.
5. **In-game check.** The host game can be launched with diagnostic hooks
   (`LOSTTOMB_DIAGNOSTIC_MISSION`, `..._MOUSE`, `..._CAPTURE`, ...) for
   framebuffer captures and visual comparison. No computer-control automation
   is used.

Status of `function-map.csv` on 2026-12-06:

| Category | Functions |
| --- | --- |
| Mapped functions | 3,407 |
| Unicorn **equal** | 722 |
| Unicorn DIFF | 87 (mostly triaged) |
| Unicorn skipped (context not yet bindable) | 683 |
| Unicorn no coverage | 37 |

A passing comparison covers the tested cases. It does not prove that the whole
game matches.

## Tagged releases

GitHub Actions builds a Windows x86 Release **only when a tag is pushed**:

```powershell
git tag -a v0.2.0-wip.20261206 -m "WIP build"
git push origin v0.2.0-wip.20261206
```

The workflow publishes these release assets:

- `LostTomb.exe`
- `README.txt` with run instructions
- `build-info.json`
- `SHA256SUMS.txt`

Only the three newest releases are kept. Their tags and the source history
stay.

## Tools used

- **REA and Ghidra:** analysis of the original binary
- **Capstone:** instruction decoding
- **Unicorn and Python:** native/C behaviour comparison
- **Microsoft Visual C++, CMake, MSBuild and PowerShell:** build
- **OpenAI Codex and Claude Code:** help with translation, tooling and
  verification. Every result is reviewed against native evidence.

## Reporting problems

Include the release tag or commit, your Windows version, the mission and the
steps that reproduce the problem. Logs and crash dumps can contain local paths
or saved-game data, so review them before you share them.
