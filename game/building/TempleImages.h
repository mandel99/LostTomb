#pragma once

#include "map/RotatedBuildings.h"

typedef struct GatehouseImagePart {
    int32_t onRoad, size, dy, dx;
} GatehouseImagePart;

typedef struct TempleDecorationImage {
    uint32_t group, imageOffsets[4];
} TempleDecorationImage;

typedef struct TempleImageTables {
    uint32_t gateStyle[4], gateGods[5], gateOrder[8][4];
    GatehouseImagePart gateParts[4];
    int32_t templeGroups[48];
    TempleDecorationImage decoration[91];
    int32_t origins[4][2], views[4][4];
} TempleImageTables;

extern const TempleImageTables templeImageTables;
/* 0x005E018C: the sprite library of each temple complex god. */
extern const char *const templeComplexLibraryNames[5];

typedef struct TempleImageContext {
    MapSurfaceContext *surface;
    ScenarioPlayerRuntime *players;
    const int32_t *currentPlayer;
    const int16_t *godStatus; /* 0x007848E2 */
    const TempleImageTables *tables;
    void *wallUserData;
    void (*refreshWalls)(void *userData, int32_t x, int32_t y,
        int32_t size); /* 0x0047AFD0 */
} TempleImageContext;

void GatehouseUpdateMap(TempleImageContext *context,
    int32_t building); /* 004BFB30 */
void TempleComplexSetTile(TempleImageContext *context,
    int32_t x, int32_t y, uint32_t group, uint32_t imageOffset); /* 004C0860 */
void TempleComplexUpdateDecoration(TempleImageContext *context,
    int32_t building); /* 004C0BE0 */
void TempleComplexUpdateMap(TempleImageContext *context,
    int32_t building, uint32_t imageOffset); /* 004C0D50 */
void RotatedBindTempleImages(RotatedBuildingOperations *operations,
    TempleImageContext *context);
void TempleBindWallImages(TempleImageContext *context);
