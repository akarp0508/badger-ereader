"""Convert EPUB, PDF or plain text into a clean text file for the Badger.

Usage: convert.py book.epub|book.pdf|book.txt [-o out] [--format latin2|ascii] [--load]

Output is one paragraph per line. latin2 (default) is ISO-8859-2 bytes that
keep Polish letters (A-ogonek=161, a-ogonek=177); ascii transliterates them.

--load also writes the book to the board: hold BOOTSEL while plugging it in
first. Needs picotool.
"""
import argparse
import re
import struct
import subprocess
import sys
import tempfile
import unicodedata
import zlib
from collections import Counter
from pathlib import Path

PUNCT = str.maketrans({
    '—': ' - ', '–': '-', '−': '-', '‐': '-', '‑': '-',
    '‘': "'", '’': "'", '‚': ',', '‛': "'",
    '“': '"', '”': '"', '„': '"', '«': '"', '»': '"',
    '…': '...', '•': '*', ' ': ' ', ' ': ' ', ' ': ' ',
    '­': None, '​': None, '﻿': None,
})
# Not decomposed by NFKD
EXTRA = str.maketrans({'ł': 'l', 'Ł': 'L', 'ø': 'o', 'Ø': 'O', 'đ': 'd', 'Đ': 'D',
                       'ß': 'ss', 'æ': 'ae', 'Æ': 'AE', 'œ': 'oe', 'Œ': 'OE'})
LATIN2_KEEP = 'ĄąĆćĘęŁłŃńÓóŚśŹźŻż'


def normalize(text, fmt):
    text = unicodedata.normalize('NFKC', text).translate(PUNCT)
    out = []
    for ch in text:
        if ch < '\x80' or (fmt == 'latin2' and ch in LATIN2_KEEP):
            out.append(ch)
            continue
        if fmt == 'latin2':
            try:
                ch.encode('iso-8859-2')
                out.append(ch)
                continue
            except UnicodeEncodeError:
                pass
        base = ch.translate(EXTRA)
        base = unicodedata.normalize('NFKD', base)
        out.append(''.join(c for c in base if c < '\x80'))
    return ''.join(out)


# ---------------------------------------------------------------- extraction

def epub_paragraphs(path):
    import ebooklib
    from bs4 import BeautifulSoup
    from ebooklib import epub

    book = epub.read_epub(str(path), options={'ignore_ncx': True})
    items = []
    for ref, _ in book.spine:
        item = book.get_item_with_id(ref)
        if item is not None and item.get_type() == ebooklib.ITEM_DOCUMENT:
            items.append(item)
    if not items:  # no usable spine: take documents in archive order
        items = list(book.get_items_of_type(ebooklib.ITEM_DOCUMENT))

    for item in items:
        soup = BeautifulSoup(item.get_content(), 'html.parser')
        for tag in soup(['script', 'style', 'nav']):
            tag.decompose()
        blocks = soup.find_all(['p', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6', 'li', 'blockquote', 'pre'])
        # keep only innermost blocks so nested ones are not emitted twice
        for b in blocks:
            if b.find(['p', 'li', 'blockquote', 'pre']):
                continue
            yield b.get_text(' ')
        if not blocks:
            yield from soup.get_text('\n').splitlines()


def pdf_paragraphs(path):
    from pdfminer.high_level import extract_pages
    from pdfminer.layout import LAParams, LTTextContainer

    pages = []
    for page in extract_pages(str(path), laparams=LAParams(line_margin=0.3, boxes_flow=0.5)):
        lines = []
        for el in page:
            if isinstance(el, LTTextContainer):
                lines.extend(l.rstrip() for l in el.get_text().split('\n'))
                lines.append('')  # block boundary
        pages.append(lines)

    # running headers/footers: short lines that repeat on many pages
    seen = Counter()
    for lines in pages:
        for l in {re.sub(r'\d+', '#', s.strip()) for s in lines if s.strip()}:
            seen[l] += 1
    threshold = max(4, len(pages) // 4)
    noise = {l for l, n in seen.items() if n >= threshold and len(l) < 80}

    para = ''
    for lines in pages:
        for line in lines:
            s = line.strip()
            if s and (re.fullmatch(r'[-–\s]*\d{1,4}[-–\s]*', s)
                      or re.sub(r'\d+', '#', s) in noise):
                continue
            if not s:
                if para:
                    yield para
                para = ''
            elif para.endswith('-') and re.search(r'[^\W\d_]-$', para) and s[:1].islower():
                para = para[:-1] + s  # dehyphenate across a line break
            else:
                para = f'{para} {s}' if para else s
    if para:
        yield para


def text_paragraphs(path):
    yield from Path(path).read_text(encoding='utf-8', errors='replace').splitlines()


READERS = {'.epub': epub_paragraphs, '.pdf': pdf_paragraphs,
           '.txt': text_paragraphs, '.md': text_paragraphs}


def convert(src, dst, fmt='latin2'):
    """Convert src, write it to dst and return the bytes written."""
    src, dst = Path(src), Path(dst)
    reader = READERS.get(src.suffix.lower())
    if reader is None:
        sys.exit(f"Unsupported input '{src.suffix}' (use {', '.join(READERS)})")
    out = []
    for para in reader(src):
        para = re.sub(r'\s+', ' ', normalize(para, fmt)).strip()
        if para:
            out.append(para)
    text = '\n'.join(out) + '\n'
    bad = text.count('(cid:')
    if bad:
        print(f'warning: {bad} unmapped glyphs "(cid:N)": the PDF has a broken font '
              'encoding, try another copy or an EPUB', file=sys.stderr)
    data = text.replace('\0', '').encode('iso-8859-2' if fmt == 'latin2' else 'ascii', errors='replace')
    dst.write_bytes(data)
    print(f'{src} -> {dst}: {len(out)} paragraphs, {len(text)} chars ({fmt})')
    return data


# Where the firmware looks for the book; must match firmware/flash_layout.h.
FLASH_START = 0x10000000  # flash as the RP2040 addresses it
BOOK_ADDRESS = FLASH_START + 256 * 1024
BOOK_MAX_SIZE = 2 * 1024 * 1024 - 9 * 4096 - 256 * 1024


def book_image(data):
    """The book as the firmware reads it (see firmware/book.cpp):
    "BOOK", length, CRC-32 of the text (both little-endian), the text, '\\0'."""
    return struct.pack('<4sII', b'BOOK', len(data), zlib.crc32(data)) + data + b'\0'


def load(data):
    """Write the book to a board in BOOTSEL mode, then restart it."""
    image = book_image(data)
    if len(image) > BOOK_MAX_SIZE:
        sys.exit(f'Book is {len(image)} bytes, the board holds at most {BOOK_MAX_SIZE}')
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(image)
        f.flush()
        subprocess.run(['picotool', 'load', '--verify', f.name,
                        '-t', 'bin', '-o', hex(BOOK_ADDRESS)], check=True)
    subprocess.run(['picotool', 'reboot'], check=True)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('input')
    p.add_argument('-o', '--output', help='default: <input stem>.bin (latin2) or .txt (ascii)')
    p.add_argument('-f', '--format', choices=['latin2', 'ascii'], default='latin2')
    p.add_argument('--load', action='store_true', help='also write the book to the board (BOOTSEL mode)')
    a = p.parse_args()
    default = Path(a.input).with_suffix('.bin' if a.format == 'latin2' else '.txt')
    if default == Path(a.input):
        default = default.with_name(default.stem + '.out' + default.suffix)
    data = convert(a.input, a.output or default, a.format)
    if a.load:
        load(data)
