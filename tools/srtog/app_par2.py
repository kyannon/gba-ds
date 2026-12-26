import json, glob, os, sys
from app import play
k,K=int(sys.argv[1]),int(sys.argv[2])
jobs=[]
for rj in sorted(glob.glob(os.environ.get('RUNS','runs')+'/*/run.json')):
    r=json.load(open(rj)); d=os.path.dirname(rj)
    for seg in r['segs']:
        if 'keys' in seg: jobs.append((d,seg))
for i,(d,seg) in enumerate(jobs):
    if i%K!=k: continue
    out=os.path.join(d,'app_'+seg['name'])
    if os.path.exists(out+'/dbg.txt'): continue
    play(seg, out, 300 if seg['name'].endswith('story') else 60)
    print(out, flush=True)
