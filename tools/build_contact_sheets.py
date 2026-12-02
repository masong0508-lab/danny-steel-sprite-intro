#!/usr/bin/env python3
"""Paginate native authored gallery captures without touching full frames."""
from pathlib import Path
import subprocess
import sys


def build(directory):
    directory = Path(directory)
    frames = sorted(directory.glob('[0-9][0-9]*_*.png'))
    if not frames:
        raise RuntimeError('No authored gallery frames found')
    sizes = subprocess.check_output(
        ['identify', '-format', '%w %h\n', *map(str, frames)], text=True
    ).splitlines()
    if len(sizes) != len(frames) or any(s != '480 320' for s in sizes):
        raise RuntimeError('Authored gallery frames must all be 480x320')
    per_page = 72
    index = ['# Authored screenshot contact sheets', '',
             f'{len(frames)} full-resolution frames; up to {per_page} per sheet.', '',
             'The individual PNGs remain the full-size captures.', '']
    for offset in range(0, len(frames), per_page):
        page = offset // per_page + 1
        batch = frames[offset:offset + per_page]
        name = 'contact_sheet.png' if page == 1 else f'contact_sheet_{page:02d}.png'
        output = directory / name
        subprocess.run(['montage', *map(str, batch), '-tile', '6x',
                        '-geometry', '240x160+4+4', '-background', '#171919',
                        str(output)], check=True)
        width, height = map(int, subprocess.check_output(
            ['identify', '-format', '%w %h', str(output)], text=True).split())
        if not (0 < width <= 1488 and 0 < height <= 2016):
            raise RuntimeError(f'Unexpected contact sheet size: {width}x{height}')
        index.append(f'- [Page {page}]({name}) — {len(batch)} frames: '
                     f'`{batch[0].name}` through `{batch[-1].name}`')
        print(f'{name}: {len(batch)} frames, {width}x{height}')
    (directory / 'contact_sheets.md').write_text('\n'.join(index) + '\n', encoding='utf-8')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('Usage: build_contact_sheets.py screenshot-directory')
    build(sys.argv[1])
