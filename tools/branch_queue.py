"""Group unowned game functions into call-tree branches (bottom-up work order).

Run from the repository root after coverage_gap.py, translation_index.py --rank and port_ready.py.
Call edges come from the whole-program Ghidra export in evidence/ (no live tool needed).
Writes build/coverage/branches.csv; prints counts and the largest branches only.
"""
import csv, os, re
from collections import defaultdict

CLEAN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXPORT = os.path.join(CLEAN, 'evidence', 'ghidra-typed-pseudocode-20261116-after-java-types.c')
COV = os.path.join(CLEAN, 'build', 'coverage')
SEH = lambda a: 0x56B000 <= a <= 0x56E200

q = {int(r['address'], 16): r['class'] for r in csv.DictReader(open(os.path.join(COV, 'queue.csv'), encoding='utf-8'))}
best = {int(r['address'], 16): r for r in csv.DictReader(open(os.path.join(COV, 'best.csv'), encoding='utf-8'))}
ready = {int(r['address'], 16): r for r in csv.DictReader(open(os.path.join(COV, 'ready.csv'), encoding='utf-8'))}

text = open(EXPORT, encoding='utf-8', errors='replace').read()
heads = list(re.finditer(r'(?m)^/\* ([0-9a-fA-F]{8}) (\S+) \*/', text))
name2a = {m.group(2): int(m.group(1), 16) for m in heads}
callees, sizes = defaultdict(set), {}
for i, m in enumerate(heads):
    a = int(m.group(1), 16)
    body = text[m.end():heads[i + 1].start() if i + 1 < len(heads) else len(text)]
    sizes[a] = body.count('\n')
    for n in set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', body)):
        b = name2a.get(n)
        if b is None and re.fullmatch(r'(?:FUN|thunk_FUN)_00[4-6][0-9a-fA-F]{5}', n):
            b = int(n[-8:], 16)
        if b is not None and b != a:
            callees[a].add(b)

todo = {a for a, c in q.items() if c != 'clean' and not SEH(a)}

import sys
if '--subtree' in sys.argv:
    # Bottom-up unowned subtree below the given addresses (a batch inside a large branch).
    starts = [int(x, 16) for x in sys.argv[sys.argv.index('--subtree') + 1:]]
    seen, stack, order = set(), [(s, 0) for s in starts], []
    while stack:
        a, d = stack.pop()
        if a in seen or a not in todo:
            continue
        seen.add(a)
        order.append((a, d))
        stack.extend((b, d + 1) for b in callees[a])
    for a, d in sorted(order, key=lambda x: -x[1]):
        r = ready.get(a)
        print('0x%08X d%d %s lines=%d %s' % (a, d, ('hist' + ('' if r['missing_callees'] == '0' else '-partial')) if r else
              best.get(a, {}).get('quality', 'exe'), sizes.get(a, 0), best.get(a, {}).get('function', '')[:40]))
    sys.exit(0)
callers = defaultdict(set)
for a, cs in callees.items():
    for b in cs:
        callers[b].add(a)
# Roots: unowned functions with no unowned caller (called from clean, dispatch tables or nowhere).
roots = sorted(a for a in todo if not (callers[a] & todo))
assigned, rows = {}, []
for root in sorted(roots, key=lambda r: -len(callees[r] & todo)):
    stack, order, seen = [(root, 0)], [], set()
    while stack:
        a, d = stack.pop()
        if a in seen or a in assigned:
            continue
        seen.add(a)
        order.append((a, d))
        stack.extend((b, d + 1) for b in callees[a] & todo)
    for a, d in order:
        assigned[a] = root
    for a, d in sorted(order, key=lambda x: -x[1]):
        r = ready.get(a)
        src = ('historical' if r and r['missing_callees'] == '0' else 'historical_partial') if r else \
            ('historical_weak' if best.get(a, {}).get('quality') in ('native', 'legacy_calls') else 'exe')
        rows.append(('0x%08X' % root, '0x%08X' % a, d, src, sizes.get(a, 0),
                     best.get(a, {}).get('function', ''), best.get(a, {}).get('file', '')))
# Cycles leave unassigned nodes: emit each as its own branch.
for a in sorted(todo - set(assigned)):
    rows.append(('0x%08X' % a, '0x%08X' % a, 0, 'exe', sizes.get(a, 0), '', ''))

with open(os.path.join(COV, 'branches.csv'), 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh)
    w.writerow(['root', 'address', 'depth', 'source', 'export_lines', 'function', 'file'])
    w.writerows(rows)
by = defaultdict(list)
for r in rows:
    by[r[0]].append(r)
print('unowned=%d branches=%d sources=%s' % (len(todo), len(by), dict(
    (s, sum(1 for r in rows if r[3] == s)) for s in ('historical', 'historical_partial', 'historical_weak', 'exe'))))
for root, rs in sorted(by.items(), key=lambda kv: -len(kv[1]))[:10]:
    print(root, len(rs), 'lines', sum(r[4] for r in rs), 'hist', sum(r[3].startswith('historical') for r in rs))
