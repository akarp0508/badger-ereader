# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

E-reader built around a Pimoroni Badger 2040 (RP2040, e-ink). Early stage, with no README, tests or lint config. Four independent parts:

- `firmware/`: C++ Pico SDK + Pimoroni libs project (`main.cpp` is currently a hello-world that draws text, waits for the e-ink refresh, then cuts power via GPIO 10).
- `converter/`: Python scripts that turn books into text for the device.
- `fonts/TTF2BMH/`: a vendored third-party repo (own `.git`) that generates bitmap fonts as C headers from TTFs.
- `model/`: FreeCAD enclosure (`case.FCStd`; `.FCBak` backups and exported `model/stls/` are git-ignored).

## Firmware

- `CMakeLists.txt` hardcodes `PIMORONI_PICO_PATH` to `/home/akarp0508/pimoroni-pico`, so that checkout must exist. The Pico SDK is located through `pico_sdk_import.cmake` (needs `PICO_SDK_PATH`).
- Build: `cd firmware && mkdir -p build && cd build && cmake .. && make main`. This produces `main.uf2`. `cmake-build-debug/` is CLion's output dir (the project also has `.idea/`).
- Flashing: hold BOOTSEL and copy the `.uf2` to the board. Ask the user before flashing.
- Power model: the firmware cuts its own power regulator after drawing, so the board stays off until a button press. Anything that must keep running has to avoid that.

## Converter

`converter/convert.py` is the single converter: `python convert.py book.epub|pdf|txt [-o out] [-f ascii|latin2]`, one paragraph per output line. Run with `converter/.venv` (`pip install -r requirements.txt`; pure-Python deps only, since binary wheels such as PyMuPDF don't load on NixOS). `ascii` transliterates Polish letters; `latin2` writes ISO-8859-2 bytes that keep them and match the font grid (`Ą`=161, `ą`=177). PDFs get dehyphenation, reflow and header/footer/page-number removal. Books and generated data live in `converter/books/` (git-ignored; copyrighted material must never be committed).

## Fonts

`fonts/TTF2BMH/src/ttf2bmh.py` (and `RUN.ipynb`) converts TTFs to bitmap C headers. See its own `README.md`. It is a separate git repo, shown as untracked in the parent repo.

## Git

`converter/books/`, `model/stls/`, build dirs, `.venv` and `.FCBak` are git-ignored. `fonts/TTF2BMH` is a nested clone (GPL-3.0) not yet tracked by the parent repo.
