"""Battle record + deterministic replay.

A ``BattleRecord`` captures everything needed to reproduce a single
headless battle bit-for-bit: the RNG seed, the battlefield and tank
names, the team list, the tick budget, the resolved outcome, AND a
hash of each tank's p-code bytes at record time. The hash is what
lets a replay catch ".TN file changed on disk between record and
replay" as a loud failure instead of silent divergence.

The sim is already deterministic given a seed (``build_state`` seeds
the game's RNG, ``omega_sim.sim.rng``, a port of rand.c, and every
random choice in a battle is drawn from it), so replay verification is
just "rerun with the recorded seed and compare every field of the
BattleResult". A
single mismatched fuel level or damage counter trips the comparison.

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

The format is a flat JSON dict. Version 1 is the only one defined;
the ``version`` field exists solely so a future incompatible schema
can refuse to load old files instead of silently ignoring new fields.
"""

import hashlib
import json
from dataclasses import asdict, dataclass, field
from typing import List, Optional

from omega_sim.tools.battle import (
    BattleResult, TankOutcome, build_state, run_headless_battle,
)


RECORD_VERSION = 1


@dataclass
class BattleRecord:
    """Fully-specified reproducible battle.

    A record only makes sense if ``seed`` is not ``None`` — without a
    seed the tank placement is nondeterministic and replay can't
    verify anything. ``save_record`` enforces this.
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
    version: int = RECORD_VERSION

    def to_json(self) -> str:
        return json.dumps(asdict(self), indent=2, sort_keys=True)


def hash_pcode(pcode: bytes) -> str:
    return hashlib.sha256(pcode).hexdigest()


def outcome_to_dict(o: TankOutcome) -> dict:
    return {
        'name': o.name, 'team': o.team, 'alive': o.alive,
        'fuel': o.fuel,
        'armor_dmg': o.armor_dmg, 'int_dmg': o.int_dmg,
        'tread_dmg': o.tread_dmg, 'scan_dmg': o.scan_dmg,
        'weap_dmg': o.weap_dmg,
    }


def record_battle(game_data, *, tank_names: List[str],
                  battlefield: str, teams: Optional[List[int]],
                  seed: int, max_ticks: int) -> BattleRecord:
    """Run one headless battle and capture its full record.

    Seeds the RNG, builds state, runs to completion, then assembles a
    ``BattleRecord`` including the tank p-code hashes. The returned
    record is ready to hand to :func:`save_record`.
    """
    if seed is None:
        raise ValueError('record_battle requires a deterministic seed')

    # Resolve tank objects up-front so we can snapshot their p-code
    # hashes independently of build_state's tank loading.
    tanks = [game_data.load_tank(n) for n in tank_names]
    hashes = [hash_pcode(t.pcode) for t in tanks]

    state = build_state(
        game_data, tank_names, battlefield,
        teams=teams, seed=seed,
    )
    result = run_headless_battle(state, max_ticks=max_ticks)

    return BattleRecord(
        seed=seed,
        battlefield=battlefield,
        tank_names=list(tank_names),
        teams=list(teams) if teams is not None else [0] * len(tank_names),
        max_ticks=max_ticks,
        tank_pcode_hashes=hashes,
        winner_team=result.winner_team,
        ticks=result.ticks,
        timed_out=result.timed_out,
        outcomes=[outcome_to_dict(o) for o in result.outcomes],
    )


def save_record(record: BattleRecord, path: str) -> None:
    """Serialize a ``BattleRecord`` to JSON on disk."""
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write(record.to_json())


def load_record(path: str) -> BattleRecord:
    """Load a ``BattleRecord`` written by :func:`save_record`.

    Raises ``ValueError`` if the file is from an incompatible
    ``RECORD_VERSION`` so ancient records don't silently misreplay.
    """
    with open(path, encoding='utf-8') as fh:
        data = json.load(fh)
    version = data.get('version', 0)
    if version != RECORD_VERSION:
        raise ValueError(
            f'{path}: unsupported record version {version} '
            f'(expected {RECORD_VERSION})'
        )
    return BattleRecord(**data)


@dataclass
class ReplayVerification:
    """Result of a single ``verify_replay`` call."""

    success: bool
    differences: List[str] = field(default_factory=list)
    replay_result: Optional[BattleResult] = None

    def format(self) -> str:
        if self.success:
            return 'REPLAY OK'
        lines = ['REPLAY MISMATCH:']
        for d in self.differences:
            lines.append(f'  {d}')
        return '\n'.join(lines)


def verify_replay(record: BattleRecord, game_data) -> ReplayVerification:
    """Rerun ``record`` and compare against the stored outcome.

    Checks, in order:

    1. The p-code hashes of the loaded tanks match the ones in the
       record — if any tank's ``.TN`` file has changed on disk the
       replay is structurally invalid and we report that first.
    2. The final winner_team / ticks / timed_out / per-tank outcome
       match byte-for-byte. Any mismatch becomes a human-readable
       diff entry.

    The verification never raises on a mismatch — the caller gets
    a ``ReplayVerification`` with ``success=False`` and a list of
    every divergent field, which is more useful than aborting on the
    first diff.
    """
    diffs: List[str] = []

    # (1) Structural check: tank p-code hashes.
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

    if diffs:
        # Don't bother running the sim: hash drift guarantees divergence.
        return ReplayVerification(success=False, differences=diffs)

    # (2) Behavioral check: rerun and compare.
    state = build_state(
        game_data, record.tank_names, record.battlefield,
        teams=record.teams, seed=record.seed,
    )
    fresh = run_headless_battle(state, max_ticks=record.max_ticks)

    if fresh.winner_team != record.winner_team:
        diffs.append(f'winner_team: recorded={record.winner_team} '
                     f'replay={fresh.winner_team}')
    if fresh.ticks != record.ticks:
        diffs.append(f'ticks: recorded={record.ticks} replay={fresh.ticks}')
    if fresh.timed_out != record.timed_out:
        diffs.append(f'timed_out: recorded={record.timed_out} '
                     f'replay={fresh.timed_out}')

    for idx, (rec_dict, fresh_outcome) in enumerate(
            zip(record.outcomes, fresh.outcomes)):
        fresh_dict = outcome_to_dict(fresh_outcome)
        for key in rec_dict:
            if rec_dict[key] != fresh_dict.get(key):
                diffs.append(
                    f'tank[{idx}] {rec_dict.get("name", "?")}: '
                    f'{key} recorded={rec_dict[key]} '
                    f'replay={fresh_dict.get(key)}'
                )

    return ReplayVerification(
        success=not diffs,
        differences=diffs,
        replay_result=fresh,
    )
