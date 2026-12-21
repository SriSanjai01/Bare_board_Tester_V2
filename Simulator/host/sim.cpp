#include "Arduino.h"
#include "../v2_tester/v2_tester.ino"
// the simulated board: pads of one net are connected. FAULT: o12 = pad 12 broken off its net, s3_7 = nets 3 and 7 shorted. 1 / 0 = always / never
int grp(int i){int g=pads[i].net;size_t k=0;while((k=FAULT.find_first_of("os",k))!=std::string::npos){int a=0,b=0;if(FAULT[k]=='o'){a=atoi(&FAULT[k+1]);if(a==i)g=1000+i;}else{sscanf(&FAULT[k],"s%d_%d",&a,&b);if(g==b)g=a;}k++;}return g;}
int under(Pt t){int b=-1;float d=.6f;for(size_t i=0;i<pads.size();i++)if(dist(pads[i].p,t)<d){d=dist(pads[i].p,t);b=i;}return b;}
bool hook(){if(!probesDown)return false;int a=under(tip[0]),b=under(flip(tip[1]));if(FAULT=="1")return true;return a>=0&&b>=0&&grp(a)==grp(b);}
int main(){HOOK=hook;setup();for(;;)loop();}
