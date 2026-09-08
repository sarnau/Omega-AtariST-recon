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
CFLAGS  = $(S)
CG      = -p -b -r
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

.PHONY: all verify compare corpus omega clean toolchain tools tools-clean
all: verify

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
OMEGA_OBJS = $(BUILD)/crunts1.o $(BUILD)/cmd2.o $(BUILD)/gemdos.o \
             $(BUILD)/fileio.o $(BUILD)/string.o \
             $(BUILD)/strsearch.o

# OMEGA-only modules, written from Ghidra's typed decompilation.
$(BUILD)/gemdos.o: CG :=
$(BUILD)/gemdos.o: ASFLAGS :=
$(BUILD)/gemdos.o: OPTR :=
$(BUILD)/gemdos.o: OPTX := -x
$(BUILD)/gemdos.o: $(OSRC)/gemdos.c | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

$(BUILD)/fileio.o: CG :=
$(BUILD)/fileio.o: ASFLAGS :=
$(BUILD)/fileio.o: OPTR :=
$(BUILD)/fileio.o: OPTX := -x
$(BUILD)/fileio.o: $(OSRC)/fileio.c | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

$(BUILD)/string.o: CG :=
$(BUILD)/string.o: ASFLAGS :=
$(BUILD)/string.o: OPTR :=
$(BUILD)/string.o: OPTX := -x
$(BUILD)/string.o: $(OSRC)/string.c | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

$(BUILD)/strsearch.o: CG :=
$(BUILD)/strsearch.o: ASFLAGS :=
$(BUILD)/strsearch.o: OPTR :=
$(BUILD)/strsearch.o: OPTX := -x
$(BUILD)/strsearch.o: $(OSRC)/strsearch.c | toolchain
	@mkdir -p $(BUILD)
	@$(CC) $< $(BUILD)

omega: $(OMEGA_OBJS)
	@python3 $(TOOLS)/omega_verify.py "$(OPRG)" $(OMEGA_OBJS)

# Build the same sources with both toolchains and compare the objects.
# The emulated side runs the kit's own binaries, which have no -s/-r: those
# flags select Origin's compiler revision and exist only in our sources.  So
# compare runs both sides as the kit's revision -- it checks that the native
# tools match the originals, which is what it is for, not the reconstruction.
# Sections where the two toolchains are expected to disagree.  Nothing, now:
# the objects are identical.  Any entry appearing here again is a regression.
KITREV := S= CG= OPTR= OPTX= CFLAGS= CGFLAGS= OPTFLAGS= AS_J= AS_Q= AS_K=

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
# broader than the ten functions of COMMAND.PRG.
corpus:
	@ALCYON=$(ALCYON) python3 $(TOOLS)/corpus.py

clean:
	@rm -rf $(BUILD)
