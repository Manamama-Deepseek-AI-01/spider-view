# Silk · Spider View

**30.000 seconds · 1920 × 1080 · 16:9 · 60 fps · stereo**

The camera follows a spider across a wet orb web. A drop strikes the silk and the pulse arrives at its feet a moment later. A hummingbird rushes in from the right. As its wings shake the web, look for the little upside-down bird inside a bead of water near the hub.

This is a continuous, cinematic view from the spider's position. Slow motion makes the wing strokes and the water's response visible. The low notes represent vibrations transmitted through the feet. All geometry, lighting, motion and stereo sound are generated locally by the C code. The project uses no photographic, audio or video inputs and no generative media models.

## Render the HD edition

From the project root on Linux, run the following command.

```sh
python3 finish_1080p.py
```

It builds the CPU renderer, makes the audio if needed and writes **Silk_1080p.mp4**. The output uses H.264 High Profile, square pixels, progressive BT.709 SDR video and 48 kHz AAC stereo audio. The script checks all 1,800 video timestamps, decodes the complete movie, and verifies both track durations before publishing the file. If the final movie already exists, pass `--output another-name.mp4` to make a separate export.

The tested tools are GNU Make, GCC 13.3 with OpenMP, zlib (`libz.so.1`), Python 3.12 and FFmpeg / FFprobe 6.1 with libx264 and AAC. The production code needs only the Python standard library. Allow about 18 GB free for a fresh HD build. Use `--jobs 1 --threads 4` to reduce concurrent memory use, or `--jobs 8 --threads 3` on the 24-thread production setup. Repeat the command after an interruption to resume.

## Reuse of completed work

The HD driver renders new frames only at 1920 × 1080. In the original workspace, 1,176 frames from the previous higher-resolution run were available. The driver downsamples them with Lanczos filtering. It evaluates frames 1146 through 1799 in HD with 19 exposure samples and nine wing poses per sample, keeping the original shutter timing. Both sources contain frames 1146–1175. The weights of the two renders change smoothly at matching timestamps in that interval, in 16-bit RGB before video compression. This preserves motion and adds no time.

The archive contains source code only. With an empty cache the driver renders all 1,800 frames directly in HD. There can be very small differences in grain and fine detail from the original downsampled frames. The camera, animation, audio and duration are identical. The original renderer and production notes are included for reference. Use **finish_1080p.py** for the HD edition.

## Separate stages and checks

```sh
python3 finish_1080p.py frames
python3 finish_1080p.py path
python3 finish_1080p.py encode
python3 review/verify.py --width 1920 Silk_1080p.mp4
python3 review/hd_reference.py Silk_1080p.mp4
```

The `path` command prints the native HD frame directory. The final comparison uses the retained source frames to measure each compressed frame against the corresponding uncompressed image. The optional `review/quality.py` and `review/sheet.py` diagnostics use Pillow.

To inspect a single frame at the HD settings, use the following commands.

```sh
make film
./film -w 1920 -fps 60 -q 3 -s 1 -j 4 -n 19 -m 9 -shutter .305 -wing .92 -d 12 -a 1509 -o work/HD-bead.png
```
