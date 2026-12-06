"""Index every existing C translation of pinned-EXE functions across both projects.

Usage: python -I tools/translation_index.py [ROOT ...]
Default roots: ../../ (game decompile and rewrite) and ../../../PH Local Decompile.
Writes build/coverage/translations.csv (all candidates) and best.csv (one per address);
prints compact counts only.

Address sources per function definition:
  name     - 8-hex address embedded in the function name (Original0044..., ph_00423530, ...C0044F660)
  comment  - single EXE address in the comment right before the definition or in the body head
  file     - address in the file name, for files defining one non-static function
  meta     - name -> address pairs harvested from JSON metadata
  forward  - definition reached through a single-call forwarding wrapper of an addressed function
Quality (best first): native, legacy_calls (typed C that calls old-named helpers),
frame (register frames / absolute addresses / macros), raw (Ghidra-style output).
"""
import csv, hashlib, json, os, re, sys
from collections import Counter, defaultdict

CLEAN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = os.path.dirname(os.path.dirname(CLEAN))  # game decompile and rewrite
ROOTS = [a for a in sys.argv[1:] if a != '--rank'] or [BASE, os.path.join(os.path.dirname(BASE), 'PH Local Decompile')]
SKIP_DIRS = {'.git', 'build', 'out', '.vs', 'node_modules', '__pycache__', 'logs', '.codex-build'}
LO, HI = 0x00401000, 0x0062FFFF

units = json.load(open(os.path.join(ROOTS[-1], 'reused', 'restore', 'units.json'), encoding='utf-8'))
EXE = {int(u['provenance']['address'], 16) for u in units}

HEX8 = re.compile(r'(?<![0-9A-Fa-f])(?:0x)?(00[4-6][0-9A-Fa-f]{5})(?![0-9A-Fa-f])')
DEF = re.compile(r'(?m)^(?:[A-Za-z_][\w \t\*]*?[\s\*])?([A-Za-z_]\w*)[ \t]*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*\{')
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'else', 'do', 'case'}
RAW = re.compile(r'\bundefined[1248]?\b|\bfunc_0x|\b_?DAT_[0-9a-fA-F]{6,}|\bin_E[A-Z]{2}\b|\bunaff_|\bCONCAT\d|\bextraout_|\bSUB\d\d\(')
FRAME = re.compile(r'RestoreFrame|LegacyBindings|\b(?:MiU|EU|U|W|B)\s*\(|\(uintptr_t\)|__asm|'
                   r'\(\s*[^)]*\*\s*\)\s*0x[0-9A-Fa-f]{6,}|\b0x00[4-9a-fA-F][0-9A-Fa-f]{5}u?\b|restore_global_ptr|->e[abcd]x\b')
LEGACY = re.compile(r'\bRestore\w*\(|\bOriginal[0-9A-Fa-f]{8}\(|\bFUN_[0-9A-Fa-f]{6,}\(|\bph_[0-9a-f]{8}\(|\brestore_\w+\(')
CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')
QUAL = {'native': 0, 'legacy_calls': 1, 'frame': 2, 'raw': 3}


def exe_addr(text):
    out = set()
    for h in HEX8.findall(text):
        v = int(h, 16)
        if v in EXE:
            out.add(v)
    return out


def body_end(text, start):
    depth = 0
    for j in range(start, len(text)):
        c = text[j]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return j + 1
    return len(text)


def quality(body):
    inner = body[body.index('{'):]
    if RAW.search(inner):
        return 'raw'
    if FRAME.search(inner):
        return 'frame'
    if LEGACY.search(inner):
        return 'legacy_calls'
    return 'native'


def forward_target(body):
    inner = body[body.index('{') + 1:-1]
    inner = re.sub(r'/\*.*?\*/|//[^\n]*', '', inner, flags=re.S).strip()
    if inner.count(';') != 1:
        return None
    calls = [c for c in CALL.findall(inner) if c not in KEYWORDS]
    return calls[0] if len(calls) == 1 else None


RERANK = '--rank' in sys.argv
if RERANK:
    ROOTS = [r for r in ROOTS if r != '--rank'] or [BASE, os.path.join(os.path.dirname(BASE), 'PH Local Decompile')]
defs = defaultdict(list)       # name -> [(file, quality, lines, sha, body_is_forward_to)]
addr_by_name = defaultdict(set)  # name -> {address, via}
cands = []                     # (addr, via, name, file)
seen_sha = set()
nfiles = 0
for root in ([] if RERANK else ROOTS):
    for d, dirs, files in os.walk(root):
        dirs[:] = [x for x in dirs if x not in SKIP_DIRS and not x.startswith('ghidra_')]
        for f in files:
            p = os.path.join(d, f)
            if f.endswith('.json') and os.path.getsize(p) < 40_000_000 and ('metadata' in d or 'evidence' in d):
                try:
                    js = json.load(open(p, encoding='utf-8'))
                except Exception:
                    continue
                stack = [js]
                while stack:
                    o = stack.pop()
                    if isinstance(o, dict):
                        addrs = set()
                        names = []
                        for k, v in o.items():
                            if isinstance(v, (dict, list)):
                                stack.append(v)
                            elif isinstance(v, str):
                                if re.fullmatch(r'(?:0x)?00[4-6][0-9A-Fa-f]{5}', v):
                                    addrs |= exe_addr(v)
                                elif re.fullmatch(r'[A-Za-z_]\w{3,}', v) and k.lower() in (
                                        'name', 'target', 'function', 'headername', 'logical_api', 'symbol',
                                        'c_name', 'api', 'owner', 'implementation', 'entry_name', 'canonical'):
                                    names.append(v.lstrip('_'))
                        if len(addrs) == 1:
                            a = next(iter(addrs))
                            for n in names:
                                addr_by_name[n].add((a, 'meta'))
                    elif isinstance(o, list):
                        stack.extend(x for x in o if isinstance(x, (dict, list)))
                continue
            if not f.endswith(('.c', '.cpp', '.inc', '.h')):
                continue
            try:
                raw = open(p, 'rb').read()
            except OSError:
                continue
            sha = hashlib.sha1(raw).hexdigest()
            if sha in seen_sha:
                continue
            seen_sha.add(sha)
            nfiles += 1
            text = raw.decode('utf-8', 'replace')
            rel = os.path.relpath(p, os.path.dirname(BASE)).replace('\\', '/')
            file_addr = exe_addr(f)
            matches = [m for m in DEF.finditer(text) if m.group(1) not in KEYWORDS]
            public = [m for m in matches if 'static' not in text[text.rfind('\n', 0, m.start()) + 1:m.start(1)]]
            for m in matches:
                name = m.group(1)
                end = body_end(text, text.index('{', m.end() - 1))
                body = text[m.start():end]
                q = quality(body)
                fw = forward_target(body)
                defs[name].append((rel, q, body.count('\n') + 1, fw))
                found = [(a, 'name') for a in exe_addr(name)]
                if not found:
                    head = text[max(0, m.start() - 600):m.start()]
                    head = head[head.rfind('}') + 1:]
                    head += '\n'.join(body.split('\n')[1:4])
                    ca = exe_addr(' '.join(re.findall(r'/\*.*?\*/|//[^\n]*', head, flags=re.S)))
                    if len(ca) == 1:
                        found = [(next(iter(ca)), 'comment')]
                if not found and len(file_addr) == 1 and len(public) == 1 and m is public[0]:
                    found = [(next(iter(file_addr)), 'file')]
                for a, via in found:
                    addr_by_name[name].add((a, via))

rows = []
if RERANK:
    for r in csv.DictReader(open(os.path.join(CLEAN, 'build', 'coverage', 'translations.csv'), encoding='utf-8')):
        rows.append((int(r['address'], 16), QUAL[r['quality']], r['quality'], r['via'], r['function'], r['file'], int(r['lines'])))
# Resolve: every definition of an addressed name, plus forwarding wrappers (2 levels).
for name, addrs in addr_by_name.items():
    for a, via in addrs:
        frontier = [(name, via, 0)]
        visited = set()
        while frontier:
            n, v, depth = frontier.pop()
            if n in visited:
                continue
            visited.add(n)
            for rel, q, lines, fw in defs.get(n, []):
                rows.append((a, QUAL[q], q, v, n, rel, lines))
                if fw and depth < 2:
                    frontier.append((fw, 'forward', depth + 1))

out = os.path.join(CLEAN, 'build', 'coverage')
os.makedirs(out, exist_ok=True)
rows.sort()
with open(os.path.join(out, 'translations.csv' if not RERANK else os.devnull), 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh)
    w.writerow(['address', 'quality', 'via', 'function', 'file', 'lines'])
    for a, _, q, v, n, rel, lines in rows:
        w.writerow(['0x%08X' % a, q, v, n, rel, lines])
RANK_EXCLUDE = re.compile(r'/(?:evidence|tests?|fixtures?)/|pseudocode|ghidra|decompil|\.rea\.c$|/il-batch|/redecompiled/|/original.c$|/trial.c$|/restore/src/|Pharaoh.exe.c$|^/restore-v7/|/reused/restore/src/', re.I)
SEH = re.compile(r'^(?:Unwind|Catch|Filter)_[0-9a-fA-F]{8}$')
best = {}
for r in rows:
    a, qn, q, v, n, rel, lines = r
    if v == 'forward' and (len(n) < 10 or re.fullmatch(r'[a-z]+', n)):
        continue  # generic local names (invoke, event, outside) resolve to unrelated bodies
    if SEH.match(n):
        q, qn = 'compiler_seh', 9
    elif RANK_EXCLUDE.search('/' + rel.split('/', 1)[-1]):
        q, qn = 'raw', 3
    key = (qn, 1 if lines <= 4 else 0, 'clean/' not in rel)
    if a not in best or key < best[a][0]:
        best[a] = (key, (a, qn, q, v, n, rel, lines))
with open(os.path.join(out, 'best.csv'), 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh)
    w.writerow(['address', 'quality', 'via', 'function', 'file', 'lines'])
    for a in sorted(best):
        _, (_, _, q, v, n, rel, lines) = best[a]
        w.writerow(['0x%08X' % a, q, v, n, rel, lines])
c = Counter(best[a][1][2] for a in best)
print('files=%d defs=%d addressed=%d of %d; best quality: %s' % (
    nfiles, sum(map(len, defs.values())), len(best), len(EXE), dict(c)))
print('via:', dict(Counter(best[a][1][3] for a in best)))
