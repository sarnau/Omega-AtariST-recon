"""Run every battle in a ``.SIM`` configuration file headlessly.

The ``.SIM`` format stores a battle lineup (1–15 tanks, team
assignments, battlefield, number-of-battles) that the original game
would replay N times to produce a tournament result. This module
mirrors that: given a loaded ``SimConfig`` it runs every declared
battle, optionally with a derived per-battle RNG seed, and returns
a ``SimRunResult`` with aggregate wins per team, per-tank stats, and
the list of every individual ``BattleResult``.

``main.py --sim NAME --headless`` dispatches through here. The same
function is also used by the golden-battle regression tests to pin
down known matchup outcomes without coupling the tests to CLI code.

Design notes
------------

* ``SimConfig.number_of_battles`` is 0 in some .SIM files (e.g.
  ORIENTAT.SIM), which we treat as "run at least one battle" so those
  files don't silently produce zero-length results.
* Per-battle seeding derives from ``seed + battle_index`` so that
  repeated battles with the same lineup don't just replay the same
  deterministic match forever — they each get a different spawn
  placement.
* Team 0 in ``SimConfig.tank_teams`` means "free-for-all"; we pass
  that through to ``SimState`` which turns it into unique-per-tank
  team ids, preserving the 1v1 behavior for legacy .SIM files.
"""

from dataclasses import dataclass, field
from typing import Dict, List, Optional

from omega_sim.data.file_readers import SimConfig
from omega_sim.tools.battle import (
    DEFAULT_MAX_TICKS, BattleResult, build_state, run_headless_battle,
)


@dataclass
class SimRunResult:
    """Aggregate outcome of running every battle in a .SIM file."""

    sim_name: str
    battlefield: str
    battles_run: int
    team_wins: Dict[int, int] = field(default_factory=dict)
    tank_wins: Dict[str, int] = field(default_factory=dict)
    tank_deaths: Dict[str, int] = field(default_factory=dict)
    draws: int = 0
    timeouts: int = 0
    battles: List[BattleResult] = field(default_factory=list)

    def winning_team(self) -> int:
        """Return the team with the most wins, or 0 if no clear winner.

        Ties return 0 — there's no canonical tiebreaker in the original
        game for this, and we don't want to silently pick one at
        random.
        """
        if not self.team_wins:
            return 0
        best = max(self.team_wins.values())
        winners = [t for t, w in self.team_wins.items() if w == best]
        if len(winners) != 1:
            return 0
        return winners[0]


def run_sim_file(game_data, sim: SimConfig, *,
                 max_ticks: int = DEFAULT_MAX_TICKS,
                 seed: Optional[int] = None,
                 progress=None) -> SimRunResult:
    """Execute every battle declared by ``sim`` and return an aggregate.

    ``progress`` is an optional ``(battle_idx, total, result)``
    callback invoked after each battle — the CLI wires this up to
    print a live status line.
    """
    names = sim.active_tank_names()
    if not names:
        raise ValueError(f'{sim!r}: no active tanks declared')
    if len(names) < 2:
        raise ValueError(
            f'{sim!r}: needs at least 2 tanks (got {len(names)})'
        )
    if not sim.battlefield_name:
        raise ValueError(f'{sim!r}: no battlefield declared')

    # Resolve team assignments in parallel to ``names``. ``SimConfig``
    # stores 15 ``(team, order)`` tuples padded with zeros; we slice to
    # the active count and drop the order nibble.
    teams = [t for t, _order in sim.tank_teams[:len(names)]]

    total_battles = max(1, sim.number_of_battles)
    result = SimRunResult(
        sim_name=getattr(sim, 'name', '') or '(unnamed)',
        battlefield=sim.battlefield_name,
        battles_run=0,
    )

    for i in range(total_battles):
        battle_seed = None if seed is None else seed + i
        state = build_state(
            game_data, names, sim.battlefield_name,
            teams=teams, seed=battle_seed,
        )
        battle = run_headless_battle(state, max_ticks=max_ticks)
        _fold_battle(result, state, battle)
        update_sim_rankings(sim, state, battle)
        result.battles.append(battle)
        result.battles_run += 1
        if progress is not None:
            progress(i + 1, total_battles, battle)

    return result


def _fold_battle(result: SimRunResult, state, battle: BattleResult) -> None:
    """Accumulate one ``BattleResult`` into the running aggregate.

    We read team info from the freshly-built ``state`` rather than
    from ``battle.outcomes`` because ``SimState`` resolves
    team-0 (free-for-all) into unique per-tank team ids, and we want
    the aggregated scoreboard to reflect those resolved ids.
    """
    if battle.timed_out and battle.winner_team <= 0:
        result.timeouts += 1
    elif battle.winner_team == -1:
        result.draws += 1
    elif battle.winner_team > 0:
        result.team_wins[battle.winner_team] = (
            result.team_wins.get(battle.winner_team, 0) + 1
        )

    for tank, outcome in zip(state.tanks, battle.outcomes):
        if not outcome.alive:
            result.tank_deaths[outcome.name] = (
                result.tank_deaths.get(outcome.name, 0) + 1
            )
        elif battle.winner_team > 0 and tank.team == battle.winner_team:
            result.tank_wins[outcome.name] = (
                result.tank_wins.get(outcome.name, 0) + 1
            )


def rank_tanks_from_battle(state, battle: BattleResult) -> List[int]:
    """Determine placement order for all tanks after a single battle.

    Returns a list of 0-based placement values (0 = 1st place, 1 = 2nd,
    etc.) parallel to ``state.tanks``. The ranking criteria, matching
    the original game's ``Simulation Statistics`` screen:

    1. Alive tanks outrank dead tanks.
    2. Among alive tanks, lower average damage ranks higher.
    3. Among dead tanks, those with more fuel remaining at death rank
       higher (they were killed more recently / put up more resistance).
    4. Ties are broken by tank index (lower index = better).
    """
    n = len(state.tanks)

    def sort_key(idx):
        o = battle.outcomes[idx]
        avg_dmg = (o.armor_dmg + o.int_dmg + o.tread_dmg
                   + o.scan_dmg + o.weap_dmg) / 5.0
        # Alive = 0 (sorts first), dead = 1
        alive_rank = 0 if o.alive else 1
        # Lower damage → better; negate fuel so higher fuel sorts first
        return (alive_rank, avg_dmg, -o.fuel, idx)

    order = sorted(range(n), key=sort_key)
    placements = [0] * n
    for rank, idx in enumerate(order):
        placements[idx] = rank
    return placements


def update_sim_rankings(sim: SimConfig, state, battle: BattleResult) -> None:
    """Update ``sim.tank_rankings`` with the result of one battle.

    Increments the placement column (0 = 1st place, ..., 6 = 7th place)
    for each active tank based on :func:`rank_tanks_from_battle`. Placements
    beyond 7th are silently clamped (only 7 columns in the .SIM format).

    This mirrors the original game's behavior of writing updated stats
    after each simulation run (see Manual, Diagram 1.2).
    """
    placements = rank_tanks_from_battle(state, battle)
    n = min(len(placements), sim.number_of_tanks, 15)
    for i in range(n):
        col = placements[i]
        if col < 7:
            sim.tank_rankings[i][col] += 1


def format_sim_scoreboard(result: SimRunResult, names: List[str],
                          teams: List[int]) -> str:
    """Render a plain-text scoreboard for one ``SimRunResult``."""
    lines = []
    lines.append(f'=== {result.sim_name} ({result.battlefield}) — '
                 f'{result.battles_run} battle(s) ===')
    lines.append('')
    lines.append(f'{"Tank":<14}{"Team":>6}{"Wins":>8}{"Deaths":>10}'
                 f'{"Win%":>8}')
    lines.append('-' * 46)

    # Deduplicate names so a tank that appears multiple times in the
    # lineup shows a single aggregate row.
    seen = {}
    for name, team in zip(names, teams):
        seen.setdefault(name, team)

    for name, team in seen.items():
        wins = result.tank_wins.get(name, 0)
        deaths = result.tank_deaths.get(name, 0)
        pct = (100.0 * wins / result.battles_run) if result.battles_run else 0.0
        resolved_team = team if team > 0 else 0
        team_label = str(resolved_team) if resolved_team else 'FFA'
        lines.append(f'{name:<14}{team_label:>6}{wins:>8}{deaths:>10}'
                     f'{pct:>7.1f}%')

    lines.append('')
    if result.team_wins:
        team_summary = ', '.join(
            f'team {t}: {w}' for t, w in sorted(result.team_wins.items())
        )
        lines.append(f'Team wins: {team_summary}')
    if result.draws:
        lines.append(f'Draws: {result.draws}')
    if result.timeouts:
        lines.append(f'Timeouts: {result.timeouts}')
    winner = result.winning_team()
    if winner:
        lines.append(f'Overall winner: team {winner}')
    else:
        lines.append('Overall winner: (none — tied or no-decision)')
    return '\n'.join(lines)


def format_sim_rankings(sim: SimConfig) -> str:
    """Render the cumulative placement grid from a ``.SIM`` file.

    Mirrors the original game's "Simulation Statistics" display
    (Manual, Diagram 1.2): a table showing how many times each tank
    placed 1st through 7th across all simulations.
    """
    names = sim.active_tank_names()
    if not names:
        return '(no active tanks)'

    # Header
    lines = [f'{"Tank":<14}' + ''.join(f'{p:>6}' for p in
                                        ['1st', '2nd', '3rd', '4th',
                                         '5th', '6th', '7th'])]
    lines.append('-' * (14 + 7 * 6))

    for i, name in enumerate(names):
        row = sim.tank_rankings[i] if i < len(sim.tank_rankings) else [0] * 7
        cells = ''.join(f'{v:>6}' for v in row[:7])
        lines.append(f'{name:<14}{cells}')

    return '\n'.join(lines)
