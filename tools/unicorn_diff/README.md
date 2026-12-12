# Native/C differential check in Unicorn

`lt_diff.py` compares each clean C translation with the original function of
the pinned `Pharaoh.exe` inside one Unicorn x86 emulator, without hand-written
fixtures. Console output is one line per function; full records stay in
`build/unicorn_diff/results.json`.

```powershell
python -I tools/unicorn_diff/lt_diff.py prepare                       # all bulk G1 evidence
python -I tools/unicorn_diff/lt_diff.py prepare --addresses 0x00445E50,0x004460B0
python -I tools/unicorn_diff/lt_diff.py run --cases 40                # all prepared functions
python -I tools/unicorn_diff/lt_diff.py run --only 0x00442870 --cases 200
```

Requirements: the GOG `Pharaoh.exe` (SHA-256 checked), the Release
`pharaoh_game.lib` from `build.ps1`, VS2022 Build Tools (Win32) and Unicorn
2.1.4 (loaded from the sibling `PH Local Decompile` offline dependency folder;
`capstone` from the default Python).

## How it works

`prepare` reads the function's prototype and its context/operation structs
from `game/include`. Context pointers take the native address written in the
field comment (`/* 0x007999D8 */`, also shorthand `0x00784C50/54/48`), a small
field-name default table, or a nested generated instance for embedded
context/operation types. A data field ignores addresses inside `.text`
(0x00401000-0x0056E24D): those name the code that reads it. Every operation
callback becomes a trap carrying the native callee address from its comment;
an import is trapped at its IAT slot (`IAT 0x0056F1E4`). Functions with unbound fields (scalar
configuration, pointers without an address, struct returns) are skipped and
the reason is recorded. Generated shims are linked with the Release library
into a fixed-base DLL (`/MD` imports are satisfied from the static CRT).

`run` maps the EXE and the DLL, a TEB/GDT for `fs:` SEH frames, a stack and a
scratch area. Per case it writes the same sparse random `.bss` state (mostly
zero and small values; initialised `.data` tables stay original) and the same
arguments (scalars small, pointers into scratch), then runs the original entry
and the C shim. Callbacks and the function's other direct callees (from the
function map's `native_callees`) are stubbed on both sides with identical
deterministic return values (valid scratch pointers for pointer returns);
native CRT, x87 helpers and no-op routines run for real. The native ABI
(callee stack cleanup, `ecx`/`edx` receivers) is detected with Capstone;
`spec.json` overrides fixed thiscall receivers and may name the `header` of a
function-map entry that has none. A scalar context field with an address
comment (`int32_t screen_width; /* 0x00E38DB0 */`) is loaded from that global
at call time, after the case state is written, as the native reads it.
A scalar array member (`char extension[4]; /* 0x00E38AEC */`, at most 128
elements) is loaded and stored back element by element.
A callback that takes a struct by value records its member DWORDs as the
native's run of cdecl arguments.
A stored DWORD that points at the C copy of a loaded global compares equal
with the native's pointer to that global, as call arguments already do.
Further spec keys: `fields` (field name -> native address, e.g. the current
player's cell with `memory` presetting 0x00EAAC28 to 0), `memory` (DWORDs
written before both runs, e.g. a receiver's vtable), `scratch` (context
pointers that only a stubbed direct callee receives point at zeroed memory)
and `limit` (instruction budget, default 3,000,000), `out` (a stubbed callee
writes the same DWORDs through the listed pointer arguments on both sides,
e.g. the pixel outputs of 0x004F0BA0).

A callback comment may also name its callee without `0x` (`/* 004E2970 */`,
`/* 4D63D0 */`); only `.text` addresses count. Skip reasons prefix nested
members with their path from the bound root (`[drawing.layout] ...`), and
`scratch` accepts such a path suffix as well as a bare member name. An
embedded struct array gets the same bindings in every element (element 0
only when its count is an implicit enum member).

`prepare --scratch-unbound` runs a function whose context still has
unaddressed members: such pointers (and pointer array elements) point at
zeroed scratch, scalars, inline aggregates and multi-dimensional arrays stay
zero, and a callback without a native callee returns zero (scratch for a
pointer). Step-enum callbacks remain traps. The result records the number
of scratched members and `function_map_csv.py` notes it
(`scratch-unbound N`), so such verdicts can be revisited once the members
are bound to their native globals.
A spec entry may set `"scratch_unbound": true` for that function alone.
The output directory (`LT_DIFF_OUT`) is resolved to an absolute path, as
`cmd` does not run a relative batch path with forward slashes.

A callback taking one step enum whose members each name their native callee
(`DayStepTaxes, /* 0x004599D0 */`) is a step trap: the C call is recorded
as that member's callee and every step callee is stubbed on the native side.

`python -I tools/function_map_csv.py [results.json]` writes the verdicts into
`function-map.csv`; `triage.json` explains differences that are not
translation errors.

Compared per case: the return value in the C return type's width, every byte
written outside the stack and DLL, the ordered stubbed calls and the callback
arguments (as a subsequence of the native stack arguments, receiver allowed,
stack addresses treated as equal). Cases where both sides fault are counted
but not compared.

## Limits

Equivalence is shown only on the generated random cases. Differences in
formatting through the native CRT versus the C library, callbacks that model
several native calls, and inlined helpers that are separate native calls are
reported as differences and need review. Results do not cover callee
behaviour (stubbed) or whole-game state.

## Binding parameters and void contexts

- `spec.json` `"params": {"name": "0xADDRESS"}` binds a C parameter that the
  native reads from a global: a pointer parameter gets the address, a scalar
  the value stored there. Records arrays passed as parameters (buildings at
  0x007999D8, walkers at 0x00BCD5F8, ...) are bound this way.
- Other `"params"` forms: `"0xBASE+0xSTRIDE*"` gives the native a record
  index (0-7) and the C the record at BASE + STRIDE * index (a player id for
  the player record); `"0xBASE+0xSTRIDE*[0xGLOBAL]"` is the record of the index
  stored at GLOBAL (the current player); `"=EXPRESSION"` is a C constant or
  expression the native has built in (a record stride of 264, an image group
  plus 48).
- Without a spec entry, `buildings`, `walkers`, `house_models`, `orders`,
  `settings`, `index`, `objects`, `cities`, `storages` (0x007900B8) and
  `routes` (0x00776FB0) table parameters of the matching record type are the
  native pools, `terrain` (`uint32_t *`) is 0x00AF598C and `building_ids`
  (`int16_t *`) 0x00B4E6FC.
- `"real": ["0xADDRESS", ...]` lists native callees that the C inlines or
  calls inside its own translation unit; they run for real on the native side
  instead of being stubbed (the overlay paint forwarders 0x00433980 and
  0x004339A0).
- `"memory": {"0xADDRESS": "0xVALUE"}` stores a DWORD before each case (a
  vtable a constructor leaves); a `[low, high]` value is drawn per case from
  that inclusive domain instead (the overlay menu row D3B198 below the end of
  the table 0x005CF734); a third element is the step, so one byte of a record
  varies (the walker type 0x24 and goods byte under 0x004CA9A0).
- `"fill": {"0xSTART": [dwords, low, high, step, stride]}` draws every DWORD
  of a block like a `"memory"` range (the flood-tile pointers 0x00D05720
  around the cursor tile under 0x0043D720); a stride in bytes visits one field
  per record (the walker coordinates under 0x004A2320).
- `"imports": {"GetForegroundWindow": 0}` names Win32 imports the C calls
  directly, with their stdcall argument counts. The DLL's IAT slot shares the
  stub of the native slot with the same name, so both sides record the call
  and get the same model return (0x004CFFC0).
- `"callback_args": ["name"]` passes a `"params"` callback address to the
  native as a stack argument too (`__ehvec_dtor` takes its destructor); the
  C receives a trap onto that address. Members of a function-pointer typedef
  bind like `(*name)(...)` callbacks.
- `"pointer_offset": {"name": BYTES}` moves a pointer argument past the start
  of its scratch slot, for a native that reads behind it (a vector count at
  `entry - 4`). `"bind"` structs are also bound behind nested pointers.
- `"direct_args": {"0xCALLEE": [native_words, c_skip]}` compares the stack
  arguments of a stubbed direct callee: the first native_words on the native
  side against the C words after c_skip leading contexts (the x/y of the
  isometric top 0x0053F250 under 0x00432820). The form
  `{"native": [i, ...], "c": [j, ...]}` pairs indexes where the C call drops a
  native argument (the font id of the bitmap text 0x004CC770, which the C
  font object carries).
- `"out": {"0xCALLEE": {"native": [i], "c": [j], "bytes": 8}}` makes a stubbed
  callee write its result through the listed pointer argument on both sides
  (8 bytes for a binary64, as the CRT converter 0x00568C8B writes under
  0x00564225); direct stubs write it too.
- `"bind": ["StructName"]` binds a parameter struct like a context although
  its name has no binding suffix (PharaohListScrollInput); `"fields"` then
  names the members shared by several native owners (the list count and
  origin cells).
- A `"fields"` key may be a member path such as `"library.parts"`: the
  longest matching suffix of the path from the bound root wins over the bare
  member name, so instances of one struct behind different pointers (the
  library and caesareum receivers) read their own native cells.
- A `"fields"` value may be an object for a C-only struct whose members live
  in separate native globals: `{"member": "0xADDR[:type]"}` loads each member
  at call time, and `"&0xADDR"` stores the address itself (the native file
  list 0x00704C00 behind the custom map selection state).
- A record-index parameter (`"0xBASE+0xSTRIDE*"`) is drawn from 0-7 unless
  `"ranges"` names its domain under the same parameter name.
- A first pointer parameter bound to a global is passed to a thiscall native
  in ECX when the remaining arguments fill its callee-cleaned stack (the
  campaign index 0x006FDD08). The CRT `rand()` seed 0x00604950 binds
  `PharaohCrtRandom *random` and `*crt_random` parameters by default.
- A `"params"` value `"=EXPR"` may name `$I`: the native then takes a record
  index on the stack, drawn like a `"ranges"` index, and the C expression
  builds its logical view from that record (the overlay building views of
  0x00433E00).
- A `"params"` value `"!0xADDR"` keeps a pointer argument on the native
  stack and passes that fixed address to both sides, so `"memory"` can bound
  its pointee (the CRC length cell of 0x0055C0F0).
- `"ranges": {"name": [low, high]}` draws an integer parameter from the
  inclusive domain the native callers pass (ring distance 1..6 for
  0x004818A0), where a value outside it would index past a static table.
- Structs whose names end in Context, Operations, Ops, State, Live (with an
  optional number), View, Bindings, Reset, Progress, Routing, Search, Filter,
  Queries, EntryPoints, Warnings or Environment are bound like contexts. Fields named
  `slot_walkers` default to the slot bank 0x00D04E58.
- A callback returning `float` or `double` returns the stub value in ST(0) on
  the native side (through a `fild qword; ret` thunk), as the C shim converts
  it.
- `"callees": ["0xADDRESS"]` adds tail-jump targets that the evidence does not
  list as calls (the thunk 0x004CC350 jumps to 0x004CC4C0); they are stubbed.
- A field comment of bare six-digit data addresses (`/* E38DDA/E38DCA */`,
  `/* D3B198, note */`) binds like the `0x` form; only addresses past
  `.text` count, so offsets and code addresses are not read as globals.
- A `PharaohPercentageScaleStatus` return (the status of a native idiv
  fault) is compared as `void`; a `PharaohPercentageScaleResult` return is
  compared through its `value`, the native EAX (0x004CDE60).
- A `"fields"` value `"*0xADDR"` makes a member hold the value stored at a
  native global (the target pointers and completion of the numeric dialog
  0x00403790): it is loaded at call time and stored back when changed.
- `"native_unused": [i]` inserts native stack words the native never reads
  before the C parameters that follow them (the dead second argument of
  the market list search 0x00455CA0).
- Under `--scratch-unbound` a member that points to a callback table
  (`void (*const *name)(void *)`, the building info draw catalogue) stays
  NULL instead of blocking the whole context.
- `"stub_callees": true` stubs the direct calls of the native control flow
  when the evidence entry lists no callees, so a C callee that runs for real
  on random state does not decide the verdict (the text selection 0x004CC110
  under 0x00448F20).
- `"host": ["name"]` binds C-only adapter callbacks that have no native call
  (the font lookup `select_font` of the relative text wrappers): they return
  the scratch area and their calls are not compared.
- `"context": "StructName"` turns a `void *` parameter into a bound instance of
  that struct (the house evolve table functions take their context as `void *`).
- A scalar copy loaded from a native global is stored back after the call
  only when the C changed it, so an unchanged copy cannot undo a native
  write that reached the global another way (0x0047B1A0). A copy's address
  passed to a callback compares as its native global.
- A `"fields"` value `"@EXPR"` is assigned at call time, after the case state
  (the event selected by the index 0x0078A61C under the event editor).
- `"arg_map": {"0xCALLEE": {"native": [i, ...], "c": [j, ...], "enum": {"j": ["0xHANDLER", ...]}}}`
  pairs callback arguments by index (native -1 is ECX) and maps a C handler
  enum to the native handler address; a list of maps is chosen by the C
  argument count (the list dialog 0x00403C00 with a word or byte target).
- The TEB (fs:[0], the C runtime's SEH chain) is not compared.
- `"ret_global": {"0xCALLEE": "0xADDR"}` makes a stubbed native callee also
  leave its model return in a global that the caller reads back: the text
  selection 0x004CC110 stores the selected text at 0x00E20768, which the
  token functions return (0x00447FD0).
- A `"memory"` value that is a list of `[low, high]` pairs draws each byte of
  the DWORD from its own domain (an event's state, active and compliance
  bytes under the event actions 0x0044C660-0x0044E5D0, whose random `.bss`
  bytes would never reach states 5-8).
- A callback parameter of a byte type (`uint8_t`, `int8_t`, `bool`, `char`)
  compares only its low byte: a native caller may push a register whose upper
  bytes are left over (`sete cl` before the post 0x004E0CF0, which reads the
  byte).
- A `typedef enum` parameter passes as an int scalar (the entertainment
  kind of 0x004C06E0), not as a by-value struct.
- `LT_DIFF_OUT` names another build and results directory, so several
  `prepare`/`run` pairs can run in parallel; pass their results files to
  `tools/function_map_csv.py`.
- Prototypes are found for `pharaoh_*` and ClassMethod names, also
  when only `#include` lines precede them.
- `"ptr_words": {"0xCALLEE": {"native": {"1": [0, 4, 12, 8, 104]}, "c":
  {"1": [0, 4, 8, 12, 16]}}}` compares the DWORDs at those offsets behind a
  pointer argument instead of its address (the native DDSURFACEDESC against
  the C surface description of 0x00427480); list the index in `arg_map`.
- `"copy_args": {"0xSLOT": [ptr, [i, ...]]}` makes an import stub store its
  stack arguments through argument `ptr` (SetRect fills the RECT that
  0x004CFDC0 reads back); `"calls_drop"` then leaves the native-only call out.
- `"cleanup": {"0xCALLEE": BYTES}` gives the stack bytes a stubbed callee
  removes when its code does not show them (the DirectDrawCreate thunk
  0x0055C0E0 jumps through the IAT).
- `"double_free": {"0xFREE_SLOT": i}` drops a second release of the pointer
  in argument `i` within one case from the call comparison on either side
  (the native file-list regrowth 0x0041C740 frees its offsets block twice).
- `"zf": {"arg": i, "mask": "0xM"}` enters both sides with ZF set exactly when
  `(argument i & M) == M`, the flag a producer's CMP leaves for a mid-function
  entry (0x00562D1D after 0x005675E8). `"exponent_class": {"NAME": "HIGH"}`
  draws parameter NAME as 0x005675E8's class of the high word in HIGH.
- `"st0_args": [lo, hi]` loads the binary64 of those argument indexes into ST0
  on both sides; `"st0_out": true` compares ST0 of a void function at exit
  as a float return is compared: the full 80-bit register (sign, exponent
  and mantissa; `UC_X86_REG_ST0` alone reads only the mantissa) and the x87
  stack depth (TOP). Every case starts with an empty x87 stack.
  `LT_DIFF_X87_ALL=1` also compares the depth every other function leaves.
- `"variadic": {"count": N, "pointers": [i, ...]}` passes N DWORD arguments
  for a `...` parameter (scratch pointers at the listed indexes), and
  `"str_pick": {"PARAM": ["text", ...]}` stores one listed string per case
  where a pointer parameter points (the formats of 0x00561A36).
