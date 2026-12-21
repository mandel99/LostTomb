#include "map/TerrainFlags.h"
#include "editor/MapReset.h"

#include <string.h>
#include "map/OrientationIds.h"

enum {
    EditorRecordBytes = 0x2260,
    EditorRegionSourceStride = 1000,
    DefaultMapImage = 6,
    DefaultCameraX = 109,
    DefaultCameraY = 218
};

/* Complete C translation of Pharaoh.exe 0x004DE200. */
void EditorApplyRegionMask(
    EditorRegionMaskState *state, int32_t maskIndex)
{
    const int32_t height = *state->gridHeight;
    int32_t tile = *state->gridStart;
    const EditorRegionMaskPosition position =
        state->positions[maskIndex];
    int32_t row;
    const uint8_t *source;

    if (height <= 0) return;
    /* Pixel data start, then the 1000-byte rows of the region atlas. */
    source = (const uint8_t *)((uintptr_t)*state->bitmapBuffer +
        *state->bitmapHeaderTail +
        (uint32_t)position.y * EditorRegionSourceStride +
        (uint32_t)position.x);
    for (row = height; row != 0; --row) {
        const int32_t width = *state->gridWidth;
        int32_t column;
        for (column = 0; column < width; ++column, ++tile) {
            switch (source[column]) {
            case 16: state->terrain[tile] = TerrainFlagRock; break;
            case 11: state->terrain[tile] = TerrainFlagTree; break;
            case 4: state->terrain[tile] = TerrainFlagWater; break;
            case 8: state->terrain[tile] = TerrainFlagRoad; break;
            case 3: state->buildingFootprints[tile] |= 0x20u; break;
            default: break;
            }
        }
        source += EditorRegionSourceStride;
        tile += *state->gridBorderSize;
    }
}

/* Complete C translation of Pharaoh.exe 0x00444B10. */
void EditorRecordPoolClear(void *records, int32_t *count)
{
    memset(records, 0, EditorRecordBytes);
    *count = 0;
}

/* Complete C translation of Pharaoh.exe 0x0046FDA0. */
void EditorMapFillDefault(EditorMapGrid *grid)
{
    const int32_t height = *grid->height;

    if (height <= 0) return;
    for (int32_t row = 0; row < height; ++row) {
        const int32_t left = grid->rowLeft[row];
        const int32_t right = grid->rowRight[row];
        if (left < right) {
            int32_t *image = grid->images + grid->rowOffsets[row];
            uint32_t count = (uint32_t)right - (uint32_t)left;
            do {
                *image++ = DefaultMapImage;
            } while (--count != 0u);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004DE430. */
void EditorMapReset(EditorMapResetState *state,
    int32_t sizeIndex)
{
    const EditorMapSize size = state->sizes[(uint32_t)sizeIndex];
    ScenarioMetadata *const m = state->metadata;
    SavedGameGeometry *const geometry = state->geometry;
    int32_t i;

    m->mapWidth = size.width;
    m->mapHeight = size.height;
    m->mapGridStart = size.gridWidth;
    m->mapGridBorder = size.gridHeight;
    m->earthquakeX = m->earthquakeY = -1;
    m->landEntryX = m->landEntryY = -1;
    m->landExitX = m->landExitY = -1;
    m->riverEntryX = m->riverEntryY = -1;
    m->riverExitX = m->riverExitY = -1;
    /* The native clears the invasion points as 16-bit words. */
    for (i = 0; i < 16; ++i) {
        m->invasionPointX[i] = -1;
        m->invasionPointY[i] = -1;
    }
    for (i = 0; i < 4; ++i) {
        m->shortEntryX[i] = m->shortEntryY[i] = -1;
        m->wideEntryX[i] = m->wideEntryY[i] = -1;
    }
    for (i = 0; i < 8; ++i)
        m->fishingPointX[i] = m->fishingPointY[i] = -1;
    for (i = 0; i < 3; ++i)
        m->seaLandingX[i] = m->seaLandingY[i] = -1;
    geometry->width = m->mapWidth;
    geometry->height = m->mapHeight;
    geometry->gridStart = m->mapGridStart;
    geometry->gridBorder = m->mapGridBorder;

    state->prepareRows(state->userData);
    state->prepareOffsets(state->userData);
    EditorMapFillDefault(&state->grid);
    state->setupMap(state->userData, *state->orientation, 1);
    state->connectMap(state->userData, 0, 0, geometry->width - 1,
        geometry->height - 1, 0, 0);
    state->refreshTerrain(state->userData);
    state->refreshRegions(state->userData);
    state->refreshEditor(state->userData);
    state->refreshImages(state->userData);
    state->refreshEdges(state->userData);
    state->refreshFinal(state->userData);
    *state->cameraX = DefaultCameraX;
    *state->cameraY = DefaultCameraY;
    *state->mapViewOrientation = OrientationTop;
}
