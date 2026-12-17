// Router a griglia 0,1 mm, 2 strati, con rip-up negoziato (PathFinder)
#include <bits/stdc++.h>
using namespace std;
int W,H,N,K=4; // classi: 0=0.15 1=0.3 2=0.4 3=via
double hw[4]={.075,.1,.2,.25};const double CLR=.16;
vector<int> st[4][2]; vector<unsigned char> noVia; // st: 0 libero, >0 net, -1 bloccato
vector<unsigned short> cnt[4][2]; vector<float> hist[2];
struct T{vector<vector<int>> c;}; struct Net{int cls;vector<vector<int>> terms;}; // cella = l*W*H+y*W+x
vector<Net> nets; struct Seg{int a,b;}; vector<vector<Seg>> path; vector<vector<int>> stampc[4];
vector<pair<int,int>> disc[4][4];
void stamps(int n,int sg){ // celle occupate -> blocco per le altre net
  static vector<int> mark; static int tick=0; if(mark.empty()) mark.assign(W*H*2*4,0);
  tick++; int A=W*H; 
  if(sg>0) for(int k=0;k<K;k++) stampc[k][n].clear();
  if(sg<0){for(int k=0;k<K;k++){for(int c:stampc[k][n]) cnt[k][c/A][c%A]--; stampc[k][n].clear();}return;}
  auto put=[&](int c,int own){int l=c/A,p=c%A,x=p%W,y=p/W; for(int k=0;k<K;k++) for(auto&d:disc[k][own]){int X=x+d.first,Y=y+d.second; if(X<0||Y<0||X>=W||Y>=H)continue;int q=l*A+Y*W+X; if(mark[k*2*A+q]!=tick){mark[k*2*A+q]=tick;stampc[k][n].push_back(q);cnt[k][l][Y*W+X]++;}}};
  for(auto&s:path[n]){ if(s.a%A==s.b%A){put(s.a,3);put(s.b,3);} else {put(s.a,nets[n].cls);put(s.b,nets[n].cls);} }
}
int main(int c,char**v){
  FILE*f=fopen(v[1],"rb"); int h[3];fread(h,4,3,f);W=h[0];H=h[1];N=h[2];int A=W*H;
  for(int k=0;k<4;k++)for(int l=0;l<2;l++){st[k][l].resize(A);fread(st[k][l].data(),4,A,f);cnt[k][l].assign(A,0);}
  noVia.resize(A);fread(noVia.data(),1,A,f);for(int l=0;l<2;l++)hist[l].assign(A,0);
  nets.resize(N+1);path.resize(N+1);for(int k=0;k<4;k++)stampc[k].resize(N+1);
  for(int i=1;i<=N;i++){int a[2];fread(a,4,2,f);nets[i].cls=a[0];nets[i].terms.resize(a[1]);for(auto&t:nets[i].terms){int m;fread(&m,4,1,f);t.resize(m);fread(t.data(),4,m,f);}}
  fclose(f);
  for(int k=0;k<4;k++)for(int o=0;o<4;o++){double r=(hw[k]+hw[o]+CLR)*10-1e-6;int R=ceil(r);for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++)if(hypot(x,y)<r)disc[k][o].push_back({x,y});}
  vector<int> order;for(int i=1;i<=N;i++)if(nets[i].terms.size()>1)order.push_back(i);
  auto span=[&](int n){int x0=1e9,x1=-1,y0=1e9,y1=-1;for(auto&t:nets[n].terms)for(int q:t){int p=q%A;x0=min(x0,p%W);x1=max(x1,p%W);y0=min(y0,p/W);y1=max(y1,p/W);}return x1-x0+y1-y0;};
  sort(order.begin(),order.end(),[&](int a,int b){return span(a)<span(b);});
  vector<float> dist(2*A);vector<int> from(2*A),vis(2*A,0),tgt(2*A,0);int tk=0;float pres=.6;int best=1e9;
  bool ok_=false;vector<int> todo=order; mt19937 rng(atoi(v[3]));
  for(int it=0;it<atoi(v[4]);it++){
    int fail=0;
    for(int n:todo){
      stamps(n,-1);path[n].clear();int k=nets[n].cls;auto&T=nets[n].terms;
      vector<char> done(T.size(),0);vector<int> tree=T[0];done[0]=1;
      for(size_t r=1;r<T.size();r++){
        tk++; for(size_t i=0;i<T.size();i++)if(!done[i])for(int q:T[i])tgt[q]=tk*64+(int)min<size_t>(i,63);
        static vector<int> tid;if(tid.empty())tid.assign(2*A,0);for(size_t i=0;i<T.size();i++)if(!done[i])for(int q:T[i])tid[q]=i;
        int bx0=W,bx1=0,by0=H,by1=0;for(size_t i=0;i<T.size();i++)if(!done[i])for(int q:T[i]){int p=q%A;bx0=min(bx0,p%W);bx1=max(bx1,p%W);by0=min(by0,p/W);by1=max(by1,p/W);}
        auto hh=[&](int q){int p=q%A,x=p%W,y=p/W;int a=max({bx0-x,x-bx1,0}),b=max({by0-y,y-by1,0});return .999f*(max(a,b)+.414f*min(a,b));};
        priority_queue<pair<float,int>,vector<pair<float,int>>,greater<>> pq;
        auto relax=[&](int q,float d,int p){if(vis[q]!=tk||d<dist[q]){vis[q]=tk;dist[q]=d;from[q]=p;pq.push({d+hh(q),q});}};
        for(int q:tree)relax(q,0,-1); int hit=-1;
        while(!pq.empty()){auto[ff,q]=pq.top();pq.pop();float d=dist[q];if(ff>d+hh(q)+1e-3f)continue;if(tgt[q]/64==tk&&tgt[q]){hit=q;break;}
          int l=q/A,p=q%A,x=p%W,y=p/W;
          for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){if(!dx&&!dy)continue;int X=x+dx,Y=y+dy;if(X<0||Y<0||X>=W||Y>=H)continue;int P=Y*W+X;int s=st[k][l][P];if(s&&s!=n)continue;
            float co=(dx&&dy?1.414f:1.f)*(1+hist[l][P])*(1+pres*cnt[k][l][P]); if(from[q]>=0&&from[q]/A==l){int pv=from[q]%A;if(x-pv%W!=dx||y-pv/W!=dy)co+=.15f;}relax(l*A+P,d+co,q);}
          if(!noVia[p]){bool ok=true;int cc=0;for(int L=0;L<2;L++){int s=st[3][L][p];if(s&&s!=n)ok=false;cc+=cnt[3][L][p];}if(ok)relax((1-l)*A+p,d+12*(1+hist[0][p]+hist[1][p])*(1+pres*cc),q);}
        }
        if(hit<0){fail++;fprintf(stderr,"net %d terminale irraggiungibile\n",n);break;}
        int id=tid[hit];done[id]=1;for(int q:T[id])tree.push_back(q);
        for(int q=hit;from[q]>=0;q=from[q]){path[n].push_back({q,from[q]});tree.push_back(q);}
      }
      stamps(n,1);
    }
    // conflitti: pista di n dentro l'area bloccata da altre net
    vector<int> bad,cc_;for(int n:order){bool b=false;vector<int> own;for(auto&s:path[n]){bool via=s.a%A==s.b%A;int k=via?3:nets[n].cls;for(int q:{s.a,s.b}){int l=q/A,p=q%A;
          // conteggio altrui = totale - proprio(1)
          if(cnt[k][l][p]>1){b=true;hist[l][p]+=.5f;cc_.push_back(p);}}}if(b)bad.push_back(n);}
    printf("iter %d conflitti %zu falliti %d\n",it,bad.size(),fail);fflush(stdout);
    if(bad.size()<6)for(int n:bad)printf(" %d",n);if(bad.empty()&&!fail){ok_=true;break;}
    pres=min(pres*1.35f,12.f);todo=bad;pres=it<12?min(.6f*(float)pow(1.35,it),12.f):(float)(2*pow(1.5,it%9));
    if((int)bad.size()<best){best=bad.size();FILE*o=fopen(v[2],"w");for(int n:order)for(auto&s:path[n])fprintf(o,"%d %d %d\n",n,s.a,s.b);fclose(o);}
    if(it>6&&cc_.size()){vector<char> near(A,0);int R=12+rng()%30;for(int p:cc_)for(int y=-R;y<=R;y+=3)for(int x=-R;x<=R;x+=3){int X=p%W+x,Y=p/W+y;if(X>=0&&Y>=0&&X<W&&Y<H)near[Y*W+X]=1;}
      for(int n:order){if(find(bad.begin(),bad.end(),n)!=bad.end())continue;bool h=false;for(auto&s:path[n])if(near[s.a%A]){h=true;break;}if(h&&rng()%2)todo.push_back(n);}}
    shuffle(todo.begin(),todo.end(),rng);
    if(0){todo=order;shuffle(todo.begin(),todo.end(),rng);}
  }
  if(!ok_)return 0;
  FILE*o=fopen(v[2],"w");for(int n:order)for(auto&s:path[n])fprintf(o,"%d %d %d\n",n,s.a,s.b);fclose(o);
}
