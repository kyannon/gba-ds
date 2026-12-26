import sys, json, os, hashlib
from h import H
import scr
from adv import advance, is_free, cur

def sprites(h):
    v=h.peek(0x07000000,128*8); res=[]
    for i in range(128):
        a0=v[i*8]|v[i*8+1]<<8; a1=v[i*8+2]|v[i*8+3]<<8; a2=v[i*8+4]|v[i*8+5]<<8
        if (a0>>8)&3==2: continue
        res.append(dict(i=i,x=a1&0x1FF,y=a0&0xFF,tile=a2&0x3FF,pal=a2>>12))
    return res

def units(h):
    """map squares of the units on screen: [(mx,my,pal)]"""
    sp=sprites(h); c=[s for s in sp if s['tile']==975]
    if not c: return []
    cx,cy=c[0]['x']//16,c[0]['y']//16; mx,my=cur(h)
    out=[]
    for s in sp:
        if s['tile']==975 or s['x']>=240 or s['y']>=160: continue
        out.append((mx+s['x']//16-cx, my+s['y']//16-cy, s['pal']))
    return sorted(set(out))

def goto(h, tx, ty, wait=12):
    for _ in range(60):
        x,y=cur(h)
        if (x,y)==(tx,ty): h.wait(16); return True
        k='RIGHT' if x<tx else 'LEFT' if x>tx else 'DOWN' if y<ty else 'UP'
        h.tap(k,wait)
        if cur(h)==(x,y): return False  # map edge or blocked
    return False

def backout(h, n=4):
    for _ in range(n): h.tap('B',24)

def invincible(h):
    for n in range(48): h.poke(0x020175EC+0x44*n,2,50000)
def weak_enemies(h):
    for n in range(32):
        a=0x020182AC+0x44*n
        if h.u16(a)>1: h.poke(a,2,1)

def wait_scene_done(h, maxf=4000):
    """through a battle scene and its after-windows, pressing A on forecasts/messages, until the map is back"""
    for _ in range(maxf//30):
        sc=h.u16(0x0200194A)
        im=h.shot('_w')
        if sc==1 and not scr.talk2(im) and not scr.forecast(im) and h.bg0_empty(): return True
        h.tap('A',26)
    return False

def player_attack(h, ux, uy, log, foes=()):
    """with the cursor free: pick the unit at ux,uy, Attack, first weapon, the target, Start"""
    if not goto(h,ux,uy): return 'no reach'
    h.tap('A',30)                      # command menu
    if h.bg0_empty(): backout(h); return 'no menu'
    h.tap('DOWN',16); h.tap('A',40)    # attack
    im=h.shot('_a')
    if not scr.weapons(im): backout(h); return 'no attack'
    # a weapon in range: its name in white (red: out of range)
    rows=[i for i in range(5) if sum(1 for y in range(32+12*i,44+12*i) for x in range(4,90) if im.getpixel((x,y))==(255,255,255))>20]
    if not rows: backout(h,4); return 'no weapon in range'
    for _ in range(rows[0]): h.tap('DOWN',12)
    h.tap('A',40)                      # the weapon: its range on the map
    h.tap('A',60)                      # the target the cursor is on, if it's on one
    im=h.shot('_a2')
    if not scr.forecast(im) and foes:
        f=min(foes,key=lambda e: abs(e[0]-ux)+abs(e[1]-uy))
        goto(h,f[0],f[1]); h.tap('A',60); im=h.shot('_a2')
    if not scr.forecast(im):
        backout(h,6); return 'no forecast'
    h.tap('A',60)                      # Start
    wait_scene_done(h)
    return 'attacked'

def player_move(h, ux, uy, tx, ty):
    if not goto(h,ux,uy): return 'no reach'
    h.tap('A',30)
    if h.bg0_empty(): backout(h); return 'no menu'
    h.tap('A',40)                      # move: range up
    dx=(tx>ux)-(tx<ux); dy=(ty>uy)-(ty<uy)
    for k in range(3):
        if dx: h.tap('RIGHT' if dx>0 else 'LEFT',12)
        if dy: h.tap('DOWN' if dy>0 else 'UP',12)
    h.wait(16); h.tap('A',80)          # go there
    im=h.shot('_m')
    if h.bg0_empty():                   # no menu came: not a square it can go to
        backout(h,4); return 'move refused'
    # the menu after the move: its last item is Standby; UP wraps to it
    h.tap('UP',16); h.tap('A',60)
    wait_scene_done(h,1500)
    return 'moved'

def end_phase(h, ex, ey):
    if not goto(h,ex,ey): return False
    h.tap('A',30); h.tap('A',30)       # map menu, End Phase
    h.tap('A',30)                      # Yes
    return True

def enemy_phase(h, maxtaps=400):
    """until the player's free cursor again: A on forecasts (Start), the rest plays itself"""
    for i in range(maxtaps):
        ph=h.u8(0x02019B71); sc=h.u16(0x0200194A)
        if ph==0 and sc==1:
            if is_free(h): return True
        im=h.shot('_e')
        if scr.forecast(im) or scr.talk2(im): h.tap('A',30)
        else: h.wait(30)
    return False

def in_intermission(h):
    return h.u16(0x0200194A)==2 and (h.io(0)[0]&0x0B00)==0x0300

def settle(h, maxtaps=600):
    """until the player's free cursor ('free') or the intermission ('over'): A through conversations,
    forecasts (Start) and windows; waits through the rest (the enemy's moves, battle scenes)"""
    still=0; last=None
    for i in range(maxtaps):
        if in_intermission(h): return 'over'
        ph=h.u8(0x02019B71); sc=h.u16(0x0200194A)
        im=h.shot('_e')
        if ph==0 and sc==1 and is_free(h,im): return 'free'
        if scr.menus(h, im): continue
        if scr.talk2(im) or scr.forecast(im) or ph==0: h.tap('A',30)
        else: h.wait(30)
    return 'stuck'
