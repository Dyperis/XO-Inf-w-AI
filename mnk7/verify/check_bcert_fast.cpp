// check_bcert_fast.cpp — third implementation of the BCERT_V1 Breaker-certificate checker (Claude, 2026-12-28).
// Written from the format specification in BCERT.md; shares no code with bcert.cpp or check_bcert.py.
//
// Usage: ./check_bcert_fast CERT [--roots a,b,...] [--partial] [--corrupt KIND SEED]
//   --roots   : verify the root node's bookkeeping fully but descend only into the listed root Maker moves.
//   --partial : the certificate comes from `ROOT=... ./bcert`, so its root lists only SOME Maker moves.  The root's
//               listed moves must be distinct cells of union(R0); each is verified completely; the program prints
//               exactly which root moves were verified.  "Breaker wins L(n)" needs every cell of union(R0) verified
//               (possibly across several partial certificates — each root move's subtree is self-contained).
// Rules checked (soundness argument in BCERT.md):
//   R = inclusion-minimal sets of {t \ Maker : t target, t ∩ Breaker = ∅}, recomputed on every path from the root.
//   Z: R empty.  E: sum 2^-|A| < 1/2 (exact integers).  P: disjoint pairs inside union(R), each A ⊇ some pair.
//   Q: the checker itself finds such a pairing by exhaustive search.  S: k >= 2 cell-disjoint components, ordered by
//   lowest cell, component i continues at child i.  M: the listed Maker moves = union(R) exactly; after Maker plays
//   x no residual set may be empty; Breaker's reply is -1 (an arbitrary stone) or a cell of union(R after x).
//   At every visited node Maker is to move and no residual set may have <= 1 cell.
// Visited (node, residual) pairs are memoised by a 128-bit hash (two independent 64-bit multiply-xorshift hashes);
// a collision could only make the checker skip a re-check.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>
#include <set>
#include <random>
using namespace std;
typedef uint64_t W;
typedef vector<W> F;

static int N; static bool ONE;
static int cellOf(int r, int c) { return (r - 1) * N + (c - 1); }   // r = 1..4, c = 1..N

static F buildTargets() {
  vector<vector<pair<int,int>>> L;
  for (int r = 1; r <= 4; r++) {                 // rows
    vector<pair<int,int>> a; for (int c = 1; c <= 4; c++) a.push_back({r, c}); L.push_back(a);   // left end piece
    for (int s = 2; s + 6 <= N - 1; s++) {       // 7-windows starting at columns 2..N-7
      vector<pair<int,int>> w; for (int t = 0; t < 7; t++) w.push_back({r, s + t}); L.push_back(w); }
    if (!ONE) { vector<pair<int,int>> b; for (int c = N - 3; c <= N; c++) b.push_back({r, c}); L.push_back(b); }
  }
  for (int c = 1; c <= N; c++) { vector<pair<int,int>> v; for (int r = 1; r <= 4; r++) v.push_back({r, c}); L.push_back(v); }
  for (int s = 1; s + 3 <= N; s++) {             // diagonals across all four rows
    vector<pair<int,int>> d1, d2; for (int t = 0; t < 4; t++) { d1.push_back({1 + t, s + t}); d2.push_back({4 - t, s + t}); }
    L.push_back(d1); L.push_back(d2); }
  L.push_back({{1, 2}, {2, 1}}); L.push_back({{1, 3}, {2, 2}, {3, 1}}); L.push_back({{2, 1}, {3, 2}, {4, 3}});
  if (!ONE) { L.push_back({{1, N - 1}, {2, N}}); L.push_back({{1, N - 2}, {2, N - 1}, {3, N}}); L.push_back({{2, N}, {3, N - 1}, {4, N - 2}}); }
  F out;
  for (auto& v : L) { W m = 0; for (auto [r, c] : v) { if (r < 1 || r > 4 || c < 1 || c > N) { fprintf(stderr, "bad cell\n"); exit(2); } m |= W(1) << cellOf(r, c); } out.push_back(m); }
  return out;
}
static int pc(W x) { return __builtin_popcountll(x); }
static F minimalize(F f) {                       // sort by size, keep sets with no kept subset, canonical order
  sort(f.begin(), f.end(), [](W a, W b) { return pc(a) != pc(b) ? pc(a) < pc(b) : a < b; });
  F keep;
  for (W a : f) { bool dom = false; for (W b : keep) if ((a & b) == b) { dom = true; break; } if (!dom) keep.push_back(a); }
  sort(keep.begin(), keep.end()); return keep;
}
static W unionOf(const F& f) { W u = 0; for (W a : f) u |= a; return u; }

struct K { int node; W h1, h2; bool operator==(const K& o) const { return node == o.node && h1 == o.h1 && h2 == o.h2; } };
struct KH { size_t operator()(const K& k) const { return k.h1 ^ (k.h2 * 0x9E3779B97F4A7C15ULL) ^ (W)k.node; } };
static void hashFam(const F& f, W& h1, W& h2) {   // f is in canonical (sorted minimal) order
  h1 = 0x243F6A8885A308D3ULL; h2 = 0x13198A2E03707344ULL;
  for (W a : f) {
    W x = a + 0x9E3779B97F4A7C15ULL; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL; x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL; x ^= x >> 31;
    h1 = (h1 ^ x) * 0x100000001B3ULL; h1 ^= h1 >> 32;
    W y = a * 0xD6E8FEB86659FD93ULL; y ^= y >> 32; y *= 0xA0761D6478BD642FULL; y ^= y >> 29;
    h2 = (h2 + y) * 0xE7037ED1A0B428DBULL; h2 = (h2 << 23) | (h2 >> 41);
  }
  h1 ^= f.size(); h2 += f.size() * 0x8EBC6AF09C88C6E3ULL;
}

// exhaustive pairing search: every set must contain one of the chosen disjoint pairs
static bool pairRec(const F& R, vector<int>& alive, W used, vector<W>& pairs) {
  int best = -1, bk = 99;
  for (int i : alive) { int k = pc(R[i] & ~used); if (k < 2) return false; if (k < bk) { bk = k; best = i; } }
  if (best < 0) return true;
  W fr = R[best] & ~used; vector<int> cs; for (W t = fr; t; t &= t - 1) cs.push_back(__builtin_ctzll(t));
  for (size_t i = 0; i < cs.size(); i++) for (size_t j = i + 1; j < cs.size(); j++) {
    W p = (W(1) << cs[i]) | (W(1) << cs[j]);
    vector<int> rest; for (int k : alive) if ((R[k] & p) != p) rest.push_back(k);
    pairs.push_back(p);
    if (pairRec(R, rest, used | p, pairs)) return true;
    pairs.pop_back();
  }
  return false;
}
static bool verifyPairs(const F& R, const vector<W>& pairs) {
  W used = 0, U = unionOf(R);
  for (W p : pairs) { if (pc(p) != 2 || (p & used) || (p & ~U)) return false; used |= p; }
  for (W a : R) { bool ok = false; for (W p : pairs) if ((a & p) == p) { ok = true; break; } if (!ok) return false; }
  return true;
}

static vector<string> lines;
static bool fail(const char* fmt, long a, long b = 0) { fprintf(stdout, "INVALID: "); fprintf(stdout, fmt, a, b); fprintf(stdout, "\n"); return false; }

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage\n"); return 2; }
  set<int> roots; bool useRoots = false, partial = false; string ck; int cseed = 0;
  for (int i = 2; i < argc; i++) {
    if (!strcmp(argv[i], "--roots")) { useRoots = true; string s = argv[++i]; size_t p = 0; while (p < s.size()) { size_t q = s.find(',', p); if (q == string::npos) q = s.size(); roots.insert(atoi(s.substr(p, q - p).c_str())); p = q + 1; } }
    else if (!strcmp(argv[i], "--partial")) partial = true;
    else if (!strcmp(argv[i], "--corrupt")) { ck = argv[++i]; cseed = atoi(argv[++i]); }
  }
  // read whole file (plain text; decompress beforehand)
  FILE* fp = fopen(argv[1], "rb"); if (!fp) { perror("open"); return 2; }
  { string cur; char buf[1 << 16]; size_t r; while ((r = fread(buf, 1, sizeof buf, fp)) > 0) for (size_t i = 0; i < r; i++) { if (buf[i] == '\n') { lines.push_back(cur); cur.clear(); } else cur += buf[i]; } if (!cur.empty()) lines.push_back(cur); }
  fclose(fp);
  if (lines.size() < 4 || lines[0].rfind("BCERT_V1", 0) != 0) { puts("INVALID: bad header"); return 1; }
  bool hdrPartial = lines[0].find("PARTIAL") != string::npos;
  if (hdrPartial && !partial) { puts("INVALID: PARTIAL certificate checked without --partial"); return 1; }
  char g[16]; if (sscanf(lines[1].c_str(), "GAME %15s", g) != 1 || sscanf(lines[2].c_str(), "N %d", &N) != 1) { puts("INVALID: header"); return 1; }
  ONE = !strcmp(g, "ONE"); if (!ONE && strcmp(g, "FULL")) { puts("INVALID: game"); return 1; }
  if (4 * N > 64) { puts("INVALID: board too big"); return 1; }
  long nn; if (sscanf(lines[3].c_str(), "NODES %ld", &nn) != 1 || (long)lines.size() - 4 != nn) { puts("INVALID: node count"); return 1; }
  lines.erase(lines.begin(), lines.begin() + 4);
  if (!ck.empty()) {                            // deliberate corruption for testing the checker
    mt19937 rng(cseed); vector<long> idx; char want = ck[0] == 'B' ? 'M' : ck[0];
    for (long i = 0; i < nn; i++) if (!lines[i].empty() && lines[i][0] == want) idx.push_back(i);
    if (idx.empty()) { puts("no node to corrupt"); return 2; }
    long i = idx[rng() % idx.size()]; vector<string> tok; { size_t p = 0; string& s = lines[i]; while (p < s.size()) { size_t q = s.find(' ', p); if (q == string::npos) q = s.size(); tok.push_back(s.substr(p, q - p)); p = q + 1; } }
    int k = tok.size() > 1 ? atoi(tok[1].c_str()) : 0, j = k ? rng() % k : 0;
    if (ck == "Breply") tok[3 + 3 * j] = to_string((atoi(tok[3 + 3 * j].c_str()) + 1 + rng() % 7) % (4 * N));
    else if (ck == "Mdrop") { tok.erase(tok.begin() + 2 + 3 * j, tok.begin() + 5 + 3 * j); tok[1] = to_string(k - 1); }
    else if (ck == "MtoQ") tok = {"Q"};
    else if (ck == "Mroot") tok[4 + 3 * j] = "0";
    else if (ck == "QtoE") tok = {"E"};
    else if (ck == "EtoZ") tok = {"Z"};
    else if (ck == "Sswap" && k >= 2) swap(tok[2], tok[3]);
    else { puts("unknown corruption"); return 2; }
    string s; for (size_t t = 0; t < tok.size(); t++) s += (t ? " " : "") + tok[t]; lines[i] = s;
    printf("[corrupted %s at node %ld]\n", ck.c_str(), i);
  }
  F R0 = minimalize(buildTargets()); W U0 = unionOf(R0);
  unordered_set<K, KH> seen; seen.reserve(1 << 20);
  struct Item { int node; F R; };
  vector<Item> st; st.push_back({0, R0});
  long visits = 0, leaves = 0; vector<int> rootDone;
  while (!st.empty()) {
    Item it = move(st.back()); st.pop_back();
    int c = it.node; F& R = it.R;
    if (c < 0 || c >= nn) return !fail("bad node index %ld", c);
    K key{c, 0, 0}; hashFam(R, key.h1, key.h2);
    if (!seen.insert(key).second) continue;
    visits++;
    for (W a : R) if (pc(a) <= 1) return !fail("node %ld: Maker to move with a residual set of size <= 1", c);
    const string& s = lines[c];
    vector<long> v; char kind = s.empty() ? '?' : s[0];
    { const char* p = s.c_str() + 1; char* e; while (*p) { while (*p == ' ') p++; if (!*p) break; long x = strtol(p, &e, 10); if (e == p) return !fail("node %ld: parse error", c); v.push_back(x); p = e; } }
    W U = unionOf(R);
    if (kind == 'Z') { if (!R.empty() || !v.empty()) return !fail("node %ld: Z with %ld live sets", c, R.size()); leaves++; }
    else if (kind == 'E') {
      if (!v.empty()) return !fail("node %ld: malformed E", c);
      unsigned __int128 sum = 0; for (W a : R) sum += (unsigned __int128)1 << (64 - pc(a));
      if (sum >= ((unsigned __int128)1 << 63)) return !fail("node %ld: Erdos-Selfridge sum >= 1/2", c);
      leaves++; }
    else if (kind == 'P') {
      if (v.empty() || (long)v.size() != 1 + 2 * v[0]) return !fail("node %ld: malformed P", c);
      vector<W> pairs; for (long i = 0; i < v[0]; i++) { long a = v[1 + 2 * i], b = v[2 + 2 * i]; if (a < 0 || b < 0 || a >= 64 || b >= 64 || a == b) return !fail("node %ld: bad pair", c); pairs.push_back((W(1) << a) | (W(1) << b)); }
      if (!verifyPairs(R, pairs)) return !fail("node %ld: pairing does not cover", c);
      leaves++; }
    else if (kind == 'Q') {
      if (!v.empty()) return !fail("node %ld: malformed Q", c);
      vector<int> alive; for (size_t i = 0; i < R.size(); i++) alive.push_back(i);
      vector<W> pairs; if (!pairRec(R, alive, 0, pairs) || !verifyPairs(R, pairs)) return !fail("node %ld: Q but no pairing found", c);
      leaves++; }
    else if (kind == 'S') {
      if (v.empty() || (long)v.size() != 1 + v[0] || v[0] < 2) return !fail("node %ld: malformed S", c);
      // components by union-find over cells
      vector<W> comp;   // cell masks
      for (W a : R) { W m = a; vector<W> rest; for (W cm : comp) { if (cm & m) m |= cm; else rest.push_back(cm); } rest.push_back(m); comp.swap(rest); }
      if ((long)comp.size() != v[0]) return !fail("node %ld: S lists %ld components, actual differs", c, v[0]);
      sort(comp.begin(), comp.end(), [](W a, W b) { return __builtin_ctzll(a) < __builtin_ctzll(b); });
      for (size_t i = 0; i < comp.size(); i++) { F sub; for (W a : R) if (a & comp[i]) sub.push_back(a); st.push_back({(int)v[1 + i], sub}); }
    }
    else if (kind == 'M') {
      if (v.empty() || (long)v.size() != 1 + 3 * v[0]) return !fail("node %ld: malformed M", c);
      long k = v[0]; W listed = 0;
      for (long i = 0; i < k; i++) { long x = v[1 + 3 * i]; if (x < 0 || x >= 64 || ((listed >> x) & 1)) return !fail("node %ld: bad/duplicate Maker move %ld", c, x); listed |= W(1) << x; }
      bool rootPartial = (c == 0 && partial);
      if (rootPartial) { if (listed & ~U0) return !fail("root: listed move outside union", 0); }
      else if (listed != U) return !fail("node %ld: Maker moves listed != union(R)", c);
      for (long i = 0; i < k; i++) {
        long x = v[1 + 3 * i], y = v[2 + 3 * i], ch = v[3 + 3 * i];
        F R1; for (W a : R) R1.push_back(a & ~(W(1) << x)); R1 = minimalize(R1);
        for (W a : R1) if (a == 0) return !fail("node %ld: Maker move %ld completes a target", c, x);
        F R2;
        if (y == -1) R2 = R1;
        else { if (y < 0 || y >= 64 || !((unionOf(R1) >> y) & 1)) return !fail("node %ld: Breaker reply %ld not a live free cell", c, y);
          for (W a : R1) if (!((a >> y) & 1)) R2.push_back(a); }
        if (c == 0) { if (useRoots && !roots.count(x)) continue; rootDone.push_back(x); }
        st.push_back({(int)ch, R2});
      }
    }
    else return !fail("node %ld: unknown kind", c);
  }
  sort(rootDone.begin(), rootDone.end());
  W done = 0; for (int x : rootDone) done |= W(1) << x;
  printf("VALID (%s n=%d, %ld nodes, %ld node visits, %ld leaf checks). Root Maker moves verified (%zu of %d):", ONE ? "ONE" : "FULL", N, nn, visits, leaves, rootDone.size(), pc(U0));
  for (int x : rootDone) printf(" %d", x);
  printf("\n%s\n", done == U0 ? "=> COMPLETE: Breaker wins this game." : "=> PARTIAL: not a full proof by itself.");
  return 0;
}
