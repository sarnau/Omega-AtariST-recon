#!/usr/bin/env python3
"""Measure how much of OMEGA.PRG has been reconstructed.

    omega_verify.py <file.prg> <module.o> [<module.o> ...]

COMMAND.PRG could be verified by linking the whole program and diffing it.
OMEGA.PRG cannot: until every one of its thousand functions is reconstructed
there is nothing to link.  So each module is checked on its own.

A module's object and the linked image disagree at every absolute address, so
the search masks the words the object's own relocation table marks and requires
the rest to match exactly.  A module that is found is reconstructed: those bytes
of the original are accounted for, wherever the linker happened to place them.

Reports coverage in bytes and in whole functions, a function being a `link a6`
frame.  Exits non-zero if coverage falls below the recorded baseline, so this
can be wired into `make`.
"""
import pathlib, struct, sys

# A module short enough to be shape-identical to a sibling says where it goes.
# wrtsim is 40 bytes of Fwrite-and-compare and occurs verbatim three times, at
# 0x1e130, 0x24f8c and 0x2c9c8: same record size, different buffer, and the
# buffer is a relocated word the comparison already masks.  wrtdsn is the same
# kind of callback and occurs twice, at 0x93f8 and 0x2c822.  rdsim needs a pin
# for a sharper reason: it and wrtsim are different functions whose only
# difference -- Fread against Fwrite -- is the very word the mask ignores, so
# each matches at all three of 0x1e130, 0x24f8c and 0x2c9c8.  Only a
# disassembly of the call target tells them apart.  prnclos is the same trap
# once more, and cheaper to fall into: it is twenty bytes of link, two jsr,
# unlk, rts, so it matches any function of that shape -- 0x15d1a is a
# different routine calling 0x15d2e and 0x2ae5c where prnclos calls 0x23ef0
# and 0x2fcc0.  Nothing here
# vwtop and vwleft are the same trap once more and the tightest case yet:
# both are max(<a BYTE> - 4, -3) and differ only in which global the move.b
# loads, which is a relocated long.  Unlike rdsim/wrtsim the call target does
# not separate them either -- both jsr the same max.  Each object matches
# both addresses, so both need pinning; pinning one would leave the other
# ambiguous.  Nothing here
# rdstat is the rdsim trap exactly: its write twin at 0x1c944 is identical in
# every byte but the masked call target, and the #48 immediates do not save it
# the way rdfld's #4096 did, because both halves share them.  clrtnks is the
# far end of the same problem -- fourteen bytes of link / jsr / unlk / rts,
# whose masked skeleton matches NINE places in the text; only the object's
# single relocation, to fldclr, picks out 0x2029e.  Nothing here
# weakens the check -- the pinned address must still be one of the matches.
PINNED = {"wrtsim": 0x2c9c8, "wrtdsn": 0x2c822, "rdsim": 0x24f8c,
          "prnclos": 0x23edc, "vwtop": 0x204b0, "vwleft": 0x20490,
          "rdstat": 0x1fffc, "clrtnks": 0x2029e,
          # rdsim2 is the third of the rdsim/wrtsim set -- same text,
          # different call target.  tnkinfo is one of four identical
          # `return (0);' stubs (0x2c4f2, 0x2c506, 0x2c512).
          "rdsim2": 0x1e130, "tnkinfo": 0x1d93a,
          # wrtstat is rdstat with Fwrite: same text but the call target
          "wrtstat": 0x1c944}

# Modules known to be in OMEGA.PRG, and how much of it they account for.
BASELINE_BYTES = 199568       # crunts1.s (116) and cmd2.c (104), both shared with
                            # COMMAND.PRG, plus gemdos.c (610), fileio.c (648),
                            # string.c (372), strsearch.c (184), parse.c (730),
                            # doprint.c (1670), minmax.c (138), mem.c (258),
                            # isalpha.c (74), isupper.c (68), tolower.c (184),
                            # stricmp.c (238) and startup.c (280), plus
                            # sndplay.c (642) and path.c (638), the two
                            # newer-cluster modules, and ldiv.s (158) and
                            # lrem.s (30), which are Alcyon's own source
                            # rather than a reconstruction, and copyprot.s
                            # (1428), hand-written assembly of which 236 bytes
                            # are carried verbatim, strfind.c (72) and
                            # sndplay2.s (160), also hand-written, and
                            # snddo.c (126), its C caller, and
                            # fsrepl.c (140), the first fs_ module, and
                            # drvavail.c (114), fsvalid.c (1408) and
                            # fsdrive.c (670) and txtres.c (190),
                            # the first module below the copy protection,
                            # plus btxres.c (180), parsinit.c (240)
                            # ptokinp.c (284), pvarset.c (128),
                            # pcmdval.c (54), plabelb.c (78) and
                            # pcmdsrc.c (162), pascnum.c (126),
                            # dlgtone.c (228), cyberr.c (86) and
                            # pchklab.c (78), pisvlab.c (98) and
                            # plabela.c (154) and ptokniz.c (480), plus
                            # kclick.c (216) and gfxasm.s (1266), the
                            # graphics module at 0x2a892 -- fourteen routines
                            # of hand-written assembly, the largest such
                            # region found so far, plus the screen-page
                            # group scrflip.c (184), scrcopy.c (110),
                            # scrdiss.c (136), scrsize.c (66), scrwide.c (40),
                            # numplan.c (134) and drwaddr.c (34), and the
                            # rectangle primitives bltread.c (110),
                            # blkclr.c (102) and drwfill.c (104), the first
                            # three modules to need the -Z flag, and
                            # cpyrect.c (342), the module -R
                            # exists for, drwmove.c (210), the module -n
                            # exists for, scrback.c (54), the module -1
                            # exists for, setpal.c (180) and rleplot.c
                            # (970), the largest single function so far,
                            # and the title/startup group sndload.c (148),
                            # credits.c (104), splchar.c (260),
                            # opening.c (56), vidinit.c (152) and
                            # screxit.c (220), plus ldfont.c (174),
                            # the module the Wflag/vnoextw guard exists
                            # for, and sldhit.c (684), the module -7 exists
                            # for, and plnmask.c (98), the module -8
                            # exists for, plus the tank/team roster
                            # screen -- sldpos.c (258), slddraw.c (540),
                            # sldset.c (154), cntteam.c (68),
                            # selupd.c (332), tnkbutn.c (324), the module
                            # -@cmpidx exists for, and teamsel.c (818),
                            # the module -@pea exists for -- and
                            # splanim.c (1166), the module -9 exists for,
                            # plus the sim setup screen below it:
                            # dirpath.c (44), dskdrv.c (24), tkslmax.c (38),
                            # simset.c (994), loadsim.c (110),
                            # simdraw.c (556), simscrl.c (152),
                            # numtnk.c (58), simclik.c (854),
                            # deltank.c (176), setcat.c (104),
                            # lsttitl.c (142) and fixmenu.c (224), plus the
                            # printer/report writer and the file selector's
                            # disk block below it -- endpage.c (36),
                            # prnwait.c (198), prnt.c (488), ctrline.c (144),
                            # skip.c (32), prhead.c (80), prtline.c (48),
                            # dskpop.c (98), dskadd.c (238), dksplit.c (234),
                            # dskcurr.c (36), setdrv.c (102), dirscan.c (244),
                            # dskok.c (140), dsknum.c (14) and rdsim.c (40),
                            # plus the panel/printer group msgwait.c (68),
                            # msgbox6.c (236), bigwait.c (76),
                            # prnask.c (308), drawbox.c (144),
                            # prnopen.c (52) and prnclos.c (20), the slider
                            # drag slddrag.c (856), and four screen
                            # primitives earlier rounds stepped past --
                            # scrinit.c (368), fillrec.c (734),
                            # drwpat.c (136), bltbcpy.c (134) and
                            # bltbmsk.c (164), plus the glyph plotter
                            # drwchar.c (1106) and the rectangle scroller
                            # scrlrec.c (772), plus the menu system below
                            # the panel group -- mnuline.c (820),
                            # mnutrak.c (506), pnltitl.c (296),
                            # mnurun.c (248), mnuwid.c (240),
                            # mnukey.c (180), msgbox.c (172),
                            # mnubar.c (138), dokey.c (108),
                            # selmark.c (98), ctrtext.c (94),
                            # hilite.c (54), dohook.c (24) and
                            # setidle.c (16), plus the menu module and
                            # three neighbours below it -- mnudraw.c (646),
                            # mnubtrk.c (618), mnuhit.c (376),
                            # mnuadd.c (270), mapblnk.c (192),
                            # mapcell.c (190), mnubdrw.c (152),
                            # drwstrt.c (148), mnuitem.c (94),
                            # mnubkey.c (88), mnuitms.c (54),
                            # fldocc.c (38), mnusel.c (26) and
                            # mnunew.c (20), plus the battle screen and
                            # its tactical map -- tnkstep.c (502),
                            # mapdraw.c (422), tnkmov.c (384),
                            # explode.c (374), fldrnd.c (316),
                            # fldok.c (312), drwtank.c (264),
                            # fldstep.c (228), drwblip.c (210),
                            # drwdisp.c (208), drwstep.c (186),
                            # ldfld.c (136), drwtnks.c (110),
                            # shwtank.c (66), mapset.c (40) and
                            # rdfld.c (40), plus the battlefield engine
                            # below it -- tnkfire.c (858), drwfld.c (402),
                            # tnkturn.c (288), fldrdw.c (228),
                            # tnkrot.c (218), fldset.c (164),
                            # drwshot.c (144), fldrdp.c (130),
                            # dirstep.c (120), tnkat.c (112),
                            # flddir.c (112), fldmark.c (72),
                            # fldin.c (62), fldxy.c (62),
                            # fldvis.c (50) and delay.c (42), plus the
                            # viewport primitives below them --
                            # inview.c (102), fldrc.c (72), onmap.c (58),
                            # fldclr.c (48), drwshow.c (38), vwtop.c (32),
                            # vwleft.c (32) and drwbeg.c (32), plus the
                            # option word and sound/state layer --
                            # tnkcur.c (96), sndfree.c (92),
                            # optinit.c (52), dspmode.c (42),
                            # rdstat.c (40), optset.c (38),
                            # optchk.c (30) and clrtnks.c (14), plus two
                            # large screens -- promo.c (1402), the biggest
                            # module reconstructed so far, and
                            # prnsim.c (1024).
                            # Note copyprot has no link frames, so it adds
                            # bytes but no functions to the count below


def prog_text(p):
    d = pathlib.Path(p).read_bytes()
    tl, dl, bl, syl = struct.unpack(">IIII", d[2:18])
    return d[28:28 + tl], tl


def obj_words(p):
    """text as words, plus a per-word flag for 'this word needs a fixup'.

    DRI relocation types (sendc68.h): 0 is an absolute data word and 7 the first
    word of an instruction -- neither moves.  1-6 are data, text, bss, external,
    the upper word of a long, and a pc-relative external, and every one of those
    differs between the object and the linked image."""
    d = pathlib.Path(p).read_bytes()
    if len(d) < 18 or d[:2] != b"\x60\x1a":
        return None, None
    _, tl, dl, bl, syl = struct.unpack(">HIIII", d[:18])
    nw = tl // 2
    words = list(struct.unpack(f">{nw}H", d[28:28 + nw * 2]))
    rel = d[28 + tl + dl + syl:]
    mask = [struct.unpack(">H", rel[2 * i:2 * i + 2])[0] & 7 not in (0, 7)
            if 2 * i + 2 <= len(rel) else False for i in range(nw)]
    return words, mask


def locate(hay, words, mask):
    """word offsets where the module sits, ignoring its relocated words"""
    free = [i for i, m in enumerate(mask) if not m]
    if not free:
        return []
    a0, first, n = free[0], words[free[0]], len(words)
    probe = free[:6]
    out, start = [], 0
    while True:
        try:
            j = hay.index(first, start)
        except ValueError:
            return out
        start = j + 1
        base = j - a0
        if base < 0 or base + n > len(hay):
            continue
        if all(hay[base + i] == words[i] for i in probe) and \
           all(m or hay[base + i] == w
               for i, (w, m) in enumerate(zip(words, mask))):
            out.append(base)


def frames(text):
    """start offsets of every `link a6,#d` frame -- our stand-in for functions"""
    return [i for i in range(0, len(text) - 3, 2)
            if text[i:i + 2] == b"\x4e\x56"]


def main(prg, *objs):
    text, tl = prog_text(prg)
    hay = list(struct.unpack(f">{tl // 2}H", text[:tl // 2 * 2]))
    fr = frames(text)

    rows, covered, bad = [], [], []
    for o in objs:
        name = pathlib.Path(o).stem
        words, mask = obj_words(o)
        if words is None:
            bad.append(f"{name}: not a DRI object")
            continue
        size = len(words) * 2
        if not words:                   # bss only (commons.c): nothing to find
            rows.append(f"  {name:<12} {size:>6}  no text (bss only)")
            continue
        at = locate(hay, words, mask)
        if len(at) > 1 and PINNED.get(name, -1) // 2 in at:
            at = [PINNED[name] // 2]
        if len(at) == 1:
            off = at[0] * 2
            rows.append(f"  {name:<12} {size:>6}  found at {off:#08x}")
            covered.append([off, off + size])
        elif at:
            rows.append(f"  {name:<12} {size:>6}  AMBIGUOUS ({len(at)} places)")
            bad.append(f"{name}: matches in {len(at)} places")
        else:
            rows.append(f"  {name:<12} {size:>6}  NOT FOUND")
            bad.append(f"{name}: not present in {pathlib.Path(prg).name}")

    covered.sort()
    merged = []
    for a, b in covered:
        if merged and a <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], b)
        else:
            merged.append([a, b])
    nbytes = sum(b - a for a, b in merged)
    nfun = sum(1 for f in fr if any(a <= f < b for a, b in merged))

    print(f"  {'module':<12} {'bytes':>6}  where")
    print("\n".join(rows))
    print(f"\n  {nbytes} of {tl} text bytes reconstructed "
          f"({100 * nbytes / tl:.2f}%)")
    print(f"  {nfun} of {len(fr)} functions fully inside reconstructed modules")
    if nbytes < BASELINE_BYTES:
        bad.append(f"coverage {nbytes} is below the baseline {BASELINE_BYTES}")
    if bad:
        print("\nREGRESSION:")
        for b in bad:
            print(f"  - {b}")
        return 1
    print("  at or above the recorded baseline")
    return 0


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sys.exit(main(*sys.argv[1:]))
