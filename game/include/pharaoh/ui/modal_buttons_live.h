#ifndef PHARAOH_MODAL_BUTTONS_LIVE_H
#define PHARAOH_MODAL_BUTTONS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohModalButtonNativeRecord { int16_t bounds[4]; uint8_t opaque[20]; } PharaohModalButtonNativeRecord;
_Static_assert(sizeof(PharaohModalButtonNativeRecord)==28,"native modal stride");
typedef struct PharaohModalButtonsLive {
    const PharaohWindowGlobals *window;
    const PharaohWindowDrawOperations *draw;
    PharaohModalButtonNativeRecord *buttons;
    int32_t *count;
    const int32_t *selected;
    const uint8_t *confirmed;
    int32_t (*text_width)(void *,const uint8_t *,int32_t);
    void (*raw_centered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t);
} PharaohModalButtonsLive;
int32_t pharaoh_modal_buttons_draw_live(const PharaohModalButtonsLive *,const uint8_t *,const uint8_t *,uint32_t); /* 0x00538940 */
#endif
