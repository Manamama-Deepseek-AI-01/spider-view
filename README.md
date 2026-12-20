# Silk

A 30-second macro film seen from the spider's position on an orb web. Both exports show the same uninterrupted take. Headphones bring out the small difference in arrival time between a distant drop hitting the silk and the wave reaching the spider.

| Output | Picture | Sound |
| --- | --- | --- |
| `Silk_4K.mp4` | 3840 × 2160, 60 fps, 1,800 frames | 48 kHz stereo AAC |
| `Silk_1080p.mp4` | 1920 × 1080, 60 fps, 1,800 frames | 48 kHz stereo AAC |

Both are H.264 High Profile, progressive, 16:9, BT.709 SDR with square pixels. The 1080p version comes directly from the high-precision 4K image sequence. Each version runs for exactly 30 seconds, including sound.

## What to watch for

- **0–7 seconds** — The front legs alternately catch and load the radial line. A nearby drop acts as a convex lens, inverting the garden beyond it.
- **7–13 seconds** — A falling bead lands just over seven seconds in. The silk dips under it. The wave spreads across the spiral, reaches the spider's feet and moves the viewpoint. The spider pauses, then climbs to the hub.
- **13–23 seconds** — A ruby-throated hummingbird flies in from the right, brakes a few inches away and turns its head. Individual pressure pulses move through the longer swells of the web.
- **23–30 seconds** — Focus settles on a bead suspended just beyond the hub. Look for the inverted bird inside it as it breaks free. The view lifts again as the bird comes closer.

The camera is a cinematic interpretation of the spider's perspective. The scale is in millimetres. The wing strokes and water motion use slow motion to make a fraction of a second of action visible. Low frequencies in the sound mix translate motion felt through the legs into something the viewer can hear.

## Building from source

All visuals and sound originate in this code. It constructs the garden, web, water, animals, optical effects and audio locally. There are no input pictures, 3D assets, recordings, generative models, network calls or external asset directories. The ZIP contains the code and these instructions. Rendered media and caches are generated on demand.

The tested setup is Linux with GNU Make, GCC 13.3 with OpenMP, the zlib runtime (`libz.so.1`), Python 3.12 and FFmpeg / FFprobe 6.1 with libx264 and AAC. The production scripts use only the Python standard library. All rendering runs on the CPU. Run the following commands from the project root.

### Quick checks

```sh
make
make check
python3 render.py --draft
```

`make check` writes a single 1280 × 720 picture at 17.6 seconds to `work/preview.png`. The draft is the whole film at 960 × 540 and 30 fps with the stereo mix, saved as `work/preview.mp4`. It uses lighter shading, geometry and motion sampling for a faster timing check.

### Full film

```sh
python3 render.py
make verify
```

`render.py` compiles the renderer and synthesizer, creates the sound and frames, and exports both movies. The two encodes are written to temporary names and checked before publication. `make verify` decodes the movies, checks every video timestamp and frame duration, and inspects audio length, channel separation, loudness and peak level.

Budget about 65 GB of free disk space for the image sequence, movies and caches. A full CPU render takes hours. The driver defaults to at most four workers. The production command on a 24-thread machine with 32 GB of memory was equivalent to the following.

```sh
python3 render.py --jobs 8 --threads 3
```

Each worker renders different complete frames with its own OpenMP team. Reduce `--jobs` first if memory is tight. For instance, `--jobs 1 --threads 4` runs one worker with four threads. An interrupted render can resume by repeating the same command. Job counts may change between runs. Keep one driver active per image sequence.

### Separate stages

```sh
python3 render.py sound
python3 render.py frames --start 0 --stop 120
python3 render.py frames
python3 render.py path
python3 render.py encode --version 4k
python3 render.py encode --version 1080p
```

Frame numbers start at zero and `--stop` is exclusive. `path` prints the image directory. Its name includes a hash of the picture settings, renderer and headers. The worker writes each PNG under a temporary name and renames it after a successful close. The driver checks the size, depth and end marker before skipping an existing frame. Edits to `src/sound.c` alone leave the image cache valid.

`work/daylight.f32` is a procedurally built forest light field. The renderer regenerates it on a fresh build or when its forest or optics code is newer. `work/Silk.wav` is the uncompressed 24-bit stereo mix with 1,440,000 sample frames. To audition the seven component tracks, run `./sound work/Silk.wav --stems` after building. This also writes the mix.

### A single frame

This command renders the moment the loose bead passes in front of the bird. It uses the same 4K settings as the film.

```sh
./film -w 3840 -fps 60 -q 3 -s 1 -j 4 -n 31 -m 9 \
  -shutter .305 -wing .92 -d 12 -a 1509 -o work/bead.png
```

Use `-t 25.15` in place of `-a 1509` for a time in seconds. Use `-a 1500 -b 1510 -o work/shot-%04d.png` for an inclusive range in the C executable. Width must be a multiple of 16. `-v` prints timings by stage.

## How the image is built

The film uses a purpose-built C renderer. Each frame samples a moving viewpoint at 31 jittered positions during the exposure. Each of those samples evaluates nine wing positions when the bird is present, for 279 wing positions per frame. The short body exposure preserves the shape of the silk while the longer wing exposure resolves the sweep of the feathers. Samples accumulate in linear light before the lens and colour response. The intermediate PNGs carry 12 bits per channel in a 16-bit RGB container.

| Source under `src/` | Role |
| --- | --- |
| `film.c`, `base.h`, `surface.h` | Scene assembly, vector maths, depth testing, triangles, tapered fibres, image output |
| `story.h`, `steps.h`, `spider.h` | Camera, leg articulation, contacts, foot pressure and wave propagation |
| `web.h`, `nearfield.h`, `water.h` | Connected silk, sag, spray, nearby ray intersections, refraction and reflection |
| `forest.h`, `understory.h`, `air.h` | Daylight, foliage, blossoms, drifting pollen and shafts of sunlight |
| `flight.h`, `bird.h`, `anatomy.h`, `portrait.h` | Flight path, body surface, head, bill, eyes and feet |
| `feathers.h`, `flightfeathers.h`, `contact.h`, `motion.h` | Plumage, iridescence, flexible wings, local shadows and shutter integration |
| `aperture.h`, `optics.h` | Defocus, colour, glare, lens aberration and fine grain |
| `sound.c` | Synthesis, stereo placement, reflections and mastering, driven by the same contact and flight functions |

## Optional diagnostics

`make probes` builds three small programs from `review/`. Run `./work/framing`, `./work/path` or `./work/exposure` for CSV data on subject framing, the trajectory of the large bead, or movement of silk during a shutter interval. `python3 review/bench.py 2,3,2,9,1047` measures two workers using three threads apiece, two exposure samples and nine wing positions starting at frame 1047.

The two optional visual review scripts use Python's Pillow library. The film and its verification do not need Pillow.

```sh
python3 review/quality.py Silk_4K.mp4 --prefix work/quality
python3 review/sheet.py work/sheet.jpg 3 416 'work/master-*/0[0-8]00.png'
```

The first measures luminance and frame-to-frame change in a decoded movie and writes a CSV. The second lays out selected image files for visual inspection.
