#ifndef PHARAOH_UI_TERRAIN_PANELS_H
#define PHARAOH_UI_TERRAIN_PANELS_H

#include <stdint.h>
#include "pharaoh/ui/building_info_live.h"

/* Terrain info panels (gardens, irrigation ditch, plaza, rubble). The
   panel geometry, help id, first-draw flag, ditch water and rubble type
   live in the shared building info window state. */
typedef struct PharaohTerrainPanelContext {
    PharaohBuildingInfoLiveState *window; /* 0x00EADCB8 */
    const int32_t *title_font;  /* 0x00F56FB4 */
    const int32_t *normal_font; /* 0x00F56F8C */
    void (*panel)(void *user_data, int32_t x, int32_t y,
        int32_t width_blocks, int32_t height_blocks); /* 0x00536820 */
    void (*centered)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t origin_x, int32_t origin_y); /* 0x004D6250 */
    void (*multiline)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t origin_x, int32_t origin_y); /* 0x004D6160 */
    void (*language)(void *user_data, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color,
        int32_t origin_x, int32_t origin_y); /* 0x004D62F0 */
    void (*prepare_walker_list)(void *user_data); /* 0x004FA3C0 */
    void (*draw_walker_list)(void *user_data);    /* 0x004FA780 */
    void *user_data;
} PharaohTerrainPanelContext;

void pharaoh_draw_gardens_panel(const PharaohTerrainPanelContext *context);
void pharaoh_draw_canal_panel(const PharaohTerrainPanelContext *context);
void pharaoh_draw_plaza_panel(const PharaohTerrainPanelContext *context);
void pharaoh_draw_ruins_panel(const PharaohTerrainPanelContext *context);

#endif
