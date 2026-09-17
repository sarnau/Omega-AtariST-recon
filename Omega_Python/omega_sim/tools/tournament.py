"""Round-robin tournament runner.

Runs every tank against every other tank in a list, optionally for
multiple rounds, and aggregates wins/losses/draws/timeouts into a
ranking table plus a pairwise win matrix. Used by
``tournament_cli`` and by the regression tests.

Each match is set up like the game's clearance evaluation
(neweval.c:53,71): two TEAM_NONE tanks and no HQ squares. A win is
endbatl.c's award (the tank is still in the battle when it ends).

Scoring (borrowed from round-robin chess tournaments):

    1.0   per win
    0.5   per draw (the battle ended and nobody won)
    0.25  per stalemate (STALL_MAX passes without action, status.h) or
          timeout (the Python tick budget ran out)
"""

from dataclasses import dataclass, field
from typing import Callable, Dict, List, Optional, Tuple

from omega_sim.tools.battle import (
    DEFAULT_MAX_TICKS, BattleResult, build_state, run_headless_battle,
)


@dataclass
class TankRecord:
    """Aggregate tournament record for one tank."""

    name: str
    wins: int = 0
    losses: int = 0
    draws: int = 0
    timeouts: int = 0
    total_ticks: int = 0

    @property
    def games(self) -> int:
        return self.wins + self.losses + self.draws + self.timeouts

    @property
    def score(self) -> float:
        return self.wins + 0.5 * self.draws + 0.25 * self.timeouts

    @property
    def win_pct(self) -> float:
        return 100.0 * self.wins / max(1, self.games)


@dataclass
class TournamentResult:
    """All outputs of a round-robin tournament."""

    records: Dict[str, TankRecord]
    matrix: Dict[Tuple[str, str], int]  # (winner, loser) -> times won
    battles: List[Tuple[str, str, BattleResult]] = field(default_factory=list)

    def ranking(self) -> List[TankRecord]:
        """Return ``TankRecord``s sorted best → worst.

        Primary key is score; ties broken by raw win count, then by
        name for deterministic output (important for test assertions).
        """
        return sorted(
            self.records.values(),
            key=lambda r: (-r.score, -r.wins, r.name),
        )


def run_tournament(game_data, tank_names: List[str], *,
                   battlefield_name: str = 'AUSTIN',
                   rounds: int = 1,
                   max_ticks: int = DEFAULT_MAX_TICKS,
                   seed: Optional[int] = None,
                   progress: Optional[Callable] = None) -> TournamentResult:
    """Run a round-robin tournament over ``tank_names``.

    Each unordered pair plays ``rounds`` matches. Within those rounds
    the left/right assignment swaps on every odd round so neither
    tank always lands in the same spawn quadrant (SimState places
    team 1 in the NW quadrant and team 2 in the SE quadrant for 2-tank
    battles; the swap balances that positional bias).

    ``seed`` is deterministic per-match: each battle uses
    ``seed + match_index``, so re-running the same tournament with
    the same seed produces byte-identical results. Pass ``None`` to
    use whatever RNG state Python already has.

    ``progress`` is an optional callback ``(n, total, a, b, result)``
    invoked after each match — used by the CLI to print live status.
    """
    records = {name: TankRecord(name=name) for name in tank_names}
    matrix: Dict[Tuple[str, str], int] = {}
    battles: List[Tuple[str, str, BattleResult]] = []

    pair_count = 0
    total_pairs = len(tank_names) * (len(tank_names) - 1) // 2 * rounds

    for i in range(len(tank_names)):
        for j in range(i + 1, len(tank_names)):
            for r in range(rounds):
                # Alternate the roster order: slot 0 is placed first
                # (fldrnd.c) and runs first in every pass (simexec.c).
                if r % 2 == 0:
                    a, b = tank_names[i], tank_names[j]
                else:
                    a, b = tank_names[j], tank_names[i]

                match_seed = None if seed is None else seed + pair_count
                state = build_state(
                    game_data, [a, b], battlefield_name,
                    teams=[0, 0], seed=match_seed,
                )
                result = run_headless_battle(state, max_ticks=max_ticks)
                _record_result(records, matrix, a, b, result)
                battles.append((a, b, result))

                pair_count += 1
                if progress is not None:
                    progress(pair_count, total_pairs, a, b, result)

    return TournamentResult(records=records, matrix=matrix, battles=battles)


def _record_result(records: Dict[str, TankRecord],
                   matrix: Dict[Tuple[str, str], int],
                   a: str, b: str, result: BattleResult) -> None:
    """Fold one ``BattleResult`` into the running tournament tallies.

    ``a`` is roster slot 0 and ``b`` slot 1.
    """
    ra, rb = records[a], records[b]
    ra.total_ticks += result.ticks
    rb.total_ticks += result.ticks

    if result.timed_out or result.stalled:
        ra.timeouts += 1
        rb.timeouts += 1
        return
    a_won = 0 in result.winners
    b_won = 1 in result.winners
    if a_won == b_won:
        ra.draws += 1
        rb.draws += 1
        return
    if a_won:
        ra.wins += 1
        rb.losses += 1
        matrix[(a, b)] = matrix.get((a, b), 0) + 1
    else:
        rb.wins += 1
        ra.losses += 1
        matrix[(b, a)] = matrix.get((b, a), 0) + 1


def match_tag(a: str, b: str, result: BattleResult) -> str:
    """Short outcome label of one match, for progress lines."""
    if result.timed_out:
        return 'TIMEOUT'
    if result.stalled:
        return 'STALEMATE'
    a_won = 0 in result.winners
    b_won = 1 in result.winners
    if a_won and not b_won:
        return f'WIN {a}'
    if b_won and not a_won:
        return f'WIN {b}'
    return 'DRAW'


def format_ranking_table(result: TournamentResult) -> str:
    """Render the ranking as a fixed-width plaintext table."""
    lines = []
    header = (f'{"Rank":<5}{"Tank":<14}{"W":>4}{"L":>4}{"D":>4}{"T":>4}'
              f'{"Score":>8}{"Win%":>8}{"AvgTicks":>10}')
    lines.append(header)
    lines.append('-' * len(header))
    for i, rec in enumerate(result.ranking(), start=1):
        avg_ticks = rec.total_ticks / max(1, rec.games)
        lines.append(
            f'{i:<5}{rec.name:<14}{rec.wins:>4}{rec.losses:>4}'
            f'{rec.draws:>4}{rec.timeouts:>4}{rec.score:>8.2f}'
            f'{rec.win_pct:>7.1f}%{avg_ticks:>10.0f}'
        )
    return '\n'.join(lines)


def format_matrix(result: TournamentResult, tank_names: List[str]) -> str:
    """Render the W/L matrix. Row = winner, column = loser.

    Cells show how many times the row tank beat the column tank across
    the whole tournament. Diagonal is ``-`` (no self-play).
    """
    col_w = 9
    header = ' ' * 12 + ''.join(f'{n[:col_w - 1]:>{col_w}}' for n in tank_names)
    lines = [header]
    for row in tank_names:
        cells = []
        for col in tank_names:
            if row == col:
                cells.append(f'{"-":>{col_w}}')
            else:
                cells.append(f'{result.matrix.get((row, col), 0):>{col_w}}')
        lines.append(f'{row[:11]:<12}' + ''.join(cells))
    return '\n'.join(lines)
