"""Audit a 30-second MP4 using the standard library, FFmpeg and FFprobe."""
import argparse
from array import array
from fractions import Fraction
import json
import math
import re
import subprocess
import sys


def probe(path, args):
    return json.loads(subprocess.check_output(['ffprobe', '-v', 'error', *args, '-of', 'json', path]))


def require(test, problem):
    if not test:
        raise ValueError(problem)


def check(path, fps, width=None):
    data = probe(path, ['-show_format', '-show_streams'])
    meta = data['format']
    require(len(data['streams']) == 2, 'Expected one video track and one audio track')
    video, audio = data['streams']
    for part in (meta, video, audio):
        require(float(part['duration'])==30, 'Duration mismatch')
        require(float(part['start_time'])==0, 'Unexpected offset')
    if width is not None:
        require(video['width']==width, 'Unexpected width')
    require(video['width']*9==video['height']*16, 'Expected a 16 by 9 raster')
    require(video.get('sample_aspect_ratio','1:1')=='1:1', 'Expected square pixels')
    require(video.get('display_aspect_ratio','16:9')=='16:9', 'Unexpected display ratio')
    require(video['pix_fmt']=='yuv420p' and video['codec_name']=='h264', 'Unexpected video format')
    require(video['color_range']=='tv' and video['color_space']=='bt709', 'Incorrect video range or matrix')
    require(video['color_transfer']==video['color_primaries']=='bt709', 'Incorrect colour tags')
    require(Fraction(video['avg_frame_rate'])==Fraction(video['r_frame_rate'])==fps, 'Frame rate mismatch')
    require(int(video['nb_frames'])==30*fps, 'Frame count mismatch')
    require(audio['codec_name']=='aac' and int(audio['sample_rate'])==48000 and audio['channels']==2,
            'Unexpected audio format')
    packets = probe(path, ['-show_packets', '-select_streams', 'v:0',
                           '-show_entries', 'packet=pts,dts,duration,flags'])['packets']
    tick = Fraction(video['time_base'])
    pts = sorted(p['pts'] for p in packets)
    require(len(pts)==30*fps, 'Missing video packets')
    require(all(p*tick==Fraction(i,fps) for i,p in enumerate(pts)), 'Presentation timestamp error')
    require(all(p['duration']*tick==Fraction(1,fps) for p in packets), 'Frame duration mismatch')
    require(all(a['dts'] < b['dts'] for a,b in zip(packets, packets[1:])), 'Decode timestamps out of order')
    keyframes = sum('K' in packet['flags'] for packet in packets)
    print(f"{path}   {video['width']} x {video['height']}   {len(pts)} frames at {fps} fps   "
          f"{meta['duration']} s   {keyframes} keyframes")
    print(f"{video['codec_name']} {video['profile']}  {video['color_space']}  "
          f"{float(video['bit_rate'])*1e-6:.2f} Mb/s   {int(meta['size'])/1e6:.2f} MB")
    # Decode all pictures. Fail on any damaged slice.
    subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-xerror', '-i', path, '-an', '-f', 'null', '-'],
                   check=True)
    raw = subprocess.check_output(['ffmpeg', '-v', 'error', '-nostdin', '-xerror', '-i', path,
                                   '-vn', '-t', '30', '-ar', '48000', '-f', 'f32le', '-'])
    pcm = array('f', raw)
    if sys.byteorder != 'little':
        pcm.byteswap()
    frames = 30*48000
    require(len(pcm)==2*frames, 'Incomplete stereo samples')
    left, right = pcm[0::2], pcm[1::2]
    pl, pr = (sum(x*x for x in ch)/frames for ch in (left, right))
    peak = max(max(pcm), -min(pcm))
    corr = sum(x*y for x,y in zip(left, right))/frames/math.sqrt(pl*pr)
    require(peak < 1 and math.isfinite(corr), 'Check peak levels')
    require(0 < corr < .999, 'Check stereo routing, polarity or duplicated channels')
    require(abs(sum(left)/frames)<.001 and abs(sum(right)/frames)<.001, 'DC offset is too large')
    print(f"48 kHz stereo   {frames} audible frames   peak {20*math.log10(peak):.2f} dBFS   "
          f"L/R correlation {corr:.3f}   L/R difference {10*math.log10(pl/pr):.2f} dB")
    loud = subprocess.run(['ffmpeg', '-nostdin', '-nostats', '-hide_banner', '-i', path,
                           '-vn', '-filter:a', 'ebur128=peak=true', '-f', 'null', '-'],
                          stderr=subprocess.PIPE, text=True, check=True).stderr.split('Summary:')[-1]
    meter = {}
    for key in ('I', 'LRA', 'Peak'):
        meter[key] = float(re.search(r'\b'+key+r':\s+([-+0-9.]+)', loud)[1])
    print(f"Integrated {meter['I']:.1f} LUFS   range {meter['LRA']:.1f} LU   "
          f"true peak {meter['Peak']:.1f} dBTP")
    require(meter['Peak']<0, 'True peak clips')
    print('PASS')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('movies',nargs='+')
    parser.add_argument('--fps',type=int,default=60)
    parser.add_argument('--width',type=int)
    args=parser.parse_args()
    for movie in args.movies:
        check(movie, args.fps, args.width)
