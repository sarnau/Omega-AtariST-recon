CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic

BUILD := build
TEST := $(BUILD)/test_ccl_vm
APP := $(BUILD)/omega_recon
MAC_APP := $(BUILD)/Omega-Reconstruction.app
MACOS := $(MAC_APP)/Contents/MacOS
RESOURCES := $(MAC_APP)/Contents/Resources
OBJC ?= clang

.PHONY: all app test run clean

all: $(APP) $(TEST)

app: $(MAC_APP)

$(BUILD):
	mkdir -p $(BUILD)

$(TEST): src/ccl_vm.c src/field.c src/simulation.c src/viewport.c tests/test_ccl_vm.c include/omega_ccl_vm.h include/omega_field.h include/omega_simulation.h include/omega_viewport.h | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude src/ccl_vm.c src/field.c src/simulation.c src/viewport.c tests/test_ccl_vm.c -o $@

$(APP): src/ccl_vm.c src/field.c src/simulation.c src/viewport.c src/main.c include/omega_ccl_vm.h include/omega_field.h include/omega_simulation.h include/omega_viewport.h | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude src/ccl_vm.c src/field.c src/simulation.c src/viewport.c src/main.c -o $@

$(MAC_APP): src/omega_app.m app/Info.plist | $(BUILD)
	mkdir -p "$(MACOS)" "$(RESOURCES)"
	cp app/Info.plist "$(MAC_APP)/Contents/Info.plist"
	$(OBJC) -fobjc-arc -framework Cocoa src/omega_app.m -o "$(MACOS)/Omega Reconstruction"

test: $(TEST)
	$(TEST)

run: $(APP)
	$(APP) ../Omega/OMEGA_USER/ALPHA.TNK 4

clean:
	rm -rf $(BUILD)
