#include "parallelpin.h"

#define CANVAS_WIDTH (128)
#define CANVAS_HEIGHT (32)

// one byte per pixel true display buffer
char bufferR[CANVAS_HEIGHT][CANVAS_WIDTH];
char bufferG[CANVAS_HEIGHT][CANVAS_WIDTH];
char bufferB[CANVAS_HEIGHT][CANVAS_WIDTH];

// 16 planes display buffer, for up to 128x32 matrix
char matrixR[8][CANVAS_HEIGHT][CANVAS_WIDTH/8];
char matrixG[8][CANVAS_HEIGHT][CANVAS_WIDTH/8];  
char matrixB[8][CANVAS_HEIGHT][CANVAS_WIDTH/8];  

#define SCAN16 1 // 1 or 0 only
const char planemaps[] = {
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,6,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,5,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,
    0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,7,
  };

ParallelPin ppin(RSA,RSB,RSC,RSD,LAT);

uint8_t r_displayRow=0;
uint8_t r_displayLit=255;
uint8_t r_displayVal=255;
char r_displayMode=0;
char r_displayPlane=0;
int r_displayFrame=0;
int r_displayFrames=0;
char r_displaySwap=0;
char r_displayPlanes[3][8] = {
  { 0, 1, 2, 3, 4, 5, 6, 7, }, // 8 levels
  { 0, 0, 1, 2, 3, 4, 5, 6, }, // 7 levels
  { 0, 0, 0, 0, 1, 1, 2, 3, }, // 4 levels
};
char r_displayLevels[3][32] = {
  { 0, 1, 2, 3, 4, 5, 6, 7, }, // ~1/4 brightness
  { 0, 0, 0, 1, 2, 3, 4, 5, }, // ~1/2 brightness
  { 0, 0, 0, 0, 0, 0, 0, 1, }, // ~1/1 brightness
};
char r_displayRows[] =
  { 0, 7, 2, 5, 1, 6, 3, 4}
;
uint32_t r_frames=0;


#define bitplanedepth 8
const uint16_t CANVAS_NEXT = (CANVAS_HEIGHT*CANVAS_WIDTH/8);
void displayBufferToMatrix(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH], // buffer source
  char bfd[8][CANVAS_HEIGHT][CANVAS_WIDTH/8], // buffer destination
  char scl){ // buffer descaling and supersampling in scl * scl
  uint8_t inc_y = 1<<scl;   // 
  uint8_t inc_x = 1<<scl+3;
  uint16_t mul = 256/(inc_y*inc_y);
  for (uint8_t y = 0; y < CANVAS_HEIGHT; y += inc_y) {
    for (uint8_t x = 0; x < CANVAS_WIDTH; x += inc_x) {
      char* colbyte = &bfd[0][y>>scl][x>>scl+3];
      uint32_t colpixl;
      char t = 0;
      for (uint8_t z = 0; z < inc_x; z += inc_y) {
        colpixl = 0;
        for(uint8_t b = 0; b < inc_y; b++)
          for(uint8_t a = 0; a < inc_y; a++)
            colpixl += bfs[y+a][x+z+b];
        colpixl += 1;
        //colpixl *= 256*mul;
        colpixl *= colpixl*mul;
        colpixl *= r_displayVal;
        uint16_t k = 0;
        for (char i = 0; i < bitplanedepth; i++){
          //colbyte[k] = colbyte[k]>>1|(colpixl>>(31-i)&1)<<7;
          colbyte[k] = colbyte[k]&~(1<<t)|(colpixl>>(31-i)&1)<<t;
          k += CANVAS_NEXT;
        }
        t++;
      }
    }
  }
}

void displayMatrixFlush(int32_t frame){
  if(r_displayRow>=16){
    if(r_displayFrame<r_displayFrames)
      r_displayFrame++;
    else{
      r_displayFrame=0;
      r_displayPlane++;
    }
    if(r_displayPlane>7){
      r_displayPlane=0;
      if(!(r_displayMode&0x80)){
        //ledcWrite(0,255);
        digitalWrite(OEN,HIGH);
        digitalWrite(LAT,LOW);
        for(int m = 0; m < 24; m++) SPI.write32(0);
        digitalWrite(LAT,HIGH);
        //displayBufferToMatrix(bufferR,matrixR,0);
        //displayBufferToMatrix(bufferG,matrixG,0);
        //displayBufferToMatrix(bufferB,matrixB,0);
        r_frames++;
      }else{
        r_frames++;
      }
    }
    r_displayRow=0;
  }
  
  char f = r_displayRow++;
  char z,rowmap,row,plane,level;
  z = r_displayPlane + (r_frames<<3);
  z = (r_displayMode&0x40) ? z : z+(f&15);
  row = (r_displayMode&0x20) ? (f>>3&1|f>>1&2|f<<1&4|f<<3&8):(f&15);
  rowmap = (r_displayMode&0x10) ? z&7 : (r_displayRows[z&7]);

  if((r_displayMode&3)<3){
    level = r_displayLevels[r_displayMode&3][rowmap];
    plane = r_displayPlanes[r_displayMode&3][rowmap];
  }else{
    level = r_displayPlane+row==127;
    plane = planemaps[z+(r_displayFrames<<3)&127];
  }
  digitalWrite(LAT,LOW);
  for(int m = 0; m < 16; m+=8){
    for(char l = 0; l < 2; l++)
      for(char k = 0; k < 8; k+=4)
        SPI.write32(*(uint32_t*)&matrixB[plane][(1-l)*16+row][k+m]);
    for(char l = 0; l < 2; l++)
      for(char k = 0; k < 8; k+=4)
        SPI.write32(*(uint32_t*)&matrixG[plane][(1-l)*16+row][k+m]);
    for(char l = 0; l < 2; l++)
      for(char k = 0; k < 8; k+=4)
        SPI.write32(*(uint32_t*)&matrixR[plane][(1-l)*16+row][k+m]);
  }
  digitalWrite(OEN,HIGH);
  //ledcWrite(0,255);
  delayMicroseconds(8);
  ppin.setPins(row&15|16);
  digitalWrite(OEN,LOW);
  //ledcWrite(0,255-(r_displayLit>>level));
  return;
}



void canvasClear(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH]) {
  for (int y = 0; y < CANVAS_HEIGHT; y++)
    for (int x = 0; x < CANVAS_WIDTH; x++)
      bfs[y][x] = 0;
}

void canvasDrawSetPixel(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH],
  int x, int y, char color) {
  if (x >= 0 && y >= 0 && x < CANVAS_WIDTH && y < CANVAS_HEIGHT)
    bfs[CANVAS_HEIGHT-1-y][CANVAS_WIDTH-1-x] = color;
    //bfs[y][x] = color;
}

char canvasDrawGetPixel(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH],
  int x, int y) {
  if (x >= 0 && y >= 0 && x < CANVAS_WIDTH && y < CANVAS_HEIGHT)
    return bfs[31-y][127-x];
  else
    return 0;
}

void canvasDrawHLine(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH],
  int x, int y, int w, char color){
  if(x  <            0){w+=x;x=0;         }
  if(x+w>=CANVAS_WIDTH){w =x-CANVAS_WIDTH;}
  for(;w>=0;w--) canvasDrawSetPixel(bfs,x++,y,color);
}

void canvasDrawRectFill(
  char bfs[CANVAS_HEIGHT][CANVAS_WIDTH],
  int x, int y, int x2, int y2, char color){
  if(x2<x){ x^=x2; x2^=x; x^=x2;}
  if(y2<y){ y^=y2; y2^=y; y^=y2;}
  int h = y2 - y, w = x2 - x;
  if(y  <            0){h+=y;y=0;          }
  if(y+h>=CANVAS_WIDTH){h =y-CANVAS_HEIGHT;}
  for(;h>=0;h--) canvasDrawHLine(bfs,x,y++,w,color);
}