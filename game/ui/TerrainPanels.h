#pragma once

#include <stdint.h>
#include "ui/BuildingInfoLive.h"

/* Terrain info panels (gardens, irrigation ditch, plaza, rubble). The
   panel geometry, help id, first-draw flag, ditch water and rubble type
   live in the shared building info window state. */
typedef struct TerrainPanelContext {
    BuildingInfoLiveState *window; /* 0x00EADCB8 */
    const int32_t *titleFont;  /* 0x00F56FB4 */
    const int32_t *normalFont; /* 0x00F56F8C */
    void (*panel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks); /* 0x00536820 */
    void (*centered)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t originX, int32_t originY); /* 0x004D6250 */
    void (*multiline)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t width, int32_t font, int32_t color,
        int32_t originX, int32_t originY); /* 0x004D6160 */
    void (*language)(void *userData, int32_t group, int32_t entry,
        int32_t x, int32_t y, int32_t font, int32_t color,
        int32_t originX, int32_t originY); /* 0x004D62F0 */
    void (*prepareWalkerList)(void *userData); /* 0x004FA3C0 */
    void (*drawWalkerList)(void *userData);    /* 0x004FA780 */
    void *userData;
} TerrainPanelContext;

void DrawGardensPanel(const TerrainPanelContext *context);
void DrawCanalPanel(const TerrainPanelContext *context);
void DrawPlazaPanel(const TerrainPanelContext *context);
void DrawRuinsPanel(const TerrainPanelContext *context);
