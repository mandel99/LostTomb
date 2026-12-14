/* Three-part building construction ghost. */
#include "rendering/TripleBuildingGhost.h"
#include "map/TerrainFlags.h"

#include <stddef.h>
#include <string.h>
#include "scenario/PlayerRecord.h"

#define MaskOk 0x1fe3u
#define MaskRed 0xfffff863u

static int Occupied(const TripleGhostContext *c, const TripleGhostOperations *o,
    int32_t t)
{
    const uint32_t terrain = c->terrain[t];
    return o->outsideMap(o->userData, t % 0xe4, t / 0xe4, 3) != 0 || (terrain & TerrainMaskNotClear) != 0;
}

static void DrawBoth(const TripleGhostOperations *o, int32_t image, int32_t x, int32_t y)
{
    o->drawImage(o->userData, image, x, y);
    o->drawTop(o->userData, image, x, y);
}

static void Markers(const TripleGhostContext *c, const TripleGhostOperations *o,
    int32_t origin, int32_t o2, int32_t x, int32_t baseY, int red)
{
    for (int32_t i = 0; i < *c->partSize; ++i) {
        const int32_t t = origin + c->tileOffsets[o2][i];
        const uint32_t mask = Occupied(c, o, t) || red ? MaskRed : MaskOk;
        o->drawMasked(o->userData, *c->arrowImage, c->pixelOffsets[i][0] + x,
            c->pixelOffsets[i][1] - *c->tileHeight3 + baseY, mask);
    }
}

void TripleBuildingGhostDraw(const TripleGhostContext *c,
    const TripleGhostOperations *o)
{
    const ScenarioPlayerRuntime *p = (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
    const int32_t o2 = *c->orientation / 2;
    const int32_t tw2 = *c->tileWidth2, th2 = *c->tileHeight2;
    const int32_t tw3 = *c->tileWidth3, th3 = *c->tileHeight3;
    const int32_t origins[3] = {
        *c->tile, c->secondOffset[o2] + *c->tile, c->thirdOffset[o2] + *c->tile
    };
    int32_t px = 0, py = 0, low, red = 0, blocked = 0, treasury;
    int16_t busy;

    o->tileToPixel(o->userData, *c->tileX, *c->tileY, &px, &py);
    low = py + th3;
    busy = p->sphinxStage;
    treasury = p->treasury;
    if (busy != 0) {
        red = blocked = 1;
    }
    if (treasury < -4999) {
        red = blocked = 1;
    }
    for (int32_t part = 0; part < 3; ++part) {
        for (int32_t i = 0; i < *c->partSize; ++i) {
            if (Occupied(c, o, origins[part] + c->tileOffsets[o2][i])) {
                blocked = 1;
            }
        }
    }
    if (blocked) {
        Markers(c, o, origins[0], o2, px, low, red);
        Markers(c, o, origins[1], o2,
            c->tilesA[o2][0] * tw3 + c->stepA[o2][0] * tw2 + c->extraA[o2] + px,
            c->tilesA[o2][1] * th3 + low + c->stepA[o2][1] * th2, red);
        Markers(c, o, origins[2], o2,
            c->tilesB[o2][0] * tw3 + c->stepB[o2][0] * tw2 + c->extraB[o2] + px,
            c->tilesB[o2][1] * th3 + low + c->stepB[o2][1] * th2, red);
        return;
    }
    *c->drawMask = (uint16_t)MaskOk;
    {
        int32_t x1, y1, x2, y2, x3, y3, last;
        if (o2 == 0 || o2 == 2) {
            const int32_t first = o2 == 0 ? *c->imageA : *c->imageC;
            last = (o2 == 0 ? *c->imageC : *c->imageA) + 1;
            x1 = px;
            y1 = low - th3;
            DrawBoth(o, first + 1, x1, y1);
            x2 = c->stepA[o2][0] * tw2 + c->extraA[o2] + c->tilesA[o2][0] * tw3 + x1;
            y2 = c->stepA[o2][1] * th2 + y1 + (c->tilesA[o2][1] - 1) * th3;
            DrawBoth(o, *c->imageB + 1, x2, y2);
            x3 = c->stepB[o2][0] * tw2 + c->extraB[o2] + c->tilesB[o2][0] * tw3 + x2;
            y3 = c->stepB[o2][1] * th2 + y2 + (c->tilesB[o2][1] - 1) * th3;
            o->drawImage(o->userData, last, x3, y3);
        } else if (o2 == 3) {
            x1 = px;
            y1 = low - th3;
            DrawBoth(o, *c->imageA, x1, y1);
            x2 = c->stepA[3][0] * tw2 + c->extraA[3] + c->tilesA[3][0] * tw3 - 1 + x1;
            y2 = c->stepA[3][1] * th2 + y1 + (c->tilesA[3][1] - 1) * th3;
            DrawBoth(o, *c->imageB, x2, y2);
            x3 = c->stepB[3][0] * tw2 + c->extraB[3] + c->tilesB[3][0] * tw3 - 2 + x2;
            y3 = c->stepB[3][1] * th2 + y2 + (c->tilesB[3][1] - 1) * th3;
            last = *c->imageC;
            o->drawImage(o->userData, last, x3, y3);
        } else {
            x1 = c->tilesB[o2][0] * tw3 + c->stepB[o2][0] * tw2 + c->extraB[o2] + px;
            y1 = c->stepB[o2][1] * th2 + low + (c->tilesB[o2][1] - 1) * th3;
            DrawBoth(o, *c->imageA, x1, y1);
            x2 = c->tilesA[o2][0] * tw3 + c->stepA[o2][0] * tw2 + c->extraA[o2] + x1;
            y2 = c->stepA[o2][1] * th2 + y1 + (c->tilesA[o2][1] - 1) * th3;
            DrawBoth(o, *c->imageB, x2, y2);
            x3 = x2;
            y3 = y2 - th3;
            last = *c->imageC;
            o->drawImage(o->userData, last, x3, y3);
        }
        o->drawTop(o->userData, last, x3, y3);
    }
    *c->drawMask = 0;
}
