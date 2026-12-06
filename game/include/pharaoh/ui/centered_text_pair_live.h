#ifndef PHARAOH_CENTERED_TEXT_PAIR_LIVE_H
#define PHARAOH_CENTERED_TEXT_PAIR_LIVE_H
#include "pharaoh/ui/bitmap_font.h"
typedef struct PharaohCenteredTextPairLive {
    uint8_t *scratch; /* 0x00E34238: native writes at most 257 bytes, including NUL */
    uint32_t *draw_state; /* 0x00D3B504 */
    const PharaohBitmapTextCenteredNativeContext *drawing;
} PharaohCenteredTextPairLive;
void pharaoh_ui_draw_centered_text_pair_live(const PharaohCenteredTextPairLive *c,const uint8_t *first,const uint8_t *second,int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color); /* 0x004CCD60 */
#endif
