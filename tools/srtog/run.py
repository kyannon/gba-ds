import sys, json, os
from h import H
import scr
from adv import advance, is_free, cur
from bot import *

def keys_script(log):
    t=0; L=[]
    for k,n in log:
        L.append(f'{t} {k}'); t+=n
    L.append(f'{t} -')
    return L, t

def mark(h, sid, k, segs):
    if segs:
        prev=segs[-1]; prev['keys'],prev['len']=keys_script(h.log)
    name=f'seg_{sid:02x}_{k}'
    h.save(os.path.abspath(f'{h.out}/{name}.ss'))
    h.log=[]
    segs.append(dict(name=name, state=os.path.abspath(f'{h.out}/{name}.ss')))

def in_intermission(h):
    return h.u16(0x0200194A)==2 and (h.io(0)[0]&0x0B00)==0x0300

REL=os.environ.get('SRTOG_REL','USA')
INTER={'USA':'/home/claude/srw/end/o/inter0.ss','Europe':'/home/claude/srw/end/o_Europe/inter.ss','Japan':'/home/claude/srw/end/o_Japan/inter.ss'}[REL]
SAVE={'USA':'/home/claude/srw/end/work.sav','Europe':'/home/claude/srw/end/w_Europe.sav','Japan':'/home/claude/srw/end/w_Japan.sav'}[REL]
import h as Hmod
Hmod.ROM=f'/home/claude/srw/roms/Super_Robot_Taisen_-_Original_Generation_{REL}.gba'
def run(sid, turns=2, out=None):
    out=out or ('runs' if REL=='USA' else 'runs_'+REL)
    out=f'{out}/{sid:02x}'; h=Hmod.H(out,SAVE); segs=[]; notes=[]
    h.load(INTER); h.poke(0x02019B62,1,sid)
    h.log=[]
    for i in range(4): h.tap('DOWN')
    h.tap('A',100)
    # the story before: segment 0 is it all (the logo all through)
    mark(h,sid,'story',segs)
    if not advance(h, tag='adv'):
        notes.append('no free cursor'); mark(h,sid,'end',segs); segs.pop(); h.close(); return segs,notes
    for t in range(turns):
        invincible(h)
        if t>=1: weak_enemies(h)
        mark(h,sid,f't{t}',segs)
        us=units(h); own=[u for u in us if u[2]==0]; foes=[u for u in us if u[2]==1]
        others=[u for u in us if u[2] not in (0,1)]
        notes.append(f'turn {t}: {len(own)} own, {len(foes)} foes, {len(others)} other on screen')
        occ={(u[0],u[1]) for u in us}
        # the cursor over units and an empty square
        for u in (own[:3]+foes[:3]+others[:2]):
            goto(h,u[0],u[1]); h.wait(50)
        x,y=cur(h)
        empty=next(((x+dx,y+dy) for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(2,0),(-2,0),(0,2),(0,-2)) if (x+dx,y+dy) not in occ), None)
        if empty: goto(h,*empty); h.wait(60)
        # an enemy's range and status screen
        if foes:
            goto(h,foes[0][0],foes[0][1]); h.tap('A',60); h.tap('A',90); h.wait(60); backout(h,3); h.wait(30)
        # the minimap
        h.tap('SELECT',120); h.tap('B',60)
        # units act
        st='free'
        for u in own[:3]:
            if not is_free(h): backout(h,4)
            r=player_attack(h,u[0],u[1],notes,foes)
            if r=='no attack' and foes:
                f=min(foes,key=lambda e: abs(e[0]-u[0])+abs(e[1]-u[1]))
                r=player_move(h,u[0],u[1],f[0],f[1])
            st=settle(h)
            notes.append(f'  unit {u[:2]}: {r}, then {st}')
            if st!='free': break
        if st!='free': notes.append('stage over' if st=='over' else 'stuck'); break
        # end the phase from an empty square
        if not is_free(h): backout(h,4)
        us=units(h); occ={(u[0],u[1]) for u in us}; x,y=cur(h)
        empty=next(((x+dx,y+dy) for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(2,0),(-2,0),(0,2),(0,-2),(3,0),(-3,0)) if (x+dx,y+dy) not in occ), None)
        if not empty or not end_phase(h,*empty): notes.append('no end phase'); break
        st=settle(h,900)
        notes.append(f'  enemy phase, then {st}')
        if st!='free': break
    mark(h,sid,'end',segs); segs.pop()
    h.close()
    json.dump(dict(segs=segs,notes=notes),open(f'{out}/run.json','w'),indent=0)
    return segs,notes

if __name__=='__main__':
    sid=int(sys.argv[1],0); turns=int(sys.argv[2]) if len(sys.argv)>2 else 2
    segs,notes=run(sid,turns)
    print('\n'.join(notes)); print([ (s['name'], s.get('len')) for s in segs])
