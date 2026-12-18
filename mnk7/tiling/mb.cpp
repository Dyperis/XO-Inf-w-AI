// Generic Maker-Breaker solver (Maker first) for a target family read from stdin: one target per line, cells "r,c".
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
int n; vector<u64> T; unordered_map<u64,bool> memo[2]; long long calls=0; long long LIM;
bool solve(u64 m,u64 b,int turn){
  if(++calls>LIM) throw 1;
  u64 live=0,ones=0; int nones=0; double w=0;
  for(u64 t:T){ if(t&b) continue; u64 r=t&~m; if(!r) return true; live|=r; int k=__builtin_popcountll(r); w+=ldexp(1.0,-k); if(k==1){ if(!(ones&r)){ones|=r;nones++;} } }
  if(!live) return false;
  if(turn==0 && nones) return true;
  if(turn==1 && nones>=2) return true;
  if(w<0.5) return false;
  if(turn==1 && w<1.0) return false;
  u64 key=m*0x9E3779B97F4A7C15ULL ^ (b*0xC2B2AE3D27D4EB4FULL);
  auto it=memo[turn].find(key); if(it!=memo[turn].end()) return it->second;
  bool r;
  if(turn==1 && nones==1) r=solve(m,b|ones,0);
  else{
    vector<pair<double,u64>> mv;
    for(u64 c=live&~(m|b);c;c&=c-1){u64 x=c&-c; double s=0; for(u64 t:T){ if((t&b)||!(t&x)) continue; s+=ldexp(1.0,-__builtin_popcountll(t&~m)); } mv.push_back({-s,x});}
    sort(mv.begin(),mv.end());
    if(turn==0){ r=false; for(auto&p:mv) if(solve(m|p.second,b,1)){r=true;break;} }
    else { r=true; for(auto&p:mv) if(!solve(m,b|p.second,0)){r=false;break;} }
  }
  memo[turn][key]=r; return r;
}
int main(int argc,char**argv){ n=atoi(argv[1]); LIM=atoll(argv[2]); string line;
  while(getline(cin,line)){ istringstream is(line); string tok; u64 m=0; while(is>>tok){int r,c; sscanf(tok.c_str(),"%d,%d",&r,&c); m|=1ULL<<(r*n+c);} if(m)T.push_back(m);} 
  try{ bool r=solve(0,0,0); printf("%s calls=%lld\n",r?"MAKER":"BREAKER",calls);} catch(int){ printf("UNKNOWN calls>%lld\n",LIM);} }
