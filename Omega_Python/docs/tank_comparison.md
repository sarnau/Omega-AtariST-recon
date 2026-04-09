# OMEGA Bundled Cybertanks — Comparative Analysis

I disassembled all nine cybertanks shipped with the game (`disk/*.TN` plus
`disk/USER/VIPER.TNK`) and grouped them by AI behavior. The key finding:
**only five distinct scripts exist across nine tanks**. Several tanks share
identical p-code byte-for-byte, differing only in the hardware loadout the
script runs on.

## Equipment table

| Tank         | Class      | Drive      | Weapon      | Scanner    | Fuel | Specials                                       |     Cost | p-code |
| ------------ | ---------- | ---------- | ----------- | ---------- | ---- | ---------------------------------------------- | -------: | -----: |
| **DINKY**    | Sherman M7 | Light      | Explosive   | 20 Hm/45°  | 300u | —                                              |   $1,000 |    123 |
| **VIPER**    | Sherman M7 | Light      | Explosive   | 20 Hm/45°  | 300u | —                                              |   $1,000 |    141 |
| **BUSTER**   | Mercury    | Light      | Laser       | 35 Hm/60°  | 300u | Launcher                                       |   $2,975 |    178 |
| **DUCKY**    | Mercury    | Dual-Turbo | Turbo Laser | 50 Hm/45°  | 700u | Energy Miser                                   |   $3,500 |    194 |
| **INTREPID** | Britannia  | Light      | Turbo Laser | 50 Hm/90°  | 700u | Scanner Lock, Launcher                         |   $4,950 |    371 |
| **EIDOLON**  | Bentley    | Light      | Gauss Gun   | 50 Hm/90°  | 700u | Energy Miser, Scanner Lock, Launcher           |   $5,850 |    371 |
| **PANDA**    | Bentley    | Light      | Gauss Gun   | 50 Hm/90°  | 700u | Energy Miser, Accelerator                      |   $6,575 |    351 |
| **MIRAGE**   | Bentley    | Dual-Turbo | Nuke        | 50 Hm/90°  | 600u | Energy Miser, Accelerator                      |   $7,975 |    351 |
| **OGRE**     | Bentley    | Dual-Turbo | Nuke        | 50 Hm/90°  | 600u | Energy Miser, Scanner Lock, Launcher, Accelerator | $9,225 |    477 |

## The five script families

### Family A — "Sweep & charge" (DINKY, VIPER)

The most primitive AI, ~125 bytes. The whole program:

```
loop:
    SCAN ENEMY TANK
    if found → close+fire subroutine
    ROTATE SCANNER LEFT 1
    DETECT obstruction
    if blocked → random L/R turn until clear
    else MOVE FORWARD 1
combat:
    SCAN; if in range → FIRE; else align tank with scanner; MOVE 1
```

No locking, no remote scanning, no chase memory, no terrain reasoning beyond
"fire at obstruction or turn around". The tank wanders forward sweeping the
scanner one click per move; when it sees an enemy it walks straight at it
firing once per opportunity. VIPER differs from DINKY in one tiny detail —
it toggles a state bit (`UV0`) so successive obstacle hits alternate L/R
instead of being random. Otherwise the two are functionally interchangeable.

### Family B — "Remote scout & double-tap" (BUSTER)

Adds the **Launcher** as an intelligence multiplier (~178 bytes):

```
loop:
    SCAN; if enemy in range → FIRE x2 → repeat
    if scanner has rotated 8 steps with no contact:
        if no remote yet launched → LAUNCH REMOTE → save remote's enemy XY
        TURN TO (enemyX, enemyY); GET DISTANCE
        if dist ≤ 4 → fall through to close-combat block
        else: detect → if obstruction is HQ walk around it; else fire it;
              MOVE forward by OBSTACLEDIST-1
        repeat
close-combat block:
    SCAN x5 attempting re-acquire
    if still nothing → SCAN FOR CLOSEST OBJECT and fire at it (or HQ)
```

The remote scanner gives BUSTER an early game advantage by populating
`ENEMYX/Y` from outside its own scanner range. The double-tap firing pattern
(FIRE+FIRE in the same iteration) is its hallmark.

### Family C — "Spiral hunter" (DUCKY)

DUCKY's script (~194 bytes) is unique: it does not walk in straight lines.
Search uses 8 scanner rotations covering the full circle, then advances one
tile in the direction least obstructed by water, incrementing a "spiral
counter" so that every N moves it turns left one click. The combat block
engages from up to 15 hectometers (Manhattan distance), turning toward the
enemy and probing for clear shots — if an obstruction is in the way it tries
9 different scanner angles before giving up. The fire loop alternates SCAN
with FIRE so DUCKY constantly re-acquires after each shot, exploiting Turbo
Laser's low cycle cost (30 ticks vs Nuke's 50).

This is the most "kinetic" of the simpler scripts: faster drive + faster
weapon + a search pattern that systematically covers ground.

### Family D — "Closed-loop kiter" (INTREPID, EIDOLON, OGRE)

The 371-byte script in INTREPID and EIDOLON is **byte-identical**. OGRE
extends it to 477 bytes by adding two extras: a tracked retreat distance
(`UV9`) and an HQ-pyramid walk-around path. All three share the same
skeleton:

```
main:
    DO sweep_with_lock_subroutine
    if enemy beyond range → CHASE
    else                  → ENGAGEMENT_LOOP

sweep_with_lock (4-quadrant 90° rotation, persists last seen XY):
    SCAN; if found → LOCK SCANNER → return
    ROTATE SCANNER RIGHT 2; counter ≤ 4

chase: Manhattan-walk toward saved (UV0,UV1), realigning scanner each step
       on obstruction: nuke it (or detour around HQ)

engagement:
    if in range → FIRE (twice in INTREPID/EIDOLON, fire+retreat-1 in OGRE)
    if lock lost → restore last-known XY and re-sweep
    if not facing → TURN TO ENEMY
    DETECT forward; if water → break out, if blocked → FIRE OBSTRUCTION
    advance and repeat
```

The Scanner Lock special is the heart of this family: once locked, the
engine's `scanner_lock_calculation` auto-tracks the target every tick, so
the script doesn't need to re-scan to refresh `ENEMYX/Y`. INTREPID/EIDOLON
simply close until firing range and double-tap; **OGRE alone** measures how
many tiles it advanced with `UV9` and retreats the same number after firing
— it kites instead of brawls. OGRE also patiently waits up to 90 ticks
(`UV10`) for an approaching enemy to walk into range before committing to
advance.

### Family E — "Aggressive sweep with corner-retreat" (PANDA, MIRAGE)

PANDA and MIRAGE share an **identical** 351-byte script that is structurally
different from Family D:

```
loop:
    SCAN x4 (rotating left 2 between each) → if found → engage
    if INTDAMAGE >= 60 → PANIC: retreat to (1,1) corner and snipe from there
    DETECT forward; if blocked, scan-rotate 4 more times trying to find a target
    after 8 misses with no engagement → fire forward, turn left
    MOVE forward; loop

engage:
    save (UV4,UV5) = enemy XY
    TURN TO enemy; SCAN; if in range → close combat
    DETECT forward; if blocked & not water:
        if obstacle is a tank ←→ left-turn-and-fire spiral
        else FIRE forward; MOVE
    re-acquire enemy via 4-quadrant scan

close combat:
    if INTDAMAGE >= 60 → PANIC
    FIRE x2 → MOVE BACKWARD 1 → wait up to 15 scans for enemy → repeat

panic:
    walk to (1,1) corner; from there scan dirs 2 and 4 only;
    fire 4 times in a row when locked, refusing to leave the corner
```

The defining feature is the **damage-triggered panic mode** at
`INTDAMAGE >= 60`. Once seriously hurt, the tank retreats to the (1,1)
corner and snipes from cover, refusing to ever leave again. It's the only
family that has a "wounded" state. The combat loop also fires four times in
a row from the corner (vs two from Family D), banking on the high scanner
range to keep the enemy locked while it shoots.

## Strength ranking

Strength is a function of: weapon damage × cycles, scanner range and lock,
drive speed × fuel, chassis armor, AI sophistication, and special items.
Ordered roughly best → worst:

| #   | Tank         | Strength | Why                                                                                                                                                                                                                          |
| --: | ------------ | -------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
|   1 | **OGRE**     | ★★★★★    | Top of every axis: Bentley armor, Nuke, fastest drive, widest scanner, Scanner Lock + Launcher + Accelerator + Energy Miser, and the only script that **kites** (fire + retreat one tile). Most sophisticated AI.            |
|   2 | **MIRAGE**   | ★★★★½    | Same chassis, drive, and weapon as OGRE but **no Scanner Lock and no Launcher**, so re-acquiring after the target moves takes a full sweep. Has the corner-retreat panic mode for survivability. Loses head-to-head with OGRE because it can't kite and can't auto-track. |
|   3 | **PANDA**    | ★★★★     | Bentley + Gauss Gun + 50 Hm/90° + same AI as MIRAGE, but downgraded to a Light drive (Speed 1) and Gauss instead of Nuke. The 4× burst-fire from the corner can finish wounded tanks fast, and Gauss's range matches the scanner well. Slower than MIRAGE — loses initiative. |
|   4 | **EIDOLON**  | ★★★½     | Bentley + Gauss Gun, with **Scanner Lock + Launcher** instead of the panic mode and Accelerator. The auto-track is a real combat advantage against any non-locking enemy, but it lacks PANDA's corner-snipe survivability and Gauss < Nuke per shot. |
|   5 | **INTREPID** | ★★★      | **Same script as EIDOLON**, but downgraded from Bentley to Britannia chassis and Gauss to Turbo Laser. Faster cycle cost on its weapon (30 vs 40) so it gets more shots, but per-shot damage is much lower, and the chassis takes more incoming damage. Lock + Launcher are still its key edges. |
|   6 | **DUCKY**    | ★★½      | Speed-and-spam build: Mercury (amphibious!) + Dual-Turbo + Turbo Laser. Unique spiral search and 15-Hm engagement range mean it engages first. No lock, no launcher, no shield, no repair, weaker chassis — wins by attrition or loses fast. |
|   7 | **BUSTER**   | ★★       | Mercury + Laser + 35 Hm/60° + Launcher. The remote scanner gives early intel and the double-tap is solid, but no lock, no Energy Miser (so fuel is tight on the 300u tank), and the script has no panic / retreat behavior. Loses to anything Bentley-class. |
|   8 | **DINKY**    | ★        | Beginner reference build. Sherman M7, Light drive, Explosive, smallest scanner, no specials. Wanders, fires once when in range, hopes for the best. Often beats VIPER only because of the random-turn dither.                |
|   9 | **VIPER**    | ★        | Player-sample tank in `USER/`. Same equipment and ~same script as DINKY (just deterministic L/R alternation instead of random). Effectively tied with DINKY at the bottom; their fights come down to spawn position.        |

## Patterns across the lineup

1. **Code reuse, hardware variation.** The original developers wrote roughly
   five AI scripts and remixed equipment around them. INTREPID and EIDOLON
   are byte-identical p-code; PANDA and MIRAGE are byte-identical p-code;
   DINKY and VIPER are nearly identical. OGRE is the *only* tank with a
   fully bespoke script (it's 477 bytes vs the next-largest 371).

2. **Two competing "advanced" philosophies.**
   - **Family D (OGRE/EIDOLON/INTREPID):** Lock-on auto-tracking + Launcher
     for early intel. Engages from range, tracks targets across LOS breaks.
   - **Family E (MIRAGE/PANDA):** No lock, but *damage-aware* retreat and a
     multi-fire corner-snipe routine. Trades situational awareness for
     survivability.
   - OGRE alone fuses both philosophies — lock-tracking from D, plus a
     "step backward after each shot" kite that achieves similar safety to E
     without retreating to a corner.

3. **Scanner Lock is the single biggest force multiplier.** Every
   Bentley/Britannia tank that has it (OGRE, EIDOLON, INTREPID) ranks above
   one that doesn't. With the lock the engine refreshes `ENEMYX/Y` on every
   tick from the live target position, so the tank doesn't need to keep
   scanning while it tracks.

4. **The Launcher (remote scanner) appears in every > $2,900 tank** except
   MIRAGE and PANDA. Once you can see the enemy without committing to a
   chase, the rest of combat becomes a positioning problem.

5. **Energy Miser is mandatory above ~$3,000.** It halves fuel drain per
   cycle, which makes the heavier drives and the longer scripts viable on a
   600–700u fuel budget. Every high-tier tank has it.

6. **No tank uses Shield, Repair Kit, Jammer, Listener, or CommLink.** The
   shipped lineup deliberately stays in the "offense > defense" half of the
   special-items table — these slots are left open for the player to invent
   counter-builds.

7. **Build cost is a near-perfect proxy for strength**, with two exceptions:
   PANDA ($6,575) probably loses to EIDOLON ($5,850) head-to-head because
   EIDOLON's lock is more impactful than PANDA's panic mode, and INTREPID
   ($4,950) is roughly tied with DUCKY ($3,500) — INTREPID's lock is offset
   by DUCKY's superior speed and engagement range.
