#include <SPI.h>
#include "MotionInput.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <math.h>

// Confirmed wiring: SCL12 SDA11 RST8 DC9 CS10; VCC/BL=3V3, GND=GND.
struct Bounds;
struct Wander;
constexpr int W = 240, H = 240;
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
Adafruit_ST7789 screen(&SPI, 10, 9, 8);
GFXcanvas16 canvas(W, H);

uint32_t lastFrame = 0, lastLog = 0, frames = 0;
struct Wander { float x, y, vx, vy, tx, ty; uint32_t next; int direction; };
Wander swimmers[3] = {};
uint32_t avoidedMoves = 0, edgePasses = 0;
float crabX = 178, crabY = 220;
int crabDirection = -1;
float crabSpeed = 20;
uint32_t nextCrabChoice = 0;
bool canMove(int i, float x, float y);
#include "PhoneControl.h"
struct Bounds { float left, right, top, bottom; };
Bounds swimBounds(int i, float x, float y) {
  return i < 2 ? Bounds{x, x + (i == 0 ? 84 : 42), y - (i == 0 ? 21 : 16), y + (i == 0 ? 36 : 23)}
               : Bounds{x - 18, x + 18, y - 17, y + 17};
}
bool swimOverlap(int i, float x, float y, int j, float ox, float oy) {
  Bounds a = swimBounds(i, x, y), b = swimBounds(j, ox, oy);
  if (a.right < 0 || a.left >= W || b.right < 0 || b.left >= W) return false;
  constexpr float gap = 6;
  return a.left < b.right + gap && a.right + gap > b.left &&
         a.top < b.bottom + gap && a.bottom + gap > b.top;
}
bool bodiesOverlap(Bounds a, Bounds b, float gap = 6) {
  if (a.right < 0 || a.left >= W || b.right < 0 || b.left >= W) return false;
  return a.left < b.right + gap && a.right + gap > b.left &&
         a.top < b.bottom + gap && a.bottom + gap > b.top;
}
Bounds crabBounds(float x) { return {x - 1, x + 37, crabY, crabY+15}; }
bool canMove(int i,float x,float y){
 for(int j=0;j<3;j++)if(j!=i&&fishVisible(j)&&swimOverlap(i,x,y,j,swimmers[j].x,swimmers[j].y))return false;
 return !fishVisible(3)||!bodiesOverlap(swimBounds(i,x,y),crabBounds(crabX));
}
#include "Bay.h"
void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("REEF_LINK_STABLE_V30 boot: CORAL_BAY_2 speed=1.95 scale=0.70 black bubbles=8 coral sand mirror=0");
  SPI.begin(12, -1, 11, 10);
  screen.init(W, H, SPI_MODE0);
  screen.setSPISpeed(10000000);
  screen.setRotation(0);
  screen.fillScreen(ST77XX_BLACK);
  if (!canvas.getBuffer()) {
    Serial.println("REEF_LINK_STABLE_V30 framebuffer allocation failed");
    screen.setTextColor(ST77XX_WHITE);
    screen.setCursor(10, 30);
    screen.print("Framebuffer error");
    while (true) delay(1000);
  }
  canvas.setTextWrap(false);
  for(int i=0;i<3;i++){
   swimmers[i].x=bay::b[i].x-bay::offset[i];swimmers[i].y=bay::b[i].y;
   swimmers[i].direction=bay::b[i].d;
  }
  crabX=109;crabY=214;crabDirection=1;
  phoneSetup();lastFrame=millis();
  reef::start();
}
void loop(){
 phoneTick(millis());
 uint32_t now=millis();
 if(now-lastFrame<40){delay(1);return;}
 float dt=fminf(.16f,(now-lastFrame)*.001f);lastFrame=now;
 reef::Event e=reef::NONE;
 if(reef::events)xQueueReceive(reef::events,&e,0);
 if(manualShake||e==reef::SHAKE)bay::shake();
 else if(manualFeed||e==reef::TAP)bay::feed();
 manualFeed=manualShake=false;
 bay::advance(dt);bay::draw();
 screen.drawRGBBitmap(0,0,canvas.getBuffer(),240,240);frames++;
 if(now-lastLog>5000){
  lastLog=now;
  Serial.printf("CORAL_BAY alive frames=%lu uptime=%lu heap=%lu ray=%.2f flip=%.2f x=%.1f y=%.1f\n",(unsigned long)frames,(unsigned long)now,(unsigned long)ESP.getFreeHeap(),bay::clockRay,bay::flip,bay::b[3].x,bay::b[3].y);
 }
}
