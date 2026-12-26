import json, re, os, shutil, glob, sys
REL=sys.argv[1]; P={'Europe':'eu','Japan':'jp'}[REL]; CODE={'Europe':'AOGP','Japan':'AOGJ'}[REL]
G='/home/claude/gba-ds-tests/states/super-robot-taisen-original-generation/'
S='super-robot-taisen-original-generation/'
RX=re.compile(r'^(\d+): srtog: scene (\d) disp (\w+) phase (\d) at (\w+) show (\d) battle (\d) turn (\d) own (\d) def (\d) mis (\d) last (\d) known (\d+) why (.*)$')
def decisions(d):
    out=[]
    for l in open(d+'/dbg.txt'):
        m=RX.match(l.strip())
        if m:
            g=m.groups(); out.append(dict(f=int(g[0]),scene=int(g[1]),phase=int(g[3]),show=int(g[5]),battle=int(g[6]),turn=int(g[7]),mis=int(g[10]),last=int(g[11]),why=g[13]))
    return out
def segs():
    for rj in sorted(glob.glob(f'runs_{REL}/*/run.json')):
        sid=rj.split('/')[1]
        for s in json.load(open(rj))['segs']:
            if 'keys' in s: yield sid,s
LOGO=lambda rule,shot,what: {"rule":rule,"what":what,"type":"uniform","shot":shot,"rect":[40,80,240,120],"color":"303030","frac":0.9}
PICT=lambda rule,shot,what: {"rule":rule,"what":what,"type":"not_uniform","shot":shot,"rect":[40,80,240,120],"color":"303030","frac":0.5}
cats=[
 ('hover', lambda d: d['why']=='-' and d['show']==3 and d['last']==1, 'PICT','SRTOG-4','the cursor free on a unit: its window, as wide as the screen'),
 ('turn-battle', lambda d: d['why']=='battle scene' and d['phase']==0 and d['show']==4, 'PICT','SRTOG-5','the player\'s unit held through its battle scene'),
 ('attacked', lambda d: (d['why']=='unit attacked') or (d['why']=='battle scene' and d['phase']!=0 and d['show']==5), 'PICT','SRTOG-6','an enemy\'s attack: the unit attacked'),
 ('enemy-turn', lambda d: d['phase']!=0 and d['show']==2 and d['last']>0 and d['why']=='-', 'PICT','SRTOG-2','the enemy\'s turn: the Mission screen'),
 ('minimap', lambda d: d['why']=='minimap' and d['last']>0, 'PICT','SRTOG-2','SELECT\'s minimap: the Mission screen'),
 ('empty', lambda d: d['why']=='-' and d['show']==2 and d['phase']==0 and d['last']>0, 'PICT','SRTOG-2','the cursor on an empty square: the Mission screen'),
 ('talk', lambda d: d['why']=='conversation' and d['battle']==1, 'LOGO','SRTOG-1','a conversation in a battle: the logo'),
 ('story', lambda d: d['why']=='conversation' and d['battle']==0, 'LOGO','SRTOG-1','a story scene before the battle: the logo'),
]
cases=[]; used=set()
for cat,sel,kind,rule,what in cats:
    found=None
    for sid,s in segs():
        ds=decisions(f'runs_{REL}/{sid}/app_{s["name"]}')
        for i,d in enumerate(ds):
            nxt=ds[i+1]['f'] if i+1<len(ds) else s['len']
            if sel(d) and nxt-d['f']>=32 and d['f']>40:
                found=(sid,s,d['f']); break
        if found: break
    if not found: print('none for',cat); continue
    sid,s,f=found; shot=f+24
    fx=f'{P}-end-s{sid}-{s["name"].split("_")[-1]}.ss'
    shutil.copy(s['state'],G+fx); used.add(fx)
    inp=[[int(l.split()[0]),l.split()[1]] for l in s['keys'] if int(l.split()[0])<=shot]
    chk=(PICT if kind=='PICT' else LOGO)(rule,cat,what)
    cases.append({"id":f"srtog-{P}-{cat}","rom":CODE,"state":S+fx,"desc":f"{REL}: {what} (from the owner's endgame save: scenario 0x{sid}, played by tools/srtog, Dec 26)","rules":["SRTOG-3",rule],"input":inp,"shots":{cat:shot},"checks":[chk]})
    print(cat, sid, s['name'], f)
json.dump(cases,open(f'cases_{P}.json','w'),indent=1)
