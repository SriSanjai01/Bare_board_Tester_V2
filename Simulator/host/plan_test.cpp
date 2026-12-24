// The firmware's own plan.h and arm_math.h against brute force, on random boards. argument: seed in plan_seed.h
#include "Arduino.h"
#include "v2_tester/plan.h"
#include "plan_seed.h"
static unsigned S=SEED*2654435761u|1; static float rnd(float a,float b){S^=S<<13;S^=S>>17;S^=S<<5;return a+(b-a)*(S>>8)/16777216.0f;}
struct UF{std::vector<int>g;UF(int n):g(n){for(int i=0;i<n;i++)g[i]=i;}int r(int i){while(g[i]!=i)i=g[i];return i;}void j(int a,int b){g[r(b)]=r(a);}};
int main(){int bad=0,boards=0;long pairs=0,tests=0,firmTries=0,firmBad=0;uint32_t t0=0;
 for(;boards<N;boards++){
  float w=(int)rnd(20,161),h=(int)rnd(20,161);if(!clampHolds(w,h)){boards--;continue;}int n=(int)rnd(2,boards%5==0?120:40),nets=1+(int)rnd(0,boards%3==0?4:n);float near=boards%2?0:10,slack=boards%4>1?5/57.29578f:0,off=boards%3?1:0;const bool pref=slack>0||off>0;
  std::vector<Pad>P;for(int i=0;i<n;i++)P.push_back({{rnd(-w/2,w/2),rnd(-h/2,h/2)},(int)rnd(0,nets)});
  UF u(n);std::vector<bool>cov(nets*nets,false),need(nets*nets,false);auto two=[&](int a,int b){a=P[a].net;b=P[b].net;return a<b?a*nets+b:b*nets+a;};
  UF truth(n),firm(n);std::vector<bool>can(nets*nets,false);
  for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(P[i].net!=P[j].net&&(near<=0||dist(P[i].p,P[j].p)<=near))need[two(i,j)]=true;
  for(int turn=0;turn<2;turn++){std::vector<Test>T;Plan pl;std::vector<bool>canFirm(nets*nets,false);if(!makePlan(P,turn,w,h,near,5000,T,pl,slack,off)){printf("FAIL board %d refused\n",boards);bad++;break;}
   float W=turn?h:w,H=turn?w:h;auto at=[&](int i){return turn?quarterTurn(P[i].p):P[i].p;};int op=0,sh=0;
   for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){pairs++;if(canTest(at(i),at(j),W,H)){if(P[i].net==P[j].net)truth.j(i,j);else can[two(i,j)]=true;}if(pref&&canTest(at(i),at(j),W,H,slack,off)){if(P[i].net==P[j].net)firm.j(i,j);else canFirm[two(i,j)]=true;}}
   for(auto&t:T){tests++;if(pref&&!canTest(at(t.a),at(t.b),W,H,slack,off)&&(t.expectConnected?firm.r(t.a)==firm.r(t.b):canFirm[two(t.a,t.b)])){printf("FAIL board %d turn %d: a pair that needs the board exactly in place, though another would do\n",boards,turn);bad++;}if(pref&&canTest(at(t.a),at(t.b),W,H,slack,off))for(int k=0;k<4;k++){firmTries++;const float g=rnd(-slack,slack),c=cosf(g),z=sinf(g),ox=rnd(-off,off),oy=rnd(-off,off);auto lie=[&](Pt p){return Pt{p.x*c-p.y*z+ox,p.x*z+p.y*c+oy};};Pt l,r;if(choosePads(lie(at(t.a)),lie(at(t.b)),l,r,W,H))firmBad++;}Pt l,r;const char*y=choosePads(at(t.a),at(t.b),l,r,W,H);if(y||t.a==t.b||t.expectConnected!=(P[t.a].net==P[t.b].net)){printf("FAIL board %d turn %d: a planned test cannot run\n",boards,turn);bad++;}
    if(!y){float j[2];if(!inReach(l)||!inReach(flip(r))||!armJoints(l,j)||!armJoints(flip(r),j)||!tipsSafe(l,r)){printf("FAIL board %d: outside the limits\n",boards);bad++;}Leg g[3];if(!planMove(PARK,flip(PARK),l,r,g)||!planMove(l,r,PARK,flip(PARK),g)){printf("FAIL board %d: no way to a planned test\n",boards);bad++;}}
    if(t.expectConnected){op++;if(u.r(t.a)==u.r(t.b)){printf("FAIL board %d: a needless open test\n",boards);bad++;}u.j(t.a,t.b);}else{sh++;if(cov[two(t.a,t.b)]){printf("FAIL board %d: a short test twice\n",boards);bad++;}cov[two(t.a,t.b)]=true;}}
   for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if((u.r(i)==u.r(j))!=(truth.r(i)==truth.r(j))){printf("FAIL board %d turn %d: opens not covered\n",boards,turn);bad++;i=n;break;}
   int left=0,ol=0;for(int k=0;k<nets*nets;k++){if(cov[k]!=(need[k]&&can[k])){printf("FAIL board %d turn %d: shorts not covered\n",boards,turn);bad++;break;}left+=need[k]&&!cov[k];}
   std::vector<bool>seen(nets,false);for(int i=0;i<n;i++)if(truth.r(i)==i){ol+=seen[P[i].net];seen[P[i].net]=true;}
   if(op!=pl.opens||sh!=pl.shorts||left!=pl.shortsLeft||ol!=pl.opensLeft){printf("FAIL board %d turn %d: counts %d %d %d %d, said %d %d %d %d\n",boards,turn,op,sh,ol,left,pl.opens,pl.shorts,pl.opensLeft,pl.shortsLeft);bad++;}}}
 // forward and backward arm maths agree everywhere the arm can be told to go
 float worst=0;int pts=0;for(float x=-REACH;x<=REACH;x+=2.5f)for(float y=-REACH;y<=REACH;y+=2.5f){Pt t={x,y},b;if(fromLine(t)<0)continue;float j[2];pts++;if(!armJoints(t,j)||!armTip(j,b)){printf("FAIL no answer at %.1f %.1f\n",x,y);bad++;continue;}worst=std::max(worst,dist(t,b));}
 printf("seed %d: %d boards, %ld pad pairs, %ld planned tests, arm maths at %d places, worst round trip %.4f mm, preferred pairs with the board lying anyhow: %ld of %ld not possible, %d wrong\n",(int)SEED,boards,pairs,tests,pts,worst,firmBad,firmTries,bad);fflush(stdout);return 0;}
