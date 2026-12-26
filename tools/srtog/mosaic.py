import glob, os, sys
from PIL import Image, ImageDraw
def mosaic(dirs, out, every=2, w=64, h=96, cols=24):
    rows=[]
    for d in dirs:
        fs=sorted(glob.glob(f'{d}/s*.png'))[::every]
        rows.append((d,fs))
    H=sum(((len(fs)+cols-1)//cols)*(h+4)+14 for _,fs in rows)
    c=Image.new('RGB',(cols*(w+2),H),(30,30,30)); dr=ImageDraw.Draw(c); y=0
    for d,fs in rows:
        dr.text((2,y),d,fill=(0,255,255)); y+=14
        for i,f in enumerate(fs):
            im=Image.open(f).resize((w,h)); c.paste(im,((i%cols)*(w+2),y+(i//cols)*(h+4)))
        y+=((len(fs)+cols-1)//cols)*(h+4)
    c.save(out)
if __name__=='__main__':
    mosaic(sys.argv[3:], sys.argv[1], int(sys.argv[2]))
