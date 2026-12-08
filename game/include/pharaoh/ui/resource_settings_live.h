#ifndef PHARAOH_RESOURCE_SETTINGS_LIVE_H
#define PHARAOH_RESOURCE_SETTINGS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohResourceSettingsLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *resource; /* 0x0060598C */
    const int32_t *resource_image_base; /* 0x00F571FC */
    const int32_t *industry_total; /* 0x0078D6DC */
    const int32_t *industry_active; /* 0x0078D64C */
    const int32_t *trade_focus; /* 0x007056C4 */
    const int32_t *stockpile_focus; /* 0x007056C0 */
    const char *number_suffix; /* 0x0057C048 */
    void *user;
    uint32_t (*can_import)(void *,int32_t); /* 0x00443950 */
    uint32_t (*potential_import)(void *,int32_t); /* 0x004439C0 */
    uint32_t (*can_export)(void *,int32_t); /* 0x00443B20 */
    uint32_t (*potential_export)(void *,int32_t); /* 0x00443A20 */
    uint32_t (*can_produce)(void *,int32_t); /* 0x00443B90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
} PharaohResourceSettingsLive;
void pharaoh_resource_settings_draw_live(const PharaohResourceSettingsLive *); /* 0055AD30 */
#endif
