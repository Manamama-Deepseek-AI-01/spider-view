"""Review a selection of frames as a time-ordered contact sheet."""
from PIL import Image, ImageDraw
import sys, glob, os, math
if len(sys.argv)<5:
    print("sheet.py OUTPUT COLUMNS WIDTH FRAMES_GLOB ...")
    raise SystemExit(2)
out,n,w=sys.argv[1:4]
frames=[p for pattern in sys.argv[4:] for p in sorted(glob.glob(pattern))]
n=int(n)
w=int(w)
h=round(w*9/16)
a=Image.new('RGB', (w*n, (h+14)*math.ceil(len(frames)/n)))
draw=ImageDraw.Draw(a)
for i,f in enumerate(frames):
    image=Image.open(f).convert('RGB')
    x,y=i%n*w,i//n*(h+14)
    a.paste(image.resize((w,h),Image.Resampling.LANCZOS),(x,y))
    draw.text((x+6,y+h),os.path.basename(f),fill=(218,222,213))
a.save(out)
