# (∞,∞,7) — independent checks of the Gemini swarm's leads (2026-12-17)

The Gemini 4 Carbon swarm (Antigravity, 2026-12-09) claimed two restricted-game draws.
Its "verified" tag came from its own agents, so both were re-checked here with
verifiers written from scratch (they do not reuse the swarm's solvers).

## 1. Infinite strip (7, ∞, 7) is a draw — CONFIRMED
Board: 7 rows, infinite in x, all 4 directions. Strategy: period-4 partition of the strip
into two 14-cell tiles (T0, T1, with copies shifted by 4). The second player answers
inside the tile where the first player just moved and plays a local Maker–Breaker game.

* Tiles found by re-running `search_strip_tiles.cpp` (swarm code) → `verify/strip7_tiles.txt`.
  (It found a different tiling from the swarm's, with one size-2 clause; any valid one works.)
* `verify_strip.py` checks: (a) the tiles partition the strip; (b) every one of the 600
  7-lines in a 60-column window contains a whole clause of the tile copy it meets.
* `mb.c` is a plain exhaustive Maker–Breaker solver (no move ordering or pruning tricks):
  Breaker, moving second, wins both 14-cell local games.
* Sanity tests: removing a clause makes (b) fail; `./mb 4 3 5` (two pairs sharing a cell)
  correctly reports a Maker win.

Consequence: every (m, n, 7) board with m ≤ 7 (any n, including ∞) is a draw.
It says nothing about (8, ∞, 7) or the full plane.

## 2. Three-direction (∞,∞,7) (H, V, one diagonal = hex grid) is a draw — CONFIRMED
* `pair3.py` searches every Hermite-normal-form lattice of determinant ≤ 12 for a periodic
  pure domino pairing in which every 7-window in each of the 3 directions contains a
  domino of its own direction.
* Result: none for det 2–10; **found at det 12, lattice ⟨(6,0),(4,2)⟩**.
* `check3.py` unrolls it on a 60×60 patch of Z²: every cell in exactly one domino, 0 of
  10,800 windows uncovered. The same pairing leaves 1,800 windows uncovered for k = 6
  (as it must: density 3 lines/cell needs (k−1)/2 ≥ 3).
* **The swarm contradicted itself here:** `draw-11` reported this det-12 lattice, while
  `draw-12` claimed det_min = 36 and "0 solutions for det 6…30". The det-12 search above
  shows `draw-12`'s minimality claim is wrong.
* Probably a known result (the counting argument is the classical Hales–Jewett one), so
  treat it as a reproduction, not a discovery.

## What this does NOT settle
The real (∞,∞,7) game (4 directions on Z²) is still open. Pure pairings are impossible
there for k ≤ 8. Next step: the tiling reduction of arXiv 2107.05363 to finite
(4, n, 7^tr) games, attacked with proof-number search.

## Reproduce
```
cd mnk7/verify
gcc -O2 -o mb mb.c
python3 verify_strip.py strip7_tiles.txt
python3 pair3.py 7 12
python3 check3.py
# optional: regenerate tiles
g++ -O2 -std=c++17 -o sst search_strip_tiles.cpp && ./sst
```

## 3. 4×n truncated game (arXiv 2107.05363) — 2026-12-18
* `spot_4xn_solver.cpp`: Claude's small independent solver. `./s N root` (empty board), `./s N fig` (paper Fig. 2,
  Breaker to move), `./s N root one` (one-ended: right-end special targets removed).
  Results: empty board Maker wins n=4–8; Fig. 2 Breaker wins n=7; one-ended Breaker wins n=5–7.
* `cert_checker_4xn.cpp`: replays Gemini's CERT_V1 Maker-win proof trees against a target set built
  independently. All 11 certificates for n=4–14 are VALID; 7 deliberately corrupted copies were all rejected.
  (The certificates themselves are on Si's Mac, `~/.gemini/antigravity/scratch/mnk7/pns4n/certs/`.)
* Codex's independent alpha-beta solver (on Si's Mac, `~/projects/mnk7-codex/`): empty board Maker n=4–13,
  Fig. 2 Breaker n=7–9, one-ended Breaker n=7–9, n=10 in progress.
* `table3_support_enum.py` (+ `t3lib.py`): enumerates the paper's Table III "support" (first Breaker-to-move
  positions after forced replies, mirror-merged). `python3 table3_support_enum.py 7 8 9 10 11 12`.
  Without pruning: 318/320/380/420/480/520 (matches Codex). With Maker dominance pruning (skip a cell private to one
  live target when that target has a shared cell; one representative if all cells private):
  308/314/370/415/475/515 vs the paper's 308/314/371/415/475/515.
  Breaker wins among the pruned set: n=7 113 (paper 114), n=8 148 (paper 150); Codex and Claude solvers agree on
  all 318 n=7 labels (`./s 7 pos < support7.txt`).

## 4. One-ended 4×n game L(n) — 2026-12-18
Right-end special targets removed (and the redundant row windows starting in column 1). L(n) is a sub-family of
the full 4×N family for every N ≥ n, so a Maker win in some L(n0) would kill the 4×n reduction for all N ≥ n0.
* Breaker wins L(5), L(6) (Claude), L(7) (Claude, Codex, Gemini), L(8), L(9), L(10) (Codex).
* L(10): all 40 Maker openings were solved as separate jobs (22.6 billion search calls); in every case Breaker's
  first reply is on the short pair {(2,1),(1,2)}. Gemini's targeted Maker-win searches at L(10) timed out.
* Breaker certificates for L(n) are still too large to store, so n ≥ 8 rests on Codex's solver (tested against
  2,018,016 brute-force positions) for now.
* Update 07:40 UTC: Gemini independently confirms Breaker wins L(7) (uncertified); its L(8)/L(9) df-pn runs timed
  out (600 s / 900 s), and its L(10) Maker-win searches all timed out. Codex's L(11): the first 6 openings each hit
  the 20-minute cap (5–7 billion calls), so L(11) is out of reach with the current method. Breaker certificates
  need pairing-strategy leaves before n ≥ 8 can be independently checked.
* Final L(11) (Codex, 13:30 UTC): all 44 openings timed out at 20 minutes (378 billion calls total); no winner
  for either side. L(11) is unresolved.
* **2026-12-25: Breaker certificates with pairing leaves** (`verify/BCERT.md`). `bcert.cpp` writes a DAG with
  pairing / Erdos-Selfridge / component-split leaves; `check_bcert.py` (independent, rebuilds targets itself) replays it.
  **L(4)–L(9) Breaker wins are now independently checked.** L(8): 24,022 nodes, checked in ~16 s (certs for L(4)–L(8)
  in `verify/bcerts/`). L(9): 6.5 M solver calls, 135 s, 499,990-node certificate (135 MB, not committed; regenerate
  with `QLEAF=1 ./bcert 9 one L9.cert`), checked in four `--roots` pieces covering all 36 root moves (211–266 s each).
  L(10): **CHECKED (2026-12-30)** — all 40 root Maker moves have Breaker certificates (`ROOT=x`, 79–440 s each), each
  VALID under `check_bcert_fast --partial`; see `verify/BCERT.md` and `verify/L10_progress.txt`.
  Corruption tests: 25/25 random corruptions of the L(7) pairing-format cert and 7/7 of the L(8) cert rejected; one
  changed Breaker reply stayed VALID because that reply also wins.
