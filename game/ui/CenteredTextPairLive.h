#pragma once
#include "ui/BitmapFont.h"
typedef struct CenteredTextPairLive {
    uint8_t *scratch; /* 0x00E34238: native writes at most 257 bytes, including NUL */
    uint32_t *drawState; /* 0x00D3B504 */
    const BitmapTextCenteredNativeContext *drawing;
} CenteredTextPairLive;
void UiDrawCenteredTextPairLive(const CenteredTextPairLive *c,const uint8_t *first,const uint8_t *second,int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color); /* 0x004CCD60 */
