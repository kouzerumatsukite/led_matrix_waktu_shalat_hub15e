const char* namaHari[] = {  "Ahad", "Senin", "Selasa", "Rabu", "Kamis", "Jum'at", "Sabtu"};
const char* namaBulan[] = {  "Januari", "Februari", "Maret", "April", "Mei", "Juni", "Juli", "Agustus", "September", "November", "Desember",};


char buf[128];

void drawHari(char x, char y, tm_with_millis t, int editMode=-1){
  dma_display->setFont();
  dma_display->setTextColor(color444(0,8,15));
  dma_display->setCursor(x, y);
  dma_display->print(namaHari[t.tm.tm_wday]);
  dma_display->setCursor(x, y+8);
  
  if((editMode==0) && ((millis()%10000)>=5000)){
    time_t now = rtc.getUnixTime();
    hijri_date hjr = convertToHijri(now);
    
    dma_display->setTextColor(color444(15,15, 0)); sprintf(buf,"%02d" ,hjr.day     ); dma_display->print(buf);
    dma_display->setTextColor(color444(15,15,15)); sprintf(buf,"/"                 ); dma_display->print(buf);
    dma_display->setTextColor(color444(15,15, 0)); sprintf(buf,"%02d" ,hjr.month   ); dma_display->print(buf);
    dma_display->setTextColor(color444(15,15,15)); sprintf(buf,"/"                 ); dma_display->print(buf);
    dma_display->setTextColor(color444( 0,15, 0)); sprintf(buf,"%02dH",hjr.year%100); dma_display->print(buf);
    return;
  }
  int highlight = (millis()%500<250)?color444(15,15,15):color444(4,4,4);
  dma_display->setTextColor(editMode==1?highlight:color444(15,15,0));
  sprintf(buf,"%02d",t.tm.tm_mday); dma_display->print(buf);
  dma_display->setTextColor(color444(15,15,15));
  sprintf(buf,"/"); dma_display->print(buf);
  dma_display->setTextColor(editMode==2?highlight:color444(15,15,0));
  sprintf(buf,"%02d",t.tm.tm_mon+1); dma_display->print(buf);
  dma_display->setTextColor(color444(15,15,15));
  sprintf(buf,"/"); dma_display->print(buf);
  dma_display->setTextColor(editMode==3?highlight:color444(0,15,0));
  sprintf(buf,"%02d",t.tm.tm_year%100); dma_display->print(buf);
}

void drawJam(int8_t x, int8_t y, tm_with_millis t, int editMode = -1){
  //dma_display->drawFastHLine(x-1,y,56,color444(15,15,15));
  //dma_display->drawFastHLine(x-1,y+16,56,color444(15,15,15));

  // instead of drawing solid line, we draw fading in fading out line here:
  /*
  for (int i = 0; i < 56; i++) {
    float shift = (float)i * (1.f / 56.f) + float(t.millis) * .001f + (t.tm.tm_sec%2);
    int grad = (1.f-cos((shift+0.f)*PI)*0.5f)*0.5f*255.f;
    dma_display->drawPixel(x+i-1, y, color888(grad,grad,grad));
    grad = (1.f-cos((shift+1.f)*PI)*0.5f)*0.5f*255.f;
    dma_display->drawPixel(x+i-1, y+16, color888(grad,grad,grad));
  }
  */
  for (int i = 0; i < 56; i++) {
    float shift = (float)i * (2.f / 56.f);
    int grad = (1.f-cos((shift+0.f)*PI)*0.5f)*0.5f*255.f;
    dma_display->drawPixel(x+i-1, y, color888(grad,grad,grad));
    dma_display->drawPixel(x+i-1, y+16, color888(grad,grad,grad));
  }
  
  int highlight = (millis()%500<250)?color444(15,15,15):color444(4,4,4);
  dma_display->setFont(&unscii_8x168pt7b);
  dma_display->setCursor(x-1, y+16);
  //dma_display->fillRect(x-1,y+1,60,15);
  dma_display->setTextColor(editMode==1?highlight:color444(15,8,0));
  sprintf(buf,"%02d",t.tm.tm_hour);
  dma_display->print(buf);
  dma_display->setTextColor((t.millis)%1000<500?color444(0,15,0):color444(0,0,0));
  dma_display->print(":");
  dma_display->setTextColor(editMode==2?highlight:color444(15,8,0));
  sprintf(buf,"%02d",t.tm.tm_min);
  dma_display->print(buf);
  dma_display->setTextColor((t.millis)%1000<500?color444(0,15,0):color444(0,0,0));
  dma_display->print(":");
  dma_display->setTextColor(editMode==3?highlight:color444(15,0,0));
  sprintf(buf,"%02d",t.tm.tm_sec);
  dma_display->print(buf);
}

static int32_t matrixPrayerSeconds(int k,const struct tm&t);
const char* prayTimesNameFull[] = {  "Imsak", "Shubuh", "Syuruq",  "Dhuha",  "Dzuhur", "Ashar", "Maghrib",  "Isya",};
const char* prayTimesNameShort[] = {  "Imsk", "Subh", "Syrq", "Duha",  "Zuhr", "Ashr", "Mgrb", "Isya",};

char praycheck[] = {0,1,2,3,4,5,6,7};
int16_t countlen(char *m){
  int16_t k=0;
  while(m[k])k++;
  return k;
}

static char sedangsalat;
void drawPesan(int8_t x, int8_t y, tm_with_millis t){
  int32_t waktu,jelang=100000,sedang=0,salat=-1;
  waktu = t.tm.tm_sec+t.tm.tm_min*60+t.tm.tm_hour*3600;
  for(int k=0;k<sizeof(praycheck);k++){
    int32_t w = ((matrixPrayerSeconds(praycheck[k],t.tm)-waktu+20*60)%(3600*24)+(3600*24))%(3600*24)-20*60;
    if(w<jelang){ jelang = w; salat = praycheck[k]; }
  }
  for(int k=0;k<8;k++){
    int32_t v = ((matrixPrayerSeconds(k,t.tm)-waktu)%(3600*24)+(3600*24))%(3600*24);
    if(v>sedang){ sedang = v; sedangsalat = k; }
  }
  if(jelang<0){
    dma_display->setFont(&unscii_8x168pt7b);
    dma_display->setTextColor(color444(0,15,15));
    dma_display->setCursor(x+1, y+13);
    dma_display->print("Masuk ");
    dma_display->setCursor(x+1 , y+25);
    dma_display->setTextColor(color444(8,15,12));
    dma_display->print(prayTimesNameFull[salat]);
  }else{
    dma_display->setFont();
    dma_display->setTextColor(color444(0,15,15));
    dma_display->setCursor(x, y);
    dma_display->print("Menjelang");
    dma_display->setCursor(x, y+8);
    dma_display->setTextColor(color444(0,15,0));
    dma_display->print(prayTimesNameFull[salat]);
    dma_display->print("   ");

    dma_display->setCursor(x, y+16);
    dma_display->setTextColor(color444(15,8,0));
    sprintf(buf,"%02d",jelang/3600); dma_display->print(buf);
    dma_display->setTextColor(color444(15,15,0));
    dma_display->print((t.millis)%1000<500?":":" ");
    dma_display->setTextColor(color444(15,8,0));
    sprintf(buf,"%02d",jelang/60%60); dma_display->print(buf);
    dma_display->setTextColor(color444(15,15,0));
    dma_display->print((t.millis)%1000<500?":":" ");
    dma_display->setTextColor(color444(15,0,0));
    sprintf(buf,"%02d",jelang%60);
    dma_display->print(buf);
  }
}

void drawJadwal(int8_t x, int8_t y, tm t){
  dma_display->setFont();
  for(char z=0;z<8;z++){
    int16_t praytime = matrixPrayerSeconds(z,t)/60;
    dma_display->setCursor(x, y+8*z);
    dma_display->setTextColor((sedangsalat!=z)?color444(0,8,0):color444(15,15,15));
    dma_display->print(prayTimesNameShort[z]);
    dma_display->print(" ");
    dma_display->setTextColor((sedangsalat!=z)?color444(8,0,8):color444(0,15,15));
    sprintf(buf,"%02d",praytime/60);
    dma_display->print(buf);
    dma_display->setTextColor((sedangsalat!=z)?color444(0,15,8):color444(0,15,15));
    dma_display->print(":");
    dma_display->setTextColor((sedangsalat!=z)?color444(8,0,8):color444(0,15,15));
    sprintf(buf,"%02d",praytime%60);
    dma_display->print(buf);
  }  
}