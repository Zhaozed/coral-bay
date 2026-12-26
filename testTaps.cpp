#include <initializer_list>
#include "AquariumHome/Gesture.h"
#include <cassert>
#include <cstdio>
using namespace reef;
struct Test {
 Detector d; uint32_t t=0; int tap=0,shake=0;
 void tick(int x,int dt=10){
  int16_t raw[3]={int16_t(x),0,8192};Event e=d.sample(t,raw);
  tap+=e==TAP;shake+=e==SHAKE;t+=dt;
 }
 void rest(int n){while(n--)tick(0);}
};
int main(){
 for(int ms:{150,180,200,250,320}){
  Test a;a.t=UINT32_MAX-990;a.rest(80);
  for(int i=0;i<5;i++){a.tick(4000);a.tick(-3000);a.tick(1800);a.rest(ms/10-3);}
  a.rest(100);printf("%dms 5 taps => %d TAP, %d SHAKE\n",ms,a.tap,a.shake);
  assert(a.tap==5&&a.shake==0);
 }
 Test b;b.rest(90);for(int i=0;i<40;i++)b.tick(i%2?-5000:5000);b.rest(250);
 assert(b.tap==0&&b.shake==1);
 Test c;c.rest(80);c.tick(3300);c.rest(3);c.tick(2700);c.rest(6);c.tick(1700);c.rest(80);
 assert(c.tap==1&&c.shake==0);
 puts("PASS sustained shake, bounce suppression, clock wrap");
}
