# OMEGA CCL Bytecode Reference — Phase 3 Analysis

## TNK File Format

The `.TNK` file is an authorized (compiled) cybertank. It contains the chassis configuration and compiled CCL bytecode.

### Header (0x00-0x7F)

```
Offset  Size  Field
0x00    2     Padding (00 00)
0x02    1     Tank class index (02=Sherman M1, 05=heavier, 0A=max)
0x03    1     Drive system (03=Light, 07=Heavy)
0x04    1     Fuel cells (01=300, 05-0A=more)
0x05    1     Weapon type (02=Explosive, 04-08=others)
0x06    1     Scanner type (02=basic, 05-0A=advanced)
0x07-0F 9     Special items flags (1 byte per slot: EnergyMiser, CommLink,
              RepairKit, ScannerLock, Listener, Jammer, Launcher, Shield, Accel)
0x10    1     Bytecode flags/version
0x11    1     Additional flags
0x12-13 2     Bytecode metadata (possibly length or checksum)
0x14-7F 108   User variable storage slots (zeroed initially)
```

### Bytecode (0x80+)

The CCL bytecode is a compact instruction format with 1-byte opcodes and variable-length operands. Branch targets are 2-byte big-endian absolute offsets within the bytecode region (relative to 0x80 in the file).

## Verified Opcode Table

### Movement Commands
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 01 | 2 | 40 | MOVE [TANK] FORWARD N |
| 02 | 2 | 40 | MOVE [TANK] BACKWARD N (probable) |
| 05 | 2 | 16 | TURN [TANK] LEFT N |
| 06 | 2 | 16 | TURN [TANK] RIGHT N |
| 07 | 3 | 16 | TURN [TANK] TO \<var\> |
| 26 | 1 | 16 | ALIGN TANK [WITH SCANNER] |

### Scanner Commands
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 15 | 2 | 10 | ROTATE SCANNER LEFT N |
| 16 | 2 | 10 | ROTATE SCANNER RIGHT N (probable) |
| 3A | 1 | 8 | SCAN FOR ENEMY TANK |

### Weapon Commands
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 1E | 1 | 40 | FIRE [WEAPON] AT [ENEMY] TANK |
| 5A | 1 | 40 | FIRE [WEAPON] AT TANK DIRECTION |
| 5C | 1 | 40 | FIRE [WEAPON] AT OBSTRUCTION |

### Detection Commands
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 24 | 1 | 4 | DETECT [OBSTRUCTION] AT TANK DIRECTION |
| 25 | 1 | 4 | DETECT [OBSTRUCTION] AT SCANNER DIRECTION |

### Conditional Branches (Scan Results)
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 3B | 3 | 1 | IF ENEMY TANK WAS FOUND THEN \<offset\> |
| 3C | 3 | 1 | IF ENEMY TANK WAS NOT FOUND THEN \<offset\> |
| 47 | 3 | 1 | IF [ENEMY] TANK [IS] WITHIN [WEAPON] RANGE THEN \<offset\> |
| 48 | 3 | 1 | IF [ENEMY] TANK [IS] BEYOND [WEAPON] RANGE THEN \<offset\> |

### Conditional Branches (Obstruction)
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 27 | 3 | 1 | IF [MOVEMENT IS] OBSTRUCTED THEN \<offset\> |
| 28 | 3 | 1 | IF [MOVEMENT IS] NOT OBSTRUCTED THEN \<offset\> (probable) |

### Flow Control
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 31 | 3 | 1 | BRANCH TO / GOTO \<offset\> |
| 32 | 3 | 1 | DO / GOSUB \<offset\> |
| 33 | 1 | 1 | RESUME / RETURN FROM DO |

### Variable Operations
| Op | Size | Cycles | CCL Equivalent |
|----|------|--------|----------------|
| 34 | 3+ | 1 | \<user_var\> = \<value\> (assignment) |
| 40 | 6 | 1 | IF \<var\> \<op\> \<val\> THEN \<offset\> (general conditional) |

### Opcode 0x40 Format (General Conditional)

```
40 VV OP VAL TT TT

VV = Variable reference:
  0x80 = user variable (index follows in assignment context)
  0xC0 = System variable: OBSTACLETYPE
  0xC3 = System variable: TANKDIR
  (more system variable codes TBD)

OP = Comparison operator:
  0x00 = equals (=)
  (other operators: <, >, <=, >=, <> — codes TBD)

VAL = Value to compare against (1 byte literal)

TT TT = Branch target offset (2 bytes big-endian)
```

## Cross-Reference Evidence

### ALPHA.TNK Destroy Capsule (offset 0x34)
```
Source:                         Bytecodes:
  Fire at enemy tank            1E
  Fire at enemy tank            1E
  Fire at enemy tank            1E
  Scan for enemy tank           3A
  If within range then Destroy  47 00 34
  Resume                        33
```
**100% confirmed match.**

### ALPHA.TNK Seek Capsule (offset 0x09)
```
Source:                              Bytecodes:
Seek:
  Do Onward                          32 00 1D
  Rotate Scanner Left 1              15 01
Look:
  Scan for enemy tank                3A
  If not found then Seek             3C 00 09
  If beyond range then Track         48 00 16
  Resume                             33
Track:
  Align tank with scanner            26
  Do Onward                          32 00 1D
  Branch to Look                     31 00 0E
```
**100% confirmed match.**

### VIPER.TNK Main Loop (offset 0x00)
```
Source:                              Bytecodes:
START:
  DO TANKSEARCH                      32 00 09
  DO ATTACKTANK                      32 00 34
  BRANCH TO START                    31 00 00
TANKSEARCH:
  DO FLIPDIR                         32 00 7B
  SCAN FOR ENEMY TANK                3A
  IF FOUND THEN TANKFOUND            3B 00 33
  ROTATE SCANNER LEFT 1              15 01
  DETECT AT TANK DIR                 24
  IF OBSTRUCTED THEN CHANGEDIR       27 00 1B
  MOVE FORWARD 1                     01 01
  BRANCH TO TANKSEARCH               31 00 09
```
**100% confirmed match.**

## DSN File Format

```
Offset  Size  Field
0x00    6     Tank name (null-padded ASCII)
0x06    2     Security/version flags
0x08    2     Tank class index
0x0A    1     Drive system
0x0B    1     Fuel cells
0x0C    1     Weapon type
0x0D    1     Scanner type
0x0E    14    Special items flags
0x20    var   CCL source code (CR+LF terminated ASCII text)
              Comments start with * in column 1
              Labels are unindented, commands are tab-indented
```

## Remaining Work

22 opcodes verified out of an estimated 50-60 total. Remaining opcodes to identify include:
- MOVE BACKWARD, TURN TO X Y, TURN TO FACE ENEMY HQ
- ROTATE SCANNER RIGHT, LOCK/UNLOCK SCANNER
- FIRE AT X Y, FIRE AT SCANNER DIRECTION  
- REPAIR commands (Internal, Armor, Treads, Scanner, Weapon)
- RAISE/LOWER SHIELD
- JAM SCANNER SIGNAL, LAUNCH REMOTE SCANNER
- IF TREADS FUNCTIONAL, IF WEAPON FUNCTIONAL, IF FUEL EMPTY, etc.
- IF SHIELD UP/DOWN, IF BEING SCANNED, IF KIT AVAILABLE
- GET DISTANCE TO, GET RANDOM, BEEP, SELF DESTRUCT, BREAK
- IF KEY PRESSED, TRANSMIT/RECEIVE (CommLink)
- Full variable encoding for all 39 system variables
- All comparison operators in opcode 0x40
