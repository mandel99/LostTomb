#ifndef PHARAOH_RESOURCE_SETTINGS_LIVE_H
#define PHARAOH_RESOURCE_SETTINGS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohResourceSettingsLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    const int32_t *resource; /* 60598C */
    const int32_t *resource_image_base; /* F571FC */
    const int32_t *industry_total,*industry_active; /* 78D6DC, 78D64C */
    const int32_t *trade_focus,*stockpile_focus; /* 7056C4, 7056C0 */
    const char *number_suffix; /* 57C048 */
    void *user;
    uint32_t (*can_import)(void *,int32_t); /* 443950 */
    uint32_t (*potential_import)(void *,int32_t); /* 4439C0 */
    uint32_t (*can_export)(void *,int32_t); /* 443B20 */
    uint32_t (*potential_export)(void *,int32_t); /* 443A20 */
    uint32_t (*can_produce)(void *,int32_t); /* 443B90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCC30 */
} PharaohResourceSettingsLive;
void pharaoh_resource_settings_draw_live(const PharaohResourceSettingsLive *); /* 0055AD30 */
#endif
