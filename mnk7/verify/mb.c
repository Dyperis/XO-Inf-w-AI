// plain exhaustive Maker-Breaker solver: Maker moves first; Maker wins iff he owns a whole clause.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int n, nc; unsigned cl[64]; unsigned char *memo; unsigned p3[20];
static int mwin(unsigned m){ for(int i=0;i<nc;i++) if((m&cl[i])==cl[i]) return 1; return 0; }
// returns 1 if Maker (to move when turn==0) eventually wins
int solve(unsigned m, unsigned b, int turn, unsigned code){
  if(mwin(m)) return 1;
  unsigned freec = ((1u<<n)-1) & ~(m|b);
  if(!freec) return 0;
  unsigned idx = code*2+turn;
  if(memo[idx]) return memo[idx]-1;
  int res;
  if(turn==0){ res=0; for(int c=0;c<n&&!res;c++) if(freec>>c&1) res=solve(m|1u<<c,b,1,code+p3[c]); }
  else { res=1; for(int c=0;c<n&&res;c++) if(freec>>c&1) res=solve(m,b|1u<<c,0,code+2*p3[c]); }
  memo[idx]=res+1; return res;
}
int main(int argc,char**argv){ n=atoi(argv[1]); nc=argc-2; for(int i=0;i<nc;i++) cl[i]=atoi(argv[i+2]);
  p3[0]=1; for(int i=1;i<=n;i++) p3[i]=p3[i-1]*3; memo=calloc(p3[n]*2,1);
  printf(solve(0,0,0,0)?"MAKER wins (strategy FAILS)\n":"BREAKER wins (tile is safe)\n"); }
