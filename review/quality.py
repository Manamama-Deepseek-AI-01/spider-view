"""Decode a movie and measure exposure and changes in each frame."""
from PIL import Image, ImageChops, ImageStat
from pathlib import Path
from statistics import mean
from subprocess import check_output, Popen, PIPE
import json, csv, argparse
parser=argparse.ArgumentParser()
parser.add_argument('file')
parser.add_argument('--sample',type=int,default=0)
parser.add_argument('--prefix',default='work/quality')
args=parser.parse_args()
prefix=Path(args.prefix)
prefix.parent.mkdir(parents=True,exist_ok=True)
props=json.loads(check_output(['ffprobe','-v','error','-show_format','-show_streams','-of','json',args.file]))
meta=props['streams'][0]
print('video',meta['codec_name'],meta['width'],meta['height'],meta['duration'],meta['nb_frames'],meta['r_frame_rate'])
num,den=map(int,meta['r_frame_rate'].split('/'))
fps=num/den
for t in props['streams'][1:]: print(t['codec_type'],t['codec_name'],t.get('channels'),t.get('sample_rate'),t['duration'])
w=384;h=216
movie=Popen(['ffmpeg','-nostdin','-v','error','-i',args.file,'-an','-vf',f'scale={w}:{h}:flags=area,format=gray','-f','rawvideo','-pix_fmt','gray','-'],stdout=PIPE)
rows=[];previous=None;lastLow=None
while data:=movie.stdout.read(w*h):
    im=Image.frombytes('L',(w,h),data)
    low=im.resize((w//8,h//8),Image.Resampling.BOX)
    stats=ImageStat.Stat(im)
    if previous is None:previous=im;lastLow=low
    diff=ImageChops.difference(im,previous)
    diffstat=ImageStat.Stat(diff)
    slow=ImageStat.Stat(ImageChops.difference(low,lastLow))
    rows.append((len(rows),len(rows)/fps,stats.mean[0],stats.stddev[0],diffstat.mean[0],diffstat.rms[0],slow.rms[0],diffstat.extrema[0][1]))
    previous=im;lastLow=low
if movie.wait()!=0:raise ValueError('decode failed')
if len(rows)!=int(meta['nb_frames']):raise ValueError('truncated')
print('frames',len(rows))
with open(str(prefix)+'.csv','w') as f:
    writer=csv.writer(f)
    writer.writerow(('frame','time','luma','stdev','absdiff','rmsdiff','coarse','peakdiff'))
    writer.writerows(rows)
for start in range(30):
    segment=[i for i in rows if start<=i[1]<start+1]
    if not segment:continue
    print(f'{start:02d}s mean {mean(i[2] for i in segment):.2f} contrast {mean(i[3] for i in segment):.2f} avg and peak rms {mean(i[5] for i in segment):.2f} {max(i[5] for i in segment):.2f}, coarse max {max(i[6] for i in segment):.2f}')
print('max frame changes',[(round(i[1],3),round(i[5],2)) for i in sorted(rows,key=lambda i:-i[5])[:10]])
print('repeats',sum(i[4]<.05 for i in rows[1:]))
if args.sample:
    from subprocess import run
    run(['ffmpeg','-v','error','-y','-i',args.file,'-vf',f'fps={args.sample},scale=768:432:flags=lanczos','-q:v','2',str(prefix)+'%04d.jpg'],check=True)
