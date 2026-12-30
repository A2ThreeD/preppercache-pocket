#!/usr/bin/env python3
# PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT
"""Build a self-contained offline HTML report from the canonical power CSV."""
import argparse
import base64
import csv
import datetime
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'docs/power/measurements.csv'
TEMPLATE = ROOT / 'tools/power_dashboard.template.html'
OUTPUT = ROOT / 'docs/power/index.html'
LOGO = ROOT / 'assets/branding/preppercache-pocket-mark.svg'
FIELDS = 'id date era model supply profile state min_ma max_ma peak_ma battery_chemistry battery_details voltage_v brightness_pct gps mesh wifi ble meter quality preferred notes'.split()
NUMBERS = ('min_ma', 'max_ma', 'peak_ma', 'voltage_v', 'brightness_pct')
PROFILES = ('Max battery', 'Balanced', 'Performance', 'Custom', 'Unrecorded')
SUPPLIES = ('AA input', 'USB input', 'Li-ion input', 'Unrecorded')
QUALITIES = ('reported', 'provisional', 'preliminary', 'meter_floor', 'lower_bound')


def read_measurements():
    records = []
    keys = set()
    ids = set()
    with DATA.open(encoding='utf-8', newline='') as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise ValueError('Unexpected measurement CSV columns')
        for line, record in enumerate(reader, 2):
            try:
                if None in record or any(v is None for v in record.values()):
                    raise ValueError('Incorrect number of fields')
                if not record['id'] or record['id'] in ids:
                    raise ValueError('Missing or duplicate measurement ID')
                ids.add(record['id'])
                if record['date']:
                    datetime.date.fromisoformat(record['date'])
                if (record['model'] not in ('2.8', '3.5') or record['supply'] not in SUPPLIES
                        or record['profile'] not in PROFILES or record['era'] not in ('current', 'historical')
                        or record['quality'] not in QUALITIES or record['preferred'] not in ('yes', 'no')
                        or not record['state']):
                    raise ValueError('Unknown configuration, quality or state')
                for field in NUMBERS:
                    value = None if record[field] == '' else float(record[field])
                    if value is not None and (not math.isfinite(value) or value < 0):
                        raise ValueError(f'Invalid {field}')
                    record[field] = value
                lo, hi, peak = (record[f] for f in ('min_ma', 'max_ma', 'peak_ma'))
                if (lo is None) != (hi is None) or (lo is not None and lo > hi):
                    raise ValueError('Current range must have ordered minimum and maximum')
                if peak is not None and hi is not None and peak < hi:
                    raise ValueError('Peak cannot be less than maximum steady current')
                if not lo and record['quality'] not in ('meter_floor', 'lower_bound'):
                    raise ValueError('Missing/zero current must be explicitly qualified')
                if record['quality'] == 'meter_floor' and (lo not in (None, 0) or hi not in (None, 0) or peak is not None):
                    raise ValueError('Meter-floor observation must not imply a measured current')
                if record['quality'] == 'lower_bound' and (peak is None or lo is not None):
                    raise ValueError('Lower-bound observation requires a peak threshold only')
                if record['voltage_v'] == 0 or (record['brightness_pct'] is not None and record['brightness_pct'] > 100):
                    raise ValueError('Invalid voltage or brightness')
                if record['preferred'] == 'yes':
                    key = tuple(record[k] for k in ('model', 'supply', 'profile', 'state'))
                    if key in keys or record['era'] != 'current':
                        raise ValueError('Duplicate or historical preferred reading')
                    keys.add(key)
                records.append(record)
            except ValueError as error:
                raise ValueError(f'{DATA.name}:{line}: {error}') from error
    return records


def json_script(value):
    # Neutralize HTML end tags even if notes contain markup or script text.
    return json.dumps(value, ensure_ascii=False, allow_nan=False).replace('<', '\\u003c')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Fail if the generated report is out of date')
    args = parser.parse_args()
    records = read_measurements()
    payload = {'records': records, 'csv': DATA.read_text(encoding='utf-8'),
               'last_test': max((r['date'] for r in records), default='')}
    template = TEMPLATE.read_text(encoding='utf-8')
    if template.count('__POWER_DATA__') != 1 or template.count('__POWER_LOGO__') != 1:
        raise ValueError('Dashboard template placeholders are missing or duplicated')
    report = template.replace('__POWER_LOGO__', base64.b64encode(LOGO.read_bytes()).decode('ascii'))
    report = report.replace('__POWER_DATA__', json_script(payload))
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text(encoding='utf-8') != report:
            parser.exit(1, 'Power dashboard is stale; run python3 tools/build_power_dashboard.py\n')
        print(f'Power dashboard is current ({len(records)} observations).')
    else:
        OUTPUT.write_text(report, encoding='utf-8')
        print(f'Built {OUTPUT.relative_to(ROOT)} ({len(records)} observations).')


if __name__ == '__main__':
    main()
