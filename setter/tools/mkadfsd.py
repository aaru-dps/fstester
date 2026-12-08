#!/usr/bin/env python3
# /****************************************************************************
# Aaru Data Preservation Suite
# -----------------------------------------------------------------------------
#
#     Author(s)      : Natalia Portillo
#
# --[ License ] ---------------------------------------------------------------
#      This program is free software: you can redistribute it and/or modify
#      it under the terms of the GNU General Public License as
#      published by the Free Software Foundation, either version 3 of the
#      License, or (at your option) any later version.
#
#      This program is distributed in the hope that it will be useful,
#      but WITHOUT ANY WARRANTY; without even the implied warranty of
#      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#      GNU General Public License for more details.
#
#      You should have received a copy of the GNU General Public License
#      along with this program.  If not, see <http://www.gnu.org/licenses/>.
#
# -----------------------------------------------------------------------------
# Copyright (C) 2011-2026 Natalia Portillo
# *****************************************************************************/
"""Creates an Acorn ADFS D format (800K, old map, new 'Nick' directories) floppy image
with files in the root directory.

Usage: mkadfsd.py out.adf DISCNAME file,filetype[=name] ...
"""
import os
import struct
import sys
import time

SECTOR = 1024
DISC_SIZE = 80 * 2 * 5 * SECTOR  # 819200
ROOT_ADDR = 0x400
DIR_SIZE = 2048
MAX_ENTRIES = 77


def map_check(block):
    """Old map checksum, over bytes 254..0 of a 256 byte half."""
    c = 255
    for i in range(254, -1, -1):
        if c > 255:
            c = (c + 1) & 0xFF
        c += block[i]
    return c & 0xFF


def ror13(v):
    return ((v >> 13) | (v << 19)) & 0xFFFFFFFF


def dir_check(d):
    """New directory check byte, as RISC OS and Linux fs/adfs/dir_f.c compute it."""
    chk = 0
    i = 0
    last = 5 - 26
    while True:
        last += 26
        while True:
            chk = struct.unpack_from('<I', d, i)[0] ^ ror13(chk)
            i += 4
            if not i < (last & ~3):
                break
        if d[last] == 0:
            break
    while i < last:
        chk = d[i] ^ ror13(chk)
        i += 1
    for off in range(2008, 2008 + 36, 4):
        chk = struct.unpack_from('<I', d, off)[0] ^ ror13(chk)
    return (chk ^ (chk >> 8) ^ (chk >> 16) ^ (chk >> 24)) & 0xFF


def riscos_time(t):
    """Centiseconds since 1900-01-01 00:00:00, as a 5 byte value."""
    return (int(t) + 2208988800) * 100 & 0xFFFFFFFFFF


def pad_name(name, length=10):
    b = name.encode('latin-1')[:length]
    if len(b) < length:
        b += b'\r' + b'\0' * (length - len(b) - 1)
    return b


def main():
    out, discname = sys.argv[1], sys.argv[2]
    files = []
    for spec in sys.argv[3:]:
        path, _, name = spec.partition('=')
        base = os.path.basename(path)
        stem, _, ftype = base.rpartition(',')
        files.append((name or stem, int(ftype, 16), open(path, 'rb').read(), os.path.getmtime(path)))

    assert len(files) <= MAX_ENTRIES
    files.sort(key=lambda f: f[0].lower())

    img = bytearray(DISC_SIZE)
    root = bytearray(DIR_SIZE)
    root[0] = 0
    root[1:5] = b'Nick'

    pos = ROOT_ADDR + DIR_SIZE  # first free byte, already on a sector boundary
    for n, (name, ftype, data, mtime) in enumerate(files):
        stamp = riscos_time(mtime)
        load = 0xFFF00000 | (ftype << 8) | (stamp >> 32)
        exe = stamp & 0xFFFFFFFF
        img[pos:pos + len(data)] = data
        entry = pad_name(name) + struct.pack('<III', load, exe, len(data)) + struct.pack('<I', pos // 256)[:3]
        entry += bytes([0x13])  # owner read and write, public read
        root[5 + 26 * n:5 + 26 * (n + 1)] = entry
        pos += (len(data) + SECTOR - 1) // SECTOR * SECTOR
    root[5 + 26 * len(files)] = 0  # end of entries

    tail = 2048 - 41
    root[tail] = 0
    root[tail + 3:tail + 6] = struct.pack('<I', ROOT_ADDR // 256)[:3]  # parent of $ is itself
    root[tail + 6:tail + 25] = pad_name('$', 19)
    root[tail + 25:tail + 35] = pad_name('$')
    root[tail + 35] = 0
    root[tail + 36:tail + 40] = b'Nick'
    root[tail + 40] = dir_check(root)
    img[ROOT_ADDR:ROOT_ADDR + DIR_SIZE] = root

    # Old free space map: one free extent from the end of the files to the end of the disc
    fs0 = bytearray(256)
    fs1 = bytearray(256)
    fs0[0:3] = struct.pack('<I', pos // 256)[:3]
    fs1[0:3] = struct.pack('<I', (DISC_SIZE - pos) // 256)[:3]
    name = discname.encode('latin-1')[:10].ljust(10, b'\0')
    fs0[0xF7:0xFC] = name[0::2]
    fs1[0xF6:0xFB] = name[1::2]
    fs0[0xFC:0xFF] = struct.pack('<I', DISC_SIZE // 256)[:3]
    fs1[0xFB:0xFD] = struct.pack('<H', int(time.time()) & 0xFFFF)  # disc id
    fs1[0xFD] = 0  # boot option
    fs1[0xFE] = 3  # one free space entry
    fs0[0xFF] = map_check(fs0)
    fs1[0xFF] = map_check(fs1)
    img[0:256] = fs0
    img[256:512] = fs1

    with open(out, 'wb') as f:
        f.write(img)
    print('%s: %d files, %d bytes free' % (out, len(files), DISC_SIZE - pos))


if __name__ == '__main__':
    main()
