"""Battle record + deterministic replay.

A ``BattleRecord`` captures everything needed to reproduce a single
headless battle bit-for-bit AND everything needed to check that the
rerun ended the same way:

* the inputs — RNG seed, battlefield name, tank names, teams, tick
  budget and the two teams' HQ start squares (simcpu.strty/strtx,
  commons.h), which are an input read from the .SIM, not a result of
  placement (sim_runner.sim_roster; posset.c:133-134 is the only place
  the game rolls one, and that editor is not ported);
* the data fingerprints — a hash of each tank's p-code bytes and a
  hash of the battlefield's 64x64 tiles. These are what let a replay
  call ".TN/.FL file changed on disk between record and replay" a loud
  failure instead of silent divergence;
* the placement — each tank's start square as fldrnd.c rolled it,
  which pins the very first RNG draws of the battle;
* the outcome — winner_team, ticks, timed_out, the stall draw, the
  winners (endbatl.c:78-82: not stalled, R_ISDEAD clear, fuel left and
  a non-zero tmlive for the tank's team), the finishing places taken
  from killist (endbatl.c:83-91), and every per-tank counter.

The sim is already deterministic given a seed (``build_state`` seeds
the game's RNG, ``omega_sim.sim.rng``, a port of rand.c, and every
random choice in a battle is drawn from it), so replay verification is
just "rerun with the recorded inputs and compare every recorded
field". A single mismatched fuel level, placing or damage counter
trips the comparison.

Wire-up in ``main.py``:

    python main.py --headless --tank1 OGRE --tank2 EIDOLON --seed 42 \
        --record /tmp/ogre_eid.json
    python main.py --replay /tmp/ogre_eid.json

The replay mode reads the setup entirely from the record file and
ignores most other flags; it prints a diff and exits 1 on any
mismatch, 0 otherwise. Intended for:

* regression pinning (commit the JSON, assert determinism in CI),
* bisecting nondeterminism bugs (record passing HEAD, replay against
  the suspect commit to see which counters diverged),
* bug reports (attach the JSON so a maintainer can reproduce).

The format is a flat JSON dict carrying a ``version``:

* version 1 stored only seed / battlefield / tanks / teams /
  max_ticks / p-code hashes and winner_team + ticks + timed_out +
  per-tank counters;
* version 2 adds ``winners``, ``placings``, ``stalled``,
  ``start_squares``, ``start_positions`` and ``battlefield_hash``,
  and widens each outcome dict with ``destroyed``, ``won``, ``place``
  and ``wins``.

Version 1 files still replay: every version-2 field defaults to
``None``, which ``verify_replay`` reads as "not recorded, skip this
check" and reports as a note in its output, and the per-tank
comparison only walks the keys the record actually carries.
"""

import hashlib
import json
from dataclasses import asdict, dataclass, field, fields
from typing import List, Optional

from omega_sim.tools.battle import (
    BattleResult, TankOutcome, build_state, run_headless_battle,
)


RECORD_VERSION = 2
# Versions ``load_record`` accepts. Older ones replay with the checks
# they have no data for skipped (see ``verify_replay``).
SUPPORTED_VERSIONS = (1, 2)


@dataclass
class BattleRecord:
    """Fully-specified reproducible battle.

    A record only makes sense if ``seed`` is not ``None`` — without a
    seed the tank placement is nondeterministic and replay can't
    verify anything. ``save_record`` enforces this.

    Every field added after version 1 defaults to ``None``, which
    means "this record does not carry it"; ``verify_replay`` skips the
    matching check and says so. ``[]`` and ``False`` are recorded
    values, ``None`` is an absent one — a battle with no winner stores
    ``winners: []``, not ``null``.
    """

    seed: int
    battlefield: str
    tank_names: List[str]
    teams: List[int]
    max_ticks: int
    # Hash of each tank's p-code bytes (sha256 hexdigest, parallel to
    # ``tank_names``). Catches ``.TN`` version drift during replay.
    tank_pcode_hashes: List[str]
    # Result fields — populated after the battle runs.
    winner_team: int
    ticks: int
    timed_out: bool
    outcomes: List[dict] = field(default_factory=list)
    # --- version 2 ----------------------------------------------------
    # Roster slots endbatl.c awarded a win to, and the 0-based
    # finishing places parallel to ``tank_names`` (0 for a survivor).
    winners: Optional[List[int]] = None
    placings: Optional[List[int]] = None
    # The STALL_MAX draw (status.h:13, STALL_MAX = 5120 passes without
    # a move step or a shot), which pays nobody.
    stalled: Optional[bool] = None
    # Input: the teams' HQ squares, ``[[strty0, strtx0], [strty1,
    # strtx1]]``. A row of 0 means "no HQ for that team".
    start_squares: Optional[List[List[int]]] = None
    # Output: each tank's square right after batlset.c/fldrnd.c placed
    # it, ``[[TANKY, TANKX], ...]`` parallel to ``tank_names``.
    start_positions: Optional[List[List[int]]] = None
    # sha256 of the battlefield's tiles as loaded from disk. Catches
    # a ``.FL``/``.FLD`` edit, which moves every placement.
    battlefield_hash: Optional[str] = None
    version: int = RECORD_VERSION

    def to_json(self) -> str:
        return json.dumps(asdict(self), indent=2, sort_keys=True)


def hash_pcode(pcode: bytes) -> str:
    return hashlib.sha256(pcode).hexdigest()


def hash_battlefield(battlefield) -> str:
    """sha256 over a battlefield's 64x64 tile bytes.

    Takes a ``Battlefield`` or a bare row-major grid. Hash the grid as
    loaded from disk, never a ``SimState``'s copy — that one already
    has the HQ pyramids, tank flags and craters painted into it.
    """
    grid = getattr(battlefield, 'grid', battlefield)
    blob = b''.join(bytes(int(cell) & 0xFF for cell in row) for row in grid)
    return hashlib.sha256(blob).hexdigest()


def _pairs(seq) -> List[List[int]]:
    """Normalize a sequence of (row, col) pairs to JSON's list-of-lists.

    A live record holds tuples, a loaded one lists; comparing the two
    has to see them as equal.
    """
    return [[int(a), int(b)] for a, b in seq]


def start_snapshot(state):
    """``(start_squares, start_positions)`` of a freshly built state.

    Call it before the first tick: the positions are where batlset.c
    put each tank, which the battle then moves away from.
    """
    squares = _pairs(zip(state.strty, state.strtx))
    positions = _pairs((t.get_var('TANKY'), t.get_var('TANKX'))
                       for t in state.tanks)
    return squares, positions


def outcome_to_dict(o: TankOutcome) -> dict:
    """The per-tank counters a record stores, as plain JSON types.

    ``destroyed``/``won``/``place``/``wins`` came in with version 2;
    the replay comparison walks the recorded keys, so a version-1
    record simply has fewer of them to check.
    """
    return {
        'name': o.name, 'team': o.team, 'alive': o.alive,
        'fuel': o.fuel,
        'armor_dmg': o.armor_dmg, 'int_dmg': o.int_dmg,
        'tread_dmg': o.tread_dmg, 'scan_dmg': o.scan_dmg,
        'weap_dmg': o.weap_dmg,
        'destroyed': o.destroyed, 'won': o.won,
        'place': o.place, 'wins': o.wins,
    }


def build_record(*, seed: int, battlefield: str, tank_names: List[str],
                 teams: Optional[List], max_ticks: int,
                 tank_pcode_hashes: List[str],
                 battlefield_hash: Optional[str],
                 start_squares, start_positions,
                 result: BattleResult) -> BattleRecord:
    """Assemble a ``BattleRecord`` from a battle that already ran.

    The one place that maps a ``BattleResult`` onto the record format,
    so ``record_battle`` here and ``main.py --record`` (which runs the
    battle itself and must not run it twice) cannot drift apart.
    """
    return BattleRecord(
        seed=seed,
        battlefield=battlefield,
        tank_names=list(tank_names),
        teams=list(teams) if teams is not None else [0] * len(tank_names),
        max_ticks=max_ticks,
        tank_pcode_hashes=list(tank_pcode_hashes),
        winner_team=result.winner_team,
        ticks=result.ticks,
        timed_out=result.timed_out,
        outcomes=[outcome_to_dict(o) for o in result.outcomes],
        winners=list(result.winners),
        placings=list(result.placings),
        stalled=bool(result.stalled),
        start_squares=_pairs(start_squares),
        start_positions=_pairs(start_positions),
        battlefield_hash=battlefield_hash,
        version=RECORD_VERSION,
    )


def record_battle(game_data, *, tank_names: List[str],
                  battlefield: str, teams: Optional[List[int]],
                  seed: int, max_ticks: int,
                  start_squares=None) -> BattleRecord:
    """Run one headless battle and capture its full record.

    Seeds the RNG, builds state, snapshots the placement, runs to
    completion, then assembles a ``BattleRecord`` including the tank
    p-code hashes and the battlefield hash. The returned record is
    ready to hand to :func:`save_record`.
    """
    if seed is None:
        raise ValueError('record_battle requires a deterministic seed')

    # Resolve tank objects up-front so we can snapshot their p-code
    # hashes independently of build_state's tank loading.
    tanks = [game_data.load_tank(n) for n in tank_names]
    hashes = [hash_pcode(t.pcode) for t in tanks]
    bf_hash = hash_battlefield(game_data.load_battlefield(battlefield))

    state = build_state(
        game_data, tank_names, battlefield,
        teams=teams, seed=seed, start_squares=start_squares,
    )
    squares, positions = start_snapshot(state)
    result = run_headless_battle(state, max_ticks=max_ticks)

    return build_record(
        seed=seed, battlefield=battlefield, tank_names=tank_names,
        teams=teams, max_ticks=max_ticks, tank_pcode_hashes=hashes,
        battlefield_hash=bf_hash, start_squares=squares,
        start_positions=positions, result=result,
    )


def save_record(record: BattleRecord, path: str) -> None:
    """Serialize a ``BattleRecord`` to JSON on disk."""
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write(record.to_json())


def load_record(path: str) -> BattleRecord:
    """Load a ``BattleRecord`` written by :func:`save_record`.

    Accepts every version in ``SUPPORTED_VERSIONS``; the fields a
    younger format didn't have stay ``None`` and their checks are
    skipped at replay time. Raises ``ValueError`` on an unknown
    version or an unknown field so a file from a future schema is
    refused instead of silently half-read.
    """
    with open(path, encoding='utf-8') as fh:
        data = json.load(fh)
    version = data.get('version', 0)
    if version not in SUPPORTED_VERSIONS:
        raise ValueError(
            f'{path}: unsupported record version {version} '
            f'(supported: {", ".join(str(v) for v in SUPPORTED_VERSIONS)})'
        )
    known = {f.name for f in fields(BattleRecord)}
    unknown = sorted(set(data) - known)
    if unknown:
        raise ValueError(
            f'{path}: unknown record field(s) {", ".join(unknown)} — '
            f'written by a newer version of this tool?'
        )
    return BattleRecord(**data)


@dataclass
class ReplayVerification:
    """Result of a single ``verify_replay`` call.

    ``notes`` lists the checks that were skipped because the record
    predates them; they are printed whether the replay matched or not,
    so "REPLAY OK" never hides the fact that half the outcome went
    unverified.
    """

    success: bool
    differences: List[str] = field(default_factory=list)
    replay_result: Optional[BattleResult] = None
    notes: List[str] = field(default_factory=list)

    def format(self) -> str:
        if self.success:
            lines = ['REPLAY OK']
        else:
            lines = ['REPLAY MISMATCH:']
            for d in self.differences:
                lines.append(f'  {d}')
        for n in self.notes:
            lines.append(f'  note: {n}')
        return '\n'.join(lines)


def _name(record: BattleRecord, idx: int) -> str:
    if 0 <= idx < len(record.tank_names):
        return record.tank_names[idx]
    return f'#{idx}'


def _named(record: BattleRecord, indices) -> str:
    if not indices:
        return '[] (nobody)'
    return f'{list(indices)} ({", ".join(_name(record, i) for i in indices)})'


def verify_replay(record: BattleRecord, game_data) -> ReplayVerification:
    """Rerun ``record`` and compare against the stored outcome.

    Checks, in order:

    1. Data fingerprints: the p-code hashes of the loaded tanks and
       the hash of the battlefield on disk. If a ``.TN`` or a ``.FL``
       has changed the replay is structurally invalid — placement and
       every tick after it are drawn against different data — so we
       report that and don't waste time running the sim.
    2. Placement: the HQ start squares the state ended up with and the
       square each tank was placed on. These pin the battle's very
       first RNG draws, so a mismatch here localises a divergence to
       setup rather than to the VM.
    3. Outcome: winner_team / ticks / timed_out / stalled, the winner
       list, the finishing places, and every per-tank counter the
       record carries.

    Checks 2 and 3 skip any field a version-1 record doesn't carry,
    and each skip is reported in ``notes``.

    The verification never raises on a mismatch — the caller gets
    a ``ReplayVerification`` with ``success=False`` and a list of
    every divergent field, which is more useful than aborting on the
    first diff.
    """
    diffs: List[str] = []
    notes: List[str] = []

    # (1) Structural check: tank p-code hashes and the battlefield.
    fresh_tanks = [game_data.load_tank(n) for n in record.tank_names]
    fresh_hashes = [hash_pcode(t.pcode) for t in fresh_tanks]
    for name, old, new in zip(record.tank_names, record.tank_pcode_hashes,
                              fresh_hashes):
        if old != new:
            diffs.append(
                f'tank {name}: p-code hash changed '
                f'({old[:12]}… → {new[:12]}…) — .TN file was modified '
                f'between record and replay'
            )

    if record.battlefield_hash is None:
        notes.append('record has no battlefield hash (version 1) — a '
                     'changed .FL/.FLD file is not detected')
    else:
        fresh_bf = hash_battlefield(
            game_data.load_battlefield(record.battlefield))
        if fresh_bf != record.battlefield_hash:
            diffs.append(
                f'battlefield {record.battlefield}: hash changed '
                f'({record.battlefield_hash[:12]}… → {fresh_bf[:12]}…) — '
                f'the .FL/.FLD file was modified between record and replay'
            )

    if diffs:
        # Don't bother running the sim: data drift guarantees divergence.
        return ReplayVerification(success=False, differences=diffs,
                                  notes=notes)

    # (2) Rebuild the battle. The HQ squares are an input (read from a
    # .SIM by sim_runner.sim_roster), so they are fed back in rather
    # than re-derived; a version-1 record has none and gets the
    # "no HQ" default SimState uses.
    if record.start_squares is None:
        notes.append('record has no start squares (version 1) — replaying '
                     'with no HQs, which is what a --tankN record used')
        start_squares = None
    else:
        start_squares = _pairs(record.start_squares)

    state = build_state(
        game_data, record.tank_names, record.battlefield,
        teams=record.teams, seed=record.seed, start_squares=start_squares,
    )
    squares, positions = start_snapshot(state)

    if record.start_squares is not None and squares != start_squares:
        diffs.append(f'start_squares: recorded={start_squares} '
                     f'replay={squares}')
    if record.start_positions is None:
        notes.append('record has no tank start positions (version 1) — '
                     'placement is not checked')
    else:
        recorded_pos = _pairs(record.start_positions)
        if len(recorded_pos) != len(positions):
            diffs.append(f'start_positions: recorded {len(recorded_pos)} '
                         f'tank(s), replay has {len(positions)}')
        for idx, (old, new) in enumerate(zip(recorded_pos, positions)):
            if old != new:
                diffs.append(
                    f'tank[{idx}] {_name(record, idx)}: start square '
                    f'recorded={tuple(old)} replay={tuple(new)}'
                )

    fresh = run_headless_battle(state, max_ticks=record.max_ticks)

    # (3) Outcome.
    if fresh.winner_team != record.winner_team:
        diffs.append(f'winner_team: recorded={record.winner_team} '
                     f'replay={fresh.winner_team}')
    if fresh.ticks != record.ticks:
        diffs.append(f'ticks: recorded={record.ticks} replay={fresh.ticks}')
    if fresh.timed_out != record.timed_out:
        diffs.append(f'timed_out: recorded={record.timed_out} '
                     f'replay={fresh.timed_out}')

    if record.stalled is None:
        notes.append('record has no stalled flag (version 1) — the '
                     'STALL_MAX draw is not checked')
    elif bool(fresh.stalled) != bool(record.stalled):
        diffs.append(f'stalled: recorded={bool(record.stalled)} '
                     f'replay={bool(fresh.stalled)}')

    if record.winners is None:
        notes.append('record has no winner list (version 1) — only the '
                     'summary winner_team is checked')
    else:
        recorded_winners = [int(i) for i in record.winners]
        if list(fresh.winners) != recorded_winners:
            diffs.append(
                f'winners: recorded={_named(record, recorded_winners)} '
                f'replay={_named(record, fresh.winners)}'
            )

    if record.placings is None:
        notes.append('record has no placings (version 1) — the death '
                     'order (killist) is not checked')
    else:
        recorded_placings = [int(p) for p in record.placings]
        if list(fresh.placings) != recorded_placings:
            diffs.append(f'placings: recorded={recorded_placings} '
                         f'replay={list(fresh.placings)}')
            for idx, (old, new) in enumerate(
                    zip(recorded_placings, fresh.placings)):
                if old != new:
                    diffs.append(
                        f'tank[{idx}] {_name(record, idx)}: finishing place '
                        f'recorded={old} replay={new}'
                    )

    missing_keys = set()
    for idx, (rec_dict, fresh_outcome) in enumerate(
            zip(record.outcomes, fresh.outcomes)):
        fresh_dict = outcome_to_dict(fresh_outcome)
        missing_keys |= set(fresh_dict) - set(rec_dict)
        for key in rec_dict:
            if rec_dict[key] != fresh_dict.get(key):
                diffs.append(
                    f'tank[{idx}] {rec_dict.get("name", "?")}: '
                    f'{key} recorded={rec_dict[key]} '
                    f'replay={fresh_dict.get(key)}'
                )
    if missing_keys:
        notes.append('record\'s per-tank counters lack '
                     f'{", ".join(sorted(missing_keys))} (version 1) — '
                     'those are not checked')

    return ReplayVerification(
        success=not diffs,
        differences=diffs,
        replay_result=fresh,
        notes=notes,
    )
