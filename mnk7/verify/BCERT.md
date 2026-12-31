# Compact Breaker certificates for the one-ended 4×n game L(n) (2026-12-25)

Files: `bcert.cpp` (solver + certificate writer), `check_bcert.py` (independent checker), `merge_bcert.py`
(joins per-root-move partial certificates), `bcerts/L{4..8}_one.bcert.gz`.

## Game
L(n): 4 rows × n columns, Maker moves first. Targets: the 4 columns' vertical 4-lines, all 4-cell diagonals, per row
the left 4-window and the 7-windows starting at columns 2..n−7, plus the three left-corner specials
{(2,1),(1,2)}, {(3,1),(2,2),(1,3)}, {(2,1),(3,2),(4,3)} (same definition as `spot_4xn_solver.cpp ... one`).

## Format BCERT_V1
A DAG; node 0 is the empty board with Maker to move. A node stands for a residual family
R = minimal sets of {t \ Maker : t ∩ Breaker = ∅}; the checker recomputes R itself on every path.
* `Z` R is empty; `E` Erdős–Selfridge, Σ 2^−|A| < 1/2 with Maker to move (exact integer test);
* `P k a1 b1 …` disjoint free pairs, each A ∈ R contains one (pairing strategy);
  `Q` the same, but the pairing is not stored — the checker must find one and verify it;
* `S k c1 … ck` R splits into k cell-disjoint components (ordered by lowest cell), component i is node ci;
* `M k x y c …` for every cell x of union(R): Maker plays x, Breaker answers y (−1 = pass), continue at node c.
Soundness lemmas: supersets can be dropped; a Maker stone outside union(R) is a pass and never helps Maker; an
extra/arbitrary Breaker stone never hurts Breaker; for S, Breaker answers in the component Maker just played in.

## Checker (`check_bcert.py`, no shared code with bcert.cpp)
Rebuilds the targets from the definition with its own code, replays every Maker line, demands the listed Maker moves
equal union(R) exactly, checks each Breaker reply is a free live cell, and verifies every leaf. `--roots a,b,…`
checks the root node fully but descends only into those root moves, so a big certificate can be checked in pieces
of < 9 minutes (all pieces together = full check). `--digest` stores visited (node, residual) pairs as 128-bit
BLAKE2b digests to save memory (a collision could only skip a re-check).

## Results (this session)
| game | solver | cert nodes (Q format) | checker |
|---|---|---|---|
| L(4)–L(7) | BREAKER, ≤ 0.3 s | 36 / 295 / 744 / 2,467 | VALID |
| L(8) | BREAKER, 4 s, 2.7e5 calls | 24,022 (also checked in P format: 290,891 nodes) | VALID (≈16 s) |
| L(9) | BREAKER, 135 s, 6.5e6 calls | 499,990 (135 MB, regenerate with `QLEAF=1 ./bcert 9 one L9.cert`) | VALID: 4 runs `--digest --roots` 0–8, 9–17, 18–26, 27–35 (211–266 s each) |
| L(10) | BREAKER, per root move (`ROOT=x`), all 40 moves, 79–440 s each | 40 partial certs, 157k–1.21M nodes | **VALID: all 40 root moves (C++), completed 2026-12-30** |
Full 4×n (both ends) n=5,6,7: MAKER (consistent with the known empty-board Maker wins).

Corruption tests (all rejected unless noted): on the L(7) P-format certificate, 5 seeds each of changed Breaker
reply, dropped Maker move, dropped pair, moved pair endpoint, ES leaf turned into Z — 25/25 INVALID; the L(7)
certificate checked as the FULL game — INVALID; on the L(8) Q/S certificate, M node turned into Q (3/3 INVALID),
child pointer redirected to the root (3/3 INVALID), dropped Maker move (INVALID). One changed Breaker reply in L(8)
was still VALID: that alternative reply also wins (the checker re-verified the whole subtree under it).

## 2026-12-28: fast C++ checker and L(10) per-root-move certificates
New `check_bcert_fast.cpp` — a **third implementation** of the checker, written from the format spec above (no code
shared with `bcert.cpp` or `check_bcert.py`). Same rules; visited (node, residual) pairs are memoised by a 128-bit
hash. Both checkers now take `--partial`: a `ROOT=x` certificate (header `BCERT_V1 PARTIAL`) lists only some root
Maker moves; each listed one is verified completely and the checker prints which ones. A root move's subtree is
self-contained, so "Breaker wins L(n)" = every one of the 4n root moves verified, possibly across several
partial certificates and sessions (same argument as `--roots`). Without `--partial` a PARTIAL cert is rejected.

**Agreement with the Python checker:** L(4)–L(8) all VALID, and on L(8) both report exactly 260,349 node visits and
236,329 leaf checks; on L(10) root move 5 both report exactly 3,536,597 visits / 3,213,413 leaf checks.
Speed: L(8) 0.9 s (Python 16 s); one L(10) root move 15–40 s (Python ~8 min).
**Corruption tests (C++):** L(8): changed Breaker reply 4/5 INVALID (the 5th reply also wins; the subtree was
re-verified), dropped Maker move 5/5, M→Q 5/5, child redirected to root 5/5, Q→E 5/5, E→Z 5/5, swapped S children
5/5 INVALID; L(7) cert read as the FULL game INVALID; on the L(10) root-5 partial cert: changed reply 3/3, dropped Maker
move 2/2, M→Q 2/2, child→root 2/2 INVALID; PARTIAL cert without `--partial` INVALID.

**L(10), CHECKED (C++ checker), 13 of 40 root Maker moves: 0, 2, 5–15** — each is a Breaker win (root 5 also checked
by the Python checker). Per-move solver/checker numbers and certificate hashes are in `L10_progress.txt`
(certs 157k–730k nodes, 69–150 MB; regenerate deterministically, not committed).
Not yet checked: 1, 3, 4, 16–39 (1, 3, 4, 35–39 are BREAKER by the solver in the 2026-12-25 session; 16–34 never run).
Root 1 hit the 540 s timeout this time (machine was shared by 4 jobs); rerun it alone.
Resume: `QLEAF=1 ROOT=x timeout 540 ./bcert 10 one L10_x.cert && ./check_bcert_fast L10_x.cert --partial`, one job per core.

## 2026-12-30: L(10) completed — CHECKED: Breaker wins L(10)
The remaining 27 root Maker moves (1, 3, 4, 16–39) were solved with `QLEAF=1 ROOT=x timeout 540 ./bcert 10 one`
(79–330 s each, 4,388 s total, one solver per core) and each certificate was checked with `check_bcert_fast --partial`:
**27/27 VALID**, 0 INVALID. Together with the 13 moves of 2026-12-28, every one of the 40 root Maker moves of L(10)
has a checked Breaker certificate, so **Breaker wins the one-ended game L(10)** (checked; previously Codex's
solver-only result). Certificates 171k–1.21M nodes; hashes and counts per move in `L10_progress.txt`; regenerating
gives the same hash (roots 1, 4, 16, 31 regenerated twice, identical SHA-256). Peak solver memory ≈3 GB per job,
so two jobs plus a checker fit the 7 GB workspace only just (a third process got OOM-killed once).

**Second checker:** the Python checker `check_bcert.py --partial` also says VALID on root 31 (2,281,652 node visits,
2,100,849 leaf checks — identical counts to the C++ checker); root 5 was cross-checked the same way on 2026-12-28.
The other 38 roots are checked by the C++ checker only.

**Corruption tests on the root-31 certificate** (`corrupt_bcert.py`, 3 seeds each): dropped Maker move 3/3, child
pointer redirected to the root 3/3, Q leaf → E 3/3, root move relabelled 3/3 INVALID; changed Breaker reply 2/3
INVALID — the third (node 70883, reply 28→23) is VALID in **both** checkers with identical counts: that reply also
wins with the same shared subtree (both checkers memoise on (node, residual), so the subtree was re-verified for the
new residual). Partial cert read without `--partial`: INVALID.

Next: L(11) is out of reach for this solver as is (Codex: 44/44 openings >20 min). Options: stronger leaves (pairing
on the residual after one Breaker move, i.e. 2-ply lookahead), or per-root-move + per-Breaker-reply splitting.
