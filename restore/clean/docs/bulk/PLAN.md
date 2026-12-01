# Bulk translation of the remaining 684 functions (2026-11-29)

Four sessions work in parallel in the shared checkout, one per address group:
`g1-0040-0045.csv` (153), `g2-0046-004C.csv` (157), `g3-004D-0055.csv` (218),
`g4-0056-crt.csv` (156). Each list holds address, coverage class, the
Ghidra name and, where it exists, a finished PascalCase body from the old
`restore/` tree (`legacy_file`, `legacy_function`).

## Rules for every group session
- Translate the group's functions into typed clean C, working by branch
  (bottom-up within the group). If a PascalCase body exists, it is the
  base: adapt it onto clean context structs and existing clean owners, and
  check the native details (field offsets, tables, check order, widths) with
  `python -I tools/disasm.py 0xADDR` and `python -I build/coverage/tools/show.py 0xADDR`.
  Otherwise translate from the EXE (offline export, then REA/Ghidra MCP).
  A body that matches the EXE is EXE-derived: no MIT mention.
- Write only new files of your own: `game/<module>/<file>.c`,
  `game/include/pharaoh/<module>/<file>.h`, evidence
  `evidence/bulk-<group>-<topic>-C-20261129.json`. Do not edit
  existing files, `CMakeLists.txt`, `evidence/function-map.json` or NEXT.md.
  When a needed callee belongs to another group or is not in clean yet,
  take it as a callback/host-bound operation in your context struct.
- Record each finished function in `docs/bulk/done-<group>.jsonl` (one JSON
  object per line: address, name, source, header, evidence, callees, origin).
  This is the integration spec for `build/coverage/tools/map_add.py`.
- Compile-check your files on their own (no full build):
  `cl /nologo /std:c11 /W4 /WX /c /I game/include <file.c> /Fo<scratch>`
  from a VS2022 x86 developer prompt
  (`vcvars32.bat` in Program Files (x86)\Microsoft Visual Studio\2022\BuildTools).
- Commit only your own new files with a pathspec
  (`git commit -- <paths>`); on `index.lock`, wait and retry. Do not push.
- Do not touch the old `restore/` tree outside `restore/clean`. Never commit
  `*.rea.json`, screenshots or `status.txt`.
- Finish by reporting: functions done/total, files, and the addresses left.

The root session integrates all groups afterwards (CMake, function map, full
build, verify, push). Codex works only when no group session is running.


## Global ABI access rule (2026-12-01)

- Do not put numeric native addresses or byte offsets directly in runtime integration call sites. Bind saved data through named typed scene views and runtime-only globals through named host-owned fields.
- Keep unavoidable executable-address and record-layout numbers in the central ABI map/type declarations, with source evidence. Consumers use typed fields or named accessors; do not duplicate address literals or `base + 0x...` arithmetic.
- Before replacing an access, verify its chunk/type/width and all aliases against the pinned EXE and current REA evidence. Preserve distinct typed views when native code reads the same bytes with different signedness.
