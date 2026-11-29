# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

E-reader built around a Pimoroni Badger 2040 (RP2040, 296x128 e-ink). Early stage, with no README, tests or lint config. Four independent parts:

- `firmware/`: minimal C++ Pico SDK firmware, being rebuilt from scratch in small reviewed pieces (the user's previous firmware lives outside this repo).
- `converter/`: Python script that turns books into Latin-2 text for the device.
- `fonts/`: generator that turns a TTF into a bitmap C header for the firmware.
- `model/`: FreeCAD enclosure (`case.FCStd`; `.FCBak` backups and exported `model/stls/` are git-ignored).

## Firmware

- Keep it simple and minimal: no Pimoroni `badger2040` library. Only Pimoroni's UC8151 display driver is vendored unmodified in `vendor/pimoroni/` (MIT); everything else is our own.
- Build: `cd firmware && cmake -S . -B build -G Ninja && ninja -C build main` produces `build/main.uf2`. Needs `PICO_SDK_PATH` and the ARM toolchain (installed globally on nixDesktop). Board is `pimoroni_badger2040`.
- Flash: BOOTSEL, then `picotool load -x build/main.uf2`. Ask the user before flashing.
- Power model: GPIO 10 (`ENABLE_3V3`) must be driven high at boot to keep the regulator on; driving it low after the e-ink refresh cuts power until a button press. This is essential for battery life and must stay.
- Framebuffer: 1 bit per pixel, 1 = black. Give the driver a zeroed buffer (`new` leaves garbage on screen).
- Text: `font.h` draws glyphs from a generated font header. Text is ISO-8859-2 single bytes (UTF-8 is deliberately not supported: memory constrained). Glyphs carry their own baseline offsets, so Polish accents and ogoneks may extend outside the line box.

## Converter

`converter/convert.py` is the single converter: `python convert.py book.epub|pdf|txt [-o out] [-f ascii|latin2]`, one paragraph per output line. Run with `converter/.venv` (`pip install -r requirements.txt`; pure-Python deps only, since binary wheels such as PyMuPDF don't load on NixOS). `ascii` transliterates Polish letters; `latin2` writes ISO-8859-2 bytes that keep them. PDFs get dehyphenation, reflow and header/footer/page-number removal. Books and generated data live in `converter/books/` (git-ignored; copyrighted material must never be committed).

## Fonts

`fonts/gen_font.py font.ttf SIZE NAME -o ../firmware/fonts/NAME.h` renders Latin-2 glyphs to 1 bit; `--preview "text"` prints them in the terminal; `--spacing N` makes a monospaced font proportional. Needs Pillow, whose pip wheel doesn't load on NixOS: run it in `nix-shell -p 'python3.withPackages(p:[p.pillow])'`. Smoothly scaled outline fonts look poor at this resolution; use fonts designed as bitmaps. The current font is Terminus 16 px with `--spacing 1` (OFL, licence in `fonts/src/`). Generated headers are committed so the firmware builds without Python. `fonts/TTF2BMH/` is an old untracked third-party clone (GPL-3.0) that is no longer used.

## Git

`converter/books/`, `model/stls/`, build dirs, `.venv` and `.FCBak` are git-ignored.
