#include "walker/StandardBearerLive.h"
#include <stddef.h>
#include <string.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(offsetof(WalkerQueryRecord,x)==0x14 &&
    offsetof(WalkerQueryRecord,crossCountryX)==0x4A &&
    offsetof(WalkerQueryRecord,formationIndex)==0x60 &&
    offsetof(WalkerQueryRecord,cartImageId)==0x180, "standard bearer walker fields");
_Static_assert(sizeof(NativeLegionRecord)==0x90 &&
    offsetof(NativeLegionRecord,deploymentBlocked)==0x03 &&
    offsetof(NativeLegionRecord,strengthClass)==0x04 &&
    offsetof(NativeLegionRecord,morale)==0x2C &&
    offsetof(NativeLegionRecord,orderX)==0x32 &&
    offsetof(NativeLegionRecord,homeX)==0x36 &&
    offsetof(NativeLegionRecord,layoutActive05a)==0x5A, "standard bearer formation fields");

enum { FlagFrames = 16, MapRowStride = 228, TileSubdivision = 15, TileCentre = 7,
    FollowedWalkerOffset = 0x84, KindInfantry = 12, KindArchers = 13 };

static void PlaceAtTile(const StandardBearerLive *c, WalkerQueryRecord *w,
    int16_t x, int16_t y)
{
    w->x = x;
    w->y = y;
    w->gridOffset = *c->gridStart + w->x + w->y * MapRowStride;
    w->crossCountryX = (int16_t)(w->x * TileSubdivision + TileCentre);
    w->crossCountryY = (int16_t)(w->y * TileSubdivision + TileCentre);
}

void WalkerStandardBearerActionLive(const StandardBearerLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const NativeLegionRecord *f = &c->formations[w->formationIndex];
    int32_t followed;
    int16_t pole;
    w->terrainUsage = TerrainUsageAny;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= FlagFrames) w->animationFrame = 0;
    c->detachTile(c->userData, id);
    id = *c->currentWalker;
    w = &c->walkers[id];
    memcpy(&followed, (const uint8_t *)f + FollowedWalkerOffset, sizeof followed);
    if (f->deploymentBlocked != 0) {
        PlaceAtTile(c, w, f->homeX, f->homeY);
    } else if (followed != 0) {
        /* Carried by the walker the formation follows: copy its position. */
        const WalkerQueryRecord *l = &c->walkers[followed];
        w->x = l->x;
        w->y = l->y;
        w->gridOffset = *c->gridStart + w->x + w->y * MapRowStride;
        w->crossCountryX = l->crossCountryX;
        w->crossCountryY = l->crossCountryY;
        w->progressOnTile = l->progressOnTile;
        w->direction = l->direction;
    } else {
        PlaceAtTile(c, w, f->orderX, f->orderY);
    }
    c->attachTile(c->userData, id);
    w = &c->walkers[*c->currentWalker];
    w->imageId = *c->flagImage - f->morale / 5 + 20;
    if (f->strengthClass == KindInfantry) pole = 0;
    else if (f->strengthClass == KindArchers) pole = 18;
    else pole = 9;
    if (f->layoutActive05a == 0)
        w->cartImageId = *c->poleImage + pole + (w->animationFrame >> 1);
    else
        w->cartImageId = *c->poleImage + pole + 8;
}
