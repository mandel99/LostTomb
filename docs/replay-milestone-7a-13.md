# Joint native/C replay due (tools/native_cohort): batches 7a..13, 61 functions, not yet replayed
Commits: b6408bd9 8e0a6669 0e246264 (god effects) 09b35f7b (CRT heap) 00f42c1a (pyramid construction)
283d5a44 (flood canals, work camp) fddabb06 (storage source, laborer jobs) 468a5cb6 e1e9c658 (monument laborer checks).
Mechanism (README.md): fixture-<cohort>.c builds the clean contexts on native addresses (PTR macro),
prepare.ps1 -GhidraPid <pid> -Cohort <name> links it against Release pharaoh_game.lib (needs a new
ValidateSet value), run-<cohort>-cohort.py seeds identical memory for native and C and compares AL/EAX,
watched buffers and ordered calls inside the Ghidra JVM agent.
Suggested cohorts (self-contained, few host callbacks): pyramid construction (8, 0x004EE5D0..0x004F3890),
canal flood fill/fill canals (0x00468590 0x004BECC0 0x004BEB90), storage source 0x0045BB50,
monument laborer checks (needs a stub object only for vtable +0x24: compare with a native object whose
vtable slot points at a fixed native ret-0 routine), CRT heap (VirtualAlloc/HeapAlloc are OS imports:
replay needs import stubs, so probably defer), god dispatcher (many callees; large fixture).
Known unresolved: monument object vtable +0x24 targets; 0x004BD5E0 receiver is Floods settings (+0x1C).

## Scope extended (parent request): batches 1-13 + integration cohort
Batches 1-6 (b16d2615 da8ecc42 c2702910 1b42ce24 b52e3402 and batch 6) have not been replayed either
(migration, labor, warehouse trade, building lifecycle, fire, army tick/animal routing).
Separate cohort: the 679 entries integrated in 007efa98 (2026-11-16..28 work), compile-only so far.
Status to report until replayed: compiled and statically reviewed only; matches/differences/fixes = 0/0/0.

## After the replay (parent request): legacy PascalCase restore/ tree
Candidates: restore/clean/evidence/legacy-tree-candidates-20261129.csv and NEXT.md "Legacy PascalCase tree" (70c84d57).
Tier 1 first: 71 addresses with typed C in runtime/Managers/*Logical.c, runtime/*C.c, Source/**, src/Unit*.c,
ordered by branch; compare each body with REA/Ghidra, rewrite onto clean context structs and existing owners.
Tier 2 (324 generated Unit*.c): structural reference only. No 1:1 copies; commit nothing outside restore/clean.

## Progress 2026-11-29 (root session)
- floods cohort: 0x00468590 0x004BECC0 0x004BEB90, 39/39 match (`5bbbb6ee`,
  evidence/native-replay-floods-20261129.json; water-lift neighbours are not exercised).
- storage cohort: 0x0045BB50, 400/400 after a fix. The C read yard-part loads at +0x14
  instead of +0x3C; the old C differed in 33 of 400 cases (`96e16420`).
- Pattern for new cohorts: fixture-<name>.c binds the clean context to native globals
  (PTR), run-<name>-cohort.py seeds both sides identically, and prepare.ps1 needs
  ValidateSet plus a copy-list entry. The agent caps runs at 1M steps.
- Next: pyramid construction needs nested contexts (summary/images/demolition/
  frontier sort/surface/allocation/construction load/routing) bound to native
  addresses; no live host binding exists yet, so start with the leaves 0x004EE5D0,
  0x004F31F0, 0x004F3690. Then monument laborer checks, then the batch 1-6 cohorts.
