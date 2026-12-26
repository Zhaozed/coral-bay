#pragma once
#include <stdint.h>
#include <math.h>
namespace reef {
constexpr float TAP_G=0.15f, SHAKE_G=0.32f;
constexpr unsigned WINDOW_MS=300, SHAKE_COUNT=5, TAP_COOLDOWN_MS=150, SHAKE_COOLDOWN_MS=2200;
constexpr unsigned TAP_MAX_MS=70, SAMPLE_MS=10;
constexpr unsigned QUIET_MS=40, SHAKE_SPAN_MS=80;
constexpr float RELEASE_G=.10f;
enum Event { NONE, TAP, SHAKE };
struct Detector {
 float base[3]={}, dynamic=0, peak=0;
 unsigned warm=0, hits=0, first=0, last=0, cooldown=0, fired=0;
 bool pending=false, quiet=false, blocked=false;
 uint32_t sinceQuiet=0, firstHigh=0, window=0;
 Event sample(uint32_t now, const int16_t raw[3]){
   float square=0;
   for(int i=0;i<3;i++){
     float g=raw[i]/8192.f;
     if(!warm) base[i]=g;
     float d=g-base[i];
     base[i]+=d*(warm<60?.1f:.025f);
     square+=d*d;
   }
   dynamic=sqrtf(square);
   peak=fmaxf(peak,dynamic);
   if(warm<60){++warm;return NONE;}
   if(cooldown && now-fired>=cooldown)cooldown=0;
   if(!pending){
     if(dynamic<TAP_G)return NONE;
     pending=true;first=last=window=now;hits=0;
     blocked=(cooldown!=0);quiet=false;
   }
   // Count strong samples only within a single vibration burst.
   if(now-window>=WINDOW_MS){hits=0;window=now;}
   if(dynamic>=SHAKE_G){
     if(!hits)firstHigh=now;
     ++hits;
     if(hits>=SHAKE_COUNT && now-firstHigh>=SHAKE_SPAN_MS && cooldown!=SHAKE_COOLDOWN_MS){
       pending=false;cooldown=SHAKE_COOLDOWN_MS;fired=now;
       return SHAKE;
     }
   }
   if(dynamic>=TAP_G)last=now;
   if(dynamic>=RELEASE_G){quiet=false;return NONE;}
   if(!quiet){sinceQuiet=now;quiet=true;}
   if(now-sinceQuiet<QUIET_MS)return NONE;
   pending=false;
   if(!blocked && last-first<=TAP_MAX_MS && now-first<WINDOW_MS){
     // Measure spacing from impact onset, not from the end of the quiet gap.
     fired=first;cooldown=TAP_COOLDOWN_MS;
     return TAP;
   }
   return NONE;
 }
};
}
