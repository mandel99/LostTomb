#pragma once
#include "editor/TerrainRefresh.h"
#include <stdint.h>
#include <stddef.h>
typedef struct PaintOffset { int32_t x,y; } PaintOffset;
_Static_assert(sizeof(PaintOffset)==8,"brush offset stride");
typedef struct PaintOperations {
    void *userData;
    uint8_t (*gridSizeCheck)(void *,int32_t,int32_t,int32_t); /* 0x0046F9A0 */
    uint32_t (*waterEdge)(void *,int32_t,int32_t); /* 0x00477D40 */
    int32_t (*waterCorner)(void *,int32_t); /* 0x0047ED60 */
    uint32_t (*terrainAllowed)(void *,uint32_t,int8_t); /* 0x004EC410 */
    void (*setRiverEntry)(void *,int32_t,int32_t,int32_t); /* 0x004BBD40 */
    void (*clearBuildingTiles)(void *,int32_t,int32_t,int32_t); /* 0x0047C480 */
    void (*deleteBuilding)(void *,int32_t); /* 0x0046AC10 */
    void (*clearTile)(void *,int32_t,int32_t); /* 0x00477960 */
    void (*setTrees)(void *,int32_t,int32_t); /* 0x004779F0 */
    void (*setWater)(void *,int32_t,int32_t); /* 0x00477C20 */
    void (*setRock)(void *,int32_t,int32_t,uint32_t); /* 0x00477A40 */
    void (*setDune)(void *,int32_t,int32_t); /* 0x00477AB0 */
    void (*setMeadow)(void *,int32_t,int32_t); /* 0x00477B10 */
    void (*setMarsh)(void *,int32_t,int32_t); /* 0x00477B70 */
    void (*setFloodplain)(void *,int32_t,int32_t); /* 0x00477BD0 */
    void (*setCanal)(void *,int32_t,int32_t); /* 0x00477CE0 */
    void (*setRoad)(void *,int32_t,int32_t); /* 0x00477C80 */
    uint8_t (*extendFloodplain)(void *,int32_t,int32_t); /* 0x00477F70 */
    uint8_t (*removeBlocked)(void *,int32_t,int32_t); /* 0x00478090 */
    uint8_t (*trimSpurs)(void *,int32_t,int32_t); /* 0x00478270 */
    void (*rebuildFertility)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00487450 */
    void (*refreshRegion)(void *,int32_t,int32_t,int32_t); /* 0x00477DD0 */
    void (*refreshFertility)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x00488E90 */
} PaintOperations;
typedef struct PaintApplyLive {
    const int32_t *tool; /* 0x006059E8 */
    const int32_t *brushSize; /* 0x00605A34 */
    const int32_t *toolKind; /* 0x00605A30 */
    const int32_t *herdIndex; /* 0x00605A1C */
    const int32_t *landingIndex; /* 0x00605A20 */
    const int32_t *fishingIndex; /* 0x00605A24 */
    const int32_t *invasionIndex; /* 0x00605A28 */
    const int32_t *width; /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t *originX; /* 0x00BCA2E8 */
    const int32_t *originY; /* 0x00BCA2EC */
    const int32_t *herdTile; /* 0x00BCA300 */
    int32_t *selectedTile; /* 0x00BC9768 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    int16_t *entryXy; /* 0x00784C60 */
    int16_t *exitXy; /* 0x00784C64 */
    int16_t *secondExitXy; /* 0x00784C68 */
    int16_t *invasionX; /* 0x00784BBE */
    int16_t *invasionY; /* 0x00784BDE */
    int16_t *fishingX; /* 0x00784B72 */
    int16_t *fishingY; /* 0x00784B82 */
    int16_t *herdX; /* 0x00784B62 */
    int16_t *herdY; /* 0x00784B6A */
    int32_t *wideHerdX; /* 0x00784CBC */
    int32_t *wideHerdY; /* 0x00784CCC */
    int32_t *landingX; /* 0x00784DC0 */
    int32_t *landingY; /* 0x00784DCC */
    int16_t *riverEntryXy; /* 0x00784C8C */
    int16_t *riverExitXy; /* 0x00784C90 */
    const PaintOffset *offsets; /* 0x005CC778 */
    const int32_t *immediateRevalidation; /* 0x00E92E20 */
    const uint8_t *difficulty; /* 0x00784CB0 */
    uint8_t *pendingRevalidation; /* 0x00BCA30C */
    EditorTerrainContext *refresh;
    const PaintOperations *ops;
} PaintApplyLive;
void EditorPaintApplyLive(const PaintApplyLive *c,int32_t x,int32_t y); /* 0x00478440 */
