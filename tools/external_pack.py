"""Build a self-contained translation pack for an external LLM.

Usage (from the repository root): python -I tools/external_pack.py g2-0046-004C g3-004D-0055 g4-0056-crt
Writes build/external/<name>.zip with per-function evidence (offline Ghidra
body with clean callee owners, capstone disassembly, legacy PascalCase body),
the clean headers, style examples and INSTRUCTIONS.md.
"""
import csv, io, json, os, re, subprocess, sys, zipfile

ROOT = os.getcwd()
LEGACY = os.path.normpath(os.path.join(ROOT, '..'))
OUT = os.path.join(ROOT, 'build', 'external')
groups = sys.argv[1:]
os.makedirs(OUT, exist_ok=True)

queue = {r['address'].upper(): r['class'] for r in csv.DictReader(open('build/coverage/queue.csv'))}
fmap = json.load(open('evidence/function-map.json', encoding='utf-8-sig'))['functions']
owners = sorted((e['address'], e['name'], e.get('header') or '', e['source']) for e in fmap)


def run(args):
    return subprocess.run(args, capture_output=True, text=True, errors='replace').stdout


def legacy_body(path, name):
    if not path or not name:
        return ''
    p = os.path.join(LEGACY, path.replace('restore/', '', 1))
    try:
        t = open(p, encoding='utf-8', errors='replace').read()
    except OSError:
        return ''
    m = re.search(r'(?m)^[^\n;{}]*\b' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{', t)
    if not m:
        return ''
    i, d = t.index('{', m.start()), 0
    for j in range(i, len(t)):
        d += {'{': 1, '}': -1}.get(t[j], 0)
        if d == 0:
            return t[m.start():j + 1]
    return ''


def disasm(addr):
    lines = run(['python', '-I', 'tools/disasm.py', addr]).splitlines()
    out = []
    for line in lines:
        out.append(line)
        if re.search(r':\s+ret\b', line) and len(out) > 4000:
            break
    # Trim trailing padding after the last ret of the function body.
    last = max((k for k, l in enumerate(out) if re.search(r':\s+ret\b', l)), default=len(out) - 1)
    return '\n'.join(out[:last + 1])


name = 'pharaoh-external-' + '-'.join(g.split('-')[0] for g in groups)
zpath = os.path.join(OUT, name + '.zip')
summary = {}
with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED) as z:
    for g in groups:
        rows = [r for r in csv.DictReader(open(f'docs/bulk/{g}.csv'))
                if queue.get(r['address'].upper()) != 'clean']
        summary[g] = len(rows)
        index = io.StringIO()
        w = csv.writer(index)
        w.writerow(['address', 'coverage_class', 'ghidra_name', 'legacy_file', 'legacy_function'])
        for r in rows:
            a = r['address']
            w.writerow([a, r['class'], r['name'], r['legacy_file'], r['legacy_function']])
            parts = ['# ' + a + ' ' + r['name'], '',
                     '## Offline Ghidra pseudocode (callee lines show the clean owner and signature)',
                     run(['python', '-I', 'build/coverage/tools/show.py', a]).rstrip(), '',
                     '## Native disassembly (capstone)', disasm(a), '']
            body = legacy_body(r['legacy_file'], r['legacy_function'])
            if body:
                parts += ['## Legacy PascalCase body (' + r['legacy_file'] + ', verified base, adapt it)',
                          body, '']
            z.writestr(f'{g}/{a}.md', '\n'.join(parts))
        z.writestr(f'{g}/index.csv', index.getvalue())
    own = io.StringIO()
    w = csv.writer(own)
    w.writerow(['address', 'name', 'header', 'source'])
    w.writerows(owners)
    z.writestr('clean_owners.csv', own.getvalue())
    for base, _, files in os.walk('game/include'):
        for f in files:
            p = os.path.join(base, f)
            z.write(p, p.replace('\\', '/'))
    for p in ['game/commerce/market_storage_search.c', 'game/ui/options_windows.c',
              'game/monuments/pyramid_workers.c', 'game/events/event_recurrence.c',
              'game/walker/combat_init.c', 'game/ui/popup_message.c']:
        z.write(p, 'examples/' + p.replace('\\', '/'))
    z.write('docs/external/INSTRUCTIONS.md', 'INSTRUCTIONS.md')
print(zpath, summary)
