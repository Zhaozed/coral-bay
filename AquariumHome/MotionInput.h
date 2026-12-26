#pragma once
#include <Wire.h>
#include "Gesture.h"
namespace reef {
constexpr uint8_t ADDRESS=0x68;
static QueueHandle_t events;
static bool readRegs(uint8_t reg,uint8_t* data,size_t n){
 Wire.beginTransmission(ADDRESS);
 Wire.write(reg);
 if(Wire.endTransmission(false)!=0 || Wire.requestFrom(ADDRESS,n)!=n)return false;
 for(size_t i=0;i<n;i++)data[i]=Wire.read();
 return true;
}
static bool config(uint8_t reg,uint8_t value){
 Wire.beginTransmission(ADDRESS);
 Wire.write(reg);Wire.write(value);
 return Wire.endTransmission()==0;
}
static void poll(void*){
 Serial.printf("[MPU] 0x68 SDA=4 SCL=5 tap=%.2fg shake=%.2fg count=%u/%ums cooldown=%u/%ums\n",
 TAP_G,SHAKE_G,SHAKE_COUNT,WINDOW_MS,TAP_COOLDOWN_MS,SHAKE_COOLDOWN_MS);
 for(;;){
   uint8_t id=0;
   bool ok=Wire.begin(4,5,100000);
   Wire.setTimeOut(15);
   ok=ok && readRegs(0x75,&id,1);
   const bool is6500=(id==0x70);
   if(ok && id!=0x68 && !is6500)
     Serial.printf("[MPU] unsupported WHO=0x%02x at 0x68\n",id);
   ok=ok && (id==0x68 || is6500) && config(0x6b,1);
   vTaskDelay(pdMS_TO_TICKS(100));
   // MPU-6500 has a separate accelerometer low-pass filter at 0x1D.
   uint8_t range=0;
   if(ok && config(0x1a,3) && config(0x1c,8) && (!is6500 || config(0x1d,3))
       && readRegs(0x1c,&range,1) && (range & 0x18)==8){
     Serial.printf("[MPU] found 0x68 WHO=0x%02x %s-compatible +/-4g\n",id,is6500?"MPU6500":"MPU6050");
     Detector d;
     uint32_t logAt=millis();
     for(;;){
       uint8_t b[6];
       if(!readRegs(0x3b,b,6))break;
       int16_t raw[3];
       for(int i=0;i<3;i++)raw[i]=int16_t(b[2*i]*256+b[2*i+1]);
       uint32_t now=millis();
       Event e=d.sample(now,raw);
       if(e==SHAKE)xQueueReset(events);
       if(e!=NONE && xQueueSend(events,&e,0)!=pdTRUE)Serial.println("[MPU] queue full");
       if(e!=NONE || now-logAt>=500){
         Serial.printf("[MPU] raw=%d,%d,%d dyn=%.3fg peak=%.3fg hits=%u %s\n",raw[0],raw[1],raw[2],d.dynamic,d.peak,d.hits,e==TAP?"TAP":e==SHAKE?"SHAKE":"-");
         logAt=now;d.peak=0;
       }
       vTaskDelay(pdMS_TO_TICKS(SAMPLE_MS));
     }
   }
   Serial.printf("[MPU] 0x68 offline WHO=0x%02x check SDA4 SCL5 AD0/GND, retry in 5s\n",id);
   Wire.end();
   vTaskDelay(pdMS_TO_TICKS(5000));
 }
}
static void start(){
 events=xQueueCreate(12,sizeof(Event));
 if(!events || xTaskCreate(poll,"mpu",4096,nullptr,1,nullptr)!=pdPASS)
   Serial.println("[MPU] task unavailable");
}
}
