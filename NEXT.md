# Next work queue (read this instead of PROGRESS.md)

## City view native layout (2026-12-05, Unicorn batch 14)

18 batch-14 functions are skipped because `PharaohCityViewContext` is a C view.
Native layout found in the pinned EXE:

- Projection header 0x0070E40C: map width, height, origin x, origin y,
  orientation, then min x/y 0x0070E420/24 (reset to 456/230) and max x/y
  0x0070E428/2C. The cells start at 0x0070E494 (457 x 231). The C order matches
  the header; the C struct lacks the 0x64-byte gap 0x0070E430-0x0070E493.
- That gap is the viewport geometry written by 0x004303A0: screen_bottom 430,
  screen_y 434, screen_right 438, screen_x 43C, tile double/and-half/height/half
  height 440-44C, the same four for the width 450-45C, height_tiles 460,
  width_tiles 464, maximum_camera_x 468, map_height 46C, map_width 470, then
  map_height/2-style centre 474/478, unknown 47C-484, current cell 488 and copies
  of screen_y/screen_x at 48C/490.
- The camera that 0x004DE080 clamps is 0x00BCA2BC (x) / 0x00BCA2C0 (y), not
  0x0070E474/78, which the C `camera_x/y` currently merges.
- Visible bounds written by 0x004DDF90: min x 0x00E94DD0, max x 0x00E94DCC,
  min y 0x00E94DC8, max y 0x00E94DC4. 0x004DE080 also reads 0x006FDC50 and the
  editor flag 0x00605A3C and sets the redraw byte 0x00E38DCA.
- The C writes `state->redraw_requested` (city_view.c, kingdom_access.c), which
  nothing reads: the native redraw byte 0x00E38DCA is not set there.

Next: give `PharaohCityViewState` the 0x0070E430 layout, move the camera and
visible bounds to their own globals, and point the context's redraw flag at
0x00E38DCA; then bind the context and rerun the skipped functions.

## Camera scroll direction against reference (2026-12-06, Unicorn batch 18)

pharaoh_camera_scroll_direction (0x004CF660) now matches the native in 60 of
60 Unicorn cases. It reads cursor 0x00E38DC4/C0, screen 0x00E38DB8/B4, the
request flag 0x00E38DCC and the edge flags 0x00E92E30 (west), 0x00E92E2C
(east), 0x00E92E38 (north), 0x00E92E34 (south). The tick gate is 0x004DDD60
(last ready tick 0x00E94DB4, scroll speed 0x00E38E70).

The side-to-direction mapping matches `direction_from_sides` in
reference/reference (now reference), `src/input/scroll.cpp`, read only:
- the corners: west+north 7, west+south 5, east+north 1, east+south 3
- single sides: west 6, east 2, north 0, south 4
- no side: 8
West wins over east when both are set, in both.

## Popup window 0x3F on the advisor pages (2026-12-06)

0x004264D0 opens window 0x3F. It keeps the return window (70570C), the popup
origin 80 pixels inside the 640x480 area (E38DA8/E38DA4 + 0x50, 705718/705714),
the text id (705710), the button count (705708) and the callback (705704).
The fields of PharaohPopupWindowState once called mouse_x/mouse_y are this
origin and are now named origin_x/origin_y.

Hosted in windows_advisors.c (advisor_popup_open, popup_frame):
- Background 0x00425570 is drawn over the frozen page on a redraw. The
  foreground 0x00425640 and input 0x00426530 run every frame.
- The draw owners come from pharaoh_windows_city_ui_bind_popup_message:
  panel 0x00536820, catalog text 0x004CCB30/0x004CCFD0, width 0x004CC6C0 and
  the image buttons 0x00425730.
- Image buttons 0x005C8168: accept 0x00426590 (PopUpValidationConfirm) at
  256,100 and cancel 0x004265B0 (PopUpValidationCancel) at 192,100, trailing
  trigger 4. Both set D3B439, call the callback and return to 70570C. New
  Era names them after PopUpValidation.Confirm/Cancel.
- The festival opener 0x0040AA50 now opens popups 0x58 (no festival square)
  and 0x60 (debt) with the callback 0x0051F780.

Verified with the diagnostic mouse (mission 1, LOSTTOMB_DIAGNOSTIC_ADVISORS=1,
Overseers row 10 at 200,216, "Hold new festival" at 344,502): window 7 -> 63.
The capture shows "Festival: No Festival Square." with "Right-click to
continue". A right click returns 63 -> 7.

## Batch 21 against reference (2026-12-06, Unicorn batch 21)

Road under a canal (0x0051C390) and the canal-with-road image (0x0051C460):
- The native accepts only canal images 0, 1, 48 and 49 (the second set of 48
  is the flooded one). Then it checks the two neighbours across the canal for
  road (terrain bit 0x40). The view orientation (0x00BCA2E0, 2 or 6) swaps
  which axis is tested.
- reference grid/road_canal.cpp keeps the image test but has the neighbour test
  commented out, written against the routing distance grid. Our C follows the
  native: neighbour terrain at 0x00AF598C -/+228 and -/+1.
- For the image, the native folds the flooded set onto the dry one (index - 48).
  It answers 15 or 42 and 16 or 43, choosing by 0x0047B8E0 (floodplain test on
  terrain bit 0x10000 and height 0x00AC2D4C). Otherwise it answers 36, 16 or 1.
  reference keeps the Caesar III aqueduct table (8, 9, 23, 24 and "unchanged"
  ids) and has no floodplain choice.
- Both functions are now bound to the native globals and are equal in Unicorn.

Storage orders rows (0x00502780): the native shows 10, 15, 21 or 24 resource
rows by the display mode 0x00E38E68. reference window/building/distribution.cpp
has 20 fixed row buttons and a scrollbar. Our C keeps the native counts. Equal in
Unicorn after binding the display mode.

Harness additions:
- spec "native_pad": leading native stack slots the function never reads and
  the C omits. Used by 0x00540570 (node and minimum in slots 2 and 3) and
  0x005675E8 (it reads only the high DWORD of the double).
- spec "eax_arg": the first argument arrives in EAX (0x0056758C).
- 64-bit scalars take two stack slots; variadic functions are skipped.

Not translation errors (see tools/unicorn_diff/triage.json):
- The CRT case and class functions read a stack buffer that the stubbed
  GetStringTypeA/LCMapStringA paths would fill.
- The printf output helpers 0x0056533C/0x0056536D receive the FILE in slot 3;
  the C wraps it in PharaohCrtCharacterOutput.
- 0x005630E0 calls _exit 0x0056470F through _aexit_rtn (0x00604968), which
  is a data pointer, not an import; the binding comment now names 0x0056470F.
  0x005686F4 now calls _exit 0x005646FE like the native; the stub of that
  noreturn callee returns, so the native runs on into the next function.
- The royal tomb terrain test 0x00547DE0 reads the special part at +0x50 of
  the native C++ placement object; the C object layout is a model.
- 0x0056172C cannot link yet: the PharaohCrtEhHost family has no owner for
  0x00563844. 0x0052D630 hangs in Unicorn and is left out of the runs.
- The UI panels 0x005305E0, 0x00530780, 0x00534320, 0x00537940, 0x0055A060
  and 0x0055BB90 fault on the C side only: their contexts are not bound yet.

## Batch 20 against reference (2026-12-06, Unicorn batch 20)

Fix found by Unicorn: pharaoh_laborer_pyramid_set_layout_target (0x004F3000)
indexed the first-part tables one DWORD per size. The native tables hold one
layout row per size: 0x80 bytes for the mastaba (0x005F5498, style 5) and
0x3C0 bytes for the pyramid (0x005F3878). Fixed. The function now matches
the native in 55 of 55 cases.

Now bound to native globals:
- The pyramid pair and segment tables 0x005F5F38, 0x005F5D58 and 0x005F5CA8,
  and the frontier parts 0x00EAAC44 with their count 0x00EAAF58.
- The pyramid style 0x005E4EF4.
- The walker portrait images 0x00F55C7C, 0x00F55C84, 0x00F55C8C and
  0x00F571EC, the climate 0x00784CB0, and the prey table 0x005E4C20.
- The map origin 0x0070E414/18 and the orientation 0x00BCA2E0.

Compared with reference/reference (now reference), read only:
- VictoryUpdateWinHouseCount (0x004F6AD0) caches the house count for the win
  level (0x00784C38) in 0x00EADB28 when the advisors open. reference
  computes it on demand in `victory_state_t::is_housing_condition_met`
  (`src/city/victory.cpp`) and has no cached copy.
- pharaoh_city_view_tile_from_screen (0x004F0AB0) inverts the isometric
  projection with fixed constants per orientation: centre 230, and
  455 - 2 * origin for the turned views. reference's `screen_to_tile`
  (`src/graphics/view/lookup.cpp`) reads a precomputed table
  (SCREENTILE_TO_MAPPOINT_LOOKUP) and has no inverse formula.

### Batch 20, second pass: more contexts bound

- The pyramid worker and selection contexts are now annotated with their
  native tables. This covers the summary layers and totals (0x0056F7D8 to
  0x0056F82C, 0x005F5C40 to 0x005F5C9C) and the work descriptors (0x005F3878,
  48 per size). It also covers the image layouts (0x005E4EF8, 0x005E6578),
  the bent half-layer bytes (0x005E68D8) and the pair tables.
- The frontier sort reads its layouts from 0x005F4B38 and 0x005F5498. Its
  origin is stored at 0x00EAAC40/3C, and it calls the CRT qsort (0x00562069)
  with comparator 0x004F24B0.
- The ring actor search reads the tile flags 0x00AF598C, the actors
  0x00B350DC and the search tile 0x00BC9768.
- Harness: a stubbed C callee that returns a {status, value} pair now gets
  status 0 in EAX and the stub value in EDX, as cl.exe returns 8-byte
  structs. A spec "fields" value "=EXPR" binds a C expression, such as a
  normalized C table.
- As a result, nine pyramid worker functions and three walker destination
  searches now match the native.

Crocodile movement against reference (`src/figuretype/animal_crocodile.cpp`,
read only). pharaoh_walker_water_destination_live (0x004EC4A0) sets the next
step for each action:
- Action 18 (eating) waits 250 + rnd % 100 ticks.
- Action 19 (idle) tries the eight neighbours from a random direction. It
  takes the first water tile (flag 4) without flag 0x80000. If there is none,
  it searches rings up to 5.
- Action 26 waits 20 ticks.
- Any other action delegates to 0x004EC990 and waits 200 ticks.

reference uses the same action numbers, but `random_around_point` replaces
the neighbour scan and the ring search, and the waits differ: 30 + rnd % 20
before an attack, and no fixed 250-tick eating wait.

## Batch 19 against reference (2026-12-06, Unicorn batch 19)

Compared with reference/reference (now reference), read only:
- WalkerTypeIsHerdAnimal (0x004EA9A0) accepts walker types 68..70. This
  matches `figure::is_herd` in `src/figure/figure.cpp`: FIGURE_BIRDS (68) to
  FIGURE_ANTELOPE (70).
- WalkerTypeIsBoat (0x004EADA0) is a fixed type list: 25, 77, 78, 92, 93,
  100 and 101. reference's `figure::is_boat` instead tests the movement type
  (water or deep water), so it is not a type table there.
- LevelMapGetHouseCountForLevel (0x004EA280) counts houses at or above the
  level. reference's `victory_state_t::houses_of_required_level`
  (`src/city/victory.cpp`) checks `is_valid` instead of population > 0, and
  it has no counterpart of the native off-by-one at id 4000 (see triage).
- FinanceProcessConstruction (0x004E9680) subtracts the cost from the
  treasury (player record +0x0C) and adds it to this year's construction
  expense (+0x2C8C). It does this only for an active player (+0x02 == 1)
  outside the editor (0x00605A3C). reference's `efinance_request_construction`
  (`src/city/city_finance.cpp`) does the same two updates without either gate.
  reference does it inline in `MapGameplay` (`ChangeTreasury(-cost)`, then
  `ThisYearTreasuryData.Construction += cost`).
- The "no troops to defend against an impending attack" construction warning
  (0x004E2E20) has no counterpart in reference's construction code.

Native layouts adopted this batch:
- The obelisk work spot tables are 0x00586B08 (small, 10 spots) and
  0x0058FE48 (large, 18 spots), 0x10 bytes per spot: walker type at +4 and
  the spot pointer at +8.
- pharaoh_lighthouse_work_tile reads x/y from the 0x108-byte building record.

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

## Tools (run from the repository root, outputs in ignored `build/coverage/`)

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

Reference-derived bodies (file header names MIT/ReferenceLicense, reference,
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

## Host binding inventory (2026-12-02)

CSV: `evidence/host-binding-inventory-20261202.csv` (native_address, clean_name, source_file, context_type, field, status, host_file). One row per function and field; status is per type and field.

- 3396 map entries: 1779 take a context pointer (type named `*Context`, or a struct parameter named c/ctx/context); 26 entries had no parsable prototype (composite names and macro-generated tomb ticks) and are excluded.
- Rows: 32934: bound 11633, null 82, unknown 21219. Distinct type+field pairs: bound 1948, null 15, unknown 6465 in 700 types.
- bound: assigned a non-NULL value in `game/platform`, in a scene file (`*scene*.c`) or in a binder function that platform code calls. null: assigned NULL there, or the header documents NULL/optional (host_file empty). unknown: no such assignment found.
- Limits: static scan of one instance per type, so bound means some host instance assigns the field, not all. Whole-struct copies, out-arguments and aliases are not followed, so unknown means "check", not "missing". Struct members come from headers (graph nodes carry only 24 structs).

Top 15 context types by unknown fields (functions; bound/null/unknown):

- `PharaohInputDispatchPartial` (1; 0/0/162)
- `PharaohForegroundDispatchLive` (1; 0/0/70)
- `PharaohWalkerGenerationLive` (1; 0/0/66)
- `PharaohCityBuildingGhostContext` (1; 9/0/62)
- `PharaohMessageDialogDrawLive` (1; 0/0/58)
- `PharaohMapSelectionDrawContext` (1; 0/0/56)
- `PharaohNavalContext` (15; 0/0/54)
- `PharaohEmpireMapLive` (1; 0/0/53)
- `PharaohGameFrameLive` (1; 0/0/49)
- `PharaohGodEffectContext` (22; 13/0/49)
- `PharaohMessageWindowLive` (1; 0/0/49)
- `PharaohTooltipHoverLive` (1; 0/0/49)
- `PharaohPanelExtensions` (8; 0/0/46)
- `PharaohEventActionContext` (24; 0/0/45)
- `PharaohDialogControlsLive` (2; 0/0/44)

Native wiring against graphify (REA live call graph of the pinned exe from WinMain 5405B0, then the saved typed Ghidra pseudocode for functions it does not reach; the Ghidra MCP project was locked):
- Native source: REA 1684, saved Ghidra 1485, none 227 functions (not checked). Graph built at f4ccaa91; 62 mapped names have no graph node.
- 8548 native edges between mapped functions: 3506 not in the graph even through helpers. For 218 of those the callee name does occur in the C source file (graphify gap, or only another function there calls it), for 3288 it does not (callback, inlined, or a missing link; check each).
- 1012 mapped functions are reachable from `game/platform` through graph call edges; callbacks stored in function pointers are not edges, so this is a lower bound.

Counts per type as bound/null/unknown. Types with at least one bound or null field:

CityBuildingGhostContext 9/0/62; GodEffectContext 13/0/49; ConstructionLoadContext 8/0/30; ConstructionCommitContext 36/0/28; InfoPreviewContext 1/0/19; UnitCommandUiContext 3/0/19; CityUndoLiveContext 5/0/15; CityPendingMessageContext 6/0/14; FloodCanalContext 7/0/14; VenueTileContext 1/0/14; GraphicsPrimitives 10/0/13; MapSurfaceContext 62/0/12; MausoleumImageContext 0/2/12; BuildingInfoActionsLiveContext 8/0/11; MonumentImageContext 0/2/10; NativeLegionOrderContext 2/0/10; PyramidPreviewContext 6/0/10; CitySidebarActionContext 6/0/9; ConstructionSupportContext 3/0/9; NativeMapLeafContext 8/0/9; InfoWalkerContentContext 2/0/8; ChunkIoContext 7/0/7; IndustryQueryContext 3/0/7; ScenarioStartMissionContext 25/1/7; RoadNetworkContext 8/0/6; ConstructionBasicWarnings 8/0/5; FloodBuildContext 2/0/5; WindowsDebugFrameContext 2/0/5; ConstructionConnectionContext 10/0/4; WarehouseTradeContext 6/0/4; BuildingInfoLiveContext 42/0/3; RotatedBuildingContext 7/0/3; SceneRouting 19/0/3; CityRenderContext 10/0/2; ConstructionPreviewContext 4/0/2; EditorTerrainContext 4/0/2; InfoServicesLiveContext 6/0/2; MinimapBuilding 12/2/2; RoadAccessContext 8/0/2; SavedGameReadContext 22/0/2; SpritePixelLoadContext 3/0/2; StorageInfoDrawContext 14/0/2; TimedWindowTransitionContext 6/0/2; BaseMonumentProgress 2/0/1; BuildingInfoLiveInitContext 21/0/1; CityBuildSelectionContext 31/0/1; CityDebugGridDrawContext 9/0/1; CityViewContext 7/0/1; ComplexProgressContext 6/0/1; DayTickContext 15/0/1; FileReadContext 1/0/1; ImageDrawContext 19/0/1; InfoIndustryLiveContext 9/0/1; LifecycleContext 95/2/1; SavedGameUpgradeBindings 24/0/1; SceneCounts 8/0/1; SceneMonumentAssets 7/0/1; SettingsLoadContext 6/0/1; TextLoadContext 2/0/1; TradeModelLoadContext 2/0/1; AbuSimbelDrawContext 7/0/0; BitmapTextCatalogCenteredNativeContext 4/0/0; BitmapTextCatalogWrappedNativeContext 3/0/0; BitmapTextCenteredNativeContext 4/0/0; BitmapWrappedNativeContext 6/0/0; BriefingHintContext 8/0/0; BuildMenuContext 17/0/0; BuildingAccessContext 13/0/0; BuildingAllocationContext 18/0/0; BuildingAnimationContext 3/0/0; BuildingAnimationOffsetContext 13/0/0; BuildingKingdomBindings 4/0/0; BuildingModelLoadContext 5/0/0; BuildingSoundFileContext 2/0/0; BuildingStockDrawContext 4/0/0; ButtonBorderContext 4/0/0; CameraScrollContext 3/0/0; CameraScrollInput 12/0/0; CampaignBriefingContext 5/0/0; CampaignMissionLoadContext 4/0/0; CampaignStartContext 6/0/0; CityBuildMenuInputContext 11/0/0; CityBuildPopupDrawContext 23/0/0; CityChromeDrawContext 17/0/0; CityFoodContext 17/0/0; CityFoodUpdateContext 5/0/0; CityGroundContext 33/0/0; CityLaborContext 13/0/0; CityMapInputContext 10/0/0; CityMessagePolicyContext 3/1/0; CityMessagePublishContext 14/0/0; CityMessageQueueContext 22/0/0; CityObjectLayerContext 7/0/0; CityPendingBackgroundContext 7/1/0; CityRotateInputContext 6/0/0; CitySelectionContext 17/0/0; CitySidebarSlideContext 18/0/0; CitySoundInitializeContext 4/0/0; CityTaxContext 17/0/0; CityTopContext 7/0/0; CityTopbar 30/0/0; CityWarningContext 12/0/0; ConstructionAlertContext 3/0/0; ConstructionFinishContext 6/0/0; ConstructionInputContext 21/1/0; ConstructionUndoContext 13/0/0; CriminalContext 16/0/0; DebtPenaltyContext 7/0/0; DesirabilityRebuildContext 7/0/0; DesirabilityRingContext 7/0/0; DigitalSoundDeviceContext 2/0/0; DisplacedPopulationContext 5/0/0; EmpireImagesContext 7/0/0; EmpireSupplyContext 5/0/0; EventReasonPhraseContext 5/0/0; ExportKeepContext 10/0/0; FarmGrowthContext 4/0/0; FarmTileDrawContext 23/0/0; FerryContext 4/1/0; FigureModelLoadContext 5/0/0; FileDirectoryResetContext 5/0/0; FileExistsMediaFallbackContext 3/0/0; FileMediaRootContext 3/0/0; FileReadPartContext 7/0/0; FileSizeContext 2/0/0; FloodListsContext 3/0/0; FoodRateContext 2/0/0; FoodSupplyQueryContext 13/0/0; GameDataLoadContext 4/0/0; GranaryDrawContext 8/0/0; GranarySupplyContext 6/0/0; GraphicsFrameRestoreContext 5/0/0; HouseConsumptionContext 3/0/0; HouseEconomyContext 7/0/0; HouseFoodContext 8/0/0; HouseHealthContext 7/0/0; HouseImageRefreshContext 5/0/0; HouseMergeContext 22/0/0; HousingConstructionContext 7/0/0; HousingWarningContext 6/0/0; IndustryProductionContext 5/0/0; InfoContentDrawContext 3/0/0; InfoLayoutDrawContext 7/0/0; InfoSquareDrawContext 5/0/0; InfoTerrainContentContext 1/1/0; LocustEventContext 15/0/0; MainMenuActionContext 3/0/0; MainMenuOpenContext 5/0/0; MapBuildingTilesContext 6/1/0; MapBuildingUndo 5/0/0; MapHouseWaterContext 7/0/0; MapRingInitContext 2/0/0; MenuBarState 11/0/0; MenuDropdownFocusContext 4/0/0; MenuDropdownInputContext 7/0/0; MigrationContext 19/0/0; Minimap 51/0/0; MinimapClickContext 11/0/0; MinimapImage 6/0/0; MinimapWalkers 5/0/0; MonumentBuildRequirements 6/0/0; MonumentResourceDemand 5/0/0; MonumentSlotContext 8/0/0; MonumentSpotDrawContext 7/0/0; MonumentSpotGroupDrawContext 12/0/0; ObeliskDrawContext 8/0/0; PanelFrameNativeContext 5/0/0; PlayerCensusLive 6/0/0; PyramidDrawContext 12/0/0; PyramidImageContext 4/0/0; PyramidSummaryContext 23/0/0; PyramidWalkerDrawContext 8/0/0; RandomGeneratorContext 3/0/0; ResourceAvailabilityContext 7/0/0; RouteTilePlacementContext 4/0/0; SavedGameInitializeContext 27/0/0; SavedRouteBindings 6/0/0; SceneEnemyAssets 4/0/0; SceneUi 6/0/0; SentimentUpdateLive 15/0/0; SidebarContent 40/0/0; SoundFileIdLoadContext 4/0/0; SoundStreamFadeContext 5/0/0; SpriteLibraryLoadContext 6/0/0; SpriteLibraryReadContext 3/0/0; StartupAssetLoadContext 11/0/0; SunTempleDrawContext 4/0/0; TaxSentimentModelLoadContext 4/0/0; TempleAnnexDrawContext 12/0/0; TempleWageBonusContext 3/0/0; TickPhaseContext 15/0/0; TimedWindowTransitionStartContext 3/0/0; TutorialCompletionContext 9/0/0; TutorialMenuCountsContext 4/0/0; UiLayoutContext 4/0/0; UiLayoutTextContext 5/0/0; UiTextLayoutContext 11/0/0; UnemploymentContext 7/0/0; VideoBlitContext 11/0/0; WalkerCreateContext 12/0/0; WalkerDrawContext 12/0/0; WalkerOverlayContext 5/0/0; WalkerTileChainContext 2/0/0.

Types with no host field found (497, unknown count only):

InputDispatchPartial 162; ForegroundDispatchLive 70; WalkerGenerationLive 66; MessageDialogDrawLive 58; MapSelectionDrawContext 56; NavalContext 54; EmpireMapLive 53; GameFrameLive 49; MessageWindowLive 49; TooltipHoverLive 49; PanelExtensions 46; EventActionContext 45; DialogControlsLive 44; MissionOutcomeLive 44; InfoMonumentsLiveContext 43; CampaignMenuDrawContext 40; MilitaryAdvisorContext 38; TooltipOverlayLive 38; PaintApplyLive 37; ScenarioSaveLive 35; ScenarioInitCustomContext 34; ScenarioStateReadContext 34; ArmyUpdateContext 33; MapLoadResetContext 31; ProfileDrawLive 31; ScenarioLoadMapContext 31; CellCollapseContext 30; FileMenuDrawContext 30; MonumentTileContext 30; TempleComplexPreviewLive 30; UnitPanelLiveContext 30; CoverageAdvisorLive 29; PyramidConstructionContext 29; AdvisorPanelLive 28; NativeSettlementContext 28; EmpireEditorInfoLive 27; InvasionLaunchContext 27; PairedGhostContext 27; ScenarioGoalsLive 27; ScenarioNewGameSetupContext 27; TripleGhostContext 27; AdvisorFinanceContext 26; CityMissionStatusContext 26; EventEditorContext 26; WalkerPhraseContext 26; CrtEntryLive 25; EmpireObjectPlaceContext 25; GameMainContext 25; GhostPartsContext 25; MonumentStageContext 25; EditorCityRouteLiveContext 24; EnemyQueryContext 24; MonumentProvisionLive 24; PkExplodeContext 24; RatingsAdvisorLive 24; RotatingGhostContext 24; ScenarioGeneralPanelLive 24; CitySummaryLive 23; DebugCityContext 23; FerryMapContext 23; GiftContext 23; RouteDestinationLive 23; ScenarioMonumentLive 23; TerrainCheckLive 23; VegetationGrowthLive 23; ActiveTooltipLive 22; CityRatingContext 22; MessageTokenContext 22; MonumentTokenContext 22; RequestAdvisorLive 22; ResourceListLive 22; SelectionListLive 22; DiseaseUpdateContext 21; EmpireCityTradeLive 21; HealthReligionAdvisorLive 21; PlacementPreviewLive 21; ProsperityExplanationContext 21; WalkerServiceDispatch 21; AmbientTileLive 20; ClosestRouteContext 20; EditorStatusDrawContext 20; FerryGhostContext 20; HerdInitializeLive 20; OverlayTileContext 20; PoliticalPanelLive 20; SoldierTickContext 20; TerrainPanelContext 20; AdvisorInitializeContext 19; DebugBuildingContext 19; FloodSeasonLive 19; GodMoodLive 19; MarketStorageSearchContext 19; MonumentGoalScoreLive 19; TransportContext 19; AnimalRoutingContext 18; FloodTileLiveContext 18; GiftDrawContext 18; HighScoreUpdateContext 18; LaborerWorkLive 18; MissionSpeechScreenContext 18; ResourceSettingsLive 18; SaveLoadLive 18; TempleWorkerLive 18; WarningInputLive 18; WaterTargetContext 18; AdvisorGraphsLive 17; DemolitionContext 17; FileDialogConfirmContext 17; LocaleBridgeContext 17; PopulationAdvisorLive 17; VenueGhostContext 17; WindowExtensionsLive 17; ConstructionRouteQueries 16; FertilityRegionContext 16; FloodWalkerSpawnContext 16; KeypadDrawContext 16; MonumentCompletionContext 16; MusicConfigLive 16; PlacementCostContext 16; PyramidBlockWorkContext 16; TerrainTargetSearch 16; WalkerNavigationLive2 16; WarningDrawLive 16; CityRotationContext 15; GuildSpawnContext 15; LaborAdvisorContext 15; MausoleumPreviewLive 15; OpenTombOverlayContext 15; WalkerSoundContext 15; AdvisorFrameContext 14; AdvisorHintLive 14; AdvisorOpenContext 14; BazaarSourceContext 14; EditorMapDialogContext 14; HealthRatingLive 14; KingdomExplanationContext 14; RecruitmentLiveContext 14; SignalRaiseContext 14; DebugEvolutionContext 13; DebugWalkerContext 13; DialogPanelBindings 13; EditorToolGhostContext 13; EnemyWarshipAttackLive 13; FinanceAdvisorLive 13; HouseServiceContext 13; MonumentWorkerMotionContext 13; SidebarTooltipsLive 13; TradePricePanelLive 13; WarningScrollLive 13; WaterLiftContext 13; AmbientSelectContext 12; CityHotkeyContext 12; CrtArgumentsContext 12; CrtFormatLive 12; EditorRegionBitmapLive 12; EventEditContext 12; EventQueryContext 12; GraphicsSurfaceContext 12; HelpPanelLive 12; IndustryDeliveryContext 12; LowioOpenLive 12; MenuDropdownDrawContext 12; MissionSpeechLive 12; ModalDispatchContext 12; ServiceRoamContext 12; WallServiceLive 12; WarshipPatrolLive 12; AdditionalBorderBindings 11; ApplicationSettingsShutdownContext 11; CityRotationWalkerContext 11; CrtExitContext 11; EntertainerDestinationContext 11; EntertainmentConstructionContext 11; EnvironmentInstallContext 11; EventListScrollContext 11; EventScanContext 11; FishingContext 11; HerdActionLive 11; LaborerDispatchContext 11; LaborerJobContext 11; OverlayMetricContext 11; PyramidPartsContext 11; RobberTargetContext 11; SpatialProviderLive 11; StorageDestinationContext 11; TraderSpawnContext 11; WalkerChainCallbackContext 11; WalkerContactContext 11; YardDispatchContext 11; AdvisorFestivalLive 10; BoatDockContext 10; CombatTargetScanContext 10; ConstructionMilitaryWarnings 10; ConstructionRouteContext 10; EditorCityToolsContext 10; EffectSpawnLive 10; ExceptionFilterLive 10; FarmHarvestContext 10; FerryCrossingContext 10; FishingTradeLive 10; FloodEffectsContext 10; GameStateInitContext 10; InfoWorstDesirabilityContext 10; LiveMenuPanels 10; LowioWriteLive 10; MapSelectionListDrawContext 10; MausoleumPlacementContext 10; MinimapNativeMetrics 10; MonumentLaborerContext 10; NearbyServiceContext 10; ScreenBackgroundDispatchContext 10; SliderDrawBindings 10; SoundInitializationContext 10; StorageGatheringContext 10; TraderYardContext 10; UndoTickLive 10; BridgeSpanLive 9; BuyerLoadContext 9; ConstructionFootprintContext 9; ConstructionResourceWarnings 9; FormationCountContext 9; FormationCreateLive 9; HunterTargetContext 9; LargeConstructionContext 9; LegionRequestContext 9; LiveActionButtons 9; LiveMenuList 9; MapGridResetContext 9; MbcaseLive 9; MissionSchemaContext 9; MonumentConstructionLive 9; MonumentResourceConsumeContext 9; OverlayColumnContext 9; PoliticalContext 9; ProjectileTargetLive 9; RequestStatusContext 9; RoutePathBindings 9; ScreenshotLive 9; SphinxWorkContext 9; WalkerRouteTickLive 9; WalkerUpdateCycleLive 9; WorkCampContext 9; CheatSubmitContext 8; CombatTargetContext 8; CriminalTargetLive 8; CrtDecimalFormatLive 8; CrtFatalBindings 8; EnemyShipContext 8; FollowerLive 8; FormationSpawnContext 8; GraphicsScreenResizeContext 8; HouseStatusOverlayContext 8; InfoHouseContentContext 8; LegionFocusCycleContext 8; LogoRedrawBindings 8; MilitaryRequestDispatchContext 8; MissionViewContext 8; ModalButtonsLive 8; MonumentObjectPlaceContext 8; MonumentWorkSpotContext 8; ObeliskWorkContext 8; PlacementConstructLive 8; PyramidLevelWaitLive 8; PyramidWorkerSelectionContext 8; RaisedButtonBindings 8; RecruiterSpawnContext 8; RelativeDrawBindings 8; RequestDispatchContext 8; RouteWalkContext 8; RuntimeMessageContext 8; ScenarioPermissionPanelLive 8; ServiceRoamingContext 8; ShipBuyContext 8; ShipSellContext 8; StorageSourceContext 8; StorageWithdrawContext 8; TextCursorContext 8; UpperSpriteDrawContext 8; WalkerFireDispatchContext 8; WaterDestinationLive 8; WaterRoutingContext 8; AbuSimbelWorkContext 7; AnimalCandidateContext 7; ApplicationGameShutdownContext 7; CityHealthSweepLive 7; ConstructionAccessWarnings 7; CrtEnvironmentBindings 7; CrtEnvironmentContext 7; CrtGetcwdContext 7; CultureRatingContext 7; EnvironmentBlockLive 7; EventRecurrenceContext 7; FloodSeasonContext 7; GraphicsFramePresentContext 7; HighScoreStoreLive 7; ImportYardContext 7; InfoVoiceStreamContext 7; ListScrollInput 7; LivePlayerPanel 7; LiveTwoButtonFocus 7; LowioStartupLive 7; MapImageContextRecord 7; MapRockVariantContext 7; MenuScreenContext 7; MessageDialogLiveCloseContext 7; MonumentPlacementContext 7; PanelBlocksContext 7; PreviewConstructLive 7; PyramidEntryContext 7; QuotedSettingsContext 7; RangedAttackLive 7; RequestRecallLive 7; ScrollMarkerLive 7; ServiceChoicesContext 7; SimulationTickContext 7; TabStripContext 7; TempleImageContext 7; TitleMenuBackgroundContext 7; WalkerTargetSearchContext 7; BuyerDispatchContext 6; CityRedrawBindings 6; ConstructionRouteActionsContext 6; CrtDecimalFormatContext 6; CrtFloatFormatBindings 6; CrtMessageBoxContext 6; CrtSmallHeapFreeContext 6; CrtStreamOperationsLive 6; DeliveryDestinationLive 6; DockAccessContext 6; EmpireFileContext 6; ExitRegistrationBindings 6; ExportYardContext 6; FerryBoardingContext 6; FoodDestinationContext 6; HistoryGraphLive 6; InfoAdvisorButtonsContext 6; InvasionWarningContext 6; LuxuryGoodsContext 6; MapFileLoadContext 6; MissionResultContext 6; NetworkHintBindings 6; ObjectivePanelContext 6; OverlayColumnDrawContext 6; PopulationGraphContext 6; PyramidRetargetLive 6; RouteBacktrackContext 6; RoyalTombImageContext 6; StorageVisibleContext 6; TransportUnloadLive 6; WalkerTargetLive 6; WallConstructionContext 6; BitmapRowsLive 5; BuyerNextStopBindings 5; CityUndoStorageContext 5; CommandLineTailLive 5; CrtDecimalInsertLive 5; CrtHeapAllocContext 5; CrtInitializerBindings 5; CrtLocaleCaseContext 5; CrtMathTwoArgLive 5; CrtWideCharBindings 5; EditorTerrainKindContext 5; EhSearchLive 5; EmpireCityInitContext 5; EmpireValidationContext 5; EventFollowupContext 5; EventMonthTickContext 5; EventSummaryContext 5; FastForwardNoteContext 5; FloodEndContext 5; FloodWorldInitContext 5; HerdTargetContext 5; InfoWalkerPortraitCodeContext 5; InputCaptureCloseContext 5; MapFileExistsContext 5; PlayerListScroll 5; ResourceAvailableContext 5; RouteRemoveContext 5; SaveDeleteLive 5; ScenarioInvasionResetContext 5; ScenarioRuntimeStateResetContext 5; SenateTooltipContext 5; SmackVideoShutdownContext 5; SoundDestructorLive 5; SoundVolumeStepBindings 5; SpriteManagerLifecycleLive 5; StripDrawBindings 5; SunTempleWorkContext 5; SurfacePaintContext 5; TempleComplexSiteContext 5; TerrainFootprintContext 5; WalkerMotionContext 5; WallTilePlacementContext 5; WaterSupplyImageContext 5; YardImportContext 5; AnimalActionContext 4; BlockIoLive 4; BridgeRemovalContext 4; BuildingFileBindings 4; CartImageContext 4; CityScoreContext 4; CityWarningClearContext 4; ComposedTooltipContext 4; CrtFileReadContext 4; CrtHeapInitBindings 4; CrtScale96Context 4; CrtStreamModeContext 4; DeferredEventFilter 4; DeliveryFinishLive 4; EventManagerInitContext 4; FertilityRefreshContext 4; FramePixelEffectContext 4; InfoHouseTradeContext 4; InfoWalkerSelectionVoiceContext 4; LandRouteFillContext 4; LowioReadLive 4; MapTileArea 4; MausoleumProjectionContext 4; MonumentQueryContext 4; ObjectStaticBindings 4; ProjectileCreateContext 4; ProjectilePathContext 4; PyramidAssignContext 4; RandomDestinationContext 4; ResourceQuantityLive 4; SettingsIniContext 4; SpriteFetchRowsContext 4; TradeModeContext 4; WalkerCombatInitContext 4; WalkerGoodsTooltipContext 4; WalkerQueueBindings 4; WalkerRandomActionLive 4; WalkerRoadTurnContext 4; ApplicationShutdownContext 3; BridgePlacementContext 3; BuildingRequirementContext 3; BuildingWarningContext 3; BuyerDestinationContext 3; CenteredTextPairLive 3; CityOverlayRefreshContext 3; CityUndoMaintenanceContext 3; CompletedMonumentContext 3; CrtCharacterBindings 3; CrtCollationBindings 3; CrtDecimalInputBindings 3; CrtDecimalOutputBindings 3; CrtDecimalParse96Context 3; CrtDescriptorAllocate 3; CrtEhControlLive 3; CrtFloatConversionBindings 3; CrtFlushAllLive 3; CrtFormatReuseBindings 3; FerryQueueStaticInitContext 3; FerryRouteQueryContext 3; InfoPyramidSelectionContext 3; InfoWalkerVoiceContext 3; LaborerPriorityLive 3; LuxuryGoodsTooltipContext 3; MapImageContext 3; MausoleumUndoPartsBindings 3; NumberTextContext 3; PhraseCatalogLive 3; PreviewBindings 3; PyramidWorkerDispatchContext 3; RequestTravelContext 3; ScenarioPlayerInitContext 3; SpeedScheduleContext 3; TutorialMissionMessagesContext 3; UnhandledFilterLive 3; WalkerCatalogLive 3; WalkerRouteDirectionContext 3; WindowModeDispatch 3; AnimalNeighborLive 2; BuildingCaptionBindings 2; CrtBufferAllocation 2; CrtCodepageInitBindings 2; CrtDecimalScaleLive 2; CrtIntegerParseLive 2; CrtStreamOpenContext 2; FileListIndexContext 2; FilePositionedWriteContext 2; FileWriteContext 2; NativeOrderLineContext 2; NativeOrderRouteContext 2; OverlayTopContext 2; PyramidDemolitionContext 2; ScenarioWalkerNameInitContext 2; SecondaryRoadContext 2; SoundVariantBindings 2; SpecialRoadBindings 2; SpriteColumnContext 2; TransportCursorContext 2; WalkerCombatResetContext 2; WalkerMeleeContext 2; WalkerReservedInitContext 2; DirectDrawImport 1; ProjectionUpdateBindings 1.

## Simulation tick steps bound from the inventory (2026-12-02)

Run with `LOSTTOMB_SIMULATION=1 LOSTTOMB_SIMULATION_TICKS_PER_FRAME=200 LOSTTOMB_SIMULATION_LOG=<file>`; the log prints the cumulative unbound masks.

- Bound: LABOR_ASSIGN 0x00459670, DOCK_WATER 0x00457A40, VEGETATION 0x004860D0. Owners: route scratch EED760/F203A0 (`pharaoh_mission_scene_route_search`), routing grids (citizen = EE0C50, noncitizen = EC7630, water = ED4140), river entry 784C8C, vegetation rates 978D88, growth A43EAC (`view.variation_tag`; an earlier commit bound `view.fertility`, which is A509BC), search count EADFD4. Labor assignment is skipped (bit stays set) while a live ferry landing (type 0x88) exists, because `PharaohFerryMapContext` has no host owner.
- Bound: WATER_LIFTS 0x004555D0 (water lifts, canals, wells and water supplies). Offset tables 5CD6C8/5CD6D8/5CD678 are read from the pinned image; canal image base F56B84, well F564D4 and water supply F56644 are host sprite tags 506/292/338; lift list 78E178 is a saved chunk. The area cursor of 0x004824B0 is a local, not the shared native cells.
- Callbacks bound: refresh water 0x00475CC0, marshland 0x004776F0, building group 0x004C5120, walker attach 0x004B52F0, message post 0x004E0CF0, tutorial flag 0x00417AE0, sound close 0x0055F561. The monthly run reaches the water refresh only; the other callbacks need a sweep, a tutorial flag or a sound countdown and are not exercised yet.
- Ratings 0x0046E180 bound (culture table 5C9350 from the pinned image, coverage 78D5F0 = scene coverage, goals and milestones from metadata 784C24/784C98, monument score 0.5 without goals). A mission with monument goals (784DE0) stays unbound: it needs the pyramid, complex and tomb progress owners of 0x004F78A0.
- Health 0x004E81D0 bound for missions 0 and 1 (fixed health path). Other missions and custom scenarios stay unbound: `PharaohDiseaseUpdateContext` and the plague part of `PharaohGodEffectContext` have no host owner.
- Events 0x0044BA90 and invasions 0x004464F0 bound (manager chunk 785D70, search flag 78A634, index 5D9A40 = -1). A mission with any scenario event leaves EVENTS unbound (`PharaohEventActionContext` has no host owner); an invasion event sets callback bit 0x10.
- God mood 0x004E9890 bound (E38EA9 = settings.campaign, E39084 = settings.gods_enabled, 78D620 = scene coverage + 12). The effect itself, 0x004C47A0, is skipped and sets callback bit 0x04. On mission 0 the native early path (7027BC = 0) runs, so the effect is not reached.
- Fixed: the scenario start (0x005408C8) and the menus wrote a private copy of the tutorial flags while the simulation read the saved chunks 7027B8/6FDC88. REA xrefs and the disassembly show one native cell; scene and simulation now share the chunks.
- Open: E38EBC is one native cell, but `settings.is_custom_scenario` and saved chunk 91 (`PHARAOH_SCENE_NATIVE_SCENARIO_MODE`, read by sentiment, housing warnings and construction) are separate in C. E38EA8..E38EAB and E39080 do share settings cells.
- Fixed: `walker_create.random` was NULL because `s->random` was bound after it, so the locust and festival steps were always skipped.
- Bailout 0x004460B0 and traders 0x00444C20 bound (trade limits 77646C, luxury table 5D2A3C from the pinned image, 78D728 = services_total[19], docks 705C1C = total[75], timer E9519C runtime). Follow-ups of a kingdom invasion set callback bit 0x10.
- Monuments 0x0046F200: runs as the native no-op while no monument building stands; with one it stays unbound (progress contexts).
- Native tick 0x004D7090 bound (`pharaoh_simulation_tick_run`; the host used to run only 0x00451C50): random and animation counters, undo timer 0x00485DC0, city phase, EA89DC countdown, floods 0x004BE770 (x87 steps in `x87_numeric.c`), walker cycle 0x00489B70, earthquakes 0x0044BCA0 and outcome 0x004EA2C0. The flood run turns the floodplain fertile again after the season. The floods wait for the farm renderer (second frame).
- Outcome: the victory window 0x43, the loss transition and the videos have no host owner. They set callback bit 0x800; the window is kept unshown.
- Fixed: the floodplain settings chunk D38360 is `Floods + 0x32C40`; both were separate (prediction read zeros). Road placement used zero cells for BCA2E8/BCA2EC; now the surface geometry.
- Walker movement bound (0x004A5DA0, 0x004B27E0, 0x004B2D20, 0x004B33D0, 0x004B3530, 0x004BAA10 default branch, 0x004B3C60). Walker actions of table 0x005DC28C: immigrants, emigrants and homeless (types 1-3: 0x00489CA0, 0x0048A260, 0x0048A720) are typed C in `game/walker/migrant_actions_live.c`. A temporary test (reverted) placed six houses by the road: 30 people moved in, then a house burned. Other types set callback bit 0x20 and stand still.
- Converted from PH Local Decompile and checked against the native code: service walkers 5, 29-34, 64 and 87 (`game/walker/service_actions_live.c`), ostrich 69 and antelope 70 (`game/walker/herd_actions_live.c`). Existing clean owners bound: schoolchild 28, worker 35, seagulls 65, service state 0x00493610, roaming 0x004B1EF0, service dispatch 0x004BAA10 with the house service context, herd reaction 0x004EB000. The mission 0 herd grazes and walks; in a temporary test (reverted) a water carrier roamed and returned, immigrants arrived and entered, and fires burned the six houses without a crash. Not exercised: antelope, the other service types, melee (0x004B17D0) and the death sound (callback bit 0x08).
- Fixed: the movement view starts at 0x00BCD600 (walker record + 8); the earlier base corrupted walker fields and moved arriving immigrants back to the map edge. The fire spread direction was bound before its owner and crashed burning ruins.
- Walker actions still to convert: about 86 table entries, but all 102 distinct entries of 0x005DC28C exist as C in `C:\Users\Daniel\Documents\ChatGPT\PH Local Decompileeusedestore` (read-only source; use it before `restore/runtime/actor_*.c` in git HEAD). Dispatch: `generated/mixed/runtime/ActorCallbacks.c` plus the one-line forwarders in `generated/il/runtime/ActorCivic.c`, `ActorLaborer.c`, `ActorConstable.c`, `generated/decompiled/runtime/ActorTransport.c`. Typed C (convert first): `game/Walkers/ServiceBehavior/Update.c` (types 5, 28-35, 87), `game/functions/ActorCivic49.c` (engineer 8, standard bearer 14, entertainers 15-18 and 105, map flag 36), `ActorCivic50.c` (homeless 3, caravan 19, trade ship 20), `ActorCivic51.c` (fireman 10, antelope 70, ostrich 69), `ActorSoldier52.c` (11-13), `Walkers/Trade/CaravanFollowers.c` (21, 22), `Criminal/Behavior.c` (23, 24), `Boats/FishingBoat.c` (25), `MilitaryBehavior/Projectiles.c` (6, 71), `Mummies.c` (109), `WarShipBehavior/EnemyShips.c` (93, 100), `BoatBehavior/FishingSpot.c` (95). Named but compatibility or normalised decompiler output: 73, 75-81, 85, 86, 90-92, 96, 98, 99, 101, 106, 108. Raw native addresses (algorithm usable, retype it): tax collector 7, cartpusher 4, warehouseman 9, market buyer 39 and most of `generated/mixed/runtime/ActorCommand.c`. Location is not proof of equivalence: check each against the native code. Melee 0x004B17D0 and tile heat 0x004690F0 have no host owner.
- Fixed: lifecycle (0x004525F0), burning ruins, fire and house evolve had never run: three runtime cells (BCB9B0, 775678, 78D7FC; REA xrefs show no saved chunk) and the day pointer were NULL. The old note that they were first-frame bits was wrong. `windows_city_construction.c` still resolves BCB9B0 through the missing saved symbol.
- Fixed: the scene access map had no road ranks (00EA5F1C), so road queries with a road nearby crashed.
- Tick steps still unbound: WALKER_GENERATION 0x00462180, PYRAMIDS 0x004F3890 (only during pyramid speed-up). The production bit is set on the first frame, before the farm renderer exists, and stays in the cumulative mask.
- All day steps run on mission 0 (day mask 0). Callbacks: armies 0x004B7790, god effect 0x004C47A0, autosave.

## Simulation by default, top menu dropdown and construction tools (2026-12-02)

- The simulation runs by default at the native pace: `simulation_due` in
  `windows_mission_runtime.c` polls 0x004DDCB0 (tables 0x5E1C50 and 0x5E1DB4).
  `LOSTTOMB_SIMULATION=0` disables it; `LOSTTOMB_SIMULATION_TICKS_PER_FRAME=n`
  (n>0) forces ticks for diagnostics. A construction drag pauses it, as natively.
- The dropdown (0x00425430) is drawn for window 3. Rows without an owner stay
  inert: File 2-5, Help 1 and 4, Overseers 1-13.
- Construction: road 5, walls 6/168/169, canal 8, demolition 9, housing 10,
  plaza/gardens 38/39, entertainment 30/31/33/209 and the ordinary buildings are bound.
  Water lift 7/90 is bound through the shared orientation/image owners. Not
  bound (`tool_bound` returns 0): forts, temple complexes, waterfront
  74/75/76/181/182, bridges 82/83, ferry 136, gatehouses and monuments.
  The demolition confirmation popup (forts, monuments, bridges, some classes)
  has no host window: nothing is removed and one line is logged.
- Undo cells are shared now: BC9694 is the scene's undo `available`, BC968C is
  `undo_ready`, BC9684/88/90, BC9728 and BC971C come from the simulation.
- Verified by scripted mouse: road, houses, immigrants walk in (Pop 20 and the
  four lots merge into one house), demolition, well from the popup.
- A road next to the Nubt shore redraws three 0x84 tiles as floodplain. The code
  follows 0x004767D0; the user confirms the original game shows the same.
- The building ghost (0x0043B630) is bound for the same tools, green when valid and
  red when blocked. Waterfront, fort, temple, entertainment (30/31/33/209) and monument
  previews still lack their C providers and are skipped.

## Overseers menu and the advisor window (2026-12-03)

- Overseers rows 1-13 call 0x0040A0E0 through `windows_advisors.c` (hook
  `pharaoh_windows_city_ui_bind_advisor_hook`). The initialize step 0x0040A160
  runs on `pharaoh_windows_simulation_bind_advisors`; formation totals
  D05630..D0563C are four separate saved chunks, so the context now holds four
  pointers.
- Window 7 runs in the mission frame: background 0x00520EA0 (on a redraw
  request and on the first window 7 frame), foreground 0x00521060, the help
  button, the labor category rows, tab input 0x0040B4E0 (parameter 0 returns to
  the city) and the right-button release E38DF8 close.
- Only the labor page (advisor 1) has its draw bound; the other 13 pages show
  the frame and tabs. Labor input (category rows, priority popup), grey rect,
  label 4D6480 and help 0x00407290 (show_help, the message dialog owner) are
  not bound.
- Mission 1 has every advisor locked (6FDC88 flags all zero), so the menu only
  posts warning 13, as the original does. `LOSTTOMB_DIAGNOSTIC_ADVISORS=1`
  unlocks the open check for diagnostics.
- Fixed: the shared external-image buffer E92E1C (0x00414420, max(screen
  bytes, 1200000)) was never allocated; any external (.555) image crashed.
- Still inert in the menu: File 2-5 (replay, load, save, delete) and Help 1/4.

## UI dispatcher gap table and the military advisor page (2026-12-03)

Gap table: `evidence/ui-dispatch-gap-20261203.csv`, made by `tools/ui_dispatch_gap.py`
from the saved typed Ghidra pseudocode (REA had no open target). Columns: dispatcher
(background 0x004D71C0, foreground 0x004D75D0, input 0x004D8310, advisor page switch
0x00520EA0), native callee, window cases, the clean C file citing the address, host
files citing the address or the C name declared next to it, and that C name.
Static only: pointer calls and inlined owners are not listed, and "NONE" means no C
file cites the address (0x0051E990, the city draw, is composed differently by the host).
Rows: background 51 (13 without C), foreground 101 (32), input 96 (18), advisor pages 16 (0).

Advisor pages (window 7, 0x00520EA0 switch):
- 1 labor 0x00521080: bound (earlier).
- 2 military 0x00521B50 and its foreground 0x00522A60: bound now. Owners: requests
  0x0044BAF0 = `pharaoh_scenario_request_next_active`, 0x0044D4C0 =
  `pharaoh_event_record_is_enabled_0044d4c0`, formations BCB9C8 (records 1..49 for
  0x004B78F0, 0x004B78B0), 0x0040B5E0 = `pharaoh_formation_legion_is_on_ship` (walkers
  +8 of the record), 0x00446610 = `pharaoh_windows_simulation_invasion_running`
  (simulation cells 78A634/5D9A40), amount 0x004CCC30 and multiline 0x004D6160 through
  the city UI text owners, cities 7770F0 = new symbol `PHARAOH_SCENE_NATIVE_EMPIRE_ROUTES`
  (776FB0) + 0x140, footer rects 5C4EC8/5C4EE4 from the pinned image.
  Verified on mission 1 (screenshot: no companies text, threat and request lines).
- 3 navy 0x00522E10: blocked. Its ship rows need crew 0x0050FC70 / hull 0x0050FC10
  (`pharaoh_unit_panel_crew_text`/`hull_text`, need a `PharaohUnitPanelLiveContext`),
  0x004BC620 nth ship, and 0x004806C0 `pharaoh_map_water_tile_next_to`, which needs
  `PharaohFerryMapContext` (no host owner) and the D3B4E4/E0 result cells.
- 4-14: CORRECTION (whole-exe comparison below): every page has a mapped C owner in
  `evidence/function-map.json`; none is reached from the host yet: 4 0x00523EA0
  `pharaoh_request_advisor_draw_live`, 5 0x004F6AF0 `pharaoh_ratings_advisor_draw_live`,
  6 0x00559E10 `pharaoh_ui_resource_availability_panel`, 7 0x00525CB0
  `pharaoh_population_advisor_draw_live`, 8 0x00527BF0 `pharaoh_advisor_health_draw_live`,
  9 0x00528360 `pharaoh_advisor_education_coverage_live`, 10 0x00528950
  `pharaoh_advisor_entertainment_coverage_live`, 11 0x005298E0
  `pharaoh_advisor_religion_draw_live`, 12 0x0052A250 `pharaoh_finance_advisor_draw_live`,
  13 0x0052C570 `pharaoh_city_summary_draw_live`, 14 0x0052B520
  `pharaoh_advisor_draw_provision_panel`. The next step is binding their contexts.
  (The address grep missed them because their headers do not cite the page address.)

Window draw operations (`pharaoh_windows_city_ui_bind_window_draw`): label 0x004D6480
(`pharaoh_city_label_draw_animated_ui` over the build popup layout), text rect 0x004D6200,
border rect 0x004CD1A0 (0x00536C30 at rect + E38DA8/E38DA4 + dx/dy) and string 0x004CC770
are bound. Still NULL: grey rect 0x004CF090 (needs the E3914C pixel-format cell; only a
startup-dispatch copy exists), display clear 0x004CF1C0, clip reset 0x005370D0, text
cursor reset 0x004CC540.

`LOSTTOMB_DIAGNOSTIC_ADVISORS=1` now also enables every tab (frame availability),
so the pages can be opened in mission 1. Without it the native locks apply.

## Whole-exe call comparison, native vs clean C vs host (2026-12-03)

`tools/native_call_compare.py evidence/native-c-call-compare-20261203` disassembles all
4584 function starts of the saved Ghidra export from the pinned exe (capstone): direct
calls, tail jumps and immediate function pointers are edges (10951); DWORDs in data
sections that equal a function start mark callback tables. The C graph is parsed from
`game/**/*.c` (7325 definitions; an identifier naming a defined function is an edge, so
bound callbacks count); host roots are the 775 functions of `game/platform`.
Outputs: `-functions.csv` (native reach code/data/none, UI subtree flag, C owner, defined,
host-reachable, edge status counts) and `-edges.csv` (status per native edge: direct,
bound_elsewhere = callee named by host-reached C elsewhere, c_unreached, callee_no_c,
caller_no_c). Register/memory indirect calls are not edges; "data" reach is an upper bound.

- Native reach from the entry 0x00562FEA: 2701 by code, 1753 only through data tables,
  130 never. Of the reachable functions 3035 are mapped, 2971 have a C definition, and the
  host reaches 1457 of them.
- Edges: direct 3180, bound_elsewhere 3778, c_unreached 2099, callee_no_c 170,
  caller_no_c 1724.
- UI subtree (from 0x004D71C0, 0x004D75D0, 0x004D8310): 2248 functions, 2212 with C,
  1231 host-reached, 36 without C.
- Per dispatcher branch: `evidence/ui-native-gap-20261203.md` (`tools/ui_native_gap_report.py`):
  269 callee rows, 174 have C that the host does not reach, 1 has no C. These are the
  binding work list (advisor pages 3-14, message list 0x004E1870, empire window 20/21,
  mission speech 4, victory 51, notice 58, file dialogs 0x00402720, display confirmation
  0x00402DE0, ...).

## Finance advisor page (2026-12-03)

Page 12 (0x0052A250) is bound: `pharaoh_finance_advisor_draw_live` with tax base 784DDC
(`PHARAOH_SCENE_NATIVE_INTEREST_RATE`, the cell the native reads), 0x004C5120 =
`pharaoh_building_group_index`, amount 0x004CCC30 and the strip 0x00536BA0 = existing
`pharaoh_ui_draw_horizontal_strip` (city UI helper, tile cells D3B5E0/DC/C0 = clip draw
x/y and the current image, as for the panel and border leaves). Suffixes 5E03FC "%" and 5F89D8 "db"
from the pinned image. Verified by screenshot (tab 12, mission 1). The tax arrows are the
page foreground, not bound yet.

## Health, education and entertainment advisor pages (2026-12-03)

- Page 8 health 0x00527BF0 (`pharaoh_advisor_health_draw_live`): active building counts
  70573C = `counts->active` (native 0x004677C0 increments 705AF0 always and 70573C only for
  working buildings, so 705AF0 is `total`), coverage 78D5F0 = scene venue coverage,
  text height E20774 = text drawing `cursor_y`, number centered 0x004CCE90 via the city UI.
- Pages 9/10 education 0x00528360 and entertainment 0x00528950
  (`pharaoh_advisor_*_coverage_live`): text, layout, panel, image and wrapped owners come
  from `pharaoh_windows_city_ui_bind_coverage_advisor`. The entertainment page's first
  calls 0x004E9890(0) and 0x004550E0 run in the same order right before it through the
  simulation (`pharaoh_windows_simulation_update_god_mood`/`_calculate_culture`); the
  context's own callbacks are then no-ops because its user is the city UI.
- Fixed: the finance strip 0x00536BA0 reuses `pharaoh_ui_draw_horizontal_strip`; the
  duplicate `separator_strip.c` from the previous commit is removed.
- Verified by screenshots (tabs 8, 9, 10, mission 1).
- Page 11 religion 0x005298E0 needs the god button rects 5C59E8, 7848E2/784DB0, religion
  mode EADD44 and the festival footer 0x00528F10 (`pharaoh_advisor_festival_status_live`).

## Request advisor page (4)

Page 4 (0x00523EA0) is bound in windows_advisors.c. Gift costs 0x004E7DB0 write player +0x4574..+0x457C from savings +0x4450. The player name 0x00447840 uses settings player_name (E38E74) and, when title 784F0C (new symbol PLAYER_TITLE) is nonzero, "%s %s" with text 0x98 into a 0x80 cell (785424) while keeping the E20768 selection. Months use 0x0044C9A0/0x0044C100. Next: population 7 (graphs + food supply context), ratings 5, resources 6, religion 11, summary 13, monuments 14, navy 3.

## Population advisor page (7) (2026-12-03)

Page 7 (0x00525CB0) is bound in `windows_advisors.c`. Its three existing C
graph bodies use the live player bank: history ring `player+0x3c`, sample count
`+0x25c0`, age histogram `+0x25c4` and social histogram `+0x268c`; the calendar
uses the saved scenario start year/current year/current month. `windows_city_ui`
now provides the shared primitive/image/bitmap state and the native year-label
renderer, rather than a second graph implementation. Food supply is the scene's
existing `PharaohFoodSupplyQueryContext`; its defined IDIV fault policy remains
non-returning. Graph selection input (0x005271F0) remains unbound, so the page
opens in native layout 0. Next: ratings 5, resources 6, religion 11, summary 13,
monuments 14, navy 3.

## Ratings advisor page (5) (2026-12-03)

Page 5 (0x004F6AF0) is bound through the existing ratings body. The scenario
metadata now gives typed owners to rating targets, enable flags, population/year
goals and monument resource totals; the city UI provides the existing tab-strip
layout and rating-column sprite state. Current year is the simulation's live
calendar owner. Remaining advisor pages: resources 6, religion 11, summary 13,
monuments 14 and navy 3.

## Resources advisor page (6)

Page 6 binds 0x00559E10 (header, availability 0x005596D0 over the scene context, new accessor `pharaoh_mission_scene_resource_availability`) and the list 0x0055A0E0 in the window 7 foreground. City UI adapters: square buttons 0x00425E80 (hit cells shared with the tooltip E38E2C/28, focus 7056B0), 0x00425C40 with action 0x0040C760 (scroll, player +0x4834), 0x004256A0, scroll bar 0x0055A060. Pinned records 5C5B90/5C5B78, prices 5D2C48 (symbol RESOURCE_PRICES), luxury context from the simulation. Not bound: the page input (row click, world map/prices buttons, scroll bar click 0x0055BB90). Ratings page 5 still lacks its foreground tab strip (0x004D7xxx case 5 `tab_strip_draw_all`).

## Religion advisor page (11)

Page 11 (0x005298E0) reuses the health context: god flags 7848E2 and temple complex flags 784DB0 from the scene metadata (+0x0A, +0x4CE), pinned god button rects 5C59E8, totals 705AF0, mode cell EADD44, select-angriest 0x004E9F50 (writes player +0x4408). Footer 0x00528F10 and border 0x005292B0 (background tail and window 7 foreground case 11) are bound through the city UI. Input (god rows, festival button) is not bound.

## City summary page (13)

Page 13 (0x0052C570): pinned row rects 5C5878, the population page food query context, events 785D70, invasion tokens from the simulation (`pharaoh_windows_simulation_bind_invasion_tokens`), flood settings D38360 and the flood world `season_month` (D386D0, world base D05720), Osiris complex id/count player +0x472C/+0x4478. Number rect 0x004CD290 and the IDIV fault adapter (logs once, stops the page) are city UI adapters. Row clicks are not bound.

## Monuments advisor page (14)

Page 14: background 0x0052B520 (fonts F56FB4/F56F8C/F56F9C via the city UI) and provision rows 0x0052B6D0 in the window 7 foreground. New symbols MONUMENT_GOALS 784DE0, MONUMENT_REQUIRED 784DE8, MONUMENT_DELIVERED 784E78; pinned rows 5C5798 (8 x 28). Progress receivers come from the scene build requirements; the four tomb methods ignore their receiver (0x00546790). Pre-existing gap: the scene never sets `parts` (receiver DWORD+4) of the library/Caesareum/lighthouse progress objects (native 6FD5D8/6FD368/6DE548), so their costs are wrong once such monuments exist.

## Labor advisor inputs (page 1, window 0x2A)

Window 7 advisor 1 input follows 0x004D8310: right click first, then generic rows 5C4AB8 (9 x 28 bytes, left 0x0040A6C0 with parameter 0..8, right 0x0051F780) through focus 0x00426450, layout 0x004D6740 (7056C8) and 0x004261D0, then square tip 0x00425E80 (first 10) and square input 0x00425C40 on the wage arrows 5C8D08 (action 0x0040A1D0, parameters 1 lower / 0 raise); the foreground draws the arrows (0x004256A0) before the categories. Window 0x2A (priority popup): background 520F40, 521080, 5215D0, 521800; foreground 5219C0; input right click back to window 7, else generic rows 5C4BB8 (605984+1 records, action 0x0040A730 with parameter 0..9). The actions are C translations in `window_state_actions.c`; the order scratch 605768 is an advisor cell; allocation runs over the simulation's labor and finance contexts (an allocation IDIV fault logs once and skips the rest). The startup dispatcher and mission frame now route 0x2A. The city UI binds grey rect 0x004CF090 (E3914C derived from the surface format, read scratch 605B70). Square input 0x00425C40 reads E38E03 and the E38E02 double-click latch; the host window has no CS_DBLCLKS, so the resource/labor adapter keeps the latch clear. The info-panel square input now keeps the latch clear as well (it used the left release, so its tax arrows fired twice per click; not rechecked by screenshot, mission 1 has no tax building).

Diagnostic note: the end-of-run capture (LOSTTOMB_DIAGNOSTIC_CAPTURE) can show a stale back buffer after a window change; a capture taken right after the refresh shows the real frame.

## Finance page 12 tax arrows

Window 7 foreground case 12 (0x004D7D14) draws 0x004256A0 over the 5C8D38 records at F53F0C/F53F08; input 0x004DC459 runs square tip 0x00425E80 (first 10) and square input 0x00425C40 on the same records. 5C8D38 is one cell shared with the building info panel (`pharaoh_windows_city_ui_tax_arrows`). Action 0x0040A260 is `pharaoh_finance_advisor_change_tax` (player +0x08, parameter 1 lowers, 0 raises, clamp 0..25, then 0x00459D20 `pharaoh_city_taxes_estimate`, 0x0045A990, 0x0045A7B0). Verified by screenshot: 9% -> 10% with one up click, 9% -> 7% with two down clicks.

## Window 7 page inputs (4, 6, 7, 11, 13, 14)

Input follows the 0x004D8310 window 7 branch (C reference `input_dispatch_partial.c`, counts 2:20, 3:20, 4:8, 5:4, 7:2, 11:1, 13:12, 14:8; page 11 then 5C59E8 x5; page 6 rows 6032E8, min(F53E6C,15)+3, then scroll click 0x0055BB90). Records are dumped from the pinned exe (28 bytes: rect, left, right, flags, parameters). Bound actions:
- 0x0040A8A0 graph selection (saved cell 605A40, new symbol `PHARAOH_SCENE_NATIVE_GRAPH_MODE`; reuses `pharaoh_economy_trade_direction`), foreground case 7 0x005271F0 (`pharaoh_windows_city_ui_two_button_focus`, previous focus 5F825C). Verified: click on the lower small graph switches History -> Society.
- 0x00559860 price/trade toggle (player +0x49CC) and scroll click 0x0055BB90. Verified: "Show prices" switches the list to prices.
Logged once and skipped (target window not hosted): 0x0040CD70 (resource dialog), 0x0040CF20 (monument go-to), request page 0x0040AD00/0x0040AD30/0x0040AD90/0x0040AE10. Ratings 5: records 5F7650 (4, parameter 1..4) with 0x0040ACE0 (player +0x4430, redraw) and foreground case 5 tab strip 0x004F7770; verified (Prosperity selected shows its explanation, hovered tab framed). Military 2: records 5C4CD0 (20) give focus; actions logged once and skipped: 0x0040A2F0/0x0040A350/0x0040A390 (0x004B6C20 has no C owner; mission 1 has no legions to verify), 0x0040A0E0 parameter 3 (navy page 3), 0x0040A450 (no C owner). Navy 3 stays blocked.
Fixed: page 7 crashed on open: the population context passed draw user data (the city UI) to advisor callbacks (new `user` field), and the graph number suffix 57C048 was NULL.

## Top menu, File rows (2026-12-03)

File rows 3..5 (0x00402450 load, 0x00402540 save, 0x00402630 delete) now reach
their own owners `pharaoh_load_save_enter_load/_save/_delete`. The city UI hook
`pharaoh_windows_city_ui_bind_file_dialog_hook` carries the native mode byte to
`pharaoh_windows_startup_dispatch_open_file_dialog`, which owns the dialog's
native cells: list 6057C8 (saved_game_files), count 6059F8, scroll 6059F4,
selection 6059F0, notice D3B1B3, mode D3B1C0, return window D3B1BC, name
buffers E37100/E37078, family directory EADEA4. 0x006059E8 is the mission
runtime's construction tool cell, reached through
`pharaoh_windows_mission_runtime_tool_cell`; out of a game a dispatch cell
stands in for it. Text field 2 (00540B50) is bound to the E37100 buffer; its
font is the small tag 634, not yet confirmed as the native secondary format.
Verified: File > Load and File > Save over mission 0 open window 13 with the
list and the Proceed buttons.
Not hosted: the dialog's OK 0x00402720 (its load 0x004D5100, save 0x004D4E20
and delete 0x004D4D80 live owners have no host binding), so the open is logged
once. The window 13 draw is the main-menu one, so the title stays "Loading
saved game" in every mode and the city is not kept behind the panel. Leaving
the dialog (right click, Cancel) runs on the dispatch's Win32 press
bookkeeping, which the scripted diagnostic mouse does not feed, so it is
unverified here. File row 2 (0x00418510 replay) still has no owner: it needs the
campaign replay state (`PharaohMissionReplayState` with the campaign index, the
settings file and the saved-game/briefing operations) on the startup dispatch,
not on the city UI state.

## Top menu, Help rows and window 5 (2026-12-03)

Help rows 1 and 4 (0x004033F0 help, 0x00403400 about) reach
`pharaoh_city_message_dialog_show` (0x004C5BF0) and window 5 is now hosted in
`windows_advisors.c`: `message_dialog_frame` draws 0x004C5E60 through
`PharaohMessageDialogDrawLive` and closes it with 0x004C7F30 on a click.
Evidence that mattered: a layout record's type is 0x00E209B8 and its body
offset 0x00E20A04, so the 0x50-byte records start 0x18 (not 0x20) bytes into
the MM index 0x00E209A0; the earlier 0x20 drew every line of the body at one
y and left the panel empty. Rich text runs through the new
`pharaoh_windows_startup_host_draw_rich_text` (0x004C8070) over the city UI's
shared metrics, with 0x004CC720/0x004CD010 for the title and subtitle.
The host keeps two copies of the native window byte (the city frame's cell and
`host->current_window_id`): 0x004C5BF0 saves the second one as the dialog's
return window, so `show_help` refreshes it from the city cell first, and the
close writes the city cell back into it. Without that the dialog returned to
the menu window 3 and the next frame crashed.
Verified in mission 0: Help > Help draws "Table of Contents" and Help > About
draws the credits over the city, a right click returns to window 1.
Not hosted, logged once each: the phrase formatter 0x00448330, the texture
0x00536990, the request buttons 0x004C5CE0, the scroll thumb 0x004C72B0 and
the video stop. The city repaint 0x004DDDC0 is NULL in the city UI operations,
so a dropdown that was on screen when the dialog opened stays behind it.

## Navy advisor page (3), blocked

Page 3 has no advisor tab. Its body needs `water_tile_next_to` 0x004806C0, which takes the ferry map context the host does not expose; crew/hull text (0x0050FC10/0x0050FC70) need only the walker pool, and the nth ship is `pharaoh_walker_nth_active_player_type_78`. Pinned rects 5C50F8/5C5114, ship image F56694, water cells D3B4E4/E0.

## Plan: everything still missing behind the advisor window (2026-12-03)

Each dialog is drawn over the advisor page: background = 0x00520F40 (page redraw) + its own
background, foreground every frame (REDRAW=1) from `foreground_dispatch_live.c`, input from
`input_dispatch_partial.c` (C references for the native 0x004D71C0 / foreground / 0x004D8310).
Order (C body availability first); tick when pushed:
1. [x] 0x2C salary: bg+fg 0x00524E20 (C in panel_extensions.c); opened by request row 0x0040AD30.
2. [x] 0x2D donate: bg 0x005250F0, fg 0x005253C0 + arrows (C); opened by 0x0040AD00.
3. [x] 0x2E gift: bg 0x005255A0 (C), fg 0x00525720 (no C); opened by 0x0040AD90.
4. [x] 0x2B festival dialog: bg 0x00520F40 + 0x00529320 (`pharaoh_advisor_festival_dialog_live`),
       fg 0x00529530 + image buttons 5C7BC8 (help 0x0040AAC0 logged: message 0x1D has no owner;
       back 0x0040AAE0; hold 0x0040AB00 `pharaoh_festival_hold`), rows 5C51A8 (god 0x0040AC50,
       size 0x0040AC80 with the 0x00775678 cell from the simulation lifecycle). Opener 0x0040AA50
       in the host; its popups 0x58/0x60 open window 0x3F (hosted, see "Popup window 0x3F").
       Grand-festival beer withdrawal 0x0045B4D0 has no host storage context: logged, skipped.
       Image tip 0x00425BC0 not hosted. LOSTTOMB_DIAGNOSTIC_FESTIVAL=1 bypasses the
       festival-square gate (mission 1 has none) for screenshots; verified: dialog drawn, hold
       returns to page 11 with "Preparing festival". 0x52 (bg 0x00516080, fg 0x00516210, C in
       festival_window.c, buttons 5C7C58 at 30,30) opens from the festival square info only.
5. [x] 0x4C burial provisions (hosted in windows_advisors.c, burial_dialog_frame):
       4D71C0 case 0x4C draws 0x00520F40 then 0x00537940; the foreground 0x00537A50 runs every
       frame; input: right click -> 7, rows 5C5710 x3 (all 0x0040B3B0, send 0x0040B1F0, back
       0x0040B380), then the arrows 5C5768 at panel +(304,233) (tokens 0x0040B420/0x0040B4B0).
       The monuments rows (5C5798) set D3B198 and open it through 0x0040CD70. Both draws now
       use the window draw operations (panel, sprite, centered, inner panel / text, number,
       border) and are equal in Unicorn 60/60 (contexts MonumentsOverseerBurialGoods
       {Background,Foreground}Context; harness binds *Globals). Send binds the city storage
       withdrawal 0x0045B4D0 (player +0x4860/+0x48F0, cursor +0x2752, pile groups F566BC/
       F57204/F566B4), 0x004EA930, the four tomb progress methods (scene royal_tombs) and
       0x004DEA50 = pharaoh_map_refresh_all_tiles. The royal tomb map image 0x005468D0 is
       bound per tomb kind (burial_tomb_update_map): query 0x00545760/0x00558C00/0x00555EA0/
       0x0054F490 and workers idle 0x00547BA0 through pharaoh_royal_tomb_bind_image_query,
       overlay E94E0C, rock variant 0x00475FD0 on the surface grids. The tomb objects
       (0x006F9320, 0x006F5648, 0x006DE9E0, 0x006E9188) keep the special part at +0x50,
       stored by their constructors 0x0054314B/0x00556837/0x0054FF57/0x00548147: 166, 10,
       436 and 31; the idle flag (+0x54) is host state. The four queries and the rock
       variant are equal in Unicorn 60/60 (spec ecx = tomb object, its vtable in memory).
       0x005468D0 is equal in Unicorn 38/38 (22 both fault; callbacks bound by member
       name, ecx = tomb object); the idle query 0x00547BA0 returns a logical byte (its
       caller masks AL) and is equal 60/60 with its two virtual slots trapped. Not seen in game yet (needs a built royal tomb).
       Verified with the diagnostic mouse in mission 10 (stepped pyramid, Overseers row 13 at
       200,276 after a hover; first row at 492,222): 0 stored opens popup 0x1E "Not Enough
       Goods!"; LOSTTOMB_DIAGNOSTIC_STORED=500 stores 500 of every resource first, then the row
       opens window 0x4C ("Dispatch Burial Provisions"), two increase clicks show 200 and
       "Click to Dispatch" returns to 7 with Pottery 1000 -> 800.
6. [x] 0x50 god help: 0x00538850 alone over the page (no 0x00520F40, no foreground);
       `pharaoh_windows_city_ui_draw_god_help`; opened by 0x0040D1A0 from the religion god rows
       5C59E8; right click -> 7. Verified (Ra text, back to page 11). The mission runtime no
       longer lets begin_frame draw the city sidebar background on advisor-owned windows.
7. [x] 0x4F summary advice: 0x00538050 alone over the page = `pharaoh_city_summary_advice_live`
       (city_summary_live.c; food 0x00447530 = pharaoh_city_food_supply_query, flood 0x004BD590,
       requests 0x0044BAF0/0x0044D4C0, invasion 0x00446610); opened by 0x0040D130 from the
       summary rows 5C5878; right click -> 7; advisor button table 5F78F0 (0x0040A0E0 opens the
       advisor; record 0's message help 0x004E2360 is logged) gated by 6FDC88; image tip
       0x00425BC0 not hosted. Verified (Employment advice).
8. [x] 0x28 resource settings: bg 0x00520EA0 + 0x0055A0E0 + 0x0055AD30 (C resource_settings_live.c,
       no parameter is read), fg 0x0055AD30 + image buttons 6035E0 (help 0x00559DE0 logged, back
       0x00559E00) + arrows 6035B0/603580 by trade mode; rows 6034E0/603520/603540/603560
       (0x005598A0, 0x00559A60, 0x00559B50, 0x00559D70; arrows 0x00559CD0 with 0x00559C60) in
       window_state_actions.c. Opener 0x00559820 with 0x005599C0. New cells: 60598C, focus
       7056C4/7056C0; industry 78D6DC/78D64C via saved symbols; 775810 = scene export_keep with
       init step 0x00443330. The 0x00538CD0 warnings (no sellers/buyers) are logged (no host
       message box). Verified: Game meat dialog over the list, stockpile toggle.
9. [~] World map (window 0x14) hosted in `windows_advisors.c` (world_map_*): the commerce
       button 0x00559890 runs `pharaoh_editor_city_enter` (0x00409FA0, warning 0xD and the
       tutorial path bound to the simulation's warnings/tutorial and D3B17C = city messages'
       previous_window). Background 0x0052D4D0 on redraw; foreground map 0x0052F8B0 (clip on
       the host sprite clip; view/scroll cells are the image draw crop, so 0x0053E590 crops the
       background 0x00F56DB4 as the original), frame, city name 0x0052D940, image buttons
       5C7CE8/5C7D10/5C7D38. Input: edge scroll 0x00442730 by 0x004CF660, pick 0x00407A10,
       right press clears, right release 0x00409520 (to the city), help 0x00409510 (message
       0x20), commerce button 0x0040A0E0 (advisor 6). 0x00444920 corrected (stride 0x6A) as
       WorldMapGetCityForObject. The animation update 0x0040F270 now runs at frame start for
       every window (0x004D6B60 order). Verified in mission 10: map, scroll, Abu selected with
       its trade panel, help dialog and back, commerce button, right-click exit.
       Open trade route: 0x00409490 asks through popup 0x004264D0, 0x004022D0 pays
       (0x004E9680), opens the city, refreshes the build menu (0x00404350/0x004051A0) and
       continues to window 0x26 (WindowTradeRouteOpened: 0x00525B90 panel, buttons 5C7D60
       commerce overseer / back to the map 0x00409530). Verified: Abu route opened, its path
       drawn and the Sold/Bought panel shown. The map clip is the image draw clip.
       Mouse help is hosted for the advisor-owned windows: the input prefix of 0x004D8310
       clears 7056B8/7056B0, tips 0x00425BC0 mark the map buttons 10/11/12 and the window 7
       tabs 10.. and help 25, then the hover 0x004C8750, the text box 0x004CABD0 (kind 0) and
       the commit 0x004CA930 run after the input. Verified in mission 10: "Display the
       relevant help page for this panel", "Grain" over Abu's sell row, "Visit your Overseer
       of the Workers" on a tab. The map no longer forces E38DCA every frame (4D7AD2 sets only
       E38DC9). The city (window 1) hover runs after its foreground ("Build Housing" on the
       sidebar) and in the building info (9, "Display the relevant help page for this panel"
       over its new help button). The overlay help 0x004C9750 and its composed panel (kind 1)
       run over the drawn overlays (Desirability and Water help verified in mission 10).
       The overlay menu (window 8) is hosted: pharaoh_windows_city_ui_overlay_menu_input runs
       the input 0x004D8C00 (right press E38DF7 returns to window 1; rows 0x005C2BF0 at
       sidebar_x-170, popup_y+32; the step 0x00409E40; submenu rows 0x005C2D08 at
       sidebar_x-348) and draw_overlay_menu the draw 0x005208F0 over the city render. The
       actions 0x00409DA0/0x00409E00 are complete C (city_ingame_dispatch.c); their tail
       0x00547A60 is skipped (no tomb contexts). Verified in mission 10: the ten rows, the
       Administration submenu (Tax income .. Magistrate) and the Desirability pick (overlay
       27, window 8 -> 1). The overlay passes are bound: the ground cases of 0x004316F0
       and the top pass 0x00439F10 run over PharaohOverlayTileContext with the tables
       0x005D0050, 0x005D267C, 0x005D1FF8 and 0x005D25AC (overlay_tiles.c); the sidebar
       caption 0x0051ED30 reads E94E0C and the city UI frame no longer rejects a nonzero
       overlay. Desirability draws, captions "Desirability" and shows its help ("People
       have no strong feelings about this area's desirability"); Normal returns to
       "Overlays". The building columns 0x00435290..0x00435DE0 are complete C over the
       native record 0x007999D8 (overlay_columns.c, dispatcher of 0x0043A64D; Unicorn
       equal 24/24, column draws 0x004361A0/0x00436180 stubbed by call order); Water
       renders in mission 10. Overlay 51 ("Hide cliffs") and the alternate overlay
       draw like 0x00430D30: ground pass 0x004316F0 (0x00432620 per tile) and the normal
       top 0x00436B60(0). The open tomb top 0x00432820 is Unicorn equal but unreachable
       there (only 0x00439F10 calls it, for the modes 0x00430D30 never sends it).
       The panels 2-4 are bound: senate 0x004CB0B0 (current player's record
       +0x2BFC, +0x42CC..+0x42D8, +0x8; "%" 0x005E03FC, " " 0x0057C048), luxury goods
       0x004CB300 (the advisors' 0x00559FC0 context, "," 0x005E0400, window 7 only) and
       walker goods 0x004CA9A0 (walkers on 0x00BCA2C4); the senate panel now reads the
       record through 0x00EA1870/0x00EAAC28 itself. All three are Unicorn equal (60/60,
       mutations of a label, the comma y and the walker text entry detected). Not yet reached in play: mission
       10 has no palace (0x55/0xBB..0xBD), no population and no editor walker 0x24. The help dialog over the map keeps the map: its draw
       now reads D3B140 from the cell 0x004C5BF0 stores (message_parameter).
       The top-info cells follow 0x00406250 in native order (F53DBC read from the third
       cell); a right click on the funds cell opens "Money Display Window" (0x004072C0).
       The city frame publishes its window byte to the host copy E38DDA before the
       dispatch and takes back a window that copy changed to, so dialogs opened from
       it (help, tutorial messages 0x00417AE0) show. The tutorial rule table 0x005794B0
       now carries its message ids (+0x14); mission 10 opens "Innovations" at start.
       Message @G images use 0x0053E590 in game and centre on D3B14C (body width).
       Mission 20 (LOSTTOMB_DIAGNOSTIC_MISSION=20) loads; all 12 advisor pages draw there.
       Campaign scan: 26 of 38 load; 10 11 13 21 22 23 25 26 29 32 34 36 are still rejected
       by the scene factory (another saved mission id, or pre-placed buildings/monuments).
10. [~] Military orders: 0x0040A2F0/0x0040A350/0x0040A390/0x0040A450 are complete C in
        `game/ui/military_overseer_actions.c` (MilitaryOverseer*, Unicorn 4/4 equal) and bound
        per column of table 0x005C4CD0. Hosted: go to (camera, window 1), kingdom service with
        popups 0x24/0x26/0x28, the footer's choose branch (advisor 4 + popup 0x66), return to
        fort through 0x004B6C20 with `pharaoh_windows_simulation_bind_legion_orders` (route
        search, its water line over the search scalars, fighting query, warnings; the binder
        also sets the search grid start from BCA2D8). The footer's dispatch rows now run
        0x0044D520 (status over the event manager, routes 776FB0/7770F0, the travel context)
        and 0x0044C1A0 (events, the host random generator D3B1C4/D3B364, treasury player +0x0C,
        request expenses +0x4758, the legion pools, city +0x2780/+0x2782, force flag +0x498C,
        the city storage withdrawal). The request random was an inline copy of one generator
        advance; 0x0044C1A0 now takes PharaohRandomGeneratorContext and is equal in Unicorn
        48/48 (12 both fault on a random pool index). Mission 20 has no companies, so nothing of this was
        seen in game. The building-info legion orders could reuse the same binder.
11. [~] Navy page 3 (0x00522E10/0x00523BB0) is hosted: the army footer (0x0040A0E0 parameter 3)
        opens it and its footer (parameter 2) goes back. 0x004806C0 runs over a minimal ferry map
        (origin, terrain, road ring tables 0x005CC9E0/0x005CCE98, surface scratch BC9768/BC97C0,
        result D3B4E4/E0). Warship rows of 0x005C4F00: go to 0x0040A560, return 0x0040A5C0,
        kingdom service 0x0040A600 (C in military_overseer_actions.c, Unicorn equal); walker
        byte +2 is now `kingdom_service`. Return to dock 0x004BC670 runs with the legion order
        binder and the same minimal ferry map; Unicorn equal 24/24 (36 both fault), with the
        members it does not read zeroed in the spec. Verified
        in mission 20: "Navy status" with no warships.
12. [ ] Monument go-to 0x0040CF20: switch over building type (0x799A08 + id*0x108, -0xB7, table
        40D0F0/40D0B8) with 0x004F1310, 0x00542AD0 and more; unreachable in mission 1.
13. [ ] Request rows 3..7 0x0040AE10: 0x0044D520 (dispatch result, -6 -> popup 0x62 via
        0x004264D0), clears player+0x466D; the popup can use advisor_popup_open now.
12. [ ] Monument go-to 0x0040CF20 (progress owners per monument kind, camera).

Steps 1-3 done: request rows 0x0040AD00/0x0040AD30/0x0040AD90 open the dialogs; actions are
complete translations in `window_state_actions.c` (`pharaoh_request_*`, including gift
0x0046EDD0 with 0x004E96C0), gift foreground 0x00525720 is `pharaoh_ui_finance_gift_buttons`.
`pharaoh_windows_advisors_owns_window` routes 7/0x2A/0x2C/0x2D/0x2E. Verified: donate
dialog (amount clamps to savings 0), gift dialog (no savings text). Salary: mission 1
has the gate +0x499C clear, so the row does not open it (native behaviour); not seen.
Request rows 3-7 (0x0040AE10 over 0x0044D520) remain logged.

## Options menu and the option windows 0x56/0x0b/0x0c (2026-12-04)

The Options rows opened their windows and the game then froze: `windows_startup_dispatch.c`
ran the mission frame only for windows 1, 2, 3, 6, 7, 9 and the advisor windows, so
0x56 (game options), 0x0b (sound) and 0x0c (speed) got no frame and no input at all.
The gate now also accepts `pharaoh_windows_city_ui_owns_option_window`.

Hosted in `windows_city_ui.c` (`pharaoh_windows_city_ui_options_input`), following the
0x004D8310 branches already translated in `game/ui/input_dispatch_partial.c`: the right
release 0x00E38DF8 returns to window 1; otherwise the generic rows run (0x00426450 then
0x004D6740 for the focus word 0x007056C8, then 0x004261D0), and for 0x0b/0x0c the arrow
squares 0x00425C40 at origin + (208, 60) and origin + (128, 40).

Tables transcribed from the pinned data (Pharaoh.exe sha256 fde7cd65...):
- 0x005C2EB0, 14 rows: twelve at y 116 + 24*i, row 13 at 428, accept at 452; x 144..336,
  parameter i + 1; left callbacks 0x00402CC0 and 0x004EA760.
- 0x005C3070, 6 rows: four channels at y 162 + 30*i (x 64..288, 0x00403060), accept
  0x004EA760, cancel 0x00402F70.
- 0x005C3038, 2 rows: accept 0x004EA760, cancel 0x004032F0.
- 0x005C8DF8, 8 squares: per value a down arrow (x 112, image 18, parameter 1) and an up
  arrow (x 136, image 16, parameter 0) at y 100 + 30*i; 0x00403130/0x004031A0/0x00403210/
  0x00403270.
- 0x005C8D98, 4 squares: 0x00403320 at y 100, 0x00403390 at y 136.
- 0x005C8EE8, 2 squares: 0x00402E50; drawn by 0x00531BE0 but window 0x45 has no host
  input (it is not reachable from the top menu).

Every callback runs through `pharaoh_windows_menu_state_invoke_option`, which uses the
same sync_in/sync_out pair as the dropdown rows, so the window byte, the redraw request
and the keep-open latch stay on the live cells. An unmapped token is logged once.

Fixed on the way: the option draws wrote 0x32 (REDRAW_TICKS) through four aliases of the
window redraw byte 0x00E38DCA. Those are the foreground counters 0x00F53F18/0x00F53F4C/
0x00F53F20/0x00F53F1C and now have one host cell each, so the option windows no longer
force a redraw every frame.

Also added: `0x004256A0` over the arrow squares after the 0x0b and 0x0c draws (0x00531EF0
and 0x00531CC0 draw no arrows; the native foreground case does), and a per-row diagnostic
"menu row <owner> window A -> B redraw R keep K" on every invoked menu row and option
control, which is how this was verified without screenshots.

Verified in mission 0 (scripted mouse, LOSTTOMB_DIAGNOSTIC_LOG): all eight Options rows
run (sound 0x0b, sound apply 0x0b, speed apply 0x0c, options 0x56, classical names,
speed 0x0c, autosave, pyramid speedup); in 0x0b the music down arrow lowers the volume
80 -> 78, the speech up arrow raises it, the channel row toggles and OK returns to
window 1; in 0x56 an option row toggles and OK returns; in 0x0c both arrows and OK work.
Help > Help (window 5) and an Overseers row still work after the change.

Still open in the top menu: File row 2 (0x00418510 replay) has no owner, because
`pharaoh_mission_replay` needs a host load-game owner (0x004D5100) that does not exist
yet; File > Quit posts the escape key with no in-game confirmation host; the saved-game
dialog's OK (0x00402720) is still unhosted; and the dropdown stays painted behind an
opened dialog because the city repaint 0x004DDDC0 has no owner.

## File row audit (2026-12-04)

Checked with the same per-row log, from the city in mission 0:
- Row 1 Restart (0x004023A0): reaches window 0x30. That is native for entry mode 0
  (0x004CB6A0); the restart slots 0x0078D7B0/A8/A4/A0, 0x006059E8, 0x00BC9694,
  0x00E94E0C/10 are still written to the menu state's own storage, not to the live
  globals, and `reset_mission_records` (0x004D3C40) is still NULL.
- Row 2 Continue/Replay (0x00418510): still the only menu row without an owner.
- Rows 3-5 open the saved-game dialog (window 0x0d) and set the return window to 1.
  Leaving it and selecting a row run on the dispatch's Win32 press latches
  (WM_RBUTTONDOWN/WM_RBUTTONUP), not on the native byte 0x00E38DF8, so the scripted
  diagnostic mouse cannot drive them; this is also why the row scan stops at the first
  of the three. The dialog's OK (0x00402720) is still unhosted.
- Row 6 Quit (0x00402B90) is hosted end to end: it posts WM_KEYDOWN(0x1B), the bootstrap
  routes it to `pharaoh_windows_startup_dispatch_escape` and the group 5 quit
  confirmation opens. The older note that no in-game escape host exists is stale.

So every top-menu row except File 2 now reaches its owner. File 2 and the dialog's OK
both wait on the same missing piece: a host owner for 0x004D5100 (`PharaohSaveLoadLive`)
and 0x004D4E20 (`PharaohScenarioSaveLive`).

## File row 2 hosted: the campaign replay 0x00418510 (2026-12-04)

Every top-menu row now reaches its owner. The globals of 0x00418510 were read out
of the pinned image (Pharaoh.exe sha256 fde7cd65..., bytes 0x00418510..0x00418632)
and each one mapped to a live host cell:

| native | meaning | host cell |
| --- | --- | --- |
| 0x00E38EBC | scenario mode | `host->settings.is_custom_scenario` |
| 0x006059E8 | pending load | the mission runtime's construction tool cell |
| 0x007027B4 | game is replay | the scene's `view.game_is_replay` |
| 0x006FDCB4 | briefing flag | `dispatch->mission_briefing_flag_6fdcb4` (new, no other owner) |
| 0x00605A3C | selection flag | `dispatch->menu_selection_flag_605a3c` |
| 0x006DE515 | selection byte | `dispatch->menu_selection_flag_6de515` |
| 0x00E37078 | custom-map name | `dispatch->file_dialog_alternate_name` |
| 0x00E38DDA / 0x00E38DCA | window / redraw | the refresh cell and the graphics byte |
| 0x005169C0 | save path | `pharaoh_player_directory_path` |

Operations: the file open/close are the dispatch's own, `show_main_menu` is the
host hook and `begin_briefing` is `campaign_menu_begin_briefing`. The two load
owners stay unbound and are logged once each: 0x004D5100 (replay save) and the
custom-map load; their branches leave the running game in place.

Fixed while wiring it: `campaign_menu_begin_briefing` destroyed the mission runtime
in place. The replay row reaches it from inside the mission frame, whose city UI
still holds the scene, so that was a use-after-free (0xC0000005 a few frames later).
The runtime is now released at the top of the next dispatch frame
(`mission_runtime_release_pending`).

Added diagnostics: one line per window change, written at the top of the dispatch
frame because several window branches return before its end; one line when the
briefing runtime is created, when its load fails, and when the briefing is first
drawn.

Verified in mission 0 with one scripted run, reading only the log: Options > sound
settings (0x0b, volume arrow, OK back to 1), Help > Help (window 5, right click
back), Overseers (window 7, right click back), then File > Replay mission:
window 1 -> 4 (the 1000 ms transition) -> 53, the briefing runtime is created, the
mission reloads and the briefing is drawn. That is the native path for a campaign
mission that is not a replay.

Left for the save/load subsystem, not for the menu: 0x004D5100 (`PharaohSaveLoadLive`)
and 0x004D4E20 (`PharaohScenarioSaveLive`) have no host owner, so the dialog's OK
(0x00402720) and the replay row's two load branches do nothing. The mission scene
factory also still accepts only mission 0, so an arbitrary save could not be read
even with those owners bound.

## The city repaint behind a dialog: 0x004DDDC0 (2026-12-04)

Opening a window over the city (the message dialog 0x004C5E60 that Help and the
message rows use) left whatever was on screen underneath it, so the dropdown the
row was picked from stayed painted beside the panel. Native 0x004C5E60 repaints
the city first; the host had no owner for it.

0x004DDDC0 is `pharaoh_city_render_current_view`, and its context belongs to the
mission runtime, not to the city UI that holds the sidebar operations. The city
UI now carries the repaint as a bound hook (`..._bind_city_render`), the mission
runtime binds it to its own `city_render` context on the frame it owns and clears
it in `_destroy`, and `sidebar_ops.draw_city` forwards to it. The editor arm of
`pharaoh_sidebar_draw_background`, the other 0x004DDDC0 call site, is bound by the
same hook; its draw-editor owners are still missing.

The advisor-owned windows return from the mission frame before the city branch
rebuilds the render context, so the dialog repaints from the context the last city
frame left. That is the same data native reads: 0x004DDDC0 snapshots the camera and
the grid origin, which the dialog does not change. Before any city frame has run
the context is unbound; that case draws nothing and is logged once.

Verified with one scripted run in mission 0, Help > Table of Contents: the row
reports `window 1 -> 5`, the dialog draws, no repaint diagnostic is logged, and the
capture shows the city behind the panel with no dropdown left beside it.

Still unbound in that dialog: the scroll thumb 0x004C72B0, the texture 0x00536990,
the phrase formatter 0x00448330 and the request buttons 0x004C5CE0.

## Two more message-dialog owners: 0x00536990 and 0x004C72B0 (2026-12-04)

The dialog the Help rows open reported two unbound leaves. Both already had
complete C owners in the tree; only the host binding was missing.

0x00536990, the panel interior texture, is `pharaoh_panel_pattern_fill_native`.
Native reads its first image from 0x00F5683C, the outer panel group, which is the
city UI's `info_outer` context (group 401), so the fill goes through a new city UI
leaf `..._draw_panel_pattern`. Only the alternate special-image layout calls it, so
this run did not exercise it; it no longer reports.

0x004C72B0, the scroll thumb that closes every dialog draw, is
`pharaoh_ui_draw_slider_thumb`. Its cells:

| native | meaning | host cell |
| --- | --- | --- |
| 0x00D3B134 | scroll maximum | `dialog_scroll` (the dialog's own) |
| 0x00D3B148 / 0x00D3B14C | body height / width blocks | `dialog_body_height` / `_width` |
| 0x00D3B154 / 0x00D3B150 | body origin | `dialog_body_x` / `_y` |
| 0x00F56494 | scrollbar image group | `GROUP(0x00f56494)` |
| 0x00D3B130 | scroll position | `dialog_scroll_position` (new) |
| 0x00D3B12C / 0x00D3B128 | drag override / offset | `dialog_thumb_override` / `_offset` (new) |

The last three are written by the dialog controls 0x004C7340, which the host does
not run, so they hold what native leaves on a freshly opened dialog: position at
the top, no drag. The thumb needs the frame's image draw; without one it reports
once instead of drawing.

Verified in mission 0, Help > Table of Contents: no dialog diagnostic is logged
and the capture shows the thumb at the top of the scrollbar track.

Still unbound in that dialog: the phrase formatter 0x00448330 (needs the phrase
catalogue 0x00784F20 and a token context) and the request buttons 0x004C5CE0.
0x004C5CE0 reads the request mask 0x00D3B186 and the three rect tables 0x005E02C0,
0x005E02DC and 0x005E02F8; the mask has no host writer and the tables are not
transcribed, so the buttons would never draw even if the owner were called. The
whole control layer 0x004C7340 (category buttons, back/dismiss, scroll buttons,
the thumb drag and the link hits) is the real pending piece.

## The message-dialog control layer: 0x004C7340 and 0x004C7770 (2026-12-04)

The dialog the Help rows open drew its page and nothing else: no dismiss button,
no scroll arrows, no category row, and its links did nothing. Both owners were
already complete C (`pharaoh_message_dialog_draw_controls_live` and
`..._handle_controls_live`); the host had never bound them.

Transcribed from the pinned image, 40 bytes a record, every right callback the
empty native RET 0x0051F780:

| native | button | action |
| --- | --- | --- |
| 0x005C7DA8 | back | 0x004C7EE0 |
| 0x005C7DD0 | dismiss | 0x004C7F30 |
| 0x005C7DF8 / 0x005C7E20 | scroll up / down | 0x004C7E90, parameter 0 / 1 |
| 0x005C7E48 | category 0 | 0x004E2360 |
| 0x005C7E70 | extra | 0x004E2380 |
| 0x005C7EC0, EE8, F38, F88, FB0, FD8, 0x005C8050 | categories 1..7 | 0x0040A0E0 |

Native 0x00425990 reads the trigger of the storage after the counted record; for
these one-record tables that is the next table's own trigger, 6 for dismiss and
up and 4 for the rest.

New cells: 0x00D3A6E8 category, 0x00D3B186 request mask, 0x00D3AAE0 history
count with 0x00D3AE04 and 0x00D3AAE4, its 199 pages and scroll positions.
0x00D3B138 is one cell, not two: the draw writes the line count into it and the
link jump and the back button clear it, which is what `drag` names in
`dialog_controls_live.h`.

Bound owners: the dismiss through the hosted close, the scroll arrows over the
same 0x004C7E90 the briefing uses, the scrollbar drag through 0x004C7DB0 on the
live rich text, the links through 0x004C7F70 (the rich text holds them in the
native order, so the rows are a field rename), the category buttons through
0x0040A0E0, which may now run from window 5 because `close_dialog` is bound. The
back button 0x004C7EE0 had no C owner and was recovered from the image
(0x004C7EE0..0x004C7F29): it pops 0x00D3AE04/0x00D3AAE4, clears 0x00D3B138 and
0x00D3B12C and asks for a redraw.

Fixed while wiring it: the body was drawn with 0x00D3B134, the scroll maximum,
as its scrolled-to line. The thumb 0x004C72B0 proves 0x00D3B130 is the position,
so the text had been showing the end of every page.

Verified in mission 0, Help > Table of Contents, reading the log and four
captures: the arrows, thumb and dismiss draw; the down arrow advances the text a
line at a time; a link opens its page and raises the Back button; Back returns to
the contents at its saved scroll; dismiss reports `window 5 -> 1`.

Still unbound there: the phrase formatter 0x00448330, and the category 8 arm
(0x004C5CE0 with the rect tables 0x005E02C0/0x005E02DC/0x005E02F8), which cannot
be reached while 0x00D3B186 has no writer. Both report once.

## The saved-game dialog title and its scripted mouse (2026-12-04)

The window 13 title is now the native one. 0x00532340 draws group 43 at the
dialog mode 0x00D3B1C0, except delete (mode 2), which is entry 6; while the
notice byte 0x00D3B1B3 is non-zero it draws entry 2 in red (0xF800) instead and
decrements the byte one frame at a time.
`pharaoh_windows_startup_host_draw_saved_game_list` takes the mode and the
notice byte and reproduces both arms.

0x00D3B1B3 is not a selection flag, despite the field name in
`pharaoh/ui/file_selector.h`. The only native writer that sets it is the OK
handler 0x004099B0, which stores 100 when the chosen file cannot be opened in
load mode (0x004CE3F0 returns 0); 0x00402980 (scroll), 0x004CDFF0 (list
refresh), 0x0041F870 and 0x00516BB0 (dialog openers) only clear it. The host
has no writer that sets it yet, because the OK 0x00402720 is still unhosted, so
the red notice arm is unreachable for now.

`pharaoh_windows_game_input_diagnostic_mouse_active` lets the startup dispatch
move its own press latches from the native mouse cells when the scripted
diagnostic mouse drives the frame; the Win32 messages the dispatch normally
latches never arrive in that mode. It is diagnostic-only and changes nothing on
the real input path.

Verified over mission 0: File > Load, File > Save and File > Delete each open
window 13 with a different title ("Loading saved game", "Saving your city",
"Delete a file"), and a right click leaves it (`window 13 -> 1`).

Still a difference: 0x00532340 performs no surface clear and draws no group 31
background, so over a game the city should stay behind the panel. The host
draw still paints the main-menu background. Removing it needs the back buffer
to be proven to hold the city frame on the main-menu path too, which is not
established yet.

## The saved-game dialog's OK: 0x00402720 (2026-12-04)

Window 13's buttons come from the pinned image-button table 0x005C79F0, four
36-byte records: cancel (344,335) with parameter 0 and accept (392,335) with
parameter 1, both calling 0x00402720, and the two scroll arrows (464,120) and
(464,300) calling 0x00402980. The host's own rects already matched the two
arrows and the cancel; the accept was missing. 0x004D8310 also runs the
confirm with the parameter forced to 1 when the name field reports Return on
the shared cell 0x00E20998, which is `text_input.return_pressed`.

`pharaoh_file_dialog_confirm` (the complete C of 0x00402720) is now bound on
the startup dispatch. Resolved owners: 0x004CE3A0/0x004CE3C0 (extension),
0x005169C0 (player directory), 0x004CE3F0 (exists, with the media fallback),
0x0055F561 (close sound), 0x004D4D80 (delete, through
`pharaoh_save_delete_refresh`), 0x004CC110/0x004CC160 (text selection) and
0x00538CD0 (the modal the exit box already owns). Still unbound, each
reporting once: the save write 0x004D4E20, the load 0x004D5100 (the replay
row's report is reused) and the campaign profile write 0x0041B8A0.

The native file-path scratch moved to the startup host: `file_path`,
`crt_error`, `media_root`, `directory_reset` and their buffers. These are
single native globals and the mission runtime had the only copy, so the menu
dispatch could not probe a file. The runtime now borrows the host's.
0x007056B8 is the city tooltip's focused id while a game is up, reached
through `pharaoh_windows_city_ui_tooltip_focus_cell`; 0x007056C4, 0x007056C8
and 0x007056C0 have no other host owner yet, so the dispatch holds them, and
so does 0x00E20764, the secondary text cell.

Verified over mission 0: File > Save then accept reaches the write owner and
returns to window 1; File > Load then accept on a name with no file sets the
error notice and keeps the dialog; cancel returns to the previous window.
Delete was not exercised in the harness, because it removes a real save.

## Window 13 draws over the frame behind it (2026-12-04)

0x00532340 clears no surface and draws no group 31 background: it raises the
ui redraw 0x00E38DC9 and starts at the outer panel, so the dialog sits on top
of whatever the previous frame left. The host did both, which is why the city
disappeared behind it. Removed. Verified over mission 0: the city and the
open File menu stay behind the panel.

Two more differences the same decompile showed:
- the row highlight is the hovered row 0x007056C8, not the selected file, so
  the draw takes the hover and a new hover repaints like a requested redraw;
- the line above the list is the live name field 0x00E37100, drawn after the
  four buttons, not the selected list entry.

The row click now runs the native row callback through
`pharaoh_load_save_select_row`, which copies the name into 0x00E37100 and puts
the caret at its end. Without it the field stayed empty and the OK always
built "save\.sav".

Verified over mission 0: selecting the one saved game shows its name in the
field; Delete then accept removes exactly that file (checked on a throwaway
save, with the real one left in place); Load then accept reaches 0x004D5100,
which reports unbound, and returns to the city.

Not verified: the same dialog opened from the main menu. The scripted
diagnostic mouse does not drive window 0x30, so its buttons cannot be pressed
in the harness. The main-menu draw is skipped once the window is 13, and the
refresh never clears the back buffer, so the menu frame should stay behind the
panel the same way the city does, but that is reasoning, not a measurement.

## Top-menu row sweep (2026-12-04)

Every row of all four headers was driven with the scripted diagnostic mouse
over mission 0 and reaches its native owner:

- File: New game (`pharaoh_menu_restart`, 1 -> 48 -> 47 -> 0), Replay mission,
  Load (1 -> 13), Save (1 -> 13), Delete (1 -> 13), Exit game.
- Options: the display and sound rows, `pharaoh_settings_speed_open`
  (1 -> 12), and the four toggles `pharaoh_menu_toggle_classical_names`,
  `pharaoh_menu_toggle_autosave`, `pharaoh_menu_toggle_pyramid_speedup` and
  the tooltip cycle, which keep the dropdown open (keep 1) as the native rows
  do.
- Help: `pharaoh_menu_cycle_tooltips`, `pharaoh_menu_toggle_warnings`, the
  help contents and `pharaoh_menu_about` (1 -> 5).
- Overseers: all twelve rows dispatch 0x0040A0E0 and open window 7, with no
  advisor reporting unbound owners.

What is left is inside the subsystems the rows lead to, not in the menu:
- the saved-game I/O, 0x004D5100 and 0x004D4E20. Their contexts
  (`PharaohSaveLoadLive`, `PharaohScenarioSaveLive`) need the saved-game read
  and initialize contexts, the lowio and compression state, the heap
  allocator, the grid reset, the undo maintenance and the city warning
  context, none of which has a host binding yet. This is the save-format
  subsystem, not menu work, and the replay row's two load branches wait on
  the same owner;
- the campaign profile write 0x0041B8A0;
- the request buttons 0x004C5CE0. 0x004C5BF0 sets their mask 0x00D3B186 from
  the current city message record at 0x00E9524E + 0x30 * 0x00E951E4, and only
  when it opens as a message; the Help path passes zero, so the arm belongs
  to a city request event, not to the top menu;
- the phrase formatter 0x00448330, which needs the catalogue 0x00784F20 that
  nothing loads.

## The overwrite prompt and the profile write (2026-12-04)

The saved-game dialog's OK 0x00402720 reached two arms that had never run.
Native 0x00516A20 builds "save\<player name>.dat" into 0x00EADDA0 from the
name cell 0x00E38E74; it is the campaign-profile path, not the replay path
0x00700998 the caller fills immediately before it, so `confirm_record_path`
now builds that path and `confirm_save_profile` runs the complete
0x0041B8A0 translation `pharaoh_campaign_profile_save` over the campaign
0x006FDD08 and its 12-word tail. Only 0x004D4E20 is still unbound there:
the live record it needs carries the whole CRT lowio write table, which no
host owner provides.

Selecting a row and accepting in save mode now reaches the native overwrite
prompt (5:0x6E "Overwrite existing file?", 5:0x6F, type 4). The nested modal
loop of 0x00538CD0 never runs the game input update, so the scripted
diagnostic mouse could not reach its buttons; `exit_box_run_frame` now takes
the same scripted edges the dispatch frame takes, diagnostics only, and real
input still arrives as the Win32 messages the loop dispatches. Verified in
the running game: Yes writes (0x004D4E20 reports, window 13 -> 1), No keeps
the dialog and writes nothing. The capture hook still lives in the main
frame, so a modal cannot be screenshot.

## The main menu opens the dialog in load mode (2026-12-04)

The main-menu row 0x004CB910 clears 0x00605A3C and 0x006DE515, calls the
dialog entry 0x00402450 and only then writes 0x30 into the return window
0x00D3B1BC. 0x00402450 carries ebx = 1 (set at 0x004024C6), so it writes
mode 1 into 0x00D3B1C0 and return window 1 into 0x00D3B1BC: the main-menu
entry is the same load entry the File row uses, not a separate opener. The
host had hand-rolled the list scan and left the mode at whatever the last
dialog used, so the main menu opened in save mode. It now delegates to the
same host owner, and the caller still overwrites the return window.

Verified in the running game with LOSTTOMB_DIAGNOSTIC_WINDOW=0x30: the third
button ("Load Saved Game") opens window 13, a row click fills the name field
and accepting reaches 0x004D5100 (reported unbound) instead of 0x004D4E20.
The scripted diagnostic mouse does drive window 0x30; the earlier note that
it could not was wrong.

## The saved-game write 0x004D4E20 is bound (2026-12-04)

The File row Save now writes the native format. The pieces were all present
and only the CRT file layer was missing: a new host owner holds the lowio
descriptor table 0x01266960 with its capacity 0x01266A60, the heap globals
0x01266A64..0x01266A7C behind 0x00561B68, and the live records of the
reconstructed open 0x00568EC2, read 0x005660ED and write 0x005664D5. Two of
those globals are not zero after the CRT initializes: the small-block
threshold 0x00604C54 is 0x3F8 in the pinned executable, and the allocator's
cursor 0x01266A6C starts at the header list, not at zero -- left zero,
0x005657BB walks from address 0 and the first open faults.

The 181 write records of the native table 0x005E09A0 are the shapes already
in saved_game_schema.c over the loaded scene's destinations: the table's own
records read {0,0xE38EA8,1,1}, {0,0xE945C0,4,1} and {1,0xB7482C,4,51984},
which match shapes[0], [4] and [7]. Chunk 4 is the version, 5 the chunk
count and 6 the 300-record directory, which the reader binds. The encoder
0x0055BC50 implodes in mode 0x0126519C = 0 over the dictionary 0x00603650 =
0x1000 through the same scratch the reader decodes with. 0x00407F90 was the
tail of the route rebuild 0x004D4720 and is now its own owner.

Verified in the running game: File > Save writes 308,088 bytes to
save\<player>\<name>.sav, version 0xA0, 181 chunks, and the dialog returns
to the city. The file parses to the exact byte -- 147 raw and 34 compressed
chunks, consuming the whole file -- and so do autosave.sav and
autosave_replay.sav written by the original game, with the same counts.
Saving twice in one session works, the second time through the overwrite
prompt.

## The saved-game load 0x004D5100 is bound (2026-12-04)

The File menu's Load Saved Game and the main menu's row now run 0x004D5100
over the loaded scene. PharaohSaveLoadLive needed three things this host had
no owner for.

The grid reset 0x0046FA40 clears 18 grids. Fifteen are saved chunks, so the
runtime resolves them through the native descriptor table 0x005E09A0 instead
of repeating their addresses: 0x00B7482C, 0x00B67D1C, 0x00B4E6FC, 0x00AF598C,
0x00A5D4CC, 0x00AE8E7C, 0x00B350DC, 0x00B285CC, 0x00ADC36C, 0x00ACF85C,
0x00AC2D4C, 0x00AB623C, 0x00A9CC1C, 0x00A9010C and 0x00A509BC. The road
region grids 0x00A76AEC and 0x00A69FDC are the scene's own, and the combat
strength grid 0x00A835FC has no producer in this host, so its cell stays
NULL and 0x0046FA40 skips it rather than writing to address 0. The distance
grid is chunk 144, 0x00A43EAC.

0x00484EE0 runs over 11 image tables, in the clear order 0x005CA658 (water,
48), 0x005CA958 (water auxiliary, 48), 0x005CAC58 (bank, 24), 0x005CB9D8
(terrain 4000, 48), 0x005CBCD8 (terrain 4000 flood, 15), 0x005CBDC8
(elevation auxiliary, 14), 0x005CBEA8 (fault, 17), 0x005CC158 (floodplain,
17), 0x005CC268 (dirt road, 17), 0x005CC378 (paved road, 48) and 0x005CC678
(channel, 16). 0x00475B80 takes its grass base from 0x00F56B54, the cached
first image of sprite group 500, and writes the variant grid 0x00ACF85C that
0x0046FC80 filled. 0x0046FC80's own generator cells are the DWORD ring
0x00D3B1C8 with its index 0x00D3B1C4, the registers 0x00D3B384 and 0x00D3B380
(saved chunks 41 and 42) and the six derived cells 0x00D3B378/74/70 and
0x00D3B36C/68/64; PharaohEventRandomState describes the same cells, so the
two descriptions should become one owner.

The three undo link passes rebuild the storage, ferry and repair queues, so
they need the scene's construction support, the simulation's allocation owner
and 0x0078D790, which is that owner's highest_id. The load reports once and
does nothing when the simulation is not bound.

0x004D5100 opens through the CRT 0x00568EC2, so 0x004D4360 reads its chunks
with the CRT 0x005660ED. The scene's reader is bound to the startup host's
own handle table, which knows nothing of that descriptor, so the external
chunk reader is swapped for the duration of the load and restored after.
Without that swap every chunk read short-counts, the reader sets io_failed
and the city frame stops at status -1.

Verified in the running game: File > Load Saved Game lists the saves, a row
click fills the name field, the tick reads the file (rc 0) and the city
redraws with the loaded map; the File menu opens again afterwards. Tested
both with an original 302,701-byte save and with a 308,088-byte save this
host had just written in the same session.

## The player name 0x00E38E74 is one cell (2026-12-04)

The saved-game dialog listed the root save\ while the write went to the
player's own folder. 0x005169C0 builds "save\<name>" into 0x00EADEA4 and
0x00516A20 builds "save\<name>.dat" into 0x00EADDA0; both read the prefix
0x005E0494 and append the name at 0x00E38E74, which is the settings record
0x00E38E58 + 0x1C. This host had a second copy of that name in the
player-selection state, left empty whenever the selection screen was not
used, so every dialog path built "save\" and listed the root.

The selection state now points at that one cell instead of owning a copy.
Verified in the running game: Load Saved Game lists the player's own saves
(autosave, autosave replay), loading autosave brings up its city with its own
treasury and date, Save writes 308,082 bytes into the player's folder through
the overwrite prompt and the file still parses to the exact byte.

Still open: a save from another mission renders with wrong terrain and
minimap, because this host supports only mission 0 scenes; the custom-map
load and the short save 0x004D5520 remain unbound.

## The soldier-strength grid 0x00A835FC has its cell (2026-12-04)

0x0046FA40 clears eighteen grids and the host had no cell for 0x00A835FC, so
that one was passed as NULL and skipped. Its producer is 0x004BA090, which
the host already translates as pharaoh_update_soldier_strength; only the grid
was missing. It is not a saved chunk, so the scene now owns it next to the
road regions, the reset clears all eighteen as the original does without a
NULL check, and the debug grid values carry it instead of NULL, which is what
debug selector 23 reads. Binding it to the military subsystem needs an enemy
query context, which this host does not build at all.

The replay row's custom-map branch runs only when 0x00E38E58 + 0x60
(is_custom_scenario) is non-zero. This host rejects custom scenes in the
scene guard, so that branch is unreachable here and binding it means custom
scenario support, not menu work. Driven in the running game, the Replay row
takes the native briefing branch (1 -> 4 -> 53) because the replay byte
0x007027B4 is zero on a fresh mission.

## Top-menu row sweep, re-run after the save/load work (2026-12-04)

All 31 rows were driven again with the scripted diagnostic mouse over mission
0, on the build that carries the saved-game write and load, the single player
name cell and the soldier-strength grid. Every row reaches its native owner
and no row reports an unbound member.

- File (header x 20): pharaoh_menu_restart 1 -> 48, 418510 replay 1 -> 4,
  402450 load 1 -> 13, 402540 save 1 -> 13, 402630 delete 1 -> 13,
  pharaoh_menu_request_escape 1 -> 1.
- Options (x 80): pharaoh_settings_sound_open 1 -> 11,
  pharaoh_settings_sound_apply 1 -> 11, pharaoh_settings_speed_apply 1 -> 12,
  pharaoh_settings_options_open 1 -> 86, pharaoh_settings_speed_open 1 -> 12,
  and the three toggles classical names, autosave and pyramid speedup, which
  keep the dropdown open (keep 1) as the native rows do.
- Help (x 135): pharaoh_menu_help 1 -> 5, pharaoh_menu_cycle_tooltips and
  pharaoh_menu_toggle_warnings with keep 1, pharaoh_menu_about 1 -> 5.
- Overseers (x 200): all thirteen rows dispatch 0x0040A0E0 and open window 7.

Rows are at y = 36 + (row - 1) * 20 in logical coordinates; the dialog's own
controls are at the 640x480 origin (192,144), so its rows start at screen
(352,272) with a 16-pixel pitch and its cancel and accept sit at (536,479)
and (584,479).

## The three remaining dialog owners are not top-menu rows (2026-12-04)

The record above claimed the phrase formatter 0x00448330 "needs the catalogue
0x00784F20 that nothing loads". That is wrong, and the pinned executable says
what does load it.

0x004482C0 jumps to 0x004482D0, which stores the token table pointer
0x005D2EC8 into the static object 0x00784F34 that 0x00448370 already shares.
0x004482E0 calls 0x004482F0, which constructs the second static object
0x00784F20 with 0x004CBA60 over "EVENTMSG.TXT" (0x005D9A2C) and the id/name
table 0x005D3010, then falls into 0x00448310, which registers the destructor
stub 0x00448320 (0x004CBD70 on 0x00784F20) with the CRT exit list 0x00561953.
0x005D3010 is a table of {id, name} pairs: 0x005D965C is
"PHRASE_egyptian_city_attacked_last_reminder_C" and 0x005D968C its _P twin.
The shipped eventmsg.txt opens with ";REQUESTS,   _P=Pharaoh is requestor,
_C=city itself is requestor", so the catalogue holds the request phrases and
the CRT static initializer, not any menu row, fills it.

0x00448330 itself is now complete C, `pharaoh_event_phrase_format`: it clears
the destination, looks the id up with 0x004CBDB0
(`pharaoh_text_pointer_table_get`) over 0x00784F20 and expands the phrase with
0x004CB980 (`pharaoh_token_expand`) over 0x00784F34. Both callees were already
translated; only the composition was missing. The host still reports once
instead of calling it, because the EVENTMSG.TXT parser 0x004CBA60 has no C
owner and an empty table would format every id to an empty string. The report
now names that parser rather than the formatter.

Its seven native callers are 0x004C5EC8, 0x004C5EFC, 0x004C5F2C, 0x004C6CE1,
0x004C6D11, 0x004C6D41 and 0x004E1C36 - the city request-event dialogs, the
same arm as the request buttons 0x004C5CE0, whose mask 0x00D3B186 the Help
path leaves zero. Verified on the current build: mission 0, Help > Table of
Contents dispatches pharaoh_menu_help, window 1 -> 5 opens and neither the
phrase-table nor the request-button diagnostic is logged.

The short save 0x004D5520 has exactly one native caller, 0x00409A97 inside
0x004099B0, which is gated on 0x00D3B198 == 1 and builds "maps\<name>" from
the prefix 0x0057626C and the editor name buffer 0x00E37078 before choosing
0x004DE600 or 0x004D5520. That is the mission editor's save-map dialog, not
the city top menu; the File menu's Save reaches 0x004D4E20 only.

So all three owners the top-menu goal still listed as open belong to the city
request events and to the map editor. No top-menu row reaches any of them, and
0x004D5520 and 0x00448330 are both complete C waiting for their own hosts.

## Every campaign mission starts, and the top-menu tables re-verified (2026-12-04)

`read_state` and `pharaoh_mission_scene_load_nubt` both rejected
`settings->mission_id != 0`, with the note that the factory "currently owns
the empty mission 0 path". That guard was wider than the evidence. The
campaign branch of 0x005405B0 never uses the scenario name: 0x004D58B0 reads
`mission1.pak`, seeks to the offset its header holds at
`mission_id * 4` and reads the mission's state from there, so every campaign
mission comes out of the same package the mission 0 path already used. The
name reaches only the custom-map branch, which needs `map_exists` and
`setup_new_game` and stays rejected, as does a scene whose buildings are
already placed.

Both guards now admit any campaign mission. Verified with
LOSTTOMB_DIAGNOSTIC_MISSION on the current build: missions 0, 1, 2, 5, 10 and
20 all reach window 1, and the captures show each mission's own terrain and
its own minimap - mission 5 opens on desert at Db 6000, Jan 2850 BC, mission
20 on the green delta at Db 7500, Jan 2465 BC.

Still open in the saved-game load, isolated while testing this: after
0x004D5100 the minimap draws as noise and the city draws the loaded map with
the host mission's terrain images. Loading the same save in mission 0 and in
mission 20 gives two different pictures of one file, so the defect is the
climate-dependent image state, not the chunk read. `pharaoh_saved_game_initialize`
does set `*current_climate = *scenario_climate` and does call
`calculate_lookup`, so what is missing is downstream of that: the terrain
image tables and the minimap's group first-image cells are not rebuilt for
the loaded climate. That is the next piece, and it is load-path work, not a
menu row.

### The row tables read back from the pinned executable

`windows_city_ui_menu_rows.inc` was generated from the executable; its records
were read again here, independently, at 0x005C8F28 with a 20-byte stride
({WORD relative_y, WORD text_entry, DWORD action, DWORD, DWORD parameter}),
and every row matches:

- File, 6 rows: 0x004023A0 restart, 0x00418510 replay, 0x00402450 load,
  0x00402540 save, 0x00402630 delete (text entry 6), 0x00402B90 escape
  (text entry 5).
- Options, 8 rows: 0x00402BC0, 0x00402EE0, 0x004032C0, 0x00402BE0 (entry 11),
  0x0040C7D0, 0x00402E30, 0x00403500, 0x00403540 (entry 15).
- Help, 4 rows: 0x004033F0, 0x00403410, 0x00403490 (entry 5), 0x00403400
  (entry 7).
- Overseers, 13 rows: all 0x0040A0E0, with parameters 1, 2, 4, 5, 6, 7, 8, 9,
  10, 11, 12, 13, 14 - the native table skips parameter 3.

Relative y is 0, 20, 40, ... in every table, which is the 20-pixel pitch the
host draws and the sweep clicks. The editor's own four tables (0x005C91A4 and
the three before it, 4/4/3/6 rows) are transcribed as well and remain
deliberately actionless. So all 31 game rows match the original's own data,
row for row, including the two swapped text entries in File and the skipped
advisor parameter.

## The post-load minimap, measured (2026-12-04)

The city terrain after a saved-game load is not wrong after all. The two
pictures that looked like different maps came from the same file: a probe
inside `pharaoh_windows_mission_runtime_load_file` logged the path, the
terrain words, the image ids and the grass base in mission 0 and in mission
20 and every value was identical (`save\Khensthoth\autosave.sav`, terrain
0x04000004 / 0x00080005, grass 14454, grid 226x226, climate 2). The camera
sits at a different tile in each mission, so the two captures show two parts
of one map. Only the minimap is actually wrong.

What the probe did find, at the moment the load returns:

- mission start: visible 95,186..134,268, camera 114,218
- after the load: visible 84,116..153,308, camera 113,214

Those are `PharaohCityViewState.visible_minimum_x/y` and
`visible_maximum_x/y`, which `pharaoh_minimap_draw` tests before drawing a
tile and which `pharaoh_city_view_calculate_map_bounds` writes. For a
226x226 map in a 457x231 projection both rectangles are far too small, so
the rectangle is suspect in both paths, not only after a load; at a mission
start nothing shows it because the minimap happens to fall inside.

Three owners on that path were re-read and are not the defect:

- `pharaoh_city_view_calculate_map_bounds` matches native 0x004DDF90 exactly.
  The native scans a row for x (base 0x00741B84, step +1 DWORD, 230 cells)
  and a column for y (base 0x0070E660, step +0x1CE DWORDs, 228 cells);
  solving the two bases gives projection base 0x0070E494, centre row 228 and
  centre column 115, which is what `PHARAOH_CITY_PROJECTION_CENTER_X/Y` hold.
  The four cells it writes are 0x00E94DD0, 0x00E94DCC, 0x00E94DC8, 0x00E94DC4,
  in the order the C assigns them.
- `pharaoh_city_view_calculate_lookup` has the same shape as the reference
  re-implementation: a lookup entry stays empty where the image grid is below
  the first drawable image, which is `PHARAOH_CITY_VALID_IMAGE_GRID_MINIMUM`.
- the step order inside `pharaoh_saved_game_initialize` already runs
  `PHARAOH_INIT_MAP_TILES` before `calculate_lookup` and the bounds steps.

One host cell is wrong and is recorded here rather than guessed at: the
minimap's `show_all` is `PharaohWindowsCityUi::show_all`, a host byte that
nothing ever writes. Native 0x00775680 is a toggle - 0x004158F7 reads it,
inverts it with SETE and writes it back at 0x00415901, and 0x0043E9ED is the
minimap read - so it is a debug "show everything" switch that starts at zero.
Binding it to a cell the host never sets is not 1:1, but setting it to one
would only hide the rectangle defect, so it stays as it is until the
rectangle itself is understood.

The load now also sets the redraw request, which is what 0x0041861D does with
0x00E38DDA and 0x00E38DCA after its own load. That alone does not repaint the
minimap correctly, which is further evidence that the defect is the
rectangle, not a missing repaint.

Reference used for the comparison: the open re-implementation
`reference/reference`, read only, nothing copied into this tree.

## Load geometry now reaches the surface refresh (2026-12-04)

The missing alias was the host's `PharaohMapTerrainView`: the saved-state
binder initialized its origin/width/height from the incoming chunk, but
`pharaoh_saved_game_initialize` then updated only the separate live geometry
and `PHARAOH_INIT_MAP_GRID`. `PHARAOH_INIT_MAP_TILES` (`0x004DEA50`) therefore
could still regenerate image IDs for the previous mission's rectangle before
`calculate_lookup` and the minimap consumed them.

`PharaohSceneRecords` now retains that surface-map view and its grid step
refreshes origin, width and height from the same live geometry before the
native-order tile refresh. This is a host alias repair, not a replacement for
`0x004DDF90` or the minimap's `show_all` toggle. Release bootstrap and the
clean/window-geometry tests pass. A saved-game visual replay remains required
when the local `save\\Khensthoth\\autosave.sav` fixture is available.

## The minimap repair verified, and all 31 rows swept again (2026-12-04)

The surface-geometry alias repair was measured before it was written, not
guessed. A probe inside `pharaoh_city_view_calculate_lookup` and
`pharaoh_city_view_calculate_map_bounds` recorded, for mission 0 and for the
same saved game loaded over it:

- mission start, an 84x84 map: image grid valid 3703 cells, projected x
  184..272, y 94..137, visible rectangle 95,186..134,268;
- after the load, a 226x226 map, before the repair: valid 5399, the centre
  tile image id 0, visible rectangle 84,116..153,308;
- after the repair: valid 25814, centre image id 14593, projected x 113..343,
  y 58..172, visible rectangle 59,116..170,338.

25814 is the diamond inscribed in the 226 square (2 * 115^2), the same shape
the 84 map gives at 3703 (2 * 42^2), so the rebuilt area is now the whole
loaded map rather than the previous mission's rectangle. An earlier note in
this file read the small rectangle as a defect in
`pharaoh_city_view_calculate_map_bounds`; that was wrong. The scan matches
native 0x004DDF90 exactly, and a mission map really is a diamond much smaller
than the 228 grid. The capture after the fix shows the sidebar minimap filled
with the loaded city's desert, rock and Nile, with the camera rectangle on it.

The whole top menu was then swept once more on this build, all four headers,
31 rows, one process launch each. Every row dispatches to its own window with
no unbound or skipped report: File to 48, 4, 13, 13, 13 and the escape
request; Options to 11, 11, 12, 86, 12 and the three toggles that keep the
menu open; Help to 5 and 5 with the two toggles; all 13 Overseers rows to 7.

What is still not 1:1 is one branch of one row. File row 2, replay
(0x00418510), reaches the custom-scenario arm of 0x005405B0, which needs
0x005409D0 (map exists) and 0x00540A10 (new-game setup). Both already have
complete C - `pharaoh_scenario_map_exists` and
`pharaoh_scenario_new_game_setup` - but neither is bound, and
`PharaohScenarioNewGameSetupContext` wants the whole custom-scenario startup:
player init, invasion reset, walker names, the runtime state reset, the
empire city init and the editor steps. That is a subsystem, not a menu fix,
and the factory keeps rejecting `is_custom_scenario` until it is hosted.

## The custom-scenario arm: the map check is bound, the setup is not (2026-12-04)

Two parts of the custom arm of 0x005405B0 were wrong or missing and are now
right.

The path prefix was empty. 0x005405B0 builds its path from 0x0057626C, whose
bytes are `6d 61 70 73 5c 00` - "maps\\" - and appends the scenario name, so
`PharaohScenarioStartMissionContext.path_prefix` is "maps\\", not "".

`map_exists` is bound. 0x005409D0 is four calls: 0x004CE3A0 strips any
extension, 0x004CBEA0 copies the three bytes at 0x00576274 (`6d 61 70 00`,
"map") into the persistent extension cell 0x00E38AEC, 0x004CE3C0 appends it,
and 0x004CE3F0 probes the file with the media-root fallback. All four have
complete C, and the host already owns the state each needs
(`host->file_path`, `host->file_size`, `host->media_root`,
`host->directory_reset`), so the mission scene now takes a
`PharaohMapFileExistsContext` through its inputs and calls
`pharaoh_scenario_map_exists`. Where that context is NULL the arm stays
rejected exactly as before.

`setup_new_game` is still not bound, and the reason is its size, not a
missing translation. The chain under 0x00540A10 is four levels deep and every
level already has complete C with no live cells bound:

- 0x00540A10 itself: the three victory cells 0x00E38DD9/0x00E38DD8/0x00E38DD7,
  the editor tool 0x006059E8, the player flags 0x00EA624A/0x00EA624B, the name
  cells 0x00E38E74/0x00EA184C/0x00EA186D, then 0x004E7D10, 0x004E7E10 and the
  seventeen reset steps 0x004E1770, 0x00540B50, 0x0040F250, 0x0041D730,
  0x0041DF60, 0x00404330, 0x0046A230, 0x0046B0E0, 0x0046EFB0, 0x0046F120,
  0x0046A260, 0x004B4760, 0x004B8C90, 0x004B58D0, 0x004B8290, 0x004B32A0 and
  0x00451BE0, plus the editor-only arm 0x004DE430, 0x00443EA0, 0x00444720,
  0x00444B10, 0x004BB090 behind 0x00605A3C.
- 0x004DE820 (`pharaoh_scenario_init_custom`): about thirty cells, the empire
  city init and the river, exit and quake coordinates.
- 0x004DE600 (`pharaoh_scenario_load_map`): the directory capture and restore,
  the filename selection, the .map file read itself, twelve final steps, the
  map-point validation, the text draw and the editor centring.

So this is a subsystem binding of roughly sixty to eighty live cells over
four levels, not a menu repair. Nothing in it may be guessed: every cell has
to come out of the executable, and an owner that cannot be resolved stays
NULL. Custom maps are present for the test (`Maps\*.map` in the pinned
install), so the work is verifiable once it is done.

The cells do not all belong to one module, which is the other reason this is
not a menu repair. 0x00E38DD9 and 0x00E38DD8 are `outcome` and `force_win` in
`PharaohSimulationRuntimeGlobals`, and 0x006059E8 is its `outcome_tool`, so
the setup context has to reach the simulation as well as the scene and the
host. Three cells have no owner anywhere yet: 0x00E38DD7 (the cheated-victory
flag), 0x00EA624B (the third player flag) and 0x00EA186D (the name-initialized
flag). Each needs storage justified from the executable before it can be
bound; none may be invented.

### Where the 0x00540A10 binding belongs, and why not in the scene

Tracing the cells settled the question of who should host it, and the answer
is not the mission scene. The simulation runtime already owns several of the
globals 0x00540A10 and its callees touch: 0x00E38DD9 and 0x00E38DD8 are its
`outcome` and `force_win`, 0x006059E8 its `outcome_tool`, 0x0078A634 its
`invasion_search_flag` and 0x005D9A40 its `current_event_index`. Giving the
scene its own cells for those would create a second cell for one native
global, which is exactly what this project forbids. 0x00EA1820 is already
owned too: `scene_records` passes `derived_flag` to
`pharaoh_native_flag_from_byte_004e7e20` with `players[1].native_value_0003`,
the same operation 0x004E7D10 performs.

So the setup context has to be assembled where the simulation globals are
reachable, in `windows_simulation.c`, with the scene's player, building,
walker, formation and ferry views handed to it, and the remaining unowned
cells (0x00E38DD7, 0x00EA624B, 0x00EA186D, 0x00EA186C, the invasion amounts
at 0x00D0562C, the walker-name ids at 0x00D05640 and the four runtime-reset
tables at 0x0078D7A0, 0x0078D5C0, 0x0078D78C, 0x0078D3EC and 0x0078D4B8)
given one cell each there. The players array base is 0x00EA1870, solved from
`ECX*0x49D8 + 0xEA3FE8` for the exit-x field at offset 0x2778 and confirmed
by the treasury at 0x00EA187C.

### On comparing the menu against the original executable

A behavioural comparison of the open dropdowns against the pinned original
cannot be produced under this project's own rules. Driving the original's
menu needs mouse input, and the only mouse injection available here is the
reconstruction's own `LOSTTOMB_DIAGNOSTIC_MOUSE`; computer-control automation
is not allowed. What can be compared is the closed menu bar and anything the
original reaches without input. The row data itself is compared differently
and more strictly: every one of the 31 rows is read back from the original's
own table at 0x005C8F28, which is the executable's own definition of what
each row does.

### The structural obstacle under 0x00540A10

Most of the cells that looked unowned are owned after all - they are saved
chunks, and `pharaoh_saved_scene_native_addresses` lists them. 0x00EA186C is
chunk 29, 0x00D0562C chunk 109, 0x0078D78C chunk 39, 0x0078D7A0 chunk 46,
0x0078D5C0 chunk 125, and the players array 0x00EA1870 is chunk 28. There is
even an address resolver, `native_at_address`, that maps any native address
onto the chunk that contains it.

The obstacle is not ownership, it is shape. Three of the callees take a
native address range as one C array, and our storage splits that range across
separate chunks:

- `pharaoh_scenario_walker_name_init` takes `uint32_t (*name_ids)[41]` for
  0x00D05640..0x00D056E0, but that range is 41 one-DWORD chunks, listed in
  the address table in descending order (chunk 54 is 0x00D056E0, chunk 74 is
  0x00D05690), so our memory order is the reverse of the native one.
- `pharaoh_scenario_runtime_state_reset` takes `words_78d7a0[17]` for
  0x0078D7A0..0x0078D7E0, which is chunks 46, 103, 104, 129, 37, 36, 35, 38
  and 34 - its `[7]` is 0x0078D7BC, the current year, chunk 37.
- `PharaohScenarioInvasionResetContext.invasion_amounts` wants five
  contiguous DWORDs from 0x00D0562C, which are chunks 109, 108, 107, 106 and
  105.

Binding these needs the contexts to hold one pointer per cell, the way
`PharaohScenarioStartMissionContext.tutorial_ready_flags[7]` already does,
rather than a pointer to an array. That is a change to three translated
headers and their call sites, and it has to be done from the address table,
not by assuming the chunks are laid out contiguously - they are not.

That is the real remaining work for the custom-scenario arm, and it is a
structural change in the saved-scene bindings rather than anything about the
menu.

### Where the custom-scenario chain actually bottoms out

Correction to an earlier entry in this file. I reported that six natives under
the custom-scenario chain had no translation and that the .map format reader
had to be reconstructed before the branch could be finished. That was wrong,
and it was wrong because I stopped at the first grep hit - `map_file_load.h`
declares those addresses as callbacks, so the search found the header and I
treated the declaration as the only thing that existed.

Re-checked against the tree, address by address:

- 0x004D4AE0, the .map chunk parser, **is** fully translated, as
  `pharaoh_scenario_state_read` in `game/scenario/scenario_state_read.c`. The
  body carries the comment "Complete typed translation of Pharaoh.exe
  0x004D4AE0" and matches the native step for step: the descriptor-zero read,
  the `validate_header` error trio, `file_version = 0xa0`, the route-sample
  free, the chunk loop from PHARAOH_SCENARIO_CHUNK_FIRST, the route rebuild,
  and the version gates below 0x75, 0x97, 0x76, 0x7d, 0x7f, 0x90, 0x98, 0x99,
  0x9b, 0x9c, 0x9d and 0x9e.
- 0x004BD330, the scenario settings load, is translated in
  `game/simulation/flood_settings.c`.
- 0x004CE2D0 is `pharaoh_file_directory_reset`.
- 0x004F4520, 0x0053D970 and 0x004BC720, the map asset initialization, are
  translated and already bound: they are the steps
  PHARAOH_INIT_MONUMENT_SCRIPTS, PHARAOH_INIT_EXTRA_SCRIPTS and
  PHARAOH_INIT_ENEMY_PROPERTIES, filled in by
  `pharaoh_saved_game_bind_asset_steps` in `game/scenario/scene_asset_bindings.c`
  from `pharaoh_scene_load_extra_library` and
  `pharaoh_scene_initialize_enemy_properties`.

One address in that list really has no owner: 0x004CC560, the text draw the
loader uses to install the map's title and description. It is a leaf of the
UI, not of the format, and the loader works without it.

So the remaining work on the custom-scenario arm is binding, not
reconstruction. The pieces to connect, outermost first, are 0x00540A10
(`setup_new_game`), 0x004DE820 (`init_custom`), 0x004DE600 (`load_map`) and
0x004D5820 (`pharaoh_map_file_load`), after which `replay_load_custom_map` in
`windows_startup_dispatch.c` stops logging "replay custom-map load unbound".
The per-cell pointer conversion recorded in the previous section was the real
obstacle under 0x00540A10, and that is done.

### The custom-scenario chain, address by address

All four levels are translated. What is missing is the host binding, and the
evidence for it is now complete, so the wiring is mechanical. Read from the
pinned executable, not inferred.

0x004D5820, `pharaoh_map_file_load`. Four cells and five callees:

- selected_environment  WORD 0x007848DC (read with MOVSX)
- current_map_environment DWORD 0x00784F10
- rating_update_enabled  0x00605A3C, the editor flag
- stored_monument_rating DWORD 0x00784C2C
- restore_application_directory 0x004CE2D0 = `pharaoh_file_directory_reset`
- load_scenario_settings 0x004BD330 over ECX = 0x00D38360, the floodplain
  settings, which the scene already holds as `view.floodplain_settings`
- parse_map_file 0x004D4AE0 = `pharaoh_scenario_state_read`
- initialize_map_assets 0x004F4520, 0x0053D970, 0x004BC720 = the bound steps
  PHARAOH_INIT_MONUMENT_SCRIPTS, PHARAOH_INIT_EXTRA_SCRIPTS,
  PHARAOH_INIT_ENEMY_PROPERTIES
- calculate_monument_rating 0x004F78A0(1) through the CRT cast 0x0056133C,
  which is `monument_rating_value` in `rating_updates.h`

0x004DE600, `pharaoh_scenario_load_map`. Every field resolved:

- reset_before_load 0x0046FA40 = `pharaoh_map_grids_clear_all`
- directory_buffer 0x00E37078; directory_capture 0x004CE3A0;
  select_filename 0x004CBEA0 with filename_source 0x00576274 ("map") and
  selected_filename 0x00E38AEC; directory_restore 0x004CE3C0
- path_prefix 0x0057626C = "maps\\"
- load_map_file 0x004D5820 with mode 0
- after_file_load 0x00444A80
- scenario_coordinates 0x00784904, four DWORDs; active_coordinates
  0x00BCA2D0, four DWORDs
- initialize_map_position 0x0046F7B0 = PHARAOH_INIT_MAP_GRID
- the point loop runs ESI from 0x00784BE0 to 0x00784C00 in steps of two, so
  point_count is 16, point_y is 0x00784BE0 and point_x is 0x00784BC0;
  map_origin_x 0x00BCA2E8, map_origin_y 0x00BCA2EC;
  valid_map_point 0x0046F930, translated in `game/map/terrain_queries.c`
- draw_text 0x004CC560 with title 0x00784914 at (24,280) in group 5 and
  description 0x00784954 at (500,400) in group 6, colour from 0x00F56F84.
  0x004CC560 is the one address in this chain with no C owner
- set_scenario_id 0x00430530 with scenario_id 0x00E94E04
- editor_mode 0x00605A3C; editor_prepare 0x004BB090; editor_bounds the four
  WORDs at 0x00784C8C; editor_center 0x004BBD40 = `set_river_entry`
- final_steps, in order: 0x004BBC10 `pharaoh_flood_spawn_walkers`,
  0x004BB3F0 `pharaoh_herds_initialize_live`, 0x004D5980
  `pharaoh_map_load_reset_live`, 0x004DEA50 PHARAOH_INIT_MAP_TILES,
  0x0046D480 `pharaoh_native_settlements_build`, 0x004DDF90
  PHARAOH_INIT_MAP_BOUNDS, 0x004DE080 PHARAOH_INIT_CAMERA_BOUNDS, 0x00517A20
  PHARAOH_INIT_ROUTE_RESET, 0x005178B0 PHARAOH_INIT_WATER_ROUTES, 0x00517370
  PHARAOH_INIT_CITIZEN_ROUTES, 0x00517660 PHARAOH_INIT_NONCITIZEN_ROUTES,
  0x005178E0 PHARAOH_INIT_WALL_ROUTES

Nine of those twelve are PHARAOH_INIT_* steps the scene already runs through
`pharaoh_mission_scene_run_init_step`. Four are translated functions with no
call site yet, so each needs its own context built first:
`pharaoh_flood_spawn_walkers`, `pharaoh_herds_initialize_live`,
`pharaoh_map_load_reset_live` and `pharaoh_native_settlements_build`.

### Why this is not wired yet, and the guard that stands in

`pharaoh_scenario_load_map` dereferences every field of its context without a
NULL check, as the native does, and so do the two levels above it. Binding
one level and leaving the next unbound is not a smaller version of the work:
0x00540A10 would run its seventeen resets and the invasion and walker-name
clears, and then not load the map, leaving the city half reset. That is worse
than refusing to enter.

So the whole chain binds at once or not at all, and the remaining work is:

- four contexts for the call sites above
- `PharaohScenarioInitCustomContext`, about thirty fields, including the
  player array at 0x00EA1870 (stride 0x49D8) and `empire_city_init`
- `PharaohScenarioNewGameSetupContext`, seventeen step slots and four
  sub-contexts, whose 178 cells the per-cell pointer conversion recorded above
  now resolves through `pharaoh_saved_scene_native_address`
- the split across host modules: the victory cells 0x00E38DD9, 0x00E38DD8 and
  0x00E38DD7, the editor tool 0x006059E8, 0x0078A634 and 0x005D9A40 belong to
  `windows_simulation.c`, while `load_map` needs the scene geometry and file
  IO that `windows_mission_runtime.c` owns. One native function spans both, so
  the simulation needs to call into the runtime for its last step.

Until that lands, `pharaoh_scenario_start_mission` guards the call. An unbound
`setup_new_game` was a NULL call waiting for the first custom scenario; it now
takes the same exit as a missing map file - window 1 and a redraw - so the
replay row leaves the loaded game standing instead of crashing. The campaign
arm, which is what every shipped mission uses, is bound and verified.

### What sits between the replay row and that chain

Correction to the note that stood here. I wrote that the replay row reaches
0x005405B0 only through window 4, a "replay confirm" dialog that the host does
not handle. Both halves were wrong.

Window 4 is not a dialog. 0x00418510 (`pharaoh_mission_replay` in
`game/scenario/campaign_continue.c`) has three arms:

- campaign, not a replay: clear 0x006FDCB4 and call 0x004181E0
  (`pharaoh_campaign_begin_briefing`), which starts the timed transition -
  `pharaoh_timed_window_transition_start` writes window 4 and stores 0x35, the
  briefing, as the next window. That is the "window 1 -> 4" the sweep logs,
  and it is the native behaviour.
- campaign replay (0x007027B4 == 1): open autosave_replay.sav from the player
  directory and load it, or fall back to the main menu.
- custom scenario (0x00E38EBC != 0): clear the replay flag and call the
  custom-map load directly with mode 0, then window 1 and a redraw.

So the custom arm is not behind any dialog. It reaches the host as
`replay_load_custom_map` in `windows_startup_dispatch.c` as soon as a custom
scenario is the loaded game, and that is the call that still logs "replay
custom-map load unbound". The binding work recorded above is the whole of
what is missing; nothing has to be hosted in front of it.

File rows 1 to 6 still report 48, 4, 13, 13, 13 and the escape request after
the guard went in, unchanged from the full 31-row sweep.

### Every native under the custom-scenario chain has an owner

Two more corrections, both from grepping for an address that the translation
does not carry in its comment:

- 0x004CC560 is `pharaoh_text_input_field_initialize` in
  `game/runtime/text_input_state.c`. Its stack order is (field, buffer,
  max_length, width, restrict_punctuation, font), and the C writes the same
  cells as the native. The load_map context calls its arguments "x" and "y";
  they are the field's maximum length and width.
- 0x00540B50 is `pharaoh_game_state_initialize` in
  `game/runtime/game_state_initialization.c`. Its children are 0x00481F20
  (`pharaoh_map_ring_initialize`), 0x00430530 (the orientation lookup),
  0x004DDEC0 or 0x004DDF20 by 0x00F53F78 (viewport without or with the
  sidebar), 0x004DDF90, 0x004DE080, 0x004CDD60, six 0x004CC560 fields and
  0x004E2AB0 (`pharaoh_city_warning_clear_all`). Nothing in the host calls it:
  startup binds 0x004CDD60 and two of the text fields by hand
  (`windows_startup_host.c` and `windows_startup_dispatch.c` say so), and
  0x00540A10 runs it as its second reset step.

Both files now carry their native address. `pharaoh_game_state_initialize`
also had the structural problem recorded for 0x00540A10: it took the eight
globals it clears (0x00E38DD9, 0x00E38E50, 0x00E38E54, 0x0078D7DC, 0x0078D7D8,
0x0078D7D4, 0x00E94E04, 0x00BCA2E0) as values in one record, although they
belong to different owners here. They are now one pointer per cell. It had no
callers, so nothing else changed.

So the chain is binding all the way down. A storage probe run against the
live scene (63 native globals of the chain, each passed to
`pharaoh_saved_scene_native_address` with its native width) found 46 of them
in saved chunks. The 17 that are not, and where each one lives:

- 0x00E38DD9, 0x00E38DD8, 0x00E38DD7, 0x006059E8, 0x0078A634, 0x005D9A40:
  `PharaohSimulationRuntimeGlobals` in `windows_simulation.c`
- 0x00EA1820: `derived_flag` in the scene records
- 0x00BCA2D0 (four DWORDs), 0x00BCA2E8, 0x00BCA2EC: the scene geometry
- 0x00E38AEC: `host->file_path.extension`
- 0x00F56F84: the font id of sprite group 634
- 0x00604950: the CRT seed, `pharaoh_mission_scene_random`
- 0x00605A3C: the editor flag
- 0x00784F10: the current climate, which follows chunk 75 (0x007848D8, 0x638
  bytes) and is not saved; 0x004D5820 and 0x004DE820 both write it from the
  WORD at 0x007848DC
- 0x0078D3EC and 0x0078D4B8, the two 51-DWORD tables 0x00451BE0 clears

The probe also showed a second cell for 0x00E37078. The saved scene carries
it as chunk 129, and the dispatch keeps its own 64-byte
`file_dialog_alternate_name` for the same address, used by the load dialog
and the replay row. While a mission is loaded only the chunk is the native
cell; the binding has to use it.

### First batch: the `.map` reader over the live scene (2026-12-05)

`game/platform/windows_custom_scenario.c` binds 0x004D5820 (map file) and
0x004D4AE0 (state read) over the scene's own storage and saved-game reader,
so every chunk lands in the cell the saved-game load writes. The descriptor
table 0x005E17D8 maps the 24 `.map` entries onto saved chunks 4..144; the
upgrades are the reader's own (0x004D17E0, 0x004BD330, 0x004D32D0,
0x004D3D80, 0x004D40C0, 0x004D19E0, 0x004D4080, 0x004D40A0, 0x004D1A70).
The file goes through the CRT `_open` 0x00568EAB / `_close` 0x005647EB and
the live descriptor read, not CreateFileA. 0x00784F10 (current climate) is
not a saved cell, so this unit owns it. The monument rating 0x004F78A0 is
unbound and logs once; it only runs in the editor (0x00605A3C == 1).

Nothing creates the unit yet: the chain stays behind the guard in
`scenario_start_mission.c` until 0x004DE600, 0x004DE820 and 0x00540A10 are
bound too.

### Second batch: the custom map load 0x004DE600 (2026-12-05)

`pharaoh_windows_custom_scenario_load_map` binds 0x004DE600. Its twelve
final steps run through their owners: the scene runs 0x004D5980
(`pharaoh_mission_scene_map_load_reset`) and the nine init steps
(0x004DEA50, 0x004DDF90, 0x004DE080, 0x00517A20, 0x005178B0, 0x00517370,
0x00517660, 0x005178E0, plus 0x0046F7B0 before the point checks); the
simulation runs 0x004BBC10, 0x004BB3F0, 0x0046D480 and 0x004860D0
(`pharaoh_windows_simulation_map_load_step`). An unbound step logs its
address once and is skipped.

- 0x00784F10 is the scene's `current_climate`; the first batch's private
  copy is gone.
- The herd rules 0x005E4C20/0x005E4CB0 and offsets 0x005CD978 were read from
  the pinned EXE; 0x005CDB78 is the simulation's `animal_spots`.
- 0x00482A90/0x00482B50 (flag and unflag the square in grid 0x00B67D1C) are
  translated in the simulation, over its scan cells 0x00D3B4E0/E4, 0x00BC9768.
- The distance scratch 0x00D3B4FC/F8 stays with the construction unit and is
  lent to 0x0046D480.
- The event reset 0x00448A90 is written against `PharaohEventRandomState`;
  the host generator is copied into it after 0x004860D0 and back after
  0x004D5980.
- 0x00444A80 runs over the empire objects through the existing 0x00444A00,
  0x00443000, 0x00443040 and 0x00444A40 translations.
- Still not created: the runtime must supply `reset_grids` (its 0x0046FA40
  context) and 0x00E37078 has two cells (storage chunk 129, dispatch
  `file_dialog_alternate_name`); both are batch five.

### Third batch: the custom-scenario init 0x004DE820 (2026-12-05)

`pharaoh_windows_custom_scenario_init` binds 0x004DE820 over storage cells,
the scene's start context (0x005D1960 percentages, 0x00EAAC28 player) and
three new owners:

- 0x004BBD40 runs for every custom map outside the editor (the first-batch
  note that it is editor-only was wrong: only 0x004DE600's call is). It is
  `pharaoh_windows_simulation_set_river_entry`, with the current walker
  0x00D056F8 and scenario flag 0x00784CB1.
- 0x00442800 gets its constants 0x005D2A10..0x005D2A20 = {1200, 1600, 16,
  16, 130} from the pinned EXE and the window size 0x00E38D9C/0x00E38D98
  from the host graphics.
- The difficulty 0x00E39080 is read from the host settings, as 0x005405B0
  does; the saved chunk with that address is the loaded game's copy.
- Fixed in passing: 0x004E7D10 stores a WORD at 0x00EA186C (0x004E7D30);
  `PharaohScenarioPlayerInitContext.word_00ea186c` was a DWORD.

### Fourth and fifth batches: the setup 0x00540A10, wired and run (2026-12-05)

`pharaoh_windows_custom_scenario_setup` runs `pharaoh_scenario_new_game_setup`
over the live cells, and the replay row's custom arm now reaches it:
`replay_load_custom_map` calls
`pharaoh_windows_mission_runtime_start_custom_map`, which binds
`setup_new_game` and enters `pharaoh_scenario_start_mission` (0x005405B0).

- Cells the custom-scenario unit owns because nothing else did: the
  cheated-victory flag 0x00E38DD7, the tables 0x00605A6C and 0x00605B38 (51
  DWORDs each) and 0x0070A8DC (1140), the ten ship records 0x009783D8, the
  walker sequence 0x00BCD5F4, the cheat text 0x007027EC and the warning
  positions 0x005E44A8 ({300, 30 + 25 * i}).
- 0x00E37078 is one cell: the replay row reads the storage chunk through
  `pharaoh_windows_mission_runtime_map_name_cell` and falls back to the
  dispatch's copy only when the runtime has no scene.
- 0x00605A3C has three host names; the scene view's `event_54_suppress_flood`
  is the live one and is the editor flag this chain reads.
- Text field 1 of 0x00540B50 is 0x00E38E74, the settings record's
  `player_name`, bound directly; field 2 is 0x00E37100, the dispatch's dialog
  name, read when setup runs because the dispatch binds it after this unit.
- 0x0078D5C8/5CC/5DC/5E0 are the simulation's tick-47 counters; the other six
  DWORDs 0x0046A080 clears, 0x0078D7E0 and the tables 0x0078D3EC/0x0078D4B8
  still have no owner, and the reset skips them.
- Fixed: `city_warning_clear` stored x/y/in_use at the wrong offsets (the
  native writes 0x00E94E2A/2C/2E of slot 0x00E94E28).
- Fixed: the 0x004D5980 route cell asked for 60 * 0x6A bytes from 0x0077DE6F,
  past the end of the 61-record city chunk (0x0077F73A); the native's last
  store is 0x0077F6DD, so the cell is 59 * 0x6A + 1 bytes.
- `LOSTTOMB_DIAGNOSTIC_CUSTOM_MAP=<name>` loads a map from `Maps\` after the
  diagnostic mission. Alexandria: map 226x226, start 229, border 2, funds
  12000, year -400, title "An Alexandrian Affair"; the city view shows the
  coast with Db 12000, Jan 400 BC, and no step or cell is reported unbound.
- Still logged, never reached in play: the editor arms 0x004BB090,
  0x004DE430 and 0x00443EA0 (0x00605A3C is never 1) and the monument rating
  0x004F78A0.

### Monument goals rate, and the chain checked in Unicorn (2026-12-05)

- 0x004F78A0 is bound in the ratings (`ratings_monument_value`), so
  missions with monument goals no longer skip the rating step. The scene
  fills the progress owners (`pharaoh_mission_scene_monument_goal_owners`),
  including the 0x004F53D0 context: style 0x005E4EF4, part counts 0x0056F7D8
  and, for style 5, 0x0056F7EC, frontier 0x00EAAC44/0x00EAAF58, complex
  offsets 0x005F5D08, grid start 0x00BCA2D8 and the placement result
  0x00EAAE90 (`missing_type` of the block at 0x00EAAE84). Missions 12/16/20
  give a maximum of 39.97/9.44/13.14 and 0.5 with nothing built. The
  formula and branches match reference's `city_ratings_calculate_monument`.
  Its case 2 is the sphinx stage (0x00EA5BAA of the player, x100/16), which
  the C context still calls `population`.
- The library, caesareum and lighthouse receivers 0x006FD5D8, 0x006FD368 and
  0x006DE548 carry `parts` 2, 2 and 3 (their constructors 0x0040D280,
  0x00416C20 and 0x004E6400); the scene had 0.
- Unicorn: 0x004E2AB0, 0x00451BE0 and 0x004E7D10 match 200/200. 0x00444720
  matches 300/300 after two fixes (store 1 on a nonzero 0x00443000/0x00443040,
  clear trader slots 0..2). 0x004E1770 has no coverage (both sides fault on
  the unannotated context), and the orchestrators 0x004DE600, 0x004DE820 and
  0x00540A10 take step structs the tool cannot model; they are checked by
  the Alexandria run.
- The camera after a custom load is the game-state default 109,218 clamped
  by 0x004DE080, as in reference's `scenario_load_map`; nothing recentres.

### 0x00605A3C is one cell (2026-12-05)

The DWORD had four copies: the dispatch's `menu_selection_flag_605a3c`, the
city messages' `editor_active`, the scene's `suppress_flood` and the city
view's `event_54_suppress_flood`, which `camera_bounds` refreshed from the
scene's. It is not write-once: the front menu's custom-map arm 0x00418051
stores 1 (ECX=1 at 0x00417FF8), and the replay row clears it at 0x004185DE
before 0x005405B0, so the editor arms of the custom chain see 0 there. Other
clears: 0x0041BB96, 0x00418810, 0x004CB81B and 0x004CB91C. The host now owns
`editor_flag_605a3c`; the dispatch, the messages, the simulation and the
scene inputs point at it, and `PharaohCityViewContext.event_54_suppress_flood`
is a pointer (the two camera-bound reads in city_view.c dereference it).
- Runtime: mission 12 reached its first monthly update (month 1, -2600) and
  0x004F78A0 returned 0.5 for the current progress, so the rating stores 0.
- Unicorn: 0x004E1770 matches 200/200 with its context annotated, and the
  library, caesareum and lighthouse progress match every completed case with
  the receiver vtables 0x0056F48C/0x0056F4DC/0x0056F6E8 preset from spec.json
  (the rest fault identically on both sides on random walker indexes).

## Window ids have names (PascalCase)

- `game/include/pharaoh/ui/window_ids.h` names the window byte 0x00E38DDA
  (`WindowCity`, `WindowMainMenu`, `WindowLegionCommand`, ...). Each name
  comes from what the draw/input dispatchers and the native writers do with
  that id. 290 assignments and comparisons and the dispatcher cases use them.
  Ids no code writes (0x04, 0x12, 0x37-0x3A, 0x47, 0x54 ...) stay numeric
  until their native meaning is read.
- New constants use PascalCase names that say what the value is in the game.
  Message ids, resource ids and player-record offsets are next.

## Bulk Unicorn run with the harness fixes

- Harness fixes: the shorthand address regex held a literal backspace, so
  `0x00784C50/54/48` bound only its first cell; a data field now ignores
  `.text` addresses (they name the reading code, e.g. `import` of ship buy
  was bound to code bytes); `xor ecx, ecx` no longer makes a function an ECX
  receiver (resource availability got its argument in ECX); 8 native stack
  slots are kept per trapped call, so a C callback that drops the constant
  arguments is matched as a subsequence; spec `limit` raises the instruction
  budget; results examples now carry the first 8 calls of each side.
- Annotated contexts: calendar view, random generator (0x00D3B364 values,
  pool 0x00D3B1C8/0x00D3B1C4), debt bailout events, request status/travel
  empire tables, ship sell cities, venue ghost layouts, map list draw, the
  GetAsyncKeyState IAT slot of the city hotkey.
- City hotkey 0x0041D110 returns AL (its only caller 0x00414DC9 ignores it),
  so the C returns `uint8_t`.
- Result: 49 equal (earthquakes, ferry scan and hotkey after the reruns),
  21 skipped. The 10 left differ for known reasons:
  - native faults the C guards against: icon row pick 0x00419090 (row out of
    range dereferences NULL), file dialog 0x00402720, city score 0x0041C380
    and mission result 0x0041C600 (CRT faults on random state);
  - stubs that do not write out-parameters: ferry and triple ghost draws
    0x0043D300/0x00441490 draw at the uninitialised Y the native keeps;
  - editor-only, unreachable in play: empire file open/load slot
    0x00443EA0/0x00444270 (one callback models fopen+length+close), event
    edit window 0x0044AAF0;
  - 0x0043D720 paired ghost faults on both sides in every case.
- Second pass: spec `scratch` lets a function run whose message context only
  the stubbed 0x004E0CF0 receives. Storage records are 0x007900B8 (stride
  0xC4). Seven more match: yard import 0x004454D0, ship buy 0x00445980, the
  goods/fertility/building-status overlays 0x00434AA0/0x00434E10/0x00435050/
  0x00435E70 and city debt 0x00452160 (56 equal, 13 skipped).
- Building-status overlay 0x00435E70 now reads the tile footprint
  (0x00B285CC) only after the building's status check, as the native does.
- Still skipped: invasion warning 0x004463C0 (its event query holds function
  pointer typedefs the harness does not trap yet), the day/tick phase steps,
  the game main loop, event-manager construction, map list draw (its button
  layout lives inside 0x00704C00), the city-view ghosts and month events.

## function-map.csv and the step traps

- `function-map.csv` lists every mapped native function (3390 addresses) with
  its C source, translation and verification status and the latest Unicorn
  verdict. Regenerate it with `python -I tools/function_map_csv.py` after a
  Unicorn run; earlier verdicts are kept for functions a run does not cover.
- The harness now models step callbacks (day tick, tick phases): the day tick
  0x00452370 and the tick phase 0x00451C50 match. The water lift, three-tile
  water and editor tool ghosts match with their draw receiver 0x00F55BB0; the
  ferry and triple ghosts match once the stubbed 0x004F0BA0 writes its pixel
  outputs.
- Ferry ghost 0x0043D300 loads the landing tile's building before
  0x00486CF0, as the native does (the second landing still reads it after).

## Message and warning ids have names

- `game/include/pharaoh/ui/message_ids.h` (`PharaohMessageId`, 86 ids): each
  name is the record title in the original Pharaoh_MM.eng, with words from its
  text where titles repeat; untitled event records take the event name from
  Pharaoh_Text.eng. The source is quoted next to every id. reference locale keys
  are not used for ids.
- `warning_ids.h` (`PharaohWarningId`, 147 ids): each is the PascalCase of the
  original Pharaoh_Text.eng group 19 line (id - 2), quoted next to it.
- Still numeric: message ids reached through tables.

## Function names follow reference

- Functions are renamed to Pharaoh: A reference class+method names in
  PascalCase (`ReligionManagerCheckBlessingWrathTrigger`,
  `FloodManagerComputeNextFloodQuality`, `BuildingUpdateRisks`,
  `PopulationManagerProcessImmigration`), matched by behaviour; the native
  address stays in the comment. Renamed so far: god effects and festival,
  flood quality, fire risk and burning ruins, migration. Each rename also
  updates `evidence/function-map.json` and `function-map.csv`.
- Unsure matches keep their old name until the native behaviour is checked
  (fire destruction, dust, workforce, unemployment, canal fill).

## Batch 22: map surface refresh in Unicorn

- `pharaoh_map_refresh_all_tiles` (0x004DEA50) and its 16 children are equal
  in Unicorn (17/17). `PharaohMapSurfaceContext` now names the native cell of
  every field the refresh reaches; the harness binds the geometry copy
  (BCA2D0/BCA2D4, BCA2E8..BCA2FC) through a spec `fields` object and the
  canal/wall pointer union through its first member.
- The root reaches only 2 non-faulting cases out of 60; its children carry the
  coverage. `refresh_canals` needs a 30M instruction limit in the C build.
- Naming to check: the field `fertility` is the 0x00A509BC grid and
  `meadow_value` is 0x00A5D4CC, which other headers call fertility.
