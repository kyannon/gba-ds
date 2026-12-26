import subprocess, os, time
from PIL import Image
ROM='/home/claude/srw/roms/Super_Robot_Taisen_-_Original_Generation_USA.gba'
HB='/home/claude/gba-ds/build/host/harness'
class H:
    def __init__(s, out, save):
        os.makedirs(out, exist_ok=True); s.out=out; s.n=0; s.log=[]  # log: (keys, frames) since last mark
        env=dict(os.environ, HARNESS_SAVE=save)
        s.p=subprocess.Popen(['stdbuf','-oL',HB,ROM,out],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True,env=env,bufsize=1)
    def raw(s, line):
        s.p.stdin.write(line+'\n'); s.p.stdin.flush()
    def sync(s):
        s.raw('peek 0x02000000 1')
        while True:
            l=s.p.stdout.readline()
            if l.startswith('02000000:'): return
            if not l: raise RuntimeError('harness died')
    def peek(s, a, n):
        s.raw(f'peek {a:#x} {n}'); out=[]
        while len(out)<n:
            l=s.p.stdout.readline()
            if not l: raise RuntimeError('harness died')
            if ':' in l and l.split(':')[0].strip().upper().startswith('0'):
                out+= [int(x,16) for x in l.split(':')[1].split()]
        return out
    def u8(s,a): return s.peek(a,1)[0]
    def u16(s,a): v=s.peek(a,2); return v[0]|v[1]<<8
    def io(s, off, n=1):
        s.raw(f'io {off:#x} {n}')
        while True:
            l=s.p.stdout.readline()
            if l.startswith('IO'): return [int(x,16) for x in l.split(':')[1].split()]
    def hold(s, k, n):
        s.raw(f'hold {k} {n}'); s.log.append((k,n))
    def wait(s, n):
        if n>0: s.raw(f'wait {n}'); s.log.append(('-',n))
    def tap(s, k, w=20):
        s.hold(k,4); s.wait(w)
    def poke(s,a,ln,v): s.raw(f'poke {a:#x} {ln} {v:#x}')
    def save(s,name): s.raw(f'save {name}'); s.sync()
    def load(s,name): s.raw(f'load {name}'); s.sync()
    def shot(s, name=None):
        s.n+=1; name=name or f'_s{s.n}'
        s.raw(f'shot {name}'); s.sync()
        return Image.open(f'{s.out}/{name}.png').convert('RGB')
    def bg0_empty(s):
        s.raw('layershot _ls'); s.sync()
        im=Image.open(f'{s.out}/_ls_L0.png').convert('RGB')
        return im.getcolors(1) is not None
    def close(s):
        try: s.raw('QUIT'); s.p.stdin.close()
        except Exception: pass
        s.p.wait(timeout=10)
