# Tiling-design experiments (2026-12-18)

Goal: a periodic tiling of Z^2 by finite tiles plus an assignment of every 7-line to one of its pieces, such that
Breaker (moving second) wins the resulting tile game. That would prove (inf,inf,7) is a draw (arXiv 2107.05363, Thm III.1).

* `gen2.py`: H x n rectangular blocks, block rows shifted by s (brick pattern). Each line is assigned greedily:
  a line already containing a chosen target needs nothing; otherwise its largest piece is added (ties: most overlap).
* `mb.cpp`: generic Maker-Breaker solver (Maker first) for a target list on stdin; `./mb n call_limit`.
* `run5.py n1,n2 limit H` sweeps all shifts; `run_one.py H n s limit` solves one.

## Results (all Maker wins, i.e. these tilings do NOT work)
| H | n | shifts | outcome |
|---|---|---|---|
| 4 | 7, 8 | all | Maker; most instantly via 2-cell targets sharing a cell |
| 5 | 5–7 all s; 8, 9 at s=0 | | Maker; s=0 has no 2-cell targets but 15 triples |
| 6 | 5–8 at s=0 | | Maker; 12–19 triples |

Why: height 4 forces 2-cell pieces (a diagonal can split 2+2 at a corner). Height >= 5 removes pairs at s=0, but
diagonals passing near the 4-way block corners still give ~15+ triples clustered at the corners, and Maker wins there.
Next: (1) optimise the assignment near corners (search, not greedy), (2) interlocking non-rectangular tiles,
like the verified (7,inf,7) strip tiling in ../verify.

## 2026-12-18 (evening): exhaustive assignment search with checked Maker certificates
New files: `mkopts.py` (line options), `enum_assign.cpp` (enumerates every assignment, solves each distinct
family with its own MB solver, writes a Maker-win strategy DAG per family), `check_maker_cert.py` (independent
DAG checker), `check_sweep.py` (regenerates the line pieces with separate lattice-reduction code, re-enumerates
all families in Python, demands a valid cert for every one), `sweep_assign.sh`, `corners.py`, `corner_enum.py`, `core.py`.

"slack 0" = each line may be assigned any of its **largest** pieces (all ties explored); minimal families deduplicated.
Shifts s and n-s are mirror images, so s = 0..n/2 only.

| H | n | s | distinct families | result (every family) |
|---|---|---|---|---|
| 5 | 5 | 0,1,2 | 16, 128, 144 | MAKER, all certs checked |
| 5 | 6 | 0,1,2,3 | 16, 64, 128, 1296 | MAKER, checked |
| 5 | 7 | 0,1,2,3 | 256, 64, 16, 1152 | MAKER, checked |
| 5 | 8 | 0..4 | 256, 256, 16, 144, 1024 | MAKER, checked |
| 5 | 9 | 0 | 256 | MAKER, checked |
| 6 | 5 | 0,1,2 | 16, 128, 144 | MAKER, checked |
| 6 | 6 | 0..3 | 16, 64, 128, 1296 | MAKER, checked |

So for these (H, n, s) **no** max-piece assignment works.  Not covered yet: slack >= 1 (smaller pieces allowed; the
space is 1e13–1e28, needs oracle-guided search), H=5 n>=9 s>=1, H=6 n>=7, H=7, H=8.

Corruption test: deleting a DAG position, an illegal move, and a changed move were all rejected by the checker.
(Changing an unused target is correctly *not* detected by the DAG checker; `check_sweep.py` catches family
mismatches because it rebuilds the families itself.)

Structure (via `core.py`, inclusion-minimal Maker-win subfamilies): for H=5 the Maker wins use only 4-9 targets,
e.g. four 3-cell diagonal pieces through one mid-height cell (H=5 forces diagonals to cross two horizontal
boundaries, so triples appear away from corners).  For H >= 7 and s = 0 the only lines with max piece <= 3 are 24
corner lines per tile; `corner_enum.py 20 20 0` shows Breaker wins the triples-only family for all 4096 choices, so
corners alone are not fatal for large blocks -- the interaction with 4-pieces along the edges is what must be tested
(H=7, H=8 runs in progress).

**H=8, n=7, s=0 (slack 0):** all 4096 distinct families MAKER by `enum_assign` (max 379k calls; 4 chunks).
NOT yet independently checked: the certificates total 1.1 GB and the Python check did not finish in 30 min on 2 cores.
Next session: a faster (C++) DAG checker, or certificates without the trivially-won positions.

## 2026-12-21: corner-window method — slack-0 rectangular s=0 tilings fail for EVERY size H, n >= 6 in 6..24 (checked)
Idea: Maker-Breaker monotonicity. If Maker (first) wins a **subfamily** of a tile family, Maker wins the family. So for
each slack-0 assignment it is enough to find one small window (6x6 at a tile corner) whose targets alone are a Maker win.
This keeps every game at <= 36 cells, independent of the tile size.

New files:
* `corner_all.py H n 0 W1 W2 out` (s=0): window families at the 4 corners, reflected to top-left; 4096 assignments ->
  only **16 distinct corner families**; solved with `enum_assign` (exact memo): 12 MAKER, 4 BREAKER, and every one of
  the 4096 assignments has at least one MAKER corner.
* `corner_gen.py H n s W1 W2 out` (any s): windows at every offset along the top/bottom edges, translation-canonical.
* `solve_cover.py dir limit`: greedy cover, writes a cert per MAKER window family.
* `check_corner.py H n [-s S] certs...`: **independent checker**. Rebuilds the lines with `check_sweep.traces2` (not
  gen2), enumerates all slack-0 assignments of the WHOLE tile (no window logic), validates each cert with
  `check_maker_cert.check`, and demands for every assignment a cert + placement p with every target of p(cert)
  containing a target of the assignment's family.
* `corner_certs/s0_w6/c*.txt` (12 certs, 828 KB), `corner_certs/range_check_s0_w6.log`.

Results (all slack 0 = each line to one of its largest pieces, all ties):
| tiling | result |
|---|---|
| s=0, every H, n with 6 <= H, n <= 24 (361 pairs), plus 30x30, 40x50, 64x64, 13x101 | **ALL MAKER (checked)** with the same 12 corner certs. Subsumes the unchecked H=8 n=7 result. |
| s=2, 20x20 | ALL MAKER (checked), 150 cert placements |
| s=1, 20x20 | 20 of 4096 assignments not covered by 6x6 windows (solver and checker agree on 20) |
| s=3 / s=4, 20x20 | 1296 / 2688 of 9216 not covered (s=3 checker agrees: 1296) |
| s=5 / 6 / 7, 20x20 | 576/1024, 512/2048, 2304/4096 not covered |
| **s=8, 9, 10, 20x20** | **no 6x6 window is a Maker win for any assignment** (4096 uncovered each; windows: 46 BREAKER + 14 UNKNOWN at s=8) |
| s=10, 20x20, 7x9 windows | first families all UNKNOWN at 3e7 calls (63-cell games too slow); run cut at 500 s |

"Not covered" is NOT a Breaker win: a larger window or the whole tile may still be a Maker win.
Interpretation: at s=0 the 4-way corner is fatal for every tile size, so rectangular grid tilings are dead.
Large brick shifts (T-junction corners, s ~ n/2) are the surviving rectangular candidates; next test them with larger
windows (needs a faster solver or pairing-based Breaker proofs for the window games).
Corruption tests: changed move and deleted position -> cert INVALID, nothing covered; a target shrunk by one cell ->
cert still valid but covers 0 assignments; dropping 5 of 12 certs -> 169 uncovered.

## 2026-12-23: faster exact window solver `mb2`; 6x6 brick-shift windows now fully decided
New files: `mb2.cpp` (exact MB solver, <= 63 cells: memo on the *normalised residual family*, component splitting
with exact sum rules, b-matching pairing leaf, shared-pair pairing leaf with node budget PB, Erdos-Selfridge cuts;
`./mb2 limit [certfile]`, cert in the check_maker_cert format), `mb3.cpp` (depth-bounded Maker-win prover; never
claims Breaker), `solve_cover.py dir limit mb2`.

Cross-check of mb2 against enum_assign (independent code) on all 128 6x6 window families of 20x20 s=3 and s=8:
no disagreement on the 116 that enum_assign decides; mb2 also decides the 12 that enum_assign left UNKNOWN at 3e7
calls (10 BREAKER, 2 MAKER; max 2.7M mb2 calls).

20x20 brick tilings, slack 0, 6x6 windows on the top/bottom edges (mb2, 3e7 calls), uncovered counts confirmed by
`check_corner.py -s S` with the new certs:
| s | uncovered (before, enum_assign) | uncovered now | checker |
|---|---|---|---|
| 1 | 20/4096 | 20/4096 | 20/4096 |
| 3 | 1296/9216 | 1296/9216 | (agrees, 2026-12-21) |
| 4 | 2688/9216 | 2688/9216 | 2688/9216 |
| 5 | 576/1024 | 576/1024 | 576/1024 |
| 6 | 512/2048 | 512/2048 | 1024/4096 (*) |
| 7 | 2304/4096 | **1600/4096** | 1600/4096 |
| 8 | 4096/4096 | **3136/4096** | 3136/4096 (2 new MAKER windows, fam 38/52, 9 Maker moves deep) |
| 9 | 4096/4096 | 4096/4096, all 62 window families BREAKER (mb2, exact) | — |
| 10 | 4096/4096 | 4096/4096, all 54 window families BREAKER (mb2, exact) | — |
(*) the checker's `traces2` sees one extra tie line class at s=6 (pieces differing only by a 1-cell piece, which
gen2 drops), so every count doubles; the covered fraction (75%) is identical.
Window BREAKER verdicts are solver-only and prove nothing about the tile (a window is a subfamily).
Corruption tests on the new s=8 certs: changed move / deleted position -> INVALID; a target shrunk by one cell ->
the cert covers nothing (960 -> 512 covered).

Negative (speed): windows of 48-63 cells (5x10, 4x12, 6x8, 7x9) are out of reach: mb2 times out at 35 s per family
and the bounded prover mb3 at 20 s (the 6x6 Maker wins already need 9 Maker moves).
Remark: a 20x20 tile contains every 7-line of the 20x20 rectangle as a whole-piece target, so a Breaker win for such
a tile includes a Breaker win of Maker-Breaker 7-in-a-row on 20x20 -- only a structured (pairing-based) proof can
give that.  Brute force can only ever rule large tiles OUT; small tiles (H, n <= ~9) are where a proof can come from.

## 2027-01-01: interlocking (polyomino) fundamental domains, with a k=8 calibration
New files: `poly.py` (any lattice in Hermite normal form (d1,0),(off,d2) + any fundamental domain T; line pieces,
greedy slack-0 assignment `family`, a "pair-first" assignment `family_pair` = max-weight matching of cell pairs, then
greedy), `polysearch.py` (cheap local search on the tile shape: moves replace a cell p by p+v, v a short lattice vector,
keeping T connected, span < 12; score = #pairs, sum 2^-|t|, max cell weight; then mb2), `polyopt.py` (same moves,
objective = depth of the shortest Maker win found by `mb3`, DMAX 14; any NOPROOF goes to exact `mb2`),
`k8cal.py` (rectangles, any K), `cover_check.py` (independent coverage check: owner translate found by solving
z - p in L for every p in T; no poly.py code), `poly_runs/` (jsonl + logs).

Cross-check: `poly.line_options` agrees with `gen2.lines_traces` (pieces of size >= 2) on all 225 rectangles
H=4..8, n=5..10, every s.

**Calibration (k = 8, a known draw):** the 5x5 square tiling (lattice (5,0),(0,5)) with the greedy slack-0 family
(20 targets: 4 triples, 16 fours) is a **Breaker win** under `mb2` (exact) and under the separate solver `mb`
(1.6M calls). `cover_check.py`: all 400 8-lines checked, 0 uncovered; corruption tests: one target dropped -> 20
uncovered; same family read as K=7 -> 64 uncovered. (Solver-only Breaker verdict, two implementations; a Breaker
certificate was not produced.) So the pipeline can detect a tiling draw where one exists. The local search also
found two non-rectangular 5x5-lattice tiles with the same family statistics (BREAKER). k=8 other lattices of area
20-40: 104 MAKER, 24 UNKNOWN (2e6 calls) with greedy; 130/130 MAKER with pair-first.

**k = 7, negative (solver only):** `polysearch.py 7 20 49 1500 2 2000000 20`: all 94 lattices with 4 <= d1, d2 <= 9,
0 <= off <= d1/2, area 20-49, 2 seeds each -> 188/188 MAKER (greedy) and 188/188 MAKER (pair-first).
`polyopt.py` (160 s each, seed 1) on lattices (8,4,4), (8,4,5), (7,2,7): the search does reach tiles where mb3 finds
no Maker proof within 14 Maker moves / 3e6 calls (25 such evaluations, some repeating a tile), but mb2 then finds a Maker win for all 25; no BREAKER. k=8 calibration runs on (6,0,5), (6,0,6), (7,2,5) did not reach a BREAKER either (14 MAKER, 1 UNKNOWN at 3e7 calls), so this search is weak: it does not rediscover a k=8 draw outside the 5x5 lattice.
Pair-first always gave fast Maker wins (2-6 mb2 calls). Simple reason: a 2-cell target forces Breaker to answer
inside it, so Maker can take any one cell of each pair she touches; a pair covers at most K-1 = 6 lines of its own
direction, i.e. at most 3 lines per cell against the 4 per cell needed, so at least 1/4 of the lines need larger
targets, and those overlap the paired cells. (For K=8 the numbers are 3.5 vs 4, for K=9 4 vs 4: the Hales-Jewett pairing.)
Limits: greedy and pair-first are two fixed assignment rules, and the shape search is a heuristic; this rules out
nothing in general. CEGAR over all assignments (HANDOFF_CODEX.md) is the exhaustive version for rectangles.
