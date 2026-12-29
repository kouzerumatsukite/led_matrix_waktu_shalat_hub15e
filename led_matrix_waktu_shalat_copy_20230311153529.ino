#include <Arduino.h>
#include "matrix_device_defaults.h"
#include <ESPmDNS.h>
//#include <NetworkUdp.h>
#include <ArduinoOTA.h>

//#define OLED
//#define MYHUB
//#define MYMATRIX
//#define TVOUT
#define HUBDMA


#include "timekeeper.h"
#include "hijri.h"
#include <WiFi.h>
#include "matrix_link.h"
#include <Adafruit_GFX.h>
#include "unscii_8x168pt7b.h"
#include "buttons.h"
#include "praytimes.h"
#include "display.h" 
#include "calendar.h"
#include "timemath.h"
#include "memorystats.h"
uint64_t lastMillis2 = 0;

// ESP32
Timekeeper rtc(23, 22);
Buttons buttons(36, 39, 34, 35);

// ESP32-S2
//Timekeeper rtc(33, 35);
//Buttons buttons(7, 11, 9, 12);

//#include "draw_ntp.h"
#include "draw_particles.h"
#include "draw_pray.h"


void init_server_stuffs(){
  char buff[32];
  // print MAC as hex (cast to unsigned long long for printf)
  sprintf(buff, "Kouzeru-%llX", (unsigned long long)ESP.getEfuseMac());

  // If you want both AP and STA:
  WiFi.mode(matrixDeviceHasAP()?WIFI_AP_STA:WIFI_STA);
  // Keep the two SoftAP subnets distinct when the ESP32 uses the JWS AP as fallback.
  if (matrixDeviceHasAP() && sizeof(MATRIX_LINK_DIRECT_SSID)>1) WiFi.softAPConfig(IPAddress(192,168,5,1),IPAddress(192,168,5,1),IPAddress(255,255,255,0));

  // start SoftAP (uncommented) — choose a soft AP password or NULL for open
  if(matrixDeviceHasAP()) WiFi.softAP(buff,MATRIX_DEVICE_AP_PASSWORD);
  Serial.print("Started SoftAP with SSID: ");
  Serial.println(buff);

  WiFi.persistent(false);
  // start STA connection
  matrixDeviceConnectSta();
  Serial.print("Connecting to STA ");
  Serial.println("configured network");
  /*
  // wait for connection (with timeout)
  unsigned long start = millis();
  const unsigned long timeout = 15000; // 15s timeout
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeout) {
    delay(200);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("STA connected, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("STA not connected (timeout). Check credentials / AP mode.");
  }
  */
  // Never start unauthenticated OTA.
  if(!matrixDeviceHasOTA())return;
  // OTA setup
  ArduinoOTA
    .onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH) {
        type = "sketch";
      } else {  // U_SPIFFS
        type = "filesystem";
      }

      // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
      Serial.println("Start updating " + type);
    })
    .onEnd([]() {
      Serial.println("\nEnd");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    })
    .onError([](ota_error_t error) {
      Serial.print(F("Error["));
      Serial.print(error);
      Serial.println("]: ");
      if (error == OTA_AUTH_ERROR) {
        Serial.println(F("Auth Failed"));
      } else if (error == OTA_BEGIN_ERROR) {
        Serial.println(F("Begin Failed"));
      } else if (error == OTA_CONNECT_ERROR) {
        Serial.println(F("Connect Failed"));
      } else if (error == OTA_RECEIVE_ERROR) {
        Serial.println(F("Receive Failed"));
      } else if (error == OTA_END_ERROR) {
        Serial.println(F("End Failed"));
      }
    });

  ArduinoOTA.setPort(80);
  ArduinoOTA.setHostname("kouzeru");
  ArduinoOTA.setPassword(MATRIX_DEVICE_OTA_PASSWORD);

  ArduinoOTA.begin();
}


int demo = 0;

void refresh(){
  dma_display->display();
}
#include "screencapture.h"
void pixel(int x, int y, int r, int g, int b){
  dma_display->dma_disvirt->drawPixelRGB888(x,y,r,g,b);
  //dma_display->drawPixel(x,y,color888(r,g,b));
}
QOIcapture *qoicapture;
time_t lastqoimillis = 0;
int last_display_mode=0;
int last_enable_debug=0;
int last_brightness = 128;
int last_brightness_millis = 0;
int brightness = 128;

#include <Preferences.h>
Preferences prefs;

int editMode = 0;
int dateDelta = 0;
#include "matrix_link_adapter.h"

void demo_A(){
  draw_particles(millis());
  refresh_display();
  delay(100);
  dma_display->fillScreen(color444(0,0,0));
  
  dma_display->setCursor(0, 4);
  dma_display->setTextColor(color444(15,0,0));
  dma_display->println("  Init");
  dma_display->println("  WiFi");
  dma_display->println("  ....");
  dma_display->setTextColor(color444(0,15,0));
  dma_display->println();
  dma_display->println("  plis");
  dma_display->println("  wait");
  dma_display->println("  ....");
}

void setup() {
  Serial.setRxBufferSize(16384);
  Serial.begin(921600);
  Serial.printf("Inital free heap   : %d bytes",ESP.getFreeHeap());
  buttons.begin();
  buttons.refresh();

  prefs.begin("my-app", false);  // Namespace, RW mode
  last_display_mode = prefs.getChar("display-mode", 0);
  last_enable_debug = prefs.getChar("enable-debug", 0);
  last_brightness   = prefs.getChar("brightness", 128);
  last_enable_debug = true;
  if(buttons.holded(0)){ last_display_mode = 0; }
  if(buttons.holded(1)){ last_display_mode = 1; }
  if(buttons.holded(2)){ last_display_mode = 2; }
  if(buttons.holded(3)){ last_display_mode = 3; }
  prefs.putChar("display-mode", last_display_mode);
  prefs.putChar("enable-debug", last_enable_debug);
  prefs.putChar("brightness"  , last_brightness  );
  prefs.end();

  brightness = last_brightness;
  display_init(last_display_mode);
  dma_display->setBrightness(brightness);

  Serial.printf("After display init : %d bytes",ESP.getFreeHeap());

  WiFi.persistent(false);
  rtc.begin();

  int last_millis = millis();
  while (millis()-last_millis < 2000) { demo_A(); }
  init_server_stuffs();
  Serial.print("AP SSID: ");
  Serial.println(WiFi.SSID(WIFI_AP));
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());
  Serial.println();
  Serial.print("STA SSID: ");
  Serial.println(WiFi.SSID(WIFI_STA));

  dma_display->fillScreen(color444(0,0,0));
  init_particles();
  heapWidgetInit(*dma_display);

  qoicapture = new QOIcapture(dma_display->getBuffer(), pixel, refresh);
  matrixRoutes();
  matrixLink.begin();
}

time_t now;
struct tm_with_millis timeinfo;

void demo_0(int editMode=0, int dateDelta=0){
  draw_particles(millis());
  refresh_display();
  delay(20);
  dma_display->fillScreen(color444(0,0,0));

  now = rtc.getUnixTime()+dateDelta;
  timeinfo.millis = rtc.getPeerClockMillis();
  timeinfo.tm = *localtime(&now);
  int off = timeinfo.tm.tm_hour/3;
  drawHari  ( 1+off,2,timeinfo,editMode-0);
  drawJam   ( 1+off,19,timeinfo,editMode-3);
  drawPesan ( 1+off,38,timeinfo);
  drawJadwal(61+off,0,timeinfo.tm);
}

void demo_1(){
  draw_particles(millis());
  refresh_display();
  delay(20);
  dma_display->fillScreen(color444(0,0,0));

  now = rtc.getUnixTimeFromCPU();
  timeinfo.tm = *localtime(&now);
  timeinfo.millis = rtc.getMillisFromCPU();
  drawHari(4,2,timeinfo);
  drawJam(4+64,2,timeinfo);

  now = rtc.getUnixTimeFromInternalRTC();
  timeinfo.millis = rtc.getMillisFromInternalRTC();
  timeinfo.tm = *localtime(&now);
  drawHari(4,2+20,timeinfo);
  drawJam(4+64,2+20,timeinfo);

  now = rtc.getUnixTimeFromExternalRTC();
  timeinfo.millis = rtc.getMillisFromExternalRTC();
  timeinfo.tm = *localtime(&now);
  drawHari(4,2+40,timeinfo);
  drawJam(4+64,2+40,timeinfo);
}

void demo_2(){
  draw_particles(millis());
  refresh_display();
  delay(20);
  dma_display->fillScreen(color444(0,0,0));
  now = rtc.getUnixTime();
  timeinfo.millis = rtc.getMillisFromCPU();
  timeinfo.tm = *localtime(&now);
  drawCalendar(4,1,timeinfo.tm.tm_mday, timeinfo.tm.tm_wday, timeinfo.tm.tm_year+1900, timeinfo.tm.tm_mon+1);
}

void demo_3(){
  draw_particles(millis());
  refresh_display();
  delay(20);
  dma_display->fillScreen(color444(0,0,0));
  heapWidgetLoop();
}

int lastDemo = 0;
int lastDemoMillis = 0;
void loop() {
  rtc.sync();
  matrixServer.handleClient();
  matrixLink.poll();
  matrixUi.apply(matrixLink,matrixControl);
  
  if (Serial.available() > 0) {
    // Bounded buffer size perfectly tailored to your class safety limits
    //uint8_t myBuffer[32]; 

    while (Serial.available() > 0) {
      unsigned char myByte = Serial.read();
      if (qoicapture->refresh(&myByte, 1)) {
          lastqoimillis = millis() + 5000;
      }
      // Read only what's available, maxing out at 128 bytes per batch
      //size_t bytesToRead = std::min((int)Serial.available(), (int)sizeof(myBuffer));
      //size_t bytesRead = Serial.readBytes(myBuffer, bytesToRead);

      //if (bytesRead > 0) {
      //  if (qoicapture->refresh(myBuffer, bytesRead)) {
      //    lastqoimillis = millis() + 5000;
      //  }
      //}
    }
  }

  if(millis() > lastqoimillis && !matrixLink.mirrored()){
    switch(demo){
      case -2:

        break;
      case -1:
        demo = 1;
        break;
      case 0:
        demo_0(editMode,dateDelta);
        break;
      case 1:
        if(!last_enable_debug){
          if(lastDemo != demo){
            lastDemoMillis = millis();
          }else{
            if(millis()-lastDemoMillis>10000){
              demo = 0;
            }
          }
        }
        demo_2();
        break;
      case 2:
        if(!last_enable_debug){
          demo = 0;
          break;
        }
        demo_1();
        break;
      case 3:
        demo_3();
        break;
      default:
        demo = 0;
        break;
    }
  }
  lastDemo = demo;

  buttons.refresh();
  uint8_t remoteButton=matrixButton;matrixButton=0;
  if( editMode == 0 ){
    if(buttons.released(0)||remoteButton==1){
      demo += 1;
    }
    if(buttons.released(1)||remoteButton==2){
      brightness -= 16;
      if(brightness<1) brightness=1;
      dma_display->setBrightness(brightness);
      last_brightness_millis = millis();
    }
    if(buttons.released(2)){
      if(demo==0) editMode += 1;
    }
    if(buttons.released(3)||remoteButton==3){
      brightness += 16;
      if(brightness>255) brightness=255;
      dma_display->setBrightness(brightness);
      last_brightness_millis = millis();
    }
  }else{
    if(buttons.released(0)){
      editMode -= 1;
    } else
    if(buttons.released(2)){
      editMode += 1;
    }
    time_t now = rtc.getUnixTime();
    switch(editMode){
      case 0:
        dateDelta = 0;
        break;
      case 1:
        dateDelta = TimeMath::add_days(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 2:
        dateDelta = TimeMath::add_months(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 3:
        dateDelta = TimeMath::add_years(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 4:
        dateDelta = TimeMath::add_hours(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 5:
        dateDelta = TimeMath::add_minutes(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 6:
        dateDelta = TimeMath::add_seconds(now+dateDelta, buttons.pressed(1)-buttons.pressed(3)) - now;
        break;
      case 7:
        rtc.setUnixTime(now+dateDelta);
        dateDelta = 0;
        editMode = 0;
        break;
    }
  }

  if (brightness != last_brightness){
    if (millis() - last_brightness_millis > 10000){
      last_brightness = brightness;
      last_brightness_millis = millis();
      prefs.begin("my-app", false);  // Namespace, RW mode
      prefs.putChar("brightness"  , last_brightness  );
      prefs.end();
    }
  }

  if(matrixDeviceHasOTA())ArduinoOTA.handle();
  matrixLink.afterDraw();
}
