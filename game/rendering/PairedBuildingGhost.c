/* Two-part building construction ghost. */
#include "rendering/PairedBuildingGhost.h"
#include "map/TerrainFlags.h"

#include <stddef.h>
#include <string.h>
#include "simulation/FloodSimulation.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingTypeIds.h"
#include "map/OrientationIds.h"

#define MaskOk 0x1fe3u
#define MaskRed 0xfffff863u

static int TileOccupied(const PairedGhostContext *c, int32_t tile)
{
    const FloodTile *flood = (const FloodTile *)(const void *)c->floodTiles[tile];
    return (c->terrain[tile] & TerrainMaskNotClearOrFloodplain) != 0 || (flood != NULL && flood->isFloodplain == 0);
}

static void DrawVariant(const PairedGhostContext *c, const PairedGhostOperations *o,
    int32_t px, int32_t py)
{
    int32_t variant;

    switch (*c->tool) {
    case FortCharioteers: variant = 3; break;
    case FortInfantry: variant = 4; break;
    case FortArchers: variant = 2; break;
    default: return;
    }
    o->drawImage(o->userData, *c->baseImage + variant, *c->tileWidth3 + px + 4,
        *c->tileHeight3 + py - 5);
}

void PairedBuildingGhostDraw(const PairedGhostContext *c,
    const PairedGhostOperations *o)
{
    const int32_t tile = *c->tile;
    int32_t px = 0, py = 0, red = 0, blocked = 0, treasury, o2, second, px2, py2;
    const int32_t firstCount = c->partSizes[*c->firstSize];

    o->tileToPixel(o->userData, *c->tileX, *c->tileY, &px, &py);
    if (*c->existingCount >= 6) {
        red = blocked = 1;
    }
    treasury = ((const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer)->treasury;
    if (treasury <= -5000) {
        red = blocked = 1;
    }
    o2 = *c->orientation / 2;
    for (int32_t i = 0; i < firstCount; ++i) {
        const int32_t t = tile + c->tileOffsets[o2][i];
        if (TileOccupied(c, t) || c->walkerIds[t] != 0) {
            blocked = 1;
        }
    }
    second = tile + c->secondTileOffset[o2];
    for (int32_t i = 0, n = c->partSizes[*c->secondSize]; i < n; ++i) {
        const int32_t t = second + c->tileOffsets[o2][i];
        if (TileOccupied(c, t) || c->walkerIds[t] != 0) {
            blocked = 1;
        }
    }
    px2 = c->secondStepA[o2][0] * *c->tileWidth3 + c->secondStepB[o2][0] * *c->tileWidth2
        + c->secondXExtra[o2] + px;
    if (blocked) {
        for (int32_t i = 0; i < firstCount; ++i) {
            const int32_t t = tile + c->tileOffsets[o2][i];
            const uint32_t mask = TileOccupied(c, t) || red ? MaskRed : MaskOk;
            o->drawMasked(o->userData, *c->arrowImage, c->pixelOffsets[i][0] + px,
                c->pixelOffsets[i][1] + py, mask);
        }
        py2 = c->secondStepA[o2][1] * *c->tileHeight3 + c->secondStepB[o2][1] * *c->tileHeight2
            + py + *c->tileHeight3;
        for (int32_t i = 0, n = c->partSizes[*c->secondSize]; i < n; ++i) {
            const int32_t t = second + c->tileOffsets[o2][i];
            const uint32_t mask = TileOccupied(c, t) || c->walkerIds[t] != 0 || red
                ? MaskRed : MaskOk;
            o->drawMasked(o->userData, *c->arrowImage, c->pixelOffsets[i][0] + px2,
                py2 - *c->tileHeight3 + c->pixelOffsets[i][1], mask);
        }
        return;
    }
    py2 = c->secondStepB[o2][1] * *c->tileHeight2
        + (c->secondStepA[o2][1] - 1) * *c->tileHeight3 + py + *c->tileHeight3;
    *c->drawMask = (uint16_t)MaskOk;
    if (*c->orientation != 0 && *c->orientation != OrientationLeft) {
        o->drawImage(o->userData, *c->baseImage + 1, px2, py2);
        o->drawTop(o->userData, *c->baseImage + 1, px2, py2);
        o->drawImage(o->userData, *c->baseImage, px, py);
        o->drawTop(o->userData, *c->baseImage, px, py);
        DrawVariant(c, o, px, py);
    } else {
        o->drawImage(o->userData, *c->baseImage, px, py);
        o->drawTop(o->userData, *c->baseImage, px, py);
        DrawVariant(c, o, px, py);
        o->drawImage(o->userData, *c->baseImage + 1, px2, py2);
        o->drawTop(o->userData, *c->baseImage + 1, px2, py2);
    }
    *c->drawMask = 0;
}
