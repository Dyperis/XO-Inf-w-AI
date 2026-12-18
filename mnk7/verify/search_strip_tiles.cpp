#include <iostream>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <random>
#include <map>
#include <chrono>

using namespace std;

// Exact 2-bit-per-state TileSolver for N <= 14
struct TileSolver {
    int n;
    uint32_t full;
    vector<uint32_t> pow3;
    vector<uint8_t> mem;
    vector<uint16_t> clauses;

    TileSolver(int n_) : n(n_), full((1u << n_) - 1) {
        pow3.resize(n + 1, 1);
        for (int i = 1; i <= n; ++i) pow3[i] = pow3[i - 1] * 3;
        mem.assign((pow3[n] + 3) / 4, 0);
    }

    inline int get_mem(uint32_t idx) const { return (mem[idx >> 2] >> ((idx & 3) * 2)) & 3; }
    inline void set_mem(uint32_t idx, int v) {
        uint32_t bi = idx >> 2; int sh = (idx & 3) * 2;
        mem[bi] = (mem[bi] & ~(3u << sh)) | ((uint8_t)v << sh);
    }

    bool maker_turn(uint32_t m, uint32_t b, uint32_t code) {
        bool all_hit = true;
        for (uint16_t c : clauses) {
            if ((m & c) == c) return false;
            if ((b & c) == 0) all_hit = false;
        }
        if (all_hit || (m | b) == full) return true;
        int cm = get_mem(code);
        if (cm) return cm == 1;

        uint32_t rem = full ^ (m | b);
        uint32_t t = rem;
        while (t) {
            int mv = __builtin_ctz(t); t &= t - 1;
            uint32_t nm = m | (1u << mv);
            for (uint16_t c : clauses) {
                if ((nm & c) == c) { set_mem(code, 2); return false; }
            }
        }
        t = rem;
        while (t) {
            int mv = __builtin_ctz(t); t &= t - 1;
            if (!breaker_turn(m | (1u << mv), b, code + pow3[mv])) {
                set_mem(code, 2); return false;
            }
        }
        set_mem(code, 1);
        return true;
    }

    bool breaker_turn(uint32_t m, uint32_t b, uint32_t code) {
        if ((m | b) == full) return true;
        uint32_t urgent = 0;
        bool all_hit = true;
        for (uint16_t c : clauses) {
            if (b & c) continue;
            all_hit = false;
            uint32_t left = c & ~m;
            if (__builtin_popcount(left) == 1) urgent |= left;
        }
        if (all_hit) return true;
        if (urgent) {
            if (__builtin_popcount(urgent) > 1) return false;
            int mv = __builtin_ctz(urgent);
            return maker_turn(m, b | urgent, code + 2 * pow3[mv]);
        }
        uint32_t rem = full ^ (m | b);
        int mvs[16], cnt = 0, sc[16];
        uint32_t t = rem;
        while (t) {
            int mv = __builtin_ctz(t); t &= t - 1;
            mvs[cnt] = mv;
            int s = 0; uint32_t bit = 1u << mv;
            for (uint16_t c : clauses) if (!(c & b) && (c & bit)) s += 100 / __builtin_popcount(c & ~m);
            sc[cnt++] = s;
        }
        for (int i = 0; i < cnt; ++i)
            for (int j = i + 1; j < cnt; ++j)
                if (sc[j] > sc[i]) { swap(sc[i], sc[j]); swap(mvs[i], mvs[j]); }
        for (int i = 0; i < cnt; ++i) {
            if (maker_turn(m, b | (1u << mvs[i]), code + 2 * pow3[mvs[i]])) return true;
        }
        return false;
    }

    bool can_block(const vector<uint16_t>& raw) {
        vector<uint16_t> s = raw;
        sort(s.begin(), s.end(), [](uint16_t a, uint16_t b) {
            return __builtin_popcount(a) < __builtin_popcount(b);
        });
        clauses.clear();
        for (uint16_t c : s) {
            if (__builtin_popcount(c) <= 1) return false;
            bool sub = false;
            for (uint16_t mc : clauses) if ((mc & c) == mc) { sub = true; break; }
            if (!sub) clauses.push_back(c);
        }
        uint16_t used2 = 0;
        for (uint16_t c : clauses) {
            if (__builtin_popcount(c) == 2) {
                if (used2 & c) return false;
                used2 |= c;
            }
        }
        fill(mem.begin(), mem.end(), 0);
        return maker_turn(0, 0, 0);
    }
};

struct Opt { int tile_id; uint16_t mask; };
struct Orbit { vector<Opt> opts; };

// Partition of M x W cylinder into R tiles of equal size S = (M * W) / R
// Plus each cell (rx, y) can have a period shift kx (actual x = rx + kx * W)
vector<Orbit> get_orbits(int M, int W, int R, const vector<int>& tile_of, const vector<int>& local_idx, const vector<int>& shift_of) {
    auto locate = [&](int x, int y) -> tuple<int, int, int> {
        int rx = ((x % W) + W) % W;
        int cell = y * W + rx;
        int tid = tile_of[cell];
        int lidx = local_idx[cell];
        int base_x = rx + shift_of[cell] * W;
        int t_shift = (x - base_x) / W;
        return {tid, t_shift, lidx};
    };

    vector<Orbit> orbits;
    auto process_line = [&](const vector<pair<int,int>>& pts) {
        map<pair<int,int>, uint16_t> slices;
        for (auto [x, y] : pts) {
            auto [tid, sh, lidx] = locate(x, y);
            slices[{tid, sh}] |= (1u << lidx);
        }
        vector<Opt> opts;
        for (auto& [key, m] : slices) {
            if (__builtin_popcount(m) >= 2) opts.push_back({key.first, m});
        }
        // Deduplicate (tid, mask)
        sort(opts.begin(), opts.end(), [](const Opt& a, const Opt& b) {
            if (a.tile_id != b.tile_id) return a.tile_id < b.tile_id;
            return a.mask < b.mask;
        });
        opts.erase(unique(opts.begin(), opts.end(), [](const Opt& a, const Opt& b) {
            return a.tile_id == b.tile_id && a.mask == b.mask;
        }), opts.end());
        orbits.push_back({opts});
    };

    for (int sx = 0; sx < W; ++sx) {
        for (int y = 0; y < M; ++y) {
            vector<pair<int,int>> pts;
            for (int t = 0; t < 7; ++t) pts.push_back({sx + t, y});
            process_line(pts);
        }
        for (int y0 = 0; y0 <= M - 7; ++y0) {
            vector<pair<int,int>> pts;
            for (int t = 0; t < 7; ++t) pts.push_back({sx, y0 + t});
            process_line(pts);
            vector<pair<int,int>> d1, d2;
            for (int t = 0; t < 7; ++t) {
                d1.push_back({sx + t, y0 + t});
                d2.push_back({sx + t, y0 + 6 - t});
            }
            process_line(d1);
            process_line(d2);
        }
    }
    return orbits;
}

bool solve_assignment(int R, int S, const vector<Orbit>& orbits, TileSolver& solver, vector<vector<uint16_t>>& out_clauses) {
    for (auto& o : orbits) if (o.opts.empty()) return false;
    vector<vector<uint16_t>> cur(R);
    vector<Orbit> rem;
    for (auto& o : orbits) {
        if (o.opts.size() == 1) {
            cur[o.opts[0].tile_id].push_back(o.opts[0].mask);
        } else {
            rem.push_back(o);
        }
    }
    for (int r = 0; r < R; ++r) {
        if (!solver.can_block(cur[r])) return false;
    }
    sort(rem.begin(), rem.end(), [](const Orbit& a, const Orbit& b) {
        return a.opts.size() < b.opts.size();
    });

    int steps = 0;
    auto bt = [&](auto& self, int idx) -> bool {
        if (++steps > 4000) return false;
        if (idx == (int)rem.size()) { out_clauses = cur; return true; }
        for (auto& op : rem[idx].opts) {
            if (find(cur[op.tile_id].begin(), cur[op.tile_id].end(), op.mask) != cur[op.tile_id].end()) {
                return self(self, idx + 1);
            }
        }
        auto opts = rem[idx].opts;
        sort(opts.begin(), opts.end(), [&](const Opt& a, const Opt& b) {
            int pa = __builtin_popcount(a.mask), pb = __builtin_popcount(b.mask);
            if (pa != pb) return pa > pb;
            return cur[a.tile_id].size() < cur[b.tile_id].size();
        });
        for (auto& op : opts) {
            cur[op.tile_id].push_back(op.mask);
            if (solver.can_block(cur[op.tile_id])) {
                if (self(self, idx + 1)) return true;
            }
            cur[op.tile_id].pop_back();
        }
        return false;
    };
    return bt(bt, 0);
}

void run_search(int M, int W, int R, int ms_budget) {
    int N = M * W;
    int S = N / R;
    TileSolver solver(S);
    mt19937 rng(1337 + M * 100 + W);
    auto t0 = chrono::steady_clock::now();
    int trials = 0, tested = 0;
    int best_min_mx = 0, best_cnt2 = 999;

    while (chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - t0).count() < ms_budget) {
        // Initialize balanced partition of N cells into R tiles (top-to-bottom contiguous helps)
        vector<int> perm(N);
        for (int i = 0; i < N; ++i) perm[i] = i;
        // Start with row-ordered tiles + small perturbation
        vector<int> tile_of(N), local_idx(N), shift_of(N, 0);
        for (int i = 0; i < N; ++i) {
            int y = i / W, x = i % W;
            tile_of[i] = (i * R) / N;
            shift_of[i] = 0;
        }
        // Random swaps + shift tweaks
        for (int k = 0; k < 20; ++k) {
            int a = rng() % N, b = rng() % N;
            swap(tile_of[a], tile_of[b]);
        }
        auto recompute_lidx = [&]() {
            vector<int> cnt(R, 0);
            for (int i = 0; i < N; ++i) local_idx[i] = cnt[tile_of[i]]++;
        };
        recompute_lidx();

        auto eval_sc = [&]() -> tuple<int, int, int> {
            auto orbs = get_orbits(M, W, R, tile_of, local_idx, shift_of);
            int empty_o = 0, min_mx = 99, cnt2 = 0, sum_mx = 0;
            for (auto& o : orbs) {
                if (o.opts.empty()) { empty_o++; min_mx = 0; continue; }
                int mx = 0;
                for (auto& op : o.opts) mx = max(mx, (int)__builtin_popcount(op.mask));
                min_mx = min(min_mx, mx);
                if (mx <= 2) cnt2++;
                sum_mx += mx;
            }
            return {-empty_o, min_mx * 100 - cnt2, sum_mx};
        };

        auto cur_sc = eval_sc();
        for (int step = 0; step < 250; ++step) {
            if (rng() % 3 == 0) {
                int c = rng() % N;
                int old = shift_of[c];
                shift_of[c] = uniform_int_distribution<int>(-1, 1)(rng);
                auto nsc = eval_sc();
                if (nsc >= cur_sc) cur_sc = nsc;
                else shift_of[c] = old;
            } else {
                int a = rng() % N, b = rng() % N;
                if (tile_of[a] == tile_of[b]) continue;
                swap(tile_of[a], tile_of[b]);
                recompute_lidx();
                auto nsc = eval_sc();
                if (nsc >= cur_sc) cur_sc = nsc;
                else { swap(tile_of[a], tile_of[b]); recompute_lidx(); }
            }
        }
        trials++;
        auto orbs = get_orbits(M, W, R, tile_of, local_idx, shift_of);
        int min_mx = 99, cnt2 = 0;
        for (auto& o : orbs) {
            if (o.opts.empty()) { min_mx = 0; break; }
            int mx = 0;
            for (auto& op : o.opts) mx = max(mx, (int)__builtin_popcount(op.mask));
            min_mx = min(min_mx, mx);
            if (mx <= 2) cnt2++;
        }
        if (min_mx > best_min_mx || (min_mx == best_min_mx && cnt2 < best_cnt2)) {
            best_min_mx = min_mx; best_cnt2 = cnt2;
        }
        if (min_mx >= 2 && cnt2 <= 8) {
            tested++;
            vector<vector<uint16_t>> sol;
            if (solve_assignment(R, S, orbs, solver, sol)) {
                cout << "SUCCESS! M=" << M << " W=" << W << " R=" << R << " S=" << S
                     << " trials=" << trials << " tested=" << tested << " min_mx=" << min_mx << " cnt2=" << cnt2 << endl;
                for (int y = 0; y < M; ++y) {
                    cout << "y=" << y << ": ";
                    for (int x = 0; x < W; ++x) {
                        int c = y * W + x;
                        cout << "T" << tile_of[c] << "(sh=" << shift_of[c] << ",id=" << local_idx[c] << ") ";
                    }
                    cout << endl;
                }
                for (int r = 0; r < R; ++r) {
                    cout << "Tile " << r << " clauses (" << sol[r].size() << "):";
                    for (uint16_t m : sol[r]) cout << " " << m;
                    cout << endl;
                }
                return;
            }
        }
    }
    cout << "M=" << M << " W=" << W << " R=" << R << " S=" << S
         << ": no solution in " << trials << " trials (tested=" << tested
         << ", best_min_mx=" << best_min_mx << ", best_cnt2=" << best_cnt2 << ")" << endl;
}

int main() {
    run_search(7, 4, 2, 5000); // M=7, W=4, two 14-cell tiles
    run_search(8, 3, 2, 5000); // M=8, W=3, two 12-cell tiles
    run_search(9, 4, 3, 5000); // M=9, W=4, three 12-cell tiles
    return 0;
}
