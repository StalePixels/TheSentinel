#!/usr/bin/env python3
"""Runs a scenario of this folder on an emulated Next.

    test/next/run.py NAME [KEY=VALUE ...]

NAME.scn has the steps for pinesy-harness, and NAME.lua, if there is one, is its
probe. A KEY=VALUE goes to the probe as TS_KEY.
HZ=60 runs the machine at 60 Hz. $TS_HARNESS is the folder of the
harness. $TS_BUILD is release, the default, or debug. The exit code is that of
the harness: not 0 when a check fails."""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
NAME, DISK = 'TheSentinel', 'The Sentinel.dsk'


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    harness = os.environ.get('TS_HARNESS') or sys.exit('run.py: set TS_HARNESS to the folder of the harness')
    out = os.path.join(ROOT, 'build', os.environ.get('TS_BUILD', 'release'))
    files = {'nex': os.path.join(out, NAME + '.nex'), 'map': os.path.join(out, 'tmp', NAME + '.map'),
             'disk': os.path.join(ROOT, 'original', DISK), 'scn': os.path.join(HERE, sys.argv[1] + '.scn')}
    for f in files.values():
        if not os.path.exists(f):
            sys.exit('run.py: %s is missing' % f)
    text = open(files['scn']).read()
    with tempfile.TemporaryDirectory() as work:
        # The harness takes no name with a space, so BASIC gives it back.
        shutil.copy(files['disk'], os.path.join(work, 'ts.dsk'))
        head = 'put %s /ts/%s.nex\nput %s/ts.dsk /ts/ts.dsk\nautostart .cd /ts\n' % (files['nex'], NAME, work)
        if '# no original' not in text:
            head += 'autostart MOVE "ts.dsk" TO "%s"\n' % DISK
        if '# 60 Hz' in text or 'HZ=60' in sys.argv:
            head += 'autostart REG 5,%REG 5|4\n'
        head += 'autostart .nexload %s.nex\nmap %s\n' % (NAME, files['map'])
        # what uses the network runs at real speed
        head += 'live cdn.nextbestnetwork.com\n' if '# network' in text else 'no-network\nmame -nothrottle\n'
        scn = os.path.join(work, '-'.join(['ts', sys.argv[1]] + [os.path.basename(a.split('=', 1)[1]).split('.')[0] for a in sys.argv[2:]]) + '.scn')
        with open(scn, 'w') as f:
            f.write(head + text)
        env = dict(os.environ, TS_LUA=HERE, TS_MAP=files['map'])
        for a in sys.argv[2:]:
            key, value = a.split('=', 1)
            env['TS_' + key] = value
        probe = os.path.join(HERE, sys.argv[1] + '.lua')
        if os.path.exists(probe):
            env['PINESY_HARNESS_PROBE'] = probe
        r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env)
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()
