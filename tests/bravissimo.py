"""Run from the root after compiling tests/bravissimo.c (see BRAVISSIMO.md)."""
from pathlib import Path
import subprocess
import numpy as np

def render(style, drums=0, bass=0, chords=0, extra=0, spring=0, held=1):
    args = (style, drums, bass, chords, extra, spring, held)
    pcm = subprocess.check_output(['./tests/bravissimo', *map(str, args)])
    return np.frombuffer(pcm, dtype='<i2').reshape(-1, 2)

def audible(x):
    return np.max(np.abs(x.astype(float))) > 50

assert not audible(render(0, 100, 100, 100, 100))
assert not audible(render(1, bass=100, chords=100, extra=100, held=0))
drums = set()
for style in range(1, 16):
    rhythm = render(style, drums=80, held=0)
    assert audible(rhythm)
    drums.add(rhythm.tobytes())
    for section in ('bass', 'chords', 'extra'):
        assert audible(render(style, **{section: 80})), (style, section)
assert len(drums) == 15
dry = render(10, drums=80)
wet = render(10, drums=80, spring=100)
assert not audible(dry[128010:]) and audible(wet[128010:])
assert np.array_equal(render(4, chords=80), render(4, chords=80, spring=100))
print('15 distinct drum parts. Bass, chords and Extra Men verified for every style.')
print('Isolated drum spring tail verified. Chords unaffected by drum send.')
