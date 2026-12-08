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
"""Builds an ISO 9660 image with Rock Ridge, Joliet, Apple, Amiga and Acorn (Archimedes) extensions.

The tree is described by Node objects. Every record of the primary hierarchy carries the 32 byte Acorn
"ARCHIMEDES" area first, and the SUSP "SP" entry tells SUSP readers to skip those 32 bytes, so the
Rock Ridge (PX, TF, NM), Amiga (AS) and Apple (AA) entries follow it. Mac OS resource forks are
recorded as associated files. The Joliet hierarchy points to the same data.
"""
import struct
import time

SECTOR = 2048
ACORN_SIZE = 32


def both16(v):
    return struct.pack('<H', v) + struct.pack('>H', v)


def both32(v):
    return struct.pack('<I', v) + struct.pack('>I', v)


def dir_date(t):
    g = time.gmtime(t)
    return bytes([g.tm_year - 1900, g.tm_mon, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec, 0])


def vol_date(t):
    if t is None:
        return b'0' * 16 + b'\0'
    g = time.gmtime(t)
    return time.strftime('%Y%m%d%H%M%S', g).encode() + b'00\0'


def acorn_stamp(t):
    return (int(t) + 2208988800) * 100 & 0xFFFFFFFFFF


class Node:
    def __init__(self, name, is_dir=False, data=b'', mtime=None, mode=None):
        self.name = name
        self.is_dir = is_dir
        self.children = []
        self.data = data
        self.rsrc = None  # Mac OS resource fork
        self.mac = None  # (type, creator, finder flags)
        self.mtime = mtime if mtime is not None else time.time()
        self.mode = mode if mode is not None else (0o40755 if is_dir else 0o100644)
        self.acorn_type = 0xFFD
        self.amiga_exec = False
        self.amiga_comment = None
        self.parent = None
        # Filled in during layout
        self.iso_name = None
        self.joliet_name = None
        self.extent = 0
        self.size = 0
        self.rsrc_extent = 0
        self.jextent = 0
        self.jsize = 0
        self.number = 0
        self.jnumber = 0

    def add(self, child):
        child.parent = self
        self.children.append(child)
        return child

    def child_dir(self, name):
        for c in self.children:
            if c.is_dir and c.name == name:
                return c
        return self.add(Node(name, True))


# ---------------------------------------------------------------- names

ISO_CHARS = set('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_')


def iso_clean(s):
    return ''.join(c if c in ISO_CHARS else '_' for c in s.upper())


def assign_iso_names(d):
    used = set()
    for c in d.children:
        if c.is_dir:
            base, ext = iso_clean(c.name.replace('.', '_'))[:8] or '_', ''
        else:
            stem, dot, ext = c.name.rpartition('.')
            if not dot or not stem:
                stem, ext = c.name, ''
            base, ext = iso_clean(stem)[:8] or '_', iso_clean(ext)[:3]
        cand = base
        n = 1
        while (cand, ext) in used:
            suffix = '~%d' % n
            cand = base[:8 - len(suffix)] + suffix
            cand = cand.replace('~', '_')
            n += 1
        used.add((cand, ext))
        c.iso_name = cand if c.is_dir else '%s.%s;1' % (cand, ext)
        c.iso_key = (cand.ljust(8), ext.ljust(3))
        if c.is_dir:
            assign_iso_names(c)


def assign_joliet_names(d):
    used = set()
    for c in d.children:
        name = c.name[:64]
        n = 1
        while name.lower() in used:
            suffix = '~%d' % n
            stem, dot, ext = c.name.rpartition('.')
            if not dot or c.is_dir:
                stem, ext, dot = c.name, '', ''
            name = (stem[:64 - len(suffix) - len(dot) - len(ext)] + suffix + dot + ext)
            n += 1
        used.add(name.lower())
        c.joliet_name = name
        if c.is_dir:
            assign_joliet_names(c)


def all_dirs(root):
    """Directories in path table order: by level, then parent number, then name."""
    levels = [[root]]
    while True:
        nxt = []
        for d in levels[-1]:
            for c in sorted([c for c in d.children if c.is_dir], key=lambda c: c.iso_key):
                nxt.append(c)
        if not nxt:
            break
        levels.append(nxt)
    out = []
    for lvl in levels:
        out.extend(lvl)
    return out, len(levels)


# ---------------------------------------------------------------- system use

def acorn_area(n):
    stamp = acorn_stamp(n.mtime)
    load = 0xFFF00000 | (n.acorn_type << 8) | (stamp >> 32)
    exe = stamp & 0xFFFFFFFF
    attrs = 0x11  # owner read, public read, it is a CD
    return b'ARCHIMEDES' + struct.pack('<III', load, exe, attrs) + b'\0' * 10


def rr_px(n):
    nlink = 2 + sum(1 for c in n.children if c.is_dir) if n.is_dir else 1
    return b'PX' + bytes([36, 1]) + both32(n.mode) + both32(nlink) + both32(0) + both32(0)


def rr_tf(n):
    d = dir_date(n.mtime)
    return b'TF' + bytes([5 + 3 * 7, 1, 0x0E]) + d + d + d  # modify, access, attributes


def rr_nm(name):
    b = name.encode('utf-8')
    return b'NM' + bytes([5 + len(b), 1, 0]) + b


def amiga_as(n):
    if n.is_dir or n.amiga_exec:
        protection = 0x00  # owner may read, write, execute and delete
        multi = 0xAA  # group and other may read and execute
    else:
        protection = 0x02  # not executable
        multi = 0x88  # group and other may read
    body = bytes([0, 0, multi, protection])
    flags = 1
    comment = b''
    if n.amiga_comment:
        c = n.amiga_comment.encode('latin-1')[:200]
        comment = bytes([len(c) + 1]) + c
        flags |= 2
    return b'AS' + bytes([5 + 4 + len(comment), 1, flags]) + body + comment


def apple_aa(n):
    t, c, f = n.mac
    return b'AA' + bytes([14, 2]) + t + c + struct.pack('>H', f)


SP = b'SP' + bytes([7, 1, 0xBE, 0xEF, ACORN_SIZE])
ER_ID = b'RRIP_1991A'
ER_DES = b'THE ROCK RIDGE INTERCHANGE PROTOCOL PROVIDES SUPPORT FOR POSIX FILE SYSTEM SEMANTICS'
ER_SRC = b'PLEASE CONTACT DISC PUBLISHER FOR SPECIFICATION SOURCE.  SEE PUBLISHER IDENTIFIER IN PRIMARY ' \
         b'VOLUME DESCRIPTOR FOR CONTACT INFORMATION.'
ER = b'ER' + bytes([8 + len(ER_ID) + len(ER_DES) + len(ER_SRC), 1, len(ER_ID), len(ER_DES), len(ER_SRC), 1]) \
     + ER_ID + ER_DES + ER_SRC


def su_entries(n, kind):
    """kind: 'rootdot', 'dot', 'dotdot', 'file', 'rsrc'. Returns (fixed prefix, list of SUSP entries)."""
    if kind == 'rootdot':
        return b'', [SP, rr_px(n), rr_tf(n), ER]
    prefix = acorn_area(n)
    entries = [rr_px(n), rr_tf(n)]
    if kind in ('file', 'rsrc'):
        entries.append(rr_nm(n.name))
        entries.append(amiga_as(n))
        if n.mac:
            entries.append(apple_aa(n))
    return prefix, entries


# ---------------------------------------------------------------- records

def ident_len(ident):
    return len(ident) + (1 if len(ident) % 2 == 0 else 0)


def record(extent, size, flags, ident, su, mtime):
    pad = b'\0' if len(ident) % 2 == 0 else b''
    # Records have an even length, so the next one, and its System Use Area, start at an even byte
    if (33 + len(ident) + len(pad) + len(su)) % 2:
        su += b'\0'
    length = 33 + len(ident) + len(pad) + len(su)
    assert length <= 255, (ident, length)
    return bytes([length, 0]) + both32(extent) + both32(size) + dir_date(mtime) + bytes([flags, 0, 0]) \
        + both16(1) + bytes([len(ident)]) + ident + pad + su


CE_LEN = 28


class CeAllocator:
    def __init__(self):
        self.blocks = []  # list of bytearray
        self.start = 0

    def alloc(self, data):
        assert len(data) <= SECTOR
        if not self.blocks or len(self.blocks[-1]) + len(data) > SECTOR:
            self.blocks.append(bytearray())
        blk = len(self.blocks) - 1
        off = len(self.blocks[blk])
        self.blocks[blk] += data
        return blk, off


def build_su(prefix, entries, room, ce):
    """Fits the entries in room bytes, moving the rest to a continuation area."""
    total = len(prefix) + sum(len(e) for e in entries)
    if total <= room:
        return prefix + b''.join(entries), None
    kept = []
    used = len(prefix) + CE_LEN
    i = 0
    while i < len(entries) and used + len(entries[i]) <= room:
        kept.append(entries[i])
        used += len(entries[i])
        i += 1
    rest = b''.join(entries[i:]) + b'ST' + bytes([4, 1])
    return prefix + b''.join(kept), rest


class Builder:
    def __init__(self, root, volume_id, joliet_volume_id, publisher='', preparer='', application=''):
        self.root = root
        self.volume_id = volume_id
        self.joliet_volume_id = joliet_volume_id
        self.publisher = publisher
        self.preparer = preparer
        self.application = application

    def primary_records(self, d, ce, placeholder=False):
        """List of (record bytes) for directory d; extents must be assigned unless placeholder."""
        recs = []
        parent = d.parent or d
        for kind, n, ident in (('rootdot' if d is self.root else 'dot', d, b'\0'), ('dotdot', parent, b'\1')):
            prefix, entries = su_entries(n if kind != 'dotdot' else parent, kind if kind != 'dotdot' else 'dot')
            recs.append((n.extent, n.size, 2, ident, prefix, entries, n.mtime))
        for c in sorted(d.children, key=lambda c: c.iso_key):
            ident = c.iso_name.encode('ascii')
            prefix, entries = su_entries(c, 'file')
            if c.is_dir:
                recs.append((c.extent, c.size, 2, ident, prefix, entries, c.mtime))
            else:
                if c.rsrc is not None:
                    recs.append((c.rsrc_extent, len(c.rsrc), 4, ident, prefix, entries, c.mtime))
                recs.append((c.extent, len(c.data), 0, ident, prefix, entries, c.mtime))
        out = []
        for extent, size, flags, ident, prefix, entries, mtime in recs:
            room = 255 - 33 - ident_len(ident)
            su, rest = build_su(prefix, entries, room, ce)
            if rest is not None:
                if placeholder:
                    su += b'\0' * CE_LEN
                else:
                    blk, off = ce.alloc(rest)
                    su += b'CE' + bytes([CE_LEN, 1]) + both32(ce.start + blk) + both32(off) + both32(len(rest))
            out.append(record(extent, size, flags, ident, su, mtime))
        return out

    def joliet_records(self, d):
        recs = []
        parent = d.parent or d
        recs.append(record(d.jextent, d.jsize, 2, b'\0', b'', d.mtime))
        recs.append(record(parent.jextent, parent.jsize, 2, b'\1', b'', parent.mtime))
        for c in sorted(d.children, key=lambda c: c.joliet_name.encode('utf-16-be')):
            ident = c.joliet_name.encode('utf-16-be') + (b'' if c.is_dir else ';1'.encode('utf-16-be'))
            if c.is_dir:
                recs.append(record(c.jextent, c.jsize, 2, ident, b'', c.mtime))
            else:
                recs.append(record(c.extent, len(c.data), 0, ident, b'', c.mtime))
        return recs

    @staticmethod
    def pack(recs):
        blocks = [bytearray()]
        for r in recs:
            if len(blocks[-1]) + len(r) > SECTOR:
                blocks.append(bytearray())
            blocks[-1] += r
        return b''.join(bytes(b).ljust(SECTOR, b'\0') for b in blocks)

    @staticmethod
    def path_table(dirs, name_of, number_attr, extent_attr, big):
        out = bytearray()
        fmt32 = '>I' if big else '<I'
        fmt16 = '>H' if big else '<H'
        for d in dirs:
            ident = b'\0' if d.parent is None else name_of(d)
            parent_no = 1 if d.parent is None else getattr(d.parent, number_attr)
            out += bytes([len(ident), 0]) + struct.pack(fmt32, getattr(d, extent_attr)) \
                + struct.pack(fmt16, parent_no) + ident + (b'\0' if len(ident) % 2 else b'')
        return bytes(out)

    def write(self, out_path):
        root = self.root
        assign_iso_names(root)
        assign_joliet_names(root)
        dirs, depth = all_dirs(root)
        assert depth <= 8, 'directory tree deeper than ISO 9660 allows'
        jdirs = []
        for i, d in enumerate(dirs):
            d.number = i + 1
        # Joliet path table order: by level, then parent, then name
        levels = [[root]]
        while True:
            nxt = []
            for d in levels[-1]:
                nxt += sorted([c for c in d.children if c.is_dir], key=lambda c: c.joliet_name.encode('utf-16-be'))
            if not nxt:
                break
            levels.append(nxt)
        for lvl in levels:
            jdirs.extend(lvl)
        for i, d in enumerate(jdirs):
            d.jnumber = i + 1

        # Sizes of directories, with placeholder extents and continuation entries
        ce = CeAllocator()
        for d in dirs:
            d.size = len(self.pack(self.primary_records(d, ce, placeholder=True)))
            d.jsize = len(self.pack(self.joliet_records(d)))

        def pt(big, joliet):
            if joliet:
                return self.path_table(jdirs, lambda d: d.joliet_name.encode('utf-16-be'), 'jnumber', 'jextent', big)
            return self.path_table(dirs, lambda d: d.iso_name.encode('ascii'), 'number', 'extent', big)

        pt_size = len(pt(False, False))
        jpt_size = len(pt(False, True))
        pt_sectors = (pt_size + SECTOR - 1) // SECTOR
        jpt_sectors = (jpt_size + SECTOR - 1) // SECTOR

        lba = 19  # 16 PVD, 17 SVD, 18 terminator
        l_pt, m_pt = lba, lba + pt_sectors
        lba += 2 * pt_sectors
        jl_pt, jm_pt = lba, lba + jpt_sectors
        lba += 2 * jpt_sectors
        for d in dirs:
            d.extent = lba
            lba += d.size // SECTOR
        for d in jdirs:
            d.jextent = lba
            lba += d.jsize // SECTOR

        # Continuation areas: count them with a dry run
        ce = CeAllocator()
        for d in dirs:
            self.primary_records(d, ce)
        ce_count = len(ce.blocks)
        ce_start = lba
        lba += ce_count

        files = []

        def walk(d):
            for c in sorted(d.children, key=lambda c: c.iso_key):
                if c.is_dir:
                    walk(c)
                else:
                    files.append(c)

        walk(root)
        for f in files:
            if f.rsrc is not None:
                f.rsrc_extent = lba
                lba += (len(f.rsrc) + SECTOR - 1) // SECTOR
            f.extent = lba
            lba += max(1, (len(f.data) + SECTOR - 1) // SECTOR) if f.data else 0
            if not f.data:
                f.extent = 0
        total = lba

        # Generate directories for real
        ce = CeAllocator()
        ce.start = ce_start
        pdirs = {}
        for d in dirs:
            data = self.pack(self.primary_records(d, ce))
            assert len(data) == d.size, (d.name, len(data), d.size)
            pdirs[d.extent] = data
        assert len(ce.blocks) == ce_count
        jdata = {}
        for d in jdirs:
            data = self.pack(self.joliet_records(d))
            assert len(data) == d.jsize
            jdata[d.jextent] = data

        now = time.time()

        def root_record(extent, size):
            return record(extent, size, 2, b'\0', b'', root.mtime)

        def vd(vtype, joliet):
            b = bytearray(SECTOR)
            b[0] = vtype
            b[1:6] = b'CD001'
            b[6] = 1
            if joliet:
                def jtext(s, n):
                    e = s.encode('utf-16-be')[:n - (n % 2)]
                    return e + (b'\0 ' * ((n - len(e)) // 2)) + (b' ' if n % 2 else b'')
                b[8:40] = jtext('', 32)
                b[40:72] = jtext(self.joliet_volume_id, 32)
                b[88:91] = b'%/E'
                b[132:140] = both32(jpt_size)
                b[140:144] = struct.pack('<I', jl_pt)
                b[148:152] = struct.pack('>I', jm_pt)
                b[156:190] = root_record(root.jextent, root.jsize)
                b[190:318] = jtext('', 128)
                b[318:446] = jtext(self.publisher, 128)
                b[446:574] = jtext(self.preparer, 128)
                b[574:702] = jtext(self.application, 128)
                b[702:739] = jtext('', 37)
                b[739:776] = jtext('', 37)
                b[776:813] = jtext('', 37)
            else:
                text = lambda s, n: s.upper().encode('ascii')[:n].ljust(n, b' ')
                b[8:40] = text('', 32)
                b[40:72] = text(self.volume_id, 32)
                b[132:140] = both32(pt_size)
                b[140:144] = struct.pack('<I', l_pt)
                b[148:152] = struct.pack('>I', m_pt)
                b[156:190] = root_record(root.extent, root.size)
                b[190:318] = text('', 128)
                b[318:446] = text(self.publisher, 128)
                b[446:574] = text(self.preparer, 128)
                b[574:702] = text(self.application, 128)
                b[702:739] = text('', 37)
                b[739:776] = text('', 37)
                b[776:813] = text('', 37)
            b[80:88] = both32(total)
            b[120:124] = both16(1)
            b[124:128] = both16(1)
            b[128:132] = both16(SECTOR)
            b[813:830] = vol_date(now)
            b[830:847] = vol_date(now)
            b[847:864] = vol_date(None)
            b[864:881] = vol_date(now)
            b[881] = 1
            return bytes(b)

        with open(out_path, 'wb') as f:
            f.write(b'\0' * SECTOR * 16)
            f.write(vd(1, False))
            f.write(vd(2, True))
            term = bytearray(SECTOR)
            term[0] = 255
            term[1:6] = b'CD001'
            term[6] = 1
            f.write(term)

            def blob(data, sectors):
                f.write(data.ljust(sectors * SECTOR, b'\0'))

            blob(pt(False, False), pt_sectors)
            blob(pt(True, False), pt_sectors)
            blob(pt(False, True), jpt_sectors)
            blob(pt(True, True), jpt_sectors)
            for d in dirs:
                f.write(pdirs[d.extent])
            for d in jdirs:
                f.write(jdata[d.jextent])
            for blk in ce.blocks:
                f.write(bytes(blk).ljust(SECTOR, b'\0'))
            for fl in files:
                if fl.rsrc is not None:
                    assert f.tell() == fl.rsrc_extent * SECTOR
                    blob(fl.rsrc, (len(fl.rsrc) + SECTOR - 1) // SECTOR)
                if fl.data:
                    assert f.tell() == fl.extent * SECTOR, fl.name
                    blob(fl.data, (len(fl.data) + SECTOR - 1) // SECTOR)
            assert f.tell() == total * SECTOR
        return total
