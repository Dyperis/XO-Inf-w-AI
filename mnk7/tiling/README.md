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
