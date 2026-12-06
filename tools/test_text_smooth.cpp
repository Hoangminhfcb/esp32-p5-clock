#include "gfx/text.h"
#include <cassert>
#include <cstdio>
#include <cstring>
static unsigned char pixels[32][64];
void panel_set_pixel(int x,int y,uint8_t r,uint8_t,uint8_t){if(x>=0&&x<64&&y>=0&&y<32)pixels[y][x]=r;}
static const uint32_t columns[]={1,0};
static const FontGlyph glyph={0,2};
const FontGlyph *font_glyph(const Font *,uint32_t){return &glyph;}
int main(){
 const Font font={1,0,0,&glyph,columns};const Paint paint={FX_SOLID,{255,255,255},0};
 text_draw_smooth(0,0,&font,"A",paint,0);assert(pixels[0][0]==255&&pixels[0][1]==0);
 memset(pixels,0,sizeof(pixels));text_draw_smooth(128,0,&font,"A",paint,0);
 assert(pixels[0][0]==128&&pixels[0][1]==128);
 memset(pixels,0,sizeof(pixels));text_draw_smooth(-128,0,&font,"A",paint,0);
 assert(pixels[0][0]==128&&pixels[0][1]==0);
 memset(pixels,0,sizeof(pixels));text_draw_smooth(63*256+128,0,&font,"A",paint,0);
 assert(pixels[0][63]==128);
 memset(pixels,0,sizeof(pixels));text_draw_smooth(-384,0,&font,"AA",paint,0);
 assert(pixels[0][0]==128&&pixels[0][1]==128);
 puts("Smooth text tests passed: integer pixels, half-pixel coverage, negative coordinates, glyph boundary and screen clipping");
}
