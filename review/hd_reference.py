"""Compare an HD encode with all 1,800 of its source images, after colour conversion."""
import argparse
import os
from pathlib import Path
import re
from statistics import fmean
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import finish_1080p as hd


def scores(path, key, count):
    pairs = [re.search(r'\bn:(\d+).*?\b' + key + r':([.0-9]+)', line)
             for line in path.read_text().splitlines()]
    if len(pairs) != count or any(not p or int(p[1]) != k+1 for k,p in enumerate(pairs)):
        raise ValueError('Incorrect frame count or indices in ' + str(path))
    return [float(p[2]) for p in pairs]


def compare(output):
    original, native, cut, start = hd.layout()
    inputs, frames = hd.pictures(original, native, cut, start)
    movie = 2 if cut else 1
    ssim = Path('work/hd-reference-ssim.txt')
    psnr = Path('work/hd-reference-psnr.txt')
    graph = (hd.yuv(frames) + ';[out]settb=1/60,setpts=N,split=2[r1][r2];'
             f'[{movie}:v]settb=1/60,setpts=N,split=2[m1][m2];'
             f'[m1][r1]ssim=stats_file={ssim}:shortest=1[s];'
             f'[m2][r2]psnr=stats_file={psnr}:shortest=1[p]')
    hd.film.run('ffmpeg','-loglevel','error','-xerror','-nostdin','-stats','-stats_period',10,
                '-filter_complex_threads',4,*inputs,'-threads',4,'-i',output,
                '-filter_complex',graph,'-map','[s]','-map','[p]','-an','-f','null','-')
    for label, path, key in [('SSIM',ssim,'All'), ('PSNR (dB)',psnr,'psnr_avg')]:
        values = scores(path, key, hd.COUNT)
        print(f'{label} for {len(values)} frames, mean {fmean(values):.5f}, minimum '
              f'{min(values):.5f} at frame {values.index(min(values))}')
        if cut:
            print(f'Mean across the overlap {fmean(values[start:cut]):.5f}')


if __name__ == '__main__':
    os.chdir(hd.film.ROOT)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('movie', nargs='?', default='Silk_1080p.mp4')
    compare(parser.parse_args().movie)
