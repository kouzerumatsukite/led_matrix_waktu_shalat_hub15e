#include <Adafruit_GFX.h>

class QOIcapture {
    uint16_t *canvas;

    uint16_t i=0;
    uint32_t qoi_data = 0, checksum = 0;
    uint8_t pr = 0, pg = 0, pb = 0;
    int8_t dr = 0, dg = 0, db = 0;
    short sr = 0, sg = 0, sb = 0;
    bool qoi_realtime_mode = false;
    bool qoi_16bit_mode = false;
    bool qoi_delta_mode = false;
    bool qoi_8x8_mode = false;

    uint16_t qoi_table[64];

    void (*pixel)(int, int, int, int, int);
    void (*refr)();
    void rect(int x, int y, uint w, uint h, int r, int g, int b){
      for(int i=0; i<w; i++){
        for(int j=0; j<h; j++){
          pixel(x+i,y+j,r,g,b);
        }
      }
    }

    uint8_t buffer[256];
    uint8_t buffer_end;
    uint8_t buffer_idx;

    void flushbuf(uint8_t *buff, uint8_t bufsize){
      // Safety guard: Don't write past the end of the 256-byte internal buffer
      for(int i=0; i<bufsize; i++) {
        if (buffer_end < 255) {
          buffer[buffer_end++] = buff[i];
        }
      }
    }
    uint8_t availablebuf(){
      return (uint8_t)(buffer_end - buffer_idx);
    }
    uint8_t readbuf(){
      if(availablebuf())
        return buffer[buffer_idx++];
      return -1;
    }
    void rollbackbuf(uint8_t bytes){
      buffer_idx -= bytes;
    }
    
    // Add this helper to clean up used data chunks safely
    void resetbuf() {
      if (buffer_idx == buffer_end) {
        buffer_idx = 0;
        buffer_end = 0;
      } else if (buffer_idx > 0) {
        // Shift remaining unparsed bytes (rolled back fragments) to the start
        uint8_t remaining = availablebuf();
        memmove(buffer, &buffer[buffer_idx], remaining);
        buffer_idx = 0;
        buffer_end = remaining;
      }
    }

  public:

    QOIcapture(uint16_t *canvasn, void (*pixeln)(int,int,int,int,int) = nullptr, void (*refreshn)() = nullptr){
      canvas = canvasn;
      pixel = pixeln;
      refr = refreshn;
      buffer_end = 0;
      buffer_idx = 0;
    }

    void qoi_index(uint8_t r, uint8_t g, uint8_t b){
      r >>= 3; g >>= 2; b >>= 3;
      int idx = (r * 3 + g * 5 + b * 7) & 63;
      uint16_t color = (r << 11) | (g << 5) | b;
      qoi_table[idx] = color;
      //int x = idx &  7;
      //int y = idx >> 3;
      //pixel(x+64-4,y+32-4,r<<3,g<<2,b<<3);
    }
    void pixel_add(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b, bool delta){
      uint32_t color = canvas[x+y*128];
      r = ( ( (color >> 11) & 0b011111 ) << 3 )*delta + r;
      g = ( ( (color >>  5) & 0b111111 ) << 2 )*delta + g;
      b = ( ( (color >>  0) & 0b011111 ) << 3 )*delta + b;
      color = ( ( r >> 3 ) << 11 ) | ( ( g >> 2 ) << 5 ) | ( ( b >> 3 ) );
      canvas[x+y*128] = color;
      if (qoi_realtime_mode) pixel(x, y, r, g, b);
    }

    void pixel_write(int r, int g, int b, int a){
      int x,y;
      if(qoi_8x8_mode){
        x = ((i>>0)&7)|(((i>> 6)&15)<<3);
        y = ((i>>3)&7)|(((i>>10)& 7)<<3);
      }else{
        x = ((i>>0)&127);
        y = ((i>>7)& 63);
      } 
      pixel_add( x, y, r, g, b, qoi_delta_mode);
      i++;
    };

    bool refresh(uint8_t* buff, uint8_t buffsize){
      
    //  COMPRESSED DATA
    //  00xxxxxx                            - (1 byte ) index
    //  01rrggbb                            - (1-byte ) lil difference
    //  10gggggg rrrrbbbb                   + (2-bytes) big difference
    //  110xxxxx                            - (1-byte ) run length (1-32)
    //  111xxxxx xxxxxxxx                   - (2-bytes) run length (1-7680)

    //  COMMAND
    //  11111100 00000000                   - (2-bytes) clear screen
    //  11111100 00010000                   - (2-bytes) QOI start mark
    //  11111100 00010001                   - (2-bytes) QOI end mark
    //  11111100 00100000                   - (2-bytes) delta mode off
    //  11111100 00100001                   - (2-bytes) delta mode on
    //  11111100 00110000                   - (2-bytes) QOI rgb888 mode diff
    //  11111100 00110001                   - (2-bytes) QOI rgb565 mode diff
    //  11111100 01000000                   - (2-bytes) RAW rgb888 start
    //  11111100 01000001                   - (2-bytes) RAW rgb565 start
    //  11111100 01010000                   - (2-bytes) 8x8 scanline mode off
    //  11111100 01010001                   - (2-bytes) 8x8 scanline mode on
    //  11111100 01100001                   - (2-bytes) realtime mode

    //  RAW DATA
    //  11111101 rrrrrggg gggbbbbb          + (3-bytes) full rgb565 (16bit mode)
    //  11111110 rrrrrrrr gggggggg bbbbbbbb + (4-bytes) full rgb888 (24bit mode)
    //  11111111 rrrrrrrr gggggggg bbbbbbbb aaaaaaaa  ) full rgba   (32bit mode)

      flushbuf(buff, buffsize);
      while ( availablebuf() ) {
        qoi_data = readbuf();

        switch( qoi_data >> 6 ){
          case 0: { // index (1 byte)
            if ( i >= 128*64 ) break;
            qoi_data = qoi_table[ qoi_data & 63 ];
            pr = ( ( (qoi_data >> 11) & 0b011111 ) << 3 ) ;
            pg = ( ( (qoi_data >>  5) & 0b0111111) << 2 ) ;
            pb = ( ( (qoi_data >>  0) & 0b011111 ) << 3 ) ;
            pixel_write( pr, pg, pb, 255);
            break;
          }
          case 1: { // small diff (1 byte)
            if ( i >= 128*64 ) break;
            dg = ( ( ( qoi_data >> 2 ) & 3 ) - 2 ) << sg ;
            dr = ( ( ( qoi_data >> 4 ) & 3 ) - 2 ) << sr ;
            db = ( ( ( qoi_data >> 0 ) & 3 ) - 2 ) << sb ;
            pr = ( pr + dr ) & 255 ;
            pg = ( pg + dg ) & 255 ;
            pb = ( pb + db ) & 255 ;
            pixel_write( pr, pg, pb, 255);
            break;
          }
          case 2: { // big diff (2 bytes)
            if( availablebuf() < 1 ){
              rollbackbuf(1);
              return false;
            }
            if ( i >= 128*64 ) break;
            qoi_data = ( qoi_data << 8 ) | readbuf();
            dg = ( ( ( qoi_data >> 8 ) & 63 ) - 32           ) << sg ;
            dr = ( ( ( qoi_data >> 4 ) & 15 ) - 8 + (dg>>sr) ) << sr ;
            db = ( ( ( qoi_data >> 0 ) & 15 ) - 8 + (dg>>sb) ) << sb ;
            pr = ( pr + dr ) & 255 ;
            pg = ( pg + dg ) & 255 ;
            pb = ( pb + db ) & 255 ;
            pixel_write( pr, pg, pb, 255);
            qoi_index( pr, pg, pb );
            break;
          }
          case 3: {
            if ( qoi_data == 0xFC ) { // commands
              if( availablebuf() < 1 ){
                rollbackbuf(1);
                return false;
              }
              qoi_data  = readbuf();  
              switch(qoi_data){
                case 0x00: // FC00 - clearscreen
                  for(int y=0;y<64;y++){
                    for(int x=0;x<128;x++){
                      pixel(x,y,0,0,0);
                      canvas[x+y*128] = 0;
                    }
                    //rect(64-5,32-5,10,10,255,255,255);
                    //rect(64-4,32-4, 8, 8,  0,  0,  0);
                  }
                  break;
                case 0x10: // FC10 - start mark
                  for(int k=0;k<    64;k++)qoi_table[k ]=0;
                  pr = 0, pg = 0, pb = 0;
                  i = 0;
                  break;
                case 0x11: // FC11 - end mark
                  if(!qoi_realtime_mode)
                    refr();
                  i = 128*64;
                  break;
                case 0x20: // FC20 - delta off
                  qoi_delta_mode = false;
                  break;
                case 0x21: // FC21 - delta on
                  qoi_delta_mode = true;
                  break;
                case 0x30: // FC30 - rgb888 delta
                  qoi_16bit_mode = false;
                  sr = 0; sg = 0; sb = 0;
                  break;
                case 0x31: // FC31 - rgb565 delta
                  qoi_16bit_mode = true;
                  sr = 3; sg = 2; sb = 3;
                  break;
                case 0x50: // FC50 - 8x8 scanline mode off
                  qoi_8x8_mode = false;
                  break;
                case 0x51: // FC51 - 8x8 scanline mode on
                  qoi_8x8_mode = true;
                  break;
                case 0x60: // FC60 - realtime mode off
                  qoi_realtime_mode = false;
                  break;
                case 0x61: // FC61 - realtime mode on
                  qoi_realtime_mode = true;
                  break;
                default: 
                  break;
              }
            }else
            if ( qoi_data == 0xFD ) { // rgb565
              if( availablebuf() < 2 ){
                rollbackbuf(1);
                return false;
              }
              if ( i >= 128*64 ) break;
              qoi_data  = readbuf() << 8;
              qoi_data |= readbuf()     ;
              pr = (qoi_data >> 11) << sr;
              pg = (qoi_data >> 5 ) << sg;
              pb = (qoi_data >> 0 ) << sb;
              pixel_write( pr, pg, pb, 255);
              qoi_index( pr, pg, pb );
            } else
            if ( qoi_data == 0xFE ) { // rgb888
              if( availablebuf() < 3 ){
                rollbackbuf(1);
                return false;
              }
              if ( i >= 128*64 ) break;
              qoi_data  = readbuf() << 16;
              qoi_data |= readbuf() <<  8;
              qoi_data |= readbuf()      ;
              pr = (qoi_data >> 16) << sr;
              pg = (qoi_data >>  8) << sg;
              pb = (qoi_data >>  0) << sb;
              pixel_write( pr, pg, pb, 255);
              qoi_index( pr, pg, pb );
            } else
            if ( qoi_data == 0xFF ) { // rgba8888
              if( availablebuf() < 4 ){
                rollbackbuf(1);
                return false;
              }
              if ( i >= 128*64 ) break;
              qoi_data  = readbuf() << 16;
              qoi_data |= readbuf() <<  8;
              qoi_data |= readbuf()      ;
              qoi_data |= readbuf() << 24;
              pr = (qoi_data >> 16) << sr;
              pg = (qoi_data >>  8) << sg;
              pb = (qoi_data >>  0) << sb;
              pixel_write( pr, pg, pb, 255);
              qoi_index( pr, pg, pb );
            } else
            {
              if ( i >= 128*64 ) break;
              // Run Length
              if( ( qoi_data & 0b11100000) == 0b11100000 ){
                if( availablebuf() < 1 ){
                  rollbackbuf(1);
                  return false;
                }
                qoi_data = ( qoi_data << 8 ) | readbuf();
                qoi_data = ( qoi_data & 0x1FFF );
              }else{
                qoi_data = ( qoi_data & 0x1F   );
              }
              for(int j=0, k=qoi_data; j<=k; j++){
                pixel_write( pr, pg, pb, 255);
              }
            }
            break;
          }
        }
      // ... (end of your while availablebuf loop) ...
      }
      resetbuf(); // Clean up index offsets now that processing this chunk is done
      return true;
    }
};