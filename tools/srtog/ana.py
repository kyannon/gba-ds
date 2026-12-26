import glob, re, collections
tot=collections.Counter(); flags=collections.defaultdict(list)
for f in sorted(glob.glob('runs/*/app_seg_*/dbg.txt')):
    seg=f.split('/')[2]
    for l in open(f):
        m=re.search(r'^(\d+): srtog: scene (\d) disp (\w+) phase (\d) at (\w+) show (\d) battle (\d) turn (\d) own (\d) def (\d) mis (\d) last (\d)(?: known \d+)? why (.*)$', l.strip())
        if not m: continue
        fr,sc,disp,ph,at,show,bat,turn,own,de,mis,last,why=m.groups()
        tot[why]+=1
        if why=='unit attacked not known': flags['unknown attacked'].append((seg,fr))
        if bat=='1' and last=='0' and why not in ('conversation','outside a battle') and show!='0': flags['logo in battle'].append((seg,fr,why))
        if why=='minimap' and mis=='0': flags['minimap no mission'].append((seg,fr))
        if 'story' in seg and show in ('3','4','5'): flags['picture in story segment'].append((seg,fr,why))
print(tot.most_common())
for k,v in flags.items(): print(k, len(v), v[:12])
