import json, re, os, shutil, sys
import h as Hm
from bot import *
from run import keys_script
REL=sys.argv[1]; P={'Europe':'eu','Japan':'jp'}[REL]; CODE={'Europe':'AOGP','Japan':'AOGJ'}[REL]
Hm.ROM=f'/home/claude/srw/roms/Super_Robot_Taisen_-_Original_Generation_{REL}.gba'
G='/home/claude/gba-ds-tests/states/super-robot-taisen-original-generation/'; S='super-robot-taisen-original-generation/'
LOGO=lambda rule,shot,what: {"rule":rule,"what":what,"type":"uniform","shot":shot,"rect":[40,80,240,120],"color":"303030","frac":0.9}
PICT=lambda rule,shot,what: {"rule":rule,"what":what,"type":"not_uniform","shot":shot,"rect":[40,80,240,120],"color":"303030","frac":0.5}
PIC=[32,64,992,704]
cases=[]
rj=lambda sid: json.load(open(f'runs_{REL}/{sid}/run.json'))
seg=lambda sid,n: [s for s in rj(sid)['segs'] if s['name'].endswith(n)][0]
# title: from power-on, no battery save
h=Hm.H('ox_'+P,'/nonexistent.sav'); h.wait({'Europe':1300,'Japan':500}[REL]); h.save(os.path.abspath(f'ox_{P}/title.ss')); h.close()
shutil.copy(f'ox_{P}/title.ss',G+f'{P}-title.ss')
cases.append({"id":f"srtog-{P}-title","rom":CODE,"state":S+f"{P}-title.ss","desc":f"{REL}: the title: the logo","rules":["SRTOG-1","SRTOG-3"],"shots":{"title":200},"checks":[LOGO("SRTOG-1","title","the logo on the title")]})
# the intermission (the endgame save's, after episode 41)
inter={'Europe':'/home/claude/srw/end/o_Europe/inter.ss','Japan':'/home/claude/srw/end/o_Japan/inter.ss'}[REL]
shutil.copy(inter,G+f'{P}-end-intermission.ss')
cases.append({"id":f"srtog-{P}-end-intermission","rom":CODE,"state":S+f"{P}-end-intermission.ss","desc":f"{REL}: the endgame save's intermission: the logo","rules":["SRTOG-1","SRTOG-3"],"shots":{"menu":60},"checks":[LOGO("SRTOG-1","menu","the logo in the intermission")]})
# grid off, ten units: the window; the units swept
s24=seg('24','t0'); shutil.copy(s24['state'],G+f'{P}-end-s24-t0.ss')
cases.append({"id":f"srtog-{P}-end-grid-off","rom":CODE,"state":S+f"{P}-end-s24-t0.ss","desc":f"{REL}: the endgame save (map grid off), scenario 0x24: the window under the cursor; resting, the player's units' windows taken","rules":["SRTOG-1","SRTOG-3","SRTOG-4","SRTOG-6"],"shots":{"hover":150},"checks":[PICT("SRTOG-4","hover","the unit's window with the grid off"),{"rule":"SRTOG-6","what":"the units' windows taken while the cursor rests","type":"log","match":"known 1[0-9] why same square, units swept"}]})
# the top conversation box after a won battle, and the items got
s03=seg('03','t0'); shutil.copy(s03['state'],G+f'{P}-end-s03-t0.ss')
RX=re.compile(r'^(\d+): srtog: .* why (.*)$')
dl=[(int(m.group(1)),m.group(2)) for m in (RX.match(l.strip()) for l in open(f'runs_{REL}/03/app_seg_03_t0/dbg.txt')) if m]
lastc=max(f for f,w in dl if w=='conversation')
aft=[f for f,w in dl if w=='after a conversation in a turn']
shots={"story":lastc+10}; chk=[LOGO("SRTOG-1","story","the logo with the story's conversation after the battle won")]
if aft: shots["items"]=aft[-1]+10; chk.append(LOGO("SRTOG-1","items","the logo after the battle won, not the last unit held"))
n=max(shots.values())
cases.append({"id":f"srtog-{P}-end-top-talk","rom":CODE,"state":S+f"{P}-end-s03-t0.ss","desc":f"{REL}: scenario 3 (the simulator) won by an attack: the story after, and the items got: the logo","rules":["SRTOG-1","SRTOG-3","SRTOG-5"],"input":[[int(l.split()[0]),l.split()[1]] for l in s03['keys'] if int(l.split()[0])<=n],"shots":shots,"checks":chk})
# another battle's state loaded: its own Mission screen
s04=seg('04','t0'); shutil.copy(s04['state'],G+f'{P}-end-s04-t0.ss')
h=Hm.H('ox_'+P,'/home/claude/srw/end/w_%s.sav'%REL); h.load(s04['state']); h.log=[]
print('settle',settle(h,300))
us=units(h); occ={(u[0],u[1]) for u in us}; x,y=cur(h)
e=next(((x+dx,y+dy) for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(2,0),(-2,0),(0,2),(0,-2)) if (x+dx,y+dy) not in occ))
goto(h,*e); h.wait(220)
L,n=keys_script(h.log); h.close()
inp=[[int(l.split()[0]),l.split()[1]] for l in L]+[[n+10,"LOAD:"+S+f"{P}-end-s24-t0.ss"],[n+80,"RIGHT"],[n+84,"-"],[n+120,"RIGHT"],[n+124,"-"]]
cases.append({"id":f"srtog-{P}-load-other","rom":CODE,"state":S+f"{P}-end-s04-t0.ss","desc":f"{REL}: scenario 4, the cursor on an empty square: its Mission screen; then scenario 0x24's state loaded and the cursor moved: that one's own picture","rules":["SRTOG-2","SRTOG-3"],"input":inp,"shots":{"ep4":n-4,"loaded":n+340},"checks":[PICT("SRTOG-2","ep4","scenario 4's Mission screen"),{"rule":"SRTOG-2","what":"another picture once the other state is loaded","type":"differs","a":{"shot":"ep4","rect":PIC},"b":{"shot":"loaded","rect":PIC},"frac":0.01}]})
json.dump(cases,open(f'cases_{P}_extra.json','w'),indent=1)
print([c['id'] for c in cases])
