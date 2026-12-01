#!/usr/bin/env python3
"""Compare six Driver US Rev 1 reference binaries with rebuilt outputs.

Python 3.8+; standard library only. No game files are included.
Exit 0: all six match directly and match the recorded reference SHA-1.
Exit 1: at least one content/reference mismatch. Exit 2: input/configuration error.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import sys

REFERENCE_SHA1 = {
    'SLUS_008.42': '94b44a84de2f9fa2dcaf120db2e7b3d74bc70d3d',
    'FRONTEND.BIN': '62f9e054eccd83f0aa688b6e1b5aad5693f35849',
    'MCARD.BIN': 'd25d51e8bf2226168551f46da83b238f7a62754b',
    'CRED.BIN': 'ea5a8e516f3642789131882aa5a2d17edd09ad4d',
    'IVIEW.BIN': '8ef018b016a0fd9679c87659ef16433fac2d26da',
    'NFMV.EXE': '45592283155ef3bcf04d64d68aa5b54d7dc87834',
}

def digest(data, algorithm):
    return hashlib.new(algorithm, data).hexdigest()

def verify(original_dir, rebuilt_dir):
    rows = []
    for name, expected in REFERENCE_SHA1.items():
        original_path = original_dir / name
        rebuilt_path = rebuilt_dir / name
        if original_path.samefile(rebuilt_path):
            raise ValueError('%s: original and rebuilt must be distinct files' % name)
        original = original_path.read_bytes()
        rebuilt = rebuilt_path.read_bytes()
        common = min(len(original), len(rebuilt))
        mismatches = sum(a != b for a, b in zip(original, rebuilt))
        extra = abs(len(original) - len(rebuilt))
        first = next((i for i in range(common) if original[i] != rebuilt[i]), None)
        if first is None and extra:
            first = common
        row = {
            'binary': name,
            'original_bytes': len(original),
            'rebuilt_bytes': len(rebuilt),
            'compared_positions': common,
            'different_common_bytes': mismatches,
            'unpaired_bytes': extra,
            'total_differing_positions': mismatches + extra,
            'first_differing_offset': first,
            'byte_identical': original == rebuilt,
            'reference_sha1': expected,
            'original_sha1': digest(original, 'sha1'),
            'rebuilt_sha1': digest(rebuilt, 'sha1'),
            'original_sha256': digest(original, 'sha256'),
            'rebuilt_sha256': digest(rebuilt, 'sha256'),
        }
        row['reference_sha1_verified'] = row['original_sha1'] == expected == row['rebuilt_sha1']
        row['passed'] = row['byte_identical'] and row['reference_sha1_verified']
        rows.append(row)
    return {
        'schema': 'driver-reference-byte-verification-v1',
        'verified_at_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'target_release': 'Driver: You Are the Wheelman - PlayStation US Rev 1, SLUS-008.42',
        'method': 'Read each complete input and compare every byte directly; independently calculate SHA-1 and SHA-256 for both inputs; require the recorded reference SHA-1.',
        'all_passed': all(row['passed'] for row in rows),
        'binaries_checked': len(rows),
        'total_original_bytes': sum(row['original_bytes'] for row in rows),
        'total_rebuilt_bytes': sum(row['rebuilt_bytes'] for row in rows),
        'total_differing_positions': sum(row['total_differing_positions'] for row in rows),
        'results': rows,
        'scope': 'This verifies byte identity of the six supplied original and rebuilt reference binaries. It does not by itself prove how a binary was built, original-source recovery, or Android runtime equivalence. Original Sony SDK/library code and original handwritten assembly may remain in the reference build.',
    }

def render_text(result):
    lines = [
        'DRIVER 1 - DIRECT BYTE-FOR-BYTE VERIFICATION',
        'UTC: ' + result['verified_at_utc'],
        'Release: ' + result['target_release'],
        'Result: ' + ('PASS' if result['all_passed'] else 'FAIL'),
        'Method: ' + result['method'],
        '',
    ]
    for row in result['results']:
        lines.extend([
            ('PASS ' if row['passed'] else 'FAIL ') + row['binary'],
            '  Original bytes: %d | Rebuilt bytes: %d | Differing positions: %d' % (row['original_bytes'], row['rebuilt_bytes'], row['total_differing_positions']),
            '  Original SHA-1:   ' + row['original_sha1'],
            '  Rebuilt  SHA-1:   ' + row['rebuilt_sha1'],
            '  Original SHA-256: ' + row['original_sha256'],
            '  Rebuilt  SHA-256: ' + row['rebuilt_sha256'],
            '  Reference SHA-1 verified: ' + str(row['reference_sha1_verified']),
            '',
        ])
    lines.extend([
        'TOTAL: %d binaries; %d original bytes; %d rebuilt bytes; %d differing positions.' % (result['binaries_checked'], result['total_original_bytes'], result['total_rebuilt_bytes'], result['total_differing_positions']),
        '', 'Scope: ' + result['scope'],
        'This is a reproducible project verification record, not a third-party certification.',
    ])
    return '\n'.join(lines) + '\n'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original-dir', required=True, type=Path)
    parser.add_argument('--rebuilt-dir', required=True, type=Path)
    parser.add_argument('--json', type=Path, dest='json_path')
    parser.add_argument('--text', type=Path, dest='text_path')
    args = parser.parse_args()
    try:
        result = verify(args.original_dir, args.rebuilt_dir)
        text = render_text(result)
        if args.json_path:
            args.json_path.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
        if args.text_path:
            args.text_path.write_text(text, encoding='utf-8')
        print(text, end='')
        return 0 if result['all_passed'] else 1
    except (OSError, ValueError) as exc:
        print('Verification error: %s' % exc, file=sys.stderr)
        return 2

if __name__ == '__main__':
    sys.exit(main())
