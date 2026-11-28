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

## Snapshot 2026-11-28 (4402 EXE functions)

| state | count |
| --- | ---: |
| owned by clean | 2173 |
| typed C exists, all addressed callees already in clean (`missing_callees=0`) | 1552 (~16k lines) |
| typed C exists, 1+ callees not yet in clean | 83 |
| only wrappers / register frames / raw decompilation -> REA/Ghidra | ~594 |

Sources of the 1552: PH Local `reused/restore/generated/mixed` (1364),
`reused/restore/game/{runtime,functions}` (80), rest scattered.
Excluded as non-translations: evidence pseudocode, tests/fixtures,
`ollama-batch/units/*/original.c`, `restore/src`, `restore-v7`, SEH `Unwind_*`.

Possible missing map entries (C already in clean/game, verify first):
0x004035F0 0x00436310 0x00438E50 0x00441130 0x00493610 0x004EF550 0x004F0D30.

## Batch order

1. Map entries above (cheap).
2. `ready.csv` rows with `missing_callees=0`, grouped by source file/module,
   20-30 per batch: port body to typed clean C (context structs, no
   `Restore*`/`Original*` calls: replace each with the clean owner of that address).
3. The 83 rows with missing callees, after their callees land.
4. ~594 remaining: cached REA decompilation / headless Ghidra
   (`tools/ghidra/ExportTypedPseudocode.java`), outputs to files.

## Per batch (see AGENTS.md)

Implement -> one build -> `tools/migration_workflow.ps1 verify` -> map +
evidence entry -> commit only own files -> push `main`. One batch per fresh session.
