/// MAKE AND DRAW PARTICLES
struct Particles { float x; float y; float z; float w; };
struct Particles particles[64];

float randf(){
  return (float)rand()/(float)(RAND_MAX);
}

void init_particles(){
  srand((unsigned)time(0));
  for(int i=0;i<64;i++){
    particles[i].x = randf()*128.f;
    particles[i].y = randf()*64.f;
    particles[i].z = randf()*2.f;
    particles[i].w = 1.f+randf()*63.f;
  }
}

void draw_particle_pixel(int x, int y, uint8_t color) {
  if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
  if(dma_display->getPixel(x, y) > 0) return;
  #ifdef HUBDMAs
    dma_disvirt->drawPixelRGB888(x, y, color,color,color);
  #else
    dma_display->drawPixel(x, y, color888(color,color,color));
  #endif
}

void draw_particles(int tt){
  float t = (float)(tt&131071)/10000.f;
  for(int i=0;i<64;i++){
    struct Particles *p = &particles[i];
    float x = fmodf(fmodf( p->x + (cosf(t)-t/3.f)*p->z*100.0f, 128.0f)+128.0f,128.0f);
    float y = fmodf(fmodf( p->y + (sinf(t)+t/3.f)*p->z*100.0f, 64.0f)+64.0f,64.0f);
    float xd = x-floor(x), xs = 1-xd;
    float yd = y-floor(y), ys = 1-yd;
    float c00 = xs*ys;
    float c10 = xd*ys;
    float c01 = xs*yd;
    float c11 = xd*yd;
 
    draw_particle_pixel((int)x+0,(int)y+0,(int)(p->w*c00));
    draw_particle_pixel((int)x+1,(int)y+0,(int)(p->w*c10));
    draw_particle_pixel((int)x+0,(int)y+1,(int)(p->w*c01));
    draw_particle_pixel((int)x+1,(int)y+1,(int)(p->w*c11));
  }
}