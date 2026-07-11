#define KALS 1

#ifdef KALS
/*
//#if defined(ESP32) || defined(ESP8266)
  #ifdef ESP32
    #define GPPOR (*(uint32_t *)0x3ff44004)
    #define GPPOS (*(uint32_t *)0x3ff44008)
    #define GPPOC (*(uint32_t *)0x3ff4400C)
  #endif
  #ifdef ESP8266
    #define GPPOR (*(uint32_t *)0x60000300)
    #define GPPOS (*(uint32_t *)0x60000304)
    #define GPPOC (*(uint32_t *)0x60000308)
  #endif
*/
  #define GPO0R (*(uint32_t *)(GPIO_OUT_REG      ))
  #define GPO0S (*(uint32_t *)(GPIO_OUT_W1TS_REG ))
  #define GPO0C (*(uint32_t *)(GPIO_OUT_W1TC_REG ))
  #define GPO1R (*(uint32_t *)(GPIO_OUT1_REG     ))
  #define GPO1S (*(uint32_t *)(GPIO_OUT1_W1TS_REG))
  #define GPO1C (*(uint32_t *)(GPIO_OUT1_W1TC_REG))
  class ParallelPin2{
    private:
      uint32_t lookup0[256];
      uint32_t lookup1[256];
      uint32_t mask0;
      uint32_t mask1;
      int8_t pinIDs[8];
      char pins;
  
    public:
      ParallelPin2(
        char p0 = -1, char p1 = -1,
        char p2 = -1, char p3 = -1,
        char p4 = -1, char p5 = -1,
        char p6 = -1, char p7 = -1
      ){
        pinIDs[0] = p0;
        pinIDs[1] = p1;
        pinIDs[2] = p2;
        pinIDs[3] = p3;
        pinIDs[4] = p4;
        pinIDs[5] = p5;
        pinIDs[6] = p6;
        pinIDs[7] = p7;
        
        for(int k=0; k<256; k++){
          lookup0[k] =
            (k>>0&(p0!=-1 && p0<32))<<(p0&31)|
            (k>>1&(p1!=-1 && p1<32))<<(p1&31)|
            (k>>2&(p2!=-1 && p2<32))<<(p2&31)|
            (k>>3&(p3!=-1 && p3<32))<<(p3&31)|
            (k>>4&(p4!=-1 && p4<32))<<(p4&31)|
            (k>>5&(p5!=-1 && p5<32))<<(p5&31)|
            (k>>6&(p6!=-1 && p6<32))<<(p6&31)|
            (k>>7&(p7!=-1 && p7<32))<<(p7&31);
          lookup1[k] =
            (k>>0&(p0!=-1 && p0>=32))<<(p0&31)|
            (k>>1&(p1!=-1 && p1>=32))<<(p1&31)|
            (k>>2&(p2!=-1 && p2>=32))<<(p2&31)|
            (k>>3&(p3!=-1 && p3>=32))<<(p3&31)|
            (k>>4&(p4!=-1 && p4>=32))<<(p4&31)|
            (k>>5&(p5!=-1 && p5>=32))<<(p5&31)|
            (k>>6&(p6!=-1 && p6>=32))<<(p6&31)|
            (k>>7&(p7!=-1 && p7>=32))<<(p7&31);
        }
        
        for ( int k = 0 ; k < 8; k++ ) {
          if ( pinIDs[k] >= 0 )
            pinMode( pinIDs[k], OUTPUT );
        }
        mask0 = ~lookup0[255];
        mask1 = ~lookup0[255];
      }
      
      void IRAM_ATTR setPins(char k){
        GPO0R = GPO0R & ~lookup0[255] | lookup0[k];
        GPO1R = GPO1R & ~lookup1[255] | lookup1[k];
        pins = k;
      }
      
      uint8_t getPins(){
        return pins;
      }
  };
#else
  class ParallelPin2{
    private:
      int8_t pinIDs[8];
      char pins;
  
    public:
      ParallelPin2(
        char p0 = -1, char p1 = -1,
        char p2 = -1, char p3 = -1,
        char p4 = -1, char p5 = -1,
        char p6 = -1, char p7 = -1
      ){
        pinIDs[0] = p0;
        pinIDs[1] = p1;
        pinIDs[2] = p2;
        pinIDs[3] = p3;
        pinIDs[4] = p4;
        pinIDs[5] = p5;
        pinIDs[6] = p6;
        pinIDs[7] = p7;

        for ( int k = 0 ; k < 8; k++ ) {
          if ( pinIDs[k] >= 0 )
            pinMode( pinIDs[k], OUTPUT );
        }
      }
      
      void setPins( char c ){
        for ( int k = 0; k < 8; k++ )
          if ( pinIDs[k] >= 0 )
            digitalWrite( pinIDs[k], ( ( c >> k ) & 1 ) );
        pins = c;
      }
      
      uint8_t getPins(){
        return pins;
      }
  };
#endif
