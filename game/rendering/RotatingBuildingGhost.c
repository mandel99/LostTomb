/* Rotatable building construction ghost. */
#include "rendering/RotatingBuildingGhost.h"
#include "map/TerrainFlags.h"

#include <stddef.h>
#include <string.h>
#include "simulation/FloodSimulation.h"
#include "scenario/PlayerRecord.h"

void RotatingBuildingGhostDraw(const RotatingGhostContext *c,
    const RotatingGhostOperations *o)
{
    const uint8_t *props = c->buildingProperties + (size_t)*c->tool * 0x14u;
    const int32_t o2 = *c->orientation / 2;
    const int32_t x = *c->tileX, y = *c->tileY, tile = *c->tile;
    int32_t px = 0, py = 0, size, group, variant, frame, image, count, treasury;
    int red = 0, blocked = 0;

    o->tileToPixel(o->userData, x, y, &px, &py);
    memcpy(&size, props, 4);
    memcpy(&group, props + 8, 4);
    if (o->keyState(o->userData, 0x52) == -0x7fff) {
        ++*c->rotation;
    }
    if (*c->rotation > 0x0f) {
        *c->rotation = 0;
    }
    variant = *c->rotation % 4;
    frame = (*c->rotation + 4) / 4;
    if (frame > 3) {
        frame = 0;
    }
    if (variant < 2) {
        image = c->imageGroups[group][1] + variant * 4;
    } else {
        image = (size == 1 ? *c->rotatedSize1 : size == 2 ? *c->rotatedSize2 : *c->rotatedOther)
            - 8 + variant * 4;
    }
    if (*c->editorActive == 0 && (x < 3 || *c->mapWidth - 3 <= x - 1 + size || y < 3
            || *c->mapHeight - 3 <= y - 1 + size)) {
        red = blocked = 1;
    }
    count = c->partSizes[size];
    for (int32_t i = 0; i < count; ++i) {
        const int32_t t = c->tileOffsets[o2][i] + tile;
        const FloodTile *flood = (const FloodTile *)(const void *)c->floodTiles[t];
        if ((c->terrain[t] & TerrainFlagFloodplain) != 0 || (flood != NULL && flood->isFloodplain == 0)) {
            red = blocked = 1;
        }
        if ((c->terrain[t] & TerrainMaskNotClear) != 0 || c->walkerIds[t] != 0) {
            blocked = 1;
        }
    }
    treasury = ((const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer)->treasury;
    if (treasury < -4999) {
        red = 1;
    } else if (!blocked) {
        *c->drawMask = 0x1fe3;
        o->drawImage(o->userData, image + frame, px, py);
        o->drawTop(o->userData, image + frame, px, py);
        *c->drawMask = 0;
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        const int32_t t = c->tileOffsets[o2][i] + tile;
        const int occupied = (c->terrain[t] & TerrainMaskNotClear) != 0 || c->walkerIds[t] != 0;
        o->drawMasked(o->userData, *c->arrowImage, c->pixelOffsets[i][0] + px,
            c->pixelOffsets[i][1] + py, red || occupied ? 0xfffff863u : 0x1fe3u);
    }
}
