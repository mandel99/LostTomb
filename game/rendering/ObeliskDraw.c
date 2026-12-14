#include "rendering/ObeliskDraw.h"
#include "building/BuildingTypeIds.h"

static int32_t AddI32(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }

/* Complete three-endpoint C translation of Pharaoh.exe 0x004E5E90. */
void ObeliskDrawOverlay(const ObeliskDrawContext *c,
    int32_t buildingId, int32_t x, int32_t y)
{
    const int32_t small = c->buildings[buildingId].buildingType == SmallObelisk;
    const MonumentWorkSpotBinding *spots =
        small ? c->smallSpots : c->largeSpots;
    const int32_t spotCount = small ? 10 : 18;
    const int32_t width = small ? 1 : 6;
    int32_t amount = 0;
    int32_t dx = small ? 90 : 152;
    int32_t dy = small ? 18 : 14;
    /* Obelisk construction progress shares the native byte at +0x55. */
    const uint8_t progress = c->buildings[buildingId].pyramidWorkPhase;
    float drawn = 0.0f;
    float step = small ? 25.0f : 12.5f;

    if (progress >= 100) return;
    if (progress >= 66) amount = (100 - progress) * 3;
    else if (progress >= 33) amount = progress * 3 - 99;
    if (progress >= 33 && amount > 100) amount = 100;
    x = AddI32(x, dx);
    y = AddI32(y, dy);
    for (int32_t count = 0; drawn < (float)amount; ++count) {
        int32_t column = (count & 1) != 0 ? width : -60 - width;
        c->operations->drawImage(c->operations->userData,
            c->groundImageFirst, AddI32(x, column),
            AddI32(y, -((count / 2 + 1) * 60) - width / 2));
        drawn += step;
    }
    for (int32_t i = 0; i < spotCount; ++i) {
        int32_t frameX, frameY, image;
        MonumentSpotGetDrawInfo(c->spotDraw, spots[i].spot,
            &frameX, &frameY, &image);
        if (image != 0)
            c->operations->drawImage(c->operations->userData, image,
                AddI32(x, frameX), AddI32(y, frameY));
    }
}
