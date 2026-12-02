# Next work queue (read this instead of PROGRESS.md)

## Windows city input dispatcher (native 4D8310): wiring status

Wired: `pharaoh_windows_city_ui_ingame_dispatch` (`game/platform/windows_city_ui.c`)
is called from `windows_mission_runtime.c` for entry windows 1, 3 and 6, before
the legacy navigation. It fills every member the host already owns (frame mouse,
window, redraw/focus/ui-mouse fields, `city_transient` E94E14, editor flag,
sidebar collapse and x positions, game/editor headers, minimap click and hover,
`top_info_focus` 70569C, image and generic input, input button tables, scroll
input and scroll).

Gate: the native dispatcher is NOT called while any member is NULL. The missing
names are logged once with OutputDebugString, and the legacy navigation path
runs. So the top-bar menu and build panel still do not respond to clicks.

Remaining owners (the gate's list; verify native addresses in REA/Ghidra before
binding, do not guess):
- `menu_bar`: CLOSED (commit d23f4193). Owners from disassembly of native
  0x00426030: return window 705728, hovered item 70572C, active header 705724,
  refresh mode F53F74; hovered header = menu_focus 7056A8, selected = 705730.
- `dropdown`: state objects are host-built now (`game/platform/windows_menu_state.c`,
  `PharaohWindowsMenuState` in `windows_city_ui.c`). They bind the settings state
  (settings file, sound device and stream operations, PostMessageA escape,
  saved defaults at 60579C, live current window, redraw and keep-open words), the
  menu state, and the five row labels, which are text_entry words of the mutable
  game row tables. Row tables are non-const; the editor tables stay const.
  Row invokes are NULL-safe: `menu_dropdown_input.c` skips a NULL invoke.
  Bound rows (native VA -> C owner):
  - Options: 402BC0 sound_open, 402EE0 sound_apply, 4032C0 speed_apply,
    402BE0 options_open, 40C7D0 classical names, 402E30 speed_open,
    403500 autosave, 403540 pyramid speedup (all 8 rows).
  - Help: 403410 cycle tooltips, 403490 warnings (2 of 4).
  - File: 402B90 request escape (1 of 6).
  Still NULL, skipped by the dispatch:
  - File 4023A0 restart: needs reset_mission_records 004D3C40,
    call_516BB0, call_516990, show_main_menu_window 004CB6A0, entry_mode and
    the file-selection state. None of these has a host owner.
  - File 418510 campaign continue: a typed translation exists
    (`game/include/pharaoh/scenario/campaign_continue.h`), not wired to this state.
  - File 402450 load, 402540 save, 402630 delete: load/save state
    (`load_save_actions.h`), not this state.
  - Help 4033F0 help and 403400 about: show_help is unbound. Both call
    004C5BF0 (`pharaoh_message_dialog_show`), which needs a
    PharaohMessageDialogOpenState owner.
  - Overseers 40A0E0 (all 13 rows; item id in row +12): the advisor action
    with its own state (`advisor_open.h`). Address 409580 is not in any row.
  Unresolved or host-local words (documented in `windows_menu_state.h`):
  - tooltip secondary label 005C9062 (not in any game row table);
    kept in `tooltips_secondary_storage`.
  - option words 6DE510 (flags), E38EF0 (saved flags), F53F18 (dropdown latch),
    F53F4C (display latch), F53F20 (speed latch), F53F1C (sound latch):
    held in the settings state, so they persist only for this process. Native
    owners beyond these addresses are not bound. No startup writer of 60579C
    is bound either; the pinned image holds zeros there.
  - Label VAs follow from the row tables (Help base 5C9010, Options base
    5C8F90, +16 per row, +2 for text_entry).
  Verification: `build.ps1` exits 0 with no warnings. The diagnostic run
  exits 0 and writes its capture. The dispatch gate still lists unowned
  members (tutorial, messages, build_menu, selection, construction, drag,
  finish), so no click reaches these actions yet. Click behaviour is not verified.
- `build_menu` and the build click provider: `providers.build` is unbound in
  `city_input_action_bindings.c`, so a category button cannot run yet. Needs
  requirements, terrain rule, popup size table 5CF63C, popup counters
  7056F0/E8/E4, selection tick/variation/cells, editor 605A* fields, goal ids
  784DE0, cities, sprite libraries.
- `map`, `construction`, `drag`, `finish`, `construction_place_ok`, `selection`:
  runtime-owned construction state (`windows_mission_runtime.c`) must be passed in;
  the selection pools (legion/warship/transport) have no host owner.
- `tutorial`, `messages`, `tooltip`, `rotate` (trailing trigger, 705698),
  `top_info_left_edges`, `editor_map_preview`: no bound owner yet.

Six-owner gate (2026-12-02): none of `tutorial`, `messages`, `selection`,
`construction`, `drag`, `finish` is bound yet, so `pharaoh_city_ingame_dispatch`
is still not reached. No code changed in this step. The blockers are below; each
one needs state the Windows host does not expose.
- `tutorial`: `PharaohTutorialCompletionContext` is `s->tutorial`
  (`windows_simulation.c:1671`, private to that file). Also unbound:
  `allowed_legions` 784D2A (three WORDs) and `retained_parameters` (15-word
  block, native 4E0CF0). Blocker: an accessor on the simulation that returns the
  completion context.
- `messages`: `PharaohCityMessageQueueContext` is `s->messages.queue`
  (`windows_simulation.c:152`, `windows_city_messages.h`). The dialog open state
  and the warning state are in the same struct. Blocker: the same kind of accessor.
  Once it exists, `messages` needs no new owner.
- `selection`: the pools are simulation-owned: walkers 0xBCD5F8, walker grid
  0xB350DC, formations 0xBCB9C8 (50x144), legion/warship/transport selection
  BCB9C0, D05704/0C, D05700/08. Map-input cells (`selected_grid`, cursor, grid
  start) are reachable from the mission runtime. Blocker: pool accessor.
- `construction`: runtime fields (anchor, start/end, tool, ferry, buildings)
  are reachable from `windows_mission_runtime.c`. Blocked by `undo`
  (`PharaohConstructionUndoContext`: natives AE8E7C, B285CC, B67D1C, ADC36C,
  saved buffers) and `routes` (`PharaohConstructionRouteContext`). Neither has a
  host owner.
- `drag`: needs the construction input (above) and a `PharaohConstructionPreviewContext`:
  commit (`windows_simulation.c:179` `undo_commit`), connection and ferry-route
  contexts, city bank EA1870, and `fallback_cell` BCA2E4 (no host owner).
- `finish`: needs the commit context (`undo_commit`, above), an editor
  terrain context (`PharaohEditorTerrainContext`, no host owner), and
  `selection_tile` BCA2C4, fallback BCA2E4, orientation BCA2E0.
- `build_menu` is also in the gate list (`windows_city_ui.c:698`), so a NULL
  build menu blocks the dispatch even after the six are bound. It needs the
  `providers.build` work described above.

Next step to unblock: add read-only accessors to `windows_simulation.c` for
`tutorial`, `messages` and `undo_commit`. Then bind undo (AE8E7C, B285CC,
B67D1C, ADC36C) and the route and preview owners in the mission runtime.

Also unbound in `city_input_action_bindings.c`: undo, pending messages, rotation,
editor tools, advisor, editor route, timer. Each action token there needs its
provider before its button can run.

Diagnostic mouse (verified): `LOSTTOMB_DIAGNOSTIC_MOUSE="frame,x,y,buttons;..."`
(logical x/y, bit0 left, bit1 right) overrides the raw sample and button bits in
`pharaoh_windows_game_input_update`, before the native `pharaoh_mouse_update`.
Each applied event is logged. Set `LOSTTOMB_DIAGNOSTIC_LOG=<file>` to append the
diagnostic lines (also sent to OutputDebugString). Example run: events at frames
1 and 3 both fired, and the gate line listed the 15 unowned members.

Owner map for the next pass (from `mission_scene.h` accessors and member headers):
- `build_menu`: `pharaoh_mission_scene_build_menu_live` returns the live
  `PharaohBuildMenuContext`; the selection context still needs requirements,
  terrain rule, construction tool fields, and the popup table.
- `construction` begin (REA `procedure_pseudo_code 0x00405c20`, Pharaoh.exe
  sha256 fde7cd65...): reads BCA300 (selected), BCA304/308 (anchor x/y), BCA2D8
  (grid base), AB623C (byte grid), BCA310 (ferry), E38E60 (flag), 6059E8 (tool);
  writes 6059D0/D4/D8/DC/E0 (drag and anchor), 605798, BC96CC, 6059E4; calls
  FUN_00484F60 and FUN_0051B680/FUN_0051C790. Owners for BCA2D8, AB623C,
  605798 and BC96CC are not bound yet.
- `construction`, `finish`, `drag`: `pharaoh_mission_scene_construction`,
  `pharaoh_mission_scene_undo`, `pharaoh_mission_scene_routing`.
- `messages`: `pharaoh_mission_scene_messages` returns
  `PharaohCityMessageScenarioReset`; `PharaohCityMessageQueueContext` also needs
  layouts, strings, file fallback, and dialog owners (not yet identified).
- `tutorial`: completion flags 7027B8 (26 bytes), menu flags 6FDC88 (menu
  bytes 44/60/72/84 alias notice fields), mission id E38EA8, advisor override
  E38EBC, rules 5794B0, and the menu counts and sidebar owners are all reachable
  through `pharaoh_saved_scene_native_symbol` (game/scenario/saved_scene_native.c)
  and the host sidebar. Still open: allowed legions 784D2A/784D2C (native 417B40
  reads them; no saved-symbol entry yet) and the 15-word retained message packet
  written by 417B40 and read by 4E0CF0 (owner not identified; derive from the
  native code with REA/Ghidra).
  REA check (sha256 fde7cd65..., Pharaoh.exe): `procedure_pseudo_code 0x00417b40`
  shows the tutorial inputs: flags DAT_006fdcc4/cd0/cdc gate legion words
  DAT_00784d2a/2c/2e; done flag DAT_006fdcb4; notice DAT_00e950dc; it calls
  FUN_004e0cf0(0x83,...) with a 3-word stack block (0x248..0x250 text ids).
- `top_info_left_edges`: no owner found; the header only declares a 3-entry array.

Verification: `build.ps1` exits 0 and warning-free. The diagnostic run
(`LOSTTOMB_DIAGNOSTIC_WINDOW=1`) exits 0 and writes its capture. Click behaviour is
NOT verified: AGENTS.md forbids computer-control automation and there is no
diagnostic input hook. Behaviour checks against the original are deferred.

## Build panel binding status (2026-12-02, session build-panel)

Result: no build-panel member was bound in this pass. The dispatch gate in
`pharaoh_windows_city_ui_ingame_dispatch` (`windows_city_ui.c`) is all-or-nothing:
it needs `tutorial`, `messages`, `selection`, `construction`, `drag` and `finish`
as well as `build_menu`. Binding `build_menu` alone would not make a click reach
`pharaoh_city_build_menu_handle_input` or the `providers.build` path, so no
partial wiring was added. Member status below was checked by reading the structs
(`game/include/pharaoh/ui/city_ingame_dispatch.h`, `construction_input.h`,
`build_menu.h`) and grepping the host sources; each "host?" entry must be
re-read before binding.

`PharaohCityBuildMenuInputContext` (`build_menu`, native 403E00):
- selection: a `PharaohCityBuildSelectionContext` (see below). Not bound.
- expanded_x, collapsed_x, sidebar_collapsed: host has them (`content.sidebar_x`,
  `content.collapsed_x`, `u->collapsed`). Likely bindable.
- label_width (E94DAC), mouse_x (E38E34), mouse_y (E38E30), left_pressed: mouse
  and label state. Host has the mouse; label width owner not checked.
- rectangles (28-byte rows, 30 rows): projected per row table. Not checked.
- focus (`PharaohGenericButtonFocusState`) and focused_button (7056C8): not bound.

`PharaohCityBuildSelectionContext` (native 403D70 / 405200):
- menu (`PharaohBuildMenuContext`): host has the live menu via
  `pharaoh_mission_scene_build_menu_live`. Bindable, not yet wired.
- construction (`PharaohConstructionInputContext`): bound in
  `game/platform/windows_city_construction.c` (AB623C = elevation grid, 605798 =
  drag_refresh, BC96CC = first initial cell byte). `routes` is NULL: only the road
  tools (5,6,7,8,0xa8,0xa9) call it, and the dispatch gate binds only tools 0 and 10.
  See "Construction placement status (2026-12-02)" below.
- requirements, terrain_rule: no host owner found. Native address not resolved.
- button_parameter (D3B198): host has `h->button_parameter`. Bindable.
- popup_sizes (5CF63C table), popup_count/y_offset/width (7056F0/E8/E4): no
  host owner found.
- scenario_mode (978D70): host reads `build_menu->settings->is_custom_scenario`.
  Bindable only if this is the same word; verify first.
- current_tick (E92E0C), orientation (BCA2E0): no host owner found.
- selection_tick, variation (BC9710/14), selected_cell, anchor_cell (BCA300/BCA2C4):
  no host owner found.
- selection_locked (605A5C): host has `r->selection_locked`. Bindable.
- editor_category, editor_brush_size, editor_entry_point (605A30/34/2C),
  editor_invasion_point, editor_special_point (605A28/24),
  editor_river_point, editor_other_point (605A1C/20), editor_animal (784B94): no
  host owner. Editor path is not dispatched yet.
- obelisk_size (5E6970), pyramid_choice (576144): no host owner found.
- goal_definition_ids (784DE0): host has goal data in `scene_assets.c`. Not checked.
- cities (`PharaohConstructionCommitCity`, 0x49D8 each): host owns the saved city
  storage. Not checked.
- sprite_libraries, sphinx_stage_library_names, sphinx_fixed_library_name: host
  loads sprite libraries (`windows_startup_host.c`). Names not checked.

Gate members still NULL (the dispatcher cannot run until each has an owner):
tutorial (7027B8, 6FDC88, E38EA8, E38EBC, 5794B0; see the tutorial note above),
messages (`PharaohCityMessageQueueContext`), selection (legion/warship/transport
pools), construction, drag, finish.

Next step: resolve the table of addresses above with
`python -I tools/disasm.py 0xADDR` before binding, starting with
`pharaoh_city_sidebar_build_click` (403D70). It always reads `construction`,
`menu`, `button_parameter`, `scenario_mode` and the popup fields
(`resize_popup`). Categories 1, 2 and 3 also call `set_type`, which needs
`requirements`, `terrain_rule` and the selection fields.

## Tools (run from `restore/clean`, outputs in ignored `build/coverage/`)

1. `python -I tools/coverage_gap.py` -> `queue.csv`: class per EXE address
   (`clean` = owned in `evidence/function-map.json`).
2. `python -I tools/translation_index.py` (~7 min, scans both projects, incl.
   unannotated C via name/comment/file/JSON metadata/forwarding wrappers) ->
   `translations.csv` (all candidates) + `best.csv`. Re-rank only: `--rank`.
3. `python -I tools/port_ready.py` -> `ready.csv`: typed best candidates sorted
   by how many addressed callees are not yet in clean.

Never print whole CSVs; filter them.

## Snapshot 2026-11-28 (after batch 1)

`units.json` lists 4402 entries; 1379 of them (0x56B000-0x56E200) are compiler
SEH unwind funclets, leaving 3023 game functions.

| state | count |
| --- | ---: |
| owned by clean | 2238 (74 %) |
| typed C exists, all addressed callees in clean | ~220 (154 own, 71 derived from MIT reference projects) |
| typed C exists, 1+ callees not yet in clean | ~80 |
| wrappers / register frames / raw decompilation only -> REA/Ghidra | ~550 |

Reference-derived bodies (file header names MIT/ReferenceLicense, tutankhamun,
etc.) may be imported only when they match the pinned EXE behavior (user
decision 2026-11-28): compare each body against the pinned EXE, then pass a
`tools/native_cohort` p-code comparison (original x86 vs linked Release C) on
authored cases before mapping it. Any mismatch: translate from the EXE instead.
A body that matches the EXE is treated as EXE-derived: no MIT/reference mention
in the clean source; record the comparison receipt in the evidence file.

## EXE evidence sources (in this order)

1. REA MCP (`rea`), 2. Ghidra MCP (`ghidra`) — both registered for Claude Code
   in the untracked, git-excluded `.mcp.json` at the working-directory root
   (same commands as `~/.codex/config.toml`); restart the session to load them.
3. Offline fallback: `evidence/ghidra-typed-pseudocode-20261116-after-java-types.c`
   (whole-program typed Ghidra export; locate `/* <addr> <name> */`, read only the body).
Excluded as non-translations: evidence pseudocode, tests/fixtures,
`ollama-batch/units/*/original.c`, `restore/src`, `restore-v7`, SEH funclets.

Done: batch 1 `game/population/migration.c` (49b9c11f); batch 2 (38ff3402):
0x004E90F0 0x00458D80 0x00459070 (migration.c), 0x00459350
(`game/city/labor_unemployment.c`), 0x0045AAA0 0x0045AAE0 0x0045D010 0x0045D370
(`game/commerce/warehouse_trade.c`). Owned now: 2186 of 3023.
Pattern: module-local typed record views with `_Static_assert` offsets, context
struct, existing clean callee owners; fields marshalled into normalized clean
APIs (e.g. `PharaohFinanceLedger`) as in `construction_commit.c`.

Done: batch 3 (bce0d99f) migration tick/aging; batch 4 (e454126b) 15 functions in
`game/building/lifecycle.c` (walker delete, building release/delete, lifecycle state
machine, house evolve tick, water access, workshop stock); batch 5 (b74e22f3) 9
functions in `game/building/fire.c` (fire/damage risk, collapse, rubble, burning
ruins). Shared context/views: `game/include/pharaoh/building/lifecycle.h`
(views generated by `build/coverage/tools/genview.py`, offsets checked with
`tools/disasm.py`). Owned now: 2214; unowned game functions: 815.

Done: batch 6 (army tick 0x004B7790 subtree, 6 functions): routing searches
0x005181C0 0x0051A420 0x004EB4C0 in `game/map/animal_routing.c`; enemy army
0x004B8CF0, herds 0x004B92E0 and 0x004B7790 in `game/military/army_update.c`
(normalized enemy-query/move owners bound via `PharaohArmyOperations`).
Owned now: 2220.

Done: batch 7 (god effects subtree `--subtree 0x004C47A0`, 23 functions) --
7a 056c56e5 (`game/religion/god_effects.c` + `game/core/crt_qsort.c`), 7b a38985f2
(`game/religion/god_curses.c`), 7c (`game/religion/god_dispatch.c`: celebrants
0x00461B20 0x00461950, pyramid hurry 0x004F3AA0, festival tick 0x004EA000,
dispatcher 0x004C47A0). Shared context: `PharaohGodEffectContext` in
`game/include/pharaoh/religion/god_effects.h` (player record view now covers the
god/festival fields at 0x00EA1870 + player*0x49D8). Owned now: 2243; unowned 791.
Map entries: use `build/coverage/tools/map_add.py` (add/replace by address; never
strips other sessions' entries). When a shared header changes, re-run map_add for
every entry bound to that header so header_sha256 stays current.

Done: batch 8 17d431b2 (`game/runtime/crt_heap_alloc.c`, 10 CRT heap functions);
batch 9 (`game/monuments/pyramid_construction.c`, subtree 0x004F3890: 0x004EE5D0
0x004EE630 0x004EF200 0x004F31F0 0x004F3370 0x004F3690 0x004F3850 0x004F3890;
also fixes 0x00561BDC to search the header list). Owned now: 2261.
Helper: `build/coverage/tools/mkspec.py new.json spec.json [changed files]` builds a
map_add spec (defaults + entries, refreshing entries bound to changed files).
Done: batch 10 (`game/simulation/flood_canals.c` 0x00468590 0x004BECC0 0x004BEB90
0x004BE640; `game/building/work_camp.c` 0x00467220 0x004BED70). Owned now: 2267.
Done: batch 11 (`game/commerce/storage_source.c` 0x0045BB50;
`game/monuments/laborer_job_finders.c` 0x004F01E0 0x004E5C00). Owned now: 2270.
Done: batch 12 (`game/monuments/monument_laborer_checks.c` 0x00401D40 0x00401ED0
0x00401F30 0x00547C10 0x00559110 0x004BC2E0 0x004BC3B0; monument objects modeled as
PharaohMonumentJobObject with the virtual slot +0x24 as host callback). Owned now: 2277.
Done: batch 13 (same module: mausoleum 0x004E05F0 0x004E0C00, sun temple 0x005421D0
0x00542A80, dispatcher 0x004BC140). Owned now: 2282. 61 functions since batch 7a: run the
joint native/C replay (tools/native_cohort) before expanding much further. Joint native/C replay due (~50 since 7a).
Remaining CRT stdio cluster (0x00561994 0x0056489E 0x005648C9 0x00564AB1 0x00568EC2
0x005664D5 0x0056917B ...) needs one reconciled FILE/lowio context first: existing
leaves use PharaohCrtFileLeaf, PharaohCrtFileStream and PharaohCrtLowioLeafState.

Next: `python -I tools/branch_queue.py` (largest roots 0x004D6B60 ~141 and
0x00451C50 ~100 functions; split them with `--subtree`).

Find further batches: `python -I tools/branch_queue.py` (branches.csv) and
`python -I tools/branch_queue.py --subtree <addr>...` for a bottom-up subtree.
Session helpers (ignored build dir, recreate if missing):
`build/coverage/tools/show.py <addr>...` prints an export body + clean owners of
its callees; `sigs.py <name>...` prints clean signatures; `map_entries.py
<spec.json>` rebuilds this session's appended map block in the working map and
a HEAD-based copy (`$TEMP/fm_head.json`) for owner-only staging.

Previously missing map entries are now registered: 0x004035F0 0x00436310
0x00438E50 0x00441130 0x00493610
0x004EF550 0x004F0D30 were rechecked through live REA and mapped on 2026-11-29.

## Legacy PascalCase tree (2026-11-29)

The working tree of the old `restore/` project (outside `clean`, never committed:
PascalCase `runtime/`, `Source/`, `src/Unit*.c`, `include/Pharaoh`, dated 7–9 Nov)
holds C for 395 of the 747 unowned non-SEH addresses:
`evidence/legacy-tree-candidates-20261129.csv` (address, tier, file, function, lines).
- tier 1 (71): typed C bodies (`runtime/Managers/*Logical.c`, `runtime/*C.c`,
  `Source/**`, some `src/Unit*.c`); mostly reference-derived over the legacy
  world API (`WalkerGet`, `mapGrids`, …).
- tier 2 (324): generated `src/Unit*.c` / `direct_c` with `Original*`/legacy calls.
Use these as the starting body for the matching branch: check them against
REA/Ghidra, then rewrite them over clean context structs. A body that matches the
EXE is treated as EXE-derived. Tier 1 comes before plain REA translation.

## Batch order

1. Map entries above (cheap).
2. `ready.csv` rows (own translations first) with `missing_callees=0`, grouped by source file/module,
   20-30 per batch: port body to typed clean C (context structs, no
   `Restore*`/`Original*` calls: replace each with the clean owner of that address).
3. The 83 rows with missing callees, after their callees land.
4. ~594 remaining: cached REA decompilation / headless Ghidra
   (`tools/ghidra/ExportTypedPseudocode.java`), outputs to files.

## Per batch (see AGENTS.md)

Implement -> one build -> `tools/migration_workflow.ps1 verify` -> map +
evidence entry -> commit only own files -> push `main`. One batch per fresh session.

Progress 2026-11-29: 52 of 73 tier-1 addresses ported (commits 25c61a7b..05eb54e3 plus the recorded 2026-11-29 checkpoints, evidence/legacy-*-C-20261129.json); 0x00563354 __EH_prolog skipped (not expressible in C). Mummy event action 0x0044E230 is now clean; next: empire trade 0x0052DB10/EC50, resource settings 0x0055AD30, Source/** walkers and buildings.

Legacy porting approach (user request 2026-11-29): take the finished PascalCase bodies (Source/**, runtime/*Logical.c, runtime/Actor*.c native-address helpers) as the verified base, adapt them onto clean contexts, and check only the native details (tables, field offsets, check order) in tools/disasm.py instead of re-deriving from scratch.

External G2-G4 integration (2026-12-01): 55 external batches (E:/Downloads/pharaoh-clean-c-g2-g3-g4-all-batches-01-55.zip) merged in order; 421 functions mapped, 18 recorded as not expressible in C (evidence/external-g2-g4-batches-01-55-C-20261201.json). Their callback/adapter contexts still need host binding, and none of them has had native replay yet. Remaining work: the rest of G1 (docs/bulk/g1-0040-0045.csv), host binding, then native/C replay cohorts.

G1 completion (2026-12-01): all 153 functions of docs/bulk/g1-0040-0045.csv are mapped (function map 3370 entries; evidence/bulk-g1-*-C-20261201.json). 0x004183D0 reuses the existing campaign_continue.c translation. Like G2-G4, the new modules use operation callbacks that still need host binding, and none has had native replay. migration_workflow verify still reports only the 36 known stale batch hashes. Next: host binding of the G1-G4 contexts, then native/C replay cohorts.

Simulation host binding (2026-12-01): game/platform/windows_simulation.c drives 0x00451C50/0x00452370 on the loaded mission when LOSTTOMB_SIMULATION=1 (LOSTTOMB_SIMULATION_TICKS_PER_FRAME, LOSTTOMB_SIMULATION_LOG for diagnostics). Native globals resolve into save chunks via game/scenario/saved_scene_native.c (EXE table 0x005E09A0 + 0x004D1350). Bound: 37 of 46 tick steps (38 counting production, see below) and 34 of 37 day steps (including locust event 0x004E7700, sentiment update 0x004E8840 and monthly festival tick 0x004EA000; 0x004BE640 flood prediction is hosted with kingdom group, debt, trade, food, and tribute steps); the diagnostic run (250 ticks/frame) advances month 0 to 9 and exits cleanly. Still unbound (tick): debt bailout, dock water, vegetation, labor assign 0x00459670 (needs PharaohFerryMapContext), water lifts, walker generation, traders, monuments, and pyramids; lifecycle/fire/damage/ruins are hosted, but lifecycle skips monument removal while its tile context is unavailable; (day) invasions, events and the 4E81D0 update; callbacks gods, armies, ratings, building group. Newly bound (claude batch): water access 0x00455430 (lifecycle context + map leaf from the scene), desirability buildings 0x0046A0C0 and terrain 0x0046A140, labor demand 0x00459100 and building shares 0x004595A0 (PharaohCityLaborContext on the current player bank; 0x005D06EC categories copied from the 0x005D06DC property rows, 0x00705EB8 workers from building models, weights 0x005DA44C from evidence/city-labor-native-20261127.json). Fixed: 0x0078D808 is not in a saved chunk, so simulation create had returned NULL since the fire-direction binding; it is now a runtime global. Shared contexts now built: message channel game/platform/windows_city_messages.c (0x004E0CF0 publish, 0x004E1320 queue, 0x004E0F90 policy, 0x004E2970 warnings with font tag 635 = 0x00F56F8C, message dialog open; scene message records, MM layouts = media index + 0x20; bound from the mission runtime via pharaoh_windows_simulation_bind_messages; policy.requests (0x0044C1A0) is NULL until the event/request day steps are bound, so request messages must not be posted before then) and walker create 0x004B4800 (walkers 0xBCD5F8, walker grid 0xB350DC, ferry queues 0xEAAF68, group children 0x9784D8, formations 0xBCB9C8, traders 0x77AF00/0x77AEFC, created sequence 0xD056FC, highest walker 0xBCD5F0 rebuilt at bind; the 41 name counters 0xD05640.. are separate saved DWORDs: wrap walker-creating steps in names_load/names_store). Unemployment 0x00459350 bound on them (delay 0xE95144 = event counter 8). Industry production 0x00455900 bound: farm schedule 0x00488630 on runtime 0x00BCA350[10] with months 0x0056F5B8 (skipped when day != 0), farm growth 0x00488350 through the mission farm-tile renderer (pharaoh_windows_simulation_bind_farm_draw), floodplain/farm/permission/god-group/temple-upgrade owners. The mission runtime rebuilds render contexts after run_simulation, so the first frame skips production and the cumulative unbound mask keeps its bit set; it runs from the second frame. Money values 0x004684E0 (0x0045A140 with share tables 0x005DA498/0x005DA4F0, savings bank+0x4450, treasury bank+0x0C, counts 0x00705AF0 = scene counts.total), house culture decay 0x00454E20 and calculation 0x00454FA0 (PharaohServiceBuilding adapter over record bytes 0x6C..0x86; venue coverage 0x0078D5F0 = scene coverage) and entertainment 0x004550E0 (PharaohCultureBuilding view, PharaohCultureMetrics scattered over bank 0x4360..0x4520/0x24/0x44F4/0x492C) are bound. Criminals 0x00469B90 bound (text select 0x004CC110 on the host selection, road query 0x0047FE60 on the scene access map whose result cells stand for 0x00D3B4E4/E0; note the scene also models those cells as area_x/area_y for house water, two C owners for one native pair to reconcile; walker create wraps names_load/names_store). Tutorial completion 0x00417AE0 is bound (flags 0x007027B8, menu flags 0x006FDC88, rules from the program menu tables, menu counts on sidebar buttons 0x005C7388 stride 0x24 with stored counts 0x006FDC58, sidebar background borrowed from the host city UI via pharaoh_windows_city_ui_sidebar; steps using it wait until the city UI exists). Food 0x0045D5D0 is bound (rebuild for player 1, bank offsets 0x483C/0x296C/0x2970/0x2B18/0x2B1C/0x45AC..0x45B8, rate from the temple contexts at bank 0x4478/0x472C). Warehouse stock 0x0045AAA0 is bound (it only rebuilds player 1 storage totals; withdraw/export/undo members are left for the trade owners). House evolve 0x004528B0 is bound: the 20 evolve functions are translated (game/population/house_evolve.c, evidence/house-evolve-native-20261201.txt) and the host now builds building allocation 0x0046A400 (undo = scene undo, mode 0x00BC9694, repair queue 0x009783C0, water patterns 0x005CC9E0), house health, building tiles (sun-temple parts still NULL: no host owner), house merge (tables 0x005DA2C4/0x005DA2E4/0x005DA2F4, image groups = host sprite tags 0x00F55BB0), image refresh, economy and consumption. Runtime-only stand-ins to unify later: placement rotation 0x00BC9714 and ferry state/first ferry 0x00BCA310/0x00BC9800 (the construction UI and mission runtime own the native cells). Criminals now use house models + 0x2C (0x0070CDF8). Remaining tick-step blockers: no host builds PharaohMonumentTileContext, PharaohCityUndoLiveContext or PharaohFerryMapContext yet; water lifts 0x004555D0 need the flood-canal, construction-footprint and water-lift image contexts; dock water 0x00457A40 needs PharaohWaterRoutingContext; vegetation 0x004860D0 needs route 0x005190A0 and image 0x00486600 callbacks; traders 0x00444C20 need PharaohLuxuryGoodsContext; debt bailout 0x004460B0 needs the finance totals/tribute, event follow-up and invasion contexts; migration and overcrowding are now host-bound; native replay remains pending; lifecycle/house evolve/fire/burning ruins need the rest of PharaohLifecycleContext; walker generation needs PharaohWalkerGenerationLive; monuments need PharaohMonumentCompletionContext. Building desirability 0x004539E0 is bound (record size +0x03, grid offset +0x0C, desirability +0xBE, water +0xC0, elevation 0x00AB623C, footprints 0x005CC8C0 = scene surface footprints). Earlier: workshop stock 0x0045E6C0, housing capacity 0x00458440, service decay 0x0047E290, monthly taxes/wages/interest/salary, seven annual finance rollovers, yearly trade 0x004448E0, fire direction 0x00455530, yearly tax rollover 0x00459E50, yearly house-type totals 0x004E8630, house E4 update 0x004E8DB0, locust event 0x004E7700 (native random state, walker creation, flood-month lookup and sound stream), sentiment update 0x004E8840 (tax-model, census, housing mood and warning adapters), monthly festival tick 0x004EA000 (native tables and saved-counter adapters), event-counter decay 0x004E1850, active countdown 0x004EA740, population history 0x004E9700, tomb-material cleanup 0x00452200, formation morale 0x004B7960, road refresh 0x0047B570 and message sorting 0x004E1640. Most remaining steps need adapters: their owners use compact views (PharaohServiceBuilding, PharaohCultureBuilding, PharaohLifecycleBuilding) or nested contexts (PharaohLifecycleContext ~85 fields, PharaohWalkerGenerationLive 65, water routing buffers not built by the scene). Order of work: shared contexts first (lifecycle: 5 remaining steps; migration steps are host-bound; replay is pending; labor: 4), then remaining finance/day steps, then walkers. Native game-speed pacing and a native/C state comparison are still missing.

Global ABI cleanup (2026-12-01): native-global call sites now use semantic symbols resolved in saved_scene_native.c; map grids use typed views, and the clean game source has no direct numeric arguments to native(saved, address) resolvers. Remaining work: classify and replace raw field-offset arithmetic in runtime consumers; preserve exact native layout numbers only in the central ABI declarations.

Migration binding (2026-12-01): tick steps 0x00458540 and 0x00459070 are host-bound. Migration uses evidence-backed birth/death tables, the saved milestone bytes, warning/message contexts, housing allocation, map tiles, displaced-population census and walker creation; name counters are saved/restored around walker creation. Release build compiles; native replay remains pending.

## Gate owners pass (2026-12-02, session ui-gate-owners)

Result: `messages` is bound; `tutorial`, `selection`, `construction`, `drag` and
`finish` stay NULL, and `build_menu` (also in the gate) stays NULL. The
dispatcher is still not called. The gate list is in `windows_city_ui.c`
(`NOTE_GAP`, logged once).

Bound:
- `messages`: `pharaoh_windows_simulation_message_queue(simulation)` returns
  `&simulation->messages.queue` once `pharaoh_windows_simulation_bind_messages`
  succeeds. The mission runtime passes `r->simulation` into
  `pharaoh_windows_city_ui_ingame_dispatch`. Check with `LOSTTOMB_SIMULATION=1`:
  the gate line no longer lists messages.

Accessors added for the next owners (windows_simulation.h, NULL when no simulation):
- `pharaoh_windows_simulation_tutorial_completion`: `&s->tutorial`, non-NULL
  whenever the simulation exists.
- `pharaoh_windows_simulation_undo_commit`: `&s->undo_commit` when its routing
  is bound (the commit is set in `bind`).

Still blocked, with the owners found:
- `tutorial`: needs `PharaohTutorialMissionMessagesContext`. `completion` is
  available (accessor above). `allowed_legions` is 784D2A (three WORDs), with no
  saved-symbol entry yet. `retained_parameters` is the 15-word packet written by
  native 417B40 and read by 4E0CF0; its owner is still unidentified (do not default it).
- `selection` (`PharaohCitySelectionContext`): pool owners are unbound (walkers
  BCD5F8, grid B350DC, formations BCB9C8, selection BCB9C0, D05704/0C, D05700/08).
- `construction` (`PharaohConstructionInputContext`, native 405C20 reads BCA300,
  BCA304/308, BCA2D8, AB623C, BCA310, E38E60, 6059E8; writes 6059D0..E0, 605798,
  BC96CC, 6059E4): BCA2D8, AB623C, 605798 and BC96CC have no host owner.
  `pharaoh_mission_scene_construction` returns `PharaohConstructionLoadContext`,
  a different type, so it cannot be used for this member.
- `drag` (`PharaohCityConstructionDragContext`): needs the construction input,
  `selected_cell` BCA300, the map x/y, editor_active, `fallback_cell` BCA2E4, and a
  `PharaohConstructionPreviewContext` (no host owner).
- `finish` (`PharaohConstructionFinishContext`): needs the undo commit (accessor
  above), `PharaohEditorTerrainContext` (no owner), `selection_tile` BCA2C4,
  fallback BCA2E4 and orientation BCA2E0.
- `build_menu`: the gate also checks it; see the build panel notes above.

Verification: `build.ps1` exits 0 and is warning-free. The diagnostic run
(`LOSTTOMB_DIAGNOSTIC_WINDOW=1`) exits 0. With `LOSTTOMB_SIMULATION=1` it also
exits 0 and the gate lists tutorial, build_menu, selection, construction, drag, finish.

## Gate binding pass (2026-12-02, session gate-owners-remaining)

Result: none of tutorial, selection, construction, drag, finish or build_menu is
bound, so `pharaoh_city_ingame_dispatch` is still not called. This pass binds one
owner: `PHARAOH_SCENE_NATIVE_ALLOWED_LEGIONS` (native 784D2A, three WORDs) in
`saved_scene_native.c`, resolved by the existing chunk resolver (NULL when no saved
chunk holds the address). Build: `build.ps1` exits 0 and is warning-free. Diagnostic
run (`LOSTTOMB_DIAGNOSTIC_WINDOW=1`) exits 0; the gate line names tutorial,
messages, build_menu, selection, construction, drag, finish (messages is only bound
with `LOSTTOMB_SIMULATION=1`).

Member status (accessors from bcd4349a and 652fabd7 are already in place):
- tutorial: `completion` from `pharaoh_windows_simulation_tutorial_completion`.
  `allowed_legions` now resolves through the symbol above. `retained_parameters` is
  still unbound. Native 4E0CF0 (`procedure_pseudo_code` cache, FUN_004e0cf0) copies
  the caller's 15-word `short *` block into the message record (DAT_00e95238 + i*0x30).
  The caller (417B40) passes a stack block: it writes only slots 1, 0 and 8 and keeps
  the rest from its live frame. No global owner was found, so it stays NULL. Binding
  it needs the 417B40 caller frame modelled as host state (do not default it).
- selection: pool owners still unbound (walkers 0xBCD5F8, grid 0xB350DC, formations
  0xBCB9C8, selection BCB9C0, D05704/0C, D05700/08). Not attempted in this pass.
- construction: BCA2D8, AB623C, 605798 and BC96CC have no host owner
  (`pharaoh_mission_scene_construction` returns a different type). Not attempted.
- drag: needs construction input, a `PharaohConstructionPreviewContext` (no host
  owner) and `fallback_cell` BCA2E4. Blocked by construction.
- finish: needs `undo_commit` (accessor exists), `PharaohEditorTerrainContext`
  (no host owner), and selection_tile BCA2C4, fallback BCA2E4, orientation BCA2E0.
- build_menu: `providers.build` and the selection-context owners (requirements,
  terrain_rule, popup table 5CF63C, counters 7056F0/E8/E4, selection tick/variation)
  are still missing. See the build panel notes above.

Next step: resolve the stack-frame packet for 417B40 (tutorial), then the
construction owners (BCA2D8 grid base, AB623C byte grid, 605798, BC96CC) which
unblock both construction and drag.

## NULL-safe dispatch (2026-12-02, gate removed)

The gate in `pharaoh_windows_city_ui_ingame_dispatch` no longer blocks the call.
`pharaoh_city_ingame_dispatch` now runs for windows 1, 3 and 6 and skips unowned
members:
- `build_menu` (window 6 panel) is skipped when NULL.
- `tutorial` mission-message update is skipped when NULL.
- `messages` (top-bar help action) is skipped when NULL; the click is still consumed.
- `selection`, `construction`, `drag` or `finish` NULL: the map input path is skipped
  and returns `PHARAOH_CITY_INPUT_UNBOUND_SKIPPED`, so the host runs the legacy path.
  Menu bar, sidebar, minimap and tooltip input still run through the dispatcher.

Still unbound (logged once as "skipped unowned members"): tutorial, messages,
build_menu, selection, construction, drag, finish. Owner blockers are listed in the
six-owner and gate binding sections above.

Verification: build.ps1 exits 0 with no warnings. The diagnostic run exits 0 and logs
the dispatcher call. A scripted click (`LOSTTOMB_DIAGNOSTIC_MOUSE=20,40,8,1;25,40,8,0`)
logs "city ingame dispatch received a click (disposition 6)". Disposition 6 means the
map path was skipped, so the click did not hit a top-menu header. Header coordinate
(40,8) was a guess, and the top-menu response is not verified yet.

## Top-menu and build-button probe (2026-12-02)

Diagnostic fix: `pharaoh_windows_game_input_update` now clears
`cursor_sample_enabled` on scripted frames. `pharaoh_mouse_update` otherwise replaces
the scripted sample with the real cursor (the probe showed logical 801,1296).

Results (`LOSTTOMB_DIAGNOSTIC_MOUSE=20,25,10,1;25,25,10,0`, logical coordinates):
- The File header is at left 10, right 44, top 6 (height 12), read from the live
  `game_menu` records. The static EXE values stay at right 0 until the first draw
  (`pharaoh_city_menu_bar_draw` writes left/right).
- The click after dispatch shows window 3 (dropdown), menu_focus 1 (File), flag 1
  and disposition 0 (HANDLED). The File menu opens. `selected_menu` stays 0 until a row
  is chosen.
- Sidebar build button 0 (expanded_x 838 + x 9, y 30 + 251, 34x48), clicked at
  (864,305): the button reports pressed 2, activation 20, ui_redraw 1, so the image
  button responds. The build popup did not open. The category click needs
  `build_menu`/`selection`, which are still unbound.

Probe logs (one-time, first press): "menu probe before/after dispatch", "menu header i",
"build button i", "menu probe mouse scale". Still unbound: selection, construction,
drag, finish, build_menu, tutorial, messages.

## Dropdown and build popup (2026-12-02, continued)

Routing: `windows_startup_dispatch.c` ran the city frame only for windows 1, 2 and 9,
so the dispatcher's window 3 (dropdown) and window 6 (build panel) branches never
received input. Windows 3 and 6 now run the same frame.

Dropdown rows (File, scripted clicks with hover first, logical coordinates):
- Hovering (20,42) sets `hovered 1`. The first row has a NULL invoke, so it only closes.
- Hovering (20,142) sets `hovered 6`. The sixth row is native 402B90 (request escape).
  The log shows "menu action posts a window message". The game then does not exit:
  a diagnostic run with that click did not finish after 6 minutes, and it was stopped.
  Escape needs a follow-up before it is used in a diagnostic run.

Build popup: sidebar build button 0 is bound to native 403D70, which the C owner
`pharaoh_city_sidebar_build_click` implements. It needs `providers.build`, which
the host does not set, and its `construction` input, `requirements`, `terrain_rule`,
`selection` tick/variation and popup geometry (5CF63C) are unbound. The popup
background also has `.popup=NULL` (`windows_city_ui.c`, sidebar slide). So the
popup does not open; the button only shows pressed/activation feedback.

Diagnostic changes: `LOSTTOMB_DIAGNOSTIC_CAPTURE_DELAY` sets the frames before the
capture (default 30), so scripted events after frame ~30 run. The probe logs the first
three presses.

## Build popup opens (2026-12-02, adapter)

`providers.build` is now bound in `pharaoh_windows_city_ui_begin_frame`: a
`PharaohCityBuildSelectionContext` (menu = scene build menu, button parameter = host
D3B198, popup count/y/width in host fields 7056F0/E8/E4, popup geometry table from
Pharaoh.exe 0x005CF63C, entries 0..24) with a `PharaohConstructionInputContext` that
carries only the window and redraw owners. The native 403D70 owner
(`pharaoh_city_sidebar_build_click`) runs for every category.

Owner changes (`city_ingame_dispatch.c`): categories 1, 2 and 3 call `set_type` only when
`requirements` is bound (it is not yet, so those categories select nothing); the popup
geometry is skipped for counts of 25 or more.

Result after a click on sidebar build button 0 at (864,305): window 1 -> 6, popup count 1,
y 322, width 9. The popup is logically open, but it is not drawn: the sidebar background
still passes `.popup=NULL`, and the popup list input needs `build_menu` (NULL).
Still unbound: construction state for categories 1-3, `requirements`, `terrain_rule`,
`selection` tick/variation, the popup draw owner.

## Build popup draw, NULL-safe (2026-12-02)

`pharaoh_city_build_popup_draw_foreground` (`game/ui/city_pending_actions.c`) skips
rows whose members are NULL: the font (normal = tag 635 = `chrome.fonts[1]`, focused =
tag 636 = `fonts[2]`), climate (784CB0, category 37 rows), goal ids (784DE0, category
28), supply and monuments (category 36), building models and money postfix (cost
text). `pharaoh_city_label_draw_animated_ui` skips the label strip while
`labels` is NULL. The host (`windows_city_ui.c`) fills the context and calls the
foreground for window 6 in `draw_foreground`; one diagnostic line lists the unbound
members.

Result: the popup logic runs (window 6, count 1) and the standard run exits 0. The
snapshot after a build click shows no popup: no label strip (labels NULL) and no row
text. The capture still shows the map where the popup should be, so either the text
rows or the draw pass were not reached. Not yet verified which. Still unbound: the
label renderer (the briefing renderer shows the pattern: panel group 284 and a
draw_image callback), climate, goal ids, building models, money postfix, and the
dropdown rows of File and Overseers.

## Build popup inputs (2026-12-02, late)

Bound now: building models (`h->building_models`), climate (saved symbol
`PHARAOH_SCENE_NATIVE_SAVED_DIFFICULTY` at 0x00784CB0, read as DWORD), goal ids (new
symbol `PHARAOH_SCENE_NATIVE_GOAL_DEFINITIONS` at 0x00784DE0, three int16, NULL when no
saved chunk holds it). Fonts 635/636 from `chrome.fonts` (font_count 8).
`pharaoh_city_build_popup_draw_foreground` returns the number of rows drawn; the host logs
"build popup foreground drew N rows" (N = 1 after a build click).

Still open:
- Money postfix string: no owner found in the host or the scene. Native address not
  located; the cost text is skipped (the number needs the postfix).
- Labels: `PharaohLabelRenderer` is not bound (the briefing renderer in
  `windows_startup_host.c` shows the pattern: panel group 284 and a draw_image callback).
- Visibility: the row text is drawn (one row), but the PNG crop of the popup area
  (x 620-900, y 290-470 of the 1024x768 capture) shows only the map and sidebar. The
  text is either written to a surface that the next draw covers, or lands outside the
  crop. Next check: log the text draw coordinates and the number of pixels written,
  then the frame that is captured.
- Category selection by clicking a popup row needs the row rectangles and build_menu
  input (not yet located).

## Build popup skip reasons (2026-12-02, diagnosis)

The owner records skip reasons in `PharaohCityBuildPopupDrawContext.skip_reasons`
(`PHARAOH_POPUP_SKIP_*` bits). The host logs each new reason once. A build click logs:
"build popup foreground drew 1 rows" and "build popup skipped: money postfix label
renderer". So the category-0 row is drawn (text, font 635) and the strip and cost are
skipped.

Visibility: the PNG (`popup_full_half.png`, half-size capture after the click) shows the
top menu, sidebar and map, but no popup strip and no row text at x 668, y 435. Draw order
is not the cause: in window 6 the foreground runs after the view render
(`windows_mission_runtime.c:1046`), and the sidebar buttons from the same pass are visible.
Next check: the text state for the row (origin_x/origin_y = `topbar.origin_*`, the image
clip rectangle, and the centred text width) and the pixel writes of
`pharaoh_ui_text_draw_centered_language`. Without the label renderer the strip cannot be
drawn: bind it as the briefing renderer does (panel group 284, `draw_image`).
The background and title are not drawn by hand: they are native label art, so they
need the label renderer, not a placeholder.

## Block 1 status (2026-12-02, sequential run)

Done: the popup label strip renders (shared native label setup), the row text is
visible (the building name, drawn left of the strip), and clicking the popup row
selects the item (`build popup selected item 1`, from the EXE rectangle table at
0x005C28A8, 30 rows of 28 bytes). `build_menu` is bound to the dispatcher. The popup
item `set_type` call is skipped while `requirements` is NULL (construction owners).

Still open in block 1: the money postfix (no owner found, the advisor suffix pointer is
written at runtime), the row text x position (drawn about 20 px left of the strip; the
native formula `width - label_width - 89` needs `label_width` checked against the layout
file), and category selection through the popup (the click only selects an item).

## File restart (2026-12-02)

File row 1 (4023A0) is bound: `pharaoh_menu_restart` runs through `invoke_restart`.
`show_main_menu_window` is the dispatch hook (`host->open_main_menu`, set in
`pharaoh_windows_startup_dispatch_bind` to `open_selected_player_menu`), and the
click moves the window from 3 (dropdown) to 48 (0x30, main menu).

Still NULL (skipped by `pharaoh_menu_restart`): `reset_mission_records` (004D3C40;
the C translation `pharaoh_mission_records_reset` needs the mission records state of
the saved scene, not yet owned by the host), `call_516bb0`/`call_516990` (entry mode 1,
no C owner found), `entry_mode` stays 0 (the native global has no host owner yet).

## Menu rows still without an owner (2026-12-02)

The dropdown logs each header's NULL rows once ("menu header N rows without an owner").
- File 2-5 (418510 campaign continue, 402450 load, 402540 save, 402630 delete): these
  need the host layer outside a mission. `PharaohCampaignContinueState` reads the
  player's difficulty and city state word, the previous overlay, and the focus words
  from the running mission scene; the load/save/delete rows need the save-file
  selector state. Left NULL.
- Help 1 and 4 (4033F0 help, 403400 about): need `show_help` (native 4C5BF0), no C owner
  found. Left NULL.
- Overseers 1-13 (40A0E0 advisor and the rest): `pharaoh_advisors_show_checked` needs the
  mission's advisor pools, gift banks (EA623C), tutorial overrides and close-dialog
  contexts. Left NULL.

## File 2-4 owners (2026-12-02, from the city window)

The dropdown opens over the city (window 1), so the saved scene exists: the city UI gets
`scene->scene` (PharaohMissionScene) in `begin_frame`, and the mission runtime holds it.
Found C owners:
- File 2 (418510): `pharaoh_mission_replay(PharaohMissionReplayState *,
  PharaohMissionReplayOperations *)` (campaign_continue.h, "typed translation of 0x00418510").
  Its state needs the replay/campaign fields; not yet built from the scene.
- File 3-5 (402450 load, 402540 save, 402630 delete): `pharaoh_load_save_enter_load/save/
  delete(PharaohLoadSaveActionsState *)` (load_save_actions.c). They set the file dialog
  (screen 13), clear the load latch (6059E8, shared with the construction tool word: bind
  only with a host-owned word, documented), and need the file selector
  (`PharaohFileSelectorState`: family directory, player name, file count, selected file),
  the 64-byte load name buffer, and the default save name (E370BC).
The selector, the name buffers and the default save name have no host owner yet.

## File 2 (418510) blocker in code (2026-12-02)

`pharaoh_mission_replay` (scenario/campaign_continue.c) reloads the game from disk:
with replay available it loads `<player save>\autosave_replay.sav` (`load_saved_game`),
otherwise it loads a custom map (`load_custom_map`). Both replace the running mission,
and the host has no owner for either operation outside the mission runtime. The state
fields are also unowned: `pending_load`, `briefing_flag`, `game_is_replay`, `selection_byte`
(`selection_flag` could map to `menu_selection_flag_605a3c`, but its native address is
not verified). Left NULL with a log; File 2 needs a load-game owner in the host first.

## Construction placement status (2026-12-02)

Checked against the native pseudocode (`evidence/ghidra-typed-pseudocode-20261116-after-java-types.c`), not by probing:
- Begin 00405C20 gate: BCA300 != 0 and E38E60 == 0. Tile = BCA2D8 + y*228 + x. BCA2D8 is grid_start (existing C headers), so the old "BCA2D8 has no owner" note is stale. The writes match `pharaoh_construction_begin`. Native calls: 484F60 (= `pharaoh_construction_backup_map`), and 51B680/51C790 for tools 5, 6, 7, 8, 0xa8, 0xa9. The C call set matches.
- Finish 00405E90 calls: 5178B0 (= `pharaoh_map_routing_initialize_water`) when 605A3C == 1; 4795E0 (= `pharaoh_editor_elevation_smooth_all`) for tools 0x7b, 0x7c, 0x81; 47D350 (= `pharaoh_native_return_zero_0047d350`) when tool > 0; 4728A0 (= `pharaoh_construction_commit`). The C call set matches.
- Fixed: `game/ui/construction_finish.c` passed (start, end) to commit. Native passes (E0, D8, DC, D4) = (end_x, end_y, start_x, start_y), the same order as the drag preview. Single-cell clicks are unchanged; drags with a non-square rectangle now match native.
- Ghidra's name `Event54SuppressFlood` is 605A3C, the editor flag (see evidence/audit-rewrites-20261124-20261126.json).

Still open (no host owner):
- E38E60 (pause flag, read by the begin gate and city_mission_status): no native writer found in the evidence. `windows_city_construction.c` uses a zero `game_paused`, which is equivalent only while the flag stays 0.
- 605A3C (editor flag): the construction input's `editor_active` is a zero local. The city UI's `editor_flag` is the real owner and should be passed in.
- `routes` is NULL. The road tools (5, 6, 7, 8, 0xa8, 0xa9) pass native constant 1 as the first argument to 51B680/51C790, but C's signature takes `routes`. The dispatch gate blocks those tools, so this is latent.
- Tool selection: `providers.build` (build menu) is unbound, so the tool stays 0 and no click places a building. Only housing (10) is bound.
- Housing with the tool forced to 10 (temporary experiment, reverted): commit runs, but placed = 0. Probed cells have terrain flags 0x4, 0x40000 or 0x4000000, which `housing_cell_allowed` rejects through mask 0xeefed77f. Unverified whether the map terrain grid is correct; check the native housing buildability test before changing it.
