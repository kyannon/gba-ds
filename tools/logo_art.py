#!/usr/bin/env python3
"""Makes src/logo_art.h: title logos cut out and touched up one by one, where a general rule along the edge left stray
pixels or a rough outline (the owner's notes of Dec 25 and 26, 2026).

    tools/logo_art.py [../gba-ds-tests]

Reads the fixtures' logo-art/CODE.logo.png, .fg.png and .title.png: the logo as the profile's own recipe makes it at
v1.9.7-dev e7fd49ba, the picture it was cut from and the whole title screen (`GBADS_LOGO_DEBUG=1 build/host/harness
ROM OUT` with 'logo logo'). Each game's function returns the finished logo. What goes into the source is which pixels
are logo, and the pixels that differ from the ROM's own (0xTTRRGGBB, TT how see-through); all others are taken from the
player's ROM as the logo is made (logo.c). RELEASES: the releases each one is for. One only
holds for the title it was cut from: `crc` in the table is of the ROM's own pixels in it, and a translated or recoloured
title that differs keeps the recipe's logo. A changed logo: raise REV, so that
installed copies make theirs again. Needs Pillow, numpy and scipy.
"""
import os
import sys

import numpy as np
from PIL import Image
from scipy import ndimage as nd

REV = 3
P = 8  # clear pixels kept round each logo while it's worked on
lum=lambda c:(c[...,0]*299+c[...,1]*587+c[...,2]*114)//1000
E8=np.ones((3,3),bool);E4=nd.generate_binary_structure(2,1)
dil=lambda m,n=1,e=E8:nd.binary_dilation(m,e,n)
def outside(m,e=E4):  # clear area joined to the border
    l,_=nd.label(~m,e);return l==l[0,0]
def put(a,m,c):a[m,:3]=c;a[m,3]=255
def grow(a,t,ok,n,box=None,e=E4):
    m=a[...,3]>0;s=m.copy()
    if box is not None:
        b=np.zeros_like(ok);b[box[1]:box[3],box[0]:box[2]]=1;ok=ok&b
    for _ in range(n): s|=dil(s,1,e)&ok
    put(a,s&~m,t[s&~m]);return a
def drop(a,n):  # small loose bits
    l,c=nd.label(a[...,3]>0,E8);s=nd.sum(a[...,3]>0,l,range(1,c+1))
    for i,v in enumerate(s,1):
        if v<n:a[l==i]=0
    return a
def soft(a,t,tol=30,depth=1,ins=True,far=60):   # as logo.c's stray_any
    a=a.copy();solid=a[...,3]==255;was=solid.copy()
    for d in range(depth):
        o=~solid if ins else outside(solid);ed=solid&dil(o,1,E4);new=[]
        for y,x in zip(*np.where(ed)):
            B=[]
            for r in (2,3,5):
                q=~was[y-r:y+r+1,x-r:x+r+1]
                B=t[y-r:y+r+1,x-r:x+r+1][q] if y>=r and x>=r else B
                if len(B)>=4: break
            if not len(B): continue
            best=None
            for dy in(-1,0,1):
                for dx in(-1,0,1):
                    if (dy or dx) and 0<=y+dy<a.shape[0] and 0<=x+dx<a.shape[1] and solid[y+dy,x+dx]:
                        f=a[y+dy,x+dx,:3];v=f-B;dd=(v*v).sum(1);w=a[y,x,:3]-B
                        T=np.clip((v*w).sum(1)/np.maximum(dd,1),0,1);r=np.abs(w-v*T[:,None]).max(1);s=r+(1-T)*6;s[(dd<far*far)|(T>.93)|(r>tol)]=1e9
                        i=s.argmin()
                        if s[i]<1e9 and(best is None or s[i]<best[0]):best=(s[i],T[i],f)
            if best:new.append((y,x,best))
        for y,x,(s,T,f) in new:a[y,x]=[*f,int(T*255)];solid[y,x]=False
    a[a[...,3]==0]=0;return a
def hard(a,t,tol=30,depth=2,ins=True,far=50,dark=None,cut=.5,only=None,fcol=None,reach=(2,3,5)):
    """blended edge pixels: solid in the colour beside them, or cleared"""
    a=a.copy();solid=a[...,3]>0;was=solid.copy();done=np.zeros_like(solid)
    for d in range(depth):
        o=~solid if ins else outside(solid,E8);ed=solid&dil(o,1,E4)&~done
        if only is not None: ed&=only
        new=[]
        for y,x in zip(*np.where(ed)):
            B=np.zeros((0,3))
            for r in reach:
                y0,y1,x0,x1=max(0,y-r),y+r+1,max(0,x-r),x+r+1
                B=t[y0:y1,x0:x1][~was[y0:y1,x0:x1]]
                if len(B)>=4: break
            if not len(B): continue
            best=None
            for dy in(-1,0,1):
                for dx in(-1,0,1):
                    Y,X=y+dy,x+dx
                    if not(dy or dx) or not(0<=Y<a.shape[0] and 0<=X<a.shape[1]) or not solid[Y,X]: continue
                    f=a[Y,X,:3]
                    if dark is not None and lum(f)>dark: continue
                    v=f-B;dd=(v*v).sum(1);w=a[y,x,:3]-B
                    T=np.clip((v*w).sum(1)/np.maximum(dd,1),0,1);r=np.abs(w-v*T[:,None]).max(1);s=r+(1-T)*6
                    s[(dd<far*far)|(T>.93)|(r>tol)]=1e9;i=s.argmin()
                    if s[i]<1e9 and(best is None or s[i]<best[0]):best=(s[i],T[i],f)
            if best:new.append((y,x,best))
        for y,x,(s,T,f) in new:
            if T>=cut: a[y,x]=[*(f if fcol is None else fcol),255];done[y,x]=1
            else: a[y,x]=0;solid[y,x]=False
        if not new:break
    a[a[...,3]==0]=0;return a
def nb(m,e=E8): return nd.convolve(m.astype(int),e.astype(int),mode='constant')-m
def tidy(a,col=None,crumbs=6,bump=2,holes=2,ins=True):
    """loose bits off, single bumps off, one-pixel nicks in the edge filled"""
    a=drop(a.copy(),crumbs)
    for _ in range(2):
        s=a[...,3]>0;n8=nb(s);n4=nb(s,E4)
        a[s&(n8<=bump)]=0
    s=a[...,3]>0
    if holes:
        l,n=nd.label(~s,E4)
        if n:
            c=np.bincount(l.ravel())
            fillm=(c[l]<=holes)&~s
            fill(a,fillm,col)
        s=a[...,3]>0;nick=~s&(nb(s,E4)>=3);fill(a,nick,col)
    return a
def fill(a,m,col=None):
    s=a[...,3]>0
    for y,x in zip(*np.where(m)):
        if col is not None: c=col
        else:
            q=[a[y+dy,x+dx,:3] for dy in(-1,0,1) for dx in(-1,0,1) if s[y+dy,x+dx]]
            if not q: continue
            c=min(q,key=lambda v:lum(v))
        a[y,x]=[*c,255]

hx=lambda s:np.array([int(s[i:i+2],16) for i in(0,2,4)])
def isc(a,cols,tol=6):
    m=np.zeros(a.shape[:2],bool)
    for c in cols.split(): m|=(np.abs(a[...,:3]-hx(c)).max(2)<=tol)
    return m&(a[...,3]>0) if a.shape[2]==4 else m
def box(a,*b):   # logo coordinates
    m=np.zeros(a.shape[:2],bool);
    for x0,y0,x1,y1 in b: m[P+y0:P+y1+1,P+x0:P+x1+1]=1
    return m
sat=lambda a:a[...,:3].max(2)-a[...,:3].min(2)
def peelc(a,ok,n=6,ins=True,e=E4):
    a=a.copy()
    for _ in range(n):
        s=a[...,3]>0;o=~s if ins else outside(s,E8);d=s&dil(o,1,e)&ok(a)
        if not d.any():break
        a[d]=0
    return a
def ring(a,c,e=E8,where=None,ins=True):
    s=a[...,3]>0;o=~s if ins else outside(s,E4);m=dil(s,1,e)&o
    if where is not None:m&=where
    a=a.copy();put(a,m,c);return a
def back(b,a,m): b=b.copy();b[m]=a[m];return b
F={}
def rec(*ks):
    def d(f):
        for k in ks:F[k]=f
        return f
    return d

def clos(m,n,e=E8):
    q=np.pad(m,n+2);return nd.binary_closing(q,e,n)[n+2:-n-2,n+2:-n-2]
def small(m,n):   # pieces under n pixels off
    l,c=nd.label(m,E8);z=np.bincount(l.ravel());z[0]=0;return m&(z[l]>=n)
@rec('U3IE','U3IJ')
def boktai(k,a,t):
    r,g,b=t[...,0],t[...,1],t[...,2];s=a[...,3]>0;H,W=s.shape;yy=np.arange(H)[:,None]*np.ones((1,W),int)
    top={'U3IE':50,'U3IJ':47}[k]
    out=a.copy();L=(yy<P+top)|0>0
    warm=(b<70)&(r>150);red=warm&(g<120);yel=warm&(g>=200)&(r>225)
    red=small(red&dil(s,1),6);L=yy<P+{'U3IE':47,'U3IJ':43}[k]
    ban=s&(yy>=P+{'U3IE':49,'U3IJ':46}[k])&~dil(red&(yy<P+{'U3IE':51,'U3IJ':50}[k]),2)
    c=np.zeros_like(a);rz=red&L|red&(nd.binary_dilation(red&L,E4,5,mask=red)&(yy<P+{'U3IE':51,'U3IJ':50}[k]))
    put(c,rz,t[rz]);y1=dil(rz,1)&~rz;put(c,y1,(255,239,0));y2=dil(rz|y1,1,E4)&~rz&~y1;put(c,y2,(222,156,16));c=drop(c,60)
    if k=='U3IJ':
        h=box(a,(99,45,116,51))&s&(c[...,3]==0);put(c,h&(g>=190),(255,239,0));put(c,h&(g<190),(222,156,16));c=drop(c,60)
    m=ban&(c[...,3]==0);tan=(b>74)|((r<150)&(g>70));m&=~(tan&dil(~s|(c[...,3]>0),2));m&=~((yy<P+{'U3IE':54,'U3IJ':52}[k])&(g>135));put(c,m,a[...,:3][m])
    zz=(yy>=P+42)&(yy<P+53)
    for _ in range(3):
        q=c[...,3]>0;c[q&zz&(nb(q)<=2)]=0
    return drop(c,60)
@rec('U33J')
def boktai3(k,a,t):  # the flames' and the letters' edges cut from the title's white sky; the subtitle keeps its white line
    Z=np.zeros(a.shape[:2],bool);Z[:P+90]=1;c=tidy(hard(a,t,only=Z))
    for _ in range(3):  # what's left of the sky's pale tan and grey, and loose dark dots
        s=c[...,3]>0;e=s&Z&dil(~s,1,E4)
        c[e&(sat(c)<115)&(lum(c)>95)]=0
    s=c[...,3]>0;d=s&Z&(lum(c)<45);c[small(d,1)&~small(d,6)&dil(~s,2)]=0
    return back(tidy(c),a,~Z)
@rec('ACBE')
def cbj(k,a,t):
    r,g,b=t[...,0],t[...,1],t[...,2];H,W=r.shape
    A=box(a,(3,5,126,45));red=A&(r>175)&(r-g>=0)&(r>=b)&~((r>225)&(g>225)&(b>225)&~box(a,(44,20,82,40)))
    red=small(red&~((r>200)&(g>150)&(b<120)),40);B=clos(red,3);B=nd.binary_fill_holes(B)
    J=box(a,(41,37,82,63))&(r>150)&(g>90)&(b<140)&(r>g);J=nd.binary_fill_holes(clos(small(J,30),2))
    m=dil(B,2)|dil(J,1);m|=box(a,(46,37,80,48))
    c=np.zeros_like(a);put(c,m,t[m]);L_=lum(t);bad=m&~B&~J&(L_>120);put(c,bad,(66,74,74));
    c=ring(c,(16,24,24),E4);return c
@rec('ACBJ')
def cbg(k,a,t):
    r,g,b=t[...,0],t[...,1],t[...,2]
    A=box(a,(4,12,117,95));red=A&(r>215)&(r-g>14)&(r-b>8)&~((b<150)&(g>120));red=small(red,12)&box(a,(4,12,117,56),(68,52,80,92))
    Y=box(a,(0,0,72,24))&(r>200)&(g>200)&(b<120);Y=nd.binary_fill_holes(clos(small(Y,5),3)|box(a,(30,13,53,23)))&box(a,(0,0,72,24))&(small(Y,5)|box(a,(30,12,54,24)))
    G=box(a,(30,54,98,80))&(r>140)&(r-b>35)&(g>100)&(r>=g);G=nd.binary_fill_holes(clos(small(G,20),1))
    B=nd.binary_fill_holes(clos(red|G&~box(a,(77,54,98,80)),5))&box(a,(3,10,118,95));B|=G;m=dil(B,2)|Y;c=np.zeros_like(a);put(c,m,t[m])
    L_=lum(t);bad=m&~B&~G&~Y&(L_>110);put(c,bad,(90,90,99));return ring(c,(0,0,0),E8)
@rec('A2CE','A2CP','A2CE-recolor')
def aos(k,a,t):
    # the subtitle's band: its own red out to a straight bottom edge, where the title's black bird covers two pixels of it
    red=(33,24,33) if k=='A2CE-recolor' else (156,24,41);Z=box(a,(74,42,138,52));s=a[...,3]>0
    if k=='A2CE-recolor':
        c=tidy(hard(a,t),crumbs=4);warm=(c[...,3]>0)&(c[...,0]>215)&(c[...,1]>110)&(c[...,1]<205)&(c[...,2]<190)&dil(c[...,3]==0,1);c[warm]=0
        c=back(tidy(c,crumbs=4),a,box(a,(136,14,150,26)));a2,t2,*_=load('A2CE');band=Z&(aos('A2CE',a2,t2)[...,3]>0)  # (the same tiles, other colours)
    else:
        c=tidy(hard(a,t),crumbs=4);yel=isc(c,'FFF76B FFFFBD FFC631 FFE75A',28);c[yel]=0;c=tidy(c,crumbs=4)
        band=Z&(c[...,3]>0)
        for y in range(46,53):
            x=np.where(band[P+y])[0];band[P+y,x[0]:x[-1]+1]=True
    m=band&s;put(c,m,a[...,:3][m]);put(c,band&~s,red);c[Z&~band]=0;return c
@rec('AC8J')
def cb2(k,a,t): return tidy(hard(a,t,dark=60),holes=12)
@rec('ASTJ')
def stf(k,a,t):
    R=box(a,(125,66,140,80));bgish=lambda q:(lum(q)<75)|isc(q,'395A94 63636B 6B6363 5A7BAD 4A6B9C',14)|((sat(q)<40)&(lum(q)<150))
    c=peelc(a,bgish,5);s=c[...,3]>0
    s2=nd.binary_opening(s,E4)|(s&(nb(s)>=5));c[~s2]=0;c=tidy(c,crumbs=30);c=ring(c,(8,16,24),E8);return back(c,a,R)
@rec('AFXJ')
def fft(k,a,t):
    c=a.copy();R=box(a,(0,3,207,8));w=isc(a,'C6F7BD',10)&R
    base=isc(a,'004A73 105284 184A7B 184A94',30)
    s=a[...,3]>0
    for y,x in zip(*np.where(w)):
        q=[a[y+j,x+i,:3] for j in(-1,0,1) for i in(-1,0,1) if s[y+j,x+i] and not w[y+j,x+i]]
        if q:c[y,x,:3]=sorted(q,key=lum)[len(q)//2]
    return c
@rec('2GBP')
def gbg(k,a,t):
    c=a.copy();col=a[...,:3][(a[...,0]>240)&(a[...,3]>0)][0];d=np.abs(a[...,:3]-col).max(2);paw=box(a,(95,3,111,16))
    s=a[...,3]>0;mid=s&isc(a,'BD316B',30);c[mid]=[*col,255];low=s&~mid&(d>30);c[low]=0;return back(c,a,paw&s&dil(~s|low,0+1)&box(a,(97,5,109,15)))
@rec('BGZE','BGZJ')
def mdg(k,a,t): return tidy(hard(a,t,dark=50))
@rec('A88J')
def ml(k,a,t): return tidy(hard(a,t,dark=70))
def smooth(m,sig=.75,K=8,th=.5):   # an even edge: how much of each pixel the rounded shape covers
    b=np.kron(m.astype(float),np.ones((K,K)));b=nd.gaussian_filter(b,sig*K)
    v=(b>th).astype(float);H,W=m.shape;return v.reshape(H,K,W,K).mean((1,3))
def over(c,alpha,col):   # col over c, by alpha
    c=c.astype(float);A=c[...,3]/255;o=alpha+A*(1-alpha);z=np.maximum(o,1e-6)
    for i in range(3): c[...,i]=(np.asarray(col)[...,i]*alpha+c[...,i]*A*(1-alpha))/z
    c[...,3]=o*255;c=np.rint(c).astype(int);c[c[...,3]<20]=0;return c
@rec('BMGJ')
def mgaj(k,a,t):
    Z=box(a,(-3,-3,41,56),(41,-3,68,12));base=box(a,(0,46,70,49));s=a[...,3]>0
    m=s&(Z|base)&(lum(a)<112)&(a[...,2]>a[...,0]+8);m=small(m,12);arc=box(a,(38,2,68,13))
    m|=arc&s&(lum(a)<175)&(sat(a)>20);m=small(m,12);m|=(nb(m)>=6)
    lower=box(a,(20,46,70,54))&s;c=a.copy();lt=s&lower&(lum(a)>150)&box(a,(0,49,46,56));c[lt]=0
    c2=over(np.zeros_like(a),smooth(m,.6,th=.47),(57,49,148))
    inside=m&(nb(m)>=7)&s;c2[inside]=a[inside]
    k2=Z&~box(a,(44,11,70,60))&~box(a,(38,14,44,60));c[k2]=c2[k2];return c
@rec('BMGE')
def mgae(k,a,t):
    Z=box(a,(-3,-3,50,54),(47,-3,76,11));c=a.copy();s=a[...,3]>0;L_=lum(a);sa=sat(a)
    gold=dil(s&(sa>45),1);Z&=~gold;base=box(a,(20,48,70,56))
    w=s&Z&(sa<45)&(L_>165);w&=~box(a,(18,51,70,56));w=small(w,14);w|=(nb(w)>=6)&Z;w&=nb(w)>=3
    d=s&Z&(L_<120)&(sa<60);d=small(d,5)
    e=np.zeros_like(a);e=over(e,smooth(dil(d,1,E4)&~w&Z&(d|(nb(d)>=4))|d,.55,th=.45),(8,8,8));e=over(e,smooth(w,.6),(239,239,247))
    c[box(a,(18,52,70,53))&s&(L_>150)&(sa<40)]=0
    A=e[...,3]>0;oo=(dil(w,1,E8)|dil(d,1,E4))&~A&Z;put(e,oo,(132,132,140))
    g=(e[...,3]>0)&(e[...,3]<255);v=e[...,3:4]/255.;e[g,:3]=(e[...,:3]*v+132*(1-v)).astype(int)[g];e[g,3]=255
    c[Z]=e[Z]
    Rr=box(a,(96,12,126,54));q=Rr&(c[...,3]==0)&(t[...,2]<235)&(t[...,0]<110)&((t[...,2]<60)|(t[...,0]>30));q&=dil(c[...,3]>0,3);put(c,q,t[q])
    lf=box(a,(178,18,190,36));c[lf&(sat(c)>90)&(c[...,0]>180)&(nb(c[...,3]>0)<=3)]=0
    return tidy(c,crumbs=8,bump=1)
@rec('BMVJ')
def mpl(k,a,t): return back(tidy(hard(a,t,dark=60)),a,box(a,(212,28,226,38)))
@rec('A6BE')
def bn3(k,a,t):
    c=back(tidy(hard(a,t)),a,box(a,(206,0,228,9)));y=np.where((c[...,3]>0).any(1))[0][-1];n=(c[y,:,3]>0).sum();c[y if n<110 else 0]=0;return c
@rec('BR5E','BR5P','BR6E','BR6P')
def bn6(k,a,t):
    yy=np.arange(a.shape[0])[:,None]*np.ones((1,a.shape[1]),int);sub=yy>=P+51;gre='5' in k
    lil='C6C6DE CECEE7 BDBDD6 DED6E7 9C9CCE 7373BD ADADD6 8C8CC6' if gre else 'E7CEE7 DEC6DE CEBDBD D6BDD6 B59CB5 C6ADC6 A584A5'
    fr='394284 39395A 424A8C 4A4A73 31316B 734263 7B526B 84636B 5A424A 634A5A 6B4A63 523A4A'
    pink=lambda z:(isc(z,lil,12) if gre else (z[...,0]>=z[...,2]-10)&(z[...,1]<z[...,0]-8)&(z[...,2]>z[...,1]+4)&(z[...,3]>0))
    six=lambda z:np.where(sub,pink(z),isc(z,lil,12)|isc(z,fr,12))
    c=peelc(a,six,14,ins=False,e=E8);dk=(16,16,24);s=c[...,3]>0
    mid=(yy>=P+63)&(yy<=P+69)&pink(c);c[mid]=0;s=c[...,3]>0;ho=~s&~outside(s,E4)&sub&(yy<P+63);ho|=~s&~outside(s,E4)&(yy>P+69);l,n=nd.label(ho,E4);z=np.bincount(l.ravel());put(c,ho&(z[l]<=30),dk);s=c[...,3]>0
    e=s&sub&dil(outside(s,E4),1,E8)&(lum(c)>95)&(sat(c)<60);put(c,e,dk)
    s=c[...,3]>0;put(c,s&dil(~s,1,E8)&(lum(c)<70),dk);c=drop(c,10)
    s=c[...,3]>0;br=s&(lum(c)>75)&~sub;put(c,dil(br,1,E8)&~s&~sub,dk)
    s=c[...,3]>0;c[s&sub&(nb(s)<=2)]=0;s=c[...,3]>0;put(c,~s&sub&(nb(s,E4)>=3),dk)
    for _ in range(3):
        s=c[...,3]>0;c[s&sub&(lum(c)<60)&(nb(s)<=3)]=0
    return drop(c,10)
@rec('A9ME')
def mra(k,a,t):
    Z=np.zeros(a.shape[:2],bool);Z[:P+98]=1;return back(a,tidy(hard(a,t,dark=175,only=Z)),Z)
@rec('A3VE')
def spp(k,a,t):
    a=a.copy();yl=box(a,(14,93,36,108),(130,93,154,108),(32,108,46,121),(122,108,136,121))&(sat(a)>70)&(a[...,2]<150)&(a[...,1]>150);l,n=nd.label(yl,E8);z=np.bincount(l.ravel());a[yl&(z[l]<16)]=0
    FL=box(a,(-2,22,34,112),(128,22,170,86));gr=FL&(a[...,3]>0)&(a[...,2]>a[...,0]+14)&(lum(a)>60);a[gr&dil(a[...,3]==0,1)]=0
    Z=box(a,(33,0,122,30),(20,92,130,130));return tidy(hard(a,t,only=Z,cut=.45),crumbs=4)
@rec('AOWE','AOWP')
def spy(k,a,t):
    H,W=a.shape[:2];Z=box(a,(0,8,30,140),(185,8,230,140),(0,85,230,140));return back(tidy(hard(a,t,only=Z,cut=.5,tol=40)),a,~dil(Z))
@rec('AWAJ')
def wl4(k,a,t): return back(tidy(hard(a,t)),a,box(a,(180,40,210,55)))
@rec('RZWE')
def wwt(k,a,t):
    c=tidy(hard(a,t),crumbs=8);c=peelc(c,lambda z:isc(z,'6B6321 5A5239 423929 847B42 524A21 39311 '.replace('39311 ','393110'),14),2);c=tidy(c,crumbs=8);tw=box(a,(-3,8,212,80));s=c[...,3]>0;wh=s&(lum(c)>200)&(sat(c)<30)&small(dil(s&(c[...,0]>200)&(c[...,2]<60),3),200)&tw
    c=ring(c,(0,0,0),E4,where=dil(wh,1,E4)&tw);return back(c,a,box(a,(136,-2,150,8)))
@rec('AY8J')
def rsdj(k,a,t):
    Z=box(a,(-2,43,176,69));r,g,b=a[...,0],a[...,1],a[...,2];s=a[...,3]>0
    R8=box(a,(166,58,186,72));Z&=~R8;br=s&Z&(b>=r-6)&(lum(a)>75)&(b>110);br=small(br,8);br|=Z&s&(nb(br)>=6)
    c=a.copy();low=Z&~br;c[low]=0
    o=dil(br,1,E8)&~br&Z;put(c,o,(0,24,41));o2=dil(br|o,1,E4)&~br&~o&Z&s&(lum(a)<60)&(b>=r);
    q=c[...,3]>0;fill(c,Z&~q&(nb(q,E4)>=3),(0,24,41));return drop(c,8)
@rec('AL4E')
def dk(k,a,t): return tidy(hard(a,t,dark=75),holes=4)
@rec('BCNE','BYGE','AY8E','AY8P')
def cuts(k,a,t):
    # logo coordinates: a grey dot by the tyre; the small SHONEN JUMP'S and the second (TM); red dots by the lettering
    b=a.copy();z={'BCNE':[(30,118,30,118)],'BYGE':[(0,0,239,4),(195,80,201,83)],'AY8E':[(169,33,171,35),(159,41,159,41),(49,39,49,39)],
                  'AY8P':[(169,33,171,35),(159,41,159,41)]}[k]
    b[box(a,*z)]=0;return b
def spans(a,rows,ox=0,oy=0):
    m=np.zeros(a.shape[:2],bool)
    for y,r in rows.items():
        for q in r.split(): u,v=map(int,q.split('-'));m[P+oy+y,P+ox+u:P+ox+v+1]=1
    return m
GT3={26:'10-14 22-32 35-38 47-50 53-57 64-68 74-77 82-91 94-105',27:'9-14 21-24 30-33 35-38 46-49 52-57 63-69 74-76 80-84 93-97',
28:'8-10 12-14 21-24 30-33 35-38 45-48 51-53 55-57 63-69 73-75 79-82 93-96',29:'6-8 12-14 20-23 30-33 35-38 43-46 49-51 55-57 62-64 67-70 72-74 78-81 92-102',
30:'5-7 12-14 19-22 29-32 35-38 41-45 48-50 55-58 61-63 67-74 77-80 92-95',31:'3-14 19-22 28-31 35-43 46-58 61-63 68-73 77-80 91-94',
32:'2-4 11-14 18-21 27-30 36-41 44-47 55-58 60-62 69-73 77-82 91-94',33:'0-3 11-15 17-28 36-39 43-46 55-58 60-62 70-73 79-90 90-101'}
@rec('A2GE')
def gt3(k,a,t):
    c=a.copy();sub=box(a,(-3,25,120,60));c[sub&((lum(a)<175)|(np.arange(a.shape[0])[:,None]>P+27))]=0
    three=box(a,(80,0,113,24));L=spans(a,GT3);o=dil(L,1,E4)&~L
    put(c,o,(200,200,208));put(c,L,(0,0,0));return c
@rec('AGWE')
def gt2(k,a,t):
    c=a.copy();yy,xx=np.mgrid[:a.shape[0],:a.shape[1]];yy-=P;xx-=P
    two=(xx>=140-(yy-32)*1.0)|(yy>=40)&(xx>=96)|(yy>=37)&(xx>=113+(39-yy)*3)
    on=a[...,3]>0;A=(yy>=30)&(yy<=39)&(xx>=3)&(xx<98)&(lum(t)<58)&(sat(t)<40)&on
    CE=(yy>=30)&(yy<=39)&(xx>=98)&(xx<=131)&on&(lum(a)<np.where(xx>=117,108,60))&(sat(a)<60)
    B=(yy>=42)&(yy<=46)&(xx<96)&(lum(t)<80)&on
    L=small(A|CE,5)|B;zone=((yy>=30)&(yy<=48)&(xx<98)&~two)|((yy>=30)&(yy<=40)&(xx>=98)&(xx<=131)&(yy<=39-(xx-122)*.45)&~(on&(lum(a)>170)&(yy>=37)));yel=(sat(a)>90)|(lum(a)>205)&(xx<98)
    c[zone&~(yel&(yy<=33))]=0;o=dil(L,1,E4)&~L&((c[...,3]==0)|zone);put(c,o,(200,200,200));put(c,L,(0,0,0));return drop(c,6)
def peel(a,ok,n=9,ins=False):   # clear edge pixels matching ok, from the outside in
    a=a.copy()
    for _ in range(n):
        s=a[...,3]>0;o=~s if ins else outside(s,E8);e=s&dil(o,1,E4)&ok(a)
        if not e.any():break
        a[e]=0
    return a
def rim(a,c,n=1,e=E8,ins=True):
    a=a.copy();s=a[...,3]>0;o=~s if ins else outside(s);put(a,dil(s,n,e)&o,c);return a
def grid(a): return np.mgrid[:a.shape[0],:a.shape[1]]
@rec('BHTE','BHTJ')
def hp(k,a,t):
    g=a[...,1]-np.maximum(a[...,0],a[...,2]);b=a.copy();m=(g>4)&(a[...,3]>0)
    v=lum(a);put(b,m,np.stack([v*.86,v*.88,v],2).astype(int)[m]);return b
@rec('BMEP')
def mp(k,a,t): return rim(a,(0,0,0))
@rec('ARJJ')
def crgx(k,a,t):
    b=peel(a,lambda a:(lum(a)>185)&(sat(a)<30),6,True);H,W=a.shape[:2];kana=np.zeros((H,W),bool);kana[P+75:,P+150:]=1
    b[kana]=a[kana];b=drop(b,6);return rim(soft(b,t,25,0),(255,255,255))
@rec('ACFE')
def crv(k,a,t):
    a=a.copy();L_=lum(t);yy,xx=grid(a);yb=(yy>=P+51)&(yy<=P+75)&(xx>=P+188)&(xx<=P+218);q=t[...,0]-t[...,2]
    bright=yb&((L_>205)|((q>60)&(L_>120)))&(xx<P+218-(yy-P-51)*0.55+1);l,_=nd.label(bright|((a[...,3]>0)&yb),E4)
    c=np.bincount(l[bright]);c[0]=0;put(a,l==c.argmax(),t[l==c.argmax()]);return soft(drop(grow(a,t,L_<95,2),8),t,25,1)
@rec('ACAE')
def gt1(k,a,t):
    yy,xx=grid(a);return grow(a.copy(),t,(lum(t)<30)&(xx>P+95)&(xx<P+118)&(yy>P+20)&(yy<P+31),3)
@rec('BZMJ')
def tmc(k,a,t):
    yy,xx=grid(a);b=a.copy();u=(yy<P+8)&(xx>P+55)&(sat(a)<60);b[u]=0
    b=peel(b,lambda a:(sat(a)<70)&~((yy>P+68)&(a[...,2]>a[...,0]+40)),2,True);return soft(b,t,25,1)
@rec('BDTE')
def rcr(k,a,t):
    b=soft(a,t,30,1,False);s=b[...,3]>0;l,n=nd.label(~s)
    for i in range(1,n+1):
        q=l==i;ys,xs=np.where(q)
        if len(ys)<30 and xs.min()>P+30 and xs.max()<P+64 and ys.min()>P+28 and ys.max()<P+60: put(b,dil(q)&((b[...,3]<255)|(lum(b)<60))|q,(41,32,32))
    return b
@rec('AN8E','AN8J','AN8P')
def top(k,a,t):
    s=a[...,3]>0;f=clos(s,4);f=nd.binary_fill_holes(f|s);b=a.copy();put(b,dil(f)&~s,(0,0,0));return b
@rec('AMWE')
def amw(k,a,t):
    c=a.copy();s=a[...,3]>0;o=outside(s);e=s&dil(o,1,E4);lb=(a[...,2]>150)&(a[...,0]<170)&(a[...,1]>110);put(c,e&lb,(33,33,189))
    for y in range(P+48,P+66):
        e=max(x for x in range(P+66,P+80) if c[y,x,3] and c[y,x,1]>=0x8C and c[y,x,2]>=0xE0)+1
        for i,q in enumerate([(0x5A,0x63,0xDE),(0x73,0x7B,0xCE),(0x73,0x7B,0xCE),(0x73,0x7B,0xCE),(0x21,0x21,0xBD)]): c[y,e+i]=[*q,255]
        c[y,e+5:P+84]=0
    for x in range(P+67,e+5): c[P+66,x]=[0x21,0x21,0xBD,255]
    fill_=(0x31,0x42,0xBD);ed=(0x21,0x21,0xBD)
    m=spans(a,{66:'65-75',67:'65-75',68:'66-75'});put(c,m&(c[...,3]==0)|m&(c[...,2]==0xBD)&(c[...,0]==0x21),fill_)
    s=c[...,3]>0;o=~s&dil(m,1,E4);put(c,o,ed);return c
@rec('BPPE','BPPP')
def ppr(k,a,t):
    b=peelc(a,lambda z:(lum(z)>215)&(sat(z)<30),3);b=drop(b,4)
    g=(181,181,181)
    for y in range(90,121): put(b,box(a,(1,y,1,y)),(206,206,206) if y<91 or y>118 else g)
    put(b,box(a,(2,91,2,118)),(255,255,255))
    if k=='BPPP':  # the grey line along the top of the P, which is as light as the background there
        m=box(a,(6,87,19,88));put(b,m,t[m])
    b=ring(b,(255,255,255),E8,ins=False);s=b[...,3]>0;o=outside(s,E4)
    ball=box(a,(30,76,132,120));put(b,~s&(~o|ball&nd.binary_closing(s,E8,12)),(255,255,255));return b
@rec('AY7E')
def ysc(k,a,t):
    r,g,b=t[...,0],t[...,1],t[...,2];yy,xx=np.mgrid[:a.shape[0],:a.shape[1]];yy-=P;xx-=P
    Z=(yy>=34)&(yy<=88);near=dil(a[...,3]>0,7)
    w=Z&near&(lum(t)>172)&(r>=g-2)&(g>=b-4)&(r-b>=6)&(r>215)
    w&=~box(a,(-8,50,7,80),(204,72,240,90));w=small(w,9);w|=(nb(w)>=6);w&=nb(w)>=2
    R2=np.array([[0,1,1,1,0],[1,1,1,1,1],[1,1,1,1,1],[1,1,1,1,1],[0,1,1,1,0]],bool)
    o=dil(w,1,R2)&~w;l,n=nd.label(~(w|o),E4);z=np.bincount(l.ravel());o|=(l>0)&(z[l]<=5)&~w
    c=a.copy();c[yy>=30]=0;c[(yy>=26)&(yy<34)]=0;top=a.copy();top[yy>=33]=0;top=drop(top,12);c=np.where((top[...,3]>0)[...,None],top,c)
    put(c,o,(206,115,24));put(c,w,t[w]);return c
@rec('BTMJ')
def mta(k,a,t):
    s=a[...,3]>0;yy=np.arange(a.shape[0])[:,None]*np.ones((1,a.shape[1]),int)-P;xx=np.arange(a.shape[1])[None]*np.ones((a.shape[0],1),int)-P
    c=a.copy();script=(yy>=24)&(xx>=80)&((yy>=37)|(yy>=(xx-108)*0+36)|(xx>=196)|((xx>=88)&(xx<=122)&(yy>=26))|((xx>=135)&(yy>=32)))
    body=s&(sat(a)>95)&(yy<38)&((a[...,2]<140)|(a[...,0]<90));body=small(body,14);B=clos(body,1)
    K=np.zeros((5,5),bool);K[1:4,1:4]=1;K[0,1:4]=K[4,1:4]=1;K[1:4,0]=K[1:4,4]=1
    k2=dil(B,1,K);k3=dil(k2,1,np.array([[0,0,0],[0,1,1],[0,1,1]],bool)[::-1,::-1])
    tm=(xx>=205)&(yy<8);kana=(yy>=37)&(xx<92)
    up=(yy<38)&~tm&~script;out=s&up&~k3;c[out]=0;gn=box(a,(20,18,34,34))&(c[...,1]>c[...,0]+25)&(c[...,1]>c[...,2]+5);put(c,gn,(156,156,165))
    gap=up&k2&(c[...,3]==0);put(c,gap,(148,148,156))
    # the script: its strokes, and one dark line round them
    st=s&script&~kana&(sat(a)<30)&(lum(a)>118);st=small(st,10);st|=(nb(st)>=6)&script&~kana
    zone=script&~kana&~k2;c[zone]=0;o=dil(st,1,E8)&~st&~kana;put(c,o&(zone|(c[...,3]==0)|~dil(B,1)),(49,49,57));put(c,st,a[...,:3][st]);return back(drop(c,6),a,tm&(yy<7))

# Riviera: white on black, so each grey along the lettering's edges is white, as see-through as it is dark (RIV-1)
@rec('BREE')
def riviera(k,a,t):
    c=a.copy();s=a[...,3]>0;l=lum(a);e=s&(l<240);c[e,:3]=255;c[e,3]=l[e];return c


RELEASES = {
    "U3IE": "U3IE U3IP",
    "U3IJ": "U3IJ",
    "U33J": "U33J",
    "ACBE": "ACBE",
    "ACBJ": "ACBJ",
    "A2CE": "A2CE",
    "A2CP": "A2CP",
    "A2CE-recolor": "A2CE",
    "AC8J": "AC8J",
    "BCNE": "BCNE BCNP",
    "ACFE": "ACFE",
    "ARJJ": "ARJJ",
    "AL4E": "AL4E",
    "ASTJ": "ASTJ",
    "AFXJ": "AFXJ",
    "2GBP": "2GBP",
    "AGWE": "AGWE AGWP",
    "A2GE": "A2GE A2GP",
    "ACAE": "ACAE",
    "BHTE": "BHTE",
    "BHTJ": "BHTJ",
    "BGZE": "BGZE BGZP BGZX BGZI BGZH BGZS",
    "BGZJ": "BGZJ",
    "A88J": "A88J",
    "BMGE": "BMGE BMGU BMGP BMGF BMGD BMGI BMGS",
    "BMGJ": "BMGJ",
    "BMVJ": "BMVJ",
    "BTMJ": "BTMJ",
    "BMEP": "BMEP",
    "A6BE": "A6BE A6BP",
    "BR5E": "BR5E",
    "BR6E": "BR6E",
    "BR5P": "BR5P",
    "BR6P": "BR6P",
    "A9ME": "A9ME A9MP",
    "AMWE": "AMWE AMWP",
    "BPPE": "BPPE",
    "BPPP": "BPPP",
    "BDTE": "BDTE",
    "A3VE": "A3VE A3VP",
    "AOWE": "AOWE",
    "AOWP": "AOWP",
    "AN8E": "AN8E",
    "AN8J": "AN8J",
    "AN8P": "AN8P",
    "AWAJ": "AWAJ",
    "RZWE": "RZWE",
    "BYGE": "BYGE BYGP",
    "AY8E": "AY8E",
    "AY8P": "AY8P",
    "AY8J": "AY8J",
    "AY7E": "AY7E AY7P",
    "BZMJ": "BZMJ",
    "BREE": "BREE BREJ",
}
FIX = "../gba-ds-tests"


def rgba(p):
    return np.array(Image.open(p).convert("RGBA")).astype(int)


def load(k):
    """the logo in its box, the title there, the picture it's cut from and where the box is on the screen"""
    n, fg, ti = (rgba(os.path.join(FIX, "logo-art", f"{k}.{w}.png")) for w in ("logo", "fg", "title"))
    H, W = n.shape[:2]
    m = n[..., 3] > 0
    _, y, x = min((np.abs(fg[y:y + H, x:x + W, :3] - n[..., :3])[m].sum(), y, x) for y in range(161 - H) for x in range(241 - W))
    t = np.pad(ti[..., :3], ((P + 10, P + 10), (P + 10, P + 10), (0, 0)), mode="edge")
    t = t[y + 10:y + 10 + H + 2 * P, x + 10:x + 10 + W + 2 * P]
    a = np.zeros((H + 2 * P, W + 2 * P, 4), int)
    a[P:P + H, P:P + W] = n
    return a, t, fg, y - P, x - P


def screen(k):
    """the finished logo of release k on the 240x160 screen, and which of its pixels aren't the ROM's own there"""
    a, t, fg, y, x = load(k)
    b = F[k](k, a, t)
    X = np.zeros((200, 300, 4), int)
    X[20 + y:20 + y + b.shape[0], 20 + x:20 + x + b.shape[1]] = b
    n = (X[..., 3] > 0).sum()
    X = X[20:180, 20:260]
    on = X[..., 3] > 0
    assert on.sum() == n, f"{k}: past the screen's edge"
    return X, on & ((X[..., :3] != fg[..., :3]).any(2) | (X[..., 3] < 255)), fg


def rows(v, per, f):
    return ["\t" + ", ".join(f(q) for q in v[i:i + per]) + "," for i in range(0, len(v), per)]


def main():
    global FIX
    if len(sys.argv) > 1:
        FIX = sys.argv[1]
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = ["/* Generated by tools/logo_art.py - do not edit. Included by profiles.c. */", ""]
    table, total = [], 0
    for k, codes in RELEASES.items():
        X, drawn, fg = screen(k)
        on = X[..., 3] > 0
        ys, xs = np.nonzero(on)
        x0, x1, y0, y1 = xs.min(), xs.max(), ys.min(), ys.max()
        runs, cur, n = [], False, 0
        for v in on[y0:y1 + 1, x0:x1 + 1].flatten():
            if bool(v) != cur:
                runs.append(n)
                cur, n = bool(v), 0
            n += 1
        runs.append(n)
        assert max(runs) < 65536
        py, px = np.nonzero(drawn)
        name = "art_" + k.replace("-", "_")
        crc = 2166136261
        for r, g, b in fg[on & ~drawn][:, :3]:
            crc = (crc ^ (int(r) << 16 | int(g) << 8 | int(b))) * 16777619 & 0xFFFFFFFF
        out += [f"static const uint16_t {name}_runs[] = {{", *rows(runs, 24, str), "};"]
        extra = "NULL, NULL, 0"
        if len(py):
            at = [int(b) * 240 + int(a) for b, a in zip(py, px)]
            rgb = [(255 - int(q[3])) << 24 | int(q[0]) << 16 | int(q[1]) << 8 | int(q[2]) for q in X[py, px]]
            out += [f"static const uint16_t {name}_at[] = {{", *rows(at, 20, str), "};",
                    f"static const uint32_t {name}_rgb[] = {{", *rows(rgb, 12, lambda v: f"0x{v:06X}"), "};"]
            extra = f"{name}_at, {name}_rgb, {len(at)}"
        out += [f"static const LogoMask {name} = {{ {x0}, {y0}, {x1 - x0 + 1}, {y1 - y0 + 1}, {name}_runs, {len(runs)}, {extra} }};", ""]
        table += [f'\t{{ "{c}", &{name}, 0x{crc:08x} }},' for c in codes.split()]
        total += len(py)
        print(k, on.sum(), "pixels,", len(py), "drawn")
    out += [f"#define LOGO_ART_REV {REV} /* (added to the logo's own rev) */", "static const struct {", "\tchar code[5];",
            "\tconst LogoMask* art;", "\tuint32_t crc;", "} logoArt[] = {", *table, "};", ""]
    open(os.path.join(root, "src", "logo_art.h"), "w").write("\n".join(out))
    print(len(RELEASES), "logos,", total, "pixels drawn")


if __name__ == "__main__":
    main()
