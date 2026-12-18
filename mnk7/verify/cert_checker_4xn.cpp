// Claude's independent checker for Gemini CERT_V1 Maker-win certificates, using Claude's own target set.
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
int n; vector<u64> T;
int id(int r,int c){return (r-1)*n+(c-1);} // match cert indexing r*n+c (0-based)
u64 B(int r,int c){return 1ULL<<id(r,c);}
void add(vector<pair<int,int>> v){u64 m=0;for(auto[r,c]:v)m|=B(r,c);T.push_back(m);}
void build(){
  for(int r=1;r<=4;r++){ add({{r,1},{r,2},{r,3},{r,4}}); add({{r,n-3},{r,n-2},{r,n-1},{r,n}});
    for(int j=2;j<=n-7;j++){vector<pair<int,int>>v;for(int t=0;t<7;t++)v.push_back({r,j+t});add(v);} }
  for(int c=1;c<=n;c++) add({{1,c},{2,c},{3,c},{4,c}});
  for(int j=1;j<=n-3;j++){ add({{1,j},{2,j+1},{3,j+2},{4,j+3}}); add({{1,j+3},{2,j+2},{3,j+1},{4,j}}); }
  add({{2,1},{1,2}}); add({{3,1},{2,2},{1,3}}); add({{2,1},{3,2},{4,3}});
  add({{2,n},{1,n-1}}); add({{3,n},{2,n-1},{1,n-2}}); add({{2,n},{3,n-1},{4,n-2}});
}
struct Nd{char k; int mv=-1,nx=-1,nf=0,def=-1,df=0; vector<array<int,3>> br;};
vector<Nd> N;
bool won(u64 m){for(u64 t:T) if((m&t)==t) return true; return false;}
int flipc(int c){int r=c/n, col=c%n; return r*n+(n-1-col);}
unordered_set<string> okA; long long visits=0;
string err;
bool chk(u64 m,u64 b,int turn,int node,int flip){
  visits++;
  if(won(m)) return true;
  u64 full=(1ULL<<(4*n))-1; if((m|b)==full){err="full";return false;}
  if(node<0||node>=(int)N.size()){err="bad node";return false;}
  Nd&d=N[node];
  if(turn==0){
    if(d.k!='M'){err="expected M";return false;}
    int mv=flip?flipc(d.mv):d.mv; if((m|b)>>mv&1){err="illegal";return false;}
    u64 m2=m|(1ULL<<mv); if(won(m2)) return true; if(d.nx<0){err="leaf no win";return false;}
    return chk(m2,b,1,d.nx,flip^d.nf);
  } else {
    if(d.k!='A'){err="expected A";return false;}
    string key=to_string(m)+","+to_string(b)+","+to_string(node)+","+to_string(flip);
    if(okA.count(key)) return true;
    int cid[64],cf[64]; fill(cid,cid+64,-1);
    for(auto&x:d.br){int c=flip?flipc(x[0]):x[0]; cid[c]=x[1]; cf[c]=flip^x[2];}
    for(int c=0;c<4*n;c++){ if((m|b)>>c&1) continue;
      int ci=cid[c],f=cf[c]; if(ci<0){ if(d.def<0){err="missing branch";return false;} ci=d.def; f=flip^d.df; }
      if(!chk(m,b|(1ULL<<c),0,ci,f)) return false; }
    okA.insert(key); return true;
  }
}
int main(int argc,char**argv){ ifstream in(argv[1]); string s; int nn=0;
  while(in>>s){ if(s=="N"){in>>n;} else if(s=="NODES"){in>>nn;break;} else if(s=="INIT_M"||s=="INIT_B"){int k;in>>k; if(k){fprintf(stderr,"nonempty init unsupported\n");return 2;}} else if(s=="WINNER"||s=="INIT_TURN"){in>>s; if(s!="MAKER"){fprintf(stderr,"only MAKER certs\n");return 2;}} }
  build(); N.resize(nn); string line; getline(in,line);
  for(int i=0;i<nn;i++){ getline(in,line); istringstream is(line); string k; is>>k; N[i].k=k[0];
    if(k=="M"||k=="B") is>>N[i].mv>>N[i].nx>>N[i].nf; else if(k=="A"){int nb; is>>N[i].def>>N[i].df>>nb; for(int j=0;j<nb;j++){array<int,3>a; is>>a[0]>>a[1]>>a[2]; N[i].br.push_back(a);} } }
  bool ok=chk(0,0,0,0,0);
  printf("n=%d targets=%zu nodes=%d result=%s visits=%lld %s\n",n,T.size(),nn,ok?"VALID Maker win":"INVALID",visits,err.c_str());
}
