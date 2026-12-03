"""Whole-exe comparison of native call edges with the clean C call graph.

Usage: python tools/native_call_compare.py OUT_PREFIX
Writes OUT_PREFIX-edges.csv, OUT_PREFIX-functions.csv and prints a summary.

Native side (pinned Pharaoh.exe, capstone): every function start listed in the
saved typed Ghidra export is disassembled up to the next start. Edges:
  call  - direct `call rel32`
  tail  - `jmp rel32` to another function start
  ref   - an immediate operand equal to a function start (callback stored or
          pushed by code)
Functions whose address appears only as a DWORD in a data section are
reported as data-referenced (tables of callbacks; the reader is not traced).
Native reachability: BFS from the PE entry point over call/tail/ref edges;
"data" marks functions reachable only after adding the data-referenced
functions as roots. Indirect calls through registers or memory are not edges.

C side: function definitions in game/**/*.c (comments and strings blanked,
bodies found by brace matching). An identifier in a body that names a defined
function is an edge (direct call or a pointer taken, which is how the host
binds context callbacks); a file's static definition wins over a global one.
Host roots: every function defined in game/platform/*.c.

Native -> C: evidence/function-map.json (address -> C name).
Edge status for a native edge A -> B:
  direct          A's C body names B's C function
  bound_elsewhere not direct, but B's C function is named by host-reachable C
                  outside its own body (likely reached through a context
                  callback; check the binding)
  c_unreached     B's C function exists, nothing host-reachable names it
  callee_no_c     B has no mapped C function
  caller_no_c     A has no mapped C function (B may still have one)
"""
import bisect, collections, csv, glob, json, os, re, struct, sys

import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = r'C:\Program Files (x86)\GOG.com\Pharaoh\Pharaoh.exe'
EXPORT = os.path.join(ROOT, 'evidence', 'ghidra-typed-pseudocode-20261116-after-java-types.c')
MAP = os.path.join(ROOT, 'evidence', 'function-map.json')

# ---------------------------------------------------------------- native side
data = open(EXE, 'rb').read()
pe = struct.unpack_from('<I', data, 0x3c)[0]
nsec = struct.unpack_from('<H', data, pe + 6)[0]
opt = struct.unpack_from('<H', data, pe + 20)[0]
entry_rva = struct.unpack_from('<I', data, pe + 24 + 16)[0]
base = struct.unpack_from('<I', data, pe + 24 + 28)[0]
sections = []
for i in range(nsec):
    o = pe + 24 + opt + i * 40
    name = data[o:o + 8].rstrip(b'\0').decode('ascii', 'replace')
    vsize, va, rsize, raw = struct.unpack_from('<IIII', data, o + 8)
    flags = struct.unpack_from('<I', data, o + 36)[0]
    sections.append((name, base + va, vsize, rsize, raw, flags))


def read(va, n):
    for _, s, vs, rs, raw, _ in sections:
        if s <= va < s + max(vs, rs):
            off = va - s
            return data[raw + off:raw + min(off + n, rs)] if off < rs else b''
    return b''


names = {}
for line in open(EXPORT, encoding='utf-8', errors='replace'):
    m = re.match(r'/\* ([0-9a-f]{8}) (\S+) \*/', line)
    if m:
        names[int(m.group(1), 16)] = m.group(2)
starts = sorted(names)
start_set = set(starts)
entry = base + entry_rva

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
native_edges = collections.defaultdict(dict)  # caller -> {callee: kind}
for i, s in enumerate(starts):
    end = starts[i + 1] if i + 1 < len(starts) else s + 0x2000
    code = read(s, min(end - s, 0x20000))
    for ins in md.disasm(code, s):
        target, kind = None, None
        if ins.mnemonic == 'call' and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            target, kind = ins.operands[0].imm, 'call'
        elif ins.mnemonic == 'jmp' and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            if t != s and t in start_set:
                target, kind = t, 'tail'
        else:
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_IMM and (op.imm & 0xffffffff) in start_set:
                    target, kind = op.imm & 0xffffffff, 'ref'
        if target is not None and target in start_set and target != s:
            prev = native_edges[s].get(target)
            if prev is None or prev == 'ref':
                native_edges[s][target] = kind

data_refs = collections.Counter()
for name, s, vs, rs, raw, flags in sections:
    if flags & 0x20000000:  # executable
        continue
    blob = data[raw:raw + rs]
    for off in range(0, len(blob) - 3, 4):
        v = struct.unpack_from('<I', blob, off)[0]
        if v in start_set:
            data_refs[v] += 1


def reach(roots):
    seen, todo = set(roots), list(roots)
    while todo:
        f = todo.pop()
        for g in native_edges.get(f, ()):
            if g not in seen:
                seen.add(g)
                todo.append(g)
    return seen


entry_root = entry if entry in start_set else starts[bisect.bisect_right(starts, entry) - 1]
code_reach = reach([entry_root])
data_reach = reach([entry_root] + list(data_refs)) - code_reach
# UI subtree: background 0x004D71C0, foreground 0x004D75D0, input 0x004D8310.
UI_ROOTS = (0x004D71C0, 0x004D75D0, 0x004D8310)
ui_reach = reach([r for r in UI_ROOTS if r in start_set])

# --------------------------------------------------------------------- C side
def blank(text):
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith('/*', i):
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', text[i:j])); i = j
        elif text.startswith('//', i):
            j = text.find('\n', i); j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            out.append(c + ' ' * (min(j, n) - i - 1) + (c if j < n else '')); i = j + 1
        else:
            out.append(c); i += 1
    return ''.join(out)


DEF = re.compile(r'^(static\s+)?(?:inline\s+|__inline\s+|const\s+|volatile\s+|unsigned\s+|signed\s+|struct\s+)*'
                 r'[A-Za-z_][\w]*[\s\*]+(?:\*\s*)*([A-Za-z_]\w*)\s*\(', re.M)
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'else', 'do'}
defs = {}            # (file, name) -> body text ; also global index
global_defs = collections.defaultdict(list)
static_defs = collections.defaultdict(dict)
for path in glob.glob(os.path.join(ROOT, 'game', '**', '*.c'), recursive=True):
    rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
    text = blank(open(path, encoding='utf-8', errors='replace').read())
    for m in DEF.finditer(text):
        name = m.group(2)
        if name in KEYWORDS:
            continue
        # find the closing parenthesis of the parameter list
        i, depth = m.end() - 1, 0
        while i < len(text):
            if text[i] == '(':
                depth += 1
            elif text[i] == ')':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        j = i + 1
        while j < len(text) and text[j] in ' \t\r\n':
            j += 1
        if j >= len(text) or text[j] != '{':
            continue
        k, depth = j, 0
        while k < len(text):
            if text[k] == '{':
                depth += 1
            elif text[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        key = (rel, name)
        defs[key] = text[j:k + 1]
        if m.group(1):
            static_defs[rel][name] = key
        else:
            global_defs[name].append(key)

ID = re.compile(r'\b[A-Za-z_]\w*\b')
c_edges = collections.defaultdict(set)
named_by = collections.defaultdict(set)   # callee key -> caller keys
for key, body in defs.items():
    rel = key[0]
    for ident in set(ID.findall(body)):
        target = static_defs[rel].get(ident)
        if target is None:
            g = global_defs.get(ident)
            target = g[0] if g else None
        if target is not None and target != key:
            c_edges[key].add(target)
            named_by[target].add(key)

host_roots = [k for k in defs if k[0].startswith('game/platform/')]
host_reach, todo = set(host_roots), list(host_roots)
while todo:
    f = todo.pop()
    for g in c_edges.get(f, ()):
        if g not in host_reach:
            host_reach.add(g)
            todo.append(g)

# ------------------------------------------------------------------- compare
fmap = {}
for f in json.load(open(MAP))['functions']:
    fmap[int(f['address'], 16)] = (f['name'], f.get('source', ''))


def c_key(addr):
    if addr not in fmap:
        return None
    name, src = fmap[addr]
    if (src, name) in defs:
        return (src, name)
    g = global_defs.get(name)
    return g[0] if g else None


prefix = sys.argv[1]
status_count = collections.Counter()
per_fn = collections.defaultdict(collections.Counter)
with open(prefix + '-edges.csv', 'w', newline='\n') as out:
    w = csv.writer(out, lineterminator='\n')
    w.writerow(['caller', 'callee', 'kind', 'caller_c', 'callee_c', 'callee_c_file', 'status'])
    for a in starts:
        ka = c_key(a)
        for b, kind in sorted(native_edges.get(a, {}).items()):
            kb = c_key(b)
            if ka is None:
                st = 'caller_no_c'
            elif kb is None:
                st = 'callee_no_c'
            elif kb in c_edges.get(ka, ()):
                st = 'direct'
            elif any(x in host_reach for x in named_by.get(kb, ())):
                st = 'bound_elsewhere'
            else:
                st = 'c_unreached'
            status_count[st] += 1
            per_fn[a][st] += 1
            w.writerow(['0x%08X' % a, '0x%08X' % b, kind, ka[1] if ka else '',
                        kb[1] if kb else '', kb[0] if kb else '', st])

with open(prefix + '-functions.csv', 'w', newline='\n') as out:
    w = csv.writer(out, lineterminator='\n')
    w.writerow(['address', 'native_name', 'native_reach', 'ui_subtree', 'data_refs', 'c_name', 'c_file',
                'c_defined', 'c_host_reachable', 'native_callees', 'direct', 'bound_elsewhere',
                'c_unreached', 'callee_no_c'])
    for a in starts:
        reach_kind = 'code' if a in code_reach else 'data' if a in data_reach else 'none'
        k = c_key(a)
        mapped = fmap.get(a)
        c = per_fn[a]
        w.writerow(['0x%08X' % a, names[a], reach_kind, int(a in ui_reach), data_refs.get(a, 0),
                    mapped[0] if mapped else '', (k[0] if k else (mapped[1] if mapped else '')),
                    int(k is not None), int(k in host_reach) if k else '',
                    len(native_edges.get(a, {})), c['direct'], c['bound_elsewhere'],
                    c['c_unreached'], c['callee_no_c']])

reachable = code_reach | data_reach
mapped_reach = [a for a in reachable if a in fmap]
c_found = [a for a in mapped_reach if c_key(a)]
print('native functions', len(starts), 'edges', sum(len(v) for v in native_edges.values()),
      'entry 0x%08X' % entry_root)
print('native reachable code', len(code_reach), 'data-only', len(data_reach),
      'unreached', len(starts) - len(reachable))
print('reachable mapped to C', len(mapped_reach), 'C definition found', len(c_found),
      'host-reachable', sum(c_key(a) in host_reach for a in c_found))
ui_c = [a for a in ui_reach if c_key(a)]
print('UI subtree', len(ui_reach), 'with C', len(ui_c), 'host-reachable',
      sum(c_key(a) in host_reach for a in ui_c), 'without C', len(ui_reach) - len(ui_c))
print('C definitions', len(defs), 'host roots', len(host_roots), 'host-reachable', len(host_reach))
print('edge status', dict(status_count))
