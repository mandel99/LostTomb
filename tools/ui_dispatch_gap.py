"""Gap table of the native UI dispatchers against the clean C and the Windows host.

Usage: python -I tools/ui_dispatch_gap.py OUT.csv
Reads the saved typed Ghidra pseudocode (evidence/ghidra-typed-pseudocode-*.c)
for background 0x004D71C0, foreground 0x004D75D0, input 0x004D8310 and the
advisor page switch 0x00520EA0, and lists each direct FUN_ callee with the
window cases it sits under, the clean C files that cite its address and
whether any game/platform file cites it (host wiring).
Static only: calls through pointers and inlined owners are not listed.
"""
import collections, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EV = os.path.join(ROOT, 'evidence', 'ghidra-typed-pseudocode-20261116-after-java-types.c')
DISPATCHERS = [('background', '004d71c0'), ('foreground', '004d75d0'),
               ('input', '004d8310'), ('advisor_page', '00520ea0')]

lines = open(EV, encoding='utf-8', errors='replace').read().split('\n')


def body(addr):
    for i, line in enumerate(lines):
        if line.startswith('/* ' + addr + ' '):
            out, depth, started = [], 0, False
            for s in lines[i + 1:]:
                out.append(s)
                depth += s.count('{') - s.count('}')
                started = started or '{' in s
                if started and depth == 0:
                    break
            return out
    return []


src = {}
for p in glob.glob(os.path.join(ROOT, 'game', '**', '*.[ch]'), recursive=True):
    src[os.path.relpath(p, ROOT).replace(os.sep, '/')] = open(p, encoding='utf-8', errors='replace').read()


PLAT = '\n'.join(t for p, t in src.items() if '/platform/' in p)


def names(addr):
    pat = re.compile(r'0x00' + addr, re.I)
    out = []
    for p, t in src.items():
        ls = t.split('\n')
        for i, l in enumerate(ls):
            if pat.search(l):
                for k in list(range(i, min(i + 5, len(ls)))) + list(range(i - 1, max(i - 4, -1), -1)):
                    m = re.search(r'\b(pharaoh_\w+)\s*\(', ls[k])
                    if m:
                        out.append(m.group(1))
                        break
    return sorted(set(out))


def cite(addr, pred):
    pat = re.compile(r'0x00' + addr, re.I)
    return sorted(p for p, t in src.items() if pred(p) and pat.search(t))


rows = []
for disp, addr in DISPATCHERS:
    cases, in_cases, seen = ['all'], False, collections.OrderedDict()
    for line in body(addr):
        m = re.match(r'\s*case (0x[0-9a-fA-F]+|\d+):', line)
        if m:
            if not in_cases:
                cases = []
            cases.append(str(int(m.group(1), 0)))
            in_cases = True
            continue
        if re.match(r'\s*default:', line):
            cases, in_cases = ['default'], True
            continue
        if line.strip():
            in_cases = False
        for w in re.findall(r'(?:DAT_00e38dda|windowId\w*|DAT_00d3a6c4) == (0x[0-9a-f]+|\d+)', line):
            cases = ['w' + str(int(w, 0))]
        for c in re.findall(r'FUN_00([0-9a-f]{6})', line):
            seen.setdefault(c.upper(), []).extend(x for x in cases if x not in seen.get(c.upper(), []))
    for a, cs in seen.items():
        c_files = cite(a, lambda p: '/include/' not in p and '/platform/' not in p)
        h_files = cite(a, lambda p: '/include/' in p)
        ns = names(a)
        host = cite(a, lambda p: '/platform/' in p) + [n for n in ns if re.search(r'\b' + n + r'\b', PLAT)]
        rows.append((disp, '0x00' + a, ' '.join(cs[:12]),
                     ';'.join(c_files[:2]) or ('header-only:' + ';'.join(h_files[:1]) if h_files else 'NONE'),
                     ';'.join(host[:2]), ';'.join(ns[:2])))

with open(sys.argv[1], 'w', newline='\n') as f:
    f.write('dispatcher,native,window_cases,clean_owner,host_cites,c_names\n')
    for r in rows:
        f.write(','.join('"%s"' % x for x in r) + '\n')
print('rows', len(rows), 'no_owner', sum(r[3] == 'NONE' for r in rows),
      'host_cited', sum(bool(r[4]) for r in rows))
