# Pharaoh clean reconstruction

This is the new dependency-minimal C reconstruction. Original executable
functions live under `game/`; tests and evidence are kept outside production
source. The old `restore/` tree remains an evidence and migration source, but is
not linked by this project.

An implementation enters this project only when it has:

- an original address and executable-derived evidence;
- typed inputs and state instead of absolute process addresses;
- no generated instruction model, register frame, or legacy address macro;
- no call back into the old reconstruction;
- provenance and verification appropriate to the source: focused offline tests
  for newly reconstructed behavior, or strict integration compilation for an
  unchanged translation already confirmed in the previous project.

The project builds a static C library and a Windows bootstrap executable. Itsicon, cursor source files, and version description are compiled directly from`resources/PharaohClean.rc`; no generated resource binary is linked. TheThe Windows bootstrap currently loads settings, creates the DirectDraw window,loads SG3 metadata and the external loading images, reads pre-intro data, andplays the Bink intro. It does not yet run the native frame/window dispatcher orthe Smacker transitions from the startup logo screen to the title menu. Theremaining path is described in [`docs/startup-to-menu.md`](docs/startup-to-menu.md);startup-to-menu is not end-to-end yet. Building does not launch this executableor the original game.

Configure and test with a normal CMake toolchain:

```powershell
cmake -S restore/clean -B restore/clean/build
cmake --build restore/clean/build --config Release
ctest --test-dir restore/clean/build -C Release --output-on-failure
```

To reproduce the Win32 Release bootstrap build with one command, run
`./restore/clean/build.ps1`. It uses the previous project's Visual Studio 2022
Win32 Release configuration and writes
`restore/clean/build/bootstrap-vs2022-win32/Release/LostTomb.exe` and
prints the executable's size and SHA-256 without launching it.

Repeated migration discovery and structural checks are automated by
`tools/migration_workflow.ps1`. `discover` lists unmapped single-owner C
sources while filtering obvious legacy bridges, `plan` emits the exact address
and hash manifest for selected sources, and `verify` audits the map, source
hashes, CMake coverage and clean-source policy. Algorithm translation remains
manual because these structural checks cannot prove behavioral equivalence.

REA's exposed tool catalog is saved in `evidence/rea-tool-catalog.md`. Before
requesting new pseudocode, check `evidence/decompilation-cache-index.json` or
query the cache directly; it currently indexes 3,210 Ghidra bodies, 55 saved
REA pseudocode records and the 4,596-procedure REA inventory:

```powershell
python restore/clean/tools/decompilation_cache.py --address 0x004CF960 --show ghidra
python restore/clean/tools/decompilation_cache.py --address 0x004CF960 --show rea
```

Rebuild the index from saved Evidence without invoking a decompiler:
`python restore/clean/tools/decompilation_cache.py`.

```powershell
./restore/clean/tools/migration_workflow.ps1 discover
./restore/clean/tools/migration_workflow.ps1 plan -Source Source/Level/EventManager/Actions.c
./restore/clean/tools/migration_workflow.ps1 verify
```

The current source/evidence mapping is recorded in
`evidence/function-map.json`. Passing tests establish only the covered logical
contracts, not complete gameplay equivalence.

## Migration status

The clean library currently owns 387 mapped original-address functions. Recent
startup reconstructions include `0x005623FC`, which captures the current
directory into the original 100-byte destination with the native overflow
error behavior, and `0x004149D0`, which selects startup text entries 5,
6 and 7 from group 9 and copies entry 6 to two destinations; `0x0051E930`,
which initializes sidebar clipping positions at supported logical widths; and
`0x0053DB60`, which resets sprite-library buffers, counters and tag limits.
The optional `0x004268C0` startup CDFS probe now has typed drive, filesystem,
disk-space and file endpoints; no CD is required for startup. The
window helper in `game/runtime/application_window.c` preserves the native
single-instance focus path, window-class registration, cursor resource order
and fullscreen creation parameters. `0x004CF960` is now mapped to
`pharaoh_application_window_initialize`, which orders that helper with the
native startup resets, video-player construction and graphics-session begin.
`0x0044EFA0` now loads and parses the native 54-by-36 reason table with the
original filename, row-count prompt and status strings. `0x004CB6A0` now
initializes main-menu availability, checks the selected save, searches
`save\\<directory>\\*.sav` and requests screen `0x30`. The WndProc remains a
separate unresolved callback dependency; these owners are not connected to
the bootstrap.
`0x00541D50` and eight monument part-array constructors now use the existing
typed projection updater with executable-derived counts. `0x004DED50` and
`0x004DEE10` now transform and project the 116 Mausoleum part records through
an explicit typed context. The startup caller remains unmapped.
`0x00539A40` now has the native typed music-manager layout and a direct setter
for its enabled field at offset `0x59A50`; the rest of sound initialization is
still separate. The sound-name table lifecycle at `0x0055DBC0` through
`0x0055DC63` now has typed state and allocator callbacks; this does not
initialize the AIL backend. `0x00539730` now selects a typed music-track range
from population, and `0x00539A50` stores its boundaries. The full music
configuration loader and AIL backend remain separate.
earlier migration notes begin with the second batch, which added 20 functions
covering ring queues, finance, population, religion
and small static objects. The third batch added 20 event reason, message,
resource and classification queries. Both batches reused translated and mapped
C from the old project. The fourth batch added 20 risk and house-service
overlay columns using typed building state and explicit rendering callbacks.
The fifth batch added 28 request, message and monument text-token functions
using explicit state, callbacks and caller-owned buffers. The sixth batch
added 24 event action processors with typed state and external effect
endpoints; its sole Restore wrapper was excluded. The seventh batch added 18
monument stage/work methods and two industry queries. The eighth batch added
20 clean level-editor event actions and rejected seven Restore-backed bodies
from the same previous source. The ninth batch added 30 functions covering
monument tile removal, overlay metrics and columns, military strength/target
queries and terrain panels. The tenth batch added 22 industry building panels behind a typed semantic UI
command endpoint, including farm, producer, workshop and guild state logic.
The eleventh batch added 20 market-selection, house-service, label-rendering
and military-transport functions. One market-storage candidate was rejected
because its old body still used absolute work-table addresses.
The twelfth batch added four gift-response and five political-overseer actions;
native callback addresses were replaced by named popup endpoint kinds.
The thirteenth batch migrated two ship status queries; the fourteenth added
enemy ship escape, sound and target queries with typed map callbacks.
The fifteenth batch added the enemy ship reroute timeout transition.
The thirteenth batch records two typed ship hull and crew status queries.
These batches
received strict integration compilation but no
duplicate behavioral tests. Their prior ownership and address evidence remains
in `metadata/GameCurrentReferenceBindings.json` in the old tree.
