# Handoff to Codex: CEGAR over all line-to-piece assignments (2026-12-25)

Branch `mnk7-verify`, folder `mnk7/tiling/`. Read `README.md` here first for the background.

## Idea
`cegar.py H n s time_limit out.json [maxdepth] [call_limit]` decides whether ANY translation-invariant assignment
(any piece size, not just the largest) of the H x n brick tiling with shift s gives a Breaker-win tile.
A SAT solver proposes an assignment; `coreserv.cpp` finds a small Maker-win core; the core and all its translates
and reflections inside the tile are banned; repeat. UNSAT = no such assignment works. BREAKER = candidate draw proof.
Families the solver cannot decide are set aside ("hard"), and the result is then UNDECIDED-HARD, not UNSAT.

## State
UNSAT, solver only, NOT independently checked (20 tilings):
* 5x5 s=0,1,2; 5x6 s=0,1,2,3; 5x7 s=0,1,2,3; 6x5 s=0,1,2; 7x5 s=0,1,2; 6x6 s=0,2,3
  (6x6 s=3 came from an earlier version of the script and has no result file in the archive).
Not finished: 6x6 s=1 and everything larger. Timed out in short tests: 7x7 s=0 and s=3 (90 s), 7x9 s=4 (240 s, 23
hard families). No BREAKER result has been found. The sweep was stopped on request, not because it failed.
`cegar_results.tgz` = result files, sweep log and the shared core pool (15,484 cores).

## Resume
    pip install python-sat
    g++ -O3 -march=native -std=c++17 -o coreserv coreserv.cpp
    tar xzf cegar_results.tgz
    python3 sweep_cegar.py cegar_results 600 63 300000     # skips finished cases, 2 jobs at a time

## Tasks, in order
1. **Independent checker** for an UNSAT result: do not reuse cegar.py or coreserv. For every core used, produce a
   Maker strategy (e.g. with mb2) and validate it with `check_maker_cert.py`; rebuild lines and clauses with
   separate code; confirm UNSAT with a different SAT solver (ideally a DRAT proof). coreserv uses hashed memo keys, so its
   MAKER answers are not proofs on their own. Include corruption tests.
2. Finish the sweep up to 63 cells: 6x6 s=1, then 5x8, 6x7, 7x7, 5x9 ... 7x9. Retry hard families with `mb2`.
3. If any BREAKER family appears: re-solve it with separate code and check that every 7-line of the plane is covered
   before calling it a draw proof.
4. Afterwards: interlocking non-rectangular tiles, and assignments that repeat with a larger period than one tile.
Limits of an UNSAT result: it covers only that tile shape and shift, with the same assignment in every tile.
It says nothing about whether (inf,inf,7) is a draw.
Commit to `mnk7-verify` and add dated results to `README.md`, stating what was checked and by which code.
