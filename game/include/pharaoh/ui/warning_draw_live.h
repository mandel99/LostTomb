#ifndef PHARAOH_WARNING_DRAW_LIVE_H
#define PHARAOH_WARNING_DRAW_LIVE_H
#include "pharaoh/city/warning_types.h"
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/runtime/text_loading.h"
typedef struct PharaohWarningDrawLive {
    PharaohCityWarningTable *warnings;
    int32_t *animations; /* slots 9..13 of the native shared animation table */
    const uint8_t *window_id,*extra_offset;
    uint8_t *refresh;
    int32_t *active_count;
    const int32_t *clock,*warning_image;
    const PharaohWindowGlobals *window;
    const PharaohWindowDrawOperations *draw;
    const PharaohTextSelection *hint;
    void (*clear)(void *);
    uint8_t (*select_hint)(void *);
    void (*animated)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    int32_t (*click)(void *,int32_t);
    void (*raw_centered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t);
} PharaohWarningDrawLive;
void pharaoh_warning_draw_live(const PharaohWarningDrawLive *); /* 0x004E2720 */
#endif
