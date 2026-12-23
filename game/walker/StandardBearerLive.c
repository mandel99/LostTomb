#include "walker/StandardBearerLive.h"
#include <stddef.h>
#include <string.h>
#include "walker/WalkerTypeIds.h"
#include "walker/TerrainUsageIds.h"
#include "military/FormationRecord.h"
_Static_assert(offsetof(WalkerRecord,x)==0x14 &&
    offsetof(WalkerRecord,crossCountryX)==0x4A &&
    offsetof(WalkerRecord,formationIndex)==0x60 &&
    offsetof(WalkerRecord,cartImageId)==0x180, "standard bearer walker fields");

_Static_assert(offsetof(FormationRecord,shipWalkerId)==0x84, "formation ship walker");

enum { FlagFrames = 16, MapRowStride = 228, TileSubdivision = 15, TileCentre = 7 };

static void PlaceAtTile(const StandardBearerLive *c, WalkerRecord *w,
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
    WalkerRecord *w = &c->walkers[id];
    const FormationRecord *f = &c->formations[w->formationIndex];
    int32_t followed;
    int16_t pole;
    w->terrainUsage = TerrainUsageAny;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= FlagFrames) w->animationFrame = 0;
    c->detachTile(c->userData, id);
    id = *c->currentWalker;
    w = &c->walkers[id];
    followed = f->shipWalkerId;
    if (f->isAtFort != 0) {
        PlaceAtTile(c, w, f->homeX, f->homeY);
    } else if (followed != 0) {
        /* Carried by the walker the formation follows: copy its position. */
        const WalkerRecord *l = &c->walkers[followed];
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
    if (f->walkerType == Infantry) pole = 0;
    else if (f->walkerType == Charioteer) pole = 18;
    else pole = 9;
    if (f->allMembersInPlace == 0)
        w->cartImageId = *c->poleImage + pole + (w->animationFrame >> 1);
    else
        w->cartImageId = *c->poleImage + pole + 8;
}
