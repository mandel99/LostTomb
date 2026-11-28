"""Coverage gap between the pinned EXE function list, the clean map and PH Local C.

Usage: python -I tools/coverage_gap.py [PH_LOCAL_RESTORE_ROOT]
Writes build/coverage/queue.csv and prints compact counts only.
Classes per EXE function address:
  clean        - already owned in evidence/function-map.json
  ph_native    - PH Local typed C (game/ or direct_c/) without bridge patterns
  ph_bridge    - PH Local typed C that still uses register frames/address macros
  rea_only     - only generated decompilation exists -> translate via REA/Ghidra
"""
import csv, json, os, re, sys
from collections import Counter

CLEAN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PH = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.expanduser('~'), 'Documents', 'ChatGPT', 'PH Local Decompile', 'reused', 'restore')
# Same policy as migration_workflow.ps1 $bridgePattern: any call into the old restore counts.
BRIDGE = re.compile(r'Restore|LegacyBindings|Original[0-9A-Fa-f]|\bFUN_[0-9A-Fa-f]|'
                    r'\b(?:MiU|EU|U|W|B)\s*\(|\(uintptr_t\)|__asm|\(\s*[^)]*\*\s*\)\s*0x[0-9A-Fa-f]{6,}')
ADDR = re.compile(r'\bOriginal(00[4-6][0-9A-Fa-f]{5})\b')


def norm(a):
    return '0x%08X' % int(str(a), 16)


units = json.load(open(os.path.join(PH, 'units.json'), encoding='utf-8'))
allfn = {norm(u['provenance']['address']): u for u in units}
clean = {norm(e['address']): e for e in json.load(open(os.path.join(CLEAN, 'evidence', 'function-map.json'),
                                                       encoding='utf-8'))['functions']}

ph = {}  # address -> (class, file)
for sub in ('game', 'direct_c'):
    for root, _, files in os.walk(os.path.join(PH, sub)):
        for f in files:
            if not f.endswith('.c'):
                continue
            p = os.path.join(root, f)
            t = open(p, encoding='utf-8', errors='replace').read()
            cls = 'ph_bridge' if BRIDGE.search(t) else 'ph_native'
            rel = os.path.relpath(p, PH).replace('\\', '/')
            for a in set(ADDR.findall(t)):
                a = norm(a)
                if ph.get(a, ('',))[0] != 'ph_native':
                    ph[a] = (cls, rel)



def body(text, name):
    m = re.search(r'(?m)\b' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{', text)
    if not m:
        return None
    i, depth = text.index('{', m.start()), 0
    for j in range(i, len(text)):
        depth += {'{': 1, '}': -1}.get(text[j], 0)
        if depth == 0:
            return text[m.start():j + 1]
    return None


# Per-function classification through the binding inventory (old paths -> SourceLayout new paths).
layout = {f['old']: f['new'] for f in json.load(open(os.path.join(PH, 'metadata', 'SourceLayout.json'),
                                                     encoding='utf-8'))['files']}
cache = {}
for r in json.load(open(os.path.join(PH, 'metadata', 'GameCurrentReferenceBindings.json'),
                        encoding='utf-8'))['Rows']:
    src = (r.get('Providers') or [{}])[0].get('Source')
    if not src or not r.get('NativeEntry') or src.startswith('src/'):
        continue  # src/ = generated instruction units
    rel = layout.get(src, src)
    p = os.path.join(PH, rel)
    if p not in cache:
        cache[p] = open(p, encoding='utf-8', errors='replace').read() if os.path.exists(p) else None
    if cache[p] is None:
        continue
    b = body(cache[p], r['Target'])
    if b is None:
        continue
    a = norm(r['NativeEntry'])
    cls = 'ph_bridge' if BRIDGE.search(b[b.index('{'):]) else 'ph_native'
    if ph.get(a, ('',))[0] != 'ph_native':
        ph[a] = (cls, rel + '#' + r['Target'])

rows, cnt = [], Counter()
for a, u in sorted(allfn.items()):
    if a in clean:
        cls, src = 'clean', clean[a]['source']
    elif a in ph:
        cls, src = ph[a]
    else:
        cls, src = 'rea_only', u['file']
    cnt[cls] += 1
    rows.append((a, cls, src, u['name'], u.get('globals', 0), len(u.get('register_inputs', []))))

out = os.path.join(CLEAN, 'build', 'coverage')
os.makedirs(out, exist_ok=True)
with open(os.path.join(out, 'queue.csv'), 'w', newline='', encoding='utf-8') as fh:
    w = csv.writer(fh)
    w.writerow(['address', 'class', 'source', 'name', 'globals', 'register_inputs'])
    w.writerows(rows)
extra = len(set(clean) - set(allfn))
print('exe_functions=%d %s clean_not_in_exe_list=%d' % (len(allfn), dict(cnt), extra))
print('queue:', os.path.relpath(os.path.join(out, 'queue.csv'), CLEAN))
