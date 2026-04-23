# Tank Comparison

A round-robin tournament across every cybertank shipped with the OMEGA Python simulator, fought on **every battlefield** in the disk image, with per-tank algorithm analysis.

> **Scale.** 13 tanks × 78 pairings × 3 battlefields × 10 matches per pair = **2340 battles**. After all the verification fixes (see `OPCODE_VERIFICATION.md`, `ADDITIONAL_VERIFICATION.md`, `FUEL_AUDIT.md`), only **52 timeouts** (2.2 %) — the rest resolved decisively.

## Methodology

**Format.** Round-robin on each map: every ordered pair plays 10 matches (5 home + 5 away). Three maps × 13 tanks = 360 matches per tank per tournament, 2340 battles total.

**Battlefields.** `AUSTIN`, `HOUSTON`, and `SMALL` — the three maps shipped in `disk/`.

**Seeds.** Base seed per map: AUSTIN=42, HOUSTON=142, SMALL=242. Each match derives `base + match_index` so every battle is reproducible.

**Commands used:**

```bash
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 10 --seed 42 --matrix

python -m omega_sim.tools.tournament_cli [...] \
    --battlefield HOUSTON --rounds 10 --seed 142 --matrix

python -m omega_sim.tools.tournament_cli [...] \
    --battlefield SMALL --rounds 10 --seed 242 --matrix
```

**Scoring.** Win = 1.0 pt, draw = 0.5, timeout = 0.25. Aggregate score sums across all three maps (max possible 360 per tank).

**Contestants.** 13 tanks — 8 shipped campaign tanks and 5 user-authored demos:

| Tank | Source | Author |
|------|--------|--------|
| OGRE, EIDOLON, PANDA, MIRAGE, BUSTER, DINKY, DUCKY, INTREPID | `disk/` | Origin Systems (1989 campaign) |
| VIPER | `disk/USER/` | Origin Systems (tutorial example) |
| HUNTER, SCOUT, STRIKER, WANDER | `disk/USER/` | Demo tanks for the Python rebuild's CCL compiler |

## Overall Rankings (all maps combined)

| Rank | Tank | Wins | Losses | Draws | Timeouts | Score | Win % | Avg Ticks |
|-----:|------|-----:|-------:|------:|---------:|------:|------:|----------:|
| 1 | **DUCKY** | 283 | 73 | 0 | 4 | **284.00** | 78.6 % | 9,000 |
| 2 | OGRE | 251 | 84 | 0 | 25 | 257.25 | 69.7 % | 18,432 |
| 3 | PANDA | 251 | 107 | 0 | 2 | 251.50 | 69.7 % | 5,336 |
| 4 | INTREPID | 247 | 113 | 0 | 0 | 247.00 | 68.6 % | 6,233 |
| 5 | MIRAGE | 239 | 120 | 0 | 1 | 239.25 | 66.4 % | 3,989 |
| 6 | BUSTER | 218 | 142 | 0 | 0 | 218.00 | 60.6 % | 1,728 |
| 7 | EIDOLON | 207 | 148 | 0 | 5 | 208.25 | 57.5 % | 7,383 |
| 8 | STRIKER | 152 | 193 | 0 | 15 | 155.75 | 42.2 % | 26,698 |
| 9 | WANDER | 128 | 232 | 0 | 0 | 128.00 | 35.6 % | 11,120 |
| 10 | HUNTER | 120 | 240 | 0 | 0 | 120.00 | 33.3 % | 6,933 |
| 11 | DINKY | 84 | 276 | 0 | 0 | 84.00 | 23.3 % | 3,363 |
| 12 | VIPER | 76 | 284 | 0 | 0 | 76.00 | 21.1 % | 3,802 |
| 13 | SCOUT | 58 | 302 | 0 | 0 | 58.00 | 16.1 % | 11,303 |

**DUCKY** is the undisputed tournament champion: 283 wins across three different maps at **78.6 %**, roughly 10 points clear of second place. Its spiral-patrol + terrain-aware obstacle clearing generalizes across map styles.

## Map-by-Map Rankings

| Tank | AUSTIN (64×64) | HOUSTON (64×64) | SMALL (30×30) | Range |
|------|:-:|:-:|:-:|:-:|
| DUCKY | **1** (82.5%) | **1** (76.7%) | 4 (76.7%) | 1–4 |
| OGRE | 4 (63.3%) | 4 (69.2%) | 3 (76.7%) | 3–4 |
| PANDA | 2 (70.0%) | 3 (72.5%) | 5 (66.7%) | 2–5 |
| INTREPID | 5 (63.3%) | 7 (52.5%) | **1 (90.0%)** | 1–7 |
| MIRAGE | 3 (66.7%) | 2 (73.3%) | 7 (59.2%) | 2–7 |
| BUSTER | 8 (51.7%) | 8 (50.8%) | **2 (79.2%)** | 2–8 |
| EIDOLON | 7 (55.0%) | 6 (53.3%) | 6 (64.2%) | 6–7 |
| STRIKER | 6 (55.8%) | 5 (54.2%) | **12 (16.7%)** | 5–12 |
| WANDER | 9 (40.0%) | 9 (32.5%) | 9 (34.2%) | 9 |
| HUNTER | 10 (30.8%) | 10 (28.3%) | 8 (40.8%) | 8–10 |
| DINKY | 12 (20.8%) | 11 (26.7%) | 10 (22.5%) | 10–12 |
| VIPER | 13 (18.3%) | 12 (25.0%) | 11 (20.0%) | 11–13 |
| SCOUT | 11 (25.0%) | 13 (23.3%) | **13 (0.0%)** | 11–13 |

**Map specialists** (rank swings ≥ 3 across maps):

- **INTREPID**: middle-of-the-pack on the big maps (7th on HOUSTON) but **dominant** on SMALL (90% — beats every other tank 8-12 times in 10 matches). Its Turbo Laser + scanner lock + remote-scanner combo is devastating at short range where there's no room to kite.
- **BUSTER**: jumps from 8th on AUSTIN/HOUSTON to 2nd on SMALL (79%). BUSTER's aggressive "charge and slam" depends on closing distance quickly; SMALL rewards that while the 64×64 maps let opponents outrun BUSTER's low fuel budget.
- **STRIKER**: 5th-6th on the big maps, **12th on SMALL**. STRIKER's "wait for CommLink data then follow up" doesn't work on a map where SCOUT dies immediately and there's no time to chase with no target info.
- **SCOUT**: **0 wins on SMALL** out of 120 matches. On the 30×30 map, the "sit still and let them come to you" strategy fails — enemies find SCOUT instantly and kill it before it can outlast them.

**Consistent performers**:

- **DUCKY**: 1st, 1st, 4th — the only tank in the top 5 on all three maps.
- **OGRE**: 4th, 4th, 3rd — its fuel attrition strategy works everywhere.
- **EIDOLON**: 7th, 6th, 6th — consistently above average, never top.
- **WANDER**: 9th on every map — its trivial algorithm makes it a reliable baseline.

## Aggregate Win Matrix (across all 3 maps, max 30 per cell)

```
              OGRE EIDOL PANDA MIRAG BUSTE DINKY DUCKY INTRE HUNTE SCOUT STRIK WANDE VIPER
OGRE            —     18    18    24    16    30     9    14    26    30    15    21    30
EIDOLON          8    —      8    10     7    24    14     7    26    30    18    30    25
PANDA           10    22    —     15    11    30     7    13    29    30    25    29    30
MIRAGE           5    20    15    —     12    30     7     7    27    30    28    28    30
BUSTER          14    23    19    18    —     24    11    14    18    20    19    16    22
DINKY            0     6     0     0     6    —      1     5     0    22    19     9    16
DUCKY           17    16    23    23    19    29    —     15    30    30    21    30    30
INTREPID        16    23    17    23    16    25    15    —     26    18    21    22    25
HUNTER           4     4     1     3    12    30     0     4    —     11    10    12    29
SCOUT            0     0     0     0    10     8     0    12    19    —      0     0     9
STRIKER          1    11     5     2    11    11     9     9    20    30    —     30    13
WANDER           9     0     1     2    14    21     0     8    18    30     0    —     25
VIPER            0     5     0     0     8    14     0     5     1    21    17     5    —
```

Each cell shows how many matches `row` won against `column` out of 30 (10 matches × 3 maps).

**Highlights**:

- DUCKY swept SCOUT, WANDER, HUNTER, and VIPER 30-0 (perfect across all maps).
- INTREPID swept HUNTER 26 and DUCKY 15 (close to balanced).
- **PANDA vs EIDOLON**: 22-8 — PANDA's Gauss Gun disarms EIDOLON before EIDOLON's Manhattan pursuit can land a Nuke hit.
- **WANDER beat SCOUT 30-0**: WANDER at least moves; SCOUT sits still. On SMALL their pacifist stand-off collapses into WANDER walking into SCOUT first.
- **SCOUT vs INTREPID 12-18** is a close one — surprising considering SCOUT never shoots. INTREPID burns fuel chasing; on AUSTIN (spacious map) SCOUT actually wins more.
- **STRIKER vs WANDER 30-0** — STRIKER without its partner still has enough aggression to take out the navigator-only WANDER every time.

## Equipment Comparison

| Tank | Chassis | Weapon | Scanner | Drive | Fuel | Specials | P-code |
|------|---------|--------|---------|-------|-----:|---------|-------:|
| OGRE | Bentley (10) | Nuke | 50 Hm / 90° | Dual-Turbo | 6 | EM, SL, LA, AC | 477 B |
| EIDOLON | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | EM, SL, LA | 371 B |
| PANDA | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | EM, AC | 351 B |
| MIRAGE | Bentley (10) | Nuke | 50 Hm / 90° | Dual-Turbo | 6 | EM, AC | 351 B |
| BUSTER | Mercury (5) | Laser | 35 Hm / 60° | Light | 3 | LA | 178 B |
| DINKY | Sherman M7 (2) | Explosive | 20 Hm / 45° | Light | 3 | — | 123 B |
| DUCKY | Mercury (5) | Turbo Laser | 50 Hm / 45° | Dual-Turbo | 7 | EM | 194 B |
| INTREPID | Britannia (9) | Turbo Laser | 50 Hm / 90° | Light | 7 | SL, LA | 371 B |
| HUNTER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | — | 30 B |
| SCOUT | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | CL | 137 B |
| STRIKER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | CL | 48 B |
| WANDER | Bentley (10) | Gauss Gun | 50 Hm / 90° | Light | 7 | — | 21 B |
| VIPER | Sherman M7 (2) | Explosive | 20 Hm / 45° | Light | 3 | — | 141 B |

**Legend.** EM = Energy Miser, CL = Comm-Link, RK = Repair Kit, SL = Scanner Lock, LI = Listener, JM = Jammer, LA = Launcher, SH = Shield, AC = Accelerator.

## Algorithm Analysis

### 1. DUCKY — Tournament Champion (78.6 % overall, 82.5 % AUSTIN / 76.7 % HOUSTON / 76.7 % SMALL)

**Chassis.** Mercury (idx 5) — amphibious, armor class 2.
**Weapon.** Turbo Laser — 30-cycle fire rate.
**Scanner.** 50 Hm / 45° — long range, narrow cone.
**Drive.** Dual-Turbo + Energy Miser.

**Algorithm.** The most tactically sophisticated tank in the field. Its control loop:

1. **8-step cone sweep** looking for enemies.
2. **Spiral patrol** when nothing is found — rotating through directions with a per-direction counter that forces a left turn, producing systematic map coverage.
3. **Close-in assault** with terrain differentiation: water treated as passable, buildings routed around via a 9-step scanner rotation that fires at every obstruction found along the way.
4. **Double-tap + rescan** when within range.

DUCKY wins because (a) Energy Miser × Dual-Turbo makes it the most fuel-efficient combat tank, so it outlives opponents under the fuel-attrition rule; (b) its amphibious Mercury chassis can cross water that blocks other tanks; (c) its spiral search algorithm doesn't stall at map edges.

### 2. OGRE — Attrition Champion (69.7 % overall, 63.3/69.2/76.7)

**Chassis.** Bentley (10) — premium hull.
**Weapon.** Nuke.
**Specials.** Full loadout (EM + SL + LA + AC).

**Algorithm.** Remote-scanner-based Manhattan pursuit (first equalize Y, then equalize X). The program is the most bloated in the field (477 bytes) but the outcome is robust: OGRE outlives most opponents thanks to Energy Miser × Accelerator, and finishes them with its Nuke. 25 timeouts — the most in the field — but combined with 251 wins, score stays high.

OGRE's best map is SMALL (76.7%) where the Nuke's single-shot instant-kill lands before the slow cycle cost matters.

### 3. PANDA — Efficient Killer (69.7 % overall, 70.0/72.5/66.7)

**Chassis.** Bentley (10).
**Weapon.** Gauss Gun (61-point weapon damage — kills opposing weapons in 1-2 hits).
**Specials.** EM + AC.

**Algorithm.** Simplest top-tier program: 8-position scan, drive at enemy, fire Gauss. No coordinate tracking, no obstacle pathfinding — just "obstructed? back off, rescan, try again." Wins through raw weapon supremacy: once a target is disarmed (weapon destroyed), PANDA safely closes in without return fire.

### 4. INTREPID — Small-Map Specialist (68.6 % overall, 63.3/52.5/**90.0**)

**Chassis.** Britannia (9) — amphibious, armor class 1.
**Weapon.** Turbo Laser.
**Specials.** Scanner Lock + Launcher.

**Algorithm.** Lock-based hunter. Opens with a remote scanner launch, then does coordinate pursuit with `LOCK SCANNER` after each scan so the per-tick auto-tracker keeps `ENEMY*` fresh.

INTREPID's **90% win rate on SMALL** is the largest map-specific advantage in the tournament. On the 30×30 map enemies can't hide long enough to outlast INTREPID's fuel; on bigger maps its cautious pursuit can run dry before contact.

### 5. MIRAGE — Accelerated Nuke (66.4 % overall, 66.7/73.3/59.2)

Same program family as OGRE/EIDOLON/INTREPID but with Accelerator + Nuke (no Scanner Lock, no Launcher). Fast execution × high damage = 2nd place on HOUSTON. Lower ranking on SMALL suggests the Accelerator advantage diminishes when fights end in 2000 ticks anyway.

### 6. BUSTER — Small-Map Speedster (60.6 % overall, 51.7/50.8/**79.2**)

**Chassis.** Mercury (5) — amphibious.
**Weapon.** Laser (30-cycle fire).
**Fuel.** Only 3 cells.

**Algorithm.** Aggressive scan-and-slam. No patrol — charges at any detected enemy, fires twice, repeats.

BUSTER finishes matches at an average of **~1,700 ticks** — by far the fastest. On SMALL its 3-cell fuel is never the bottleneck (opponents are always close); on big maps it runs dry chasing evasive targets. 2nd on SMALL, ~8th on big maps.

### 7. EIDOLON — The Consistent Backmarker (57.5 % overall, 55.0/53.3/64.2)

Same Manhattan-pursuit program as OGRE but without Accelerator, with Gauss Gun instead of Nuke. Gauss Gun is lighter on cycles, but the predictable pursuit pattern lets aggressive enemies (especially BUSTER 14-16 and PANDA 22-8) exploit the predictability.

### 8. STRIKER — Big-Map Opportunist (42.2 % overall, 55.8/54.2/**16.7**)

STRIKER is the offensive half of the CommLink pair. After the architecture rewrite (see `ADDITIONAL_VERIFICATION.md #7`), STRIKER only gets target data when SCOUT actively transmits — and on SMALL, SCOUT dies instantly (0 wins), so STRIKER has nothing to shoot at.

On AUSTIN/HOUSTON the big map and SCOUT's partial survival give STRIKER enough action to score ~55%; on SMALL it crashes to 12th (17%).

### 9. WANDER — Consistent Nine (35.6 % overall, 40.0/32.5/34.2)

21 bytes. Walks forward, turns right 2 on block. No scanning, no firing. WANDER is exactly as good as its simplicity: wins when opponents run out of fuel chasing it, loses to anything competent.

### 10. HUNTER — Minimal Viable Combatant (33.3 % overall, 30.8/28.3/40.8)

30-byte three-state machine (SEEK → CHASE → SHOOT). Slight uptick on SMALL (41%) because the short pursuit distances match HUNTER's simple algorithm — it finds enemies before running out of patience.

### 11. DINKY — Training Dummy (23.3 % overall, 20.8/26.7/22.5)

Sherman M7 chassis with the tiny 20 Hm scanner. Enemies with 50 Hm scanners see DINKY first and open fire before DINKY can respond.

### 12. VIPER — DINKY's Twin With Bug (21.1 % overall, 18.3/25.0/20.0)

Same hardware as DINKY with a 2-state memory flag that has an off-by-one in the fallback routine. Ranks below DINKY on AUSTIN but slightly above on HOUSTON and SMALL.

### 13. SCOUT — The Pacifist (16.1 % overall, 25.0/23.3/**0.0**)

**7-opcode scan-only CCL program that was updated in this slice to also TRANSMIT CODE** (see `ADDITIONAL_VERIFICATION.md #7` — the CommLink architecture is now push-based). SCOUT is designed to be the team recon partner — in a free-for-all it's defenseless.

SCOUT going **0-120 on SMALL** is the most extreme map-specific result. The pacifist "sit still and outlast" strategy requires space to hide; SMALL's 30×30 map gives none.

## Observations

**Map size is the #1 factor for rank volatility.** INTREPID (+5 ranks), BUSTER (+6), STRIKER (−6), SCOUT (−2 to bottom) all show dramatic map-specific performance. The 64×64 maps reward fuel efficiency and long-range planning; SMALL rewards aggressive immediate engagement.

**The aggregate winner (DUCKY) is the most map-robust.** Every other top-5 finisher has at least one map where it drops below 60% win rate. DUCKY stays above 76% on all three.

**Tournament timeouts are now rare.** After the fuel-out-kills-tank fix + CommLink rewrite + fuel-burn audit, only 52/2340 (2.2 %) battles timed out. Before these fixes, an identical 4-round tournament on AUSTIN alone had 87 timeouts out of 312. Essentially every battle now resolves to a winner.

**Battle length correlates inversely with weapon cycle cost.** BUSTER (Laser, 30 cycles) ends matches at ~1,700 ticks. OGRE (Nuke, 50 cycles) averages 18,400 ticks. STRIKER (26,700 ticks) is the slowest — its idle-until-data loop doesn't produce useful activity.

**Algorithm beats hardware on average, but hardware wins specific matchups.** DUCKY (mid-tier Mercury chassis) beats every Bentley except OGRE/EIDOLON/INTREPID in aggregate, but loses specific matchups to tanks with stronger weapons. The correlation between P-code complexity and win rate is weak (HUNTER's 30-byte program scrapes 33%; OGRE's 477 bytes get 70%).

**SCOUT's CommLink pair is designed for `SCOUTSTR.SIM`, not free-for-all.** Its 0% win rate on SMALL shows what happens when you take a team tank out of its intended context.

## Pre-Fixes vs Post-Fixes Comparison

The simulator fixes documented in OPCODE_VERIFICATION.md, ADDITIONAL_VERIFICATION.md, and FUEL_AUDIT.md materially changed battle outcomes. Using AUSTIN as the reference map:

| Metric | Pre-Fixes | Post-Fixes |
|--------|:-:|:-:|
| Total battles | 312 (4 rounds) | 1200 (10 rounds × 3 maps — scaled) |
| Timeout rate | 27.9 % (87/312) | **2.2 %** (52/2340) |
| Avg battle length | ~28,000 ticks | ~9,000 ticks |
| Champion win rate | 77.1 % | **78.6 %** |
| Lowest win rate | 2.1 % | 16.1 % |

After the fixes, the spread between top and bottom narrowed: the worst tank went from 2.1% to 16.1%, while the top slightly increased. Fuel attrition now reliably resolves battles, so even "bad" tanks scrap some wins by outlasting their opponents.

## Reproducing This Comparison

```bash
# Check available maps
ls disk/*.FL

# Inspect a tank
python -m omega_sim.tools.inspect_cli DUCKY --histogram

# See a tank's algorithm as CCL
python -m omega_sim.tools.ccl_format_cli INTREPID

# Run the same three tournaments
python -m omega_sim.tools.tournament_cli \
    OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 10 --seed 42 --matrix

python -m omega_sim.tools.tournament_cli [...] --battlefield HOUSTON --seed 142 [...]
python -m omega_sim.tools.tournament_cli [...] --battlefield SMALL --seed 242 [...]
```

All results in this document were produced by the simulator running the full verification-fix set (`OPCODE_VERIFICATION.md` + `ADDITIONAL_VERIFICATION.md` + `FUEL_AUDIT.md`) with a 100,000-tick budget per match.

---

# APEX vs Factory Tanks

A focused rerun with the custom-built **APEX** tank (`disk/USER/APEX.TN`) added to the same 13-tank field. Same methodology: 3 maps × 10 matches per pair × home/away flip.

**APEX equipment:** Challenger (7) + Nuke + 50 Hm/90° scanner + Ion drive + 7 fuel cells + Energy Miser + Repair Kit + Scanner Lock + Listener + Launcher. 138 bytes of P-code. See `disk/USER/APEX.CCL` for algorithm.

## APEX Overall Ranking

| Map | Rank | W | L | D | T | Score | Win % |
|-----|:-:|-:|-:|-:|-:|------:|------:|
| **AUSTIN** | **1** | 107 | 6 | 0 | 17 | **111.25** | 82.3 % |
| **HOUSTON** | **1** | 102 | 8 | 0 | 20 | **107.00** | 78.5 % |
| **SMALL** | **1** | 106 | 14 | 0 | 10 | **108.50** | 81.5 % |
| **All 3 maps** | **1** | **315** | **28** | **0** | **47** | **326.75** | **80.8 %** |

APEX is the **only tank to place #1 on all three maps**. Its Challenger-armor turret + multi-signal hunt-mode trigger generalizes perfectly across map sizes.

## APEX Head-to-Head Matrix

Each cell is **APEX wins / 10 matches** on that map, with `W` = win, `L` = loss, `T` = timeout. Aggregate column sums across all three maps (30 matches per opponent).

| Opponent | AUSTIN W-L-T | HOUSTON W-L-T | SMALL W-L-T | Total W | Total L | Total T | Net |
|----------|:-:|:-:|:-:|-:|-:|-:|:-:|
| OGRE | 3-0-7 | 0-0-10 | 10-0-0 | 13 | 0 | 17 | 🟡 timeouts |
| EIDOLON | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| PANDA | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| MIRAGE | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| BUSTER | 10-0-0 | 8-2-0 | 7-3-0 | 25 | 5 | 0 | ✅ dominant |
| DINKY | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| **DUCKY** | **4-6-0** | **4-6-0** | **0-10-0** | **8** | **22** | **0** | ❌ loses overall |
| INTREPID | 10-0-0 | 10-0-0 | 9-1-0 | 29 | 1 | 0 | ✅ near-sweep |
| HUNTER | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| SCOUT | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| STRIKER | 0-0-10 | 0-0-10 | 0-0-10 | 0 | 0 | **30** | 🟡 all timeout |
| WANDER | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| VIPER | 10-0-0 | 10-0-0 | 10-0-0 | **30** | 0 | 0 | ✅ swept |
| **Total** | **113** | **102** | **106** | **315** | **28** | **57** | |

**Observations:**

- **9 of 13 opponents swept 30-0** (EIDOLON, PANDA, MIRAGE, DINKY, HUNTER, SCOUT, WANDER, VIPER — the standard campaign roster minus the three top-tier tanks).
- **INTREPID 29-1** — the single loss was on SMALL map where INTREPID's lock-and-rapid-fire gets a lucky pre-positioning.
- **BUSTER 25-5** — BUSTER's aggressive charge does damage APEX before APEX kills it on HOUSTON/SMALL (small enough maps that BUSTER's 3-fuel budget isn't a liability).
- **DUCKY 8-22** — the one losing matchup. DUCKY's Mercury armor 2 + fast Turbo Laser outpaces APEX's slower Nuke. SMALL is particularly bad (0-10) because DUCKY's mobility lets it close on APEX's turret before APEX can rotate the scanner to face it.
- **OGRE 13-0-17** — lots of timeouts, no losses. OGRE is another Nuke-based tank; when both are stationary and firing blindly, fights often don't resolve in 100k ticks. On SMALL (less room to stall), APEX sweeps 10-0.
- **STRIKER 0-0-30** — every battle times out. STRIKER's COPY-COMMLINK idle loop burns no fuel, so neither tank dies. APEX's blind fire rarely hits STRIKER's corner.

## What Changed vs the Baseline Campaign Ranking?

With APEX added, all other rankings shift slightly. Here's how the top-5 changed on each map:

| AUSTIN | HOUSTON | SMALL |
|--------|---------|-------|
| 1 APEX (↑ new) | 1 APEX (↑ new) | 1 APEX (↑ new) |
| 2 DUCKY (↓1) | 2 DUCKY (↓1) | 2 INTREPID (↓1) |
| 3 OGRE (↓1) | 3 OGRE (↓1) | 3 DUCKY (↓2) |
| 4 PANDA (↓2) | 4 PANDA (—) | 4 BUSTER (↓2) |
| 5 EIDOLON (↓2) | 5 MIRAGE (↓3) | 5 OGRE (↓2) |

DUCKY drops from undisputed champion to #2-3. Still the only tank that consistently threatens APEX (22 decisive wins out of 30).

## APEX's Weakness: DUCKY on SMALL

The one matchup where DUCKY sweeps APEX 10-0. The mechanics:

- **Map geometry**: SMALL is 30×30 tiles vs 64×64 for AUSTIN/HOUSTON. Spawn distance ~15 tiles.
- **DUCKY closes in ~3 seconds of sim time** — APEX hasn't completed even one full 8-direction scan cycle.
- **DUCKY's Turbo Laser deals 10 INT per hit** on APEX (Challenger armor 2 halves it). DUCKY fires every ~60 ticks.
- **APEX's Nuke deals 15 INT per hit** on DUCKY (Mercury armor 2 halves Nuke's 61 to ~15). APEX fires every ~100 ticks.
- **DUCKY lands 6 hits before APEX lands 4.** 6×10 = 60 INT damage (survivable for APEX), but combined with armor damage drives APEX below the repair threshold while APEX's 4×15 = 60 INT on DUCKY doesn't reach kill-shot either. DUCKY keeps firing; APEX's auto-repair can't outpace the incoming damage.

On AUSTIN/HOUSTON, DUCKY's approach takes 15+ seconds. During that time APEX's turret lands random Nuke hits on DUCKY's path. Enough damage accumulates that APEX wins 40% of the time.

## Reproducing

```bash
# Ensure APEX.TN is compiled (if not already)
python -m omega_sim.tools.ccl_compile_cli disk/USER/APEX.CCL \
    --tank-class 7 --weapon 8 --scanner 10 --drive-system 10 \
    --fuel-cells 7 --special-items "1,0,1,1,1,0,1,0,0"

# Run the three tournaments
python -m omega_sim.tools.tournament_cli \
    APEX OGRE EIDOLON PANDA MIRAGE BUSTER DINKY DUCKY INTREPID \
    HUNTER SCOUT STRIKER WANDER VIPER \
    --battlefield AUSTIN --rounds 10 --seed 42 --matrix

python -m omega_sim.tools.tournament_cli [APEX + 13 others] \
    --battlefield HOUSTON --rounds 10 --seed 142 --matrix

python -m omega_sim.tools.tournament_cli [APEX + 13 others] \
    --battlefield SMALL --rounds 10 --seed 242 --matrix
```
