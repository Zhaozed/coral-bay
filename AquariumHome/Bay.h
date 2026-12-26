#pragma once
#include "Sprites.h"
namespace bay {
constexpr float scale=.70f,speed=1.95f;
constexpr float MIN_VISIBLE_S=1.30f;
constexpr int FALL_MIN=170,FALL_MAX=220,REACT_MIN_MS=1050,REACT_MAX_MS=1550;
float t=0,panic=0,clockRay=0,flip=0,anchor=0,top=148,pop=0,px=0,py=0;
struct Body{float x,y,s;int d;float vy=0,bite=0;int wins=0,goal=-1;};
Body b[]={{65,50,19,1},{167,101,15,-1},{73,152,12,1},{127,214,16,1}};
struct Food{float x,y,age,v,wait[3];bool live;};
Food food[16]={};
float limit(float x,float lo,float hi){return fminf(hi,fmaxf(lo,x));}
float bob(int i){return i==3?0:3*sinf(t*1.35f+i);}
float dy(int i){return (i==1?1:i==3?-5:4)*scale+bob(i);}
bool local(int i){return fishInTank(i)&&!seamControlled(i);}
void feed(){
 static int last=-100;
 for(auto &p:food)if(!p.live){
  int x;do{x=random(12,229);}while(abs(x-last)<32);
  last=x;p={float(x),2,0,random(FALL_MIN,FALL_MAX+1)*.1f,{},true};
  for(auto &w:p.wait)w=random(REACT_MIN_MS,REACT_MAX_MS+1)*.001f;
  Serial.printf("BAY pellet x=%d\n",x);return;
 }
}
void shake(){
 for(auto &p:food)p.live=false;
 panic=2.1f;pop=0;
 for(auto &f:b)f.d=f.x<120?-1:1;
 Serial.println("BAY scatter");
}
void ray(float dt){
 Body &f=b[3];
 constexpr float m=36*scale,base=237-21*scale;
 if(panic)clockRay=0;
 clockRay+=dt;
 float x=f.x,y=base;
 Food* snack=nullptr;
 for(auto &p:food)if(p.live&&p.y>(flip>.2f?58:125)&&p.y<225&&(!snack||snack->y<p.y))snack=&p;
 if(snack&&!f.bite){clockRay=0;x=snack->x;y=snack->y+5*scale;}
 else if(clockRay<6){
  x+=f.d*(f.s*speed+panic*22)*dt;
  if(x<m||x>240-m){f.d=x<m?1:-1;x=limit(x,m,240-m);}
  y+=2*sinf(t*2);
 }else{
  if(!anchor){anchor=f.x;top=random(148,173);}
  x=anchor;
  if(clockRay<8.6f){y=top;x+=9*sinf((clockRay-6)*1.2f);}
  else if(clockRay<12.8f)y=top+sinf(t*2);
  if(clockRay>=15.6f){clockRay=0;f.d=f.x>120?-1:1;}
 }
 if(clockRay<6)anchor=0;
 flip=limit(flip+dt*(clockRay>7.9f&&clockRay<12.8f?2:-2),0,1);
 f.x=limit(f.x+limit(x-f.x,-84*dt,84*dt),m,240-m);
 f.y=fminf(base+2,f.y+limit(y-f.y,-54*dt,54*dt));
}
bool chase(int i,float dt){
 Body &f=b[i];float w=art[i].w*scale;
 float best=1e8f,dx=0,dy0=0;int goal=-1,d=1;
 for(int j=0;j<16;j++){
  Food &p=food[j];if(!p.live||p.age<p.wait[i]||p.y>195)continue;
  for(int a=-1;a<=1;a+=2){
   float x=p.x-a*(w-scale),y=p.y-dy(i);
   float cost=hypotf(x-f.x,y-f.y)+3*fmaxf(0,fmaxf(w-x,x+w-240))+(a==f.d?0:12)-(f.goal==j?22:0);
   if(cost<best){best=cost;goal=j;dx=x-f.x;dy0=y-f.y;d=a;}
  }
 }
 f.goal=goal;if(goal<0)return false;
 const float rush[]={74,77,68};
 float k=fminf(1,dt*rush[i]*sqrtf(speed)/fmaxf(.01f,hypotf(dx,dy0)));
 f.d=d;f.x+=dx*k;f.y=fmaxf(art[i].h*scale+3,f.y+dy0*k);f.vy=0;return true;
}
void step(float dt){
 t+=dt;panic=fmaxf(0,panic-dt);pop=fmaxf(0,pop-dt);
 for(auto &p:food)if(p.live){p.age+=dt;p.y+=dt*p.v;if(p.y>=235)p.live=false;}
 for(int i=0;i<4;i++){
  Body &f=b[i];f.bite=fmaxf(0,f.bite-dt);
  if(!local(i))continue;
  if(i==3){ray(dt);continue;}
  if(!f.bite&&chase(i,dt))continue;
  float w=art[i].w*scale,h=art[i].h*scale;
  float vx=f.d*(f.s*speed+110*powf(panic/2.1f,2)+35*f.bite);
  float aim=100+54*cosf(t*.26f+(2-i)*1.57f)+9*sinf(t*.7f+i)+(i%2?1:-1)*panic*26;
  for(int j=0;j<4;j++){
   if(i==j||!fishVisible(j))continue;
   float dx=fabsf(f.x-b[j].x),v=f.y-b[j].y;
   if(j==3){if(clockRay>5.2f&&clockRay<14&&dx<w+45*scale)aim=fminf(aim,top-h-24*scale);continue;}
   float r=h+art[j].h*scale+5;
   if(dx<w+art[j].w*scale+7&&fabsf(v)<r)aim+=(v>=0?1:-1)*(r-fabsf(v))*1.65f;
  }
  f.vy+=(limit((aim-f.y)*2,-58,58)-f.vy)*fminf(1,dt*5);
  f.x+=vx*dt;
  if(f.x<w+2||f.x>238-w){f.d=f.x<w+2?1:-1;f.x=limit(f.x,w+2,238-w);}
  f.y=limit(f.y+dt*f.vy,h+5,198-h);
 }
 for(auto &p:food)if(p.live && p.age>=MIN_VISIBLE_S){
  int winner=-1;float best=2.5f+2*scale;
  for(int i=0;i<4;i++)if(local(i)&&!b[i].bite){
   float x=b[i].x+(i==3?0:b[i].d*(art[i].w-1)*scale);
   float dist=hypotf(p.x-x,p.y-b[i].y-dy(i));
   if(dist<=best){best=dist;winner=i;}
  }
  if(winner>=0){
   Body &f=b[winner];f.d=-f.d;f.bite=.85f;f.goal=-1;f.wins++;
   pop=.85f;px=p.x;py=p.y;p.live=false;
   Serial.printf("BAY bite id=%d wins=%d age=%.2fs\n",winner,f.wins,p.age);
  }
 }
}
// V30 phone protocol anchors differ from simulator centre coordinates.
constexpr int offset[]={42,21,0,18};
void advance(float dt){
 for(int i=0;i<4;i++){
  Body &f=b[i];
  f.x=(i==3?crabX:swimmers[i].x)+offset[i];
  f.y=i==3?crabY:swimmers[i].y;
  f.d=i==3?crabDirection:swimmers[i].direction;
 }
 int n=ceilf(dt*100);
 for(int j=0;j<n;j++)step(dt/n);
 for(int i=0;i<4;i++)if(local(i)){
  Body &f=b[i];float x=f.x-offset[i];
  if(i==3){crabX=x;crabY=f.y;crabDirection=f.d;crabSpeed=f.s*speed;}
  else{auto &m=swimmers[i];m.x=x;m.y=f.y;m.direction=f.d;m.vx=f.s*speed;}
  if(i!=3||clockRay<6)finishAtEdge(i,x);
 }
}
void actor(int i){
 Body &f=b[i];int x=roundf(f.x),y=roundf(f.y+bob(i));
 float stretch=1;
 if(i==3){
  stretch=.68f+flip*.4f;
  for(int n=0;n<24;n++){
   float u=-f.d*n*(1-flip)*.95f+sinf(t*3+n*.22f)*n*.18f;
   canvas.drawPixel(x+roundf(scale*u),y+roundf(scale*(8*stretch+n*(.44f+flip*.55f))),n>20?0x6efb:0x43d7);
  }
  stretch*=1-.58f*sinf(flip*3.141593f);
 }
 const auto &s=art[i==3&&flip>.5f?4:i];
 for(int u=0;u<s.w;u++){
  float k=float(u)/s.w;
  int wave=roundf(sinf(t*5+i-k*3)*k*k*3);
  int dx=2*(i!=3&&f.d>0?s.w-1-u:u)-s.w;
  int l=roundf(dx*scale),r=roundf((dx+2)*scale);
  for(int v=0;v<s.h;v++){
   int c=s.px[v*s.w+u];if(!c)continue;
   int dy0=v*2-s.h+(i<3?wave:int(roundf(powf(fabsf(u-17)/17,1.55f)*sinf(3.8f*t+v*.18f)*(flip>.5f?2:6))));
   int a=roundf(dy0*scale*stretch),z=roundf((dy0+2)*scale*stretch);
   canvas.fillRect(x+l,y+a,r-l,z>a?z-a:1,s.pal[c]);
  }
 }
}
void draw(){
 canvas.fillScreen(0);
 for(auto &p:sandCoral)canvas.getBuffer()[p[0]]=p[1];
 for(int i=0;i<8;i++){
  int x=roundf((i*87+13)%232+4*sinf(.9f*t+i)),y=roundf(238-fmodf(t*(9+i%5)+i*53,240)),r=1+i*7%4;
  canvas.drawCircle(x,y,r,rgb(20,91,181));
  canvas.fillRect(x-r+1,y-r+1,r>=3?2:1,r>=3?2:1,rgb(79,203,255));
 }
 for(int i=0;i<4;i++)if(fishVisible(i))actor(i);
 for(auto &p:food)if(p.live){
  int x=p.x,y=roundf(p.y);
  canvas.fillRect(x-3,y-2,7,5,0x8a02);canvas.fillRect(x-2,y-3,5,7,0xec04);
  canvas.fillRect(x-2,y-2,4,4,0xfe49);canvas.fillRect(x-1,y-2,2,2,0xffdf);
 }
 if(pop){canvas.setCursor(px-5,fmaxf(0,py-14-(.85f-pop)*14));canvas.setTextColor(0xff90);canvas.print("+1");}
}
}
