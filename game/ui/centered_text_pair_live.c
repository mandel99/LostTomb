#include "pharaoh/ui/centered_text_pair_live.h"
#include <stddef.h>
/* 0x004CCD60; a non-null empty first string still adds a space. */
void pharaoh_ui_draw_centered_text_pair_live(const PharaohCenteredTextPairLive *c,const uint8_t *first,const uint8_t *second,int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color)
{
    uint32_t n=0;
    if (first) {
        while (*first && n<255u) c->scratch[n++]=*first++;
        c->scratch[n++]=' ';
    }
    if (second) while (*second && n<255u) c->scratch[n++]=*second++;
    c->scratch[n]=0;
    pharaoh_bitmap_text_draw_centered_native(c->drawing,c->scratch,x,y,width,font,color);
    *c->draw_state=0;
}
