// Example: display free heap with a text readout + tiny history graph
// Works with Adafruit_GFX-style displays (setCursor, print, fillRect, drawRect, setTextSize, setTextColor).
// If you use Arduino_GFX / LGFX, the same calls usually exist — change the param type if you want.

#include <Arduino.h>

// Use your actual display object here. 
// In your project you may have `dma_display`; below I use a generic pointer `gfx` to show usage.
GFXcanvas16 *gfx = nullptr; // set this to &your_display_instance in setup()

// Parameters for the small widget
const int WIDGET_X = 4;
const int WIDGET_Y = 0;
const int WIDGET_W = 120;
const int WIDGET_H = 40;
const int GRAPH_H  = 24;
const int HISTORY_LEN = 120; // seconds of history

static size_t heapHistory[HISTORY_LEN];
static int histIndex = 0;
static size_t minHeapSeen = SIZE_MAX;
static size_t maxHeapSeen = 0;
static unsigned long lastUpdateMs = 0;

void heapWidgetInit(GFXcanvas16 &display) {
  gfx = &display;
  // init history
  for (int i = 0; i < HISTORY_LEN; ++i) heapHistory[i] = 0;
  minHeapSeen = SIZE_MAX;
  maxHeapSeen = 0;
  lastUpdateMs = 0;
}

// Call this each loop; it will actually refresh once per second
void heapWidgetLoop() {
  // read heap (ESP32/ESP8266)
  size_t freeHeap = ESP.getFreeHeap();
  // update min/max/history
  if (freeHeap < minHeapSeen) minHeapSeen = freeHeap;
  if (freeHeap > maxHeapSeen) maxHeapSeen = freeHeap;
  heapHistory[histIndex] = freeHeap;
  histIndex = (histIndex + 1) % HISTORY_LEN;

  if (!gfx) return;
  unsigned long now = millis();
  lastUpdateMs = now;

  dma_display->setFont();
  // draw background box
  gfx->fillRect(WIDGET_X - 1, WIDGET_Y - 1, WIDGET_W + 2, WIDGET_H + 2, 0); // clear (black)
  gfx->setTextSize(1);
  //gfx->setTextColor(1); // small displays often use 1 for white; adapt to your color funcs
  // if you use color functions like color444/color888, replace appropriately:
  gfx->setTextColor(color444(15,15,15));

  // Print numeric stats
  gfx->setCursor(WIDGET_X + 2, WIDGET_Y + 2);
  gfx->print("Free:");
  gfx->setCursor(WIDGET_X + 40, WIDGET_Y + 2);
  gfx->print(freeHeap);
  gfx->print(" B");

  gfx->setCursor(WIDGET_X + 2, WIDGET_Y + 12);
  gfx->print("Min :");
  gfx->setCursor(WIDGET_X + 40, WIDGET_Y + 12);
  gfx->print(minHeapSeen);
  gfx->print(" B");

  gfx->setCursor(WIDGET_X + 2, WIDGET_Y + 22);
  gfx->print("Max :");
  gfx->setCursor(WIDGET_X + 40, WIDGET_Y + 22);
  gfx->print(maxHeapSeen);
  gfx->print(" B");

  // Draw history graph at the right part of the widget
  int graphX = 4;
  int graphY = 32;
  int graphW = HISTORY_LEN;
  int graphH = GRAPH_H;

  // border
  gfx->drawRect(graphX - 1, graphY - 1, graphW + 2, graphH + 2, color444(15,15,15));

  // find scale: map heapHistory to graphH using maxHeapSeen (fallback to current freeHeap)
  size_t scaleMax = maxHeapSeen ? maxHeapSeen : freeHeap;
  if (scaleMax == 0) scaleMax = 1;

  // draw columns
  for (int i = 0; i < HISTORY_LEN; ++i) {
    int idx = (histIndex + i) % HISTORY_LEN; // oldest->newest
    size_t v = heapHistory[idx];
    int h = (int)((uint64_t)v * graphH / scaleMax);
    // clear column area first
    gfx->fillRect(graphX + i, graphY, 1, graphH, 0);
    // draw filled column (from bottom)
    if (h > 0) {
      float x = (float)h/graphH/2.f;
      int r = 255*min(max(cosf((x+3.f/3.f)*2.f*PI),0.f),1.f);
      int g = 255*min(max(cosf((x+2.f/3.f)*2.f*PI),0.f),1.f);
      int b = 255*min(max(cosf((x+1.f/3.f)*2.f*PI),0.f),1.f);
      gfx->fillRect(graphX + i, graphY + graphH - h, 1, h, color888(r,g,b));
    }
  }
}
