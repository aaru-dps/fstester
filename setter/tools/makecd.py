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
"""Builds the fssetter distribution CD: binaries by OS, uncompressed source and disk images."""
import binhex
import os
import struct
import subprocess
import sys
import tempfile
import warnings

warnings.simplefilter('ignore')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mkiso import Builder, Node  # noqa: E402

TOOLS = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(TOOLS)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, 'diskimgs', 'cdrom.iso')

UNIX_OSES = {'bsdos', 'coherent', 'darwin', 'dellunix', 'dflybsd', 'freebsd', 'linux', 'macosx', 'netbsd',
             'nextstep', 'openbsd', 'openserver', 'rhapsody', 'unixware', 'xenix', 'beos', 'haiku'}
AMIGA_OSES = {'amigaos', 'amigaos4', 'aros', 'morphos'}
TEXT_EXT = {'c', 'h', 'md', 'txt', 'r', 'cmake', 'sh', 'yaml', 'json', 'xml', 'mak', 'mk', 'def', 'lnk', 'cfg',
            'plist', 'pbxproj', 'sln', 'vcproj', 'vcxproj', 'filters', 'dsp', 'dsw', 'bpr', 'bpf', 'cpp', 'tgt',
            'wpj', 'prj', 'opn', 'dep', 'gitignore', 'clang-format', 'in', 'py', 'ide', 'project', 'mbt', 'mrt'}
TEXT_NAMES = {'Makefile', 'Dockerfile', 'LICENSE', 'README', 'TODO'}

COMMENT = 'Aaru Filesystem Tester (Setter)'


def is_text(name):
    if name in TEXT_NAMES:
        return True
    stem, dot, ext = name.rpartition('.')
    return bool(dot) and ext.lower() in TEXT_EXT


def mark_text(n):
    n.acorn_type = 0xFFF
    n.mac = (b'TEXT', b'ttxt', 0)


def apple_double(data):
    """Returns (resource fork, finder info) from an AppleDouble file."""
    count = struct.unpack('>H', data[24:26])[0]
    rsrc, finfo = b'', None
    for i in range(count):
        eid, off, ln = struct.unpack('>III', data[26 + 12 * i:38 + 12 * i])
        if eid == 2:
            rsrc = data[off:off + ln]
        elif eid == 9:
            finfo = data[off:off + 16]
    return rsrc, finfo


def mac_from_finfo(finfo, fallback=(b'APPL', b'AARU', 0)):
    if not finfo or finfo[:4] == b'\0\0\0\0':
        return fallback
    t, c = finfo[0:4], finfo[4:8]
    if t == b'bzy ':  # the file was busy when it was copied
        t = fallback[0]
    return t, c, struct.unpack('>H', finfo[8:10])[0] & ~0x0001


def add_file(parent, name, path=None, data=None):
    if data is None:
        with open(path, 'rb') as f:
            data = f.read()
    mtime = os.path.getmtime(path) if path else None
    return parent.add(Node(name, data=data, mtime=mtime))


def ensure_path(root, parts):
    d = root
    for p in parts:
        d = d.child_dir(p)
    return d


def decode_binhex(path):
    h = binhex.HexBin(path)
    fi = h.FInfo
    data = h.read()
    h.close_data()
    rsrc = h.read_rsrc()
    h.close()
    return data, rsrc, (fi.Type, fi.Creator, fi.Flags & ~0x0001)


def decode_macbinary(path):
    with open(path, 'rb') as f:
        b = f.read()
    dlen, rlen = struct.unpack('>II', b[83:91])
    data = b[128:128 + dlen]
    roff = 128 + (dlen + 127) // 128 * 128
    return data, b[roff:roff + rlen], (b[65:69], b[69:73], b[73] << 8 & ~0x0100 | 0x0000)


def unstuff(sea_data):
    with tempfile.TemporaryDirectory() as tmp:
        sea = os.path.join(tmp, 'x.sea')
        with open(sea, 'wb') as f:
            f.write(sea_data)
        out = os.path.join(tmp, 'out')
        subprocess.run(['unar', '-q', '-k', 'visible', '-o', out, sea], check=True)
        files = os.listdir(out)
        name = [x for x in files if not x.endswith('.rsrc')][0] if any(not x.endswith('.rsrc') for x in files) \
            else files[0][:-5]
        data = b''
        if os.path.exists(os.path.join(out, name)):
            with open(os.path.join(out, name), 'rb') as f:
                data = f.read()
        rsrc, finfo = b'', None
        if os.path.exists(os.path.join(out, name + '.rsrc')):
            with open(os.path.join(out, name + '.rsrc'), 'rb') as f:
                rsrc, finfo = apple_double(f.read())
        return name, data, rsrc, finfo


def build():
    root = Node('', True)

    # README for the CD itself
    readme = Node('README.TXT', data=open(os.path.join(TOOLS, 'cdreadme.txt'), 'rb').read())
    mark_text(readme)
    root.add(readme)

    # ------------------------------------------------------------ binaries
    bins = root.child_dir('binaries')
    for dirpath, dirnames, filenames in os.walk(os.path.join(REPO, 'binaries')):
        dirnames.sort()
        rel = os.path.relpath(dirpath, os.path.join(REPO, 'binaries'))
        parts = [] if rel == '.' else rel.split(os.sep)
        osname = parts[0] if parts else ''
        # The Retro68 build does not ask for the target, so it is left out
        if parts[:2] == ['macos', 'retro68']:
            dirnames[:] = []
            continue
        for fn in sorted(filenames):
            if fn in ('.DS_Store',) or fn.startswith('._'):
                continue
            path = os.path.join(dirpath, fn)
            d = ensure_path(bins, parts)
            if osname == 'macos' and fn.endswith('.hqx'):
                data, rsrc, mac = decode_binhex(path)
                if data[:4] == b'SIT!':
                    name, data, rsrc, finfo = unstuff(data)
                    mac = mac_from_finfo(finfo)
                n = add_file(d, 'fssetter', path, data)
                n.rsrc, n.mac = rsrc, mac
                continue
            if osname == 'macos' and fn.endswith('.bin'):
                data, rsrc, mac = decode_macbinary(path)
                n = add_file(d, 'fssetter', path, data)
                n.rsrc, n.mac = rsrc, (mac[0], mac[1], 0)
                continue
            n = add_file(d, fn, path)
            if is_text(fn):
                mark_text(n)
                continue
            if osname in UNIX_OSES:
                n.mode = 0o100755
            if osname in AMIGA_OSES:
                n.mode = 0o100755
                n.amiga_exec = True
                n.amiga_comment = COMMENT
            if osname == 'macos' and fn.endswith('.dsk'):
                n.acorn_type = 0xFCE

    # RISC OS, built by projects/make/riscos
    ro = bins.child_dir('riscos')
    n = add_file(ro, 'fssetter', os.path.join(REPO, 'projects/make/riscos/fssetter,ff8'))
    n.acorn_type = 0xFF8
    n = add_file(ro, 'ReadMe', os.path.join(TOOLS, 'roreadme.txt'))
    mark_text(n)

    # ------------------------------------------------------------ source, as committed
    src = root.child_dir('source')
    listing = subprocess.run(['git', 'ls-files', '-s', '--', '.'], cwd=REPO, capture_output=True, text=True,
                             check=True).stdout.splitlines()
    entries = {}
    for line in listing:
        meta, path = line.split('\t', 1)
        mode, blob = meta.split()[0], meta.split()[1]
        if path.split('/')[0] in ('binaries', 'diskimgs', '.idea') or path.startswith('projects/compdb/'):
            continue
        entries[path] = (mode, blob)
    blobs = {}
    proc = subprocess.run(['git', 'cat-file', '--batch'], cwd=REPO, input='\n'.join(b for _, b in entries.values())
                          .encode() + b'\n', capture_output=True, check=True).stdout
    pos = 0
    while pos < len(proc):
        eol = proc.index(b'\n', pos)
        sha, _, size = proc[pos:eol].decode().split()
        size = int(size)
        blobs[sha] = proc[eol + 1:eol + 1 + size]
        pos = eol + 1 + size + 1
    head_time = int(subprocess.run(['git', 'log', '-1', '--format=%ct'], cwd=REPO, capture_output=True, text=True,
                                   check=True).stdout)
    for path, (mode, blob) in sorted(entries.items()):
        parts = path.split('/')
        fn = parts[-1]
        if fn.startswith('._'):
            continue
        d = ensure_path(src, parts[:-1])
        n = d.add(Node(fn, data=blobs[blob], mtime=head_time))
        if mode == '100755':
            n.mode = 0o100755
        if is_text(fn):
            mark_text(n)
        sidecar = '/'.join(parts[:-1] + ['._' + fn])
        if sidecar in entries:
            rsrc, finfo = apple_double(blobs[entries[sidecar][1]])
            n.rsrc = rsrc
            n.mac = mac_from_finfo(finfo)

    def set_dir_times(d, t):
        d.mtime = t
        for c in d.children:
            if c.is_dir:
                set_dir_times(c, t)

    set_dir_times(src, head_time)

    # ------------------------------------------------------------ disk images
    imgs = root.child_dir('diskimgs')
    for fn in sorted(os.listdir(os.path.join(REPO, 'diskimgs'))):
        if fn in ('cdrom.iso', 'src.tar.Z') or fn.startswith('.'):
            continue
        n = add_file(imgs, fn, os.path.join(REPO, 'diskimgs', fn))
        n.acorn_type = 0xFCE  # FileCore image for the ADFS one, data for the rest
        if not fn.endswith('.adf'):
            n.acorn_type = 0xFFD

    return root


if __name__ == '__main__':
    root = build()
    b = Builder(root, 'FSSETTER', 'Aaru FS Setter', publisher='Aaru Data Preservation Suite',
                preparer='Natalia Portillo', application='Aaru Filesystem Tester (Setter)')
    total = b.write(OUT)
    print('%s: %d sectors (%.1f MiB)' % (OUT, total, total * 2048 / 1048576))
