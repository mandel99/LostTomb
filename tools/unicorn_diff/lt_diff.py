"""Native/C differential check of clean C translations in Unicorn.

    python -I tools/unicorn_diff/lt_diff.py prepare [--addresses A,B | --evidence GLOB]
    python -I tools/unicorn_diff/lt_diff.py run [--cases N] [--seed S] [--only A,B]

`prepare` parses each function's header (prototype, context and operation
structs), fills context pointers from their native-address comments, turns
every operation callback into a trap, and links generated shims with the
Release pharaoh_game.lib into one fixed-base DLL (build/unicorn_diff).

`run` loads Pharaoh.exe and that DLL into Unicorn. For each random case the
same sparse random .bss state and arguments are given to the original
function and to its C translation. Callback callees are stubbed on both sides
with the same deterministic return values; all other code runs for real.
Compared: return value (width of the C return type), every byte written
outside the stack/DLL, and the ordered list of stubbed callees with their
arguments. A one-line summary per function goes to the console; full
records go to build/unicorn_diff/results.json.

This is behavioural equivalence on random finite inputs, not identical
instructions or proof for all states.
"""
import argparse, bisect, glob, hashlib, json, os, random, re, struct, subprocess, sys

CLEAN = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# LT_DIFF_OUT gives parallel runs their own build and results directory.
OUT = os.path.abspath(os.environ.get('LT_DIFF_OUT') or os.path.join(CLEAN, 'build', 'unicorn_diff'))
EXE = r'C:\Program Files (x86)\GOG.com\Pharaoh\Pharaoh.exe'
EXE_SHA = 'fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d'
# LT_DIFF_X87_ALL=1 also compares the x87 stack depth (TOP) a function leaves
# when it neither returns a float nor has spec "st0_out" (those compare the
# full 80-bit ST0 and the depth anyway).
X87_ALL = os.environ.get('LT_DIFF_X87_ALL') == '1'
DEPS = r'C:\Users\Daniel\Documents\ChatGPT\PH Local Decompile\reused\restore\build\offline-verification-deps'
# LT_DIFF_LIB names the library of a parallel build directory (build.ps1 -BuildDirectory).
LIB = os.path.abspath(os.environ.get('LT_DIFF_LIB') or
                      os.path.join(CLEAN, 'build', 'bootstrap-vs2022-win32', 'Release', 'pharaoh_game.lib'))
VCVARS = r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat'
EXPORT = os.path.join(CLEAN, 'evidence', 'ghidra-typed-pseudocode-20261116-after-java-types.c')
DLL_BASE = 0x10000000
# Per-function overrides: {"0xADDR": {"ecx": "0xRECEIVER"}} for thiscall entries
# whose fixed receiver is not a C parameter.
SCALAR = re.compile(r'^(?:unsigned |signed )?(?:u?int(?:8|16|32)_t|size_t|int|char|short|long|bool)$')
SPEC_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spec.json')
SPEC = json.load(open(SPEC_PATH)) if os.path.exists(SPEC_PATH) else {}
# The native record pools: a `buildings` or `walkers` table parameter is the pool
# itself unless spec.json binds it to something else.
POOL_PARAMS = {('buildings', 'PharaohBuildingTypeRecord'): 0x007999D8,
               ('random', 'PharaohCrtRandom'): 0x00604950,  # the CRT rand() seed
               ('crt_random', 'PharaohCrtRandom'): 0x00604950,
               ('buildings', 'PharaohHouseExpansionRecord'): 0x007999D8,
               ('walkers', 'PharaohWalkerQueryRecord'): 0x00BCD5F8,
               ('slot_walkers', 'int16_t'): 0x00D04E58,
               ('players', 'PharaohScenarioPlayerRuntime'): 0x00EA1870,
               ('walkers', 'PharaohWalkerMovementRecord'): 0x00BCD600,  # walker record +8
               ('formations', 'PharaohNativeLegionRecord'): 0x00BCB9C8,
               ('formations', 'PharaohFormationTotalsRecord'): 0x00BCB9C8,
               ('walker_ids', 'int16_t'): 0x00B350DC,
               ('properties', 'PharaohWalkerTypeProperties'): 0x007090CC,  # stride 0x38
               ('building_id_grid', 'int16_t'): 0x00B4E6FC,
               ('ferry_queues', 'PharaohFerryQueueRecord'): 0x00EAAF68,
               ('groups', 'PharaohGroupChildrenRecord'): 0x009784D8,
               ('house_models', 'PharaohHouseModel'): 0x0070CDCC,
               ('orders', 'PharaohShipwrightOrderRecord'): 0x009783B0,
               ('settings', 'PharaohSettingsFile'): 0x00E38E58,
               ('index', 'PharaohCampaignIndex'): 0x006FDD08,
               ('objects', 'PharaohEmpireObjectRecord'): 0x0077F748,
               ('cities', 'PharaohEmpireCityRecord'): 0x0077DE00,
               ('storages', 'PharaohBuildingStorageRecord'): 0x007900B8,
               ('routes', 'PharaohEmpireRouteRecord'): 0x00776FB0,
               ('terrain', 'uint32_t'): 0x00AF598C,
               ('building_ids', 'int16_t'): 0x00B4E6FC}


# Field-name defaults for pointers whose comment carries no address.
NAME_DEFAULTS = {
    'buildings': 0x7999D8, 'walkers': 0xBCD5F8, 'players': 0xEA1870, 'current_player': 0xEAAC28,
    'terrain': 0xAF598C, 'building_ids': 0xB4E6FC, 'walker_ids': 0xB350DC,
    'highest_building': 0x78D790, 'map_grid_start': 0xBCA2D8, 'storage_policies': 0x7900C2,
    'model_workers': 0x705EB8, 'road_x': 0xD3B4E4, 'road_y': 0xD3B4E0, 'events': 0x785D74,
    'event_count': 0x785D70, 'slot_walkers': 0xD04E58,
}
# Structs bound like contexts wherever they appear, although their names have
# no binding suffix (spec "bind" adds more per function).
DEFAULT_BIND = {'PharaohMapBuildingUndo'}
# C copies of structs whose members live in separate native globals: a
# pointer member of this type without an address gets a static copy whose
# members are loaded at call time (the map size and diamond bounds).
TYPE_COPIES = {
    'PharaohMapGridGeometry': {'width': 0xBCA2D0, 'height': 0xBCA2D4,
        'diamond_x_min': 0xBCA2E8, 'diamond_y_min': 0xBCA2EC, 'diamond_x_max': 0xBCA2F0,
        'diamond_y_max': 0xBCA2F4, 'diamond_x_center': 0xBCA2F8, 'diamond_y_center': 0xBCA2FC},
}
TYPE_WORDS = {'void', 'char', 'short', 'int', 'long', 'unsigned', 'signed', 'float', 'double', 'const',
              'volatile', 'size_t', 'uintptr_t', 'intptr_t', 'bool', '_Bool', 'struct'}
INT_TYPES = re.compile(r'^(u?int(8|16|32|64)_t|size_t|u?intptr_t|bool|_Bool|char|short|int|long|unsigned|signed)$')
BINDING_SUFFIX = re.compile(r'(Context|Operations|Ops|State|Globals|Live\d*|View|Bindings|Reset|Progress|Routing|Search|Filter|Queries|EntryPoints|Warnings|Environment|Drawing|Partial)$')
ADDR = re.compile(r'0x([0-9A-Fa-f]{8})\b')


def strip_comments(text):
    return re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)


# ---------------------------------------------------------------- headers

class Headers:
    def __init__(self):
        self.structs = {}      # name -> (body, header)
        self.struct_defs = {}  # name -> every (body, header) that defines it
        self.includes = {}     # header -> headers it includes
        self.protos = {}       # function name -> (prototype text, header)
        self.proto_by_header = {}  # (function name, header) -> prototype text
        self.steps = {}        # step enum name -> native address per member
        self.fn_types = {}     # function-pointer typedef -> (return type, parameters)
        self.consts = {}       # enum or #define constant -> integer (array dimensions)
        self.enums = set()     # typedef enum names: scalar int parameters
        for path in glob.glob(os.path.join(CLEAN, 'game', 'include', '**', '*.h'), recursive=True):
            text = open(path, encoding='utf-8', errors='replace').read()
            rel = os.path.relpath(path, os.path.join(CLEAN, 'game', 'include')).replace('\\', '/')
            for m in re.finditer(r'typedef struct (\w+) \{(.*?)\n\} \1;', text, re.S):
                self.structs.setdefault(m.group(1), (m.group(2), rel))
                self.struct_defs.setdefault(m.group(1), []).append((m.group(2), rel))
            self.includes[rel] = re.findall(r'#include\s+"([^"]+)"', text)
            for m in re.finditer(r'(?:\b([A-Z][A-Z0-9_]+)\s*=\s*|#define\s+([A-Z][A-Z0-9_]+)\s+)(0x[0-9A-Fa-f]+|\d+)\b', text):
                self.consts.setdefault(m.group(1) or m.group(2), int(m.group(3), 0))
            for m in re.finditer(r'typedef\s+([\w\s\*]+?)\s*\(\s*\*\s*(\w+)\s*\)\s*\(([^;]*)\)\s*;', text):
                self.fn_types.setdefault(m.group(2), (' '.join(m.group(1).split()), ' '.join(m.group(3).split())))
            for m in re.finditer(r'typedef enum (\w+) \{(.*?)\n\} \1;', text, re.S):
                self.enums.add(m.group(1))
                members = [ln for ln in m.group(2).split('\n') if re.match(r'\s*[A-Z]\w*\s*,?\s*(/\*|$)', ln)
                           and re.match(r'\s*[A-Z]', ln)]
                cells = [addresses(ln) for ln in members]
                if members and all(cells) and '=' not in m.group(2):
                    self.steps.setdefault(m.group(1), [c[0] for c in cells])
            # A preprocessor line ends a declaration like ';' does (a prototype
            # right after the #include lines).
            flat = re.sub(r'(?m)^[ \t]*#.*$', ';', strip_comments(text))
            # The lookbehind keeps a prototype's ';' available to the next one.
            # Names are pharaoh_* or ClassMethod names.
            for m in re.finditer(r'(?:^|(?<=[;}]))\s*([A-Za-z_][\w \*]*?\b([A-Za-z_]\w*)\s*\(([^;{}]*?)\))\s*;', flat, re.S):
                self.protos.setdefault(m.group(2), (m.group(1), rel))
                self.proto_by_header.setdefault((m.group(2), rel), m.group(1))


def direct_indexes(da, side):
    """Stack argument indexes a "direct_args" spec compares on one side."""
    if isinstance(da, dict):
        return da[side]
    return range(da[0]) if side == 'native' else range(da[1], da[1] + da[0])


def direct_word(u, sp, i, spec, callee, side):
    """Stack argument i of a stubbed direct callee. spec "str_args":
    {"0xCALLEE": {"native": [...], "c": [...]}} compares those arguments
    as NUL-terminated strings (a C literal against the native one).
    Index "ecx" reads the thiscall object of the callee (the route record
    0x00445D10 receives in ECX where the C passes it first)."""
    if i == 'ecx':
        from unicorn.x86_const import UC_X86_REG_ECX
        return u.reg_read(UC_X86_REG_ECX)
    v = int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little')
    # spec "ptr_words": {"0xCALLEE": {"native": {"1": [12, 8]}, "c": {"1": [8, 12]}}}
    # compares the DWORDs at those offsets behind a pointer argument (a native
    # DDSURFACEDESC against the C surface description) instead of its address.
    pw = spec.get('ptr_words', {}).get('0x%08X' % callee, {}).get(side, {}).get(str(i))
    if pw is not None:
        try:
            words = b''.join(bytes(u.mem_read(v + off, 4)) for off in pw)
        except Exception:
            return v
        return int(hashlib.sha256(words).hexdigest()[:8], 16)
    sa = spec.get('str_args', {}).get('0x%08X' % callee)
    if not sa or i not in sa.get(side, []):
        return v
    text = b''
    try:
        while len(text) < 260:
            ch = bytes(u.mem_read(v + len(text), 1))
            if ch == b'\0':
                break
            text += ch
    except Exception:
        return v
    return int(hashlib.sha256(text).hexdigest()[:8], 16)


def prefer_structs(headers, header):
    """Resolve a struct name defined in several headers to the definition the
    function's header reaches through its includes (an inactive header may
    reuse a name)."""
    seen, todo = set(), [header]
    while todo:
        h = todo.pop()
        if h in seen:
            continue
        seen.add(h)
        todo.extend(headers.includes.get(h, []))
    for name, defs in headers.struct_defs.items():
        if len(defs) > 1:
            reach = [d for d in defs if d[1] in seen]
            headers.structs[name] = reach[0] if reach else defs[0]


def find_semicolon(body, pos):
    while True:
        semi, open_ = body.find(';', pos), body.find('/*', pos)
        if semi < 0 or open_ < 0 or semi < open_:
            return semi
        close = body.find('*/', open_ + 2)
        if close < 0:
            return -1
        pos = close + 2


TEXT_START, TEXT_END = 0x00401000, 0x0056E24D
# Native stack slots captured per trapped call: a C callback may drop the
# constant arguments, so its arguments are matched as a subsequence.
NATIVE_ARGS = 8


def addresses(comment):
    """Full addresses plus shorthand tails such as 0x00784C50/54/48/4C, and
    strided runs such as 0x0078D3EC+4x51 (51 cells, 4 bytes apart)."""
    out = []
    run = re.search(r'0x([0-9A-Fa-f]{8})\+(0x[0-9A-Fa-f]+|\d+)x(\d+)', comment)
    if run:
        base, stride = int(run.group(1), 16), int(run.group(2), 0)
        return [base + stride * i for i in range(int(run.group(3)))]
    # A comment of bare six-digit data addresses (/* E38DDA/E38DCA */ or
    # /* D3B198, note */) names the same globals without the 0x prefix.
    bare = re.match(r'^\s*([0-9A-F]{6})((?:/[0-9A-F]{2,6})*)\s*(?:,.*)?$', comment)
    if bare and TEXT_END <= int(bare.group(1), 16) < 0x01400000:
        comment = '0x00%s%s' % (bare.group(1), bare.group(2))
    for m in re.finditer(r'0x([0-9A-Fa-f]{8})((?:/[0-9A-Fa-f]{2,6}\b)*)', comment):
        full = m.group(1)
        out.append(int(full, 16))
        for tail in re.findall(r'/([0-9A-Fa-f]{2,6})', m.group(2)):
            out.append(int(full[:8 - len(tail)] + tail, 16))
    return out


def statements(body):
    """(declaration without comments, trailing comment, leading comment) per field."""
    out, pos, leading = [], 0, ''
    while True:
        semi = find_semicolon(body, pos)
        if semi < 0:
            break
        raw = body[pos:semi]
        lead = ' '.join(re.findall(r'/\*.*?\*/', raw, re.S))
        decl = ' '.join(strip_comments(raw).split())
        eol = body.find('\n', semi)
        tail = body[semi + 1:eol if eol >= 0 else len(body)]
        trailing = ' '.join(re.findall(r'/\*.*?(?:\*/|$)', tail, re.S))
        pos = semi + 1 + (len(tail) if trailing else 0)
        if decl:
            out.append((decl, trailing, leading + ' ' + lead))
        leading = ''
    return out


def split_top(text, sep=','):
    parts, depth, cur = [], 0, ''
    for ch in text:
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        if ch == sep and depth == 0:
            parts.append(cur.strip()); cur = ''
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def param_name(param):
    p = re.sub(r'(\[[^\]]*\])+$', '', param).strip()
    if p.endswith('*') or p.endswith(')'):
        return None
    words = re.findall(r'\w+', p)
    if len(words) < 2:
        return None
    last = words[-1]
    if last in TYPE_WORDS or INT_TYPES.match(last) or last.startswith('Pharaoh'):
        return None
    return last


def type_of(param):
    name = param_name(param)
    if re.search(r'(\[[^\]]*\]){2,}$', param):
        return 'void *'  # a multi-dimensional array parameter decays to a row pointer
    p = re.sub(r'\[[^\]]*\]$', '*', param).strip() if re.search(r'\[[^\]]*\]$', param) else param
    if name:
        p = re.sub(r'\b%s\b(?!.*\b%s\b)' % (name, name), '', p)
    return ' '.join(p.split())


class Generator:
    counter = 0
    fn_counter = 0

    def __init__(self, headers, overrides=None, scratch=None, bind=None, host=None):
        self.h = headers
        # spec "host": C-only adapter callbacks (a font lookup by native id)
        # with no native call; they return the scratch area and are not compared.
        self.host = set(host or [])
        self.overrides = overrides or {}  # spec "fields": field name -> native address
        self._path = []          # member names from the bound root to the struct being generated
        # spec "scratch": unbound context pointers that only a stubbed direct
        # callee receives; they point at zeroed memory instead of skipping.
        self.scratch = set(scratch or [])
        # spec "bind": structs bound like contexts, also behind nested pointers.
        self.bind = set(bind or [])
        self.statics = []        # C definitions
        self.headers = set()     # headers defining the instantiated structs
        self.loads = []          # call-time scalar loads: C lvalue, type, native address
        self._pending = []       # scalar loads of the fields being generated
        self.traps = []          # (id, native address or None, arg count, ret width)
        self.unbound = []
        self.scratched = []      # prepare --scratch-unbound: members given zeroed scratch
        self.scratch_unbound = False

    def trap(self, ret, params, addr, where):
        tid = len(self.traps)
        Generator.fn_counter += 1
        plist = split_top(params)
        named, args, masks = [], [], []
        for i, p in enumerate(plist):
            if p == 'void':
                continue
            name = param_name(p) or ('lt_a%d' % i)
            decl = p if param_name(p) else (re.sub(r'(\[[^\]]*\])$', r' %s\1' % name, p) if '[' in p else p + ' ' + name)
            named.append(decl)
            if i == 0 and type_of(p).replace(' ', '') in ('void*',):
                continue
            # spec "trap_skip": ["user_data"] - a later C-only context
            # parameter the native callback does not take.
            if '*' in type_of(p) and name in getattr(self, 'trap_skip', ()):
                continue
            # A double is the native's two cdecl DWORDs (low, high); a float
            # its one DWORD of bits (the CRT decimal convert callbacks).
            if re.search(r'\b(float|double)\b', p) and '*' not in p:
                words = 2 if re.search(r'\bdouble\b', p) else 1
                args.extend('((const uint32_t *)&%s)[%d]' % (name, k) for k in range(words))
                masks.extend([0xFFFFFFFF] * words)
                continue
            sbody = self.h.structs.get(type_of(p).replace('const ', '').strip())
            if sbody and '*' not in type_of(p):
                # A struct passed by value is the native's run of cdecl
                # DWORD arguments: pass each member DWORD in stack order.
                words = len([d for d in sbody[0].split(';') if d.strip()])
                args.extend('((const uint32_t *)&%s)[%d]' % (name, k) for k in range(words))
                masks.extend([0xFFFFFFFF] * words)
                continue
            args.append('(uint32_t)(uintptr_t)(%s)' % name)
            # A byte parameter defines only its low byte; the native caller may
            # push a register whose upper bytes are left over (sete cl).
            masks.append(0xFF if re.fullmatch(r'(?:const\s+)?(?:u?int8_t|bool|char)', type_of(p).strip()) else 0xFFFFFFFF)
        ret = ret.strip()
        fn = 'lt_t%d' % Generator.fn_counter
        call = 'lt_trap(%d, %d%s)' % (tid, len(args), ''.join(', ' + a for a in args))
        if ret == 'void':
            body = call + ';'
        elif ret.startswith('Pharaoh') and '*' not in ret and ret not in self.h.fn_types:
            self.unbound.append(where + ' (struct return)')
            body = '%s r; memset(&r, 0, sizeof r); (void)%s; return r;' % (ret, call)
        elif addr is not None and '0x%08X' % addr in getattr(self, 'trap_result', {}):
            # spec "trap_result": {"0xCALLEE": "EXPR"} - the C callback's result
            # is a C expression of its parameters, evaluated after the stub,
            # where the native reads a global the callee leaves instead (the
            # x after text: x plus the text width 0x00E20778); lt_r holds the
            # stub's own result (a flag the native tests in AL).
            body = 'uint32_t lt_r = (uint32_t)(uintptr_t)%s; (void)lt_r; return (%s)(%s);' % (
                call, ret, self.trap_result['0x%08X' % addr])
        else:
            body = 'return (%s)(uintptr_t)%s;' % (ret, call)
        self.statics.append('static %s %s(%s) { %s }' % (ret, fn, ', '.join(named) or 'void', body))
        width = 0 if ret == 'void' else (1 if re.search(r'u?int8_t|bool|char$', ret) and '*' not in ret else
                                         2 if re.search(r'u?int16_t', ret) and '*' not in ret else 4)
        steps = None
        if addr is None and len(args) == 1:
            enum = type_of(plist[-1]).replace('const ', '').strip()
            steps = self.h.steps.get(enum)
        self.traps.append({'id': tid, 'native': addr, 'args': len(args), 'ret': width, 'where': where,
                           'ptr': '*' in ret, 'steps': steps, 'masks': masks,
                           'float': bool(re.fullmatch(r'(float|double)', ret))})
        if addr is None and steps is None:
            self.unbound.append(where + ' (callback without native address)')
        return fn

    def instance(self, struct_name, depth=0):
        """Static instance of a binding struct; returns its C name."""
        body, header = self.h.structs[struct_name]
        # A struct only forward-declared by the function's header needs its
        # defining header in the shim.
        self.headers.add(header)
        name = 'lt_s%d' % Generator.counter
        Generator.counter += 1
        mark = len(self._pending)
        inits = self.fields(struct_name, body, depth)
        self.statics.append('static %s %s = {%s};' % (struct_name, name, ', '.join(inits)))
        for path, btype, addr in self._pending[mark:]:
            self.loads.append(('%s.%s' % (name, path), btype, addr))
        del self._pending[mark:]
        return name

    def okey_in(self, name, keys):
        """A spec list such as "scratch" may name a member by its path suffix."""
        return any('.'.join(self._path[i:] + [name]) in keys for i in range(len(self._path)))

    def okey(self, name):
        """Override key of a member: the longest path suffix named in spec
        "fields" ("library.parts"), else the bare member name."""
        for i in range(len(self._path)):
            key = '.'.join(self._path[i:] + [name])
            if key in self.overrides:
                return key
        return name

    def flat_layout(self, struct_name):
        """(member, type, offset) of a record made only of fixed-width integer
        scalars, with its padded size; None for any other record."""
        out, off, align = [], 0, 1
        for decl, _, _ in statements(self.h.structs[struct_name][0]):
            sm = re.match(r'^(u?int(8|16|32)_t)\s+(\w+)$', decl)
            if not sm:
                return None
            size = int(sm.group(2)) // 8
            off = (off + size - 1) // size * size
            out.append((sm.group(3), sm.group(1), off))
            off += size
            align = max(align, size)
        return (out, (off + align - 1) // align * align) if out else None

    def dict_override_mismatch(self, decl, value):
        # A {"member": "0xADDR"} override shared by name across a spec only
        # applies to a struct pointer that has every listed member; another
        # struct type behind a member of the same name keeps its own binding.
        if not isinstance(value, dict):
            return False
        tm = re.match(r'^(?:const\s+)?(\w+)\s*\*\s*\w+$', decl)
        # A member of that name that is not a struct pointer (a by-value
        # record) keeps its own binding too.
        if not tm:
            return True
        # (a void or scalar pointer, such as a window handle, is no record)
        if tm.group(1) == 'void' or SCALAR.match(tm.group(1)):
            return True
        if tm.group(1) not in self.h.structs:
            return False
        body = self.h.structs[tm.group(1)][0]
        # an element path "cursors[3]" names the array member
        return any(not re.search(r'\b%s\b' % re.escape(k.split('.')[0].split('[')[0]), body) for k in value)

    def fields(self, struct_name, body, depth):
        inits = []
        for decl, trailing, leading in statements(body):
            # The member path names the root to bind or scratch ("layout.highlight").
            where = ('[%s] ' % '.'.join(self._path) if self._path else '') + struct_name + '.' + decl[:60]
            addrs = addresses(trailing) or addresses(leading)
            over = re.search(r'(\w+)\s*(?:\[[^\]]*\])?\s*$', decl)
            if not over or decl.endswith((')', ']')):
                # a function or array pointer member is named inside (*name)
                over = re.search(r'\(\s*\*\s*(?:const\s*\*\s*)?(\w+)\s*\)\s*[\(\[]', decl) or over
            # "int32_t *a,*b" binds each declarator in the loop below, where
            # a spec override replaces that one member's comment address.
            several = len(split_top(decl)) > 1 and '(' not in decl and '{' not in decl
            # A "=EXPR" override names a scalar member; a pointer member of the
            # same name with its own address comment keeps that address.
            okey = self.okey(over.group(1)) if over else None
            constant_over = over and isinstance(self.overrides.get(okey), str) \
                and self.overrides[okey].startswith('=') and addrs \
                and re.search(r'\*\s*%s\s*$' % re.escape(over.group(1)), decl)
            if over and isinstance(self.overrides.get(okey), list):
                # spec "fields": {"member": ["0xADDR", ...]} names the native
                # callee of each element of a callback array.
                addrs = [int(x, 16) for x in self.overrides[okey]]
            elif over and okey in self.overrides and not several and not constant_over                     and not self.dict_override_mismatch(decl, self.overrides[okey]):
                value = self.overrides[okey]
                if isinstance(value, dict):
                    # spec "fields": {"member": "0xADDR[:type]"} binds a C-only
                    # copy of a struct whose members live in separate native
                    # globals; each member is loaded at call time.
                    tm = re.match(r'^(?:const\s+)?(\w+)\s*\*\s*\w+$', decl)
                    copy = 'lt_g%d' % Generator.counter
                    Generator.counter += 1
                    self.statics.append('static %s %s;' % (tm.group(1), copy))
                    if tm.group(1) in self.h.structs:
                        self.headers.add(self.h.structs[tm.group(1)][1])
                    for path, at in value.items():
                        # "&0xADDR" stores the native address itself, such as
                        # the native object a C-only member points at.
                        if at.startswith('&'):
                            self.loads.append(('%s.%s' % (copy, path), '&', int(at[1:], 16)))
                            continue
                        at, _, t = at.partition(':')
                        self.loads.append(('%s.%s' % (copy, path), t or 'int32_t', int(at, 16)))
                    inits.append('.%s = &%s' % (over.group(1), copy))
                    continue
                if value.startswith('*'):
                    # spec "fields": "*0xADDR" - the member holds the value of a
                    # native global (a pointer the native keeps there): it is
                    # loaded at call time and a changed value is stored back.
                    mt = re.match(r'^(.*?)\b%s\s*$' % re.escape(over.group(1)), decl)
                    # A function pointer member (a stored native callback)
                    # travels as the DWORD its global holds.
                    self._pending.append((over.group(1), mt.group(1).strip() if mt else 'uint32_t',
                                          int(value[1:], 16)))
                    continue
                if value.startswith('@'):
                    # spec "fields": "@EXPR" assigns a C expression at call
                    # time, after the case state (a record pointer selected
                    # by a native index global).
                    self._pending.append((over.group(1), '=' + value[1:], 0))
                    continue
                if value.startswith('['):
                    # spec "fields": "[0xBASE,stride,count]" - a C-only DWORD array
                    # (pointer table) whose element i is loaded at call time from
                    # BASE + i*stride (the pixel pointer of each native 64-byte
                    # image record).
                    base, stride, count = (int(x, 0) for x in value[1:-1].split(','))
                    arr = 'lt_a%d' % Generator.counter
                    Generator.counter += 1
                    self.statics.append('static uint32_t %s[%d];' % (arr, count))
                    for i in range(count):
                        self.loads.append(('%s[%d]' % (arr, i), 'uint32_t', base + i * stride))
                    inits.append('.%s = (void *)%s' % (over.group(1), arr))
                    continue
                if value.startswith('='):
                    # spec "fields": "=EXPR" binds a C expression, such as a
                    # normalized C table that has no native overlay.
                    inits.append('.%s = %s' % (over.group(1), value[1:]))
                    continue
                addrs = [int(value, 16)]
            # A member of a function-pointer typedef is a callback like (*name)(...).
            fa = re.match(r'^(\w+)\s+(\w+)\s*\[(\w+)\]$', decl)
            if fa and fa.group(1) in self.h.fn_types:
                # An array of a callback typedef: one trap per element, in
                # the order of its native callees.
                n = int(fa.group(3), 0) if fa.group(3).isdigit() else self.h.consts.get(fa.group(3))
                text = [a for a in addrs if TEXT_START <= a < TEXT_END]
                # (an implicit enum count takes the spec list's length)
                if text and (n is None or len(text) == n):
                    ret, params = self.h.fn_types[fa.group(1)]
                    inits.append('.%s = {%s}' % (fa.group(2), ', '.join(
                        self.trap(ret, params, a, '%s[%d]' % (where, i)) for i, a in enumerate(text))))
                else:
                    self.unbound.append(where + ' (callback array needs %s addresses)' % n)
                continue
            if fa and fa.group(1) in self.h.structs and over and isinstance(self.overrides.get(okey), list):
                # spec "fields": {"step": ["0xADDR", ...]} - an array of records
                # with one callback member each (a user_data and apply pair):
                # element i traps onto the i-th native callee.
                cb = [m for m in re.findall(r'(\w+)\s+(\w+)\s*;', self.h.structs[fa.group(1)][0])
                      if m[0] in self.h.fn_types]
                if len(cb) == 1:
                    ret, params = self.h.fn_types[cb[0][0]]
                    inits.append('.%s = {%s}' % (fa.group(2), ', '.join(
                        '{.%s = %s}' % (cb[0][1], self.trap(ret, params, a, '%s[%d]' % (where, i)))
                        for i, a in enumerate(addrs))))
                    continue
            ft = re.match(r'^(\w+)\s+(\w+)$', decl)
            if ft and ft.group(1) in self.h.fn_types:
                decl = '%s (*%s)(%s)' % (self.h.fn_types[ft.group(1)][0], ft.group(2), self.h.fn_types[ft.group(1)][1])
            fp = re.match(r'^(.*?)\(\s*\*\s*(\w+)\s*\)\s*\((.*)\)$', decl)
            if not fp:
                # A data field never lives in .text (0x00401000-0x0056E24D):
                # an address there names the code that reads the field.
                addrs = [a for a in addrs if not TEXT_START <= a < TEXT_END]
            if self.scratch_unbound and not addrs and decl.startswith(('union', 'struct ')) and '{' in decl:
                self.scratched.append(where)  # an unaddressed inline aggregate stays zero
                continue
            if fp and fp.group(2) in getattr(self, 'standins', {}):
                Generator.fn_counter += 1
                fn = 'lt_sb%d' % Generator.fn_counter
                ptypes = [type_of(q) for q in split_top(fp.group(3)) if q.strip() != 'void']
                self.statics.append('static %s %s(%s) { %s }' % (
                    fp.group(1).strip(), fn, ', '.join(t.replace('(*)', '(*p%d)' % i, 1) if '(*)' in t else '%s p%d' % (t, i) for i, t in enumerate(ptypes)) or 'void',
                    self.standins[fp.group(2)]))
                inits.append('.%s = %s' % (fp.group(2), fn))
                continue
            if fp and fp.group(2) in self.host:
                Generator.fn_counter += 1
                fn = 'lt_h%d' % Generator.fn_counter
                ret = fp.group(1).strip()
                body = '' if ret == 'void' else 'return (%s)(uintptr_t)lt_scratch;' % ret
                self.statics.append('static %s %s() { %s }' % (ret, fn, body))
                inits.append('.%s = (void *)%s' % (fp.group(2), fn))
                continue
            if fp and not addrs:
                # Callback comments also name their native callee without 0x
                # (/* 004E2970 */ or /* 4D63D0 */); only .text addresses count.
                bare = [int(x, 16) for x in re.findall(r'\b(?:00)?([45][0-9A-Fa-f]{5})\b', trailing + ' ' + leading)]
                addrs = [a for a in bare if TEXT_START <= a < TEXT_END][:1]
            # a leading void * user_data is not a native argument
            fp_args = re.sub(r'^\s*void\s*\*\s*\w*\s*,', '', fp.group(3)) if fp else ''
            if fp and not addrs and self.scratch_unbound and (',' in fp_args or
                    type_of(fp_args).replace('const ', '').strip() not in self.h.steps):
                # --scratch-unbound: a callback with no native callee returns
                # zero (scratch for a pointer); one-argument step callbacks stay traps.
                Generator.fn_counter += 1
                fn = 'lt_h%d' % Generator.fn_counter
                ret = fp.group(1).strip()
                body = '' if ret == 'void' else ('return (%s)(uintptr_t)lt_scratch;' % ret if '*' in ret else 'return 0;')
                self.statics.append('static %s %s() { %s }' % (ret, fn, body))
                inits.append('.%s = (void *)%s' % (fp.group(2), fn))
                self.scratched.append(where)
                continue
            if fp:
                inits.append('.%s = %s' % (fp.group(2), self.trap(fp.group(1), fp.group(3), addrs[0] if addrs else None, where)))
                continue
            um = re.match(r'^union\s*\{\s*[\w\s]+?\*\s*(\w+)\s*(?:,[^;{}]*)?(?:;\s*\})?$', decl)
            if um and addrs:
                # An anonymous union of pointer aliases: bind the first member
                # (the field parser ends the union at its inner ';').
                inits.append('.%s = (void *)(uintptr_t)0x%08X' % (um.group(1), addrs[0]))
                continue
            if um and self.scratch_unbound:
                self.scratched.append(where)  # an unaddressed pointer union stays zero
                continue
            if decl.startswith(('union', 'struct ')) and '{' in decl:
                (self.scratched if self.scratch_unbound else self.unbound).append(where + ' (nested aggregate)')
                continue
            parts = split_top(decl)
            first = re.match(r'^(.*?)([\*\s]*)(\(\s*\*\s*\w+\s*\)|\w+)\s*((?:\[[^\]]*\])*)$', parts[0])
            if not first:
                if self.scratch_unbound and re.search(r'\(\s*\*\s*(?:const\s+)?\*\s*\w+\s*\)\s*\(', decl):
                    # --scratch-unbound: a pointer to a callback table stays NULL
                    # (the building info draw catalogue).
                    self.scratched.append(where)
                    continue
                if self.scratch_unbound and '(' not in decl:
                    self.scratched.append(where)  # a multi-dimensional array stays zero
                else:
                    self.unbound.append(where + ' (unparsed)')
                continue
            base = first.group(1).strip()
            declarators = [parts[0][len(base):].strip()] + parts[1:]
            k = 0
            for d in declarators:
                m = re.match(r'^(\**)\s*(?:\(\s*\*\s*(\w+)\s*\)|(\w+))\s*(\[(\w*)\])?', d)
                if not m:
                    self.unbound.append(where + ' (declarator)')
                    continue
                field = m.group(2) or m.group(3)
                is_ptr = bool(m.group(1)) or m.group(2) is not None
                if several and isinstance(self.overrides.get(self.okey(field)), str):
                    value = self.overrides[self.okey(field)]
                    if value.startswith('@'):
                        # "@EXPR" on a multi-declarator line: assigned at call time.
                        self._pending.append((field, '=' + value[1:], 0))
                        k += 1
                        continue
                    inits.append('.%s = %s' % (field, value[1:] if value.startswith('=')
                        else '(void *)(uintptr_t)0x%08X' % int(value, 16)))
                    k += 1
                    continue
                count = int(m.group(5), 0) if m.group(4) and m.group(5) and m.group(5).isdigit()                     else self.h.consts.get(m.group(5)) if is_ptr and m.group(4) and m.group(5) else None
                if m.group(2) is not None:
                    count = None  # pointer to an array
                btype = base.replace('const ', '').replace('volatile ', '')
                btype = re.sub(r'^struct\s+', '', btype.strip())
                if count is None and not is_ptr and m.group(2) is None and m.group(4) and m.group(5)                         and SCALAR.match(btype):
                    # an inline scalar array sized by a named constant (char path[CAP])
                    count = self.h.consts.get(m.group(5))
                if is_ptr and count:
                    vals = []
                    for _ in range(count):
                        vals.append('(void *)(uintptr_t)0x%08X' % addrs[k] if k < len(addrs) else
                                    '(void *)lt_scratch' if self.scratch_unbound else 'NULL')
                        if k >= len(addrs):
                            (self.scratched if self.scratch_unbound else self.unbound).append(where + ' (array element)')
                        k += 1
                    inits.append('.%s = {%s}' % (field, ', '.join(vals)))
                elif is_ptr:
                    if k < len(addrs):
                        inits.append('.%s = (void *)(uintptr_t)0x%08X' % (field, addrs[k])); k += 1
                    elif (field in ('user_data', 'user', 'data') or field.endswith('_user_data')) and btype == 'void':
                        inits.append('.%s = NULL' % field)
                    elif field in self.scratch or self.okey_in(field, self.scratch) or '[scratch]' in (trailing or ''):
                        # a header comment "[scratch]" marks a C-only object
                        # that only a stubbed callee receives
                        inits.append('.%s = (void *)lt_scratch' % field)
                    elif field in NAME_DEFAULTS and not btype.endswith('Context'):
                        # a context pointer named like a native pool (the walker
                        # content of the terrain/house info views) stays generated
                        inits.append('.%s = (void *)(uintptr_t)0x%08X' % (field, NAME_DEFAULTS[field]))
                    elif btype in TYPE_COPIES and m.group(1) == '*':
                        copy = 'lt_g%d' % Generator.counter
                        Generator.counter += 1
                        self.statics.append('static %s %s;' % (btype, copy))
                        for member, at in TYPE_COPIES[btype].items():
                            self.loads.append(('%s.%s' % (copy, member), 'int32_t', at))
                        inits.append('.%s = &%s' % (field, copy))
                    elif btype in self.h.structs and (BINDING_SUFFIX.search(btype) or btype in self.bind
                            or btype in DEFAULT_BIND) and depth < 6 and m.group(1) == '*':
                        self._path.append(field)
                        inits.append('.%s = &%s' % (field, self.instance(btype, depth + 1)))
                        self._path.pop()
                    elif self.scratch_unbound:
                        inits.append('.%s = (void *)lt_scratch' % field)
                        self.scratched.append(where)
                    else:
                        self.unbound.append(where + ' (pointer %s without address)' % field)
                elif btype in self.h.structs and not count and k < len(addrs) and m.group(4)                         and self.flat_layout(btype) and (m.group(5).isdigit() or m.group(5) in self.h.consts):
                    # An embedded record array the native keeps at a global
                    # (the rich-text link table): each scalar member of each
                    # element is its own call-time load and changed store.
                    layout, size = self.flat_layout(btype)
                    n = int(m.group(5), 0) if m.group(5).isdigit() else self.h.consts[m.group(5)]
                    for i in range(n):
                        for member, t, off in layout:
                            self._pending.append(('%s[%d].%s' % (field, i, member), t, addrs[k] + i * size + off))
                    k += 1
                elif btype in self.h.structs and not count:
                    mark = len(self._pending)
                    self._path.append(field)
                    inner = self.fields(btype, self.h.structs[btype][0], depth + 1)
                    self._path.pop()
                    self._pending[mark:] = [('%s.%s' % (field, p), t, a)
                                            for p, t, a in self._pending[mark:]]
                    n = (int(m.group(5), 0) if m.group(5).isdigit() else self.h.consts.get(m.group(5))) \
                        if m.group(4) and m.group(5) else None
                    if m.group(4) and not n:
                        n = 1  # implicit enum count: bind element 0, the rest stay zero
                    if n:
                        # An embedded struct array: every element gets the same
                        # bindings; call-time loads stay with element 0.
                        self._pending[mark:] = [(p.replace(field + '.', field + '[0].', 1), t, a)
                                                for p, t, a in self._pending[mark:]]
                        inits.append('.%s = {%s}' % (field, ', '.join(['{%s}' % ', '.join(inner)] * n)))
                    else:
                        inits.append('.%s = {%s}' % (field, ', '.join(inner)))
                elif not count and k < len(addrs) and SCALAR.match(btype):
                    # A scalar the native reads from a global: load it from
                    # the same address at call time, after the case state.
                    self._pending.append((field, btype, addrs[k])); k += 1
                elif count and not is_ptr and k < len(addrs) and SCALAR.match(btype) and count <= 256:
                    # A scalar array the native keeps at a global: every
                    # element is its own call-time load and changed store.
                    size = 1 if re.search(r'8_t|char|bool', btype) else (2 if re.search(r'16_t|short', btype) else 4)
                    if len(addrs) - k >= count:
                        # one address per element (scattered globals)
                        for i in range(count):
                            self._pending.append(('%s[%d]' % (field, i), btype, addrs[k + i]))
                        k += count
                    else:
                        for i in range(count):
                            self._pending.append(('%s[%d]' % (field, i), btype, addrs[k] + i * size))
                        k += 1
                elif field in self.scratch:
                    inits.append('.%s = 0' % field)
                elif self.scratch_unbound:
                    self.scratched.append(where)
                else:
                    self.unbound.append(where + ' (scalar %s)' % field)
        return inits


# ---------------------------------------------------------------- prepare

def platform_objects():
    """spec "objects": ["windows_debug_frame"] - host platform sources the library
    leaves out, linked from the bootstrap build's object directory."""
    names = sorted({o for v in SPEC.values() if isinstance(v, dict) for o in v.get('objects', [])})
    d = os.path.join(os.path.dirname(LIB), '..', 'pharaoh_clean_bootstrap.dir', 'Release')
    return ''.join(' "%s"' % os.path.abspath(os.path.join(d, n + '.obj')) for n in names)


def native_direct_calls(start):
    """Direct call targets reachable in the native control flow from start."""
    sys.path.insert(0, DEPS)
    import capstone
    if not hasattr(native_direct_calls, 'pe'):
        pe = load_pe(EXE)
        native_direct_calls.pe = (pe[0], pe[4])
    data, secs = native_direct_calls.pe
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    def off(va):
        for sva, vs, raw, rs in secs:
            if sva <= va < sva + max(vs, rs):
                return raw + va - sva
    seen, todo, out = set(), [start], []
    while todo:
        va = todo.pop()
        while va not in seen and len(seen) < 4000 and off(va) is not None:
            seen.add(va)
            i = next(md.disasm(data[off(va):off(va) + 16], va), None)
            if i is None:
                break
            m, target = i.mnemonic, i.op_str.startswith('0x') and int(i.op_str, 16)
            if m == 'call' and target and target not in out and not 0x00560000 <= target < 0x00570000:
                out.append(target)
            if m.startswith('ret'):
                break
            if m == 'jmp':
                if not target:
                    break
                va = target
                continue
            if m.startswith(('j', 'loop')) and target:
                todo.append(target)
            va = i.address + i.size
    return out


def function_entries(args):
    fmap = json.load(open(os.path.join(CLEAN, 'evidence', 'function-map.json'), encoding='utf-8'))
    entries = fmap if isinstance(fmap, list) else fmap.get('functions', fmap.get('entries', []))
    by_addr = {e['address'].upper(): e for e in entries if isinstance(e, dict) and 'address' in e}
    wanted = []
    if args.addresses:
        wanted = [a.strip().upper().replace('0X', '0x') for a in args.addresses.split(',')]
    else:
        for path in sorted(glob.glob(os.path.join(CLEAN, args.evidence))):
            ev = json.load(open(path, encoding='utf-8'))
            for a in ev.get('functions', ev.get('entries', {})):
                wanted.append((a['address'] if isinstance(a, dict) else a).upper().replace('0X', '0x'))
    out = []
    for a in wanted:
        e = by_addr.get(a.upper())
        # spec.json may name the header of a function-map entry that has none.
        header = SPEC.get(a.upper().replace('0X', '0x'), {}).get('header')
        if e and not e.get('header') and header:
            e = dict(e, header=header)
        # spec "callees": tail-jump targets the evidence does not list as calls
        # (the thunk 0x004CC350 is a bare jmp); they are stubbed like callees.
        extra = SPEC.get(a.upper().replace('0X', '0x'), {}).get('callees')
        # spec "stub_callees": an entry whose evidence lists no callees takes
        # the direct calls of its native control flow, so they are stubbed.
        if e and 'native_callees' not in e and SPEC.get(a.upper().replace('0X', '0x'), {}).get('stub_callees'):
            e = dict(e, native_callees=['0x%08X' % t for t in native_direct_calls(int(a, 16))])
        if e and extra:
            e = dict(e, native_callees=list(e.get('native_callees', [])) + extra)
        if e and e.get('header'):
            out.append(e)
    return out


def prepare(args):
    os.makedirs(OUT, exist_ok=True)
    headers = Headers()
    meta, shims, includes, aliases = [], [], set(), []
    fm = json.load(open(os.path.join(CLEAN, 'evidence', 'function-map.json'), encoding='utf-8'))
    fe = fm if isinstance(fm, list) else fm.get('functions', fm.get('entries', []))
    cname_of = {int(x['address'], 16): x['name'] for x in fe if isinstance(x, dict) and 'address' in x}
    for e in function_entries(args):
        addr = int(e['address'], 16)
        name = e['name']
        proto = headers.protos.get(name)
        # An inactive header may declare the same name: prefer the mapped one.
        own = (e.get('header') or '').replace('game/include/', '')
        if (name, own) in headers.proto_by_header:
            proto = (headers.proto_by_header[(name, own)], own)
        prefer_structs(headers, proto[1] if proto else own)
        record = {'address': '0x%08X' % addr, 'name': name, 'skip': None}
        meta.append(record)
        alias_mark = len(aliases)
        if not proto:
            record['skip'] = 'prototype not found'
            continue
        text = ' '.join(proto[0].split())
        m = re.match(r'^(.*?)\b%s\s*\((.*)\)$' % name, text)
        ret, params = m.group(1).strip(), m.group(2)
        g = Generator(headers, SPEC.get('0x%08X' % addr, {}).get('fields'),
                      SPEC.get('0x%08X' % addr, {}).get('scratch'),
                      SPEC.get('0x%08X' % addr, {}).get('bind'),
                      SPEC.get('0x%08X' % addr, {}).get('host'))
        g.scratch_unbound = args.scratch_unbound or SPEC.get('0x%08X' % addr, {}).get('scratch_unbound', False)
        g.trap_skip = set(SPEC.get('0x%08X' % addr, {}).get('trap_skip', []))
        # spec "c_standin": {"field": "C body"} - a C-only callback with no
        # native code (the SEH guard's run) gets a stand-in compiled into the
        # harness; its parameters are named p0, p1, ... in declaration order.
        g.standins = SPEC.get('0x%08X' % addr, {}).get('c_standin', {})
        g.trap_result = SPEC.get('0x%08X' % addr, {}).get('trap_result', {})
        # spec "named_traps": {"NAME": ["RET", "PARAMS", "0xNATIVE"]} - a trap the
        # shim_code can reach by NAME through a "@EXPR" field (a C action table
        # built beside native rows whose code pointers name the same stubs).
        for tn, (tr, tp, ta) in SPEC.get('0x%08X' % addr, {}).get('named_traps', {}).items():
            fn = g.trap(tr, tp, int(ta, 16), 'named trap ' + tn)
            g.statics.append('static %s (*const %s)(%s) = %s;' % (tr, tn, tp, fn))
        call_args, native = [], []
        # spec "native_head": ["0xVALUE", ...] - constant native stack words
        # before the parameters, for a native argument the C keeps in its
        # context (the stream _output takes first; a "fields" "@EXPR" gives
        # the C the same object).
        for v in SPEC.get('0x%08X' % addr, {}).get('native_head', []):
            native.append({'type': 'int32_t', 'pointer': False, 'width': 4, 'const': int(v, 16)})
        # spec "context": a struct name for a `void *` parameter that is really
        # that bound context (table entries such as the house evolve functions).
        spec_ctx = SPEC.get('0x%08X' % addr, {}).get('context')
        # spec "params": {"name": "0xADDRESS"} - a parameter the native reads from
        # a global: a pointer gets the address, a scalar the value stored there.
        # "0xBASE+0xSTRIDE*": the native takes a record index where the C takes the
        # record pointer (a player id for the player record, for example).
        # "0xBASE+0xSTRIDE*[0xGLOBAL]": the record of the index stored at GLOBAL
        # (the current player's record, for example).
        # "=VALUE": a constant the native has built in (a record stride).
        spec_params = {k: v if v.endswith(('*', ']')) or v.startswith(('=', '!')) else int(v, 16)
                       for k, v in SPEC.get('0x%08X' % addr, {}).get('params', {}).items()}
        # spec "native_unused": [i, ...] - native stack words the native never
        # reads (a dead argument of 0x00455CA0); they get random values and no
        # C parameter, and the C parameters that follow move past them.
        unused_words = set(SPEC.get('0x%08X' % addr, {}).get('native_unused', []))
        late_slots = {}
        for p in split_top(params):
            if p == 'void':
                continue
            while len(native) in unused_words:
                native.append({'type': 'int32_t', 'pointer': False, 'width': 4,
                               'name': 'unused_%d' % len(native)})
            t = type_of(p)
            bt = re.sub(r'^struct\s+', '', t.replace('const ', '').replace('*', '').strip())
            fn_type = headers.fn_types.get(bt) if '*' not in t else None
            inline_fn = re.match(r'^(.*?)\(\s*\*\s*(\w+)\s*\)\s*\((.*)\)$', ' '.join(p.split()))
            if inline_fn and fn_type is None and isinstance(spec_params.get(inline_fn.group(2)), int):
                # An inline function-pointer parameter, void (*callback)(void),
                # trapped onto the native callee spec "params" names for it.
                cb_name, at = inline_fn.group(2), spec_params[inline_fn.group(2)]
                call_args.append(g.trap(inline_fn.group(1).strip(), inline_fn.group(3).strip(), at,
                                        'parameter ' + cb_name))
                if cb_name in SPEC.get('0x%08X' % addr, {}).get('callback_args', []):
                    native.append({'type': 'int32_t', 'pointer': False, 'width': 4, 'const': at})
                    aliases.append('(const void *)%s, (const void *)(uintptr_t)0x%08X' % (call_args[-1], at))
                continue
            if fn_type and isinstance(spec_params.get(param_name(p)), int):
                # spec "params": {"callback": "0xADDR"} traps a function-pointer
                # parameter onto the native method (a virtual slot, for example).
                call_args.append(g.trap(fn_type[0], fn_type[1], spec_params[param_name(p)],
                                        'parameter ' + param_name(p)))
                # spec "callback_args": the native also takes the callback's
                # address as a stack argument (__ehvec_dtor's destructor).
                if param_name(p) in SPEC.get('0x%08X' % addr, {}).get('callback_args', []):
                    native.append({'type': 'int32_t', 'pointer': False, 'width': 4,
                                   'const': spec_params[param_name(p)]})
                    # A stored callback pointer stands for the native one.
                    aliases.append('(const void *)%s, (const void *)(uintptr_t)0x%08X'
                                   % (call_args[-1], spec_params[param_name(p)]))
                continue
            if '(*' in p:
                g.unbound.append('callback parameter ' + ' '.join(p.split()))
                call_args.append('0')
                continue
            if param_name(p) not in spec_params and t.count('*') == 1 and \
                    (param_name(p), bt) in POOL_PARAMS:
                spec_params[param_name(p)] = POOL_PARAMS[(param_name(p), bt)]
            if param_name(p) in spec_params:
                at = spec_params[param_name(p)]
                if isinstance(at, str) and at.startswith('='):
                    expr = at[1:]
                    # "$A<n>": the native stack word n, which may sit behind a later
                    # C parameter (the font id after the text of 0x004CBF30).
                    # "$T:member:0xNATIVE": a trap for a callback member of the
                    # parameter's struct, aliased to the native callee (a font's
                    # glyph blitter 0x0053E590).
                    for t_fld, t_na in re.findall(r'\$T:(\w+):(0x[0-9A-Fa-f]+)', expr):
                        fm = re.search(r'(\w+)\s*\(\s*\*\s*%s\s*\)\s*\(([^;]*)\)\s*;' % t_fld, headers.structs[bt][0]) if bt in headers.structs else None
                        if not fm:
                            g.unbound.append('expression callback ' + t_fld)
                            continue
                        t_fn = g.trap(fm.group(1), fm.group(2), int(t_na, 16), 'member ' + t_fld)
                        aliases.append('(const void *)%s, (const void *)(uintptr_t)0x%08X' % (t_fn, int(t_na, 16)))
                        expr = expr.replace('$T:%s:%s' % (t_fld, t_na), t_fn)
                    for n_at in re.findall(r'\$A(\d+)', expr):
                        late_slots[int(n_at)] = param_name(p)
                    expr = re.sub(r'\$A(\d+)', lambda m_at: '(uint32_t)a[%s]' % m_at.group(1), expr)
                    if '$I' in expr:
                        # "$I" is a native stack index the C reads through a
                        # logical view (a building id behind an overlay view).
                        idx = len(native)
                        native.append({'type': 'int32_t', 'pointer': False, 'width': 4, 'index': True,
                                       'name': param_name(p)})
                        expr = expr.replace('$I', '(uint32_t)a[%d]' % idx)
                    call_args.append('(%s)(%s)' % (t, expr))
                    continue
                if isinstance(at, str) and at.startswith('!'):
                    # "!0xADDR": the native also takes this pointer on its
                    # stack; both sides receive the fixed address (a length
                    # cell whose value "memory" bounds).
                    idx = len(native)
                    native.append({'type': 'int32_t', 'pointer': False, 'width': 4,
                                   'const': int(at[1:], 16)})
                    call_args.append('(%s)(uintptr_t)a[%d]' % (t, idx))
                    continue
                if isinstance(at, str) and at.endswith(']'):
                    base, rest = at.split('+')
                    stride, glob_at = rest[:-1].split('*[')
                    call_args.append('(%s)(uintptr_t)(0x%08Xu + 0x%Xu * *(volatile uint32_t *)(uintptr_t)0x%08Xu)'
                                     % (t, int(base, 16), int(stride, 16), int(glob_at, 16)))
                    continue
                if isinstance(at, str):
                    base, stride = (int(x, 16) for x in at[:-1].split('+'))
                    idx = len(native)
                    native.append({'type': 'int32_t', 'pointer': False, 'width': 4, 'index': True,
                                   'name': param_name(p)})
                    call_args.append('(%s)(uintptr_t)(0x%08Xu + 0x%Xu * (uint32_t)a[%d])' % (t, base, stride, idx))
                    continue
                call_args.append('(%s)(uintptr_t)0x%08X' % (t, at) if '*' in t else
                                 '*(volatile %s *)(uintptr_t)0x%08X' % (t, at))
                continue
            if spec_ctx and t == 'void *':
                call_args.append('&' + g.instance(spec_ctx))
                spec_ctx = None
                continue
            # spec "bind": ["StructName"] binds a parameter struct like a context
            # when its name has no binding suffix (PharaohListScrollInput).
            # spec "raw": ["StructName"] passes a heap work area with the native
            # layout as plain scratch memory instead of binding its fields
            # (the PK explode context); "memory" may pin scratch DWORDs.
            if bt in headers.structs and (BINDING_SUFFIX.search(bt) or bt in SPEC.get('0x%08X' % addr, {}).get('bind', [])) \
                    and bt not in SPEC.get('0x%08X' % addr, {}).get('raw', []) \
                    and t.count('*') == 1:
                call_args.append('&' + g.instance(bt))
            else:
                # spec "byval": {"param": DWORDS} - a struct passed by value
                # fills that many native stack DWORDs (0x0040CB40's 16-byte
                # menu option); the C receives the same bytes.
                byval = SPEC.get('0x%08X' % addr, {}).get('byval', {}).get(param_name(p))
                if byval and '*' not in t:
                    idx = len(native)
                    for k in range(byval):
                        native.append({'type': 'uint32_t', 'pointer': False, 'width': 4,
                                       'name': '%s_%d' % (param_name(p), k)})
                    call_args.append('*(const %s *)(const void *)&a[%d]' % (bt, idx))
                    continue
                # A typedef enum passes as an int like any scalar.
                if bt.startswith('Pharaoh') and '*' not in t and bt not in headers.enums:
                    g.unbound.append('by-value struct parameter ' + p)
                if p.strip() == '...':
                    # spec "variadic": {"count": N, "pointers": [i, ...]} - the
                    # call passes N DWORD arguments after the fixed ones (pointers
                    # into scratch at the listed indexes), on both sides alike.
                    va = SPEC.get('0x%08X' % addr, {}).get('variadic')
                    if not va:
                        g.unbound.append('variadic parameter list')
                        continue
                    for k in range(va['count']):
                        idx = len(native)
                        native.append({'type': 'uint32_t', 'pointer': k in va.get('pointers', []), 'width': 4,
                                       'name': 'vararg_%d' % k})
                        call_args.append('a[%d]' % idx)
                    continue
                idx = len(native)
                if re.match(r'^(const\s+)?u?int64_t$', t.strip()):
                    # A 64-bit scalar takes two stack DWORDs, low first.
                    for half in ('lo', 'hi'):
                        native.append({'type': 'uint32_t', 'pointer': False, 'width': 4,
                                       'name': '%s_%s' % (param_name(p), half)})
                    call_args.append('(%s)((uint64_t)a[%d] | ((uint64_t)a[%d] << 32))' % (t, idx, idx + 1))
                    continue
                if re.match(r'^(const\s+)?double$', t.strip()):
                    # A double takes two stack DWORDs; its bits pass unchanged.
                    for half in ('lo', 'hi'):
                        native.append({'type': 'uint32_t', 'pointer': False, 'width': 4,
                                       'name': '%s_%s' % (param_name(p), half)})
                    call_args.append('*(const double *)(const void *)&a[%d]' % idx)
                    continue
                native.append({'type': t, 'pointer': '*' in t, 'width': 1 if re.search(r'u?int8_t|bool|char$', t) else 2 if 'int16_t' in t else 4,
                               'name': param_name(p)})
                if re.match(r'^(const\s+)?float$', t.strip()):
                    # The float's bits pass unchanged, as on the native stack.
                    call_args.append('*(const float *)(const void *)&a[%d]' % idx)
                else:
                    expr = '(%s)(uintptr_t)a[%d]' % (t, idx)
                    # spec "raw_callbacks": {"field": "0xNATIVE"} stores a trap in a
                    # callback member of a "raw" work area before the call; "memory"
                    # gives the native copy the native address (PK explode write).
                    rcb = SPEC.get('0x%08X' % addr, {}).get('raw_callbacks', {})
                    if bt in SPEC.get('0x%08X' % addr, {}).get('raw', []) and rcb:
                        sets = []
                        for fld, na in rcb.items():
                            fm = re.search(r'(\w+)\s+%s\s*;' % re.escape(fld), headers.structs[bt][0])
                            ft = headers.fn_types.get(fm.group(1)) if fm else None
                            if not ft:
                                g.unbound.append('raw callback ' + fld)
                                continue
                            fn = g.trap(ft[0], ft[1], int(na, 16), 'raw member ' + fld)
                            aliases.append('(const void *)%s, (const void *)(uintptr_t)0x%08X' % (fn, int(na, 16)))
                            sets.append('(%s)->%s = %s' % (expr, fld, fn))
                        expr = '(%s)' % ', '.join(sets + [expr])
                    call_args.append(expr)
        for n_at in sorted(late_slots):
            while len(native) <= n_at:
                native.append({'type': 'int32_t', 'pointer': False, 'width': 4,
                               'name': late_slots[n_at] if len(native) == n_at else 'unused_%d' % len(native)})
        width = 0 if ret == 'void' else (1 if re.search(r'u?int8_t$|bool$', ret) and '*' not in ret else
                                         2 if re.search(r'u?int16_t$', ret) and '*' not in ret else 4)
        # A PharaohPercentageScaleStatus return models the native idiv fault
        # (status 1); the native returns nothing, so it is compared as void.
        # A PharaohPercentageScaleResult carries the native EAX in .value.
        # The walker phrase status and result have the same shape (status 0 is
        # the value, the others model the native idiv fault).
        scale_status = ret.replace('const ', '').strip() in (
            'PharaohPercentageScaleStatus', 'PharaohWalkerPhraseStatus',
            'PharaohCityBuildingGhostResult',  # a void native with a binding report
            'PharaohMouseUpdateStatus')
        # A {status, value} result carries the native EAX in its value member.
        scale_result = {'PharaohPercentageScaleResult': 'value', 'PharaohWalkerPhraseResult': 'value',
                        'PharaohFoodSupplyQueryResult': 'value',
                        'PharaohUnitDirectionResult': 'direction'}.get(ret.replace('const ', '').strip())
        if scale_result == 'direction':
            width = 1  # a BYTE direction in AL
        if scale_status:
            width = 0
        # spec "void": a native that returns nothing whose C returns a host
        # diagnostic (rows drawn); EAX is not compared.
        if SPEC.get('0x%08X' % addr, {}).get('void'):
            width = 0
        # spec "ret_width": the logical result width in bytes the native
        # consumers read (a child that writes only AX leaves the rest of EAX
        # as the caller's live value; 0x005605A0's caller tests only AL).
        if 'ret_width' in SPEC.get('0x%08X' % addr, {}):
            width = SPEC['0x%08X' % addr]['ret_width']
        # A float/double/long double result is left in ST0 by both sides; the
        # shim returns double so cl.exe leaves the C result there too.
        fret = bool(re.search(r'\b(float|double)$', ret.strip())) and '*' not in ret
        if fret:
            width = 0
        trap_addrs = {tr['native'] for tr in g.traps}
        direct = []
        # spec "real": native leaf callees the C inlines; they run for real on the
        # native side instead of being stubbed.
        real = {int(x, 16) for x in SPEC.get('0x%08X' % addr, {}).get('real', [])}
        # spec "direct": callees a context callback also names but the C calls
        # as its own C owner; they are stubbed as direct callees, not trapped.
        forced = {int(x, 16) for x in SPEC.get('0x%08X' % addr, {}).get('direct', [])}
        for c in e.get('native_callees', []):
            # An import named by DLL (KERNEL32.CreateDirectoryA) is an IAT slot, not code.
            if not c.startswith('0x'):
                continue
            ca = int(c, 16)
            if ca in real:
                continue
            if ca == addr or (ca in trap_addrs and ca not in forced) or (0x00560000 <= ca < 0x00570000 and ca not in forced):
                continue  # self, callbacks, native CRT (runs for real on both sides)
            cn = cname_of.get(ca, '')
            if re.search(r'no_?op|noop|x87|_crt_', cn) and ca not in forced:
                continue
            cp = headers.protos.get(cn)
            ret_ptr = bool(cp and re.match(r'^[^(]*\*\s*\w+\s*\(', ' '.join(cp[0].split())))
            # A C callee returning a {PharaohPercentageScaleStatus status; value}
            # struct gets it in EDX:EAX (cl.exe, 8 bytes): the stub reports a
            # plain value (status 0) with the stub value in EDX.
            rm = cp and re.match(r'^\s*(?:const\s+)?(Pharaoh\w+)\s+\w+\s*\(', ' '.join(cp[0].split()))
            body = headers.structs.get(rm.group(1)) if rm else None
            pair = bool(body and re.match(r'^\s*PharaohPercentageScaleStatus\s+status\s*;', body[0]))
            # A C callee returning only PharaohPercentageScaleStatus reports a
            # divide the native would fault on; a native caller ignores EAX,
            # so the stub returns the value status.
            status = bool(rm and rm.group(1) == 'PharaohPercentageScaleStatus')
            direct.append({'native': c, 'ptr': ret_ptr, 'status_pair': pair,
                           'status_only': status})
        # A first pointer parameter bound to a global is the receiver a thiscall
        # native takes in ECX (the campaign index at 0x006FDD08 for 0x0041BA80).
        first = [q for q in split_top(params) if q != 'void'][:1]
        if first and '*' in type_of(first[0]) and isinstance(spec_params.get(param_name(first[0])), int):
            record['receiver'] = spec_params[param_name(first[0])]
        record.update({'ret': width, 'native': native, 'traps': g.traps, 'unbound': g.unbound,
                       'header': e['header'], 'shim': 'lt_shim_%08X' % addr, 'direct': direct,
                       'fret': fret})
        if ret.startswith('Pharaoh') and '*' not in ret and not (scale_status or scale_result):
            g.unbound.append('struct return')
        if g.unbound:
            record['skip'] = 'unbound: ' + '; '.join(sorted(set(g.unbound))[:4])
            # A skipped function's traps are not emitted, nor are its aliases.
            del aliases[alias_mark:]
            continue
        if g.scratched:
            record['scratched'] = len(set(g.scratched))
        includes.add(e['header'].replace('game/include/', ''))
        includes.update(g.headers)
        # spec "include": headers a "params" expression names (a table).
        includes.update(SPEC.get('0x%08X' % addr, {}).get('include', []))
        call = '%s(%s)' % (name, ', '.join(call_args))
        if scale_result:
            call = '(%s).%s' % (call, scale_result)
        # Scalar copies loaded from native globals are stored back after the
        # call, so a C write to the copy is compared with the native's write.
        # Only a changed copy is stored: an unchanged one would undo a write
        # that reached the global through another path (an aliasing array
        # index, or a second copy of the same global).
        scalar = [(i, lv, t, a) for i, (lv, t, a) in enumerate(g.loads) if t != '&' and t[0] != '=']
        saves = ''.join('%s lt_o%d = %s; ' % (t, i, lv) for i, lv, t, a in scalar)
        aliases.extend('(const void *)&%s, (const void *)(uintptr_t)0x%08X' % (lv, a) for i, lv, t, a in scalar)
        # spec "aliases": {"C expression": "0xNATIVE"} - C data the native
        # has at a fixed address (a named debug string) compares as that address.
        aliases.extend('(const void *)(%s), (const void *)(uintptr_t)0x%08X' % (ex, int(na, 16))
                       for ex, na in SPEC.get('0x%08X' % addr, {}).get('aliases', {}).items())
        stores = ''.join('if (%s != lt_o%d) *(%s volatile *)(uintptr_t)0x%08X = %s; ' % (lv, i, t, a, lv)
                         for i, lv, t, a in scalar)
        if stores:
            body = ('%s; %sreturn 0;' % (call, stores)) if width == 0 else \
                'uint32_t lt_r = (uint32_t)%s; %sreturn lt_r;' % (call, stores)
        else:
            body = (call + '; return 0;') if width == 0 else 'return (uint32_t)%s;' % call
        body = ''.join(('%s = (void *)(uintptr_t)0x%08X; ' % (lv, a)) if t == '&' else
                       ('%s = %s; ' % (lv, t[1:])) if t[0] == '=' else
                       '%s = *(%s const *)(uintptr_t)0x%08X; ' % (lv, t, a)
                       for lv, t, a in g.loads) + saves + body
        if record.get('fret'):
            body = body.replace(call + '; ', 'double lt_f = (double)' + call + '; ', 1).replace('return 0;', 'return lt_f;')
        shims.append(('/* %s %s */\n%s\n__declspec(dllexport) ' + ('double' if record.get('fret') else 'uint32_t') +
                     ' __cdecl lt_shim_%08X(const uint32_t *a)\n{\n    (void)a;\n    %s\n}\n')
                     % (record['address'], name, '\n'.join(
                         # spec "shim_code": C helpers placed before the shim, which a
                         # "fields" override can name (an x87 operation the C takes as
                         # a host callback).
                         ([SPEC.get('0x%08X' % addr, {})['shim_code']]
                          if 'shim_code' in SPEC.get('0x%08X' % addr, {}) else []) + g.statics),
                        addr, body))
    src = ['/* Generated by tools/unicorn_diff/lt_diff.py prepare. */', '#include <stdint.h>', '#include <string.h>',
           'static uint8_t lt_scratch[0x10000];']
    src += ['#include "%s"' % h for h in sorted(includes)]
    src += ['#pragma warning(disable: 4100 4152 4244 4267 4305 4306 4312 4024 4047 4090 4133)',
            '__declspec(dllexport) __declspec(noinline) uint32_t __cdecl lt_trap(uint32_t id, uint32_t n, ...)',
            '{ volatile uint32_t v = id ^ n; return v; }']
    src += shims
    # A copy's address passed to a callback stands for its native global.
    src.append('__declspec(dllexport) const void *const lt_alias[] = {%s};'
               % ', '.join(aliases + ['0', '0']))
    open(os.path.join(OUT, 'shims.c'), 'w', encoding='utf-8').write('\n'.join(src))
    json.dump(meta, open(os.path.join(OUT, 'meta.json'), 'w'), indent=1)
    bat = os.path.join(OUT, 'build.bat')
    inc = os.path.join(CLEAN, 'game', 'include')
    # The Release library is built with /MD; its __imp_ references to CRT
    # functions are satisfied from the static CRT through generated pointers.
    imports = set()
    for attempt in range(3):
        open(os.path.join(OUT, 'imports.c'), 'w').write(
            '/* Generated: __imp_ pointers onto the static CRT. */\n' + ''.join(
                'extern void %s(void);\nvoid *_imp_%s = (void *)%s;\n' % (d[1:], d, d[1:]) for d in sorted(imports)))
        open(bat, 'w').write('\r\n'.join([
            '@echo off', 'call "%s" >nul' % VCVARS, 'cd /d "%s"' % OUT,
            'cl.exe /nologo /std:c11 /W1 /O2 /GS- /MT /I"%s" /c shims.c imports.c || exit /b 1' % inc,
            'link.exe /nologo /DLL /NOENTRY /MACHINE:X86 /BASE:0x%08X /FIXED /DYNAMICBASE:NO /OPT:REF /NODEFAULTLIB:MSVCRT '
            '/MAP:shims.map /OUT:shims.dll shims.obj imports.obj%s "%s" libcmt.lib libvcruntime.lib libucrt.lib kernel32.lib user32.lib '
            'gdi32.lib winmm.lib ole32.lib shell32.lib advapi32.lib ddraw.lib dxguid.lib >link.log || exit /b 1'
            % (DLL_BASE, platform_objects(), LIB)]))
        r = subprocess.run(['cmd', '/c', bat], capture_output=True, text=True)
        log = open(os.path.join(OUT, 'link.log'), encoding='mbcs', errors='replace').read() \
            if os.path.exists(os.path.join(OUT, 'link.log')) else ''
        missing = set(re.findall(r'__imp_(_\w+)', log)) - imports
        if r.returncode == 0 or not missing:
            break
        imports |= missing
    ok = sum(1 for m in meta if not m['skip'])
    print('functions %d, shims %d, skipped %d, build %s' % (len(meta), ok, len(meta) - ok,
          'ok' if r.returncode == 0 else 'FAILED'))
    if r.returncode != 0:
        print((r.stdout + r.stderr)[-1500:])


# ---------------------------------------------------------------- run

def load_pe(path):
    data = open(path, 'rb').read()
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    nsec = struct.unpack_from('<H', data, pe + 6)[0]
    opt = pe + 24
    base = struct.unpack_from('<I', data, opt + 28)[0]
    size = struct.unpack_from('<I', data, opt + 56)[0]
    hdr = struct.unpack_from('<I', data, opt + 60)[0]
    table = opt + struct.unpack_from('<H', data, pe + 20)[0]
    secs = []
    for i in range(nsec):
        o = table + i * 40
        vsize, va, rsize, raw = struct.unpack_from('<IIII', data, o + 8)
        secs.append((base + va, vsize, raw, rsize))
    exports = {}
    edir = struct.unpack_from('<I', data, opt + 96)[0]
    def rva_off(rva):
        for va, vs, raw, rs in secs:
            if va - base <= rva < va - base + max(vs, rs):
                return raw + rva - (va - base)
    if edir:
        e = rva_off(edir)
        n_names, f_rva, n_rva, o_rva = struct.unpack_from('<IIII', data, e + 24)[0], *struct.unpack_from('<III', data, e + 28)
        for i in range(n_names):
            nm_off = rva_off(struct.unpack_from('<I', data, rva_off(n_rva) + 4 * i)[0])
            nm = data[nm_off:data.index(b'\0', nm_off)].decode()
            ordn = struct.unpack_from('<H', data, rva_off(o_rva) + 2 * i)[0]
            exports[nm] = base + struct.unpack_from('<I', data, rva_off(f_rva) + 4 * ordn)[0]
    return data, base, size, hdr, secs, exports


def pe_imports(img):
    """Import-by-name IAT slots of a loaded image: {name: slot address}."""
    data, base, _, _, secs, _ = img
    opt = struct.unpack_from('<I', data, 0x3c)[0] + 24
    def rva_off(rva):
        for va, vs, raw, rs in secs:
            if va - base <= rva < va - base + max(vs, rs):
                return raw + rva - (va - base)
    slots, idir = {}, struct.unpack_from('<I', data, opt + 96 + 8)[0]
    o = rva_off(idir) if idir else None
    while o is not None:
        lookup, _, _, name_rva, iat = struct.unpack_from('<IIIII', data, o)
        if not name_rva:
            break
        lo, i = rva_off(lookup or iat), 0
        while True:
            entry = struct.unpack_from('<I', data, lo + 4 * i)[0]
            if not entry:
                break
            if not entry & 0x80000000:
                no = rva_off(entry) + 2
                slots.setdefault(data[no:data.index(b'\0', no)].decode(), base + iat + 4 * i)
            i += 1
        o += 20
    return slots


def native_abi(md, data, secs, starts, addr):
    i = bisect.bisect_right(starts, addr)
    end = starts[i] if i < len(starts) else addr + 0x2000
    code = None
    for va, vs, raw, rs in secs:
        if va <= addr < va + max(vs, rs):
            code = data[raw + addr - va: raw + end - va]
    md.detail = True
    ret_imm, first, tables = None, {}, []
    for ins in md.disasm(code or b'', addr):
        # A switch jump table (and its index bytes) follows the body; decoding
        # it as code would invent register inputs (jecxz at 0x004C0F04).
        if any(ins.address >= t for t in tables):
            break
        if ins.mnemonic == 'jmp':
            m = re.search(r'\[\w+\*4 \+ (0x[0-9a-f]+)\]', ins.op_str)
            if m and int(m.group(1), 16) > addr:
                tables.append(int(m.group(1), 16))
        if ins.mnemonic == 'ret' and ret_imm is None:
            ret_imm = int(ins.op_str, 0) if ins.op_str else 0
        if ins.mnemonic == 'push' and ins.op_str in ('ecx', 'edx'):
            continue  # stack reservation, not a register argument
        if ins.mnemonic in ('pushal', 'pushad'):
            continue  # saves every register (0x00428C00), not a register argument
        ops = [o.strip() for o in ins.op_str.split(',')]
        if (ins.mnemonic in ('xor', 'sub') and len(ops) == 2 and ops[0] == ops[1]) or \
                (len(ops) == 2 and (ins.mnemonic, ops[1]) in (('or', '0xffffffff'), ('or', '-1'), ('and', '0'))):
            # Zeroing idiom, or "or ecx, -1" (0x004F4AA0): Capstone reports a
            # read, but the result does not depend on the input.
            for r in ('c', 'd'):
                if ops[0] in ('e%sx' % r, '%sx' % r, '%sl' % r):
                    first.setdefault(r, 'w')
            continue
        try:
            rd, wr = ins.regs_access()
        except Exception:
            continue
        for reg, kind in [(r, 'r') for r in rd] + [(r, 'w') for r in wr]:
            nm = ins.reg_name(reg)
            if nm in ('ecx', 'cx', 'cl', 'edx', 'dx', 'dl'):
                first.setdefault(nm[1] if nm[0] == 'e' else nm[0], kind)
    return ret_imm or 0, first.get('c') == 'r', first.get('d') == 'r'


def callee_cleanup(md, data, secs, starts, addr, cache):
    if addr not in cache:
        cache[addr] = native_abi(md, data, secs, starts, addr)[0]
    return cache[addr]


def spec_of(rec):
    return SPEC.get(rec['address'].upper().replace('0X', '0x'), {})


def st0_full(uc):
    """ST0 as (mantissa, sign and exponent): reading UC_X86_REG_ST0 returns
    only the 64-bit mantissa, so the physical register at TOP is read."""
    from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FP0
    return uc.reg_read(UC_X86_REG_FP0 + ((uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7))


def st0_trampoline(uc, base, lo, hi, target):
    """Load the binary64 lo:hi into ST0 with FLD m64 and jump to target.

    Both live in the stack area, which is not compared."""
    data = base + 0x80; tramp = base + 0x100
    uc.mem_write(data, struct.pack('<II', lo, hi))
    uc.mem_write(tramp, bytes((0xdd, 0x05)) + struct.pack('<I', data) + bytes((0xe9,)) +
                struct.pack('<i', target - (tramp + 11)))
    return tramp


def run(args):
    sys.path.insert(0, DEPS)
    from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_PROT_ALL,
                         UC_HOOK_MEM_INVALID)
    from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                                   UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_SS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_GS, UC_X86_REG_EDX as UC_X86_REG_EDX_,
                                   UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_ST0)
    import capstone
    exe = load_pe(EXE)
    assert hashlib.sha256(exe[0]).hexdigest() == EXE_SHA, 'unexpected Pharaoh.exe'
    dll = load_pe(os.path.join(OUT, 'shims.dll'))
    alias = {}
    if 'lt_alias' in dll[5]:
        va = dll[5]['lt_alias']
        sec = next(s for s in dll[4] if s[0] <= va < s[0] + max(s[1], s[3]))
        o = va - sec[0] + sec[2]
        while True:
            c_addr, n_addr = struct.unpack_from('<II', dll[0], o); o += 8
            if not c_addr:
                break
            alias[c_addr] = n_addr
    meta = json.load(open(os.path.join(OUT, 'meta.json')))
    starts = sorted(int(m, 16) for m in re.findall(r'(?m)^/\* ([0-9a-fA-F]{8}) ', open(EXPORT, encoding='utf-8', errors='replace').read()))
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    STACK, SCRATCH, ARGS, SENTINEL = 0x34000000, 0x30000000, 0x31000000, 0x32000000
    bss = [(va + rs, vs - rs) for va, vs, raw, rs in exe[4] if vs > rs]
    remap = bytes(0 if b < 180 else (b % 4) + 1 if b < 230 else b for b in range(256))
    only = {a.strip().upper() for a in args.only.split(',')} if args.only else None
    cleanup_cache, results = {}, []

    TEB, IMPORTS = 0x35000000, 0x36000000
    FLOAT_THUNK = IMPORTS + 0xF000
    csym = {}
    for line in open(os.path.join(OUT, 'shims.map'), encoding='mbcs', errors='replace'):
        m = re.match(r'\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+_(\w+)\s+([0-9a-fA-F]{8})\s', line)
        if m:
            csym.setdefault(m.group(1), int(m.group(2), 16))
    fmap = json.load(open(os.path.join(CLEAN, 'evidence', 'function-map.json'), encoding='utf-8'))
    fentries = fmap if isinstance(fmap, list) else fmap.get('functions', fmap.get('entries', []))
    cname_of = {int(e['address'], 16): e['name'] for e in fentries if isinstance(e, dict) and 'address' in e}
    data, base = exe[0], exe[1]
    opt = struct.unpack_from('<I', data, 0x3c)[0] + 24
    iat_rva, iat_size = struct.unpack_from('<II', data, opt + 96 + 12 * 8)
    iat_slots = [base + iat_rva + 4 * i for i in range(iat_size // 4)]
    stub_of = {slot: IMPORTS + 16 * i for i, slot in enumerate(iat_slots)}
    slot_of = {v: k for k, v in stub_of.items()}
    exe_imports, dll_imports, dll_patch = pe_imports(exe), pe_imports(dll), {}

    def is_stack(v):
        return STACK <= v < STACK + 0x100000

    def norm(values):
        return ['stack' if is_stack(v) else alias.get(v, v) for v in values]

    def machine():
        uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.mem_map(TEB, 0x2000)
        uc.mem_write(TEB, struct.pack('<III', 0xffffffff, STACK + 0x100000, STACK) + bytes(12) + struct.pack('<I', TEB))
        gdt = TEB + 0x1000
        def descriptor(base_, limit, access, flags):
            return struct.pack('<Q', (limit & 0xffff) | ((base_ & 0xffffff) << 16) | (access << 40) |
                               (((limit >> 16) & 0xf) << 48) | (flags << 52) | ((base_ >> 24) << 56))
        uc.mem_write(gdt, bytes(8) + descriptor(0, 0xfffff, 0x92, 0xc) + descriptor(TEB, 0xfff, 0x92, 0x4))
        uc.reg_write(UC_X86_REG_GDTR, (0, gdt, 23, 0))
        for reg in (UC_X86_REG_SS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_GS):
            uc.reg_write(reg, 1 << 3)
        uc.reg_write(UC_X86_REG_FS, 2 << 3)
        uc.mem_map(IMPORTS, 0x10000)
        for img in (exe, dll):
            data, base, size, hdr, secs, _ = img
            uc.mem_map(base, (size + 0xfff) & ~0xfff, UC_PROT_ALL)
            uc.mem_write(base, data[:hdr])
            for va, vs, raw, rs in secs:
                uc.mem_write(va, data[raw:raw + min(vs, rs) if vs else rs])
        for a, n in ((STACK, 0x100000), (SCRATCH, 0x100000), (ARGS, 0x1000), (SENTINEL, 0x1000)):
            uc.mem_map(a, n)
        for slot, stub in stub_of.items():
            if slot in traps_now:
                uc.mem_write(slot, stub.to_bytes(4, 'little'))
        for slot, stub in dll_patch.items():
            uc.mem_write(slot, stub.to_bytes(4, 'little'))
        return uc
    traps_now = set()

    total = {'ok': 0, 'diff': 0, 'skip': 0}
    for rec in meta:
        if only and rec['address'].upper() not in only:
            continue
        if rec['skip']:
            total['skip'] += 1
            results.append({'address': rec['address'], 'name': rec['name'], 'status': 'skipped', 'reason': rec['skip']})
            continue
        addr = int(rec['address'], 16)
        ret_imm, uses_ecx, uses_edx = native_abi(md, exe[0], exe[4], starts, addr)
        # spec "stack_args": the native takes every argument on the stack; an
        # "or ecx, esi" after a failed open (ESI = -1, 0x004CE4B9) only reads ECX
        # syntactically, so it is not a register argument.
        if SPEC.get(rec['address'], {}).get('stack_args'):
            uses_ecx = uses_edx = False
        traps = {t['native']: t for t in rec['traps'] if t['native'] is not None}
        for t in rec['traps']:
            for na in t.get('steps') or []:
                traps.setdefault(na, {'id': None, 'native': na, 'args': 0, 'ret': 0})
        direct = {}
        ptr_ret = {t['native'] for t in rec['traps'] if t.get('ptr')}
        # spec "ptr_ret": ["0xCALLEE_OR_IAT_SLOT"] - the stub returns scratch
        # pointers (or NULL), as for HeapAlloc 0x0056F084.
        ptr_ret |= {int(x, 16) for x in spec_of(rec).get('ptr_ret', [])}
        # A callback returning float/double returns in ST(0) natively; the C shim
        # converts the same unsigned model value.
        float_ret = {t['native'] for t in rec['traps'] if t.get('float')}
        status_pair = set()
        status_only = set()
        # spec "native_stub": ["0xCALLEE"] - native callees the C folds into a
        # callback; only the native side is stubbed (its calls are recorded).
        for x in SPEC.get(rec['address'].upper().replace('0X', '0x'), {}).get('native_stub', []):
            direct[int(x, 16)] = None
        for c in rec.get('direct', []):
            na = int(c['native'], 16); cn = cname_of.get(na)
            if cn and cn in csym:
                direct[na] = csym[cn]
                if c.get('status_pair'):
                    status_pair.add(na)
                if c.get('status_only'):
                    status_only.add(na)
                if c['ptr']:
                    ptr_ret.add(na)
        # spec "out": {"0xCALLEE": {"native": [i, ...], "c": [j, ...]}} - the stub
        # writes the same DWORD to each listed pointer argument on both sides;
        # "bytes": 8 fills a binary64 result (two DWORDs). Direct stubs write them too.
        outs = {int(k, 16): v for k, v in spec_of(rec).get('out', {}).items()}
        # spec "cleanup": {"0xCALLEE": BYTES} - the stack bytes a stubbed callee
        # removes when its code does not show them (the DirectDrawCreate thunk
        # 0x0055C0E0 is a jmp through the IAT).
        for k, v in spec_of(rec).get('cleanup', {}).items():
            cleanup_cache[int(k, 16)] = v

        def ret_global(u, na, value):
            # spec "ret_global": {"0xCALLEE": "0xADDR"} - the native callee also
            # leaves its result in a global that the caller reads back (the text
            # selection 0x004CC110 stores the selected text at 0x00E20768).
            at = spec.get('ret_global', {}).get('0x%08X' % na)
            if at:
                u.mem_write(int(at, 16), struct.pack('<I', value & 0xFFFFFFFF))

        # spec "noreturn": ["0xCALLEE"] - a trapped callee that never returns
        # (_exit): both sides end the case there instead of running on.
        noreturn = {int(x, 16) for x in spec_of(rec).get('noreturn', [])}

        def stop_if_noreturn(u, na):
            if na in noreturn:
                u.reg_write(UC_X86_REG_EIP, SENTINEL)
                u.emu_stop()

        out_pick = {'seed': 0}
        def write_outs(u, na, side, argv):
            # spec "out": argument indexes, or "0xADDR" globals (a native that
            # returns a tile through 0x00D3B4E4/E0), receive "bytes" bytes each.
            nb = outs.get(na, {}).get('bytes', 4)
            for n, idx in enumerate(outs.get(na, {}).get(side, [])):
                # "ecx": the thiscall object (an ostrstream the stubbed
                # constructor 0x005609DA leaves with its vbtable pointer).
                if idx == 'ecx':
                    idx = '0x%08X' % u.reg_read(UC_X86_REG_ECX)
                if isinstance(idx, str) or idx < len(argv):
                    try:
                        # "hex": fixed bytes instead of the pattern (a valid SYSTEMTIME).
                        # "hex_pick": a list of fixed byte strings; each call
                        # takes the next modelled one (lines a read stub returns).
                        hp = outs[na].get('hex_pick')
                        # "hex_scripts": lists of byte strings; a case takes one
                        # list and each call the next entry, cycling (a file's
                        # lines in order); with "eof" a used-up list makes the
                        # call return 0 (end of file) instead.
                        hs = outs[na].get('hex_scripts')
                        # "c_hex_scripts": the C side's own list, entry for entry (the
                        # C lock result that stands for the native DDSURFACEDESC).
                        if side == 'c' and 'c_hex_scripts' in outs[na]:
                            hs = outs[na]['c_hex_scripts']
                        if hp or hs:
                            k = out_pick.get((side, na), 0); out_pick[(side, na)] = k + 1
                            if hs:
                                # "pick_as": "0xCALLEE" draws the script with another
                                # callee's key, so paired lists (the native struct tm
                                # and the C SYSTEMTIME of one clock) stay in step.
                                pk = int(outs[na].get('pick_as', '0x%08X' % na), 16)
                                h = int.from_bytes(hashlib.blake2b(b's%d:%d' % (out_pick['seed'], pk), digest_size=4).digest(), 'little')
                                script = hs[h % len(hs)]
                                if outs[na].get('eof') and k >= len(script):
                                    out_pick['eof'] = na
                                    continue
                                data = bytes.fromhex(script[k % len(script)])
                            else:
                                h = int.from_bytes(hashlib.blake2b(b'o%d:%d:%d' % (out_pick['seed'], na, k), digest_size=4).digest(), 'little')
                                data = bytes.fromhex(hp[h % len(hp)])
                            u.mem_write(int(idx, 16) if isinstance(idx, str) else argv[idx], data)
                            continue
                        # "parts": [[offset, "hex"], ...] - separate pieces of one
                        # buffer (an SG3 header, its groups, names and image records).
                        if 'parts' in outs[na]:
                            dest = int(idx, 16) if isinstance(idx, str) else argv[idx]
                            for off, piece in outs[na]['parts']:
                                u.mem_write(dest + off, bytes.fromhex(piece))
                            continue
                        data = (bytes.fromhex(outs[na]['hex']) if 'hex' in outs[na] else
                                b''.join((0x10 + 0x10 * n + k).to_bytes(4, 'little')
                                         for k in range((nb + 3) // 4))[:nb])
                        u.mem_write(int(idx, 16) if isinstance(idx, str) else argv[idx], data)
                    except Exception:
                        pass
        forced = {int(x, 16) for x in SPEC.get(rec['address'].upper().replace('0X', '0x'), {}).get('direct', [])}
        for na in [a for a, t in traps.items() if (t.get('id') is None or a in forced) and a in direct]:
            del traps[na]  # a step callee already stubbed as a direct callee
        spec = SPEC.get(rec['address'].upper().replace('0X', '0x'), {})
        # spec "imports": {"Name": stdcall_args} - a Win32 import the C calls
        # directly; its DLL IAT slot shares the native slot's stub, so both
        # sides record the same call and get the same model return.
        dll_patch.clear(); spec_import_slots = set()
        for nm, nargs in spec.get('imports', {}).items():
            slot = exe_imports[nm]
            traps[slot] = {'id': None, 'native': slot, 'args': nargs, 'ret': 4}
            # A C context callback (no DLL import) traps the same native slot.
            if nm in dll_imports:
                dll_patch[dll_imports[nm]] = stub_of[slot]
            spec_import_slots.add(slot)
        traps_now.clear(); traps_now.update(t for t in traps if t in stub_of)
        shim = dll[5].get(rec['shim']); trap_addr = dll[5].get('lt_trap')
        nat, cee = machine(), machine()
        stats = {'cases': 0, 'equal': 0, 'both_fault': 0, 'ret': 0, 'mem': 0, 'calls': 0, 'args': 0, 'fault': 0}
        example = None
        faults = {}
        rng = random.Random(args.seed ^ addr)
        for case in range(args.cases):
            seed = rng.getrandbits(32)
            out_pick.clear(); out_pick['seed'] = seed
            r = random.Random(seed)
            state = r.randbytes(sum(n for _, n in bss)).translate(remap)
            st0_bits = r.getrandbits(64) if spec.get('st0') == 'random' else 0
            scratch = r.randbytes(0x4000).translate(remap)
            vals = []
            for p in rec['native']:
                if 'const' in p:
                    vals.append(p['const'])
                elif p['pointer']:
                    # spec "pointer_offset": bytes past the scratch slot start, for a
                    # pointer the native reads behind (a vector's count at entry - 4).
                    vals.append(SCRATCH + 0x400 * len(vals) + spec.get('pointer_offset', {}).get(p.get('name'), 0))
                elif p.get('index'):
                    # a record index: 0-7 (a player) unless spec "ranges" names its domain
                    lo, hi = spec.get('ranges', {}).get(p.get('name'), (0, 7))
                    vals.append(r.randrange(lo, hi + 1))
                elif p.get('name') in spec.get('ranges', {}):
                    # spec "ranges": the inclusive domain the native callers pass.
                    # {"pick": [...]} draws one listed value (the codes of a table).
                    domain = spec['ranges'][p['name']]
                    if isinstance(domain, dict):
                        vals.append(r.choice(domain['pick']) & 0xffffffff)
                    else:
                        lo, hi = domain
                        vals.append(r.randrange(lo, hi + 1) & 0xffffffff)
                else:
                    v = r.choice([0, 1, 2, 3, r.randrange(0, 16), r.randrange(0, 256), r.randrange(0, 4000), -1])
                    vals.append(v & 0xffffffff)
            # spec "exponent_class": {"NAME": "HIGH"} - parameter NAME is the result
            # 0x005675E8 returns for the binary64 high word in parameter HIGH: the
            # exponent bits, or the whole word when the exponent is 7FF.
            names = [p.get('name') for p in rec['native']]
            for cn, hn in spec.get('exponent_class', {}).items():
                hv = vals[names.index(hn)]
                vals[names.index(cn)] = hv if hv & 0x7FF00000 == 0x7FF00000 else hv & 0x7FF00000
            # spec "memory": a [low, high] value is drawn per case, the inclusive
            # domain of a global index (a menu row below a static table's end).
            # An optional third element is the step (vary one byte of a record).
            # A list of [low, high] pairs draws each byte of the DWORD from its own
            # domain (an event's state, active and compliance fields).
            def draw(mv):
                # {"pick": ["0xA", ...]} draws one of fixed values (a handler
                # cell holding NULL or one of two native stand-ins).
                if isinstance(mv, dict):
                    return int(r.choice(mv['pick']), 16)
                if not isinstance(mv, list):
                    return int(mv, 16)
                if mv and isinstance(mv[0], list):
                    return sum(r.randrange(lo, hi + 1) << (8 * i) for i, (lo, hi) in enumerate(mv))
                return r.randrange(mv[0], mv[1] + 1, *mv[2:])
            mem = {int(ma, 16): draw(mv) & 0xffffffff for ma, mv in spec.get('memory', {}).items()}
            # spec "str_pick": {"PARAM": ["text", ...]} - the scratch a pointer
            # parameter names holds one listed NUL-terminated string per case
            # (the format of a variadic formatter).
            if spec.get('str_pick'):
                scratch = bytearray(scratch)
                for sn, choices in spec['str_pick'].items():
                    sv = vals[[q.get('name') for q in rec['native']].index(sn)] - SCRATCH
                    text = r.choice(choices).encode('latin-1') + b'\0'
                    scratch[sv:sv + len(text)] = text
                scratch = bytes(scratch)
            # spec "fill": {"0xSTART": [dwords, low, high, step, stride]} draws each
            # DWORD of a block independently (per-tile pointer arrays around a
            # cursor); an optional stride in bytes visits one field per record.
            for fa, (count, lo, hi, *rest) in spec.get('fill', {}).items():
                step, stride = (rest[0] if rest else 1), (rest[1] if len(rest) > 1 else 4)
                for i in range(count):
                    mem.setdefault(int(fa, 16) + stride * i, r.randrange(lo, hi + 1, step) & 0xffffffff)
            outcome = []
            for which, uc in (('native', nat), ('c', cee)):
                o = 0
                for va, n in bss:
                    uc.mem_write(va, state[o:o + n]); o += n
                uc.mem_write(SCRATCH, scratch)
                # spec "memory": DWORDs a constructor leaves, such as a vtable.
                for ma, mv in mem.items():
                    uc.mem_write(ma, struct.pack('<I', mv))
                written, calls, counters = set(), [], {}

                def on_write(u, access, a, size, value, user, written=written):
                    # The whole shim image is C-side state (its statics can pass 32 MB).
                    if not (STACK <= a < STACK + 0x100000 or DLL_BASE <= a < DLL_BASE + max(0x2000000, dll[2])):
                        written.update(range(a, a + size))

                def model(target, counters=counters):
                    k = counters.get(target, 0); counters[target] = k + 1
                    if out_pick.get('eof') == target:
                        del out_pick['eof']
                        return 0
                    h = int.from_bytes(hashlib.blake2b(b'%d:%d:%d' % (seed, target, k), digest_size=4).digest(), 'little')
                    # spec "bump": {"0xCALLEE": ["0xBASE", stride]} - an allocator
                    # stub (operator new 0x00561A1D) hands out BASE + k * stride.
                    bump = spec.get('bump', {}).get('0x%08X' % target)
                    if bump:
                        return int(bump[0], 16) + k * bump[1]
                    # spec "ptr_returns": ["0xCALLEE"] - a pointer-returning callee whose
                    # weighted "returns" name fixed strings (getenv's modelled TZ values).
                    if target in ptr_ret and '0x%08X' % target not in spec.get('ptr_returns', []):
                        return [0, SCRATCH + 0x8000, SCRATCH + 0x8000, SCRATCH + 0x9000][h % 4]
                    weighted = spec.get('returns', {}).get('0x%08X' % target)
                    if weighted:
                        # spec "returns": {"0xCALLEE": [[value, weight], ...]}
                        # (a chunk read that rarely fails across 181 calls).
                        pick = h % sum(w for _, w in weighted)
                        for value, w in weighted:
                            if pick < w:
                                return value
                            pick -= w
                    return [0, 1, 1, 0, 2, h & 0xff, h & 7, 0xffffffff][h % 8]

                def stub_write(u, target, where, counters=counters):
                    # spec "stub_writes": {"0xCALLEE": {"native": "0xADDR",
                    # "c_arg": i, "c_offset": n, "values": [...]}} - a stubbed
                    # callee stores a modelled DWORD (the chunk read's file version)
                    # at a native global and at the C context it receives.
                    sw = spec.get('stub_writes', {}).get('0x%08X' % target)
                    if not sw:
                        return
                    k = counters.get(('w', target), 0); counters[('w', target)] = k + 1
                    h = int.from_bytes(hashlib.blake2b(b'w%d:%d:%d' % (seed, target, k), digest_size=4).digest(), 'little')
                    value = sw['values'][h % len(sw['values'])]
                    try:
                        u.mem_write(where(sw), (value & 0xffffffff).to_bytes(4, 'little'))
                    except Exception:
                        pass

                bad = []

                def on_invalid(u, access, a, size, value, user, bad=bad):
                    bad.append(a)
                    return False
                hooks = [uc.hook_add(UC_HOOK_MEM_WRITE, on_write), uc.hook_add(UC_HOOK_MEM_INVALID, on_invalid)]
                if which == 'native':
                    def on_callee(u, a, size, user, calls=calls):
                        t = traps[a]
                        sp = u.reg_read(UC_X86_REG_ESP)
                        am = spec.get('arg_map', {}).get('0x%08X' % a)
                        count = max([t['args'], NATIVE_ARGS] + [i + 1 for v in ([am] if isinstance(am, dict) else am or [])
                                                                 for i in v['native']])
                        stack = [int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little') for i in range(count)]
                        if '0x%08X' % a in spec.get('str_args', {}) or '0x%08X' % a in spec.get('ptr_words', {}):
                            # spec "str_args" compares a bound field's string arguments.
                            calls.append((a, [direct_word(u, sp, i, spec, a, 'native') for i in range(count)],
                                          u.reg_read(UC_X86_REG_ECX)))
                        else:
                            calls.append((a, stack, u.reg_read(UC_X86_REG_ECX)))
                        write_outs(u, a, 'native', stack)
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        value = model(a)
                        u.reg_write(UC_X86_REG_EAX, value)
                        ret_global(u, a, value)
                        sp_after = sp + 4 + callee_cleanup(md, exe[0], exe[4], starts, a, cleanup_cache)
                        if a in float_ret:
                            # fild qword [FLOAT_THUNK + 8]; ret: the value lands in ST(0).
                            u.mem_write(FLOAT_THUNK, b'\xdf\x2d' + struct.pack('<I', FLOAT_THUNK + 8) + b'\xc3\x90' +
                                        struct.pack('<Q', value))
                            sp_after -= 4
                            u.mem_write(sp_after, struct.pack('<I', ret))
                            ret = FLOAT_THUNK
                        u.reg_write(UC_X86_REG_ESP, sp_after)
                        u.reg_write(UC_X86_REG_EIP, ret)
                        stop_if_noreturn(u, a)

                    def on_import(u, a, size, user, calls=calls):
                        slot = slot_of[a]; t = traps[slot]
                        sp = u.reg_read(UC_X86_REG_ESP)
                        stack = [int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little') for i in range(max(t['args'], NATIVE_ARGS))]
                        if slot in spec_import_slots:
                            # spec "str_args" keyed by the IAT slot compares string arguments by content.
                            calls.append((slot, [direct_word(u, sp, i, spec, slot, 'native') for i in range(t['args'])], None))
                        else:
                            calls.append((slot, stack, u.reg_read(UC_X86_REG_ECX)))
                        write_outs(u, slot, 'native', stack)  # spec "out" keyed by the IAT slot
                        # spec "copy_args": {"0xSLOT": [ptr, [i, ...]]} - the import stub
                        # stores its stack arguments i... as DWORDs through argument ptr
                        # (SetRect fills the RECT the native reads back, 0x004CFE50).
                        ca = spec.get('copy_args', {}).get('0x%08X' % slot)
                        if ca:
                            try:
                                u.mem_write(stack[ca[0]], b''.join((stack[k] & 0xffffffff).to_bytes(4, 'little') for k in ca[1]))
                            except Exception:
                                pass
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        u.reg_write(UC_X86_REG_EAX, model(slot))
                        u.reg_write(UC_X86_REG_ESP, sp + 4 + 4 * t['args'])
                        u.reg_write(UC_X86_REG_EIP, ret)
                    def on_direct(u, a, size, user, calls=calls):
                        sp = u.reg_read(UC_X86_REG_ESP)
                        # spec "direct_args": {"0xCALLEE": [native_words, c_skip]} records the
                        # stack arguments of a stubbed direct callee (C skips its contexts).
                        da = spec.get('direct_args', {}).get('0x%08X' % a)
                        if a in outs:
                            write_outs(u, a, 'native', [int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little')
                                                        for i in range(NATIVE_ARGS)])
                        # The dict form {"native": [...], "c": [...]} pairs argument indexes.
                        calls.append((a, [direct_word(u, sp, i, spec, a, 'native')
                                          for i in direct_indexes(da, 'native')] if da else None, None))
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        stub_write(u, a, lambda sw: int(sw['native'], 16))
                        value = model(a)
                        # spec "returns_this": ["0xCALLEE"] - a stubbed constructor returns
                        # its object (0x004133D0 hands the video player back in EAX).
                        if '0x%08X' % a in spec.get('returns_this', []):
                            value = u.reg_read(UC_X86_REG_ECX)
                        u.reg_write(UC_X86_REG_EAX, value); u.reg_write(UC_X86_REG_EDX_, 0)
                        ret_global(u, a, value)
                        u.reg_write(UC_X86_REG_ESP, sp + 4 + callee_cleanup(md, exe[0], exe[4], starts, a, cleanup_cache))
                        u.reg_write(UC_X86_REG_EIP, ret)
                        stop_if_noreturn(u, a)
                    for na in direct:
                        hooks.append(uc.hook_add(UC_HOOK_CODE, on_direct, begin=na, end=na))
                    for t in traps:
                        # A callback that names the function under test (a vector
                        # delete releasing through itself) must not trap its entry.
                        if t == addr:
                            continue
                        if t in stub_of:
                            hooks.append(uc.hook_add(UC_HOOK_CODE, on_import, begin=stub_of[t], end=stub_of[t]))
                        else:
                            hooks.append(uc.hook_add(UC_HOOK_CODE, on_callee, begin=t, end=t))
                    stack_vals = list(vals)
                    # spec "teb": {"0x0": i} stores argument i in the TEB (fs:[0]
                    # is the SEH chain head that 0x00561852 reads; the C takes it as
                    # an argument). The TEB is not compared.
                    for toff, ti in spec.get('teb', {}).items():
                        uc.mem_write(TEB + int(toff, 0), struct.pack('<I', vals[ti] & 0xffffffff))
                    # spec "regs": {"EAX": i, ...} - native register inputs taken from
                    # argument i (0x00561875 reads EAX, ECX and the caller's EBP); the
                    # remaining native stack holds only "native_pad" slots.
                    if 'regs' in spec or 'stack' in spec:
                        import unicorn.x86_const as x86c
                        # A string value is a fixed register value: "=SCRATCH+N" is a
                        # frame inside scratch (an unwind funclet reads the parent's EBP).
                        for rn, ri in spec.get('regs', {}).items():
                            rv = vals[ri] if isinstance(ri, int) else (SCRATCH + int(ri[9:], 0) if ri.startswith('=SCRATCH+') else int(ri, 0))
                            uc.reg_write(getattr(x86c, 'UC_X86_REG_' + rn), rv & 0xffffffff)
                        # spec "stack": native stack slots as argument indexes (null
                        # is an ignored slot, 0x00567500's [EBP+0C]).
                        # "*N" is the DWORD argument N points to (a control word the
                        # native finds on its stack and the C reads through a pointer).
                        stack_vals = [0 if si is None else
                                      struct.unpack('<I', uc.mem_read(vals[int(si[1:])], 4))[0]
                                      if isinstance(si, str) else vals[si] for si in spec.get('stack', [])]
                    elif 'ecx' in spec:
                        uc.reg_write(UC_X86_REG_ECX, int(spec['ecx'], 16))
                    # spec "thiscall": ECX carries the object even when the native
                    # never reads it (0x004E5310 tests only its stack arguments).
                    # (only when the remaining arguments fill the callee-cleaned stack;
                    # otherwise ECX is the first remaining argument, 0x004496D0's event)
                    elif uses_ecx and 'receiver' in rec and 4 * len(stack_vals) == ret_imm:
                        uc.reg_write(UC_X86_REG_ECX, rec['receiver'])
                        if uses_edx and stack_vals:
                            uc.reg_write(UC_X86_REG_EDX, stack_vals.pop(0))
                    elif (uses_ecx or spec.get('thiscall')) and stack_vals:
                        uc.reg_write(UC_X86_REG_ECX, stack_vals.pop(0))
                        if uses_edx and stack_vals:
                            uc.reg_write(UC_X86_REG_EDX, stack_vals.pop(0))
                    # spec "native_pad": leading native stack slots the function never
                    # reads and the C omits (0x00540570 takes node and minimum in its
                    # second and third slots).
                    # spec "eax_arg": the first argument arrives in EAX (0x0056758C
                    # tests the classification register left by its caller).
                    if spec.get('eax_arg') and stack_vals:
                        uc.reg_write(UC_X86_REG_EAX, stack_vals.pop(0))
                    # A list gives the slots' values instead: the module handle
                    # 0x004CF960 takes on its stack and the C finds in its request.
                    pad = spec.get('native_pad', 0)
                    stack_vals = ([int(x, 16) for x in pad] if isinstance(pad, list) else [0] * pad) + stack_vals
                    # spec "native_gap": [index, count] - native stack slots the function
                    # never reads in the middle of its list (0x00440850 takes preview, two
                    # unused words, then x and y).
                    gap = spec.get('native_gap')
                    if gap:
                        stack_vals = stack_vals[:gap[0]] + [0] * gap[1] + stack_vals[gap[0]:]
                    entry = addr
                    # spec "st0": [lo, hi] argument indexes of the binary64 the
                    # native finds in ST0 (0x00567500 stores it with FSTP m64); a
                    # trampoline in the stack area loads it with FLD and jumps in.
                    if spec.get('st0') and spec['st0'] != 'random':
                        entry = st0_trampoline(uc, STACK, vals[spec['st0'][0]], vals[spec['st0'][1]], addr)
                else:
                    def on_trap(u, a, size, user, calls=calls):
                        sp = u.reg_read(UC_X86_REG_ESP)
                        tid, n = (int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little') for i in range(2))
                        argv = [int.from_bytes(u.mem_read(sp + 12 + 4 * i, 4), 'little') for i in range(n)]
                        native_addr = rec['traps'][tid]['native']
                        st = rec['traps'][tid].get('steps')
                        if st:
                            native_addr = st[argv[0]] if argv and argv[0] < len(st) else None
                            argv = []
                        if native_addr is not None and ('0x%08X' % native_addr in spec.get('str_args', {}) or
                                                       '0x%08X' % native_addr in spec.get('ptr_words', {})):
                            # spec "str_args" also compares a bound field's string arguments.
                            argv = [direct_word(u, sp + 8, i, spec, native_addr, 'c') for i in range(len(argv))]
                        write_outs(u, native_addr, 'c', argv)
                        calls.append((native_addr, argv, None))
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        u.reg_write(UC_X86_REG_EAX, model(native_addr))
                        u.reg_write(UC_X86_REG_ESP, sp + 4)
                        u.reg_write(UC_X86_REG_EIP, ret)
                        stop_if_noreturn(u, native_addr)
                    hooks.append(uc.hook_add(UC_HOOK_CODE, on_trap, begin=trap_addr, end=trap_addr))

                    def on_cdirect(u, a, size, user, calls=calls):
                        na = native_of_c[a]
                        sp = u.reg_read(UC_X86_REG_ESP)
                        da = spec.get('direct_args', {}).get('0x%08X' % na)
                        if na in outs:
                            write_outs(u, na, 'c', [int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little')
                                                    for i in range(max([NATIVE_ARGS - 1] + [x for x in outs[na].get('c', []) if isinstance(x, int)]) + 1)])
                        calls.append((na, [direct_word(u, sp, i, spec, na, 'c')
                                           for i in direct_indexes(da, 'c')] if da else None, None))
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        stub_write(u, na, lambda sw: int.from_bytes(u.mem_read(sp + 4 + 4 * sw['c_arg'], 4),
                                                                   'little') + sw.get('c_offset', 0))
                        if na in status_pair:
                            u.reg_write(UC_X86_REG_EAX, 0); u.reg_write(UC_X86_REG_EDX_, model(na))
                        elif na in status_only:
                            model(na)
                            u.reg_write(UC_X86_REG_EAX, 0); u.reg_write(UC_X86_REG_EDX_, 0)
                        else:
                            u.reg_write(UC_X86_REG_EAX, model(na)); u.reg_write(UC_X86_REG_EDX_, 0)
                        u.reg_write(UC_X86_REG_ESP, sp + 4)
                        u.reg_write(UC_X86_REG_EIP, ret)
                        stop_if_noreturn(u, na)
                    def on_cimport(u, a, size, user, calls=calls):
                        slot = slot_of[a]; t = traps[slot]
                        sp = u.reg_read(UC_X86_REG_ESP)
                        calls.append((slot, [direct_word(u, sp, i, spec, slot, 'c')
                                             for i in range(t['args'])], None))
                        # spec "out" keyed by the IAT slot also fills a DLL import's
                        # out arguments (the record GlobalMemoryStatus writes).
                        write_outs(u, slot, 'c', [int.from_bytes(u.mem_read(sp + 4 + 4 * i, 4), 'little')
                                                  for i in range(t['args'])])
                        ret = int.from_bytes(u.mem_read(sp, 4), 'little')
                        u.reg_write(UC_X86_REG_EAX, model(slot))
                        u.reg_write(UC_X86_REG_ESP, sp + 4 + 4 * t['args'])
                        u.reg_write(UC_X86_REG_EIP, ret)
                    for slot in spec_import_slots:
                        hooks.append(uc.hook_add(UC_HOOK_CODE, on_cimport, begin=stub_of[slot], end=stub_of[slot]))
                    native_of_c = {ca: na for na, ca in direct.items() if ca is not None}
                    for ca in native_of_c:
                        hooks.append(uc.hook_add(UC_HOOK_CODE, on_cdirect, begin=ca, end=ca))
                    uc.mem_write(ARGS, b''.join(v.to_bytes(4, 'little') for v in vals) or b'\0')
                    stack_vals = [ARGS]
                    entry = shim
                # spec "st0": "random" - a binary64 drawn per case that both sides
                # find in ST0 (0x00567517's C pops it with its own FSTP).
                if spec.get('st0') == 'random':
                    entry = st0_trampoline(uc, STACK, st0_bits & 0xffffffff, st0_bits >> 32, entry)
                # spec "st0_args": [lo, hi] - both sides find the binary64 of these
                # argument indexes in ST0 (the C core reads its live operand too).
                if spec.get('st0_args'):
                    entry = st0_trampoline(uc, STACK, vals[spec['st0_args'][0]], vals[spec['st0_args'][1]], entry)
                # spec "stack_pattern": the native stack below the entry holds the
                # word 0x5A000000 | (address & 0xFFFFF) in every case: the residue an
                # uninitialized native local copies, which the C takes as context fields.
                if which == 'native' and spec.get('stack_pattern'):
                    uc.mem_write(STACK + 0xfe000, b''.join(struct.pack('<I', 0x5A000000 | ((STACK + 0xfe000 + 4 * i) & 0xFFFFF))
                                                           for i in range(0x400)))
                sp = STACK + 0xff000
                # spec "jmp_entry": N native slots that lie below the return address,
                # for a tail reached by JMP with its own data at [ESP] (0x0056760B).
                below = spec.get('jmp_entry', 0) if which == 'native' else 0
                for v in reversed(stack_vals[below:]):
                    sp -= 4; uc.mem_write(sp, v.to_bytes(4, 'little'))
                sp -= 4; uc.mem_write(sp, SENTINEL.to_bytes(4, 'little'))
                for v in reversed(stack_vals[:below]):
                    sp -= 4; uc.mem_write(sp, v.to_bytes(4, 'little'))
                uc.reg_write(UC_X86_REG_ESP, sp)
                # The game runs with the MSVC default x87 control word 0x027F
                # (53-bit precision); Unicorn otherwise starts at 24-bit precision.
                uc.reg_write(UC_X86_REG_FPCW, 0x27F)
                # Each case starts with an empty x87 stack (TOP 0, all tags empty):
                # a faulting earlier case must not leave its pushes behind.
                import unicorn.x86_const as x86s
                uc.reg_write(x86s.UC_X86_REG_FPSW, 0); uc.reg_write(x86s.UC_X86_REG_FPTAG, 0xFFFF)
                # spec "zf": {"arg": i, "mask": "0xM"} - both sides enter with ZF set
                # exactly when (argument i & M) == M, the flag the producer's CMP
                # leaves for a mid-function entry (0x005675E8 for 0x00562D1D). The
                # C derives the branch from the argument; the native reads ZF.
                if spec.get('zf'):
                    import unicorn.x86_const as x86c
                    zm = int(spec['zf']['mask'], 16)
                    fl = uc.reg_read(x86c.UC_X86_REG_EFLAGS) & ~0x40
                    uc.reg_write(x86c.UC_X86_REG_EFLAGS, fl | (0x40 if vals[spec['zf']['arg']] & zm == zm else 0))
                fault = None
                try:
                    uc.emu_start(entry, SENTINEL, count=int(spec.get('limit', 3_000_000)))
                    if uc.reg_read(UC_X86_REG_EIP) != SENTINEL:
                        fault = 'instruction limit at 0x%08X' % uc.reg_read(UC_X86_REG_EIP)
                except UcError as err:
                    fault = '%s at 0x%08X' % (str(err).split(' (')[0], uc.reg_read(UC_X86_REG_EIP)) +                         (' addr 0x%08X' % bad[-1] if bad else '')
                for hk in hooks:
                    uc.hook_del(hk)
                # spec "esp_result": the native result is the final ESP (the stack
                # probe 0x00561F30 returns with ESP lowered by EAX bytes); the C
                # returns that address.
                result = uc.reg_read(UC_X86_REG_ESP) if which == 'native' and spec.get('esp_result') else uc.reg_read(UC_X86_REG_EAX)
                outcome.append({'fault': fault, 'eax': result, 'written': written, 'calls': calls,
                                'fpcw': uc.reg_read(UC_X86_REG_FPCW),
                                # A float result is compared as the whole 80-bit ST0 and
                                # the x87 stack depth (TOP) it leaves.
                                # LT_DIFF_X87_ALL compares only the depth of other functions:
                                # a popped register keeps its stale value.
                                'st0': st0_full(uc) + ((uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7,)
                                       if rec.get('fret') or spec.get('st0_out') else
                                       ((uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7,) if X87_ALL else None})
            n, c = outcome
            stats['cases'] += 1
            if n['fault'] and c['fault']:
                stats['both_fault'] += 1
                faults.setdefault('native', n['fault']); faults.setdefault('c', c['fault'])
                continue
            problems = []
            if bool(n['fault']) != bool(c['fault']):
                problems.append('fault native=%s c=%s' % (n['fault'], c['fault'])); stats['fault'] += 1
            else:
                mask = (1 << (8 * rec['ret'])) - 1
                if rec['ret'] and (n['eax'] & mask) != (c['eax'] & mask):
                    problems.append('ret native=0x%X c=0x%X' % (n['eax'] & mask, c['eax'] & mask)); stats['ret'] += 1
                # spec "st0_out": a void function whose result stays in ST0.
                if (rec.get('fret') or spec.get('st0_out') or X87_ALL) and n['st0'] != c['st0']:
                    problems.append('st0 native=%s c=%s' % (n['st0'], c['st0'])); stats['ret'] += 1
                # spec "fpcw": the x87 control word left is the result (0x00567575).
                if spec.get('fpcw') and n['fpcw'] != c['fpcw']:
                    problems.append('fpcw native=0x%X c=0x%X' % (n['fpcw'], c['fpcw'])); stats['ret'] += 1
                # The TEB holds runtime state (the C runtime's SEH chain at
                # fs:[0]), not game state, so it is not compared.
                diff = [a for a in sorted(n['written'] | c['written'])
                        if not TEB <= a < TEB + 0x2000 and nat.mem_read(a, 1) != cee.mem_read(a, 1)
                        # spec "mem_ignore": [[lo, hi)] C-only copies of native stack slots
                        and not any(int(lo, 16) <= a < int(hi, 16) for lo, hi in spec.get('mem_ignore', []))]
                # A stored pointer to a C copy of a native global equals the
                # native's pointer to that global (as norm() does for arguments).
                excused = set()
                for s in sorted({a - k for a in diff for k in range(4)}):
                    try:
                        nd = int.from_bytes(nat.mem_read(s, 4), 'little')
                        cd = int.from_bytes(cee.mem_read(s, 4), 'little')
                    except UcError:
                        continue
                    if nd != cd and alias.get(cd) == nd:
                        excused.update(range(s, s + 4))
                # spec "mem_relative": [["0xSTART", count, stride, "0xBASE"]] - DWORD
                # fields where the native stores an address and the C an offset
                # from BASE (a library's pixel pointer the load stub hands out):
                # native - BASE equals the C value.
                for start, count, stride, base in spec.get('mem_relative', []):
                    start, base = int(start, 16), int(base, 16)
                    for i in range(count):
                        s = start + stride * i
                        if not any(s <= a < s + 4 for a in diff):
                            continue
                        nd = int.from_bytes(nat.mem_read(s, 4), 'little')
                        cd = int.from_bytes(cee.mem_read(s, 4), 'little')
                        if (nd - base) & 0xFFFFFFFF == cd:
                            excused.update(range(s, s + 4))
                diff = [a for a in diff if a not in excused]
                if diff:
                    problems.append('mem %d bytes, first 0x%08X native=%s c=%s; %s' % (len(diff), diff[0],
                                    nat.mem_read(diff[0], 1).hex(), cee.mem_read(diff[0], 1).hex(),
                                    ' '.join('%08X:%s/%s' % (a, nat.mem_read(a, 1).hex(), cee.mem_read(a, 1).hex())
                                             for a in diff[:8]))); stats['mem'] += 1
                # spec "calls_drop": ["0xCALLEE"] - C-only calls left out of the
                # comparison (scratch acquire/release standing in for the native _alloca).
                drop = {int(x, 16) for x in spec.get('calls_drop', [])}
                if drop:
                    n['calls'] = [x for x in n['calls'] if x[0] not in drop]
                    c['calls'] = [x for x in c['calls'] if x[0] not in drop]
                # spec "double_free": {"0xFREE_SLOT": i} - a second release of the
                # pointer in argument i within one case is a no-op in the stubbed
                # heap (no allocation stub hands that pointer out again): the native
                # file-list regrowth frees its offsets block twice (0x0041C859,
                # 0x0041C8AA). Repeats on either side leave the call comparison.
                for slot, idx in spec.get('double_free', {}).items():
                    slot = int(slot, 16)
                    for r in (n, c):
                        freed, kept = set(), []
                        for x in r['calls']:
                            if x[0] == slot and x[1] is not None and len(x[1]) > idx:
                                if x[1][idx] in freed:
                                    stats['double_free'] = stats.get('double_free', 0) + 1
                                    continue
                                freed.add(x[1][idx])
                            kept.append(x)
                        r['calls'] = kept
                if [x[0] for x in n['calls']] != [x[0] for x in c['calls']]:
                    problems.append('calls native=%s c=%s' % ([hex(x[0]) for x in n['calls'][:6]],
                                                             [hex(x[0] or 0) for x in c['calls'][:6]])); stats['calls'] += 1
                else:
                    for (na, nargs, ecx), (_, cargs, _) in zip(n['calls'], c['calls']):
                        if nargs is None or cargs is None:
                            continue
                        masks = traps.get(na, {}).get('masks') or []
                        def subseq(small, big, masks=masks):
                            # byte callback parameters compare their low byte
                            def eq(i, x, y):
                                m = masks[i] if i < len(masks) else 0xFFFFFFFF
                                if m != 0xFFFFFFFF and isinstance(x, int) and isinstance(y, int):
                                    return (x & m) == (y & m)
                                return x == y
                            it = iter(big)
                            return all(any(eq(i, x, y) for y in it) for i, x in enumerate(small))
                        # spec "arg_width": {"0xCALLEE": {"i": bytes}} - the logical width of
                        # argument i; the native pushes a whole DWORD whose upper bytes are stack
                        # residue (the wchar_t that _output passes to wctomb 0x005691E5).
                        aw = spec.get('arg_width', {}).get('0x%08X' % na, {})
                        if aw:
                            nargs = [v & ((1 << (8 * aw[str(i)])) - 1) if str(i) in aw else v for i, v in enumerate(nargs)]
                            cargs = [v & ((1 << (8 * aw[str(i)])) - 1) if str(i) in aw else v for i, v in enumerate(cargs)]
                        am = spec.get('arg_map', {}).get('0x%08X' % na)
                        if isinstance(am, list):
                            # variants of one native callee, told apart by the C argument count
                            am = next((v for v in am if len(v['c']) == len(cargs)), None)
                        if am:
                            # "arg_map" pairs native and C argument indexes; "enum"
                            # names the native handler of each C enum value.
                            em = am.get('enum', {})
                            cv = [int(em[str(j)][cargs[j]], 16) if str(j) in em and cargs[j] < len(em[str(j)])
                                  else cargs[j] for j in am['c']]
                            # native index -1 is the ECX receiver
                            nv = [ecx if i == -1 else nargs[i] for i in am['native']]
                            if norm(cv) != norm(nv):
                                problems.append('args 0x%08X native=%s c=%s' % (na, [hex(v) for v in nv], [hex(v) for v in cv]))
                                stats['args'] += 1
                                break
                            continue
                        cn = norm(cargs)
                        if not subseq(cn, norm(nargs)) and (ecx is None or not subseq(cn, norm([ecx] + nargs))):
                            problems.append('args 0x%08X native=%s c=%s' % (na, [hex(v) for v in nargs[:len(cargs)]],
                                                                         [hex(v) for v in cargs])); stats['args'] += 1
                            break
            if problems:
                example = example or {'case_seed': seed, 'args': [hex(v) for v in vals], 'problems': problems,
                                        'calls': {k: [[hex(a or 0)] + [hex(v) for v in (s or [])[:6]]
                                                      for a, s, _ in r['calls'][:8]] for k, r in (('native', n), ('c', c))}}
            else:
                stats['equal'] += 1
        compared = stats['cases'] - stats['both_fault']
        status = 'equal' if compared and stats['equal'] == compared else 'no-coverage' if not compared else 'DIFF'
        total['ok' if status == 'equal' else 'diff' if status == 'DIFF' else 'skip'] += 1
        results.append({'address': rec['address'], 'name': rec['name'], 'status': status, 'stats': stats,
                        'abi': {'ret_imm': ret_imm, 'ecx': uses_ecx, 'edx': uses_edx}, 'example': example, 'both_fault_example': faults})
        if rec.get('scratched'):
            results[-1]['scratched'] = rec['scratched']
        line = '%s %-44s %-11s %d/%d equal' % (rec['address'], rec['name'][:44], status, stats['equal'], compared)
        if stats['both_fault']:
            line += ', %d both fault' % stats['both_fault']
        if example:
            line += ' | ' + example['problems'][0][:90]
        print(line)
    json.dump(results, open(os.path.join(OUT, 'results.json'), 'w'), indent=1)
    print('summary: equal %d, different %d, skipped/no coverage %d -> %s' % (
        total['ok'], total['diff'], total['skip'], os.path.relpath(os.path.join(OUT, 'results.json'), CLEAN)))


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('prepare')
    p.add_argument('--addresses')
    p.add_argument('--evidence', default='evidence/bulk-g1-*-C-20261201.json')
    # Unaddressed context pointers get zeroed scratch and unbound scalars stay
    # zero; the verdict records how many members were scratched.
    p.add_argument('--scratch-unbound', action='store_true')
    q = sub.add_parser('run')
    q.add_argument('--cases', type=int, default=40)
    q.add_argument('--seed', type=int, default=20261201)
    q.add_argument('--only')
    a = ap.parse_args()
    prepare(a) if a.cmd == 'prepare' else run(a)


if __name__ == '__main__':
    main()
