# Reconstruction status

This is a work ledger, not a claim that the original source has been
recovered.  “Verified” means direct Macintosh disassembly in the loaded Ghidra
program unless noted otherwise.

The source-to-native results are maintained in
[`GHIDRA_TRUTH_AUDIT.md`](GHIDRA_TRUTH_AUDIT.md). Host safety checks and
callback interfaces are not mislabeled as original behavior.

| Subsystem | State | Current evidence / next boundary |
|---|---|---|
| CCL dispatcher | verified | `0x0002D33E`; accepts opcode `00..6B`, indexes the 108-entry handler table. Next: model dispatch timing and tank round scheduling. |
| CCL operand and labels | implemented + tested | `0x0002A1E8`, `0x0002A28A`; modern-host reference core in `src/ccl_vm.c`. |
| CCL control flow | partially implemented + tested | `0x0002B572`, `0x0002B53E`, `0x0002B530`, `0x0002C4EE`. Stack-overflow semantics are intentionally deferred until emulator validation. |
| CCL variable arithmetic | implemented + tested | `34`, `36`, `37` are transcribed from `0x0002C120`, `0x0002C148`, and `0x0002C17C`. Assignment masks its destination to five bits and clamps signed results to `0..100`. |
| CCL general conditional | implemented + tested | `40` byte-consumption/order is transcribed from `0x0002BDF6`. Its `=`, `<>`, `<`, `>`, `>=`, and `<=` encodings are correlated with original `.DSN` source and matching `.TNK` streams; the A5-relative switch used by `ccl_compare` is at `0x0002A336`. |
| CCL distance and random | implemented + tested | `59` is the native Chebyshev-distance calculation at `0x0002B434`. `68` and `69` call the original bounded random helper at `0x0002B490` / `0x0002B4A6`; the reference core injects this source rather than inventing its generator. |
| Direction geometry | implemented + tested | The exact 8-way direction decision tree at `0x0002A9D6` is available as `omega_ccl_direction_from_yx`; the same-coordinate edge case returns North. |
| Movement destination setup | implemented + tested | `01` and `02` use `ccl_set_move_destination` (`0x0002C2A8`) to produce a clamped 64×64-grid destination; collision and per-tick animation remain simulation-layer work. |
| Turning | implemented + tested boundary | `05`, `06`, and `07` exactly decode their operands and normalize directions as seen at `0x0002C8BA`, `0x0002C8D4`, and `0x0002C8EE`. Fuel, damage, and animation eligibility stay behind the `ccl_turn_tank` simulation callback (`0x0002AAAE`). |
| Scanner rotation | implemented + tested boundary | `15`, `16`, and `17` follow the native scanner-direction arithmetic at `0x0002C53A`, `0x0002C554`, and `0x0002C56E`; eligibility is deferred through the `ccl_turn_scanner` callback (`0x0002AA5A`). |
| Original-bytecode fixtures | started | The test suite executes the first two nested `DO` instructions from the original `ALPHA.TNK` and checks native PC/return-frame behavior. |
| Simulation scheduler | implemented + tested | `src/simulation.c` follows the dispatcher at `0x0002D33E`: tank iteration, cooldown decrement, instruction fetch only at destination, post-round callback, and alternating accelerated pass. Combat/scanning/movement resolution remain separate callbacks. |
| Host entry point | implemented + tested | `src/main.c` loads real `.TNK` bytecode and drives the reconstructed scheduler. It is an integration harness, not the unrecovered classic-Mac Toolbox application entry point. |
| Per-tick movement geometry | implemented + tested boundary | `omega_simulation_advance_tank` implements the one-step-toward-destination geometry from `0x0002A742` as called by mover `0x0002CBE8`. The collision/world decision is explicitly injected; rejection performs the native target-cancel behavior (`0x0002CBA4`). |
| CCL opcode handlers | mapped | All 108 native handler addresses are named in Ghidra. Next: recover comparison switch entries, then add movement and scanner operations one at a time. |
| CCL known defects | preserved in core where applicable | `10`, `11`, `1F`, `20` leave their labels unconsumed; `66`, `67` require a dedicated compatibility test; `58` over-clears CommLink data. |
| Tank/file formats | preliminary draft exists | `files/omega_src/file_formats.c` is useful prior work but has not been revalidated field-by-field. Next: canonical reader with raw fixture tests. |
| Simulation | not reconstructed | Existing draft is not yet compile-clean; recover the tank state layout and deterministic tick loop before translating gameplay. |
| Rendering, UI, sound | not started | Needs emulator capture and resource-by-resource analysis. |

## Guardrails

* Do not promote older decompiler pseudocode into the reference core without a
  Macintosh address and a test.
* Do not use host pointers for original 68k program counters or return frames.
* Do not “fix” known original behavior in compatibility mode.
* A C function name is a reconstruction name; original symbol names are absent
  unless recovered from a resource or debug artifact.

## Next implementation slice

Implement movement and scanner operations with compiled-tank fixtures, without
prematurely inventing graphics or combat rules.
