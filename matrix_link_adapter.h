#pragma once
#include "matrix_link_ui.h"
#include <WebServer.h>
static ml::State matrixSchedule={};
static uint32_t matrixScheduleAt=0;
static bool matrixScheduleValid=false;
static uint8_t matrixButton=0;

static uint8_t matrixClockQuality(){return rtc.peerClockQuality();}
static void matrixState(ml::State&s){
  time_t t=rtc.getUnixTime();
  ml::wallState(s,t,rtc.getPeerClockMillis(),matrixClockQuality(),brightness);
}
static void matrixOnState(const ml::State&s,uint8_t role){
  if(s.hasSchedule&&role==ml::JWS){matrixSchedule=s;matrixScheduleAt=millis();matrixScheduleValid=true;}
  // Never interrupt a local date/time editing operation.
  if(editMode==0&&ml::needsClock(s,rtc.getUnixTime(),matrixClockQuality(),role))
    rtc.setPeerWallTime(ml::wallTime(s),s.ms);
}
static void matrixControl(uint8_t a,uint8_t v){
  if(a==ml::BRIGHTNESS){
    // Remote brightness is a RAM preview; only physical buttons persist changes.
    brightness=max(1,int(v));last_brightness=brightness;
    dma_display->setBrightness(brightness);
  }else if(a==ml::BUTTON){matrixButton=v;}
}
static void matrixSnapshot(uint8_t*p){
  const uint16_t*buf=dma_display->getBuffer();
  for(size_t i=0;i<128*64;i++)ml::put16(p+2*i,buf[i]);
}
static void matrixPresent(const uint8_t*p){
  if(int32_t(millis()-lastqoimillis)<=0&&lastqoimillis!=0)return;
  uint16_t*buf=dma_display->getBuffer();
  for(size_t i=0;i<128*64;i++)buf[i]=ml::u16(p+2*i);
  refresh_display();
}
static ml::Link matrixLink(ml::HUB,128,64,ml::RGB565,{matrixState,matrixOnState,matrixControl,matrixSnapshot,matrixPresent});
static ml::Ui matrixUi;
static WebServer matrixServer(8080);
static bool matrixAuth(){
  if(!ml::hasKey()){matrixServer.send(503,"text/plain","Configure Matrix Link key in matrix_link_config.h");return false;}
  if(!matrixServer.authenticate("matrix",MATRIX_LINK_KEY)){matrixServer.requestAuthentication();return false;}
  return true;
}
static void matrixRoutes(){
  const char* headers[]={"X-Matrix-Link"};matrixServer.collectHeaders(headers,1);
  matrixServer.on("/matrix-link",HTTP_GET,[]{if(!ml::hasKey()||matrixAuth())matrixServer.send_P(200,"text/html",ml::UI_HTML);});
  matrixServer.on("/matrix-link/status",HTTP_GET,[]{if(!ml::hasKey()||matrixAuth())matrixServer.send(200,"text/plain",ml::status(matrixLink));});
  matrixServer.on("/matrix-link/control",HTTP_POST,[]{
    if(!matrixAuth())return;
    if(matrixServer.header("X-Matrix-Link")!="1"){matrixServer.send(403);return;}
    uint8_t t,a,v;
    if(!ml::Ui::parseByte(matrixServer.arg("t"),t)||!ml::Ui::parseByte(matrixServer.arg("a"),a)||!ml::Ui::parseByte(matrixServer.arg("v"),v)){
      matrixServer.send(400,"text/plain","Bad command");return;}
    if(t==ml::Ui::TARGET_REMOTE&&(!matrixLink.connected()||matrixLink.commandStatus()==1)){matrixServer.send(409,"text/plain","Peer offline or command pending");return;}
    if(!matrixUi.queue(t,a,v)){matrixServer.send(409,"text/plain","Busy or invalid command");return;}
    matrixServer.send(202,"text/plain","Queued");
  });
  matrixServer.begin();
}
static int32_t matrixPrayerSeconds(int k,const struct tm&t){
  if(k>=0&&k<8&&matrixScheduleValid&&matrixLink.connected()&&!ml::expires(millis(),matrixScheduleAt,7500)&&
    matrixSchedule.y==t.tm_year+1900&&matrixSchedule.m==t.tm_mon+1&&matrixSchedule.d==t.tm_mday)
    return matrixSchedule.prayers[k];
  return int32_t(prayTimeParse(k,t.tm_mday,t.tm_mon))*60;
}
