#include <Adafruit_GFX.h>

class MySPIHub75 : public GFXcanvas16 {

public:
  MySPIHub75(uint16_t w, uint16_t h);
  void updateImage();
  void begin();
  void display();
  void setBrightness(uint8_t v);
  void setBrightness8(uint8_t v);
};


#include <SPI.h>

#ifdef ESP8266
  #define OEN D0
  #define LAT D8
  #define RSA D6
  #define RSB D1
  #define RSC D2
  #define RSD D3
#elif ESP32
  #define OEN 19
  #define LAT 5
  #define RSA 15
  #define RSB 4
  #define RSC 16
  #define RSD 17

  static hw_timer_t *timer = NULL;
#endif

#include "canvas.h"

volatile uint32_t flushesPerFrame = 0;
volatile uint32_t delayval = 0x2800;
volatile uint32_t l = 0;

void IRAM_ATTR interruptDisplayRow(){
  displayMatrixFlush(l++);
#ifdef ESP8266
  //timer0_write(ESP.getCycleCount()+delayval);
  timer1_write(delayval);
#endif
#ifdef ESP32
  timerAlarmWrite(timer, delayval/2, true);
#endif
  flushesPerFrame++;
}

int16_t last_tt;
uint32_t lastMillis;
void Task1code(void *param){
  while(true){
    if (Serial.available() > 0) {
      Serial.setTimeout(100);
      String teststr = Serial.readString();
      teststr.trim();
      const char* teststrchar = teststr.c_str();
      int32_t number = (int32_t)strtol(teststrchar, NULL, 16);
      if(teststr == ""){
      }else{
        if(number<0x1200){
          if(number<0x1000){
            if(number<0xF00){
              r_displayFrames = number;
            }else{
              r_displayMode = number&0xFF;
            }
          }else{
            if(number<0x1100)
              r_displayLit = number&0xFF;
            else
              r_displayVal = number&0xFF;
          }
        }else{
          delayval = number;
        }
      }
      Serial.print("received: ");
      Serial.println(delayval,HEX);
    }
    if(last_tt != r_frames){
      last_tt = r_frames;
      if((r_displayMode&0x80)){
        //
      }
    }

    if(millis()-lastMillis>=1000){
      lastMillis += 1000;
      Serial.println(flushesPerFrame);
      flushesPerFrame=0;
    }
    delay(1);
  }
}


MySPIHub75::MySPIHub75(uint16_t w, uint16_t h)
    : GFXcanvas16(w, h) {}
    
void MySPIHub75::begin(){
  Serial.println("Started");

  SPI.begin();
  SPI.beginTransaction(SPISettings(20000000, LSBFIRST, SPI_MODE0));

  pinMode(OEN, OUTPUT);
  pinMode(LAT, OUTPUT);
  pinMode(RSA, OUTPUT);
  pinMode(RSB, OUTPUT);
  pinMode(RSC, OUTPUT);
  pinMode(RSD, OUTPUT);

  canvasClear(bufferR);
  canvasClear(bufferG);
  canvasClear(bufferB);
  Serial.println("Canvas cleared");

#ifdef ESP8266
  timer1_isr_init();
  timer1_enable(TIM_DIV1,TIM_EDGE,TIM_LOOP);
  timer1_attachInterrupt(interruptDisplayRow);
  //timer0_write(ESP.getCycleCount()+delayval); // 40fps, 640fps
  timer1_write(delayval); // 40fps, 640fps
#elif ESP32
  ledcSetup(0, 40000000/(1<<8), 8);
  ledcAttachPin(OEN, 0);
  xTaskCreatePinnedToCore(\
    Task1code, /* Function to implement the task */\
    "Task1", /* Name of the task */\
    2000,  /* Stack size in words */\
    NULL,  /* Task input parameter */\
    4,  /* Priority of the task */\
    NULL,  /* Task handle. */\
    0); /* Core where the task should run */

  timer = timerBegin(0, 2, true);
  timerAttachInterrupt(timer, &interruptDisplayRow, true);
  timerAlarmWrite(timer, delayval/2, true);
  timerAlarmEnable(timer);
#endif
  Serial.println("Canvas tasked");

  r_displayMode = 0x03;
  r_displayLit = 255;
  r_displayVal = 255;
  lastMillis = millis();
}

void MySPIHub75::updateImage(){
  for(int l=0;l<32;l++)
    for(int k=0;k<128;k++){
      uint16_t c = this->getPixel(k,l);
      char r = (c>>11)<<3&255;
      char g = (c>>5) <<2&255;
      char b =  c     <<3&255;
      canvasDrawSetPixel(bufferR,k,l,r);
      canvasDrawSetPixel(bufferG,k,l,g);
      canvasDrawSetPixel(bufferB,k,l,b);
    }
}

void MySPIHub75::display(){
    this->updateImage();
    displayBufferToMatrix(bufferR,matrixR,0);
    displayBufferToMatrix(bufferG,matrixG,0);
    displayBufferToMatrix(bufferB,matrixB,0);
}

void MySPIHub75::setBrightness(uint8_t v){
  r_displayVal = 255;
}

void MySPIHub75::setBrightness8(uint8_t v){
  r_displayLit = 255;
}