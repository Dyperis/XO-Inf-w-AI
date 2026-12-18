// Independent spot-check solver for the 4xn truncated game (spec from Codex SPEC.md / paper Fig.2)
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
int n; vector<u64> T; unordered_map<u64,bool> memo[2]; long long calls=0;
int id(int r,int c){return (c-1)*4+(r-1);} // r,c 1-based
u64 B(int r,int c){return 1ULL<<id(r,c);}
void add(vector<pair<int,int>> v){u64 m=0;for(auto[r,c]:v)m|=B(r,c);T.push_back(m);}
void build(bool oneEnded){
  T.clear();
  for(int r=1;r<=4;r++){ add({{r,1},{r,2},{r,3},{r,4}}); if(!oneEnded) add({{r,n-3},{r,n-2},{r,n-1},{r,n}});
    for(int j=2;j<=n-7;j++){vector<pair<int,int>>v;for(int t=0;t<7;t++)v.push_back({r,j+t});add(v);} }
  for(int c=1;c<=n;c++) add({{1,c},{2,c},{3,c},{4,c}});
  for(int j=1;j<=n-3;j++){ add({{1,j},{2,j+1},{3,j+2},{4,j+3}}); add({{1,j+3},{2,j+2},{3,j+1},{4,j}}); }
  add({{2,1},{1,2}}); add({{3,1},{2,2},{1,3}}); add({{2,1},{3,2},{4,3}});
  if(!oneEnded){ add({{2,n},{1,n-1}}); add({{3,n},{2,n-1},{1,n-2}}); add({{2,n},{3,n-1},{4,n-2}}); }
  sort(T.begin(),T.end()); T.erase(unique(T.begin(),T.end()),T.end());
  vector<u64> R; for(u64 a:T){bool sup=false; for(u64 b:T) if(b!=a && (a&b)==b){sup=true;break;} if(!sup)R.push_back(a);} T=R;
}
// returns true if Maker wins. turn 0 = Maker to move
bool solve(u64 m,u64 b,int turn){
  calls++;
  u64 full=(n==16)?~0ULL:((1ULL<<(4*n))-1);
  u64 live=0; vector<u64> res; u64 ones=0; int nones=0;
  for(u64 t:T){ if(t&b) continue; u64 r=t&~m; if(!r) return true; live|=r; if(__builtin_popcountll(r)==1){ if(!(ones&r)){ones|=r;nones++;} } }
  if(!live) return false;
  { double w=0; for(u64 t:T){ if(t&b) continue; w+=ldexp(1.0,-__builtin_popcountll(t&~m)); } if(w<0.5) return false; }
  if(turn==0 && nones) return true;
  if(turn==1 && nones>=2) return true;
  u64 key=m*0x9E3779B97F4A7C15ULL ^ (b*0xC2B2AE3D27D4EB4FULL);
  auto it=memo[turn].find(key^(u64)turn); if(it!=memo[turn].end()) return it->second;
  bool r;
  if(turn==1 && nones==1){ r=solve(m,b|ones,0); }
  else {
    u64 cand=live&~(m|b); vector<pair<double,u64>> mv;
    for(u64 c=cand;c;c&=c-1){u64 x=c&-c; double w=0; for(u64 t:T){ if((t&b)||!(t&x)) continue; w+=ldexp(1.0,-__builtin_popcountll(t&~m)); } mv.push_back({-w,x});}
    sort(mv.begin(),mv.end());
    if(turn==0){ r=false; for(auto&p:mv){ if(solve(m|p.second,b,1)){r=true;break;} } }
    else { r=true; for(auto&p:mv){ if(!solve(m,b|p.second,0)){r=false;break;} } }
    // if no candidate (shouldn't happen when live) 
  }
  memo[turn][key^(u64)turn]=r; return r;
}
int main(int argc,char**argv){ n=atoi(argv[1]); string mode=argv[2];
  if(mode=="pos"){ build(false); string line; while(getline(cin,line)){ if(line.empty())continue; string b=line.substr(0,line.find(' ')); u64 m=0,bb=0; int r=1,c=1; for(char ch:b){ if(ch=='/'){r++;c=1;continue;} if(ch=='M')m|=B(r,c); if(ch=='B')bb|=B(r,c); c++; } calls=0; memo[0].clear(); memo[1].clear(); bool w=solve(m,bb,1); printf("%s %s %lld\n",b.c_str(),w?"M":"B",calls);} return 0; } bool one=(argc>3&&string(argv[3])=="one"); build(one);
  bool r; auto t0=chrono::steady_clock::now();
  if(mode=="root") r=solve(0,0,0); else r=solve(B(1,1)|B(4,1),B(2,1),1);
  double s=chrono::duration<double>(chrono::steady_clock::now()-t0).count();
  printf("n=%d mode=%s%s targets=%zu winner=%s calls=%lld %.2fs\n",n,mode.c_str(),one?" one-ended":"",T.size(),r?"MAKER":"BREAKER",calls,s); }
