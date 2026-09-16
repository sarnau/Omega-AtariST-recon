# Ghidra truth audit — reconstruction core

Audit target: the loaded Macintosh program `OMEGA_flat.bin` in Ghidra MCP,
2026-09-15. This covers all generated implementation files under
`reconstruction/src`; tests and Makefiles are host tooling, not recovered code.

## Direct native matches

| Reconstruction behavior | Macintosh evidence |
|---|---|
| Operand decoding | `ccl_read_operand` `0x2A1E8` |
| Big-endian label read | `ccl_read_address` `0x2A28A` |
| IF PC handling | `ccl_if_then` `0x2B572` |
| Branch / DO / RETURN | `0x2B53E`, `0x2B530`, `0x2C4EE` |
| DO overflow frame shift | `ccl_do_gosub` `0x2B4BE`; corrected in this audit to discard the oldest frame and retain depth 8 |
| Assign, add, subtract | `0x2C120`, `0x2C148`, `0x2C17C`, `0x2A24C` |
| Comparison operand order | `0x2BDF6` |
| Distance and random result write | `0x2B434`, `0x2B490`, `0x2B4A6` |
| Direction decision tree | `0x2A9D6` |
| MOVE operand forms | `0x2C36A`, `0x2C34A` |
| Tank/scanner turn operand forms | `0x2C8BA`, `0x2C8D4`, `0x2C8EE`, `0x2C53A`, `0x2C554`, `0x2C56E` |
| One-tile mover geometry / cancel | `0x2CBE8`, `0x2A742`, `0x2CBA4` |
| Scheduler iteration/cooldown order | `0x2D33E` |

## Host adaptations, not original-source claims

The original uses in-process pointers and fatal UI/error helpers. The
reconstruction uses checked program-relative offsets and explicit errors.
Random, turning, collision, damage, UI, and rendering callbacks are host-side
integration points, not recovered original functions. `main.c` is a host TNK
runner, not the classic Macintosh Toolbox entry point.

## Inferred rather than directly readable from the flat program

* The initialized X/Y direction-vector tables used by `0x2C2A8` are zero in
  the flattened image; their compass values are inferred from `0x2A9D6`.
* `ccl_compare` switch meanings derive from matching original `.DSN` source to
  `.TNK` output, since its A5-relative switch targets are unavailable in the
  flattened image.
* Scheduler fields named `alternate_pass` and `alternate_round_enabled` are
  structural interpretations of `0x2D33E`; their gameplay identity and initial
  state require an emulator trace.

## Still incomplete

Collision occupancy, fuel burn, cooldown tables, damage, firing, scanning,
shielding, Commlink, tank initialization, victory processing, UI, rendering,
and sound are not reconstructed. No code here claims they are.
