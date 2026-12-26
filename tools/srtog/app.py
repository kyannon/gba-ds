import sys, json, os, subprocess, glob
from PIL import Image, ImageDraw
APP='/home/claude/gba-ds/build/host/gba-ds'
ROM='/home/claude/srw/roms/Super_Robot_Taisen_-_Original_Generation_'+os.environ.get('SRTOG_REL','USA')+'.gba'
def play(seg, outdir, every=60, small=True):
    os.makedirs(outdir, exist_ok=True)
    for f in glob.glob(f'{outdir}/*.bmp'): os.remove(f)
    L=list(seg['keys']); n=seg['len']
    shots=[t for t in range(every, n, every)]
    ev=[(int(l.split()[0]), l.split()[1]) for l in L]+[(t,f'SHOT:{outdir}/s{t:06d}.bmp') for t in shots]
    ev.sort(key=lambda e:(e[0], e[1].startswith('SHOT')))
    with open(f'{outdir}/in.txt','w') as f:
        for t,k in ev: f.write(f'{t} {k}\n')
        f.write(f'{n+2} QUIT\n')
    env=dict(os.environ, SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy', GBADS_SYNC='1', GBADS_NOPACE='1',
             GBADS_DRAW_SHOTS_ONLY='1', GBADS_DEBUG='1', SDL_RENDER_DRIVER='software', GBADS_WINDOW='1024x1536')
    st=f'{outdir}/st'; subprocess.run(['rm','-rf',st])
    with open(f'{outdir}/log.txt','w') as lg:
        subprocess.run([APP,f'--state-dir={st}','--quick_bar_hint=0','--overlays=off',f'--load-state={seg["state"]}',f'--input-script={outdir}/in.txt',ROM],stdout=lg,stderr=subprocess.STDOUT,env=env,timeout=3600)
    # decisions with frame numbers
    f=0; out=[]
    for l in open(f'{outdir}/log.txt',errors='replace'):
        if l.startswith('frame '):
            try: f=int(l.split()[1].rstrip(':'))
            except: pass
        if l.startswith('srtog:'): out.append(f'{f}: {l.strip()}')
    open(f'{outdir}/dbg.txt','w').write('\n'.join(out)+'\n')
    sheet(outdir)
def sheet(outdir, cols=16):
    fs=sorted(glob.glob(f'{outdir}/s*.bmp'))
    for si in range(0,len(fs),128):
        part=fs[si:si+128]
        c=Image.new('RGB',(cols*84,((len(part)+cols-1)//cols)*140),(30,30,30)); d=ImageDraw.Draw(c)
        for i,fn in enumerate(part):
            im=Image.open(fn).convert('RGB').resize((80,120)); x=(i%cols)*84; y=(i//cols)*140
            c.paste(im,(x,y+16)); d.text((x,y+2),os.path.basename(fn)[1:7].lstrip('0'),fill=(255,255,0))
        c.save(f'{outdir}/sheet{si//128}.png')
        for fn in part: 
            Image.open(fn).convert('RGB').resize((256,384)).save(fn[:-4]+'.png'); os.remove(fn)
if __name__=='__main__':
    run=json.load(open(sys.argv[1])); i=int(sys.argv[2])
    seg=run['segs'][i]; play(seg, os.path.join(os.path.dirname(sys.argv[1]), 'app_'+seg['name']), int(sys.argv[3]) if len(sys.argv)>3 else 60)
