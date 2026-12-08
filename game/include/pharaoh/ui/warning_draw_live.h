#ifndef PHARAOH_WARNING_DRAW_LIVE_H
#define PHARAOH_WARNING_DRAW_LIVE_H
#include "pharaoh/city/warning_types.h"
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/runtime/text_loading.h"
typedef struct PharaohWarningDrawLive {
    PharaohCityWarningTable *warnings; /* 0x00E94E28 */
    int32_t *animations; /* 0x00F53F34, slots 9..13 of the native shared animation table */
    const uint8_t *window_id; /* 0x00E38DDA */
    const uint8_t *extra_offset; /* 0x00E38E60 */
    uint8_t *refresh; /* 0x00E38DC8 */
    int32_t *active_count; /* 0x00E950D8 */
    const int32_t *clock; /* 0x00E92E0C */
    const int32_t *warning_image; /* 0x00F5684C */
    const PharaohWindowGlobals *window;
    const PharaohWindowDrawOperations *draw;
    const PharaohTextSelection *hint;
    void (*clear)(void *); /* 0x004E2AB0 */
    uint8_t (*select_hint)(void *); /* 0x004E2530 */
    void (*animated)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x00537000 */
    int32_t (*click)(void *,int32_t); /* 0x00536FD0 */
    void (*raw_centered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC720 */
} PharaohWarningDrawLive;
void pharaoh_warning_draw_live(const PharaohWarningDrawLive *); /* 0x004E2720 */
#endif
