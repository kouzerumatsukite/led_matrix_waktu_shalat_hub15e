#ifdef OLED
  #include "Wire.h"
  #include <Adafruit_SSD1306.h>
  Adafruit_SSD1306 *dma_display;
  bool color444(char r, char g, char b){return r||g||b;}
  bool color565(char r, char g, char b){return r||g||b;}
  bool color888(char r, char g, char b){return r||g||b;}
  void display_init(){
    dma_display = new Adafruit_SSD1306(128, 64, &Wire, -1, 100000UL);
    dma_display->begin(SSD1306_SWITCHCAPVCC,0x3C);
  }
  void refresh_display(){
    dma_display->display();
  }
#endif
#ifdef MYHUB
  #include "myspihub75.h"
  MySPIHub75 *dma_display;
  uint32_t color444(char r, char g, char b){return r<<12|g<<7|b<<1;}
  uint32_t color565(char r, char g, char b){return r<<11|g<<5|b;}
  uint32_t color888(char r, char g, char b){return r>>3<<11|g>>2<<5|b>>3;}
  void display_init(){
    dma_display = new MySPIHub75(128,64);
    dma_display->begin();
  }
  void refresh_display(){
    dma_display->display();
  }
#endif
#ifdef MYMATRIX
  #include "mymatrix2.h"
  MyMatrix *dma_display;
  uint32_t color444(char r, char g, char b){return r<<12|g<<7|b<<1;}
  uint32_t color565(char r, char g, char b){return r<<11|g<<5|b;}
  uint32_t color888(char r, char g, char b){return r>>3<<11|g>>2<<5|b>>3;}
  void display_init(){
    dma_display = new MyMatrix(128,64);
    dma_display->begin();
  }
  void refresh_display(){
    dma_display->display();
  }
#endif
  //MySPIHub75 *dma_display = new MySPIHub75(128,64);

#ifdef TVOUT
  #include <ESP_8_BIT_GFX.h>
  class TVoutGFX : public ESP_8_BIT_GFX {
  public:
    TVoutGFX(bool a, int b) : ESP_8_BIT_GFX(a,b) {}
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color){
      ESP_8_BIT_GFX::fillRect(x*2, y*3+16, w*2, h*3, color);
    }
    void writePixel(int16_t x, int16_t y, uint16_t color){
      fillRect(x,y,1,1,color);
    }
  };

  class GFX_TV_OUT : public GFXcanvas16 {
    public:
    TVoutGFX *dma_disvirt;
    GFX_TV_OUT(int width, int height, bool use_buffer) :
      GFXcanvas16(width, height, use_buffer) {}

    void begin(){
      dma_disvirt = new TVoutGFX(false /* = NTSC */, 16 /* = RGB332 color */);
      dma_disvirt->begin();
    }
    void display(){
      for(int y=0;y<64;y++){
        for(int x=0;x<128;x++){
          dma_disvirt->writePixel(x,y,getPixel(x,y));
        }
      }
      dma_disvirt->waitForFrame();
    }

    void setBrightness(int x){};
    void setBrightness8(int x){};
  };

  GFX_TV_OUT* dma_display = nullptr;
  uint32_t color444(char r, char g, char b){return r<<12|g<<7|b<<1;}
  uint32_t color565(char r, char g, char b){return r<<11|g<<5|b;}
  uint32_t color888(char r, char g, char b){return r>>3<<11|g>>2<<5|b>>3;}
  void display_init(int x){
    dma_display = new GFX_TV_OUT(128, 64, true);
    dma_display->begin();
  }
  void refresh_display(){
    dma_display->display();
  }
#endif

#ifdef HUBDMA
  #include <ESP32-VirtualMatrixPanel-I2S-DMA.h>
  #include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
  class GFX_HUB75_DMA : public GFXcanvas16 {
  public:
    MatrixPanel_I2S_DMA *dma_disreal = nullptr;
    VirtualMatrixPanel  *dma_disvirt = nullptr;
    GFX_HUB75_DMA(int width, int height, bool use_buffer) :
      GFXcanvas16(width, height, use_buffer) { }

    void begin(
      int panel_res_x, // Number of pixels wide of each INDIVIDUAL panel module. 
      int panel_res_y, // Number of pixels tall of each INDIVIDUAL panel module.
      int num_rows,    // Number of rows of chained INDIVIDUAL PANELS
      int num_cols,    // Number of INDIVIDUAL PANELS per ROW
      PANEL_CHAIN_TYPE chain_type,
      int rotation
    ){
      HUB75_I2S_CFG::i2s_pins _pins={
      //R1, G1, B1, R2, G2, B2,  A,  B,  C,  D,  E, LA, OE, CL
      //   1,  2,  4,  8, 10, 13, 15, 17, 21, 34, 14, 38, 40, 36 // Esp32-s2
        32, 33, 25, 27, 14, 12,  4, 16, 17,  5,  2, 19, 21, 18 // Esp32
      };
      HUB75_I2S_CFG mxconfig(
        panel_res_x, panel_res_y, num_rows*num_cols, _pins
      );
      mxconfig.double_buff = false; // <------------- Turn on double buffer
      mxconfig.clkphase = false;
      mxconfig.setPixelColorDepthBits(10); // 12 bit color depth
      dma_disreal = new MatrixPanel_I2S_DMA(mxconfig);
      dma_disreal->begin();

      dma_disvirt = new VirtualMatrixPanel(
        (*dma_disreal), num_rows, num_cols, panel_res_x, panel_res_y, chain_type
      ); 

      dma_disreal->flipDMABuffer();
      dma_disreal->setBrightness8(128);
      
      dma_disvirt->setRotation(rotation);
    };

    void display(){
      for(int y=0;y<64;y++){
        for(int x=0;x<128;x++){
          dma_disvirt->drawPixel(x,y,getPixel(x,y));
        }
      }
      dma_disreal->flipDMABuffer();
    }
    
    void setBrightness (int x){dma_disreal->setBrightness (x);};
    void setBrightness8(int x){dma_disreal->setBrightness8(x);};
  };

  GFX_HUB75_DMA *dma_display = nullptr;
  uint32_t color444(char r, char g, char b){return r<<12|g<<7|b<<1;}
  uint32_t color565(char r, char g, char b){return r<<11|g<<5|b;}
  uint32_t color888(char r, char g, char b){return r>>3<<11|g>>2<<5|b>>3;}
  void display_init(int select=0){
    dma_display = new GFX_HUB75_DMA(128, 64, true);
    if(select == 0)
      dma_display->begin( 128, 64, 1, 1, CHAIN_BOTTOM_RIGHT_UP, 0 );
    if(select == 1)
      dma_display->begin( 64, 32, 4, 1, CHAIN_BOTTOM_RIGHT_UP, 1 );
    if(select == 2)
      dma_display->begin( 128, 64, 1, 1, CHAIN_BOTTOM_RIGHT_UP, 2 );
    if(select == 3)
      dma_display->begin( 64, 32, 4, 1, CHAIN_BOTTOM_RIGHT_UP, 3 );
  }
  void refresh_display(){
    dma_display->display();
  }
#endif