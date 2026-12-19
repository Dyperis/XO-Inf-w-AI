// Exhaustive enumeration of line-to-piece assignments for one tiling, each solved as a Maker-Breaker game
// (Maker first) on the tile.  Independent of mb.cpp: exact (m,b) memo keys, separate code.
// Input (stdin): "H n" then one line per 7-line class: options separated by '|', each option a list of "r,c".
// Usage: ./enum_assign call_limit [certdir]   -> prints counts; prints any BREAKER family in full;
//        optional chunking: ./enum_assign call_limit certdir K j  (families with index%K==j)
//        with certdir, writes a Maker-win strategy tree for every distinct MAKER family (cert_<i>.txt).
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
struct PH{ size_t operator()(const pair<u64,u64>&p)const{ return p.first*0x9E3779B97F4A7C15ULL ^ (p.second+0x632BE59BD9B4E019ULL)*0xC2B2AE3D27D4EB4FULL; } };
static vector<u64> T; static unordered_map<pair<u64,u64>,char,PH> memo; static long long calls, LIM; static unordered_map<pair<u64,u64>,u64,PH> wmove;
struct Lim{};
bool solve(u64 m,u64 b,int turn){ // turn 0: Maker to move. returns true iff Maker wins
  if(++calls>LIM) throw Lim();
  u64 live=0,ones=0; int nones=0; double w=0;
  for(u64 t:T){ if(t&b) continue; u64 r=t&~m; if(!r) return true; live|=r; int k=__builtin_popcountll(r); w+=ldexp(1.0,-k); if(k==1 && !(ones&r)){ones|=r;nones++;} }
  if(!live) return false;
  if(turn==0){ if(nones) return true; if(w<0.5) return false; }
  else { if(nones>=2) return true; if(w<1.0) return false; }
  auto key=make_pair(m,b|(turn?(1ULL<<63):0)); // bit 63 never a cell when H*n<=63; checked in main
  auto it=memo.find(key); if(it!=memo.end()) return it->second;
  bool r;
  if(turn==1 && nones==1) r=solve(m,b|ones,0);
  else{
    vector<pair<double,u64>> mv;
    for(u64 c=live;c;c&=c-1){ u64 x=c&-c; double s=0; for(u64 t:T) if(!(t&b)&&(t&x)) s+=ldexp(1.0,-__builtin_popcountll(t&~m)); mv.push_back({-s,x}); }
    sort(mv.begin(),mv.end());
    if(turn==0){ r=false; for(auto&p:mv) if(solve(m|p.second,b,1)){r=true; wmove[{m,b}]=p.second; break;} }
    else{ r=true; for(auto&p:mv) if(!solve(m,b|p.second,0)){r=false;break;} }
  }
  memo[key]=r; return r;
}
// Strategy DAG: lines "m b c" (hex m, hex b, cell c) = Maker's move c in Maker-to-move position (m,b).
// Positions where Maker already has a target with one free cell left (and unhit) are not listed (trivial wins).
static set<pair<u64,u64>> seen;
void emit(u64 m,u64 b,FILE*f){
  if(seen.count({m,b})) return; seen.insert({m,b});
  for(u64 t:T){ if(t&b) continue; if(__builtin_popcountll(t&~m)<=1) return; }
  u64 live=0; for(u64 t:T) if(!(t&b)) live|=t&~m;
  u64 pick=0; if(!wmove.count({m,b})) solve(m,b,0);
  if(wmove.count({m,b})) pick=wmove[{m,b}];
  if(!pick){ fprintf(stderr,"emit: no winning move\n"); exit(2); }
  fprintf(f,"%llx %llx %d\n",m,b,__builtin_ctzll(pick)); m|=pick;
  for(u64 t:T) if(!(t&b) && (t&~m)==0) return;
  live=0; for(u64 t:T) if(!(t&b)) live|=t&~m;
  for(u64 c=live;c;c&=c-1){ u64 x=c&-c; emit(m,b|x,f); }
}
int main(int argc,char**argv){
  LIM=atoll(argv[1]); const char* certdir = argc>2?argv[2]:nullptr;
  int CK = argc>4?atoi(argv[3]):1, CJ = argc>4?atoi(argv[4]):0;   // optional chunking: solve families k with k%CK==CJ
  int H,n; string line; getline(cin,line); sscanf(line.c_str(),"%d %d",&H,&n); if(H*n>63){fprintf(stderr,"too big\n");return 1;}
  vector<vector<u64>> L;
  while(getline(cin,line)){ if(line.empty()) continue; vector<u64> opts; stringstream ss(line); string part;
    while(getline(ss,part,'|')){ istringstream is(part); string tok; u64 m=0; while(is>>tok){int r,c; sscanf(tok.c_str(),"%d,%d",&r,&c); m|=1ULL<<(r*n+c);} opts.push_back(m); }
    L.push_back(opts); }
  set<vector<u64>> fams; vector<int> idx(L.size(),0);
  while(true){
    vector<u64> F; for(size_t i=0;i<L.size();i++) F.push_back(L[i][idx[i]]);
    sort(F.begin(),F.end()); F.erase(unique(F.begin(),F.end()),F.end());
    vector<u64> G; for(u64 t:F){ bool sup=false; for(u64 u:F) if(u!=t && (u&t)==u){sup=true;break;} if(!sup) G.push_back(t);} 
    fams.insert(G);
    size_t i=0; while(i<L.size() && ++idx[i]==(int)L[i].size()){ idx[i]=0; i++; } if(i==L.size()) break;
  }
  int mk=0,br=0,un=0,k=0; long long maxcalls=0;
  for(auto&G:fams){ if(k%CK!=CJ){k++;continue;} T=G; memo.clear(); wmove.clear(); calls=0; int res;
    try{ res=solve(0,0,0)?1:0; }catch(Lim&){ res=2; }
    maxcalls=max(maxcalls,calls);
    if(res==1){ mk++; if(certdir){ char fn[512]; snprintf(fn,512,"%s/cert_%d.txt",certdir,k); FILE*f=fopen(fn,"w");
        fprintf(f,"%d %d %zu\n",H,n,G.size()); for(u64 t:G) fprintf(f,"%llu\n",t); LIM=LLONG_MAX; seen.clear(); emit(0,0,f); LIM=atoll(argv[1]); fclose(f);} }
    else if(res==0){ br++; printf("BREAKER family:"); for(u64 t:G) printf(" %llu",t); printf("\n"); }
    else un++;
    k++; }
  printf("distinct_families=%zu MAKER=%d BREAKER=%d UNKNOWN=%d max_calls=%lld\n",fams.size(),mk,br,un,maxcalls);
}
