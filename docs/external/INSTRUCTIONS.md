# Translation pack: Pharaoh.exe → typed clean C

Target: the GOG `Pharaoh.exe` (SHA-256
`fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d`, x86, MSVC 6
era). Each function in this pack has to become readable, typed C11 that
behaves exactly like the native code.

## Contents
- `g2-…/`, `g3-…/`, `g4-…/`: one `0xADDRESS.md` per function, plus `index.csv`.
  Each file contains:
  - the offline Ghidra pseudocode, where the `//` lines name the existing
    clean C owner and signature of every callee (`NOT-IN-CLEAN` = no owner
    yet);
  - the complete native disassembly, which is authoritative for widths,
    signedness, field offsets, table addresses, jump tables, check order and
    the calling convention (`ret N`, ECX = thiscall receiver);
  - a legacy PascalCase body, if one exists. It is a verified base: adapt it
    to the clean style, but confirm every detail against the disassembly.
    Earlier ports found real differences, e.g. an optional check that is
    always performed natively, or a wrong field offset.
- `game/`: all current clean headers (record structs such as
  `BuildingTypeRecord` in `building/type_queries.h`,
  `WalkerQueryRecord` in `walker/record_queries.h`, and every owner
  signature).
- `clean_owners.csv`: native address → clean C owner, header and source.
- `examples/`: finished translations in the required style.

## Rules
1. Translate from the native instructions. Ghidra pseudocode is only a
   reading aid and often drops arguments, merges registers or
   mis-attributes globals.
2. No global addresses in the code. Every native global, table and grid is a
   pointer field in a context struct, with the native address as a comment
   (`int32_t *counts; /* 0x0096E644, 27 slots */`). Native static
   constant tables (read-only `.rdata`) may be embedded as `static const`
   arrays, with the address in a comment.
3. Call existing clean owners (see `clean_owners.csv` and the headers) with
   their real signatures. When a callee has no owner (`NOT-IN-CLEAN`) or
   belongs to another function you are not writing, take it as a callback in
   the context or operations struct (for UI drawing: an operations struct
   as in `examples/options_windows.c`).
4. Keep native semantics exactly: integer widths and signedness, wrap-around,
   evaluation and store order (stores to shared state, scratch globals such
   as distance or result globals), re-reads of globals after calls, loop
   bounds and off-by-one quirks, and the full return register when callers
   can use it. Comment any intentional quirk in one line.
5. Use named struct fields where the headers define them. For bytes without
   a name, use a small `memcpy` or byte helper with the hex offset
   (examples show the pattern). Add `_Static_assert` for any layout you
   introduce.
6. Naming: functions, types and enum constants in PascalCase (`FinanceAdvisorChangeTax`,
   `BuildingTypeRecord`, `Firehouse`), fields, parameters and variables in
   camelCase (`taxRate`); no project prefix. Put the native address in
   a comment on the definition or prototype (`/* 0x00456FC0 */`).
7. No `FUN_`, `DAT_`, `Original…`, `Restore…`, inline assembly or casts of
   integer constants to pointers in the code.
8. Functions that cannot be expressed in C (compiler/SEH helpers that
   rewrite `fs:[0]` or the caller's frame, `_chkstk`, `__EH_prolog`) are
   not translated; list them with the reason.
9. C11, MSVC /W4 /WX clean, x86. Include only headers under `game`
   or the C standard library (`<windows.h>` only for OS imports the native
   code calls).

## Output format (per function or per small module)
- `game/<module>/<file>.c` and `game/<module>/<file>.h`
  (new files; group related functions in one module).
- One line per function in `done.jsonl`:
  `{"address":"0x00XXXXXX","name":"ClassMethod…","source":"game/…c","header":"game/…h","callees":["0x…"],"notes":"native facts checked"}`
- Skipped functions: `{"address":"0x…","skipped":"reason"}`.

Return the files as a zip that preserves these paths. The project
integrates, builds and verifies them (CMake, function map, native replay).
