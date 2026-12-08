#ifndef PHARAOH_UI_STORAGE_ORDER_FOREGROUND_H
#define PHARAOH_UI_STORAGE_ORDER_FOREGROUND_H

#include <stdint.h>

typedef struct PharaohStorageOrderForegroundState {
    int32_t building_info_x; /* 0x00EADD90 */
    int32_t building_info_y; /* 0x00EADD8C */
    int32_t building_info_height; /* 0x00EADD84 */
    int32_t info_width_blocks; /* 0x00EADD88 */
    int32_t focus_button_id; /* 0x007056C8 */
    int32_t normal_font; /* 0x00F56F8C */
} PharaohStorageOrderForegroundState;

typedef struct PharaohStorageOrderForegroundOperations {
    void *user_data;
    /* 0x004D63D0 */
    void (*draw_button_border)(void *user_data, int32_t style,
        int32_t x, int32_t y, int32_t width, int32_t height,
        int32_t focused, int32_t origin_x, int32_t origin_y);
    /* 0x004D6250 */
    void (*draw_centered_language)(void *user_data, int32_t group,
        int32_t entry, int32_t x, int32_t y, int32_t width,
        int32_t font, int32_t color, int32_t origin_x, int32_t origin_y);
} PharaohStorageOrderForegroundOperations;

void pharaoh_building_info_draw_bazaar_foreground(
    const PharaohStorageOrderForegroundState *state,
    const PharaohStorageOrderForegroundOperations *operations);
void pharaoh_building_info_draw_granary_foreground(
    const PharaohStorageOrderForegroundState *state,
    const PharaohStorageOrderForegroundOperations *operations);
void pharaoh_building_info_draw_storage_yard_foreground(
    const PharaohStorageOrderForegroundState *state,
    const PharaohStorageOrderForegroundOperations *operations);

#endif
