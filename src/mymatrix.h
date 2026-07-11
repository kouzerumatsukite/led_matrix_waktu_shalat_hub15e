#include <Adafruit_GFX.h>
#include <driver/ledc.h>
//#include "parallelpin.h"
#include "parallelpin2.h"
#include "myoctalspi.h"
#include "myledc.h"
#pragma GCC optimize ("O3")

#define MATRIX_WIDTH (128)
#define MATRIX_HEIGHT (64)
#define MATRIX_CHAINS (4)

#define O0_PIN  0
#define R1_PIN  1
#define G1_PIN  2
#define B1_PIN  4
#define DI_PIN  6
#define R2_PIN  8
#define G2_PIN 10
#define B2_PIN 13
#define _A_PIN 15
#define _B_PIN 17
#define _C_PIN 21
#define _D_PIN 34
#define _E_PIN 39
#define LA_PIN 38
#define OE_PIN 40
#define CL_PIN 36

ParallelPin2   ppin1(  _A_PIN, _B_PIN, _C_PIN, _D_PIN, _E_PIN );
ParallelPin2   ppin (  R2_PIN, G2_PIN, B2_PIN, LA_PIN, R1_PIN, G1_PIN, B1_PIN, CL_PIN );
int displayPins[] = {  R2_PIN, G2_PIN, B2_PIN, DI_PIN, R1_PIN, G1_PIN, B1_PIN, O0_PIN };
MyOctalSPI myOctalSPI( displayPins, CL_PIN, -1 );

//char rowmap[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
//char rowmap[] = { 0, 15, 1, 14, 2, 13, 3, 12, 4, 11, 5, 10, 6, 9, 7, 8 };
//char rowmap[] = { 0, 15, 7, 8, 1, 14, 6, 9, 2, 13, 5, 10, 3, 12, 4, 11 };
char rowmap[] = { 0, 15, 7, 8, 3, 12, 4, 11, 1, 14, 6, 9, 2, 13, 5, 10 };

static const uint8_t DRAM_ATTR lumConvTab[]={ 
    0, 1, 2, 3, 4, 5, 7, 9, 12, 14, 18, 22, 27, 31, 37, 43,
    51, 58, 66, 75, 86, 96, 107, 120, 134, 148, 163, 179, 198, 216, 235, 255
};

class MyMatrix : public GFXcanvas16 {
  private:
    uint8_t *bufferled = nullptr;
    //uint8_t bigbuff[]
    int current_row   = 0;
    int current_plane = 0;
    int max_bitdepth  = 8;

    bool refreshed = false;
    bool bufferflip = false;
    
  public:
    MyMatrix(uint16_t, uint16_t);
    void setup();
    void start();
    void begin();
    void display(bool);
    void sendLine();
};

MyMatrix* mymatrix = nullptr;
hw_timer_t *mymatrixtimer = NULL;

void IRAM_ATTR onTimer() {
  mymatrix->sendLine();
}

MyMatrix::MyMatrix(uint16_t w, uint16_t h ) : GFXcanvas16(w, h){

}

void MyMatrix::setup(){
  // INITIALIZE PINS
  pinMode( _A_PIN, OUTPUT );
  pinMode( _B_PIN, OUTPUT );
  pinMode( _C_PIN, OUTPUT );
  pinMode( _D_PIN, OUTPUT );
  pinMode( _E_PIN, OUTPUT );
  pinMode( OE_PIN, OUTPUT );
  digitalWrite( OE_PIN, HIGH);

  ledc_init();
  //ledcSetup(0, 40000, 8);
  //ledcAttachPin( OE_PIN , 0 );
  //sigmaDeltaSetup(OE_PIN, 0, 16000000);

  myOctalSPI.init();

  // Allocate memory for the flattened array
  bufferled = new uint8_t[2*8*128/2*64];
  while(!bufferled){
    // allocation failsed succesfully
    digitalWrite(15,(millis()/500)%2);
  }
  for (int k = 0; k<2*8*128/2*64; k++){
    bufferled[k] = 0;
  }
}
void MyMatrix::start(){
  mymatrix = this;
  mymatrixtimer = timerBegin(1, 80, true);
  uint32_t frequency = 120 * 16 * 8;
  uint32_t period = (1e6) / frequency;
  timerAlarmWrite(mymatrixtimer, period, true);
  timerAttachInterrupt(mymatrixtimer, &onTimer, true);
  timerAlarmEnable(mymatrixtimer);
}
void MyMatrix::begin(){
  setup();
  start();
}
void MyMatrix::display(bool forcerefresh = true){
  bool bf= !bufferflip;
  uint8_t (*buff)[8][128/2/4][64*4] = (uint8_t (*)[8][128/2/4][64*4])bufferled; 
  if(!forcerefresh)while(refreshed){}
  uint32_t c, r, g, b, dx, dy, dz, dp;
  for ( int p = 0 ; p < 4 ; p++ ){
    dp = ( 3 - p ) << 5 ;
    for ( int z = 0 ; z < 32 ; z+=16 ) {
      dz = ( p & 1 ) ? 16 - z : z ;
      for ( int x = 0 ; x < 16 ; x++ ){
        dx = ( p & 1 ) ? 15 - x : x ;
        for ( int y = 0 ; y < 64 ; y++) {
          dy = ( p & 1 ) ? y : 63 - y ;
          c = buffer[((dy)<<7)|(dx|dz|dp)];
          r = lumConvTab [ ( c >> 11 ) & 0x1F ];
          g = lumConvTab [ ( c >> 6  ) & 0x1F ];
          b = lumConvTab [ ( c >> 0  ) & 0x1F ];
          for ( int w = 0 ; w < 8 ; w++ ){
            char d = buff[bf][w][x][y+p*64] << 4;
            d |= ( ( r >> w ) & 1 ) << 0;
            d |= ( ( g >> w ) & 1 ) << 1;
            d |= ( ( b >> w ) & 1 ) << 2;
            buff[bf][w][x][y+p*64] = d;
          }
        }
      }
    }
  }
  refreshed = true;
}

uint8_t planemap[] = {  0,  1,  2,   3,   4,   5,   5,   6,   6,   6,   6,   7,   7,   7,   7,   7,   7,   7,   7 };
uint8_t planeled[] = { 16, 32, 64, 128, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255  };
//uint8_t planemap[] = {   0,   1,   2,   3,   4,   5,   6,   7 };
//uint8_t planeled[] = {   2,   4,   8,  16,  32,  64, 128, 255 };

void IRAM_ATTR MyMatrix::sendLine(){
  char p = planeled[current_plane];
  char y = rowmap[current_row];
  //sigmaDeltaWrite(0, 255);
  ledc_duty( 255 >> 1 , true );
  digitalWrite( LA_PIN ,HIGH);
  ppin1.setPins( y);

  if (--current_plane < 0){ current_plane = 19;
    if (++current_row >= 16){ current_row = 0;
      if (refreshed){ refreshed = false; bufferflip = !bufferflip;  }
    }
  }
  
  //sigmaDeltaWrite(0, 255-p);
  ledc_duty( ( (255-p) >> 1 ), true);
  p = planemap[current_plane];
  y = rowmap[current_row];
  uint8_t (*buff)[8][128/2/4][64*4] = (uint8_t (*)[8][128/2/4][64*4])bufferled; 
  myOctalSPI.transfer_async(&buff[bufferflip][p][y][0],64*4);
  /*
  char cdata;
  for (int k = 0; k < 64*4; k++ ){
    cdata = buff[bufferflip][planemap[current_plane]][y][k];
    ppin.setPins( cdata |   0 | 0 );
    ppin.setPins( cdata | 128 | 0 );
  }
  //*/
  //digitalWrite( OE_PIN, HIGH );
  //ledcDetachPin( OE_PIN );
  //ledcWrite( 0, 255 );


  /*
  if (++current_row >= 16){ current_row = 0;
    if (--current_plane < 0){ current_plane = 7;
      if (refreshed){ refreshed = false; bufferflip = !bufferflip;  }
    }
  }
*/
  
  //ledcAttachPin( OE_PIN , 0 );
  //ledcWrite( 0, 255-planeled[current_plane] );
  digitalWrite(LA_PIN,LOW);
}