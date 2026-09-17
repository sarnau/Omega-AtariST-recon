# Rebuild COMMAND.PRG from reconstructed source and check it against the original.
#
#   make              rebuild what changed and verify (native toolchain)
#   make omega        report how much of OMEGA.PRG is reconstructed
#   make EMULATED=1   same, but run the original binaries under Hatari
#   make compare      build both ways and prove they agree
#   make clean        discard everything generated
#
# The native tools in $(ALCYON)/bin and the original ones in $(ALCYON)/orig
# generate identical objects here -- text, data, relocations and symbol tables
# all match, in every module.  `make compare` checks this.
# c068 and c168 must always come from the same chain -- see that folder's
# README, and FINDINGS.md.

# The toolchain lives in this tree, so a clone builds without further setup.
# Override on the command line or from the environment if you keep it elsewhere:
#   make ALCYON=/path/to/toolchain
ALCYON      ?= $(CURDIR)/toolchain
HATARI_MCP  ?= /Users/sarnau/Downloads/Hatari/hatari-mcp
SRC    := $(CURDIR)/command
TOOLS  := $(CURDIR)/tools
BUILD  := $(CURDIR)/build
PRG    := $(CURDIR)/../Omega Game Code/AUTO/COMMAND.PRG
OPRG   := $(CURDIR)/../Omega Game Code/OMEGA.PRG

ASFLAGS =
# The (sp) argument slot is a per-module property, so -s is set per module
# below rather than here: in COMMAND.PRG exactly cmd2 carries a slot, and cmd1
# and cmd3 do not.  -s says "this module has none".  The corpus is compiled
# without it and so keeps the kit's behaviour of always reserving one.
S       =
# CP: flags for c068 alone; S goes to both it and c168.
CP      =
CFLAGS  = $(S) $(CP)
CG      = -p -b -r -k
CGFLAGS = $(S) $(CG)
# Likewise, Origin's revision zeroed a data register with move #0 where the
# kit's used clr -- 194 register clr's in the shipped library, none in the
# original binary, and the reverse in COMMAND.PRG.
OPTR    = -r
OPTX    =
OPTFLAGS = $(OPTR) $(OPTX)
# -j and -q are ours too: as68's own binary has neither.  Collecting all four
# revision flags here lets `compare` clear them in one place, so both sides of
# that comparison run as the kit's revision -- the only way the kit's own
# binaries can take part in it.
AS_J = -j
AS_Q = -q
# -k keeps a branch to the next instruction as a short branch, so pass 2 turns
# it into the nop the original has at the head of _Load's loop.  Stock as68
# deletes such a branch outright.
AS_K = -k
# -m keeps a backward branch whose displacement is exactly -128 word-sized.
# Origin's revision would not shorten one, though the encoding reaches it: of
# OMEGA.PRG's 866 short backward branches the most negative is -126, and every
# one of the seven backward branches at -128 is word-encoded, with no other
# backward displacement where a word branch would have fitted a byte.  (-127
# cannot occur -- displacements are even.)  All seven sit below 0x2f3e0, so
# this is the game code's assembler; the library cluster has no branch at that
# displacement either way and so says nothing.  bsr likewise gives no evidence,
# and the jsr arm is left alone.  No module registered so far has such a
# branch, so the flag is inert today -- verified, not assumed: every one of the
# 104 objects builds byte-identical with it on.
AS_M = -m
ifdef EMULATED
  CC = cd $(HATARI_MCP) && ASFLAGS="$(ASFLAGS)" CFLAGS="$(CFLAGS)" \
       CGFLAGS="$(CGFLAGS)" \
       OPTFLAGS="$(OPTFLAGS)" ALCYON="$(ALCYON)" \
       HATARI_MCP="$(HATARI_MCP)" uv run python $(TOOLS)/hatari_cc.py
else
  CC = ASFLAGS="$(ASFLAGS)" CFLAGS="$(CFLAGS)" CGFLAGS="$(CGFLAGS)" \
       OPTFLAGS="$(OPTFLAGS)" \
       ALCYON="$(ALCYON)" python3 $(TOOLS)/alcyon_cc.py
endif

HEADERS = $(SRC)/osbind.h $(SRC)/basepage.h
OBJS    = $(BUILD)/crunts1.o $(BUILD)/cmd1.o $(BUILD)/initar.o \
          $(BUILD)/cmd3.o $(BUILD)/cmd2.o
GROUND  = $(BUILD)/target/manifest.json

TOOLSRC   := $(ALCYON)/src
TOOLDIRS  := as cgen cpp link68 optimize parser util
NATIVE     = as/as68 cgen/c168 cpp/cp68 link68/link68 link68/relmod \
             optimize/optimize parser/c068 util/ar68
# These are 1980s sources built by a 2020s clang: implicit declarations and
# loose pointer conversions are errors now, and were not then.
HOSTWARN  := -w -Wno-error=implicit-function-declaration \
             -Wno-error=int-conversion -Wno-error=incompatible-pointer-types

.PHONY: all verify compare corpus omega names omega-prg clean toolchain tools tools-clean
# COMMAND.PRG's check, then the whole of OMEGA.PRG linked and compared
# byte for byte (omega-prg runs names first, which builds every module).
all: verify omega-prg

# Fail early and clearly if the toolchain folder is not where we think.
toolchain:
	@test -x "$(ALCYON)/bin/c168" || { \
	   echo "no Alcyon toolchain at $(ALCYON)"; \
	   echo "pass one with: make ALCYON=/path/to/toolchain"; exit 1; }

# Ground truth, sliced out of the original at its own symbol boundaries.
$(GROUND): $(TOOLS)/extract_target.py
	@mkdir -p $(BUILD)
	@python3 $(TOOLS)/extract_target.py "$(PRG)" $(BUILD)/target >/dev/null
	@echo "ground truth extracted from COMMAND.PRG"

# Hand-written runtime.  -n because the original's beq at 0x14 is word-sized.
$(BUILD)/crunts1.o: ASFLAGS := -n
$(BUILD)/crunts1.o: $(SRC)/crunts1.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# -j keeps jsr from becoming bsr, which the original never does here, while
# still letting as68 shorten conditional branches.  -n would do both.
$(BUILD)/cmd1.o: S := -s
$(BUILD)/cmd1.o: ASFLAGS := $(AS_J) $(AS_Q) $(AS_K)
$(BUILD)/cmd1.o: $(SRC)/cmd1.c $(HEADERS) | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# __initar is a bare rts in the original, which no C function produces.  Its own
# module is also what places it between _main and _Load.
$(BUILD)/initar.o: ASFLAGS := -n
$(BUILD)/initar.o: $(SRC)/initar.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# The loader.  -j for the same reason as cmd1: Load's recursive call is a jsr,
# but its conditional branches are short in the original.
$(BUILD)/cmd3.o: S := -s
$(BUILD)/cmd3.o: ASFLAGS := $(AS_J) $(AS_Q) $(AS_K)
$(BUILD)/cmd3.o: $(SRC)/cmd3.c $(HEADERS) | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# No -n: this is the module whose two calls to PTPut are bsr.s in the original.
$(BUILD)/cmd2.o: $(SRC)/cmd2.c $(SRC)/osbind.h | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# Link the modules into a GEMDOS executable.  SYMBOLS keeps the symbol table,
# which is 378 of the original's 1080 bytes.  LOCALS would also emit the "~"
# locals, but this c068 revision produces 19 of them where the original has 12,
# which overshoots -- see MISMATCHES.md.
$(BUILD)/command.prg: $(OBJS)
	@cd $(BUILD) && $(ALCYON)/bin/link68 "[SYMBOLS]" command.68k = \
	    crunts1.o,cmd1.o,initar.o,cmd3.o,cmd2.o >/dev/null
	@cd $(BUILD) && $(ALCYON)/bin/relmod command.68k command.prg >/dev/null

verify: $(GROUND) $(OBJS) $(BUILD)/command.prg
	@python3 $(TOOLS)/verify.py $(BUILD)

# OMEGA.PRG has no symbol table and a thousand functions, so it cannot be
# verified by linking and diffing the way COMMAND.PRG is.  Each module is
# located inside the original instead, matching everything the object's own
# relocation table does not mark as a fixup.  Both modules listed here are
# shared with COMMAND.PRG; see OMEGA.md.
OSRC   := $(CURDIR)/omega

# OMEGA.PRG holds two compiler revisions.  The library modules below come from
# the older, slot-bearing cluster and take the stock toolchain plus optimize -x.
# sndplay.c is the first module from the newer cluster -- game code rather than
# library -- and needs the full set of revision flags; see OMEGA.md.  The
# boundary is visible in the binary: a scratch address register feeding a load
# into d1 is a0 at every one of the 44 sites at 0x2f286 and below, and a1 at
# all five from 0x2fc42 up.
OMEGA_C    = gemdos fileio string strsearch parse doprint minmax mem \
             isalpha isupper tolower stricmp startup
OMEGA_CObj = $(patsubst %,$(BUILD)/%.o,$(OMEGA_C))
OMEGA_OBJS = $(BUILD)/crunts1.o $(BUILD)/cmd2.o $(OMEGA_CObj) \
             $(BUILD)/sndplay.o $(BUILD)/path.o $(BUILD)/strfind.o \
             $(BUILD)/snddo.o $(BUILD)/fsrepl.o $(BUILD)/drvavail.o $(BUILD)/fsvalid.o \
             $(BUILD)/fsdrive.o $(BUILD)/txtres.o \
             $(BUILD)/btxres.o $(BUILD)/parsinit.o $(BUILD)/ptokinp.o \
             $(BUILD)/pvarset.o $(BUILD)/pcmdval.o $(BUILD)/plabelb.o \
             $(BUILD)/pcmdsrc.o $(BUILD)/pascnum.o \
             $(BUILD)/dlgtone.o $(BUILD)/cyberr.o $(BUILD)/pchklab.o \
             $(BUILD)/pisvlab.o $(BUILD)/plabela.o $(BUILD)/ptokniz.o \
             $(BUILD)/wrtsim.o $(BUILD)/savesim.o $(BUILD)/gtclear.o \
             $(BUILD)/cpyswap.o \
             $(BUILD)/setclip.o $(BUILD)/scrrect.o $(BUILD)/scrsave.o \
             $(BUILD)/wrtdsn.o $(BUILD)/newsim.o $(BUILD)/rdnsyn.o \
             $(BUILD)/mouse.o $(BUILD)/kbd.o $(BUILD)/unscale.o \
             $(BUILD)/cprot.o $(BUILD)/svblvec.o \
             $(BUILD)/mousvec.o $(BUILD)/mouvbl.o $(BUILD)/moudraw.o \
             $(BUILD)/mourimg.o $(BUILD)/mouschk.o $(BUILD)/mouclik.o \
             $(BUILD)/mouhide.o \
             $(BUILD)/sndoff.o $(BUILD)/sndmute.o $(BUILD)/sndfrq.o \
             $(BUILD)/timrd.o \
             $(BUILD)/sndnote.o $(BUILD)/timer.o $(BUILD)/kclick.o \
             $(BUILD)/gfxasm.o $(GRP5) $(GRP6) $(BUILD)/cpyrect.o $(BUILD)/drwmove.o $(BUILD)/scrback.o $(BUILD)/setpal.o $(BUILD)/rleplot.o $(GRP7) $(BUILD)/ldfont.o $(BUILD)/sldhit.o $(BUILD)/plnmask.o \
             $(GRP8) $(GRP9) $(GRP10) $(GRP11) $(GRP12) $(GRP13) $(GRP14) $(GRP15) $(GRP16) $(GRP17) $(GRP18) $(GRP19) $(GRP20) $(GRP21) $(GRP22) $(GRP23) $(GRP24) $(GRP25) $(GRP26) \
             $(BUILD)/ldiv.o $(BUILD)/lrem.o $(BUILD)/switch.o $(BUILD)/sldiv.o \
             $(BUILD)/lmul.o $(BUILD)/ulmul.o $(BUILD)/copyprot.o \
             $(BUILD)/sndplay2.o $(BUILD)/commons.o

$(OMEGA_CObj): CG :=
$(OMEGA_CObj): ASFLAGS :=
$(OMEGA_CObj): OPTR :=
$(OMEGA_CObj): OPTX := -x
# parse.c lays out its own bss, _ungotc and _sbufp (0x38eac..0x38eb2), with -G.
$(BUILD)/parse.o: CP := -G
# fileio.c's string literals are packed, with no .even between them (c068 -P).
$(BUILD)/fileio.o: CP := -P

# The ctype objects need three of their own: -s (no argument slot), c168 -v
# (a relational used as a value goes through Scc) and as68 -k (the nop that
# ends tolower and toupper).
CTYPE_OBJ = $(BUILD)/isalpha.o $(BUILD)/isupper.o $(BUILD)/tolower.o \
            $(BUILD)/stricmp.o
$(CTYPE_OBJ): S := -s
$(CTYPE_OBJ): CG := -v -i -b
$(CTYPE_OBJ): OPTR := -r
$(CTYPE_OBJ): ASFLAGS := -k -q

# The newer-cluster modules.  Every flag here was derived against OMEGA.PRG
# and each is off by default, so none of it reaches COMMAND.PRG or the corpus.
$(BUILD)/sndplay.o: S := -s
$(BUILD)/sndplay.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B
$(BUILD)/sndplay.o: OPTR := -r
$(BUILD)/sndplay.o: OPTX := -x
$(BUILD)/sndplay.o: ASFLAGS := -k -q

# path.c wants four more of the newer-cluster flags than sndplay happens to
# reach, and differs from it in two places that are per-module rather than
# per-cluster: optimize keeps mvi2pea (no -x), because the original pushes a
# string literal with pea, and as68 takes -j, because the calls to basename()
# and haspath() are jsr in the original rather than the bsr as68 shortens to.
$(BUILD)/path.o: S := -s
$(BUILD)/path.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H
$(BUILD)/path.o: OPTR := -r
$(BUILD)/path.o: OPTX :=
$(BUILD)/path.o: ASFLAGS := -j -k -q

# strfind.c is the first module above the copy protection.  It is the only one
# so far with register variables, which is why it needed -M (a comparison's
# destination is d0, so an operand held anywhere else moves there first) and
# why it exposed the half-implemented -s: a frame that saves registers took the
# argument slot as an extra pushed register whatever -s said.
$(BUILD)/strfind.o: S := -s
$(BUILD)/strfind.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H -M
$(BUILD)/strfind.o: OPTR := -r
$(BUILD)/strfind.o: OPTX :=
$(BUILD)/strfind.o: ASFLAGS := -j -k -q

# snd_do_playback: the C half of the sample player, reaching sndplay2.s through
# Supexec.  It wants optimize -x -a rather than path.c's plain mvi2pea: -x stops
# the two constant pushes being merged, and -a puts back the half of the fold
# the newer cluster keeps, where the operand is an address.
$(BUILD)/snddo.o: CP := -G
$(BUILD)/snddo.o: S := -s
$(BUILD)/snddo.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H -M
$(BUILD)/snddo.o: OPTR := -r
$(BUILD)/snddo.o: OPTX := -x -a
$(BUILD)/snddo.o: ASFLAGS := -j -k -q

# fs_replace_filename and its forwarder, the first of the fs_ family that runs
# from here up to path.c.  Same flags as snddo.
$(BUILD)/pascnum.o: S := -s
$(BUILD)/pascnum.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/pascnum.o: OPTR := -r
$(BUILD)/pascnum.o: OPTX := -x -a
$(BUILD)/pascnum.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/ptokniz.o: S := -s
$(BUILD)/ptokniz.o: CP := -c
$(BUILD)/ptokniz.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -M -S -O -R -I
$(BUILD)/ptokniz.o: OPTR := -r
$(BUILD)/ptokniz.o: OPTX := -x -a
$(BUILD)/ptokniz.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/plabela.o: S := -s
$(BUILD)/plabela.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/plabela.o: OPTR := -r
$(BUILD)/plabela.o: OPTX := -x -a
$(BUILD)/plabela.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/pisvlab.o: S := -s
$(BUILD)/pisvlab.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/pisvlab.o: OPTR := -r
$(BUILD)/pisvlab.o: OPTX := -x -a
$(BUILD)/pisvlab.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/pchklab.o: S := -s
$(BUILD)/pchklab.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -M -S -O -R -I
$(BUILD)/pchklab.o: OPTR := -r
$(BUILD)/pchklab.o: OPTX := -x -a
$(BUILD)/pchklab.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dlgtone.o: S := -s
$(BUILD)/dlgtone.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(BUILD)/dlgtone.o: OPTR := -r
$(BUILD)/dlgtone.o: OPTX := -x -a
$(BUILD)/dlgtone.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/cyberr.o: S := -s
$(BUILD)/cyberr.o: CP := -G
$(BUILD)/cyberr.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/cyberr.o: OPTR := -r
$(BUILD)/cyberr.o: OPTX := -x -a
$(BUILD)/cyberr.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/pcmdsrc.o: S := -s
$(BUILD)/pcmdsrc.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/pcmdsrc.o: OPTR := -r
$(BUILD)/pcmdsrc.o: OPTX := -x -a
$(BUILD)/pcmdsrc.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/pvarset.o: S := -s
$(BUILD)/pvarset.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/pvarset.o: OPTR := -r
$(BUILD)/pvarset.o: OPTX := -x -a
$(BUILD)/pvarset.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/pcmdval.o: S := -s
$(BUILD)/pcmdval.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/pcmdval.o: OPTR := -r
$(BUILD)/pcmdval.o: OPTX := -x -a
$(BUILD)/pcmdval.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/plabelb.o: S := -s
$(BUILD)/plabelb.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/plabelb.o: OPTR := -r
$(BUILD)/plabelb.o: OPTX := -x -a
$(BUILD)/plabelb.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/ptokinp.o: S := -s
$(BUILD)/ptokinp.o: CP := -c
$(BUILD)/ptokinp.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -M -S -O -R -I -Y
$(BUILD)/ptokinp.o: OPTR := -r
$(BUILD)/ptokinp.o: OPTX := -x -a
$(BUILD)/ptokinp.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/btxres.o: S := -s
$(BUILD)/btxres.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/btxres.o: OPTR := -r
$(BUILD)/btxres.o: OPTX := -x -a
$(BUILD)/btxres.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/parsinit.o: S := -s
$(BUILD)/parsinit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/parsinit.o: OPTR := -r
$(BUILD)/parsinit.o: OPTX := -x -a
$(BUILD)/parsinit.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/txtres.o: S := -s
$(BUILD)/txtres.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/txtres.o: OPTR := -r
$(BUILD)/txtres.o: OPTX := -x -a
$(BUILD)/txtres.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/fsdrive.o: S := -s
$(BUILD)/fsdrive.o: CP := -c
$(BUILD)/fsdrive.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -M -S -O -R
$(BUILD)/fsdrive.o: OPTR := -r
$(BUILD)/fsdrive.o: OPTX := -x -a
$(BUILD)/fsdrive.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/fsvalid.o: CP := -G
$(BUILD)/fsvalid.o: S := -s
$(BUILD)/fsvalid.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H -M -S -O -R -W
$(BUILD)/fsvalid.o: OPTR := -r
$(BUILD)/fsvalid.o: OPTX := -x -a
$(BUILD)/fsvalid.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/drvavail.o: S := -s
$(BUILD)/drvavail.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H -M -S -W
$(BUILD)/drvavail.o: OPTR := -r
$(BUILD)/drvavail.o: OPTX := -x -a
$(BUILD)/drvavail.o: ASFLAGS := -j -k -q

$(BUILD)/fsrepl.o: S := -s
$(BUILD)/fsrepl.o: CG := -p -v -i -b -k -y -z -h -C -q -u -B -E -F -G -H -M
$(BUILD)/fsrepl.o: OPTR := -r
$(BUILD)/fsrepl.o: OPTX := -x -a
$(BUILD)/fsrepl.o: ASFLAGS := -j -k -q

# Two of OMEGA.PRG's runtime helpers are Alcyon's own, and the shipped source
# assembles to the original's bytes with no flags at all.  These are NOT
# reconstructions -- they are the vendor's source, vendored here the way the
# toolchain itself is, and they are marked as such at the head of each file.
# The other four routines in that region (the switch dispatcher at 0x30a52 and
# the three argument-slot helpers -z describes) match nothing in any of the 728
# assembly sources in the Alcyon trees; they are Origin's own, reconstructed in
# switch.s, sldiv.s, lmul.s and ulmul.s.
# The copy protection.  Hand-written assembly driving the WD1772 directly, so
# there is no compiler in the loop and no flags: plain as68 -u.  1192 of its
# 1428 bytes are real source; the 236 between $2dfc6 and $2e0b2 are carried
# verbatim because the shipped bytes differ from the deobfuscated form and
# nothing assembles to them.  See the head of omega/copyprot.s.
$(BUILD)/copyprot.o: ASFLAGS :=
$(BUILD)/copyprot.o: $(OSRC)/copyprot.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# The YM2149 playback loop, also hand-written: it uses movep, which no C
# compiler here emits.  Its caller snd_do_playback just above it is ordinary
# C, so the two are separate objects.  Generated by tools/rdis.py.
# The sound and timer layer below the mouse driver, at 0x2ae5c.  Three of the
# four names were already fixed by callers: snd_keyclick_off and snd_mute_all
# by sndplay.c, sndfrq and timrd by dlgtone.c.
#
# sndfrq drops -q.  For const + expr the original loads the constant into a
# register first; folding it (chan * 2 + 128) gives addi.w and is six bytes
# short, and keeping -q with the constant on the left inverts the order again.
# It also shows -P's arithmetic-only rule inside one function: the promoted
# chan byte goes through d3 where it feeds an add.w, and stays in d1 at the
# two sites where it is shifted first.
#
# timrd's shift is a triple add, not a multiply -- t + t + t >> 3.  t * 3 >> 3
# routes through the runtime lmul and is ten bytes longer.
#
# kclick is the bottom of the group, at 0x2ad84: set_keyclick and the YM
# register write the rest of the family calls, plus the Supexec callback that
# pokes conterm and the mixer reset beside snd_all_off.  It takes the group's
# flags unchanged -- -W is inert here, because every byte it pushes is a
# variable and promotes through d0/ext.w whatever -W says.
GRP4 = $(BUILD)/sndoff.o $(BUILD)/sndmute.o $(BUILD)/sndfrq.o $(BUILD)/timrd.o \
       $(BUILD)/sndnote.o $(BUILD)/timer.o $(BUILD)/kclick.o
$(GRP4): S := -s
$(GRP4): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/sndmute.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/sndfrq.o:  CG := -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -P
$(BUILD)/kclick.o:  CP := -G
$(GRP4): OPTR := -r
$(GRP4): OPTX := -x -a
$(GRP4): ASFLAGS := -j -k -q -r $(AS_M)

# The mouse driver proper, at 0x2b4a6.  mousvec is the IKBD packet handler and
# takes -c: its packet byte lives at -1, so link a6,#-2.  moudraw is the first
# module to need -P -- gmouse[0] and gmouse[1] are promoted memory bytes
# feeding a +, and the original puts them in d3 -- and it pins -W with its own
# control, the same third argument being (BYTE)-1 at one call and a plain 0 at
# the other.  mourimg needs -Q for a ?: passed straight as an argument.
GRP3 = $(BUILD)/mousvec.o $(BUILD)/mouvbl.o $(BUILD)/moudraw.o \
       $(BUILD)/mourimg.o $(BUILD)/mouschk.o $(BUILD)/mouclik.o \
       $(BUILD)/mouhide.o
$(GRP3): S := -s
$(GRP3): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/mousvec.o: CP := -c
$(BUILD)/moudraw.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P -W
$(BUILD)/mourimg.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q
# -K here is the register-variable form: cmpi.w #15,d6, which the original
# writes 19 times against d4..d7 and cmp not once outside copyprot.s.
$(BUILD)/mouhide.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(GRP3): OPTR := -r
$(GRP3): OPTX := -x -a
$(GRP3): ASFLAGS := -j -k -q -r $(AS_M)

# The mouse, keyboard and coordinate group at 0x2bb5e, still working down.
# mouse needs -M for the reload after an in-place subq, and -J so an indirect
# compare renders in place: cmp.w against an (An) form stands at 39 sites in
# the image against 5 for the load-then-compare shape.  cprot needs -K, whose
# long-width rows this group added -- the only two genuine cmpi.l #imm,Dn in
# the whole binary are its own.  svblvec works the VBL queue address up in a
# data register (-U) and reloads its loop counter rather than reusing the
# flags subq left (-M).
GRP2 = $(BUILD)/mouse.o $(BUILD)/kbd.o $(BUILD)/unscale.o \
       $(BUILD)/cprot.o $(BUILD)/svblvec.o
$(GRP2): S := -s
$(GRP2): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/mouse.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -J
$(BUILD)/cprot.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(BUILD)/svblvec.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -M
$(GRP2): OPTR := -r
$(GRP2): OPTX := -x -a
$(GRP2): ASFLAGS := -j -k -q -r $(AS_M)

# The screen-clipping and design-file group at 0x2c290, working down from
# 0x2c9c8.  setclip needs -X and drops -v: a word compare whose right operand
# is a call keeps the result in a register, which stands at nine sites in the
# image against none for the stack form, and the module has no relational used
# as a value for -v to act on.
GRP1 = $(BUILD)/setclip.o $(BUILD)/scrrect.o $(BUILD)/scrsave.o \
       $(BUILD)/wrtdsn.o $(BUILD)/newsim.o $(BUILD)/rdnsyn.o
$(GRP1): S := -s
$(GRP1): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/setclip.o: CG := -p -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X
$(BUILD)/wrtdsn.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@memofs
$(BUILD)/newsim.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(GRP1): OPTR := -r
$(GRP1): OPTX := -x -a
$(GRP1): ASFLAGS := -j -k -q -r $(AS_M)

# The .SIM save group at 0x2c9c8.  savesim is the module that needed -U: an
# address that has to be added up is worked out in a data register and moved
# across, and a compound assignment keeps its right operand in a register
# rather than spilling it -- there is no <op>.w (sp)+,Dn in the whole image.
$(BUILD)/wrtsim.o $(BUILD)/gtclear.o $(BUILD)/cpyswap.o $(BUILD)/savesim.o: S := -s
$(BUILD)/wrtsim.o $(BUILD)/gtclear.o $(BUILD)/cpyswap.o $(BUILD)/savesim.o: \
	CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/savesim.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -U -@memofs
$(BUILD)/wrtsim.o $(BUILD)/gtclear.o $(BUILD)/cpyswap.o $(BUILD)/savesim.o: OPTR := -r
$(BUILD)/wrtsim.o $(BUILD)/gtclear.o $(BUILD)/cpyswap.o $(BUILD)/savesim.o: OPTX := -x -a
$(BUILD)/wrtsim.o $(BUILD)/gtclear.o $(BUILD)/cpyswap.o $(BUILD)/savesim.o: \
	ASFLAGS := -j -k -q -r $(AS_M)

# The screen-page and geometry group at 0x29d5e, working down from gfxasm.s.
# scrflip exchanges the two page pointers through Setscreen, scrcopy seeds the
# hidden page from the visible one and scrdiss dissolves it back through
# gfxasm.s's dissolv; scrsize, scrwide and numplan are the mode accessors and
# drwaddr the pair that read the drawing address.  All seven take the group
# baseline unchanged -- the first modules in several rounds to need no flag of
# their own.
#
# The three screen globals are named for what the init at 0x28e46 actually
# does: it calls xbios(3), which is Logbase and not Physbase, so 0x39270 is
# the page being drawn into (scrdraw), 0x3afd4 the other one 32K below
# (scralt), and 0x36fbc the flag saying which of the two is on display
# (scrshow).
GRP5 = $(BUILD)/scrflip.o $(BUILD)/scrcopy.o $(BUILD)/scrdiss.o \
       $(BUILD)/scrsize.o $(BUILD)/scrwide.o $(BUILD)/numplan.o \
       $(BUILD)/drwaddr.o
$(GRP5): S := -s
$(GRP5): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP5): OPTR := -r
$(GRP5): OPTX := -x -a
$(GRP5): ASFLAGS := -j -k -q -r $(AS_M)

# The rectangle primitives at 0x2a1da, the C layer directly above gfxasm.s.
# All three want -M for the ordered loop tails and -Z, the new c168 flag:
# rcgen splits `reg = A op B' into `reg = A; reg op= B', and Origin's revision
# keeps that only where the whole right-hand side can be built in the
# destination.  It does not split into an address register -- there is no
# compiler-generated movea.l aX,aY followed by an add into aY anywhere in the
# image, only hand-written ones in gfxasm.s -- and it does not shift a
# register by itself in place, so w = w >> 1 loads, shifts and stores back.
# blkclr additionally takes -u for its own compound assignment.
GRP6 = $(BUILD)/bltread.o $(BUILD)/blkclr.o $(BUILD)/drwfill.o
$(GRP6): S := -s
$(GRP6): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Z
$(BUILD)/blkclr.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -u -Z
$(GRP6): OPTR := -r
$(GRP6): OPTX := -x -a
$(GRP6): ASFLAGS := -j -k -q -r $(AS_M)

# The raster block move at 0x29904, the module the -R flag exists for: it
# keeps four register pointers, so the shipped three-entry aregtab spills the
# last two to the frame and the movem comes out d6-d7/a3-a5 instead of the
# original's d6-d7/a2-a5.  It also wants -M, the reload after the in-place
# subq that both loop tests do.
$(BUILD)/cpyrect.o: S := -s
$(BUILD)/cpyrect.o: CP := -R
$(BUILD)/cpyrect.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M
$(BUILD)/cpyrect.o: OPTR := -r
$(BUILD)/cpyrect.o: OPTX := -x -a
$(BUILD)/cpyrect.o: ASFLAGS := -j -k -q -r $(AS_M)

# The drawing-address generator at 0x2a0e6, the module -n exists for.  It
# folds a (y,x) pair and the current screen into drawadr, picking the row and
# column arithmetic from ismono/iscolor.  -n keeps the ext.l after each
# muls.w #80/#160: canon.c retypes a widened product LONG and outextend then
# drops the widening, but the multiply is word-wide either way.  -P puts the
# promoted curplan word in the scratch register through the word-to-long row.
$(BUILD)/drwmove.o: S := -s
$(BUILD)/drwmove.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P -n
$(BUILD)/drwmove.o: OPTR := -r
$(BUILD)/drwmove.o: OPTX := -x -a
$(BUILD)/drwmove.o: ASFLAGS := -j -k -q -r $(AS_M)

# The back-buffer flag and the palette entry loader at 0x29f0c.  scrback is
# the module -1 exists for: it returns a BYTE global and the original has no
# ext.w after the load.  c068 emits the same CFORREG over a char whether the
# function is declared BYTE or WORD, so the widening is c168's and not the
# icode's; across the image 24 byte returns go without it and the 2 with it
# are WORD functions returning a char.  The flag is a digit because c168's
# letters are all spoken for.  setcolr beside it needs nothing.
$(BUILD)/scrback.o: S := -s
$(BUILD)/scrback.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -1
$(BUILD)/scrback.o: OPTR := -r
$(BUILD)/scrback.o: OPTX := -x -a
$(BUILD)/scrback.o: ASFLAGS := -j -k -q -r $(AS_M)

# The palette loader at 0x29f42, the module the ct_bopaddr guard and cteop05w
# exist for.  Its stpal[i] subscript is i*2, which canon.c rewrites into a
# shift, and ct_bopaddr's guard only knew MULT; ISWORDSHFT lets a shift match
# too, and the RIGHT arm retypes the node INT the way the indexed rows
# already do.  cteop05w is -U's indexed op= one width up: the char form was
# the only one, so a word destination became an in-place add.w d0,(a0)
# instead of the original's load, operate and store back.
#
# -Y for the byte mask on the char load, -U for both halves above, -u
# dropped.  as68 -n: both of the loop's branches are word-sized here, the
# same rule crunts1.o and initar.o take.
$(BUILD)/setpal.o: S := -s
$(BUILD)/setpal.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -U
$(BUILD)/setpal.o: OPTR := -r
$(BUILD)/setpal.o: OPTX := -x -a
$(BUILD)/setpal.o: ASFLAGS := -n

# The clipped RLE blitter at 0x2a4c8, 970 bytes and the largest single
# function reconstructed so far.  Two streams -- an opcode stream and a pixel
# stream -- with the opcode's top two bits selecting literal, repeat, masked
# or transparent, and each row walked three times: left clip, draw, then run
# out to the terminator.
#
# It wants seven of the per-module flags, which is the most of any module:
# -M for the ordered loop tails, -x because op= has no register-operand short
# form here, -2 for the byte-wide ~ on a char, -j for the char register
# variable promoted in place, -Z for the unsplit assignment to a register
# variable, -P with -3 so the promoted UWORD reaches the scratch register,
# and -4 for the deferred left promotion.
$(BUILD)/rleplot.o: S := -s
$(BUILD)/rleplot.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -x -2 -j -Z -P -3 -4
$(BUILD)/rleplot.o: OPTR := -r
$(BUILD)/rleplot.o: OPTX := -x -a
$(BUILD)/rleplot.o: ASFLAGS := -j -k -q -r $(AS_M)

# The title and startup group at 0x283aa, the first modules below the
# graphics layer.  sndload brings the seven combat effects into file groups
# 9-15; credits paints the credits screen through the resource library whose
# own error string names it -- TPallette, at 0x17a80, is spelled that way in
# the binary, which is where the T prefix on TLoad, Tdraw, Tfree and Tsetmap
# comes from; splchar draws one icon of the title sequence and clicks; opening
# runs credits then splash under a 720-tick deadline.
#
# vidinit and screxit are the two ends of the screen's life.  vidinit is
# Origin's trick for getting the stack out of the way: stkmain recurses on
# itself, 82 bytes a level, until its own address drops below Physbase-32K,
# then calls main again and Pterms, so the outer main never returns.  screxit
# puts TOS's palette and page back.
#
# credits takes -W for the widened (BYTE)-1 argument; screxit -K for the
# cmpi.w #16 closing its loop, and it must declare xbios as WORD -- with LONG
# the store index lands in d0 and clobbers the result.  vidinit drops -F: the
# pointer test is bls in the original, and -F narrows the unsigned-branch rule
# to UNSIGN, whose own comment puts the signed-pointer form above 0x2f3e0.
GRP7 = $(BUILD)/sndload.o $(BUILD)/credits.o $(BUILD)/splchar.o \
       $(BUILD)/opening.o $(BUILD)/vidinit.o $(BUILD)/screxit.o

# The tank/team roster screen at 0x25e32..0x27800, and the splash animation
# at 0x284a6.  cntteam, selupd, tnkbutn and teamsel share the screen's
# globals; the names were reconciled across the modules that found them.
GRP8 = $(BUILD)/sldpos.o $(BUILD)/slddraw.o $(BUILD)/sldset.o \
        $(BUILD)/splanim.o $(BUILD)/cntteam.o $(BUILD)/selupd.o \
        $(BUILD)/tnkbutn.o $(BUILD)/teamsel.o

# The sim setup screen, 0x24b40..0x25d52 -- the sibling of the roster screen
# above it, plus two accessors of the file selector's disk block that sit
# just below it.  Names were reconciled across the sixteen reconstructions
# that ran against this screen; 0x38f94 and 0x38f9d are two adjacent symbols,
# not one array, which is what deltank needs to shift one against the other.
GRP9 = $(BUILD)/dirpath.o $(BUILD)/dskdrv.o $(BUILD)/tkslmax.o \
       $(BUILD)/simset.o $(BUILD)/loadsim.o $(BUILD)/simdraw.o \
       $(BUILD)/simscrl.o $(BUILD)/numtnk.o $(BUILD)/simclik.o \
       $(BUILD)/deltank.o $(BUILD)/setcat.o $(BUILD)/lsttitl.o \
       $(BUILD)/fixmenu.o

# The printer/report writer at 0x23ef0..0x246be and the file selector's disk
# block methods at 0x246ee..0x24b40 -- two modules, not one.  The block is a
# 212-byte object at 0x36bf8: a word count, a 79-byte path at 2 and ten 13-byte
# entries at 81.  dskadd and dskpop are its push and pop, and all ten of its
# methods are byte-identical.
GRP10 = $(BUILD)/endpage.o $(BUILD)/prnwait.o $(BUILD)/prnt.o \
        $(BUILD)/ctrline.o $(BUILD)/skip.o $(BUILD)/prhead.o \
        $(BUILD)/prtline.o $(BUILD)/dskpop.o $(BUILD)/dskadd.o \
        $(BUILD)/dksplit.o $(BUILD)/dskcurr.o $(BUILD)/setdrv.o \
        $(BUILD)/dirscan.o $(BUILD)/dskok.o $(BUILD)/dsknum.o \
        $(BUILD)/rdsim.o

# The UI/panel and printer modules at 0x23b68..0x23ef0, the slider drag at
# 0x27aa8, and four screen primitives that earlier rounds stepped past:
# scrinit (the inverse of screxit), fillrec (which a dozen modules call), and
# the byte-stepping blit pair bltbcpy/bltbmsk with the pattern fill drwpat.
GRP11 = $(BUILD)/msgwait.o $(BUILD)/msgbox6.o $(BUILD)/bigwait.o \
        $(BUILD)/prnask.o $(BUILD)/drawbox.o $(BUILD)/prnopen.o \
        $(BUILD)/prnclos.o $(BUILD)/slddrag.o $(BUILD)/scrinit.o \
        $(BUILD)/fillrec.o $(BUILD)/drwpat.o $(BUILD)/bltbcpy.o \
        $(BUILD)/bltbmsk.o
GRP12 = $(BUILD)/drwchar.o $(BUILD)/scrlrec.o

# The menu system at 0x22d52..0x23b68, reached downward from the panel group.
# The bar, the drop-down, the line painter every one of them draws through,
# and the keystroke matcher.  mnurun is dead code the linker kept because it
# shares the module with routines that are used -- nothing calls it and its
# address is stored nowhere -- but it is the whole menu interaction written
# out in one place, which is what settled the names for its neighbours.
# The menu module proper, 0x22066..0x22d52, plus three neighbours the block
# turned out to contain: mapblnk and mapcell belong to the orbital-map and
# battle-map modules above it, drwstrt and fldocc to the position editor and
# the battlefield grid.  The menu module itself begins at mnunew.
# The battle screen and its tactical map, 0x21110..0x22066: the 64x64
# battlefield grid, the tank mover and stepper, the two map surfaces (colour
# blips and terrain characters) and the .FLD loader.  Four modules, not one --
# mapset/rdfld/ldfld at 0x21d16..0x21dee compile as a single 216-byte object
# and are very likely one source file, kept separate here pending evidence.
# The battlefield engine, 0x20518..0x21110: the grid's own geometry and the
# routines that read, paint and repaint one square, plus the shot animation.
# The data layout says this is one large source file, not one per function --
# the "Bad Shot" literal sits 100 bytes past where a file holding only
# tnkfire would put it, and those bytes are the intervening tables, which
# places sndfx (0x20080), tnkfire and fldstep (0x21a3c) together.
# The viewport primitives, 0x2037a..0x20518 -- the small routines the whole
# battlefield engine is built on.  drwshow and drwbeg are a matched pair
# (present the frame / start drawing off-screen) and compile as one 70-byte
# object at 0x2044a with -W; kept as two files pending firmer evidence, the
# same way mapset/rdfld/ldfld are.
# The option word and the sound/state layer, 0x1fffc..0x2037a.  optchk and
# optset are the corpus's most-called pair (22 and 24 sites); optchk ands the
# mask and compares the product back against it, so a multi-bit query means
# "all of them" -- every live call passes a single bit, so the distinction
# shows only in the instructions.  sndfx (0x20080, 490 bytes) is NOT here: it
# is instruction-perfect but word-encodes one forward branch.
# Two large screens from 0x1f424..0x1fffc: the employee evaluation form and
# the printed simulation report.  promo is the largest module reconstructed
# so far -- 1402 bytes of text and 652 of data.  The third function in that
# block, mainmnu (0x1f424, 606 bytes), is instruction-perfect but word-encodes
# ten forward branches and is not here.
# Round M -- the file/setup layer at 0x1e4b2..0x1f424, the routines that build
# a battle and read one back off disc.  Six of the eight functions in the
# region are here; the other two, neweval (0x1ed90, 646 bytes) and resume
# (0x1f268, 444 bytes), are instruction-perfect but word-encode five forward
# branches each and wait on that.
#
# 0x36f2a, 0x390b2, 0x39230 and 0x39234 were named four different ways by the
# four agents that met them.  They are tnkfnd, mempool and tnkptr -- rdbatl's
# set, because rdbatl found the write twin at 0x67b4 and could derive the
# layout rather than infer it.  0x39234 is tnkptr[1]: the block ends are
# written (&tnkptr[1])[t], and -9 folds the +4 into the lea as the image has
# it (tnkptr[t + 1] would add the 1 to the index instead).  varofs and
# (&varofs[1])[v] in varshow.c are the same shape.
# Round N -- 0x1d92e..0x1e4b2, the main office screen and the tank loaders.
# Nine functions in six modules, and the region is covered end to end.  Two of
# the six are merges the agents predicted from the data rather than the text:
# clprec sits directly above drwline and all twelve references to it come from
# drwline, and mainscr's string literals run into prtnews' without a gap and
# out the other side into ldtnk's.  Both were confirmed by building the halves
# as one file: 1140 and 886 bytes, nothing masked.
#
# First round since the branch-width problem was identified that adds nothing
# to the blocked list.
# Round O -- 0x1d1c0..0x1d92e, the tank-program editor's button panel.
# The But prefix is the binary's own: 0x1cfc0 reports "ButCatWord: Too Long"
# (0x33042) against itself, the way EdBuffSwap, EdDisplay and FCLoad name
# themselves elsewhere in .data.
#
# The globals split two ways and three agents proposed each name at least
# twice, so they are unified here: syn* is the NEW_SYN.DAT record being
# walked -- synptr 0x392a2 into its token run, synend 0x36f24 one past it,
# syntype 0x3927e its type byte -- and but* is the button panel's own state
# -- butword 0x36f22 the instruction being assembled, butwid 0x3927c the
# widest label, titlbuf 0x39282 the title line.
# Round Q -- 0x1c120..0x1c9f6, below the button panel.  Mostly very small
# functions: at 14 to 24 bytes the masked comparison matches almost anything of
# the same shape, so each module records its own skeleton-scan counts.
# Round R -- 0x1b3b4..0x1c120, the cybertank interpreter's opcode handlers.
# Modules unblocked by as68 -c, the case-label freeze.  These waited on the
# forward-branch-width problem for many rounds; -c puts every one at the right
# size and mnuqry and mainmnu fall out exact.
# Round S -- 0x1ae46..0x1b366, the movement and scanner opcodes.  Names come
# from tools/opcodes.py, not from coinage.
GRP26 = $(BUILD)/ifnot.o $(BUILD)/ifops.o $(BUILD)/shlddwn.o $(BUILD)/ifrange.o $(BUILD)/ifscan.o $(BUILD)/launscn.o $(BUILD)/lokscan.o $(BUILD)/asgops.o $(BUILD)/jamscan.o $(BUILD)/rotface.o $(BUILD)/scnfor.o $(BUILD)/repair.o \
        $(BUILD)/movshld.o $(BUILD)/ifkey.o $(BUILD)/rotscn.o \
        $(BUILD)/repops.o \
        $(BUILD)/ifobstr.o \
        $(BUILD)/ifobj.o $(BUILD)/simthen.o $(BUILD)/fireops.o $(BUILD)/branch.o \
        $(BUILD)/authscr.o $(BUILD)/prserr.o $(BUILD)/terscr.o $(BUILD)/tedctl.o $(BUILD)/tefile.o $(BUILD)/temode.o $(BUILD)/teblock.o $(BUILD)/tepalpk.o $(BUILD)/tmlist.o $(BUILD)/splash.o $(BUILD)/seltank.o $(BUILD)/fldbar.o $(BUILD)/fldbutn.o $(BUILD)/simmenu.o $(BUILD)/pfindtok.o $(BUILD)/wrtsym.o $(BUILD)/btxtext.o $(BUILD)/lstdraw.o $(BUILD)/teamkey.o $(BUILD)/mnuproc.o $(BUILD)/omega.o $(BUILD)/fileact.o $(BUILD)/invget.o $(BUILD)/chksave.o $(BUILD)/mnuset.o $(BUILD)/dlgnul.o $(BUILD)/tdrawn.o $(BUILD)/mouplot.o $(BUILD)/mouinit.o $(BUILD)/keyget.o $(BUILD)/scalrel.o $(BUILD)/tepalet.o $(BUILD)/terundo.o $(BUILD)/txtpane.o $(BUILD)/txtrule.o $(BUILD)/grpmem.o $(BUILD)/grpwcb.o $(BUILD)/grpkill.o $(BUILD)/runsim.o $(BUILD)/batmenu.o $(BUILD)/pgstep.o $(BUILD)/simchar.o $(BUILD)/rdscan.o $(BUILD)/setbatl.o $(BUILD)/statdrw.o $(BUILD)/rstbatl.o $(BUILD)/ptokstr.o $(BUILD)/plabref.o $(BUILD)/pargs.o $(BUILD)/pstep.o $(BUILD)/plabfix.o $(BUILD)/pline.o $(BUILD)/btlscr.o $(BUILD)/btllist.o $(BUILD)/dsgscr.o $(BUILD)/edcmds.o $(BUILD)/dsnprnt.o $(BUILD)/menucmd.o $(BUILD)/chasscr.o $(BUILD)/dsnpage.o $(BUILD)/dsnpick.o $(BUILD)/shwcode.o $(BUILD)/varshow.o $(BUILD)/numedit.o $(BUILD)/varproc.o $(BUILD)/dlgproc.o $(BUILD)/dlgbtn.o $(BUILD)/dlgradio.o $(BUILD)/dlglist.o $(BUILD)/dlgpoll.o $(BUILD)/dupmode.o $(BUILD)/dupgo.o $(BUILD)/dupscr.o $(BUILD)/butpanl.o $(BUILD)/srchdlg.o $(BUILD)/edsrdlg.o $(BUILD)/edtloop.o $(BUILD)/editscr.o $(BUILD)/edinsdel.o $(BUILD)/edsel.o $(BUILD)/eddisp.o $(BUILD)/edmarks.o $(BUILD)/edshow.o $(BUILD)/edarea.o $(BUILD)/eddrwln.o $(BUILD)/edwin.o $(BUILD)/edcursor.o $(BUILD)/edbswap.o $(BUILD)/logdlg.o $(BUILD)/iddisk.o $(BUILD)/imprint.o $(BUILD)/scanner.o $(BUILD)/retscan.o $(BUILD)/idinfo.o $(BUILD)/login.o $(BUILD)/fsinit.o $(BUILD)/fspane.o $(BUILD)/catclik.o $(BUILD)/fsdisk.o $(BUILD)/tnkpane.o $(BUILD)/fsstep.o $(BUILD)/filesel.o $(BUILD)/savechg.o $(BUILD)/kbwait.o $(BUILD)/rand.o $(BUILD)/txtprnt.o $(BUILD)/prntat.o $(BUILD)/sndidle.o $(BUILD)/tlib.o $(BUILD)/thuffrd.o $(BUILD)/tlbread.o $(BUILD)/tload.o $(BUILD)/tsave.o $(BUILD)/trender.o $(BUILD)/tplane.o $(BUILD)/tdraw.o $(BUILD)/tblit.o $(BUILD)/trect.o $(BUILD)/tfill.o $(BUILD)/tmouse.o $(BUILD)/posset.o $(BUILD)/operand.o $(BUILD)/usefuel.o $(BUILD)/cansee.o $(BUILD)/oprot.o $(BUILD)/doscan.o $(BUILD)/dofire.o

GRP25 = $(BUILD)/mnuqry.o $(BUILD)/mainmnu.o $(BUILD)/sndfx.o \
        $(BUILD)/prncovr.o

GRP24 = $(BUILD)/clrdest.o $(BUILD)/tnkdist.o $(BUILD)/comlink.o \
        $(BUILD)/simkill.o $(BUILD)/turntnk.o $(BUILD)/trnface.o \
        $(BUILD)/scnlock.o $(BUILD)/tnkmove.o

GRP23 = $(BUILD)/wrtstat.o $(BUILD)/msinput.o $(BUILD)/simctl.o \
        $(BUILD)/endbatl.o $(BUILD)/simval.o $(BUILD)/neweval.o \
        $(BUILD)/batlset.o $(BUILD)/simexec.o

GRP22 = $(BUILD)/synkind.o $(BUILD)/butskip.o $(BUILD)/butmaxl.o \
        $(BUILD)/butsub.o $(BUILD)/buttitle.o $(BUILD)/butenter.o \
        $(BUILD)/butgetwd.o $(BUILD)/buttop.o $(BUILD)/butnext.o \
        $(BUILD)/butinit.o $(BUILD)/butcatwd.o $(BUILD)/butdigit.o \
        $(BUILD)/butadd.o $(BUILD)/butlevl.o $(BUILD)/butback.o \
        $(BUILD)/butpick.o

GRP21 = $(BUILD)/curpane.o $(BUILD)/drwline.o $(BUILD)/mainscr.o \
        $(BUILD)/rdsim2.o $(BUILD)/rdsym.o $(BUILD)/ldtnk.o

GRP20 = $(BUILD)/rdtnk.o $(BUILD)/simid.o $(BUILD)/simstrt.o \
        $(BUILD)/opensim.o $(BUILD)/crdok.o $(BUILD)/rdbatl.o \
        $(BUILD)/resume.o

GRP19 = $(BUILD)/promo.o $(BUILD)/prnsim.o

GRP18 = $(BUILD)/tnkcur.o $(BUILD)/sndfree.o $(BUILD)/optinit.o \
        $(BUILD)/dspmode.o $(BUILD)/rdstat.o $(BUILD)/optset.o \
        $(BUILD)/optchk.o $(BUILD)/clrtnks.o

GRP17 = $(BUILD)/inview.o $(BUILD)/fldrc.o $(BUILD)/onmap.o \
        $(BUILD)/fldclr.o $(BUILD)/drwshow.o $(BUILD)/vwtop.o \
        $(BUILD)/vwleft.o $(BUILD)/drwbeg.o

GRP16 = $(BUILD)/tnkfire.o $(BUILD)/drwfld.o $(BUILD)/tnkturn.o \
        $(BUILD)/fldrdw.o $(BUILD)/tnkrot.o $(BUILD)/fldset.o \
        $(BUILD)/drwshot.o $(BUILD)/fldrdp.o $(BUILD)/dirstep.o \
        $(BUILD)/tnkat.o $(BUILD)/flddir.o $(BUILD)/fldmark.o \
        $(BUILD)/fldin.o $(BUILD)/fldxy.o $(BUILD)/fldvis.o \
        $(BUILD)/delay.o

GRP15 = $(BUILD)/tnkstep.o $(BUILD)/mapdraw.o $(BUILD)/tnkmov.o \
        $(BUILD)/explode.o $(BUILD)/fldrnd.o $(BUILD)/fldok.o \
        $(BUILD)/drwtank.o $(BUILD)/fldstep.o $(BUILD)/drwblip.o \
        $(BUILD)/drwdisp.o $(BUILD)/drwstep.o $(BUILD)/ldfld.o \
        $(BUILD)/drwtnks.o $(BUILD)/shwtank.o $(BUILD)/mapset.o \
        $(BUILD)/rdfld.o

GRP14 = $(BUILD)/mnubtrk.o $(BUILD)/mnudraw.o $(BUILD)/mnuhit.o \
        $(BUILD)/mnuadd.o $(BUILD)/mapblnk.o $(BUILD)/mapcell.o \
        $(BUILD)/mnubdrw.o $(BUILD)/drwstrt.o $(BUILD)/mnuitem.o \
        $(BUILD)/mnubkey.o $(BUILD)/mnuitms.o $(BUILD)/fldocc.o \
        $(BUILD)/mnusel.o $(BUILD)/mnunew.o

GRP13 = $(BUILD)/mnuline.o $(BUILD)/mnutrak.o $(BUILD)/pnltitl.o \
        $(BUILD)/mnurun.o $(BUILD)/mnuwid.o $(BUILD)/mnukey.o \
        $(BUILD)/msgbox.o $(BUILD)/mnubar.o $(BUILD)/dokey.o \
        $(BUILD)/selmark.o $(BUILD)/ctrtext.o $(BUILD)/hilite.o \
        $(BUILD)/dohook.o $(BUILD)/setidle.o
$(GRP7): S := -s
$(GRP7): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/credits.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/screxit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(BUILD)/vidinit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -G -H -S -O -R -I
$(GRP7): OPTR := -r
$(GRP7): OPTX := -x -a
$(GRP7): ASFLAGS := -j -k -q -r $(AS_M)

# The OMEGA.FON loader at 0x290c4.  The font is 128 glyphs of sixteen bytes,
# read as 1536 then 512; fontext records whether the upper 32 were there, and
# the plotter at 0x29172 consults it for every code below 32.
#
# This is the module that needed the Wflag/vnoextw guard: it pushes (BYTE)-1
# to addext, which -W widens, and returns (BYTE)-1 from its own callback,
# which -1 does not.  c068 emits the same icode for both, so only the cookie
# tells them apart.  -K is the cmpi.w at the two Fread checks.
$(BUILD)/ldfont.o: S := -s
$(BUILD)/ldfont.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -W -1
$(BUILD)/ldfont.o: OPTR := -r
$(BUILD)/ldfont.o: OPTX := -x -a
$(BUILD)/ldfont.o: ASFLAGS := -j -k -q -r $(AS_M)

# The slider's press-and-hold tracker at 0x277fc, the first of the widget
# family below the graphics layer.  Every part that repeats while the button
# is held comes here: the arrows pass the image they were drawn with, the
# trough halves pass -1 and a step of +/-2.  A trough half also pulls the edge
# the thumb approaches in to the thumb's new pixel on every repeat, so the
# part stops once the thumb reaches the pointer.
#
# -7 is the flag this module exists for: sb - sliders is a pointer difference,
# which the parser types LONG, and the quotient of divs.w #32 was being
# widened back to long only for the (WORD) cast to throw it away.  Ten such
# differences in the image, every one followed by move.w Dn,-(sp).  -N is the
# ?: whose (BYTE)-1 arm must agree with its int sibling, -1 the byte return,
# and c068 -c puts in and hit at -19 and -20, one byte apart.
$(BUILD)/sldhit.o: S := -s
$(BUILD)/sldhit.o: CP := -c
$(BUILD)/sldhit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -N -1 -7
$(BUILD)/sldhit.o: OPTR := -r
$(BUILD)/sldhit.o: OPTX := -x -a
$(BUILD)/sldhit.o: ASFLAGS := -j -k -q -r $(AS_M)

# One bit plane's and-mask and xor-value at 0x295c4, and the module -8 exists
# for.  The glyph plotter draws a two-colour pattern a plane at a time; this
# reduces one plane to (pattern & *mask) ^ *xorv.  When the plane's two colour
# bits agree the plane is solid -- mask 0, the xor carries the bit -- and when
# they differ the plane is the pattern itself.
#
# -8 evaluates an assignment's right side in its destination register rather
# than in d0 with a copy across, which also means rcgen must not split the
# assignment first: once the tree is an EQOP there is no assignment left to
# adopt, so the suppression and the adoption are one flag.  It is what lets
# `colors = colors & plane' be written in that order -- without it the
# operands have to be swapped to block the split, and come out swapped.
$(BUILD)/plnmask.o: S := -s
$(BUILD)/plnmask.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -j -M -8
$(BUILD)/plnmask.o: OPTR := -r
$(BUILD)/plnmask.o: OPTX := -x -a
$(BUILD)/plnmask.o: ASFLAGS := -j -k -q -r $(AS_M)

# -0: lmul and ldiv with a word right operand push the long left first
# and take the -z slot return; -6 folds the indirect member.  No -E.
$(BUILD)/sldpos.o: S := -s
$(BUILD)/sldpos.o: CG := -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -6 -0
$(BUILD)/sldpos.o: OPTR := -r
$(BUILD)/sldpos.o: OPTX := -x -a
$(BUILD)/sldpos.o: ASFLAGS := -j -k -q -r $(AS_M)

# -6 for the indirect member folds, -K for the cmpi.  Not -q: the
# right operand does not go first here.
$(BUILD)/slddraw.o: S := -s
$(BUILD)/slddraw.o: CG := -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -6 -K
$(BUILD)/slddraw.o: OPTR := -r
$(BUILD)/slddraw.o: OPTX := -x -a
$(BUILD)/slddraw.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/sldset.o: S := -s
$(BUILD)/sldset.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -J -Q
$(BUILD)/sldset.o: OPTR := -r
$(BUILD)/sldset.o: OPTX := -x -a
$(BUILD)/sldset.o: ASFLAGS := -j -k -q -r $(AS_M)

# -9 lets the static's address fold with the constant when the result
# is an index base; -Q pushes the ?: once; -K gives the cmpi.  Not -q.
$(BUILD)/splanim.o: S := -s
$(BUILD)/splanim.o: CG := -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -9 -Q -K
$(BUILD)/splanim.o: OPTR := -r
$(BUILD)/splanim.o: OPTX := -x -a
$(BUILD)/splanim.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/cntteam.o: S := -s
$(BUILD)/cntteam.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memofs
$(BUILD)/cntteam.o: OPTR := -r
$(BUILD)/cntteam.o: OPTX := -x -a
$(BUILD)/cntteam.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/selupd.o: S := -s
$(BUILD)/selupd.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -M -Q
$(BUILD)/selupd.o: OPTR := -r
$(BUILD)/selupd.o: OPTX := -x -a
$(BUILD)/selupd.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@cmpidx compares an indexed element in place.  as68 without -r: the
# break at 0x26bc4 only stays word if the shortening pass runs once.
$(BUILD)/tnkbutn.o: S := -s
$(BUILD)/tnkbutn.o: CP := -Z
$(BUILD)/tnkbutn.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -J -Q -@cmpidx -@memofs
$(BUILD)/tnkbutn.o: OPTR := -r
$(BUILD)/tnkbutn.o: OPTX := -x -a
$(BUILD)/tnkbutn.o: ASFLAGS := -j -k -q

# -@pea: the one lea/pea of a static plus a displacement in the whole
# image, at 0x25f6e -- the 38th argument of the first dlgadd.
$(BUILD)/teamsel.o: S := -s
$(BUILD)/teamsel.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@pea
$(BUILD)/teamsel.o: OPTR := -r
$(BUILD)/teamsel.o: OPTX := -x -a
$(BUILD)/teamsel.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@peaptr: pea d(An) off a pointer variable.  This function is not the
# head of a module -- the accessors either side of it are methods on the
# same file-selector block, which runs from at or below 0x246ee.
$(BUILD)/dirpath.o: S := -s
$(BUILD)/dirpath.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@peaptr
$(BUILD)/dirpath.o: OPTR := -r
$(BUILD)/dirpath.o: OPTX := -x -a
$(BUILD)/dirpath.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@leaidx: a member array keeps its own base lea.  The image has the
# shape at 0x185e6, 0x18614, 0x18648 and here; a plain pointer subscript
# still folds, so the rule is about member arrays only.
$(BUILD)/dskdrv.o: S := -s
$(BUILD)/dskdrv.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx
$(BUILD)/dskdrv.o: OPTR := -r
$(BUILD)/dskdrv.o: OPTX := -x -a
$(BUILD)/dskdrv.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/tkslmax.o: S := -s
$(BUILD)/tkslmax.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M
$(BUILD)/tkslmax.o: OPTR := -r
$(BUILD)/tkslmax.o: OPTX := -x -a
$(BUILD)/tkslmax.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/simset.o: S := -s
$(BUILD)/simset.o: CP := -G
$(BUILD)/simset.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@memofs
$(BUILD)/simset.o: OPTR := -r
$(BUILD)/simset.o: OPTX := -x -a
$(BUILD)/simset.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@idxstore reaches the compound assignment tkteams[i] &= 15.  Without it
# stock c168 emits a move.w into an address register, which as68 rejects.
$(BUILD)/loadsim.o: S := -s
$(BUILD)/loadsim.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idxstore -@memofs
$(BUILD)/loadsim.o: OPTR := -r
$(BUILD)/loadsim.o: OPTX := -x -a
$(BUILD)/loadsim.o: ASFLAGS := -j -k -q -r $(AS_M)

# No -q: it would evaluate 8057 + i * 4 right operand first, and the
# original loads the constant into d0 first.  This is the module that
# showed ct_bopaddr's -q requirement was wrong -- the two rules are
# mutually exclusive inside one file.
$(BUILD)/simdraw.o: S := -s
$(BUILD)/simdraw.o: CG := -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -9 -@memofs
$(BUILD)/simdraw.o: OPTR := -r
$(BUILD)/simdraw.o: OPTX := -x -a
$(BUILD)/simdraw.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@relvh: a word relational whose right operand is a call with arithmetic
# hung off it keeps that operand in a register instead of stacking the
# left across the call.  -c puts the one BYTE local at -1, -1 drops the
# ext.w before the char return.
$(BUILD)/simscrl.o: S := -s
$(BUILD)/simscrl.o: CP := -c
$(BUILD)/simscrl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -1 -@relvh
$(BUILD)/simscrl.o: OPTR := -r
$(BUILD)/simscrl.o: OPTX := -x -a
$(BUILD)/simscrl.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/numtnk.o: S := -s
$(BUILD)/numtnk.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9
$(BUILD)/numtnk.o: OPTR := -r
$(BUILD)/numtnk.o: OPTX := -x -a
$(BUILD)/numtnk.o: ASFLAGS := -j -k -q -r $(AS_M)

# No -q, and -W for the ext.w after move.b #-1,d0.  854 bytes, the second
# largest single function reconstructed so far.
$(BUILD)/simclik.o: S := -s
$(BUILD)/simclik.o: CG := -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -W -9
$(BUILD)/simclik.o: OPTR := -r
$(BUILD)/simclik.o: OPTX := -x -a
$(BUILD)/simclik.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/deltank.o: S := -s
$(BUILD)/deltank.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9
$(BUILD)/deltank.o: OPTR := -r
$(BUILD)/deltank.o: OPTX := -x -a
$(BUILD)/deltank.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/setcat.o: S := -s
$(BUILD)/setcat.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/setcat.o: OPTR := -r
$(BUILD)/setcat.o: OPTX := -x -a
$(BUILD)/setcat.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/lsttitl.o: S := -s
$(BUILD)/lsttitl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/lsttitl.o: OPTR := -r
$(BUILD)/lsttitl.o: OPTX := -x -a
$(BUILD)/lsttitl.o: ASFLAGS := -j -k -q -r $(AS_M)

# The module the EXLR in ctrelzc exists for: btlname[0] != 0L widens the
# left operand to the comparison's width.
$(BUILD)/fixmenu.o: S := -s
$(BUILD)/fixmenu.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@memofs
$(BUILD)/fixmenu.o: OPTR := -r
$(BUILD)/fixmenu.o: OPTX := -x -a
$(BUILD)/fixmenu.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/endpage.o: S := -s
$(BUILD)/endpage.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/endpage.o: OPTR := -r
$(BUILD)/endpage.o: OPTX := -x -a
$(BUILD)/endpage.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prnwait.o: S := -s
$(BUILD)/prnwait.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1
$(BUILD)/prnwait.o: OPTR := -r
$(BUILD)/prnwait.o: OPTX := -x -a
$(BUILD)/prnwait.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@bopvh: two hard operands stay in registers.  The image has no add or
# sub of any width against (sp)+ -- the only such instruction anywhere is
# one cmp.w at 0x2fee0, which ct_bopcall's comment already names.  The
# RCORE/RREST directives express the schedule: the call's result moves out
# and the spilled left comes back before the right's arithmetic runs.
$(BUILD)/prnt.o: S := -s
$(BUILD)/prnt.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -V -@bopvh
$(BUILD)/prnt.o: OPTR := -r
$(BUILD)/prnt.o: OPTX := -x -a
$(BUILD)/prnt.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/ctrline.o: S := -s
$(BUILD)/ctrline.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P -X
$(BUILD)/ctrline.o: OPTR := -r
$(BUILD)/ctrline.o: OPTX := -x -a
$(BUILD)/ctrline.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/skip.o: S := -s
$(BUILD)/skip.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M
$(BUILD)/skip.o: OPTR := -r
$(BUILD)/skip.o: OPTX := -x -a
$(BUILD)/skip.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prhead.o: S := -s
$(BUILD)/prhead.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/prhead.o: OPTR := -r
$(BUILD)/prhead.o: OPTX := -x -a
$(BUILD)/prhead.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prtline.o: S := -s
$(BUILD)/prtline.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/prtline.o: OPTR := -r
$(BUILD)/prtline.o: OPTX := -x -a
$(BUILD)/prtline.o: ASFLAGS := -j -k -q -r $(AS_M)

# The disk block's pop; dskadd at 0x24750 is its exact mirror.  Both drop -E
# so dk_nitem is compared in place with cmpi.w -- fc_rel's ctasg19 row,
# which sits below the one -E enables.
$(BUILD)/dskpop.o: S := -s
$(BUILD)/dskpop.o: CG := -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -@peaptr -@leaidx -@leaadd
$(BUILD)/dskpop.o: OPTR := -r
$(BUILD)/dskpop.o: OPTX := -x -a
$(BUILD)/dskpop.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dskadd.o: S := -s
$(BUILD)/dskadd.o: CG := -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -@leaidx -@leaadd -@peaptr
$(BUILD)/dskadd.o: OPTR := -r
$(BUILD)/dskadd.o: OPTX := -x -a
$(BUILD)/dskadd.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@memarr: a pointer's array member is a base, with a variable subscript.
# 17 sites of moveal d(fp),An + lea k(An),An in the image, every one below
# the cluster boundary; the addal form our compiler produced has none.
$(BUILD)/dksplit.o: S := -s
$(BUILD)/dksplit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -@peaptr -@memarr
$(BUILD)/dksplit.o: OPTR := -r
$(BUILD)/dksplit.o: OPTX := -x -a
$(BUILD)/dksplit.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dskcurr.o: S := -s
$(BUILD)/dskcurr.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@peaptr
$(BUILD)/dskcurr.o: OPTR := -r
$(BUILD)/dskcurr.o: OPTX := -x -a
$(BUILD)/dskcurr.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@leaadd widens -@leaidx's canon rule from an INDR parent to any parent and
# fixes the clobber that widening exposes.  This module was blocked on it,
# and was closed by the flag the function two doors down turned out to need.
$(BUILD)/setdrv.o: S := -s
$(BUILD)/setdrv.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@peaptr -@leaidx -@leaadd
$(BUILD)/setdrv.o: OPTR := -r
$(BUILD)/setdrv.o: OPTX := -x -a
$(BUILD)/setdrv.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dirscan.o: S := -s
$(BUILD)/dirscan.o: CP := -c
$(BUILD)/dirscan.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@peaptr
$(BUILD)/dirscan.o: OPTR := -r
$(BUILD)/dirscan.o: OPTX := -x -a
$(BUILD)/dirscan.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dskok.o: S := -s
$(BUILD)/dskok.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@peaptr
$(BUILD)/dskok.o: OPTR := -r
$(BUILD)/dskok.o: OPTX := -x -a
$(BUILD)/dskok.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/dsknum.o: S := -s
$(BUILD)/dsknum.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/dsknum.o: OPTR := -r
$(BUILD)/dsknum.o: OPTX := -x -a
$(BUILD)/dsknum.o: ASFLAGS := -j -k -q -r $(AS_M)

# wrtsim's Fread twin.  The two differ only in the call target, which the
# object comparison masks, so this matches at all three of 0x1e130, 0x24f8c
# and 0x2c9c8 -- hence the PINNED entry in omega_verify.py.
$(BUILD)/rdsim.o: S := -s
$(BUILD)/rdsim.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/rdsim.o: OPTR := -r
$(BUILD)/rdsim.o: OPTX := -x -a
$(BUILD)/rdsim.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/msgwait.o: S := -s
$(BUILD)/msgwait.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/msgwait.o: OPTR := -r
$(BUILD)/msgwait.o: OPTX := -x -a
$(BUILD)/msgwait.o: ASFLAGS := -j -k -q -r $(AS_M)

# The six-line message box, and dead code: nothing in text or data holds its
# address.  bigwait below pushes six pointers and calls msgbox (the four-
# line box) instead, discarding two -- an original bug that survived
# because both six-line routines are unreachable.
$(BUILD)/msgbox6.o: S := -s
$(BUILD)/msgbox6.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/msgbox6.o: OPTR := -r
$(BUILD)/msgbox6.o: OPTX := -x -a
$(BUILD)/msgbox6.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/bigwait.o: S := -s
$(BUILD)/bigwait.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/bigwait.o: OPTR := -r
$(BUILD)/bigwait.o: OPTX := -x -a
$(BUILD)/bigwait.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prnask.o: S := -s
$(BUILD)/prnask.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/prnask.o: OPTR := -r
$(BUILD)/prnask.o: OPTX := -x -a
$(BUILD)/prnask.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/drawbox.o: S := -s
$(BUILD)/drawbox.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/drawbox.o: OPTR := -r
$(BUILD)/drawbox.o: OPTX := -x -a
$(BUILD)/drawbox.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prnopen.o: S := -s
$(BUILD)/prnopen.o: CP := -G
$(BUILD)/prnopen.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/prnopen.o: OPTR := -r
$(BUILD)/prnopen.o: OPTX := -x -a
$(BUILD)/prnopen.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/prnclos.o: S := -s
$(BUILD)/prnclos.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/prnclos.o: OPTR := -r
$(BUILD)/prnclos.o: OPTX := -x -a
$(BUILD)/prnclos.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@helpvh: the third long-helper row, for a hard word right operand.  An
# earlier -0 attempt on this module looked like a regression (79 -> 87)
# because this row was missing; sldpos keeps the existing row, the gate
# being whether the right operand is addressable.
$(BUILD)/slddrag.o: S := -s
$(BUILD)/slddrag.o: CP := -c
$(BUILD)/slddrag.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -0 -6 -7 -@helpvh
$(BUILD)/slddrag.o: OPTR := -r
$(BUILD)/slddrag.o: OPTX := -x -a
$(BUILD)/slddrag.o: ASFLAGS := -j -k -q -r $(AS_M)

# The inverse of screxit; vidinit.c already declared it.  -@idxlong is a
# long value stored into a word array element -- without it c168 emits an
# addressing mode as68 rejects, so the module does not build at all.
$(BUILD)/scrinit.o: S := -s
$(BUILD)/scrinit.o: CP := -G
$(BUILD)/scrinit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@idxlong
$(BUILD)/scrinit.o: OPTR := -r
$(BUILD)/scrinit.o: OPTX := -x -a
$(BUILD)/scrinit.o: ASFLAGS := -j -k -q -r $(AS_M)

# The clipped rectangle fill -- a dozen committed modules call it.  Its two
# 16-word edge-mask tables are the module's own data and match the image at
# 0x352e4.  Three rows this module is the first to need: -@adoptld (-8's
# adopt covers an indexed load), -@ldzmov (a zero load into a register
# variable is move #0, which optimize -r's clr2mvi leaves alone) and
# -@asgcc (-v must not swallow an assignment used as a condition).
$(BUILD)/fillrec.o: S := -s
$(BUILD)/fillrec.o: CP := -c
$(BUILD)/fillrec.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -X -8 -Q -@adoptld -@ldzmov -@asgcc
$(BUILD)/fillrec.o: OPTR := -r
$(BUILD)/fillrec.o: OPTX := -x -a
$(BUILD)/fillrec.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@ptridx: p[i] indexes off the pointer's own register.  Four earlier
# attempts at this function were inert because canon retypes the scaled
# product to the pointer type before power2 makes it a shift, so ISINTIDX
# fails -- and the statement is an ASSIGN in fe_assign, never a load.
$(BUILD)/drwpat.o: S := -s
$(BUILD)/drwpat.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Z -K -@ptridx
$(BUILD)/drwpat.o: OPTR := -r
$(BUILD)/drwpat.o: OPTX := -x -a
$(BUILD)/drwpat.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/bltbcpy.o: S := -s
$(BUILD)/bltbcpy.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Z -P
$(BUILD)/bltbcpy.o: OPTR := -r
$(BUILD)/bltbcpy.o: OPTX := -x -a
$(BUILD)/bltbcpy.o: ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/bltbmsk.o: S := -s
$(BUILD)/bltbmsk.o: CP := -R
$(BUILD)/bltbmsk.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -j -Z -P
$(BUILD)/bltbmsk.o: OPTR := -r
$(BUILD)/bltbmsk.o: OPTX := -x -a
$(BUILD)/bltbmsk.o: ASFLAGS := -j -k -q -r $(AS_M)

# The glyph plotter, and the only caller of plnmask and consumer of fontdat.
# Three rows it is the first to need: -@xorop (eor's right operand takes no
# compiler temporary -- all 16 eor.w Dn,Dm in the image source d3, d5, d7 or
# d0, never d1 or d2), -@callspl (an assignment whose right side begins with
# a call is not split, since the call lands in d0 whatever the destination)
# and -@asgnar (a register stored into a narrower destination is loaded at
# its own width first).  -@asgnar is positively attested only here, but the
# image has zero sites of the unfolded shape anywhere.
$(BUILD)/drwchar.o: S := -s
$(BUILD)/drwchar.o: CP := -c
$(BUILD)/drwchar.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -P -K -Z -Y -@callspl -@xorop -@asgnar -@asgcc
$(BUILD)/drwchar.o: OPTR := -r
$(BUILD)/drwchar.o: OPTX := -x -a
$(BUILD)/drwchar.o: ASFLAGS := -j -k -q -r $(AS_M)

# The rectangle scroller.  -@bconst types a constant from the char it is
# assigned to -- move.b #0,d0 and two byte stores, no ext.w; 19 sites in the
# image against zero of the word form.  as68 -g is load-bearing here: the
# forward bra at 0x29c2c is in byte range only once shortened.
$(BUILD)/scrlrec.o: S := -s
$(BUILD)/scrlrec.o: CP := -c
$(BUILD)/scrlrec.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@bconst
$(BUILD)/scrlrec.o: OPTR := -r
$(BUILD)/scrlrec.o: OPTX := -x -a
$(BUILD)/scrlrec.o: ASFLAGS := -j -k -q -r $(AS_M) -g

# The menu group.  Beyond the shared baseline each module takes only what its
# own shapes need: -K for cmpi.w against a returned word, -Q for a ?: whose
# arms are arguments, -V for the addq.l that follows a pointer add, -W for a
# (BYTE) constant pushed as an argument.  Four flags are new with this group.
$(GRP13): S := -s
$(GRP13): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP13): OPTR := -r
$(GRP13): OPTX := -x -a
$(GRP13): ASFLAGS := -j -k -q -r $(AS_M) -g

# -@bopnr admits a hard right operand into the NR form: sucomp scores any
# subtree holding a call SU_VHARD and every existing row stops at SU_EASY, so
# `sum + (cond ? 2 : 0)' fell through to the stack form.  add.w (sp)+,Dn does
# not occur in the image.  -@callcr spills R0 around a call used as a
# condition; the stale-flags branch that results is a bug in the original and
# is reproduced exactly.
$(BUILD)/mnuline.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -K -@bopnr -@callcr

# c068 -c for the char locals.
$(BUILD)/mnutrak.o: CP := -c
$(BUILD)/mnutrak.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -Q

$(BUILD)/pnltitl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K

# -@ccbconst keeps -W's promotion away from a (BYTE) constant standing as a
# whole condition: the move.b that loads it sets the flags itself.  All 23 of
# the image's `move.b #-1,Dn' constant conditions go without an ext.w.  The
# two rules only meet here, the one module that both pushes a (BYTE) constant
# and tests one.
$(BUILD)/mnurun.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -M -Q -@ccbconst

# -@ptrscale: cvopgen types the scaling multiply with the pointer's own type
# and power2 turns it into a shift, so the subscript is long by the time the
# base register is chosen and the pointer lands in the index register.  The
# image has 648 d(An,Dn.w), 4 d(An,Dn.l) and zero d(An,An.l), which is the
# form the unpatched compiler emits here.
$(BUILD)/mnukey.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@ptrscale

$(BUILD)/mnubar.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -V
$(BUILD)/selmark.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(BUILD)/ctrtext.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bopvh

# The menu module.  -@idx2d is new: the outer add of a two-dimensional
# subscript, where the original puts the row address in the scratch register
# and the column index in the accumulator.  The image has 49 sites of the
# full two-level pair and none of the mirrored form.
# -@rightcr is the other new one, and it exists because two modules here want
# opposite things from ct_bopright: fldocc needs the reordered operand left in
# NR, mnubtrk needs it in CR.  Splitting it off keeps both expressible --
# folding it into -@right regressed fldocc from 0 to 8 mismatches.
$(GRP14): S := -s
$(GRP14): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/drwstrt.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memofs
$(GRP14): OPTR := -r
$(GRP14): OPTX := -x -a
$(GRP14): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/mnubtrk.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Q -W -K -@ccbconst -@bopnr -@relvh -@right -@rightcr -@idxreg -@bopidx
$(BUILD)/mnudraw.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@bopnr -@relvh
$(BUILD)/mnuhit.o:  CP := -c
$(BUILD)/mnuhit.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@ptrscale
$(BUILD)/mnuadd.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxstore -@bopidx
$(BUILD)/mapblnk.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P
$(BUILD)/mapcell.o: CP := -c
$(BUILD)/mapcell.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d
$(BUILD)/mnubkey.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M
$(BUILD)/fldocc.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -@right

# The battle map group.  Seven new c168 flags and one c068 flag arrive with
# it; all are off by default and the corpus and COMMAND.PRG are unchanged.
# -@idx2d, added for mapcell last round, is extended here to the load side:
# as an rvalue the two-dimensional subscript fell into the pointer arm and
# emitted broken code, clobbering the register holding the index.
$(GRP15): S := -s
$(GRP15): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP15): OPTR := -r
$(GRP15): OPTX := -x -a
$(GRP15): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/tnkstep.o: CP := -c
$(BUILD)/tnkstep.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -W -@right
$(BUILD)/mapdraw.o: CP := -c
$(BUILD)/mapdraw.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d -X
$(BUILD)/tnkmov.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idx2d

# -@idxadd: d(An,Dn.w) is for a real base and a plain subscript.  Where either
# half is an expression of its own the original adds the address up and
# dereferences it with no index at all.
$(BUILD)/explode.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idx2d -@idxadd

# -@asgext: i = c = 0 with a char destination and an int-typed assignment --
# the constant loads at byte width, stores, then widens.  The three-instruction
# pattern occurs exactly once in the image, at this site; both rival shapes
# occur zero times.
$(BUILD)/fldrnd.o:  CP := -c
$(BUILD)/fldrnd.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -@right -@bconst -@asgext -1 -@asgcc -@memofs

# -@relcidx: a byte-against-byte compare whose right operand is an indexed
# element folds the subscript into the address.  -@usizeof with c068 -S types
# sizeof unsigned, which is what makes `i < sizeof(t)' branch bcc where
# `i < 2' compares in place -- three sites in the image, two of them here.
$(BUILD)/fldok.o:   CP := -c -S
$(BUILD)/fldok.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d -@idx2dld -@right -@idxreg -@relcidx -@usizeof -1 -@memofs

# -@addk: an add of a constant is emitted as written.  add.w #0,Dn stands at
# four sites and add.w #-1..-8,Dn at one; the rows this drops render x + 0 as
# a clr of the register holding the left operand, which is a miscompile that
# canon normally hides by deleting the term first.
$(BUILD)/drwtank.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -@idx2d -@addk

# -@relnr: the relational twin of -@bopnr -- two hard operands, the right one
# compiled first into NR.
$(BUILD)/fldstep.o: CP := -c
$(BUILD)/fldstep.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@right -@relnr -1

$(BUILD)/drwblip.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X
$(BUILD)/drwdisp.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/drwstep.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q
$(BUILD)/ldfld.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -@bconst

# The battlefield engine.  Six new c168 flags; all off by default, corpus and
# COMMAND.PRG unchanged.  -@eqopidx fixes a latent c168 bug: an op= with an
# indexed right operand collided with the lea of its own base and emitted
# ext.l on an address register, which as68 rejects outright.
$(GRP16): S := -s
$(GRP16): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP16): OPTR := -r
$(GRP16): OPTX := -x -a
$(GRP16): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/tnkfire.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -W -@right -@eqopidx -@bopvhl -@rightnr
$(BUILD)/drwfld.o:  CP := -c
$(BUILD)/drwfld.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d -@notcc
$(BUILD)/tnkturn.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W
$(BUILD)/fldrdw.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idx2d -@prevh
$(BUILD)/tnkrot.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/fldset.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d
$(BUILD)/dirstep.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K
$(BUILD)/flddir.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -@relzcall
$(BUILD)/fldxy.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bopnr
$(BUILD)/fldvis.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@notcc

# The viewport primitives.  No new flags: every one builds on the baseline,
# and only drwshow needs anything extra.  Its twin drwbeg does not -- its
# setshow(0) becomes clr.w -(sp) and never passes through a byte register,
# which is the cleanest available demonstration of what -W actually governs.
$(GRP17): S := -s
$(GRP17): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP17): OPTR := -r
$(GRP17): OPTX := -x -a
$(GRP17): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/drwshow.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# -@relld: a relational whose right operand is an addressable non-register
# symbol loads it into a register instead of naming it in place.  One site in
# the whole image has this shape -- 0x202ba, optchk's own compare.  Of the 213
# cmp.w d1,d0 in the text, four follow move.w #imm,d1 (a ?:, already handled)
# and exactly one follows move.w <memory>,d1.
$(GRP18): S := -s
$(GRP18): CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(GRP18): OPTR := -r
$(GRP18): OPTX := -x -a
$(GRP18): ASFLAGS := -j -k -q -r $(AS_M) -g
$(BUILD)/tnkcur.o: CP := -G

$(BUILD)/optchk.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relld

# c068 -L puts a -T jump table in the string file, so it lands among the
# module's literals in creation order -- the image has promo's table between
# "EXCELLENT" and "Performance: %s", not at data offset 0.  as68 -D is a new
# shortening rule: a branch is not shortened when a label named by a .dc
# expression lies between it and its target.  That is what makes promo's
# switch breaks word-encoded, and it is NOT the standing forward-branch
# blocker -- tested inert on the modules waiting on that.
$(GRP26): S := -s
$(GRP26): OPTR := -r
$(GRP26): OPTX := -x -a
$(GRP26): ASFLAGS := -j -k -q -r $(AS_M) -g

# Opcode slots 56 and 57, plus their private helper rotxy -- the scanner twin of
# committed trnface.c, byte-for-byte over a different mover (oprot 0x18d26,
# which ends in tnkrot and INVSets register 62, against opturn 0x18da0, which
# ends in tnkturn and INVSets 19).  Each function alone is ambiguous -- rotxy
# matches 2 addresses, rotenm 5, rottoxy 5 -- and the module matches 1, the
# same counts trnface.c recorded independently for its own halves.
# Opcode slots 29, 60, 15, 32 -- the negated twins of ifscan.c's scnfunc,
# shlddwn.c's enmfnd, ifrange.c's trdfunc and ifops.c's wpnok.  Built from those
# four committed sources rather than from the disassembly, and exact on the first
# attempt.  ifops.c's prediction for 0x1a23a was right to the byte: 46 bytes, no
# jsr, so BOTH forms of IF WEAPON IS FUNCTIONAL are dead in the shipped game.
$(BUILD)/ifnot.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -1

# Opcode slots 39, 45, 26 -- the three positive IF-opcodes that open the block
# ifnot.c's twins negate.  Slot 39 fixes tr_reg[15] as OBSTACLEDIST, the byte
# DETECT OBSTRUCTION leaves behind (the OBSTACLE triple is 13/14/15): "movement
# is obstructed" is distance exactly 1, not >= 1.  IS LOCKED has no negated
# form, which is why the negative block skips it.
$(BUILD)/ifobstr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx

# Opcode slots 40, 46, 9 -- ifobstr.c's first two negated, plus the negated twin
# of ifscan.c's roster walk.  The residual that mattered is `== 0' against `!':
# on a byte in value context `!x' promotes first and emits ext.w/seq/tst.b/and,
# where the original's move.b/seq/and comes from the written relational.  So the
# rule is about the ! operator, not about byte operands.
# The IBM port is wrong on slot 9: op_if_not_being_scanned is `not
# _is_being_scanned(...)', which answers TRUE for a tank carrying no Listener
# where these bytes answer FALSE.  Second port/ST disagreement after
# op_lock_scanner.

# Opcode slots 48, 44, 79, 17, 76 -- the negated facing tests over the private
# evaluator at 0x19c4a, whose only three references in the whole image are these
# three functions; committed trnface.c is the same three shapes over the mover.
# IF FUEL IS EMPTY (0x1a098) is BROKEN like ifops.c's wpnok: no jsr at all, so
# simthen is never called and the body always runs.  It is byte-for-byte
# identical to its positive twin at 0x19f98 -- once the branch is gone the
# relational's polarity leaves no trace, so the bytes cannot say which was
# written.  Third dead opcode found this way.
# as68 -k must be DROPPED here: -k turns a zero-displacement branch into a nop,
# and without it as68 deletes it.  optimize's nextbra pass only removes an
# unconditional bra to the next label, so this bne-to-the-next-label reaches
# as68 intact.  With -k the module is 210 bytes, 4e71 at 0x1a0b0.  A new
# mechanism for the branch family: deleted vs nop'd, not a width question.

# Opcode slots 95, 63, 96, 73, 70, 74, 97, 98 -- the CLOSEST OBJECT and OBSTRUCTION
# tests, which ask whether the square a DETECT left behind is one of the two
# teams' start squares.  Three agents reached the same three sources and the
# same c168 change independently, each from a different function; concatenated in
# address order the eight come out byte-identical at 0x1a268, flush against ifnot.c
# below and ifobstr.c above, so the range is one file and not four fragments.
#
# strty[]/strtx[] are indexed 0 and 1 for teams 1 and 2, so a tank's OWN HQ is
# batlset.c's (tkteams[i] & 15) - 1 and the ENEMY's is 2 - (tkteams[i] & 15).
# The four extra bytes between 0x1a324 (150) and 0x1a268 (154) are exactly that
# difference: `x - 1' assembles subq, `2 - x' needs move #2 / sub.
#
# THE TOOLCHAIN CHANGE.  -@relnr ("a relational with two hard operands computes
# the right one first, into NR") had rows only at T_ANY/T_LONG, and the char
# pair above them -- ctrelcx and ctrelc -- matches first, so a byte compare
# never reached it.  Stock c168 gets these four functions wrong two different
# ways: with -v it builds the subscript with an illegal ext.l on an address
# register, which as68 rejects outright, and with -@relcidx it folds the load
# into a one-instruction cmp.b 0(a0,d1.w),d0.  Added ctrelcn -- ctrel06n's body
# with TLEFT for TEITHER, which is what keeps the compare a cmp.b -- one row
# ahead of the ctrelcx/ctrelc pair, and a gate on the EXISTING relnrflag.  No
# new command-line flag: this is ctrelcx's own precedent one level up.  Measured
# inert: with -@relnr passed only by fldstep.o, all 232 committed modules build
# unchanged, and a forced -@relnr over everything moves five modules that do not
# pass it.
$(BUILD)/ifobj.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@notcc -@idxreg -@relnr -@memofs

# Opcode slots 65, 100, 68, 101, 47, 43, 69, 16, 75, 42.  Two agents built the two
# halves of this range independently and the concatenation is byte-identical at
# 0x19e40 under one flag set, so it is one file.
# The ENEMY HQ quadruple that opens it is ifobj.c's
# CLOSEST OBJECT quadruple with two subscripts changed and nothing else: same
# four sizes, same four shapes, 7 -> 44 and 8 -> 42.  Register 44 is
# ENEMYHQDIST, as committed shlddwn.c predicted from the other side.
# WAS FOUND reads 42, the X coordinate, NOT a found latch: OBJ 5/6/7 has latch 8
# and ENEMY 9/10/11 has latch 12, but 45 is RANDOMNUM, so the ENEMYHQ triple has
# none and a non-zero column is the sighting.  tnkdist.c keeps the same
# invariant from the other end -- it stores zero into DIST whenever X is zero.
# The facing five are the exact positive twins of ifnface.c's five, and IF FUEL IS
# REMAINING (0x19f98) is the FOURTH dead opcode: no jsr, an `if' with an empty
# statement, byte-for-byte identical to ifnface.c's nofuel.  as68 -k is dropped for
# that one branch, exactly as ifnface.c drops it.  -@memarra is wanted by nalign
# alone -- the only function in either file that loads tr_reg[] twice in one
# expression, where without it the second load is adda.l #70,a0 for a lea.

# simthen 0x19bcc is the busiest leaf in the region: every IF opcode in the game
# ends by handing it one truth value, and ten committed modules already reference
# the symbol _simthen.  Taking the branch is NOT open-coded -- simthen calls the
# BRANCH TO opcode handler at 0x19b88 (optab slot 49), which is why THEN and
# BRANCH TO share the high-bit "call a segment" convention.  BYTE is proven, not
# assumed: WORD cond gives move.w 8(a6),d0 where the binary has move.b 9(a6),d0.
# With it, its two private evaluators -- facing 0x19be8 and ifnface.c's nfacing
# 0x19c4a, the same function with seq against sne -- and optab slot 41.
# The relational's operand order is the expensive half: written with the register
# first the module is 282 bytes and 90 words out, because c168 then has to park
# the load across the call.  Computed side first.
$(BUILD)/simthen.o: CP := -c
$(BUILD)/simthen.o: ASFLAGS := -j -q -r $(AS_M) -g
$(BUILD)/simthen.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@leaidx -@memarra -@notcc -@memofs

# Opcode slots 30, 90, 53, 89 -- three of the seven FIRE forms and GET DISTANCE
# TO <x> <y>.  All seven FIRE opcodes are leaves over one shared routine at
# 0x19484, which is referenced from exactly those seven sites and nothing else.
# Its arguments are ROW then COLUMN: 0x1957a saves register 23 beside 8(a6) and
# register 22 beside 10(a6), and 0x195e2 indexes the field array as row*64+col
# out of that pair -- so the order is fixed by the callee's own body, not merely
# inferred from the call sites.
# -@mulglob needed one line widened in c168: its guard tested ISWORDMULT, but
# canon.c's power2() rewrites a multiply by a power of two into LSH before that
# test is reached, so a CONSTANT multiplier could never satisfy it.  Compiling
# the same source with *5 instead of *4 under the stock flag produces the
# original's exact register assignment with only the muls differing, which is
# what proves it is the MULT/LSH distinction and nothing else.  Measured: all
# modules rebuild byte-identical, and movshld.o -- the only other -@mulglob
# module -- is unaffected because its multiplier is a variable.
$(BUILD)/fireops.o: CG := $(S) -P -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@idxreg -@globidx -@mulglob -@idxthru -@asgbyte -@idxstore -@globptr -@adrmem

# DO and BRANCH TO, with the segment-call helper they share.  branch is what
# simthen calls to take a THEN branch, which is why THEN and BRANCH TO share the
# high-bit "call a segment" convention: bit 15 of the label means GOSUB.  opcall
# is the exact mirror of repops.c's RESUME.  Its stack shift moves 32 bytes where
# 28 would do -- the original's own off-by-one, harmless only because the next
# statement overwrites tr_seg[7] anyway.
# NEW FLAG -@adrmem: ct_bopaddr is gated on ISARRBASE, which -@memarr/-@memarra
# widen to a member array reached through a pointer.  This file needs -@memarra
# for its four lea k(An),An AND needs ct_bopaddr not to fire on curtnk->tr_mem,
# and no existing flag separates the two.  -@adrmem narrows that one gate to
# ISBASEADDR.  Measured inert: every object builds byte-identical.
$(BUILD)/branch.o:  CG := $(S) -P -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@idxstore -@globptr -@adrmem

# The battlefield geometry the simulator shares -- clip a square to the board,
# step toward a destination, step along a straight line, decide whether one
# square sees another, find the tank on a square, take a compass heading.  None
# is an optab leaf; these are what the opcodes are built out of.
# THE UPPER EDGE IS A FLAG CONFLICT, the strong boundary test: committed oprot.c
# needs -W and this file is broken by it (-W puts an ext.w in front of cansee's
# `return ((BYTE) -1)').  No single c168 command line compiles both.
# Two behaviours worth knowing: calcdir compares SIGNS only, so one row north
# and forty columns east still reads "northeast"; and cansee never tests the
# square it starts on, so a tank inside a wall can see out of it.
# fldclip's object has zero relocated words, so masked and unmasked comparison
# are the same comparison for that part of the file.
$(BUILD)/cansee.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d

# oprot 0x18d26 swings the scanner to a heading and opturn 0x18da0 the chassis;
# five callers each, all outside the module, so neither is anyone's private
# helper and the pair is its own file.  Both charge 16 cycles unconditionally,
# then refuse the swing if the moving part is dead or unbought or the tank is
# out of fuel.
# A REAL FINDING in the gates: opturn tests tr_reg[24]/tr_part[2], the treads
# and chassis pair, which is tnkmove.c's own refusal test -- but oprot tests
# tr_reg[28]/tr_part[3], the WEAPON pair, not the scanner's.  0x18d26 swings the
# turret, and the turret carries the gun: fireops.c fires along tr_reg[1], the
# very register oprot writes.  So the scanner stops turning when the weapon dies.
# Undecidable from the bytes and recorded as such: the guard gives the same 252
# bytes written positively or as tnkmove.c's early-return form.
$(BUILD)/oprot.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@leaidx -@memarra

# dofire 0x19484: put a round on a square.  Its seven callers are the seven FIRE
# statements in fireops.c.  THE WALK IS FOUR SQUARES WHATEVER THE TARGET: it
# steps at most four times along the line and fires wherever it has got to, so
# a FIRE at a square ten away lands four along -- the weapon range the WITHIN
# and BEYOND opcodes test against 4, enforced by the walk rather than a refusal.
# as68 -c keeps the switch dispatch's bra.w long; -m matters for a beq.w whose
# displacement is exactly -128.
# NEW FLAG -@relext: a computed char re-promoted as a relational's left operand
# renders through ctbop02 as ext.w then cmp; -K covers only the int row and the
# original has cmpi.  Forced onto every module, 0 of 298 objects change.
# The tile library starts here.  Tmouse turns a tile into the mouse cursor and
# TPallette sets a palette from a palette tile; TPallette is attested twice, by
# the binary's own "Invalid TPallette call %d %d" and by committed credits.c.
$(BUILD)/tmouse.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -X -K -@bconst

# edarea.c 0x11ad2: the edit area's item procedure -- hit test, click-and-drag,
# and a fourteen-case key switch.  That switch is the new c068 -B: Origin's
# sparse form, a searched word table read by the library helper at 0x30a52.
# as68 -D (a label in a .dc) and -x (the jmp's label) are both required.
$(BUILD)/edarea.o:  CP := -j -c -B
$(BUILD)/edarea.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -D -x
$(BUILD)/edarea.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W -J

# authscr.c 0x74: the Authorizing and Verifying screens that run the AI parser,
# and crdchk, crdok.c's budget test on the design being authorised.
$(BUILD)/authscr.o: CP := -c -G
$(BUILD)/authscr.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/authscr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memarra -@eqopidx -@idx2dld -Q -W -P -1 -@memchr -9 -@fold1

# prserr.c 0x722: the parser's error prompt, the line-by-line compile loop, and
# the SYNTAX.DAT reader and .TNK writer.  terscr.c 0xba6: screen 12, the
# terrain editor -- the data order puts a file start at 0xba6.
$(BUILD)/prserr.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -1 -@notcc -@usizeof -V -@bconst -@memofs
$(BUILD)/terscr.o:  CP := -G
$(BUILD)/terscr.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q

# tedctl.c 0xfc0: the terrain editor's mode setters, control nudger, click
# handler, menu states, save query and file callbacks.  Three new flags:
# -@mulhard, -@idxown, -@relzaext.  It needs -q, which temode.c cannot take.
$(BUILD)/tedctl.o:  CP := -c -S
$(BUILD)/tedctl.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -K -@bconst -1 -@usizeof -Q -@right -@rightnr -@relzasg -@ccbconst -@idxfree -@mulhard -@idxown -@relzaext

# tefile.c 0x178e: the terrain editor's Battlefield and Block menus.  Two new
# flags: -@relkl (a relational with the constant on the left, which as68
# rejected) and -@addzvh.
$(BUILD)/tefile.o:  CP := -c
$(BUILD)/tefile.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -@bconst -@idx2d -@idxthru -@idxadd -@addchar -@asgbyte -@reldefer -@relkl -@addzvh

# temode.c 0x1df2: the terrain editor's menu dispatcher and mode switches.  The
# base without -q; the new -@asgpnr fixes wrong code for a ?: stored through a
# computed 2-D address (the kit overwrote the value with the column load).
$(BUILD)/temode.o:  CP := -c
$(BUILD)/temode.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/temode.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -W -Q -@idx2d -@asgpnr

# mouplot.c 0x2b0c6 (moudsp, mourest, mouplot), mouinit.c 0x2b6e8 (mouinst,
# mouinit), keyget.c 0x2bcb0 (keyget, scalexy) and scalrel.c 0x2c0ba.  New
# c168 flags: -@leaareg, -@leaofs, -@leaind, -@asgvind and -@suhard (a word
# binop whose operands both need a register scores SU_HARD).  No boundary
# is proven; keyget..cprot also builds as one file.
$(BUILD)/mouplot.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Z -W -P -@leaofs -@leaareg -@relvh -8 -@xorop -@asgvind
$(BUILD)/mouplot.o: ASFLAGS := -j -k -q -r $(AS_M)
$(BUILD)/mouinit.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bconst -@leaind
$(BUILD)/mouinit.o: ASFLAGS := -j -k -q -r $(AS_M) -g
$(BUILD)/keyget.o: CP := -T
$(BUILD)/keyget.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@bopvh -@suhard
$(BUILD)/keyget.o: ASFLAGS := -j -k -q -r $(AS_M) -c -D
$(BUILD)/scalrel.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@suhard -@bopnrv -@rightnr
$(BUILD)/scalrel.o: ASFLAGS := -j -k -q -r $(AS_M) -g

# mnuset.c 0x23210 (mnuset, mnuget), dlgnul.c 0x22860 (the menu bar item)
# and tdrawn.c 0x16fe6 (Tdrawn, Tdraw8, Tdraw13).  tdrawn.c's 16-bit fields
# need the new c168 -@bfzero (keep the field's zero shift) and -@scrmask (a
# -Y byte mask added under -P goes to d3); it conflicts with trender.c on
# -@right (a boundary at 0x16fe6).
$(BUILD)/mnuset.o: CP := -T -L
$(BUILD)/mnuset.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -W -@eqopnr -@rightvh -@rightsc -@rightnr
$(BUILD)/mnuset.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c -D
$(BUILD)/dlgnul.o: CP := -j
$(BUILD)/mnunew.o: CP := -G
$(BUILD)/dlgnul.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/dlgnul.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/tdrawn.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -M -P -@bfzero -@scrmask
$(BUILD)/tdrawn.o: ASFLAGS := -j -k -q -r $(AS_M) -g

# omega.c 0x2c536 (main), fileact.c 0x2caec (fileact, fileproc), invget.c
# 0x2cdde (INVGet, INVSet), chksave.c 0x2c910.  fileact/invget conflict on
# -1 and -P (proven boundary at 0x2cdde).  New c168 -@memvidx: -@memvadd's
# kept add for a plain word subscript.  omega.c also defines the data after
# main (clrtab, the user record usrrec, the tile maps, drvnum): its .data
# matches 0x357a2..0x35900.
#
# -@memofs (c168, with a c068 mark on member offsets and an optimize -a fix
# for `1+_sym'): -p still folds a static struct's member offset into its
# address, so usrrec.ur_name is pea _usrrec+1.  Forced on everywhere it
# breaks other modules' member accesses, so it is set per module, on the
# eleven that push a member's address: simset promo mainscr prncovr dsgscr
# edcmds dupgo iddisk imprint retscan idinfo.
$(BUILD)/omega.o: CP := -T -L
$(BUILD)/omega.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/omega.o: ASFLAGS := -j -k -q -r $(AS_M) -d
$(BUILD)/fileact.o: CP := -c -Z
$(BUILD)/fileact.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -K -Q -V -1 -M -@ccbconst -P
$(BUILD)/fileact.o: ASFLAGS := -j -k -q -r $(AS_M) -c
$(BUILD)/invget.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memval -@memvidx -@idx2d -@asgpnr -@idxfree
$(BUILD)/invget.o: ASFLAGS := -j -k -q -r $(AS_M)
$(BUILD)/chksave.o: CP := -Z
$(BUILD)/chksave.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/chksave.o: ASFLAGS := -j -k -q -r $(AS_M) -c

# teamkey.c 0x26dd2 (listkey, simevnt) and mnuproc.c 0x270ac, the pop-up menu
# item.  They conflict on -@right (proven boundary at 0x270ac).  New c168
# -@rightsc: -@rightvh leaves a pointer's scaled subscript for second.
$(BUILD)/teamkey.o: CP := -j
$(BUILD)/teamkey.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idxreg -@right -@idxstore
$(BUILD)/teamkey.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x -c
$(BUILD)/mnuproc.o: CP := -j -Z
$(BUILD)/mnuproc.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -M -J -7 -@andneg -@relvh -@rightnr -@relpchr -@rightvh -@rightsc
$(BUILD)/mnuproc.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x

# lstdraw.c 0x26164: the roster screen's three tank lists.  New c168
# -@rightsa: `(lx >> 2) + lists[t].l_top' loads the static array's element
# before the shift.  Concatenates cleanly with teamsel.c (weak evidence).
$(BUILD)/lstdraw.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@right -@bopidx -@rightnr -@fold1 -@relvh -@eqopadr -@idxstore -Q -M -@rightsa -9
$(BUILD)/lstdraw.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c

# pfindtok.c 0x2d37e, wrtsym.c 0x2d88a, btxtext.c 0x2dd10: the parser's
# token scanner, the .SYM writer and the text-resource fetch.  No toolchain
# change.  wrtsym needs both -@idxtst and -@idxstore or as68 rejects c168's
# clobbered index register.
$(BUILD)/pfindtok.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@relext
$(BUILD)/wrtsym.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@idxtst -@idxstore -@relcasg
$(BUILD)/btxtext.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leftsh -@ptrbase

# seltank.c 0x211ca, fldbar.c 0x2591a, fldbutn.c 0x25676, simmenu.c 0x25a64: the
# battle setup's tank selection, field bar, field buttons and menu/keys.  No
# toolchain change; the sim-setup screen 0x25320..0x25d52 builds as one file.
$(BUILD)/seltank.o $(BUILD)/fldbar.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/fldbar.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/fldbutn.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/fldbutn.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -K -Q -@memofs
$(BUILD)/simmenu.o: CP := -j -Z
$(BUILD)/simmenu.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c -x
$(BUILD)/simmenu.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# tmlist.c 0x27e00: the scroll-bar dialog item (tmlist is its 8 callers' name).
# splash.c 0x28a38: the title sequence.  Neither needs a toolchain change.
$(BUILD)/tmlist.o:  CP := -j -c -Z
$(BUILD)/tmlist.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/tmlist.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -N -6 -J
$(BUILD)/splash.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@ccbconst -5

# teblock.c 0x2454 and tepalpk.c 0x2a70: block drawing, plops and cell info, and
# the palette hit test and selection.  A flag conflict (-q, -@rightvh) splits
# them.  teblock.c's -@eqbyte and -@asgxadr are new.
$(BUILD)/teblock.o: CP := -c
$(BUILD)/teblock.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -W -K -Y -M -P -@idx2d -@leftmd -@scrword -@relzasg -@asgext -@asgxadr -@eqbyte -@idxl3
$(BUILD)/tepalpk.o: CP := -c
$(BUILD)/tepalpk.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -K -P -@idx2d -@leftmd -@rightvh -@rightnr

# tepalet.c 0x2c32: the terrain editor's palette and its block-copy marks.  The
# base without -q; two new flags, -@pstext and -@idxl3.
$(BUILD)/tepalet.o: CP := -c
$(BUILD)/tepalet.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -W -@addk -@idx2d -P -4 -@scrword -@reldefer -@bconst -U -@pstext -@idxl3

# terundo.c 0x3224: the terrain editor's Undo/Redo.  -@relvh now compares two
# chars at byte width.
$(BUILD)/terundo.o: CP := -T -c -L
$(BUILD)/terundo.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D
$(BUILD)/terundo.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -1 -W -@relvh

# txtpane.c 0x3704: the simulator's scrolling text pane (and the terrain editor's
# undo copy, probably the tail of the editor's file).
$(BUILD)/txtpane.o: CP := -c
$(BUILD)/txtpane.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -W -K

# txtrule.c 0x3c56: the text pane's line helpers, then lmin/lmax/lalloc/grpsetup.
# The data says 0x3c56..0x3ffc belongs to txtpane.c's file and 0x3ffc.. to
# grpmem.c's; kept as one module for now.  Needs the -1/-G/-@xorop/as68 -c fixes.
$(BUILD)/txtrule.o: CP := -c -Z
$(BUILD)/txtrule.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/txtrule.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -M -@ptrbase -U -1 -@ccbconst -@bopvhl -@xorop

# grpmem.c 0x4170: the FAR-memory file groups the tile and sound libraries use.
$(BUILD)/grpmem.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxstore -@bopidxl -@idxnest -@asgltoi -@idxthru -M

# grpwcb.c 0x45fe and grpkill.c 0x475c: writing a group to a file (grpwrit is
# dead), and evicting a block.  A flag conflict on -P splits them; grpwcb.c
# concatenates cleanly with grpmem.c.
$(BUILD)/grpwcb.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -@bopidxl -@asgltoi
$(BUILD)/grpkill.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -@bopidxl -@asgltoi -@idxstore -K -P

# runsim.c 0x4a62: the battle simulation screen.  The base plus -Q.
$(BUILD)/runsim.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q

# batmenu.c 0x5132: the three battle screens' entries and their menu handler.
$(BUILD)/batmenu.o: CP := -T -L
$(BUILD)/batmenu.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D
$(BUILD)/batmenu.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q

# pgstep.c 0x5636, simchar.c 0x56f0, rdscan.c 0x5a5a: the battle screen's page
# buttons, key handler and idle step, and scantbl.dat's reader with the battle
# count.  Three files: pgstep and simchar conflict on -1 (under -W), simchar and
# rdscan on -K and -W.
$(BUILD)/pgstep.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/simchar.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -K -@bconst -@reldefer
$(BUILD)/rdscan.o:  CP := -G
$(BUILD)/rdscan.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q

# setbatl.c 0x5b20: the number-of-battles dialog and the status panel's lamps,
# blip and gauges.  It needs -q, which statdrw.c cannot take without -@leftmd,
# which breaks drwlamp: a file boundary at 0x6024.
$(BUILD)/setbatl.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -W -K -Q -@bopvh -@bopvhk -@rightnr

# statdrw.c 0x6024: the battle-status panel's redraw step.  The base without -q,
# and the new -@reldefh for `lastval[i] != (v = INVGet(...))'.
$(BUILD)/statdrw.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -Q -@leaidx -9 -@vextcc -@reldefh

# rstbatl.c 0x6632: restart the battle, and wrtbatl, rdbatl.c's write twin.
# Three new flags: -@asgltoi, -@memvadd (a codegen wrong-code fix, gated) and
# -@bopidxl.
$(BUILD)/rstbatl.o: CP := -c -S
$(BUILD)/rstbatl.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -U -@idx2d -@usizeof -@idxfree -@memval -@bopindl -@submem -@asgltoi -@memvadd -@bopidxl -W -Q -9 -@memofs

# ptokstr.c 0x6a68: the AI parser's operand helpers.  Concatenates byte-identically
# with plabref.c, literals in order: most likely one file with it.  Four new
# c168 flags: -@asgvidx, -@retcast, -@relcasg, -@relpchr.
$(BUILD)/ptokstr.o: CP := -j -c -U -G
$(BUILD)/ptokstr.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/ptokstr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxstore -K -M -@asgext -@asgvidx -W -1 -@retcast -@relcasg -@relpchr -@relzbop

# plabref.c 0x6fc0 and pargs.c 0x7158: the AI parser's label reference and its
# argument matching.  Built as one they give the right text but the wrong data:
# plabref's "%%d" stands before pargs's switch table, so a file ends between them.
$(BUILD)/plabref.o: CP := -B
$(BUILD)/plabref.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D -c
$(BUILD)/plabref.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -M -S -O -R -I -Q -K -Y -@relmask -@relzbop -X
$(BUILD)/pargs.o: CP := -B
$(BUILD)/pargs.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D -c
$(BUILD)/pargs.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -M -S -O -R -I -Q -K -Y -@relmask -@relzbop -X

# pstep.c 0x750a: the AI parser's syntax-table walk.  A flag conflict with pargs.c
# (-W) puts a file boundary at 0x750a.  New: c068 -U (switch cases sort as
# unsigned words), c168 -@globz, -@asgind, -@mdefer.
$(BUILD)/pstep.o:   CP := -j -Z -U
$(BUILD)/pstep.o:   ASFLAGS := -j -k -q -r $(AS_M) -g -x -c
$(BUILD)/pstep.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -Y -P -@globscl -@globadd -W -J -@globz -@asgind -@ymdefer -@mdefer

# plabfix.c 0x7a6e and pline.c 0x7d22: the AI parser's INCLUDE, label definition
# and undefined-label check, and its statement compiler.  Flag conflicts on
# every side (-Y with pstep.c, -W/-Y between the two, -E/-W with btlscr.c) make
# them two files.  pline.c's -@mdefb is new.
$(BUILD)/plabfix.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -K -W -P -U -@globz -@idxstore -@scrcnst
$(BUILD)/pline.o:   CP := -Z -U
$(BUILD)/pline.o:   ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/pline.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -K -Y -@ymdefer -@mdefer -@mdefb

# btlscr.c 0x7e88: the battle setup screen and its save-or-resume query.
# btlscr.c now also holds the position editor that was posedit.c: its data
# (poskeys, posmnam) sits before btlscr's strings and its strings after them,
# which only one file can produce.  -c -S are posedit's.
$(BUILD)/btlscr.o:  CP := -G -c -S
$(BUILD)/btlscr.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@bconst -@memofs


# btllist.c 0x8786: the battle setup screen's tank list, option menu and menu
# handler.  The base without -q; two new flags, -@reldefer (a char relational
# operand widens after the computed right side) and -@muldivr (k * (x / f())).
$(BUILD)/btllist.o: CP := -j
$(BUILD)/btllist.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x -c
$(BUILD)/btllist.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -@idxstore -@idxchar -Q -K -W -X -@reldefer -@muldivr -@memofs

# dsgscr.c 0x8c82: the Design Control Module screen and the Undo menu label.
$(BUILD)/dsgscr.o:  CP := -Z -G
$(BUILD)/dsgscr.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/dsgscr.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Q -@memofs

# edcmds.c 0x914e: the program editor's Edit and File commands.
$(BUILD)/edcmds.o:  CP := -c
$(BUILD)/edcmds.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -K -@memofs

# dsnprnt.c 0x960e: the design's serial number, its printout, and the capsule
# file's Open/Save/New/Print.  -@fold1 fixed (cenalloc left t_ssp as garbage,
# and an ADD parent now respects the one-fold rule) and the new -@addchar.
$(BUILD)/dsnprnt.o: CP := -c
$(BUILD)/dsnprnt.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -W -V -Q -@fold1 -@memarra -@memneg -@idxthru -@idxaddb -@asgbyte -@addchar -@memchr

# menucmd.c 0x9ad0: the program editor's menu-bar dispatcher.
$(BUILD)/menucmd.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/menucmd.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q

# chasscr.c 0xa08a: the cybertank chassis designer screen.  crdok.c's c168 set;
# no toolchain change.
$(BUILD)/chasscr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memarra -@eqopidx -@idx2dld -@memchr -9 -@fold1

# dsnpage.c 0xa5a6: the chassis designer's page and credit line.  Three new
# flags: -@idx2dmr, -@vzchar, -@bopvhk.  chasscr.c, this and dsnpick.c build as
# one file under the union of their flags -- probably one source file.
$(BUILD)/dsnpage.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memarra -@leftmd -@idx2dm -@bopvh -@right -@idxreg -@rightnr -Q -M -@cvtbop -@vextop -@bopidx -@idxnest -@idx2dmr -@vzchar -@bopvhk -@memofs

# dsnpick.c 0xaae2: the design screen's part picker.  Two new flags, -@idx2dm and
# -@cvtbop.  A flag conflict (-@right) proves the boundary with shwcode.c,
# which now also holds pcvar and shwvar (0xade6).
$(BUILD)/dsnpick.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@idxchar -@memarra -@right -Q -@idxnest -@bopidx -@leftmd -M -W -@idx2dm -@rightnr -@cvtbop -@vextop -@memchr -9 -@fold1

# shwcode.c 0xaf0e: the simulator's p-code listing line and the register page's
# label column.  The new -@idxnest adds up an array subscripted by another
# array element, where -@idxadd would add up every computed subscript.
$(BUILD)/shwcode.o: CP := -c -j
$(BUILD)/shwcode.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/shwcode.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -@scridx -@ptrbase -W -Q -P -@globptr -@lmulidx -@idxnest

# varshow.c 0xb342: draw the register page, and varrange.  A flag conflict with
# numedit.c (-@right, -@asgext) puts a file boundary at 0xb974.  Four new flags:
# -@submem, -@vextcc, -@relzasg, -@lmulidx.
# -L: varshow's switch table follows its strings in the image.
$(BUILD)/varshow.o: CP := -T -L -c
$(BUILD)/varshow.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D
$(BUILD)/varshow.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@idxstore -K -P -@leaidx -Q -@right -@relext -@idxfree -@submem -@vextcc -@relzasg -@asgext -@lmulidx -@ptrbase -9

# numedit.c 0xb974 and varproc.c 0xbb34: typing a number into a field, and the
# simulator's register page.  A flag conflict (-W) proves a file boundary at
# 0xbb34.  c068 -L now keeps a -B searched table among the literals too.
$(BUILD)/numedit.o: CP := -c -B -L
$(BUILD)/numedit.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D
$(BUILD)/numedit.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P
$(BUILD)/varproc.o: CP := -j
$(BUILD)/varproc.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/varproc.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -@relzext -W -1

# dlgproc.c 0xbfa6: dlgbox, dlgproc and the item-type table dlgtype.
$(BUILD)/dlgproc.o: CP := -c -T
$(BUILD)/dlgproc.o: ASFLAGS := -j -k -q -r $(AS_M) -g -D
$(BUILD)/dlgproc.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W -7 -U -@leftsh -@andneg -@eqopnr

# dlgbtn.c 0xc48a: the push button and radio group item procedures.  The new
# -@leftsh extends -@leftmd to a call-free shift or and on the right.
$(BUILD)/dlgbtn.o:  CP := -T -j -G
$(BUILD)/dlgbtn.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -x -D
$(BUILD)/dlgbtn.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -J -K -7 -@bopvh -@leftsh

# dlgradio.c 0xca56: the radio button, check box and click area item procedures.
# The new -@andneg keeps `&= ~128' on a char from masking its constant to 127.
$(BUILD)/dlgradio.o: CP := -j -c -Z
$(BUILD)/dlgradio.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/dlgradio.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W -J -7 -6 -@andneg

# dlglist.c 0xd046: the text and keyboard item types, dlgnew, dlgadd (a -T jump
# table), dlgdraw and dlgrun.  c068 -L keeps the string before the table in
# .data.  The new -@eqopnr gives -U's char op= row -@rightnr's free-CR rule.
$(BUILD)/dlglist.o: CP := -j -T -L
$(BUILD)/dlglist.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x -D
$(BUILD)/dlglist.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -@bconst -7 -@ccbconst -U -M -@eqopnr

# dlgpoll.c 0xd5aa: one pass of the dialog loop, dlgend, DLItem, dlgeach, DLGet.
# The new -@globscl adds a pointer global and a scaled subscript in a data
# register instead of indexing through it.
$(BUILD)/dlgpoll.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/dlgpoll.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -4 -@globscl -@andneg

# dupmode.c 0xd9f6 and dupgo.c 0xdde4: the disk Duplicator's buttons and its
# copy step.  Probably one file with dupscr.c's first function; see dupmode.c.
$(BUILD)/dupmode.o: CP := -c -Z -G
$(BUILD)/dupmode.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/dupmode.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Q
$(BUILD)/dupgo.o:   CP := -c -Z
$(BUILD)/dupgo.o:   ASFLAGS := -j -q -r $(AS_M) -g
$(BUILD)/dupgo.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q -@memofs

# dupscr.c 0xe21c: the Duplicator screen and the syntax editor's title helpers.
# The same c168 set as mnudraw.o; no toolchain change.
$(BUILD)/dupscr.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relvh -@bopnr -K

# butpanl.c 0xe704: the syntax button panel.  The base without -q, and the new
# -@divexl: widen a word divide's left operand after the computed right one.
$(BUILD)/butpanl.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -K -W -X -@divexl

# srchdlg.c 0xec30, edsrdlg.c 0xf27a, edtloop.c 0xf6e6: the program editor's
# button-panel title, Search/Replace and dialog loop.  No toolchain change.
$(BUILD)/srchdlg.o: CP := -c
$(BUILD)/srchdlg.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -M -K -@relvh -@bopnr
$(BUILD)/edsrdlg.o: CP := -c
$(BUILD)/edsrdlg.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -W -Q
$(BUILD)/edtloop.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W -K -@bopnr -@relvh

# editscr.c 0xfb94: the program editor's screen driver, the four edit buffers
# carved out of mempool, winset, and the source-file reader.  Two c168 bugs had
# to go first (-@memarra firing on a frame pointer, -@fold1 not counting a zero
# subscript) and the new -@adrleft loads the base before the subscript in
# `&staticarr[i]' -- three sites in the image against 47 of the other shape.
$(BUILD)/editscr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -1 -9 -M -Q -W -@fold1 -@idxstore -@memarra -@scridx -@adrleft

# edinsdel.c 0x100a8: write the source out, insert, delete, copy a region.
# Held in wip/ at 526 mismatches; finished with -@subsym, -P -@scrcnst and four
# new flags: -@memneg, -@subauto, -@keepltoi, -@rightsu.
$(BUILD)/edinsdel.o: CP := -c
$(BUILD)/edinsdel.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@bopidx -@memarra -@idxreg -@relltoi -1 -J -@subsym -P -@scrcnst -7 -Q -@asgext -@asgcc -V -@memneg -@subauto -@keepltoi -@rightsu

# edsel.c 0x10852: edcopy, edcol, buffer selection, edgoto, edmove.  Three new
# flags (-@scrcnst, -@globadd, -@subsym) and -@idxstore now folds a pointer
# variable's element as a store destination under -@ptrbase.  A two-way flag
# conflict with edmarks.c (-@scridx vs -@rightvh) puts a file start at 0x10d1e.
$(BUILD)/edsel.o:   CP := -c
$(BUILD)/edsel.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -1 -7 -@leaidx -@bopidx -P -@leftmd -@scridx -@memarra -@ptrbase -@adrleft -@idxstore -@scrcnst -@globadd -@subsym

# eddisp.c 0x110d2: EdDisplay, EdScroll, edclean, edtocol, EdSetPoint -- the
# repaint and the hardware scroll.  The base without -q (13 mismatches with it)
# and as68 without -r (477).  The new -@eqopadr keeps `edwin->ew_row -= n' from
# spending a second data register on an addressable right operand.
$(BUILD)/eddisp.o:  ASFLAGS := -j -k -q $(AS_M) -g
$(BUILD)/eddisp.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -J -X -M -W -@eqopadr

# edmarks.c 0x10d1e: line movement, the Search engine and the six marker
# registers.  The new -@rightvh is the binop half of -@right with no condition
# on the left operand: edmkpos's left is a subtraction, which -@right cannot
# reach, and -@right's relational half would reorder edbol and edsrchc wrongly.
$(BUILD)/edmarks.o: CP := -c
$(BUILD)/edmarks.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -1 -@relltoi -@memarra -@idxstore -@idxreg -@rightvh

# edshow.c 0x11670: cursor blink, selection highlight, EdShowPnt, the ID-disk
# paragraph re-wrap and edfmt.  The new -@bopaddc gives ctbop06w's body to a
# left operand that is an addressable value plus a constant against a call.
$(BUILD)/edshow.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X -K -@bopidx -@leftmd -@bopaddc

# eddrwln.c 0x12080: the one-line renderer and the mark fix-up every text change
# calls.  c068 -c (a BYTE in one byte) and the new -@bopauto, which compares
# against a frame array's address directly instead of through a data register.
$(BUILD)/eddrwln.o: CP := -c
$(BUILD)/eddrwln.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memarra -@scridx -@asgext -@bopauto

# edwin.c 0x12430: newline count, cell inversion, window-top scroll, EdGetSPos,
# redraw flags.  -@leaidx with -@bopidx is a first; c168 needed three fixes for
# edbufp->eb_mk[3].mk_line, each gated on both flags.
$(BUILD)/edwin.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@bopidx -@right

# edcursor.c 0x12674: the editor's selection highlight, blinking cursor, and edtype,
# the typed-character filter that keeps filename fields free of GEMDOS-illegal
# characters.
$(BUILD)/edcursor.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -J -@vextop

# edbswap.c 0x12a46: wordwid, EdBuffSwap, paneswp.  Flag conflict with edcursor.c
# (-J vs -W) fixes a boundary at 0x12a46 or 0x12ac0; wordwid is undecided.
# -@memarra's member-array-element field fixes and -@leftmd are for this module.
$(BUILD)/edbswap.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -W -@memarra -@idxreg -@idxstore -@right -@scridx -@leftmd

# logdlg.c 0x12d0e: the login screens' dialog machinery -- field procedure, idle
# callbacks, dlgmsg, the button-bar presets, logdraw.  Built by two agents as two
# pieces; the data proves one file: the preset table precedes the whole file's
# pooled literals, so it was defined after dlgmsg in the same source.
$(BUILD)/logdlg.o:  CP := -j
$(BUILD)/logdlg.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/logdlg.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -W -Q -X -P

# iddisk.c 0x1329e: read the ID disk -- a UID file via the selector, or USER.UID
# from drives A, B, C -- straight into the 20-byte user record.  Cancel returns 0.
$(BUILD)/iddisk.o:  CP := -c
$(BUILD)/iddisk.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q -M -W -1 -@memofs

# imprint.c 0x1356a: wrtuid and imprint.  From an ID disk it rewrites USER.UID; in
# hard-drive mode the record goes to <name>.UID and PROTO.USR, the prototype user
# directory, is copied into the new user's own directory.
$(BUILD)/imprint.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -V -@memofs

# scanner.c 0x1378e and retscan.c 0x13cc2: the identification disk's retinal scanner
# and password login.  The scan is theatre -- nothing is measured.  Their .data
# runs contiguously in the image, scanner's then retscan's.
$(BUILD)/scanner.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W
$(BUILD)/retscan.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -Q -@memofs

# idinfo.c 0x14092: the ID disk's "Enter Personal Info" screen -- name and password
# into the 20-byte user record, then the retinal scan in record mode.
$(BUILD)/idinfo.o:  CP := -c
$(BUILD)/idinfo.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -@memofs

# login.c 0x14396 and fsinit.c 0x144a2: the login screen, and the list pane's
# start-up, scrolling and line adding.  Verified as one range, registered as two:
# login's literals end exactly where the pane's data tables begin.
# NEW FLAG -@fold1 (fsinit): under -9, fold the index into a static's address but
# not the member offset.  Forced on it moves three -9 modules, so per-module only.
$(BUILD)/login.o:   ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/login.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relvh -M -9 -@fold1
$(BUILD)/fsinit.o:  CP := -G
$(BUILD)/fsinit.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/fsinit.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relvh -M -9 -@fold1

# fspane.c 0x1460c: rescan and redraw the list pane, pick a line, open a line.
$(BUILD)/fspane.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@addk -W -Q

# catclik.c 0x1493e: a click in the list pane -- select, open, or drag-select with
# autoscroll.  -@relvh fixed: a compare against a bare call emitted cmp d0,d0.
$(BUILD)/catclik.o: CP := -c
$(BUILD)/catclik.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relvh

# fsdisk.c 0x14b5e: the pane's drive and path popups and the Save As field hooks.
# It settles tnkpane: filesel.c is right, it is the list pane -- simset.c's "tank
# readout at the right" only describes where simset places the same pane.
$(BUILD)/fsdisk.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -M -Q

# tnkpane.c 0x14cc4: build the list pane, enter a folder line, the selected
# pathname, the extension filter.  -V: buf + 2 as lea / move.l / addq.l.
$(BUILD)/tnkpane.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -V

# fsstep.c 0x14f66: step the file list's selection, scan a directory into it, and
# the selector's key handler.  as68 -k is DROPPED: a ?: with a zero-length arm.
$(BUILD)/fsstep.o:  ASFLAGS := -j -q -r $(AS_M) -g
$(BUILD)/fsstep.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relvh -W -1

# filesel.c 0x15132: the file selector dialog -- Open, Save, Delete, "Save As:" --
# and its three wrappers selopen, delfile and selsave (selsave confirmed: mode 0).
# -Q loads each constant ?: argument into d0 before pushing it.
$(BUILD)/filesel.o: CP := -c
$(BUILD)/filesel.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q

# savechg.c 0x154d0: the "Save changes?" query, the selector's drive and directory
# helpers, and sysinit/systerm.  Its .data sits between the file selector's and
# the formatter's.
$(BUILD)/savechg.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# kbwait.c 0x15732: kbchk, abtwait, kbwait, and two dead timed waits.  -H now emits
# its sne at an || join as well as &&; all 319 committed objects compared before
# and after, none differ, though 233 modules carry -H.
$(BUILD)/kbwait.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P -n

# rand.c 0x1584a: bonk, dirto, rand and their neighbours.  rand is a 30-bit LCG,
# multiplier 27941, increment 1.  dirto, like calcdir, compares signs only.
# NEW FLAG -@divadr: a divide pushes its dividend before loading the divisor.
$(BUILD)/rand.o:    CP := -G
$(BUILD)/rand.o:    CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -P -@divadr

# txtprnt.c 0x15a40: text to the screen through doprnt.  "vka" is doprnt's parse
# table, giving every prntat and Error string inline %v row, %k column, %a colour.
$(BUILD)/txtprnt.o: CP := -j
$(BUILD)/txtprnt.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/txtprnt.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# prntat.c 0x15ba8: prntat (68 callers), Error (56) and sndinit.  Error quits the
# game if the key pressed on the error strip is 'q'.  Its .data ends exactly where
# tlib.c's begins.
$(BUILD)/prntat.o:  CP := -c
$(BUILD)/prntat.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -K -@idxstore

# sndidle.c 0x15d1a: sound shutdown, idle_tick, and the tile groups' init/term.
# -@ldzmov extended: `n = i = 0' on register variables loads move #0.
$(BUILD)/sndidle.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -@idxstore -@ldzmov

# tlib.c 0x15e38: the head of the tile library -- DBInit, Tlocate, TDecode and the
# clip forwarders.  THE HUFFMAN PATH IS DEAD: DBInit, TDecode and the table.dec
# loader have no reference of any kind, so the decode table is never loaded.
# Its .data matches the image only at 0x32b06, which puts the mask tables tblit.c
# and tdraw.c use in this file.
$(BUILD)/tlib.o:    CP := -G
$(BUILD)/tlib.o:    CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -K -@bopindl -@idx2d -@memval

# thuffrd.c 0x1600a: Tconvgrp (hand each tile body to tlib.c's empty Tconv hook)
# and Thuffrd, the Huffman library loader.  DEAD IN PRACTICE, now from three
# directions: its database is never allocated (tlib.c), none of the 19 shipped
# .TLB files is compressed, and there is no table.dec in the tree.
# NEW FLAG -@asguext: an unsigned word stored into an indexed long element is
# masked after the index, not before -- occurs twice in the image, here and TLoad.
$(BUILD)/thuffrd.o: CP := -S
$(BUILD)/thuffrd.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/thuffrd.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -@idxreg -@right -U -@idx2d -3 -P -@asguext

# Tlbread 0x1628e: TLoad's per-file callback, which reads a .TLB.  The format was
# checked against CREDITS.TLB from the game disk: 'TLBR', the file length, a tile
# count (negative for a Huffman library), then count+1 offsets.  -@idx2d is
# extended to a scaled word subscript and -I now compares a long immediate in
# place under -@idxtst; NEW FLAG -@eqscrl for toffset[g][i] += (UWORD) n.  Every
# committed module, the corpus and COMMAND.PRG rebuild identically.
$(BUILD)/tlbread.o: CP := -c -S
$(BUILD)/tlbread.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxstore -@idxtst -1 -U -@idx2d -@bopindl -@eqscrl -3

# tload.c 0x164e2: TLoad (32 callers) -- append .TLB, reserve the group, and read the
# file through fileproc with Tlbread, or rebuild the offsets if already loaded.
# A c168 fix, unconditional: under -R an assignment to an indexed member that is
# itself a value built the destination address in the register holding that
# value.  ctasg04i keeps the value in CR and the subscript in NR.  All 314 committed
# objects compared byte for byte before and after: 0 differ.
$(BUILD)/tload.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@idx2d -U -3 -@scridx -@asguext

# tsave.c 0x1663e: Twrite and TSave write a .TLB back out -- both DEAD, TSave has no
# reference of any kind -- plus Tfree (35 callers), Tdrop and the dead Tcount.
# The tile library could save libraries; the shipped game never does.
# NEW FLAGS -@relzext ((BYTE)(x = y) < 0 as ext.w / tst.w) and -@idx2dr (a 2-D
# element whose column is itself a loaded element, column first).  Both forced on:
# 0 committed objects change.
$(BUILD)/tsave.o:   CP := -S
$(BUILD)/tsave.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -U -1 -@relzext -@idx2dr

# Trender 0x16b72: draw a tile body by type, clipped -- the library's renderer.
# A FOURTH shift miscompile, fixed unconditionally: a value that makes a call,
# shifted by a count that is a call.  ctshf05s saves the value across the call as
# the original does; ctshf05c now refuses a value that makes a call.
$(BUILD)/trender.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/trender.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -K -@relmask -@bopnrv -P -@right -@rightnr

# Tplane and Trle: the plain and run-length tile plotters, private to the renderer
# at 0x16b72.  Tplane's even-width fast paths fall through by a missing break to
# the byte blitters.  c068 -Z: its switch opens with cmp #0 rather than tst.
$(BUILD)/tplane.o:  CP := -Z
$(BUILD)/tplane.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -@bopnr -M -P

# Tdraw 0x17208 and its dispatcher Tdrawp: fourteen committed modules call Tdraw.
# NEW FLAG -@shfvh: a call inside a shift COUNT destroyed the value being shifted --
# the third shift miscompile in this library.  The same patch widens -@cvtchar
# (to ct_bopnrv) and -B (the address -@idxadd builds).  Its private toolchain
# predated the ctshf05r fix, so applied as written it would have DELETED that fix;
# it was merged by hand and ctshf05r kept.
$(BUILD)/tdraw.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -K -@bopnrv -@adrnr -@relvh -@idxadd -@cvtchar -@vextop -@shfvh

# Trect 0x1764e: the clipped screen rectangle Tdraw would paint (sldhit.c's name).
# It settled the tile header: offset 2 is the hotspot ROW, offset 4 the column --
# tmouse.c and tfill.c had those two field names swapped and are corrected.  A
# second shift miscompile, `(b & 0xff) << call()' with the byte loaded before the
# call, is fixed unconditionally by ctshf05r beside tfill's ctshf05c.
$(BUILD)/trect.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -K -J -@right

# Tfill 0x17778: fill a rectangle with a pattern tile.  NOTHING CALLS IT -- no
# absolute or pc-relative reference anywhere -- so it is dead code, kept with the
# tile library it plainly belongs to.  It exposed a c168 bug, fixed
# unconditionally: `x >> call()' loaded x before the call, which then destroyed it
# (asr d0,d0).  ctshf05c is the call-first body, ct_eqshcall's twin for a plain
# shift.  Every committed module and the corpus rebuild identically with it in.
$(BUILD)/tfill.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X

# Tblit 0x1727c: the clipped tile blitter, DEAD -- nothing references it, and the
# blthit/bltcopy/bltmask it draws through are empty stubs in gfxasm.s.
# NEW FLAG -@idxcall; with it, ctshf05c is narrowed to a result in d0 and
# ctshf05r takes over above d0 -- without that `(a - b) >> call()' still broke.
$(BUILD)/tblit.o:   CP := -c
$(BUILD)/tblit.o:   CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -X -K -1 -U -@bopnr -@eqopcr -@adrnr -@idxcall

# posset.c: the whole start-position screen, 0x17b0c..0x18392 -- the dialog, its
# key handler, compass grid and click procedure, the team buttons, panel and menu.
# Three agents built it as three pieces.  What proves it is ONE file is .data:
# with its seven tables defined at the top, the object's 214 bytes match the image
# at 0x32c1c exactly, where separate files would have put posset's strings first.
# posteam 0x36ee8 was first spelled curteam, already committed at 0x36fb4 as a
# WORD; the tree-wide name check caught the clash.  The tile library stops at
# 0x17b0c: this screen is reached only from the dispatcher.
# NEW FLAGS -@cvtcc and -@scrword (0 committed objects change with either forced on).
$(BUILD)/posset.o:  CP := -c -S -j -G
$(BUILD)/posset.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/posset.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -P -@idxreg -@relcidx -@right -@idxstore -@usizeof -@idx2d -@cvtcc -@scrword -@memofs

# The interpreter's operand core: opval fetches a value operand (bit 7 means a
# register), opset stores clamped to 0..100, oplab fetches a two-byte label and
# range-checks it against the tank's program, oprel applies relational code 0..5.
# All four names were fixed by committed callers before the file existed.
# oplab reports a bad label through Error() with the binary's own string
# "Lab 0x%x/0x%x tnk %d off 0x%x" -- the attestation branch.c relied on.
# -q is DROPPED here: it reverses opset's `66 + (reg & 31)'.
# NEW FLAGS: -@relltoi keeps a long->int conversion on a relational's right, so
# `w >= (WORD)(p - q)' stays cmp.w (c168 stripped it and compared long); and
# -@asgadd, the store twin of -@idxadd, makes an indexed store whose subscript
# is an expression of its own add the address up instead of d(An,Dn.w).  Both
# forced onto all 300 objects: 0 change.
$(BUILD)/operand.o: CP := -Z -G
$(BUILD)/operand.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/operand.o: CG := $(S) -p -v -i -b -k -y -z -h -C -B -E -F -G -H -S -O -R -I -@memarra -@idxreg -@relnr -U -@asgadd -@relltoi -9

# The simulator's costs and damage.  usefuel takes three off the tank's
# interpreter clock and, when it runs out, refills it from the CPU part (doubled
# with the Energy Miser) and burns one unit of fuel -- the tank that burns its
# last unit is booked dead exactly as simkill.c books it.  tnkhurt damages one
# register, shifted by chassis class, randomised to 1..amt, capped at 100.
# hittnk applies a weapon's five damage rows to a tank, halved per shield shift;
# hitfld turns terrain to rubble and a hit start base clears that side's strength.
# hittnk and hitfld were named independently by this file's agent and by
# dofire.c's, and the two spellings agree.
# FOUR NEW FLAGS: -@idxtst (tst.w d(An,Dn.w)), -@idxsimp (idxstore/idxtst fold
# only a plain subscript), -@idxaddb (an unscaled computed subscript is added up),
# -@shfchar (a char shift count is not widened); and -@idxfree extended to a
# member array's base.  Forced onto every module: -@idxtst 0 and -@shfchar 0
# objects change, -@idxsimp 1 and -@idxaddb 5 -- so those two stay opt-in.
$(BUILD)/usefuel.o: CP := -j
$(BUILD)/usefuel.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x
$(BUILD)/usefuel.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -X -U -@leaidx -@memarra -@idx2d -@idxreg -@idxstore -@idxthru -@idxfree -@vextop -@idxtst -@idxsimp -@idxaddb -@shfchar

# doscan 0x18e22, the sweep engine behind every SCAN FOR and DETECT OBSTRUCTION:
# 1634 bytes in ONE function, the largest single function reconstructed so far.
# A scan fans rays out from the tank along the scanner heading -- the ray count
# from the scanner part, halved by a raised shield, doubled on a diagonal -- and
# the rays themselves come out of scantbl.dat, a 1024-byte table of offsets and
# deltas read at startup, with a 0x8n byte restarting the stream n bytes in.
# The first thing a ray meets is written back as found/distance/row/column.
# The LOWER EDGE IS A FLAG CONFLICT, the third: oprot.c needs -W and -W puts an
# ext.w into this file's `while ((BYTE) -1)' -- the same conflict that separates
# cansee.c from oprot.c on the other side.
# NEW FLAG -@rightma: `scantbl + 80 + *(WORD *)(...)' with the word load computed
# before the member-array lea; a wider first gate broke branch.c, so it is
# narrowed to a plain load on the right.  Forced on: 0 of 302 objects change.
$(BUILD)/doscan.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/doscan.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@idx2d -@idxchar -K -M -@idxreg -@adrmem -@rightma -@memofs

$(BUILD)/dofire.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c
$(BUILD)/dofire.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@idx2d -K -@relext

# Opcode slots 88 and 62, CLEAR and COPY COMMLINK DATA -- the other half of
# committed comlink.c's subsystem, 8K away.  The mailbox is tr_reg[29..39] plus
# [47] and COPY snapshots it into [46] and [48..56]; every index lands on its
# counterpart in the IBM port's table, eleven for eleven, and comlink.c's
# transmit writes exactly 29/30/32/33/34/36/39/47 and then recomputes 31 and 35
# through tnkdist -- which is why those two are the gaps.
# ANOTHER BUG IN THE SHIPPED GAME: CLEAR clears TEN registers, 29..38, where
# COPY copies eight.  37 and 38 are KITSLEFT and REMOTESLEFT, so CLEAR COMMLINK
# DATA also wipes the tank's repair kits and remote scanners.  Not inferred:
# cmpi.w #10 at 0x19760 against cmpi.w #8 at 0x197b6.
# NEW FLAG -@asgbyte: `t[i] = u[j]' between two char elements reaches ctasg05v,
# whose RIGHT codegens the load through ctlod02 -- MOV LADDR,CR plus EXTW CR.
# The original never widens there: the byte is stored as a byte and nothing
# reads the promoted value.  ct_loadidx, the LADDR form without the EXTW, is
# excluded for CHAR by its own guard and ctlod02 has no guarded twin, so the
# suppression is the only way in.  Measured inert across all 297 committed
# objects even when FORCED on -- no committed module contains this shape.

# Opcode slots 66, 67, 31.  IF WEAPON IS FUNCTIONAL is BROKEN in the shipped
# game: 0x1a956 contains no jsr at all, so it never calls simthen, simpc is never
# stepped past the THEN branch, and the body always runs.  Its twin at 0x1a23a
# (slot 32, IF WEAPON IS NOT FUNCTIONAL) computes the same thing with the same
# polarity and is equally inert -- writing this one as `if (reg[28] < 100)
# return (part[3]);' reproduces that neighbour's 46 bytes exactly.
# -1 is a return-type property, not a codegen one: c168's interf.c documents it
# as the char-return ext.w.
$(BUILD)/ifops.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@bopvh -1

# Opcode slots 19, 18, 59, 71.  -@notcc (drwfld.c's and fldvis.c's) is what makes
# the && in value context re-materialise the condition with sne before and #1.
$(BUILD)/shlddwn.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@notcc

# Opcode slots 72, 14, 64.  A finding worth keeping: c068 does NOT honour a
# char-returning EXTERN -- the original's ext.w after the oprel call comes from a
# source (BYTE) cast on the RESULT, which only widens when the declaration is
# WORD.  Declaring EXTERN BYTE oprel() gives 182 bytes instead of 184.
$(BUILD)/ifrange.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

# Opcode slots 34, 28, 27.  tr_spcl[4] is the Listener, and this module is what
# identifies it: the twin at 0x1a12c (IF TANK IS NOT BEING SCANNED) has the same
# roster walk behind the same gate and answers FALSE when the item is missing --
# without the detector a tank can learn neither that it is nor that it is not
# being scanned.  The IBM port's table agrees: 4 = Listener.
$(BUILD)/ifscan.o:  CP := -c
$(BUILD)/ifscan.o:  CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

# Opcode slot 35, and it preserves a bug in the shipped game: the distance is
# measured to `tank', the incumbent, where the rest of the loop uses `i'.
# Substituting i differs from the binary in exactly two words, one per call, so
# the original really did index the wrong variable -- which means dist < best can
# never fire after the first pass and the opcode locks the first live enemy in
# roster order while reporting a range belonging to somebody else.
$(BUILD)/launscn.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@idxreg -P -@scrind -@memofs

# Opcode slot 24.  It corrects scnlock.c's account of this opcode from the other
# end: usefuel() runs FIRST, before any gate, and there are three gates not one --
# tr_spcl[3], then scanner damage (reg 4) and WEAPON damage (reg 28) both != 100.
# The weapon gate is real: moveb 28(a0),d0 / cmpw #100 / beqw at 0x1ad52.
# The Python port's op_lock_scanner has the same three gates over the same six
# registers but swaps the mode numbers and tag constants -- the ST bytes win.
$(BUILD)/lokscan.o: CP := -j
$(BUILD)/lokscan.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra
$(BUILD)/lokscan.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x

# Opcode slots 52, 54, 55 -- the assignment statements.  These are the ONLY
# handlers the game's data cannot name: their statements render as `?b1 = ?b0'
# with no keyword at all, and cmdtab has no LET (the only entry sorting between
# LAUNCH and LOCK is LEFT, a direction word).  So the region's op* fallback is
# used, as rotscn.c and turntnk.c use it.
#
# opadd and opsub are NOT symmetric in the original: opadd is one expression,
# opval() + opval(), where -@bopvh parks the left call as a long; opsub has a
# real second local.  Measured both ways -- opsub as one expression is 172 bytes
# and 33 out, opadd with a local is 180 and 101 out.
$(BUILD)/asgops.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bopvh

# Opcode slot 33.  The fuel is burned unconditionally, ahead of the curtnk load,
# so a tank with no Jammer still pays for the instruction.  tr_spcl[5] is the
# Jammer: the IBM port's special-item table (recoverable with `git show
# HEAD:Omega_Python/omega_sim/config.py' -- the file is deleted in the working
# tree) lists 0 Energy Miser, 1 Comm-Link, 2 Repair Kit, 3 Scanner Lock,
# 4 Listener, 5 Jammer, 6 Launcher, 7 Shield, 8 Accelerator -- and every one of
# comlink.c [1], scnlock.c [3], jamscan [5], movshld.c [7] and simstrt.c [8]
# found its own entry independently.
$(BUILD)/jamscan.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

$(BUILD)/rotface.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx

# Opcode slots 13, 20, 58 and 4.  Unusually, NO function here needs a pin even
# taken alone: only the jsr operand is relocated, so the immediate pair each
# wrapper pushes -- #3,#45 / #1,#8 / #2,#12 -- separates the three from each
# other and from the identically shaped DETECT trio at 0x197fa/0x19812/0x1982a.
$(BUILD)/scnfor.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

# repair is the REPAIR family's private helper -- all five references are the
# wrappers at 0x1b118..0x1b168 (ARMOR, INTERNAL, SCANNER, TREADS, WEAPON), whose
# constants 25/17/4/24/28 are the damage registers.  A kit is spent BEFORE the
# damage test, so REPAIR on an undamaged part burns one for nothing; that is the
# original's order, not an artefact.
$(BUILD)/repair.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@idxchar -@bopvh

# Opcode slots 78, 2, 1, 77 -- LOWER SHIELD, MOVE BACKWARD, MOVE FORWARD, RAISE
# SHIELD -- plus setdest, their private helper.  One file, on three independent
# grounds: setdest's only two references are inside the MOVE opcodes; the RAISE
# and LOWER SHIELD pair would otherwise be split across a boundary; and the four
# statements are consecutive in the alphabetical order the handlers are laid out
# in.  My original cut at 0x1af3e went straight through it.
#
# -@mulglob: the original computes simdrow[dir]*dist into d1 and tr_reg[23] into
# d0, the kit does the reverse.  It is ct_bopidx2's body -- the one -@idx2d uses --
# admitted for a word multiply added to an element of an array member reached
# through a global pointer, i.e. -@globidx's own operand appearing on the right.
# Two broader guards were rejected by corpus measurement first: the loosest moved
# four modules, the middle one still moved doprint.
$(BUILD)/movshld.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@mulglob -@idxreg

# Opcode slots 93 and 94, and a module boundary read off the TEXT ORDER: the
# opcode handlers run alphabetically by statement -- JAM, LAUNCH, assignments,
# LOCK, LOWER, MOVE BACKWARD, MOVE FORWARD, RAISE, then REPAIR x5, RESUME,
# ROTATE x5, SCAN -- and this pair is the single break, sitting between RAISE
# and REPAIR.  The linker concatenates whole files, so a file holding RAISE and
# REPAIR contiguously could not have foreign text between them: this pair is its
# own, later-added file.  Both are pure optab leaves -- each address occurs
# exactly once in the whole image, in the table.
$(BUILD)/ifkey.o:   CP := -c
$(BUILD)/ifkey.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# Opcode slots 0, 21, 22, 23.  TWO slots carry the statement RESUME and their
# NEW_SYN.DAT runs are the identical single byte 82: slot 51 (0x1b17c) pops the
# DO stack only, slot 0 (here) pops it if non-empty and otherwise restarts the
# program at tr_mem -- so the editor emits 51 for a RESUME inside a DO body and
# 0 for the one that ends the main program.  opresum is prefixed because the
# bare name resume is already committed for 0x1f268 and would collide at seven
# significant characters.
$(BUILD)/rotscn.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@globidx -@memarra

# Opcode slots 82, 81, 84, 83, 85 and 51.  The five REPAIR wrappers are in
# alphabetical order of the word after REPAIR, NOT opcode order -- source order,
# not table order.  Register numbers confirmed twice over: the IBM port's table
# in Omega_Python/omega_sim/config.py, and the five-row hit-damage table at
# 0x42f7e, which lists exactly these five systems.
$(BUILD)/repops.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

$(GRP25): S := -s
$(GRP25): OPTR := -r
$(GRP25): OPTX := -x -a
$(GRP25): ASFLAGS := -j -k -q -r $(AS_M) -g -c

$(BUILD)/mnuqry.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/mainmnu.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# sndfx needs BOTH freeze mechanisms: -c for the branches spanning case labels
# and -x for the one spanning the label its jmp names.  With -c alone it is the
# right size but 55 words out; with both, 4; and the last four were -W widening
# a return the original does not cast.
$(BUILD)/sndfx.o:   CP := -j -Z
$(BUILD)/sndfx.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Q
$(BUILD)/sndfx.o:   ASFLAGS := -j -k -q -r $(AS_M) -g -c -x

$(BUILD)/prncovr.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X -@memofs

$(GRP24): S := -s
$(GRP24): OPTR := -r
$(GRP24): OPTX := -x -a
$(GRP24): ASFLAGS := -j -k -q -r $(AS_M) -g

# -@leaidx and -@memarra are the load and store halves of one shape,
# curtnk->tr_reg[k]: the member offset takes an address register with its own
# lea and the constant subscript is the displacement on top.  batlset.o already
# uses the same pair.  This module corrects tnkstep.c's guess about registers
# 21/20 -- they are the destination row and column, not a previous position:
# the function ending at 0x1af3c writes them as current position plus a compass
# delta times a distance, clamped to 0..63.
$(BUILD)/clrdest.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

# -@idxstore is not optional here: without it c168 clobbers R8 with both the
# index and the base for posrow[i] = 127 and as68 rejects the result.  The same
# indexed LOAD compiles correctly with no flag; only the store needs it.
# -@bopvh is abs(f() - g()): the original evaluates the LEFT call first and
# parks it as a long, where the kit evaluates the right one and pushes a word.
$(BUILD)/tnkdist.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bopvh -@idxstore -@memofs

# Three CommLink opcodes as one file: SWITCH OFF (0x3D, 0x1b366), SWITCH ON
# (0x57, 0x1b38c) and TRANSMIT CODE (0x56, 0x1b3b4).  All three are optab leaves
# -- no text calls them, only the dispatch table at 0x32d2a -- and the first two
# gate on the same tr_spcl[1] and set tr_reg[64], which is what fixes register
# 64's meaning for the third.  The concatenation verifies, but note that with no
# literals and no tail gap it would verify for ANY adjacent run, so the family is
# the argument and the build is only corroboration.  Two more CommLink opcodes,
# CLEAR DATA (0x58) and COPY DATA (0x3E), are contiguous with each other 8KB
# away -- so either there are two CommLink files or the grouping is looser.
# -@idxreg is not optional: the second tkteams[simcur] targets d1, the indexed
# form is costed two data registers, and c168 emits an address register as both
# base and index -- which as68 rejects.
$(BUILD)/comlink.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@leaidx -@memarra -@memofs

# -U, not a new flag: tmlive[tkteams[simcur] & 15]-- does not assemble under the
# base set at all -- the address goes to an address register and the scaled index
# is handed the same one, giving ext.l on an address register.  -@idxadd fixes
# the LOAD twin of this expression in endbatl.c and does nothing on the store
# side; -@idxstore assembles but folds the subscript in, which is not the shape
# at 0x1b898 or 0x18694.  -U gives it exactly, and -@memarra then restores the
# lea for curtnk->tr_reg[61] = -1 that -U alone turns into add-and-move.
$(BUILD)/simkill.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -U -@leaidx -@memarra -W -@memofs

# The opcode handlers' names come out of BUTTONS.DAT, not from coinage.  That
# file spells each editor statement as a run of cmdtab indices followed by 0xFC
# and the opcode number -- the encoding butgetwd.c documents for the syntax runs
# -- so 9D AB 91 64 FC 05 at file offset 0x3f5 is TURN * TANK LEFT, opcode 5.
# This decodes every opcode in the region; use it.
#
# -@globidx: ct_bopcall (-X) and ct_bopregw (-@bopvh) already carry the right
# body but bound their LEFT operand at SU_ADDR, and curtnk->tr_reg[19] is one
# ADD deeper than addressable, so it scores SU_EASY and falls to ctbop09 --
# sub.w (sp)+,d0, an instruction that appears nowhere in OMEGA.PRG.  Widening
# those rows outright is what cskels.c records as breaking ctrtext.
$(BUILD)/turntnk.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@globidx

# Opcode slots 8, 11, 12 and 25.  tools/opcodes.py names all 108 handlers from
# NEW_SYN.DAT -- 109 big-endian offsets then one run of cmdtab indices per
# opcode, in opcode order.  Two agents derived that decoding independently from
# different files (the other from BUTTONS.DAT) and they agree slot for slot.
# Split out, three of these four would need pins: trnehq's 52-byte skeleton
# matches four addresses, trnenm's five, trntoxy's five -- their sibling opcodes
# over a different back end.  The module matches one.
$(BUILD)/trnface.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra

# c068 -j with as68 -x is the switch recipe, and it behaves exactly as the -x
# finding predicts: -j reaches the source default by jmp, -x then refuses to
# shorten the two forward branches spanning that jmp's label, leaving bra.w at
# 0x1b926/0x1b930 beside bra.s at 0x1b93a/0x1b93c.
#
# -@scrind is -P's rule for a member byte reached through a pointer: -P's own
# ctbop06s row is entered at SU_ADDR|T_CHAR and so only reaches an operand that
# is already addressable, while curtnk->tr_reg[23] scores SU_EASY|T_INDR.  The
# image splits the same way -P's absolute form does -- of the byte-load/ext.w/
# word-op sites, d3 carries 24 arithmetic and no compares, d1 carries 11
# compares and no arithmetic.
$(BUILD)/scnlock.o: CP := -j
$(BUILD)/scnlock.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -P -@scrind
$(BUILD)/scnlock.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x

# Three flags, all of them the same story one level deeper than an existing one:
#   -@vextop   -v's vnoextw is consumed at the FIRST ext.w the skeleton reader
#              meets, which in a nested expression is the wrong one: the char
#              subscript widens before the byte it fetches.  The one to drop is
#              the sub-tree's last, unknown until the sub-tree ends, so the flag
#              holds the line in a one-line buffer.
#   -@cvtchar  what S_CVT already does for -q's unsigned INT2L, for a char right
#              operand -- a char has no conversion node to strip, so the load's
#              own widening is withheld and released at the EXRL directive.
#   -@scrbidx  ct_bopscr's indexed twin: the byte-to-word counterpart of
#              -@scridx and sibling of -@scrind.
#
# The module also preserves an ORIGINAL BUG, and it is load-bearing: `t' does
# triple duty in one frame slot (destination column, map cell, terrain class),
# so case 5's `if (t == 83)' compares a class 0..6 against a terrain code and is
# dead.  The object proves it -- cmpi.w #83,-8(a6) at 0x1be9c tests the same
# slot the switch dispatches on at 0x1bd38.
$(BUILD)/tnkmove.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -@memarra -@leaidx -@idxreg -@idx2d -@vextop -@cvtchar -@scrbidx

$(GRP23): S := -s
$(GRP23): OPTR := -r
$(GRP23): OPTX := -x -a
$(GRP23): ASFLAGS := -j -k -q -r $(AS_M) -g

# wrtstat is the Fwrite twin of committed rdstat, which names it in prose.  Its
# own 40-byte skeleton matches rdstat at 0x1fffc as well, so it needs a pin.
$(BUILD)/wrtstat.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# The seven-function input forwarder layer.  Three agents reached the same
# boundary independently: the run is contiguous, every member wraps the same
# mouse/keyboard group, the same three clients use it, and mouflag and stubc
# have exactly one caller each -- the forwarder here.  Keeping the seven in one
# file is also what makes them locatable: a 14-byte forwarder's skeleton matches
# nine addresses and a 24-byte one matches three, while the 138-byte module
# matches exactly one.  Split apart they would all need pinning.
$(BUILD)/msinput.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# Three exported entry points, all reached only from the main-screen key and
# battle dispatcher around 0x5000..0x5a30 -- none of the neighbours calls them,
# so they are not anyone's private helper.  simturn 0x392aa is simstat[0] under
# a second name, which the word read at 0x1c766 forces; see namecheck's ALIAS.
$(BUILD)/simctl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -@memofs

# -@idxadd is extended here to the scaled-index case.  As shipped it only
# declined the indexed form and left the whole INDR to the ordinary path,
# which compiles a scaled index into the very address register the base then
# leas over and emits ext.l on an address register -- as68 rejects that, so the
# module could not be assembled at all.  Keeping the add gives the shape the
# image has at 0x1c7f4 and 0x18694.
$(BUILD)/endbatl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idx2d -@idxadd -@memofs

# as68 -c, the THIRD member of the branch-freeze family after -D (a label a .dc
# expression measured) and -x (a label a jmp names): a forward branch spanning a
# switch's CASE label is not shortened.  The image's own population says so --
# of 46 compare-chain switch heads, 45 are word-encoded and 41 of those sit at
# displacement 127 or less, some as low as 22, and a switch head by construction
# spans every case label.  The single short one is above 0x2f3e0, in the library
# cluster built by the other assembler.
$(BUILD)/simval.o:  CP := -Z
$(BUILD)/simval.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/simval.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -c

# neweval was blocked from round M until now: five forward branches the original
# leaves word, which refused a displacement bound (two branches at the same final
# displacement 68, one shortened and one not), -r, -x, -D, -T and a source
# default.  -c explains all five: each spans a case label, and the two the
# original DOES shorten span none.  -@argofs: strcpy(tanknam[1], ...) pushes
# pea _tanknam+9, the +9 folded although -p keeps it apart elsewhere.
$(BUILD)/neweval.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@bconst -@argofs -@memofs
$(BUILD)/neweval.o: ASFLAGS := -j -k -q -r $(AS_M) -g -c

# -@idxthru: t[i] = u[j] with a static t is SU_EASY on both sides, so ctasg20v
# wins over ctasg23v and renders LOFFSET(CAR), which carries no index register --
# it builds the address into the register the subscript wants and emits
# add.w a0,a0 / ext.l a0, which as68 rejects.  Same failure -@idxlong and
# -@idxchar already exist for, one row earlier.
# -@globptr: a pointer variable in bss stands where a frame one does, in
# -@peaptr's pea d(An) arm and ISMEMVAL's lea arm.  Both key on SYMBOL/REGOFF,
# so an EXTERNAL pointer used as a struct base falls past them.  curtnk 0x36eea
# is the corpus's first global pointer used that way.
$(BUILD)/batlset.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -9 -@memarra -@leaidx -@idxstore -@idxthru -@globptr
$(BUILD)/batlset.o: ASFLAGS := -j -k -q -r $(AS_M)

# -@eqopcr: `chg |= f();' on a char destination.  fe_eqop's SU_ADDR|T_CHAR row
# does the right thing but cannot take a call, so a hard right operand falls to
# the generic cteop04 and load-op-stores.  The 8-byte simstop stub alone matches
# NINETEEN addresses in the text; it is unambiguous only because it ships in the
# same object as simexec.
$(BUILD)/simexec.o: CP := -c
$(BUILD)/simexec.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@leaidx -@memarra -@eqopcr

$(GRP22): S := -s
$(GRP22): OPTR := -r
$(GRP22): OPTX := -x -a
$(GRP22): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/synkind.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y

# -X: the original evaluates strlen() first and moves its result to d1, where
# the kit pushes the loop counter and pops it back.
$(BUILD)/butskip.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X

# -P puts the word index in d3, not d1 -- the four corpus modules that show
# ext.l R3 (ldtnk, rdtnk, rdbatl, ctrline) all carry -P and the ext.l R1 ones
# do not.  -F: the butsyn + off < butend compare is signed, giving bge.
$(BUILD)/butmaxl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -P
$(BUILD)/butmaxl.o: ASFLAGS := -j -k -q -r $(AS_M)

# -W: the (BYTE) -1 keeps its ext.w.  Ghidra has this function's polarity
# backwards -- tst.w/bne sends the NON-zero case to the move.b #-1 arm --
# and inverts its sibling at 0x1cab6 the same way.
$(BUILD)/butsub.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# -K and -@relmask together: this function carries cmpi.w #32 (the strlen
# test) beside cmp.w #254 and cmp.w #171.  -K alone makes all three cmpi;
# -@relmask exempts exactly the two whose left operand is a byte mask,
# which is what that flag was added for last round.
$(BUILD)/buttitle.o: CP := -c
$(BUILD)/buttitle.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -P -Y -K -@relmask

# -@ptrbase: a pointer variable is as good an indexed base as an array's
# address.  Without it the -J -@cmpidx path hands the indexed-address
# builder DREG(nreg) -- the very register the subscript was compiled into --
# and emits move.l R1,R8 / cmp 2(R8,R1),R0, destroying the index before the
# mode that uses it.  That is wrong code, not a different shape.
$(BUILD)/butenter.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -@memarra -@idxreg -J -@cmpidx -@ptrbase

# -@relmask is widened here rather than joined by a new flag: it already said a
# -Y byte mask as a relational's left operand is compared and not believed, but
# only for -K's cmpi/cmp split.  Against ZERO the two zero rows branch on the
# mask's own flags instead; the original writes cmp.w #0,Dn.  The image agrees
# -- of 161 and.w #255,Dn, three feed a compare against zero and all three are
# cmp.w #0, none feeds a tst.w, and none feeds a conditional branch.
$(BUILD)/butgetwd.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -P -@relmask

# buttop is butsub's complement -- same global, arms reversed -- and loads with
# move.w where butsub tests in place, because it is written as a truth test and
# not as `== 0'.  That word is also what keeps the two 30-byte halves from
# colliding in the masked scan, so neither needs a pin.  butfld's parameter is
# dead and byte-neutral; it is written because all four callers push butword.
$(BUILD)/buttop.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W

# The second mechanism found for the forward-branch-width problem, after
# dropping -r.  as68 -x extends -D/dcfreeze one level out: -D refuses to
# shorten a branch spanning a label a .dc expression has measured (a -T jump
# table); -x does the same for a label named absolutely in any non-branch
# operand, which is what c068 -j's switch `jmp L12' is.  The case-70 break at
# 0x1d8e0 has pass-1 displacement 64 and stays word, while the default's at
# 0x1d908 has 24 and shortens -- no displacement bound separates them, and the
# image has 4147 short forward branches up to 126 beside 275 word ones at 127
# or less, so no bound ever could.  It does NOT reach neweval, whose switch has
# no source default and so emits no jmp to pin.
#
# -E must be OFF here: `while (again == -1)' is cmpi.b #-1,-5(a6) in place, and
# -E splits it into two register loads.
$(BUILD)/butnext.o: CP := -c -j
$(BUILD)/butnext.o: CG := -p -v -i -b -k -y -z -h -C -q -B -F -G -H -S -O -R -I -Y -@scridx -@ptrbase -@memarra
$(BUILD)/butnext.o: ASFLAGS := -j -k -q -r $(AS_M) -g -x

# butinit reaches BELOW its assigned range: rdbut at 0x1c9f6 has exactly one
# reference, inside ButInit, and the two build as one 192-byte object.  Its
# frame is link a6,#-2 with no local ever addressed, so rdbut declares one
# unused WORD -- an unused BYTE * gives -4, and storing the Fread result adds
# a store the original does not have.
$(BUILD)/butinit.o: CP := -G
$(BUILD)/butinit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# -@bopvh is existing (prnt, ctrtext, prnsim pass it): strlen(buf)+strlen(x)
# is a binop with a bare call on the right, and ct_bopvhcl spills the left
# operand long and brings it back.  -@relmask is butgetwd's widening, whose
# own comment names this module's two sites, 0x1cfec and 0x1d05e, by address.
$(BUILD)/butcatwd.o: CP := -c
$(BUILD)/butcatwd.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -Y -@relmask -@bopvh

# The braces round the return decide the block: c068 folds an unbraced
# `if (E) return;' into IFGOTO(TRUE, function end) and both halves of the ||
# branch straight to the unlk -- 62 bytes.  Braced, condbr's LOR/dir==FALSE arm
# makes a private label and the bra island is the two bytes that make 64.
$(BUILD)/butdigit.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# The second module to need as68 -x, found independently, and the first to need
# it WITH -r dropped: -r alone shortens 7 branches wrongly, without it 5, and -x
# fixes those 5 only when the pass runs once.  c068 -j gives the switch a real
# default and so a `jmp Ln'; -x marks that label and pass1a's spansdc then
# refuses any branch crossing it.  No displacement bound can explain this module
# -- a conditional at displacement 70 must shorten while a bra at 42 must not.
$(BUILD)/butadd.o:  CP := -Z -j
$(BUILD)/butadd.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/butadd.o:  ASFLAGS := -j -k -q $(AS_M) -g -x

# -@relzbop: `(x & MASK) != 0' builds a relational and reloads, where a bare
# `if (x & MASK)' branches on the and's own flags.  The image splits 150 to 6
# that way, and the four sites here plus 0x6ee0 and 0x6fc8 are the six.
$(BUILD)/butlevl.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@relzbop

# butback is butadd's mirror and takes the same shape of flags: c068 -j for the
# switch's real default, as68 -x for the label that jmp pins.  Dropping -r does
# not help here -- the two mechanisms are independent.
$(BUILD)/butback.o: CP := -j
$(BUILD)/butback.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/butback.o: ASFLAGS := -j -k -q $(AS_M) -g -x

# This module is why -@scridx carries an ADD guard: ct_bopscri descends the
# right operand with S_INDR, and smatch's S_INDR arm assumed the node under the
# INDR was base + subscript.  Two of the six promoted words here have no
# subscript at all, so it read t_left of a SYMBOL node and c168 segfaulted.
$(BUILD)/butpick.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@idxreg -@ptrbase -J -@cmpidx -@memarra -@scridx

$(GRP21): S := -s
$(GRP21): OPTR := -r
$(GRP21): OPTX := -x -a
$(GRP21): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/curpane.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I

# clprec + drwline as one file.  -@relregm is a gate widening, not a new row:
# under -M a relational with a register-variable LEFT operand and a plain
# memory right was taking ct_relmove with the operands swapped and the branch
# inverted, while the ctrelrv rows it wants already existed and already sat
# ahead of the ctrelmv ones.  -x and -8 are a pair and had to be found
# together: `err = dd - ady' and `err += dd' are the same skeleton row,
# because c068 splits an assignment to a register variable into r = a; r op= b.
$(BUILD)/drwline.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -x -8 -M -@relregm
$(BUILD)/drwline.o: ASFLAGS := -j -k -q -r $(AS_M)

# mainscr + prtnews as one file.  -@mulvh is fr_mult's twin of -@bopvh:
# 600 * (rand(5) + 1) fell to ctmul04, which emits muls.w (sp)+,d0 -- an
# instruction that appears nowhere in OMEGA.PRG.  -n keeps the ext.l after the
# muls that canon.c's INT2L(X*Y) collapse otherwise drops; drwmove.c takes it
# for the same reason.
$(BUILD)/mainscr.o: CP := -c -G
$(BUILD)/mainscr.o: CG := $(S) -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -X -n -@mulvh -@memofs

$(BUILD)/rdsim2.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I
$(BUILD)/rdsim2.o:  ASFLAGS := -j -k -q -r $(AS_M)

$(BUILD)/rdsym.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -P

# -@relmask: a -Y byte mask standing as a relational's left operand compares
# with cmp, not -K's cmpi.  0x1e2dc is and.w #255,d0 into cmp.w #1,d0 in the
# same function that needs -K for cmpi.w #128,d0 at 0x1e26e, so the mask is
# what splits them.  Over the whole text an and.w #255,Dn feeding a compare of
# that register against an immediate is cmp 27 times and cmpi not once.
# -@leaidx and -@memarr are extended here to the store side and to a
# member-array lea as a store source; both are guarded on ISARRBASE.
$(BUILD)/ldtnk.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -Y -@peaptr -P -@ymdefer -@leaidx -V -@memarr -@relmask -9

$(GRP20): S := -s
$(GRP20): OPTR := -r
$(GRP20): OPTX := -x -a
$(GRP20): ASFLAGS := -j -k -q -r $(AS_M) -g

# -@ymdefer: a -Y-masked char as the left operand of a binary op takes -4's
# deferral -- the load stays put and the mask moves into the slot -4 keeps for
# the deferred promotion.  No existing flag reaches it; all 70 singly and all
# 2145 pairs leave the mask beside its load.
$(BUILD)/rdtnk.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -Y -@peaptr -P -9 -@ymdefer

# -@idxchar and two -@idxstore rows: a char-typed indexed frame destination had
# no fe_assign row and fell to the generic S_INDR path, which hands the
# subscript the same address register it built the base in and emits ext.l on
# it.  as68 rejects that outright, so no committed module can have hidden the
# shape.  The two -@idxstore rows are the ones fe_eqop already carried.
$(BUILD)/simid.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -V -Y -@idxstore -@idxchar -@memofs

$(BUILD)/simstrt.o: CP := -c
$(BUILD)/simstrt.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -Q -M -P -@memofs

$(BUILD)/opensim.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -Q

# -@memarra is -@memarr for a member array whose base is not a frame pointer.
# The image's own evidence: 393 lea k(An),An against nine adda.l #k,An, and
# not one of the nine in a0 or a1.
$(BUILD)/crdok.o:   CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memarra -@eqopidx -@idx2dld -9 -@fold1

# p->member on a computed pointer was miscompiled, not merely rendered
# differently: the -B redirect passed DREG(AREG(0)) down as the index and the
# second subtree clobbered the accumulator.  -@idxfree indexes from the
# caller's free data register instead; -@memval is the value form;
# -@bopindl is ct_bopindr's long twin, which is why -6 was inert.
# -S types 272 and 170 as sizeof, hence cmp.w beside -K's cmpi.w for the
# plain literals -- the write twin at 0x67b4 splits them the same way.
$(BUILD)/rdbatl.o:  CP := -c -S
$(BUILD)/rdbatl.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -K -P -U -@idx2d -@usizeof -@idxfree -@memval -@bopindl -9

# resume is the first module to answer the forward-branch-width question: it is
# assembled WITHOUT -r.  -r iterates the shortening pass to a fixed point, and
# the bne at 0x1f32a only becomes shortenable on a second iteration -- its
# displacement is 126 until four branches ahead of it shrink, and 124 after.
# Origin's as68 made one pass, so the branch stayed word.  This is the same
# mechanism that leaves tnkbutn's bra at 0x26bc4 word at displacement 120.
$(BUILD)/resume.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -1 -Q -@memofs
$(BUILD)/resume.o:  ASFLAGS := -j -k -q $(AS_M) -g

$(GRP19): S := -s
$(GRP19): OPTR := -r
$(GRP19): OPTX := -x -a
$(GRP19): ASFLAGS := -j -k -q -r $(AS_M) -g

$(BUILD)/promo.o:  CP := -c -T -L
$(BUILD)/promo.o:  CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -@memofs
$(BUILD)/promo.o:  ASFLAGS := -j -k -q -r $(AS_M) -g -D

# -@bopnrv is -@bopnr's addressable-left half alone: the full flag also
# enables the both-hard row, which displaces -@bopvh's rows and miscompiles.
# -@adrnr is ct_bopaddr's body with a hard right operand; the shape occurs at
# three sites in the image and only one follows a call.
$(BUILD)/prnsim.o: CG := -p -v -i -b -k -y -z -h -C -q -B -E -F -G -H -S -O -R -I -W -V -K -Y -X -@relvh -@bopvh -@idx2d -@bopnrv -@adrnr -@memofs






$(BUILD)/sndplay2.o: ASFLAGS :=
$(BUILD)/sndplay2.o: $(OSRC)/sndplay2.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# The graphics module at 0x2a892, 1266 bytes and fourteen routines: three
# stubbed blit primitives, two pixel doublers, a four-plane doubler, two
# screen blitters, a one-plane rectangle fill, the supervisor YM register
# write, a fizzle-fade screen copy and three unpackers.  All of it hand
# written, on three independent counts: roxl/roxr, of which it has 73 and
# which appears nowhere in c068, c168 or optimize -- not even as a string;
# register use that keeps eight values live across a loop, where decl.c hands
# out at most five and always the top five; and an end-of-row skip built by
# repeated subtraction in a dbf loop, which no codegen path emits.
#
# -n rather than the empty ASFLAGS the other two take: without it as68
# shortens seventeen of the dissolve's word branches and the module comes out
# 494 bytes instead of 528.  Generated by tools/rdis.py.
$(BUILD)/gfxasm.o: ASFLAGS := -n
$(BUILD)/gfxasm.o: $(OSRC)/gfxasm.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

$(BUILD)/ldiv.o $(BUILD)/lrem.o: ASFLAGS :=
$(BUILD)/ldiv.o: $(OSRC)/ldiv.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)
$(BUILD)/lrem.o: $(OSRC)/lrem.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

# The prototype design, the simulation image and the status are records,
# cybdsgn, simcpu and simstat (commons.h, status.h).  Their users fold a member
# offset into the address, as the image has it: c168 -@memofs, added for that
# to every such module that did not match without it (lstdraw takes -9
# instead).  authscr, chasscr, dsnpick and dsnprnt take -@memchr: only a char
# array member folds -- parts[k].pt_cost and parts[k].pt_name keep theirs apart
# -- and the member stays a bare symbol for -@fold1.
# commons.c: OMEGA.PRG's commons, 0x38eb2..0x3aff0, laid out explicitly with
# c068 -G and linked after every other module.  bss only, no text.
$(BUILD)/commons.o: CP := -G

# Origin's own runtime helpers above Alcyon's ldiv/lrem: the searched-switch
# dispatcher c068 -B calls, and the -z divide and multiplies.  Hand-written,
# no flags: every branch is short, and -n would make them long.  sldiv and
# ulmul are coined -- `ldiv' and `lmul' already name other routines, so
# Origin's compiler wrote other names; c168 -z writes these two (smatch.c).
$(BUILD)/switch.o $(BUILD)/sldiv.o $(BUILD)/lmul.o $(BUILD)/ulmul.o: ASFLAGS :=
$(BUILD)/switch.o: $(OSRC)/switch.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)
$(BUILD)/sldiv.o: $(OSRC)/sldiv.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)
$(BUILD)/lmul.o: $(OSRC)/lmul.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)
$(BUILD)/ulmul.o: $(OSRC)/ulmul.s | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

$(BUILD)/%.o: $(OSRC)/%.c | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

omega: $(OMEGA_OBJS)
	@python3 $(TOOLS)/omega_verify.py "$(OPRG)" $(OMEGA_OBJS)

# Build the same sources with both toolchains and compare the objects.
# The emulated side runs the kit's own binaries, which have no -s/-r: those
# flags select Origin's compiler revision and exist only in our sources.  So
# compare runs both sides as the kit's revision -- it checks that the native
# tools match the originals, which is what it is for, not the reconstruction.
# -w is the exception: the kit's c168 always narrows a long divide assigned to
# an int, so reproducing it here means turning the rule back on.  No source in
# this project triggers it, verified against all 146 library sources, so the
# comparison is unaffected either way -- but leaving it off would quietly make
# compare test two different compilers.
# Sections where the two toolchains are expected to disagree.  Nothing, now:
# the objects are identical.  Any entry appearing here again is a regression.
KITREV := S= CG= OPTR= OPTX= CFLAGS= CGFLAGS=-w OPTFLAGS= AS_J= AS_Q= AS_K= AS_M=

KNOWN_crunts1 :=
KNOWN_cmd1    :=
KNOWN_cmd2    :=

compare:
	@stash=$$(mktemp -d); \
	 $(MAKE) --no-print-directory clean; \
	 $(MAKE) --no-print-directory $(KITREV) $(BUILD)/command.prg >/dev/null; \
	 cp $(BUILD)/*.o $$stash/; \
	 $(MAKE) --no-print-directory clean; \
	 $(MAKE) --no-print-directory EMULATED=1 $(KITREV) $(BUILD)/command.prg >/dev/null; \
	 ok=1; \
	 echo "  crunts1.o"; python3 $(TOOLS)/cmpobj.py $$stash/crunts1.o \
	   $(BUILD)/crunts1.o native emulated "$(KNOWN_crunts1)" || ok=0; \
	 echo "  cmd1.o";    python3 $(TOOLS)/cmpobj.py $$stash/cmd1.o \
	   $(BUILD)/cmd1.o native emulated "$(KNOWN_cmd1)" || ok=0; \
	 echo "  cmd2.o";    python3 $(TOOLS)/cmpobj.py $$stash/cmd2.o \
	   $(BUILD)/cmd2.o native emulated "$(KNOWN_cmd2)" || ok=0; \
	 rm -rf $$stash; \
	 $(MAKE) --no-print-directory clean; \
	 [ $$ok = 1 ] && echo "  only the documented divergences" || exit 1

# Rebuild the native tools from the vendored sources in toolchain/src.
# Keep the install path short: these tools hold their own program path in a
# fixed-size buffer and crash if it is long.
tools:
	@$(MAKE) --no-print-directory -C $(TOOLSRC) SUBDIRS="$(TOOLDIRS)" \
	    WARN="$(HOSTWARN)" all
	@for t in $(NATIVE); do \
	   test -x $(TOOLSRC)/$$t || { echo "not built: $$t"; exit 1; }; \
	   cp $(TOOLSRC)/$$t $(ALCYON)/bin/; done
	@echo "installed $(words $(NATIVE)) tools into $(ALCYON)/bin"

tools-clean:
	@$(MAKE) --no-print-directory -C $(TOOLSRC) SUBDIRS="$(TOOLDIRS)" clean

# Regression corpus: compile the Alcyon library sources and compare each object
# against the matching member of the kit's shipped archives.  112 objects, far
# broader than the ten functions of COMMAND.PRG.  It needs the kit's archives
# and th-otto's library sources, which this repository does not carry:
#   make corpus ALCYON_KIT=/path/to/alcyon2 ALCYON_LIBSRC=/path/to/src/orig
# Without them it reports SKIPPED.
corpus:
	@ALCYON=$(ALCYON) $(if $(ALCYON_KIT),ALCYON_KIT=$(ALCYON_KIT)) \
	  $(if $(ALCYON_LIBSRC),ALCYON_LIBSRC=$(ALCYON_LIBSRC)) \
	  python3 $(TOOLS)/corpus.py

# Link-level name hazards the byte comparison cannot see: truncation clashes,
# one address under two names, one name over two addresses.  Takes a directory
# -- handed a shell glob it used to scan one file's path and report a clean
# tree, which it did silently for a whole session before the guard went in.
names: $(OMEGA_OBJS)
	@python3 $(TOOLS)/omega_verify.py "$(OPRG)" $(OMEGA_OBJS) | \
	   awk '/found at/ {print $$1, $$2, $$NF}' > $(BUILD)/ranges.txt
	@python3 $(TOOLS)/namecheck.py $(OSRC) $(BUILD)/ranges.txt

# Link the whole of OMEGA.PRG and compare it with the original, region by
# region.  Needs build/ranges.txt, so it runs names first.  Fails until the
# program is byte-identical.
omega-prg: names
	@python3 $(TOOLS)/omega_prg.py --build $(BUILD) --out $(BUILD)/omega.prg

clean:
	@rm -rf $(BUILD)

# A compiler or assembler change invalidates every object.  Without this, make
# keeps the objects it already has, and a before/after comparison of a c168
# change silently compares a build to itself.
$(OMEGA_OBJS) $(OBJS): $(ALCYON)/bin/c168 $(ALCYON)/bin/c068 $(ALCYON)/bin/as68 \
                       $(ALCYON)/bin/cp68 $(ALCYON)/bin/optimize


# The shared headers in omega/ (tnkrec.h) are part of every C module's input.
$(OMEGA_CObj) $(OMEGA_OBJS): $(wildcard $(OSRC)/*.h)
