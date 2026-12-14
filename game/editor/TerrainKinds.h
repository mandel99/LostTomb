#pragma once

#include <stdint.h>

typedef struct EditorTerrainKindState {
    uint32_t *terrain;                /* 0x00AF598C */
    const uint32_t *gridOrigin;      /* 0x00BCA2D8 */
    uint32_t *currentGridOffset;    /* 0x00BC9768 */
    uint32_t *sameKind;              /* 0x00BC9730 */
    uint32_t *changedKind;           /* 0x00BC972C */
} EditorTerrainKindState;

void EditorTerrainSetRockKind(
    EditorTerrainKindState *state,
    int32_t x, int32_t y, uint32_t kind);
void EditorTerrainSetTree(
    EditorTerrainKindState *state, int32_t x, int32_t y);
void EditorTerrainSetDune(
    EditorTerrainKindState *state, int32_t x, int32_t y);
void EditorTerrainSetMeadow(
    EditorTerrainKindState *state, int32_t x, int32_t y);
void EditorTerrainSetMarshland(
    EditorTerrainKindState *state, int32_t x, int32_t y);
void EditorTerrainSetWater(
    EditorTerrainKindState *state, const uint8_t *blocked,
    int32_t x, int32_t y);
void EditorTerrainSetRoad(
    EditorTerrainKindState *state, int32_t x, int32_t y);
void EditorTerrainSetCanal(
    EditorTerrainKindState *state, int32_t x, int32_t y);
