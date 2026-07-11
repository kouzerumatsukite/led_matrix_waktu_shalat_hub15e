void connectToWiFi() {
  WiFi.begin(ssid, password);
  Serial.println("Connecting WiFi");
  int dotcount=0;
  while (WiFi.status() != WL_CONNECTED) {
    dma_display->fillScreen(color444(0,0,0));
    dma_display->setCursor(7, 8);
    dma_display->print("Connecting WiFi");
    for(int i=0; i<dotcount; i++)
      dma_display->print(".");
    refresh_display();
    delay(250);
    Serial.print(".");
    if(++dotcount>3)dotcount=1;
  }
  dma_display->fillScreen(color444(0,0,0));
  dma_display->setCursor(7, 8);
  dma_display->print("Connected!");
  Serial.println("Connected to WiFi!");
  refresh_display();
  delay(250);
  dma_display->fillScreen(color444(0,0,0));
}

void setupNTP() {
  connectToWiFi();

  // GMT offset in seconds, e.g. GMT+7 = 7*3600
  long gmtOffset_sec = 8 * 3600;
  int daylightOffset_sec = 0;
  configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org");

  dma_display->fillScreen(color444(0,0,0));
  dma_display->setCursor(7, 8);
  Serial.println("Syncing Time...");
  int dotcount=0;
  bool timesynced = false;

  while (!timesynced) {
    dma_display->fillScreen(color444(0,0,0));
    dma_display->setCursor(7, 8);
    dma_display->print("Syncing Time");
    for(int i=0; i<dotcount; i++)
      dma_display->print(".");
    refresh_display();

    delay(250);
    Serial.print(".");
        time_t now = time(nullptr);

    if(++dotcount>3)dotcount=1;

    if (now > 1700000000) { // Roughly any date past 2023
      struct tm timeinfo;
      localtime_r(&now, &timeinfo);
      
      dma_display->fillScreen(color444(0,0,0));
      dma_display->setCursor(7, 8);
      char timestamp[32] = {0};
      sprintf(timestamp, "%s%02d:%02d:%02d\n ", timestamp, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      sprintf(timestamp, "%s%02d/%02d/%02d\n ", timestamp, timeinfo.tm_mday, timeinfo.tm_mon, timeinfo.tm_year);
      dma_display->printf("Time Synced!\n %s", timestamp);
      refresh_display();
      Serial.printf("Time synced: %s\n ", timestamp);
      timesynced = true;
      delay(250);
    }
  }
  
  // Fallback return in case the loop is skipped
}