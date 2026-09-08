# Rebuild COMMAND.PRG from reconstructed source and check it against the original.
#
# The compiler passes run inside Hatari: the natively built c168 word-swaps long
# constants, so only `optimize` is trusted natively.  See FINDINGS.md.
#
#   make            rebuild what changed and verify
#   make verify     verify (rebuilding if needed)
#   make clean      discard everything generated

MCP    := /Users/sarnau/Downloads/Hatari/hatari-mcp
SRC    := $(CURDIR)/command
TOOLS  := $(CURDIR)/tools
BUILD  := $(CURDIR)/build
PRG    := $(CURDIR)/../Omega Game Code/AUTO/COMMAND.PRG

ASFLAGS =
HCC     = cd $(MCP) && ASFLAGS="$(ASFLAGS)" uv run python $(TOOLS)/hatari_cc.py
HEADERS = $(SRC)/osbind.h $(SRC)/basepage.h
OBJS    = $(BUILD)/crunts1.o $(BUILD)/cmd1.o $(BUILD)/cmd2.o
GROUND  = $(BUILD)/target/manifest.json

.PHONY: all verify clean
all: verify

# Ground truth, sliced out of the original at its own symbol boundaries.
$(GROUND): $(TOOLS)/extract_target.py
	@mkdir -p $(BUILD)
	python3 $(TOOLS)/extract_target.py "$(PRG)" $(BUILD)/target >/dev/null
	@echo "ground truth extracted from COMMAND.PRG"

# Hand-written runtime.  -n because the original's beq at 0x14 is word-sized.
$(BUILD)/crunts1.o: ASFLAGS := -n
$(BUILD)/crunts1.o: $(SRC)/crunts1.s
	@mkdir -p $(BUILD)
	$(HCC) $< $(BUILD)

# -n: every call in this module is a jsr in the original, including Load's
# recursive self-call.
$(BUILD)/cmd1.o: ASFLAGS := -n
$(BUILD)/cmd1.o: $(SRC)/cmd1.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(HCC) $< $(BUILD)

# No -n: this is the module whose two calls to PTPut are bsr.s in the original.
$(BUILD)/cmd2.o: $(SRC)/cmd2.c $(SRC)/osbind.h
	@mkdir -p $(BUILD)
	$(HCC) $< $(BUILD)

verify: $(GROUND) $(OBJS)
	@python3 $(TOOLS)/verify.py $(BUILD)

clean:
	rm -rf $(BUILD)
