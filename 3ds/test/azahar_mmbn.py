#!/usr/bin/env python3
"""The Azahar test's Battle Network run (.github/workflows/3ds-azahar.yml).

  azahar_mmbn.py prepare CODE FIXTURES RUN   the ROM, the states and the input script, for azahar_play.sh
  azahar_mmbn.py report CODE FIXTURES RUN    GBA DS's log, small screenshots (base64), and whether it passed

The script: the game started from the list, the state on the net loaded, its map waited for, up and down into a battle,
its chips; then a battle's state and the net's again, loaded over the running game.
"""
import base64, glob, gzip, io, os, re, subprocess, sys, zipfile

what, code, fixtures, run = sys.argv[1:5]
G = '/3ds/gba-ds/'
if what == 'prepare':
    for d in ('roms', 'sd', 'out'):
        os.makedirs(os.path.join(run, d), exist_ok=True)
    z = zipfile.ZipFile(f'{fixtures}/roms/{code}.zip')
    rom = [n for n in z.namelist() if n.lower().endswith('.gba')][0]
    open(f'{run}/roms/{code}.gba', 'wb').write(z.read(rom))
    for s in ('net', 'battle'):
        open(f'{run}/sd/{s}.state', 'wb').write(gzip.open(f'{fixtures}/states-3ds/{code}/{s}.state.gz').read())
    L = [(240, 'A'), (250, '-'), (900, f'LOAD:{G}net.state'), (2300, f'SHOT:{G}1net.bmp')]
    t = 2310
    for i in range(30):
        L.append((t, 'UP' if i % 2 == 0 else 'DOWN'))
        t += 45
    L += [(t, '-'), (t + 600, f'SHOT:{G}2walked.bmp'), (t + 620, f'LOAD:{G}battle.state'), (t + 640, 'R'), (t + 646, '-'),
          (t + 1200, f'SHOT:{G}3battle.bmp'), (t + 1220, 'RIGHT'), (t + 1226, '-'), (t + 1600, f'SHOT:{G}4right.bmp'),
          (t + 1620, f'LOAD:{G}net.state'), (t + 3000, f'SHOT:{G}5net.bmp'), (t + 3020, f'LOAD:{G}battle.state'), (t + 3040, 'R'), (t + 3046, '-'),
          (t + 3500, f'SHOT:{G}6battle.bmp'), (t + 3520, 'QUIT')]
    open(f'{run}/sd/play.txt', 'w').write(''.join(f'{a} {b}\n' for a, b in L))
else:
    from PIL import Image
    out = f'{run}/out'
    xwd = glob.glob(out + '/*.xwd')
    if xwd:
        subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'xwd2png.py')] + xwd)
    log = open(out + '/log.txt', errors='replace').read() if os.path.exists(out + '/log.txt') else ''
    print('---- log'); print('\n'.join(l[:300] for l in log.splitlines() if l and not l.startswith('textures:'))); print('---- end of log')
    if not log:
        for f in ('azahar.log', 'azahar_log.txt'):
            if os.path.exists(f'{out}/{f}'):
                print('----', f); print(open(f'{out}/{f}', errors='replace').read()[-6000:])
    for f in sorted(glob.glob(out + '/*.bmp') + glob.glob(out + '/*.png')):
        try:
            im = Image.open(f).convert('RGB')
        except Exception as e:
            print('no picture:', f, e); continue
        im = im.crop(im.getbbox() or (0, 0) + im.size)
        im.thumbnail((480, 480))
        b = io.BytesIO(); im.save(b, 'JPEG', quality=70)
        print(f'PIC {code}-{os.path.basename(f)} {base64.b64encode(b.getvalue()).decode()}')
    free = [int(x) for x in re.findall(r'memory: (\d+) KiB of the heap free', log)]
    checks = {
        'a map made': bool(re.search(r'area [0-9A-F]+ mapped', log)),
        'chip descriptions taken': log.count('chip description taken') >= 2,
        'every state loaded': 'not loaded' not in log and log.count('.state: loaded') >= 4,
        'left the game': 'leaving game' in log,
        'saved on leaving': 'leaving game' in log and 'auto-save failed' not in log,
        'nothing short of memory': not re.search(r'no memory|no executable memory', log),
    }
    for k, v in checks.items():
        print('ok  ' if v else 'FAIL', k)
    print('least of the heap free at a memory line:', min(free) if free else '?', 'KiB')
    print(f'::notice title={code} in Azahar::' + ', '.join(('' if v else 'NOT ') + k for k, v in checks.items()))
    sys.exit(0 if all(checks.values()) else 1)
