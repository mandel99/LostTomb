# Next work queue (read this instead of PROGRESS.md)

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
| owned by clean | 2178 (72 %) |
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

Done: batch 1 = `game/population/migration.c` (0x00458440, 0x00458950,
0x00458B60, 0x00458D00, 0x004E8F80; commit 49b9c11f). Pattern: module-local
typed record views with `_Static_assert` offsets, context struct, existing
clean callee owners, callbacks only for owners not yet in clean.

Next candidate group: storage/warehouse 0x00456FC0-0x0045E420 and
0x00461B20/0x00461F90 (own translations, see `ready.csv`).

Possible missing map entries (C already in clean/game, verify first):
0x004035F0 0x00436310 0x00438E50 0x00441130 0x00493610 0x004EF550 0x004F0D30.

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
