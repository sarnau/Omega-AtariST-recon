#!/usr/bin/env python3
"""Undo the LAMER Exterminator virus damage in the extracted Amiga tree.

The original Amiga floppy carries the 1989 boot-block virus "The LAMER
Exterminator !!!".  It overwrote the type longword of 31 data blocks with
the ASCII "IRAK" and XORed the rest of each block with the block's own
byte offset (block number x 512).  Each of those is the first data block
of a file, so the first 488 bytes of 31 files came out wrong -- bytes at
offsets 1 and 2 of every four, because the key has the shape 0x000X_YZ00.
A 32nd block, 877, was filled with "LAMER!" text, which destroys the
bytes rather than enciphering them: it is data block 20 of CREDITS.TLB,
so bytes 9272..9759 of that file cannot be computed back.  Those 488
bytes come instead from an uninfected copy of the same floppy, the
omegaorg.adf inside Additional Files/OMEGA Misc Tools/Other Files/
omega_amiga.zip.  Without that archive the script leaves them alone and
says so.

The repair is self-checking: restoring the type longword to 8 (DATA) and
undoing the XOR makes every one of the 31 blocks pass its OFS checksum,
which also confirms the key.  The CREDITS.TLB splice is checked too --
the uninfected copy has to agree with this one byte for byte outside the
488-byte window before any of it is written.  See AMIGA.md.

Run from this directory.  It is idempotent and writes nothing unless a
file still holds damaged bytes.
"""

import os
import struct
import sys
import zipfile

IMAGE = "Omega - OMEGA.adf"
TREE = os.path.join("Omega - OMEGA", "OMEGA")
# An uninfected copy of the same floppy, kept with the community tools.
CLEAN = os.path.join("..", "..", "Additional Files", "OMEGA Misc Tools",
                     "Other Files", "omega_amiga.zip")
CLEAN_MEMBER = "omegaorg.adf"
# What block 877 destroyed: data block 20 of CREDITS.TLB.
LOST_FILE = "/CREDITS.TLB"
LOST_FROM = 9272
LOST_TO = 9760
BSIZE = 512
T_DATA = 8
T_HEADER = 2
ST_FILE = -3
ST_DIR = 2


def blocks(image):
    return [image[i:i + BSIZE] for i in range(0, len(image), BSIZE)]


def longs(block):
    return list(struct.unpack(">128I", block))


def signed(v):
    return struct.unpack(">i", struct.pack(">I", v))[0]


def checksum(ls):
    total = 0
    for i, v in enumerate(ls):
        if i != 5:
            total = (total + v) & 0xFFFFFFFF
    return (-total) & 0xFFFFFFFF


def name_of(block):
    n = block[432]
    return block[433:433 + n].decode("latin1")


def walk(blks, blk, path, out):
    """Collect path -> (byte_size, first_data) for every file on the disk."""
    head = longs(blks[blk])
    table = head[6:6 + (head[3] or 72)]
    for entry in table:
        while entry:
            h = longs(blks[entry])
            kind = signed(h[127])
            full = path + "/" + name_of(blks[entry])
            if kind == ST_FILE:
                out[full] = (h[81], h[4], entry)
            elif kind == ST_DIR:
                walk(blks, entry, full, out)
            entry = h[124]


def repaired(blks, blk, header):
    """The block's payload with the virus undone, or None if it will not verify.

    A repaired block has to name its own file: header_key must be the file
    header block the directory pointed us at, and seq must be 1, since every
    damaged block is a file's first data block.
    """
    ls = longs(blks[blk])
    key = (blk * BSIZE) & 0xFFFFFFFF
    fixed = [T_DATA] + [v ^ key for v in ls[1:]]
    if checksum(fixed) != fixed[5]:
        return None
    if fixed[1] != header or fixed[2] != 1:
        return None
    body = struct.pack(">128I", *fixed)
    return body[24:24 + fixed[3]]


def contents(blks, first, size):
    """A file's bytes, following the OFS chain of data blocks."""
    data = b""
    blk = first
    while blk and len(data) < size:
        d = longs(blks[blk])
        data += blks[blk][24:24 + d[3]]
        blk = d[4]
    if len(data) != size:
        return None
    return data


def recover_credits(blks, onDisk):
    """Put back the 488 bytes block 877 destroyed, from an uninfected copy.

    The two floppies have to agree everywhere outside the lost window, or
    this is not the same release and nothing is written.
    """
    target = TREE + LOST_FILE
    if LOST_FILE not in onDisk or not os.path.exists(target):
        return
    here = open(target, "rb").read()
    if here[LOST_FROM:LOST_TO].count(b"LAMER!") == 0:
        return                                  # already recovered
    if not os.path.exists(CLEAN):
        print("%-28s %d bytes still lost; %s is not here"
              % (LOST_FILE[1:], LOST_TO - LOST_FROM, os.path.basename(CLEAN)))
        return
    with zipfile.ZipFile(CLEAN) as zf:
        other = blocks(zf.read(CLEAN_MEMBER))
    if other[880][:4] != b"\x00\x00\x00\x02":
        sys.exit("%s: block 880 is not a root block" % CLEAN_MEMBER)
    theirs = {}
    walk(other, 880, "", theirs)
    if LOST_FILE not in theirs:
        sys.exit("%s: no %s on that floppy" % (CLEAN_MEMBER, LOST_FILE))
    size, first, _ = theirs[LOST_FILE]
    good = contents(other, first, size)
    if good is None or len(good) != len(here):
        sys.exit("%s: %s is a different file" % (CLEAN_MEMBER, LOST_FILE))
    if (good[:LOST_FROM] != here[:LOST_FROM]
            or good[LOST_TO:] != here[LOST_TO:]):
        sys.exit("%s: %s differs outside the lost window; not the same release"
                 % (CLEAN_MEMBER, LOST_FILE))
    with open(target, "wb") as fh:
        fh.write(here[:LOST_FROM] + good[LOST_FROM:LOST_TO] + here[LOST_TO:])
    print("recovered %-27s (%d bytes, from %s)"
          % (LOST_FILE[1:], LOST_TO - LOST_FROM, CLEAN_MEMBER))


def main():
    if not os.path.exists(IMAGE):
        sys.exit("run this from the directory holding %s" % IMAGE)
    blks = blocks(open(IMAGE, "rb").read())
    if blks[880][:4] != b"\x00\x00\x00\x02":
        sys.exit("block 880 is not a root block; wrong image?")

    onDisk = {}
    walk(blks, 880, "", onDisk)
    byFirst = {first: (p, header) for p, (_, first, header) in onDisk.items()}

    damaged = [i for i, b in enumerate(blks) if b[:4] == b"IRAK"]
    fixed = skipped = 0
    for blk in damaged:
        path, header = byFirst.get(blk, (None, None))
        good = repaired(blks, blk, header) if path else None
        if path is None or good is None:
            print("block %d: cannot place or verify; left alone" % blk)
            continue
        target = TREE + path
        if not os.path.exists(target):
            print("%-28s not in the extracted tree" % path)
            continue
        data = open(target, "rb").read()
        if data[:len(good)] == good:
            skipped += 1
            continue
        if data[:len(good)] != blks[blk][24:24 + len(good)]:
            print("%-28s does not hold the damaged bytes; left alone" % path)
            continue
        with open(target, "wb") as fh:
            fh.write(good + data[len(good):])
        fixed += 1
        print("repaired %-28s (block %d, %d bytes)" % (path, blk, len(good)))

    print("\n%d files repaired, %d already correct, of %d damaged blocks"
          % (fixed, skipped, len(damaged)))
    recover_credits(blks, onDisk)


if __name__ == "__main__":
    main()
