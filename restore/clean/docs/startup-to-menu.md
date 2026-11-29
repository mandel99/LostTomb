# Startup through the title menu

## Reference boundary

Tutankhamun at pinned commit `a012b1a` was inspected across
[`app/startup.c`](https://github.com/dalerank/tutankhamun/blob/a012b1a137b1d5307a2382bfea8efacbbc8dbe43/src/app/startup.c),
[`app/play.c`](https://github.com/dalerank/tutankhamun/blob/a012b1a137b1d5307a2382bfea8efacbbc8dbe43/src/app/play.c),
[`game/run.c`](https://github.com/dalerank/tutankhamun/blob/a012b1a137b1d5307a2382bfea8efacbbc8dbe43/src/game/game/run.c),
[`game/startup_load.c`](https://github.com/dalerank/tutankhamun/blob/a012b1a137b1d5307a2382bfea8efacbbc8dbe43/src/game/game/startup_load.c),
and [`window/main_menu.c`](https://github.com/dalerank/tutankhamun/blob/a012b1a137b1d5307a2382bfea8efacbbc8dbe43/src/game/window/main_menu.c).
The reference separates preparation, host creation, repeated frame/tick work,
and menu window handlers. It is an architectural comparison only: no source
code or helper implementation was copied. Pharaoh's pinned EXE and its REA
evidence remain authoritative for call order, failure handling, windows, and
video transitions.

Tutankhamun's visible flow is split across files: `app_startup()` loads
configuration/text and game models, initializes runtime state, sets window
`0x44`, and measures speed; `play_run()` creates the host display, starts its
video path, and loops over host tick/frame callbacks; `game_run_frame()` updates
the mouse, dispatches background and foreground drawing around layout refresh,
dispatches input, and presents. `window/main_menu.c` contains handlers for the
title/front menu and the in-game menu. These boundaries help locate analogous
phases; they do not establish Pharaoh EXE behavior.

## Pinned executable sequence

The authority is `Pharaoh.exe` SHA-256
`fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d`:

1. `0x00413ED0` loads settings, text catalogs, probes the optional media drive,
   and sets default names.
2. It initializes the window and graphics, loads game assets and data models,
   initializes sound and runtime state, selects initial window `0x44`, measures
   speed, and may play the centered Bink intro. A key-down, system-key-down, or
   left-button-down skips that Bink playback. The typed preparation owner is
   `game/runtime/application_startup_prepare.c`.
3. The message/frame loop drives Smacker windows
   `0x44 → 0x40 → 0x41 → 0x3C` through the startup transition logic.
4. Window `0x3C` draws the localized “Click to start” prompt. A left- or
   right-button release advances to title/front window `0`. The title window
   has typed background, foreground, and input branches, but those branches are
   not yet composed into the native frame dispatcher.

The in-game main-menu window `0x30` and owner `0x004CB6A0` are a separate path;
calling that routine during application startup would skip the title/video
sequence.

The inspected Nesutera `PharaohWindow.BeginPostLoading` only starts the Bink
intro and then selects its own intro/title screens; it does not implement the
EXE's `0x44 → 0x40 → 0x41 → 0x3C` Smacker sequence. Its loading checkpoint order
is useful as a comparison, but that post-Bink flow is not authoritative.

## Supplied live-debug observations

The user-provided capture is preserved byte-for-byte under
[`evidence/startup-live-capture-20261117/`](../evidence/startup-live-capture-20261117/);
its SHA-256 manifest is [`startup-live-capture-20261117.json`](../evidence/startup-live-capture-20261117.json).
It reports breakpoint hits at the CRT entry, `0x00413ED0`, settings, and text
catalog loading, then entry into window/DirectDraw initialization. The captured
stack confirms the four-argument ANSI `WinMain(HINSTANCE, HINSTANCE, LPSTR,
int)` ABI, which the clean Windows entry now uses. The measured run required the
game installation directory as its working directory because startup paths are
relative. Its status output reports successful text loading and single-instance
setup, then a DirectDraw `SetDisplayMode` failure. This corroborates only the
startup stages observed before that failure; it does not verify asset loading,
intro playback, or arrival at the title menu. The supplied `rea-evidence.json`
has no structured capture records, so the raw live notes remain the primary
record of those observations.

## Reconciliation of the supplied address map

The supplied `evidence/startup_map.csv` has 23 entries. Comparing its addresses with `evidence/function-map.json` finds clean C owners for 21 entries, including the settings, text, window/graphics, asset, model, sound, video, frame-gate, status-log, and game-shutdown functions. The remaining two addresses without a function-map entry are CRT entry `0x00562FEA` and outer `WinMain` `0x00413ED0` (only typed sub-phases exist). The shutdown owner `0x004E63B0` is now mapped, with private-heap and interface-disposal operations still requiring host bindings. The sample `src/pharaoh_startup.c` and `src/demo.c` are callback demonstrations; they do not fill the WinMain gap or establish post-DirectDraw behavior. The live capture ends at the `SetDisplayMode` failure, so it adds no runtime evidence for later assets, video, frames, or the title menu.

## Existing C mapping and integration still required

The matching preparation and title-transition slices already exist in
`game/runtime/application_startup_prepare.c`,
`game/runtime/application_message_loop.c`, `game/runtime/frame_gate.c`,
`game/runtime/startup_window_transition.c`, and the title rendering/input
owners under `game/ui/`. They follow the EXE's order and state: startup selects
`0x44` and measures frame speed, then conditionally plays the centered Bink
intro (`Binks\low\intro.bik` or `Binks\high\intro_big.bik`). The native Bink
loop stops on a key-down, system-key-down, or left-button-down message. The
message/frame loop then runs the Smacker windows in order:
`0x44 → 0x40 → 0x41 → 0x3C`. The `0x3C` logo screen draws its localized prompt
(the visible “Click to start” text) and a left- or right-button release
advances to title/front menu window `0`. The in-game menu at `0x30` remains a
separate path. Tutankhamun's SDL host loop or its menu handlers are not
substitutes for these EXE-specific stages.

The supplied address map also identifies digital sound initialization at
`0x0055E6C4`. The clean library now owns it and its three native helpers at
`0x0055DEA2`, `0x0055E5D2`, and `0x0055EC7C` in
`game/runtime/digital_sound_device.c`. OS, Miles, wave-output, memory, and
sample-stop calls remain explicit typed operations; native startup order and
observed object offsets are recorded in `evidence/digital-sound-device-096.json`.

The startup status formatter at `0x004CE6E0` and its integer conversion helper
at `0x004CC5C0` are also mapped to typed C in
`game/runtime/status_log_format.c`. The 26-byte date/time text still comes from
a typed platform operation that must match the native CRT formatting chain at
`0x004CE8E0`; it does not fall through to the IL model.

REA's direct-call inventory for `0x00413ED0` (evidence
`ev_2885eda19d6bb970959dc2f0a17c5f298578f30ba3010d90c2208b2440edf288`)
confirms that clean owners cover the core preparation calls for configuration
and text, window creation, assets, models and campaign, sound and state,
geometry, speed measurement, optional video, and status formatting through the
typed `0x004CE6E0` owner. Its CRT timestamp conversion remains an explicit
platform operation. `0x004E63B0` and `0x00414750` are called together
only on the common exit path after the message loop. They now have typed C
owners in `application_game_shutdown.c` and `application_settings_shutdown.c`;
the game-shutdown owner still requires its explicit heap and interface operation
bindings. `game/runtime/application_winmain_run.c` now composes the observed
normal startup, message loop, and teardown order around those owners, including
the native entry's 0x44-DWORD clear and initial state-byte store. It remains an
uncounted composition helper: the abnormal SEH cleanup and real host context
construction are unresolved. `windows_bootstrap.c` now calls a separate typed
host sequence through settings, window creation, SG3 loading, pre-intro data,
and Bink playback. The native frame dispatcher, complete window procedure,
SmackW32 adapter, and transition from the logo screen to title window `0` are
still missing.

The frame's selector-to-`SetCursor` owner at `0x004CF460` is now typed C in
`game/runtime/cursor_selection.c`. It selects among the named resources loaded
by the `0x004CF960` window-creation owner; the Windows `LoadCursor` adapter
still needs to be wired into startup. Adding this leaf does not connect the
frame loop.

The ANSI Win32 adapter for the native application-window creation operations
is now called by the startup host in `game/platform/windows_startup_host.c`. It
binds `FindWindowA`, class/resource loading, `RegisterClassA`, `CreateWindowExA`,
and native focus/message operations. `WinMain` exists in
`game/platform/windows_bootstrap.c`, but it does not yet construct the shared
context for `pharaoh_application_winmain_run`; its temporary window procedure
does not implement the native frame/window dispatch.
The same platform layer now provides current-directory, COM, video-player
allocation/free, timestamp, and native CRT `status.txt` operations. These are
compiled bindings for the existing typed startup owners; the final state graph
and game-owned status messages still have to be composed by the host context.

The city-view startup chain is now direct clean C in
`game/runtime/city_view.c`. It owns the native 228 by 228 map traversal,
457 by 231 projection lookup, viewport presets for all three resolutions,
visible-map scans, viewport size getters, and camera boundary clamp. The
`0x00540B50` game-state initializer calls these owners directly instead of
four map-view callbacks. The bootstrap still must provide the typed map image
grid, diamond bounds, projection storage, and shared redraw state.
The dependent native screen-resize owner `0x00414BD0` is also clean C in
`game/runtime/graphics_screen_resize.c`; DirectDraw fallback now invokes it
directly before the clean city-warning reset. It preserves the native minimum
1,200,000-byte software framebuffer allocation and viewport/bounds refresh.

DirectDraw surface setup is now native C in
`game/runtime/graphics_surfaces.c`: `0x00426FF0` creates and checks the primary
and offscreen surfaces, optionally attaches the window clipper, and selects the
pixel format; `0x00427480` builds the offscreen surface request, and `0x00427510`
maps HRESULTs to the native status character. The `0x004D0480` owner in
`game/runtime/graphics_surface_context.c` now binds front/back surfaces to the
fade context and selects RGB555/RGB565; `0x004D0060` calls it directly and
ignores its result as the EXE does. These owners replace the former
`create_flipping_surfaces` and `attach_surface_context` callbacks. The native
`0x00426F60` back/front clear sequence is now in
`game/runtime/graphics_surfaces_clear.c`. The compiled Win32 adapter in
`game/platform/windows_graphics.c` binds the platform part of these operations
to DirectDraw, GDI, and window APIs; the startup host supplies these operations
and draws the five external loading checkpoints from their matching `.555`
sources. Game-owned frame-dispatch and Smacker callbacks remain unbound.
The supplied live run stopped at `SetDisplayMode`, so these post-mode branches
have static REA and compile evidence only.

The separate `pharaoh-startup-reconstruction` output was reviewed as an
additional map and evidence source. Its six captured evidence files are already
preserved byte-for-byte in `evidence/startup-live-capture-20261117/`. Its
`src/pharaoh_startup.c` and `src/demo.c` are a callback-based sample harness,
not native procedure reconstructions; their synthetic exit codes and generic
callbacks are not used as game behavior. The address list and observed order
agree with the typed owners above, while the live trace confirms only the early
stages through entry into DirectDraw.

- Frame dispatcher `0x004D6B60` has no clean owner yet (1,229 bytes, 104 basic
  blocks, 37 resolved direct callees). Ghidra shows it advances animation
  timing, runs the due simulation-tick batch, then updates mouse state, draws
  the screen background and foreground, dispatches window input, resets
  transient input, updates cursor/sound state, and conditionally refreshes the
  display. The clean project already owns several callees, including the tick
  gate, simulation tick, background/foreground slices, input reset, cursor
  selection, sound helpers, and graphics refresh. The remaining sequence reads
  walker and city-player state and invokes unowned update functions, so calling
  only the UI slices would not reproduce a complete startup frame.
- The startup foreground slice also owns window `0x13`: Ghidra confirms
  `0x004D75D0` draws a Smacker frame through `0x00538FA0`, optionally draws the
  active message-dialog overlay through `0x004C7340`, then finishes foreground
  processing. The overlay draw remains an explicit host callback until
  `0x004C7340` has its own clean C owner.
- The startup input slice covers window `0x13` from `0x004D8310`: an active
  message-dialog overlay delegates to `0x004C7770`; otherwise either observed
  byte condition stops playback through `0x00539170`. Their broader input
  meanings remain unresolved and are passed as explicit typed state.
- Screen-background dispatcher `0x004D71C0` is now a complete typed C switch
  in `game/runtime/screen_background_dispatch.c`, including dirty-state
  gating, tooltip-window override, every observed window case, call order,
  select-list arguments, and redraw-flag clearing. Window 0 calls the existing
  title-background owner directly. Its other drawing calls are typed action
  callbacks and still need bindings to their clean C owners. Full REA evidence
  is in `evidence/rea-screen-background-dispatch-085.json`. Comparison found
  one stale legacy label: the prior project's `WindowSalaryDialog` enum treats
  `0x4D` as salary, while the EXE sends `0x4D` and `0x4F` to advisor-comment
  drawing. The C owner follows the EXE; salary drawing is `0x2C`.
- Input/window dispatcher `0x004D8310` has only selected typed branches; its
  full body is 21,947 bytes and 912 basic blocks.
- The native window procedure at `0x00414CD0` is registered by `0x004CF960`,
  but Ghidra has no function boundary for it. REA byte evidence and a decoded
  message-table summary are in `evidence/window-procedure-analysis-086.json`.
  Its known create/destroy/paint/close cases are only part of a 5,824-byte
  observed code span (not a proven full body) that also dispatches activation,
  keyboard, mouse, and display state; a default-procedure fallback would not
  preserve that behavior.
- The bootstrap still uses a placeholder window procedure and does not call
  `pharaoh_application_winmain_run`. The application-window and DirectDraw
  adapters are compiled but not composed into the final context; the
  SmackW32/media adapter is still absent.

Until these pieces are implemented from the pinned executable evidence, the
current C code represents startup phases and menu slices, not an executable
path that reaches the visible title menu. No original or restored game was
launched for this analysis.
