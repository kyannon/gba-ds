import hashlib
from h import H
import scr
def cur(h): return (h.u16(0x02019B9E),h.u16(0x02019BA0))
def is_free(h, im=None):
    sc=h.u16(0x0200194A); ph=h.u8(0x02019B71); disp=h.io(0)[0]
    if sc!=1 or ph!=0 or not (disp&0xF00): return False
    im=im or h.shot('_c')
    if scr.talk2(im) or scr.forecast(im) or not h.bg0_empty(): return False
    c0=cur(h); h.save('_free'); mark=len(h.log)
    h.wait(16); h.tap('B',30); im2=h.shot('_c2')
    ok=bool(scr.window(im2) or scr.terrain(im2)) and cur(h)==c0
    h.load('_free'); del h.log[mark:]
    return ok
def advance(h, maxtaps=2500, tag='adv'):
    seen=[]; inmenu=0
    for i in range(maxtaps):
        im=h.shot('_c')
        if i%50==0: im.save(f'{h.out}/{tag}_{i:04d}.png')
        if is_free(h, im): return True
        if inmenu<40 and scr.menus(h, im): inmenu+=1; continue
        hs=hashlib.md5(im.tobytes()).hexdigest()
        if hs in seen[-8:] or inmenu>=40 or (i%80==79):
            for k in range(4): h.tap('B',20)
            h.wait(60)                          # (menus slide in: looked at once still)
            seen=[]; inmenu=0
        else: seen.append(hs)
        h.tap('A',16)
    return False
