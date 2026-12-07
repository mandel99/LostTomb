"""Write function-map.csv: one row per translated native function.

    python -I tools/function_map_csv.py [results.json ...]

Rows come from evidence/function-map.json. The Unicorn columns keep the
verdict already in function-map.csv and take any newer one from the given
results files (default build/unicorn_diff/results.json), so partial `run
--only` results never erase earlier checks. tools/unicorn_diff/triage.json
explains differences that are known not to be translation errors.
"""
import csv
import datetime
import json
import os
import sys

CLEAN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_PATH = os.path.join(CLEAN, 'function-map.csv')
COLUMNS = ['Address', 'Name', 'Source', 'Header', 'Translation', 'Verification',
           'Unicorn', 'UnicornCases', 'UnicornDate', 'UnicornNote']


def short(text, limit=90):
    text = ' '.join(str(text or '').split())
    return text if len(text) <= limit else text[:limit - 3] + '...'


def unicorn_row(result, triage, today):
    status = result.get('status', '')
    stats = result.get('stats') or {}
    cases = ''
    if stats.get('cases'):
        cases = '%d/%d' % (stats.get('equal', 0), stats.get('cases', 0) - stats.get('both_fault', 0))
        if stats.get('both_fault'):
            cases += ' (%d both fault)' % stats['both_fault']
    note = triage.get(result['address'].upper().replace('0X', '0x'), '')
    if not note and status == 'DIFF':
        note = short(((result.get('example') or {}).get('problems') or [''])[0])
    if not note and status == 'skipped':
        note = short(result.get('reason'))
    if result.get('scratched'):
        # prepare --scratch-unbound: unaddressed members ran on zeroed scratch.
        # Only an equal verdict counts; otherwise the function stays skipped.
        if status != 'equal':
            note = short('%s with scratch: %s' % (status, note or (stats and cases) or ''))
            status = 'skipped'
        note = ('scratch-unbound %d; ' % result['scratched'] + note).rstrip('; ')
    return {'Unicorn': status, 'UnicornCases': cases, 'UnicornDate': today, 'UnicornNote': note}


def main():
    fmap = json.load(open(os.path.join(CLEAN, 'evidence', 'function-map.json'), encoding='utf-8'))
    entries = fmap['functions'] if isinstance(fmap, dict) else fmap
    previous = {}
    if os.path.exists(CSV_PATH):
        with open(CSV_PATH, newline='', encoding='utf-8') as f:
            previous = {row['Address']: row for row in csv.DictReader(f)}
    triage_path = os.path.join(CLEAN, 'tools', 'unicorn_diff', 'triage.json')
    triage = json.load(open(triage_path, encoding='utf-8')) if os.path.exists(triage_path) else {}
    today = datetime.date.today().isoformat()
    newer = {}
    paths = sys.argv[1:] or [os.path.join(CLEAN, 'build', 'unicorn_diff', 'results.json')]
    for path in paths:
        if os.path.exists(path):
            for result in json.load(open(path, encoding='utf-8')):
                newer[result['address'].upper().replace('0X', '0x')] = unicorn_row(result, triage, today)

    rows = {}
    for e in entries:
        address = e['address'].upper().replace('0X', '0x')
        row = {
            'Address': address,
            'Name': e.get('name', ''),
            'Source': e.get('source', ''),
            'Header': e.get('header', ''),
            'Translation': e.get('translation_status') or 'translated',
            'Verification': short(e.get('verification_status')),
        }
        old = previous.get(address, {})
        for key in COLUMNS[6:]:
            row[key] = old.get(key, '')
        row.update(newer.get(address, {}))
        if address in triage and row['Unicorn']:
            row['UnicornNote'] = triage[address]
        # An unchanged verdict keeps the date it was first recorded.
        if all(row[k] == old.get(k) for k in ('Unicorn', 'UnicornCases', 'UnicornNote')) and old.get('UnicornDate'):
            row['UnicornDate'] = old['UnicornDate']
        if address in rows:
            # One native entry with several C owners: keep every name.
            for key in ('Name', 'Source', 'Header'):
                if row[key] and row[key] not in rows[address][key].split('; '):
                    rows[address][key] = '; '.join(filter(None, (rows[address][key], row[key])))
            continue
        rows[address] = row
    with open(CSV_PATH, 'w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=COLUMNS, lineterminator='\n')
        writer.writeheader()
        for address in sorted(rows):
            writer.writerow(rows[address])
    checked = sum(1 for r in rows.values() if r['Unicorn'])
    equal = sum(1 for r in rows.values() if r['Unicorn'] == 'equal')
    print('rows %d, Unicorn checked %d, equal %d -> %s' % (len(rows), checked, equal, CSV_PATH))


if __name__ == '__main__':
    main()
