#include <Adafruit_GFX.h>
#include <driver/ledc.h>
//#include "parallelpin.h"
#include "parallelpin2.h"
#include "myoctalspi.h"
#include "myledc.h"
#pragma GCC optimize ("O2")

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
#define _E_PIN 14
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
//char rowmap[] = { 0, 15, 7, 8, 3, 12, 4, 11, 1, 14, 6, 9, 2, 13, 5, 10 };

//char rowmap[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 };
//char rowmap[] = { 0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23, 8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31 };
//char rowmap[] = { 0, 16, 8, 24, 1, 17, 9, 25, 2, 10, 26, 18, 3, 19, 11, 27, 4, 20, 12, 28, 5, 21, 13, 29, 6, 22, 14, 30, 7, 23, 15, 31 };
//char rowmap[] = { 0, 16, 8, 24, 4, 20, 12, 28, 1, 17, 9, 25, 5, 21, 13, 29, 2, 10, 26, 18, 6, 22, 14, 30, 3, 19, 11, 27, 7, 23, 15, 31 };
char rowmap[] = { 0, 16, 8, 24, 4, 20, 12, 28, 2, 10, 26, 18, 6, 22, 14, 30, 1, 17, 9, 25, 5, 21, 13, 29, 3, 19, 11, 27, 7, 23, 15, 31 };

static const uint8_t DRAM_ATTR lumConvTab[]={ 
    0, 1, 2, 3, 4, 5, 7, 9, 12, 14, 18, 22, 27, 31, 37, 43,
    51, 58, 66, 75, 86, 96, 107, 120, 134, 148, 163, 179, 198, 216, 235, 255
};

class MyMatrix : public GFXcanvas16 {
  private:
    uint8_t *bufferled = nullptr;
    //uint8_t bigbuff[]
    volatile int current_row   = 0;
    volatile int current_plane = 0;
    volatile int max_bitdepth  = 8;

    volatile bool refreshed = false;
    volatile bool bufferflip = false;
    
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
  //mymatrixtimer = timerBegin(1, 80, true);
  mymatrixtimer = timerBegin(500000);
  uint32_t frequency = 60 * 32 * 8;
  uint32_t period = (1e6) / frequency;
  timerAttachInterrupt(mymatrixtimer, &onTimer);
  timerAlarm(mymatrixtimer, period, true, 0);
  //timerAlarmEnable(mymatrixtimer);
}
void MyMatrix::begin(){
  setup();
  start();
}
volatile uint8_t planemask = 0xFF; 
void MyMatrix::display(bool forcerefresh = false){
  while(refreshed & !forcerefresh){yield();}
  uint8_t (*buff)[8][32][128] = (uint8_t (*)[8][32][128])bufferled; 
  bool bf= bufferflip^!forcerefresh;
  uint32_t c, r, g, b;
  for ( int z = 0 ; z < 64 ; z+=32 ) { // 2 lanes of data
    for ( int x = 0 ; x < 128 ; x++ ) { // 128 columns in total
      for ( int y = 0 ; y < 32 ; y++ ) { // 32 rows per lane
        c = buffer[x|((y|z)<<7)];
        r = lumConvTab [ ( c >> 11 ) & 0x1F ];
        g = lumConvTab [ ( c >> 6  ) & 0x1F ];
        b = lumConvTab [ ( c >> 0  ) & 0x1F ];
        for ( int w = 0 ; w < 8 ; w++ ){
          char d = buff[bf][w][y][x] << 4;
          d |= ( ( r >> w ) & 1 ) << 0;
          d |= ( ( g >> w ) & 1 ) << 1;
          d |= ( ( b >> w ) & 1 ) << 2;
          buff[bf][w][y][x] = d;
        }
      }
    }
  }
  refreshed = !forcerefresh;

  if (Serial.available() > 0) { // This thing is just for command receiver
    // read the incoming byte:
    Serial.setTimeout(100);
    //read until timeout
    String teststr = Serial.readString();
    // remove any \r \n whitespace at the end of the String
    teststr.trim();
    const char* teststrchar = teststr.c_str();
    int32_t number = (int32_t)strtol(teststrchar, NULL, 16);
    if(number<0x1000){
      switch(number>>8){
        case 0x0:
        break;
        case 0x1: break;
        case 0x2: break;
        case 0x3: break;
        case 0x4: break;
        case 0x5: break;
        case 0x6: break;
        case 0x7: break;
        case 0x8: break;
        case 0x9:
          break;
        case 0xA:
          Serial.print("frequency: ");
          Serial.println((number&255));
          timerAlarm(mymatrixtimer, (1e6) / ((number&255) * 32 * 8), true, 0);
          break;
        case 0xB: 
          planemask = number&255;
          Serial.print("planemask: ");
          Serial.println(planemask);
          break;
        case 0xC:
          break;
        case 0xD: 
        break;
        case 0xE: 
          break;
        case 0xF:
          break;
      }
    }else{
    }
  }
}

//uint8_t planemap[] = {  0,  1,  2,   3,   4,   5,   5,   6,   6,   6,   6,   7,   7,   7,   7,   7,   7,   7,   7  };
//uint8_t planeled[] = { 16, 32, 64, 128, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255  };
//uint8_t planemap[] = {  0,  1,  2,   3,   4,   5,   6,   6,   7,   7,   7,   7  };
//uint8_t planeled[] = { 16, 32, 64, 128, 255, 255, 255, 255, 255, 255, 255, 255  };
uint8_t planemap[] = {   0,   1,   2,   3,   4,   5,   6,   7 };
uint8_t planeled[] = {   2,   4,   8,  16,  32,  64, 128, 255 };


void IRAM_ATTR MyMatrix::sendLine(){
  char l = planeled[current_plane];
  char p = planemap[current_plane];
  char y = current_row;
  //sigmaDeltaWrite(0, 255);
  ledc_duty( 255 >> 1 , true );
  if (--current_plane < 0){ current_plane = 11;
    if (++current_row >= 32){ current_row = 0;
      if (refreshed){ bufferflip = !bufferflip; refreshed = false; }
    }
  }
  ppin1.setPins( y);
  digitalWrite( LA_PIN ,HIGH);
  
  //sigmaDeltaWrite(0, 255-p);
  ledc_duty( ((1<<p)&planemask)?( (255-l) >> 1 ):127, true);
  p = planemap[current_plane];
  y = current_row;
  uint8_t (*buff)[8][32][128] = (uint8_t (*)[8][32][128])bufferled; 
  
  digitalWrite( LA_PIN ,LOW);
  myOctalSPI.transfer_async(&buff[bufferflip][p][y][0],128);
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
}