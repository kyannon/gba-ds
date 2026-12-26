# picture probes (as in profiles.c)
D=(0x39,0x39,0x39)
def px(im,x,y): return im.getpixel((x,y))
def talk(im):
    return px(im,0,112)==D and px(im,239,113)==D and px(im,100,159)==D and px(im,100,112)==(0xDE,0xF7,0xFF) and not status(im)
def status(im):
    return all(px(im,x,6)==D and px(im,x,1)==D for x in (0,79,159,239))
def forecast(im):
    return px(im,2,62)==(0x73,0x8C,0x9C) and px(im,237,62)==(0x73,0x8C,0x9C) and px(im,121,85)==(0xEF,0xCE,0x73) and px(im,119,2)==D
def window(im):
    if status(im): return 0
    for k,x in enumerate((183,56)):
        if all(px(im,x,y)==D for y in range(4,156,12)): return k+1
    return 0
def weapons(im):
    return all(px(im,x,6)==D for x in (0,39,119,159,199,239))
def terrain(im):
    at=[(124,10),(127,10),(124,60),(124,75),(232,10),(235,10)]
    for c in range(4):
        dx=-120*(c&1); dy=64*(c>>1)
        if all(px(im,x+dx,y+dy)==D for x,y in at): return True
    return False
from PIL import Image, ImageChops
import os
_REF={}
def ref(name):
    if name not in _REF: _REF[name]=Image.open(os.path.join(os.path.dirname(__file__),name)).convert('RGB')
    return _REF[name]
def same(im, box, name):
    r=ref(name); c=im.crop(box)
    return ImageChops.difference(c,r).getbbox() is None
def prep(im): return same(im,(0,0,110,20),'ref_prep.png')
L=(0xDE,0xF7,0xFF)
def mission_up(im):
    return (not status(im)) and all(px(im,x,y)==D for x,y in ((0,1),(0,6),(239,6),(120,1))) and px(im,2,20)==(0xB5,0xCE,0xDE) and px(im,237,20)==(0xB5,0xCE,0xDE)
def talk_at(im,y0):
    if not (px(im,100,y0)==L and px(im,100,y0+1)==D and px(im,0,y0+3)==D and px(im,239,y0+3)==D and px(im,100,y0+47)==D): return False
    return (px(im,44,y0+2)==D and px(im,47,y0+2)==D) or (px(im,192,y0+2)==D and px(im,195,y0+2)==D)
def talk2(im):
    if status(im) or forecast(im) or weapons(im) or mission_up(im): return False
    return talk_at(im,0) or talk_at(im,112)
def find(im, name, xs, ys):
    r=ref(name); w,h=r.size
    for y in ys:
        for x in xs:
            if x+w<=240 and y+h<=160 and ImageChops.difference(im.crop((x,y,x+w,y+h)),r).getbbox() is None: return (x,y)
    return None
def prep2(im): return any(find(im,n,range(0,131),range(0,3)) is not None for n in ('ref_prep.png','ref_prep_jp.png'))
def team(im): return same(im,(48,0,190,18),'ref_team.png') or same(im,(48,0,190,18),'ref_team_jp.png')
def proceed(im): return same(im,(0,140,110,160),'ref_proceed.png') or same(im,(0,140,110,160),'ref_proceed_jp.png')
def menus(h, im):
    """the preparation menus: Team Select, every unit it lets through, Proceed: Yes. True if it did something"""
    if team(im):
        if proceed(im): h.tap('LEFT',20); h.tap('A',90); return True
        ys=[y for y in range(20,140) if im.getpixel((150,y))[1]>200 and im.getpixel((150,y))[0]<60]
        if ys and ys[0]>=110:          # the page's last row: on to the next page first
            h.tap('RIGHT',24)
        h.tap('A',24)
        return True
    if prep2(im): h.tap('UP',20); h.tap('A',90); return True
    return False
