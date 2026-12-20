CC = gcc
CFLAGS = -std=gnu11 -O3 -march=native -ffast-math -fno-math-errno -fno-strict-aliasing -fopenmp -Wall -Wno-unused-function -Wno-misleading-indentation -g
LIBS = -lm -l:libz.so.1
HEADERS = $(wildcard src/*.h)

.PHONY: all check preview final verify probes
all: film sound

work:
	mkdir -p work

film: src/film.c $(HEADERS) | work
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

sound: src/sound.c src/base.h src/steps.h src/story.h src/flight.h | work
	$(CC) $(CFLAGS) -Wno-unused-variable $< -o $@ $(LIBS)

check: film
	./film -w 1280 -s 2 -q 2 -t 17.6 -fps 60 -m 64 -wing .92 -o work/preview.png

preview:
	python3 render.py --draft

final:
	python3 render.py

verify:
	python3 review/verify.py --width 3840 Silk_4K.mp4
	python3 review/verify.py --width 1920 Silk_1080p.mp4

probes: work/exposure work/framing work/path

work/%: review/%.c src/film.c $(HEADERS) | work
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)
