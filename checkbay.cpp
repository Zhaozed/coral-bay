#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cassert>
#include <cstring>
using namespace std;
struct {uint16_t data[57600];
 uint16_t* getBuffer(){return data;}
 void fillScreen(int){memset(data,0,sizeof data);}
 void drawPixel(int x,int y,int c){if(x>=0&&x<240&&y>=0&&y<240)data[y*240+x]=c;}
 void fillRect(int x,int y,int w,int h,int c){for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)drawPixel(i,j,c);}
 void drawCircle(int x,int y,int r,int c){for(float a=0;a<6.28;a+=.2)drawPixel(x+round(r*sin(a)),y+round(r*cos(a)),c);}
 void setCursor(int,int){} void setTextColor(int){} void print(const char*){}
}canvas;
int rgb(int r,int g,int b){return (r>>3)<<11|(g>>2)<<5|(b>>3);}
struct {template<typename... A>void printf(const char*,A...){}void println(const char*){}}Serial;
long random(long lo,long hi){return lo+rand()%(hi-lo);}
bool fishInTank(int){return true;}bool fishVisible(int){return true;}bool seamControlled(int){return false;}
float crabX=109,crabY=214,crabSpeed;int crabDirection=1;
struct W{float x,y,vx;int direction;}swimmers[]={{23,50,0,1},{146,101,0,-1},{73,152,0,1}};
void finishAtEdge(int,float){}
#include "Bay.h"
int main(){
 for(int n=1;n<=320;n++){
  bay::advance(.05f);
  if(n==10||n==200){bay::draw();fwrite(canvas.data,2,57600,stdout);}
  if(n==200)assert(bay::flip>.99);
 }
 assert(!bay::flip);
 for(int i=0;i<60;i++){
  bay::feed();
  for(int j=0;j<25;j++)bay::advance(.05f);
  assert(bay::food[0].live);
  for(int j=0;j<95;j++)bay::advance(.05f);
 }
 for(int i=0;i<5;i++){bay::feed();bay::advance(.1f);bay::advance(.1f);}
 int count=0;for(auto p:bay::food)count+=p.live;assert(count==5);
 fprintf(stderr,"PASS minimum visibility + five live pellets\n");
 int wins=0;for(auto f:bay::b)wins+=f.wins;
 fprintf(stderr,"60 pellets, %d bites\n",wins);assert(wins==60);
 bay::shake();assert(bay::panic>2);for(int j=0;j<50;j++)bay::advance(.05f);assert(!bay::panic);
}
