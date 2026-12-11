"""Prepare hand-only fist blood weights from verified local mesh captures.

Offline research tooling: never opens a process or edits installed game assets.
The engine binding still requires an in-game validation before production use.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from array import array
from pathlib import Path
import sys

ARM_NAMES = (
    'data_noa_Fighter_Injury_Blood_LeftArm',
    'data_noa_Fighter_Injury_Blood_RightArm',
)
FIST_NAMES = (
    'data_noa_Fighter_Clothing_Blood_LeftFist',
    'data_noa_Fighter_Clothing_Blood_RightFist',
)


def fnv1(text: str) -> int:
    value = 2166136261
    for byte in text.encode('ascii'):
        value = ((value * 16777619) ^ byte) & 0xffffffff
    return value


def extend_weights(positions: list[tuple[float, float, float]], weights: array) -> array:
    """Move only the hand part of each arm weight into its matching fist lane."""
    n = len(positions)
    if not n or len(weights) != 8 * n:
        raise ValueError('Expected eight planar weight channels')
    if any(not math.isfinite(x) or not 0 <= x <= 1 for x in weights):
        raise ValueError('Invalid source weights')
    result = array('f', weights)
    result.extend([0.0] * (2 * n))
    for vertex, position in enumerate(positions):
        if not all(math.isfinite(x) for x in position):
            raise ValueError('Invalid source position')
        # The verified hand atlas starts beyond abs(x)=0.49 in the bind pose.
        # Preserve every forearm vertex; blend smoothly across the hand root.
        t = min(1.0, max(0.0, (abs(position[0]) - .49) / .015))
        mix = t * t * (3 - 2 * t)
        for side in range(2):
            index = side * n + vertex
            original = weights[index]
            result[index] = original * (1 - mix)
            result[(8 + side) * n + vertex] = original * mix
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    parser.add_argument('--binding', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if sys.byteorder != 'little':
        raise RuntimeError('Capture format requires a little-endian host')
    meshes = json.loads((args.capture / 'vertex-streams.json').read_text())
    if len(meshes) != 1:
        raise ValueError('Expected one verified mesh capture')
    mesh = meshes[0]
    vertex_data = (args.capture / mesh['buffers'][0]['file']).read_bytes()
    if hashlib.sha256(vertex_data).hexdigest() != mesh['buffers'][0]['sha256']:
        raise ValueError('Mesh capture hash mismatch')
    n = mesh['vertex_count']
    positions = list(struct.iter_unpack('<fff', vertex_data[:12 * n]))
    binding = json.loads(args.binding.read_text())
    groups = [g for g in binding['groups'] if g['vertices'] == n]
    if not groups:
        raise ValueError('No matching blood group')
    group = groups[0]
    names = group['names']
    if len(names) != 8 or tuple(names[:2]) != ARM_NAMES:
        raise ValueError('Unexpected source channel order')
    if list(map(fnv1, names)) != group['hashes']:
        raise ValueError('Source channel hash validation failed')
    sources = [Path(g['weights_file']).read_bytes() for g in groups]
    if any(source != sources[0] for source in sources):
        raise ValueError('Matching meshes have different blood weights')
    source = sources[0]
    weights = array('f')
    weights.frombytes(source)
    candidate = extend_weights(positions, weights)
    changed = [i for i in range(n) if any(candidate[c * n + i] != weights[c * n + i] for c in range(2))]
    if not changed or any(abs(positions[i][0]) <= .49 for i in changed):
        raise ValueError('Unexpected hand selection')
    for i in range(n):
        before = sum(weights[c * n + i] for c in range(8))
        after = sum(candidate[c * n + i] for c in range(10))
        if abs(before - after) > 1e-6:
            raise ValueError('Blood weight conservation failed')
    if candidate[2 * n:8 * n] != weights[2 * n:8 * n]:
        raise ValueError('A non-arm region changed')
    payload = candidate.tobytes()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest_path = args.output / 'manifest.json'
    if manifest_path.exists():
        raise FileExistsError('Preserve the previous candidate')
    (args.output / 'hand-fist-weights.bin').write_bytes(payload)
    report = {
        'version': 1, 'vertices': n, 'source_channels': 8, 'channels': 10,
        'source_names': names, 'names': names + list(FIST_NAMES),
        'hashes': list(map(fnv1, names + list(FIST_NAMES))),
        'source_sha256': hashlib.sha256(source).hexdigest(),
        'candidate_sha256': hashlib.sha256(payload).hexdigest(),
        'mesh_sha256': mesh['buffers'][0]['sha256'],
        'changed_vertices': len(changed),
        'fist_positive_vertices': [sum(x > 0 for x in candidate[c * n:(c + 1) * n]) for c in (8, 9)],
        'forearms_unchanged': True, 'other_regions_unchanged': True,
        'weight_sums_preserved': True, 'installed': False,
        'engine_consumption_verified': False,
    }
    manifest_path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
