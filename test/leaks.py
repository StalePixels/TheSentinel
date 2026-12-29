#!/usr/bin/env python3
"""Looks for the original in the release and in the files that git takes: its texts, and
runs of its bytes that are not plain. The exit code is 1 when something is found."""
import os
import subprocess
import sys

os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RUN = 12
data = open('original/The Sentinel.dsk', 'rb').read()
runs = {}
for o in range(len(data) - RUN):
    r = data[o:o + RUN]
    if len(set(r)) > 6:
        for form in (r, bytes(255 - v for v in r)):
            runs.setdefault(form, o)
files = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], capture_output=True, text=True, check=True).stdout.split('\n')
files = [f for f in files if f and os.path.isfile(f)] + ['build/release/TheSentinel.nex']
bad = 0
for f in files:
    b = open(f, 'rb').read()
    for o in range(len(b) - RUN):
        at = runs.get(b[o:o + RUN])
        if at is not None:
            print('%s at %d has the bytes at %d of the original: %r' % (f, o, at, b[o:o + RUN]))
            bad += 1
            break
print('%d files, %d with bytes of the original' % (len(files), bad))
sys.exit(bad > 0)
