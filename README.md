# badger-ereader

A minimal e-book reader for the [Pimoroni Badger 2040](https://shop.pimoroni.com/products/badger-2040)
(RP2040, 296×128 e-ink), with a 3D-printable case.

The board switches its own power off after every page, so it draws nothing
while you read: a single LiPo charge lasts a very long time.

- Reads EPUB, PDF and plain text, converted on a PC and stored in the board's flash
- Polish letters (and the rest of ISO-8859-2), with a pixel font made for small screens
- Remembers the page across power-offs
- Status bar with reading progress and battery level
- Lock screen against accidental page turns in a pocket
- No words in the UI, so it is language-independent

## Buttons

| Button | Action |
|---|---|
| A or B | next page |
| C | previous page |
| DOWN | lock |
| DOWN, then UP within a second | unlock (the lock screen shows the order) |

## Repository

| Folder | Contents |
|---|---|
| `firmware/` | C++ firmware (Pico SDK) |
| `converter/` | `convert.py`: turns a book into text for the reader and loads it onto the board |
| `fonts/` | `gen_font.py`: turns TTF/BDF fonts into C headers for the firmware |
| `model/` | FreeCAD model of the case |

## Building the firmware

Needs the [Pico SDK](https://github.com/raspberrypi/pico-sdk) (with `PICO_SDK_PATH` set),
the ARM GCC toolchain, CMake, Ninja and [picotool](https://github.com/raspberrypi/picotool).

```sh
cd firmware
cmake -S . -B build -G Ninja
ninja -C build main
```

Flash it: hold BOOTSEL while plugging the board in, then

```sh
picotool load -x build/main.uf2
```

## Loading a book

```sh
cd converter
python -m venv .venv && .venv/bin/pip install -r requirements.txt
# hold BOOTSEL while plugging the board in, then:
.venv/bin/python convert.py book.epub --load
```

`convert.py` cleans the text up (PDFs get dehyphenation, reflowed paragraphs and
no page numbers or running headers), writes it into the board's flash and
restarts it on page 1. Without `--load` it only writes the converted file.
`-f ascii` replaces Polish letters with plain ones.

## How it works

On every button press the board powers up, reads the saved page from flash,
draws the next page with its own word wrapping, refreshes the e-ink and cuts
its power again. The book (up to ~1.75 MB of text) sits in flash after the
program; the position, a table of page starts and the lock state sit in the
last flash sectors, written so as to wear the flash as little as possible.
`firmware/flash_layout.h` has the map.

## Licences

The project is MIT licensed (see `LICENSE`). Bundled third-party parts keep
their own licences:

- `firmware/vendor/pimoroni/`: Pimoroni's UC8151 e-ink driver, MIT
- `fonts/src/TerminusTTF.ttf`: Terminus font, SIL Open Font License 1.1
- `fonts/src/spleen-5x8.bdf`: Spleen font, BSD 2-Clause

Books are not included; only load books you have the right to use.
