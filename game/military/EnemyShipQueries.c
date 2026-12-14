#include "military/EnemyShipQueries.h"
#include "walker/WalkerRecord.h"

/* Grid step to the tile ahead of a ship facing each direction (0x004A5C10). */
static const int32_t ramTileAhead[8] = {
    -ShipGridStride, -ShipGridStride + 1, 1, ShipGridStride + 1,
    ShipGridStride, ShipGridStride - 1, -1, -ShipGridStride - 1
};

/* Complete C translation of Pharaoh.exe 0x004A4850. The out values start as
   the native's reused argument slots (walker id and first y step). */
void EnemyShipPickEscapePoint(const EnemyShipContext *c,
    int32_t *x, int32_t *y, int32_t dx0, int32_t dy0, int32_t dx1, int32_t dy1,
    int32_t dx2, int32_t dy2, int32_t walkerId)
{
    const WalkerRecord *s = &c->walkers[walkerId];
    int32_t outX = walkerId, outY = dy0, best = 0, distance;
    distance = c->waterFarthestOnLine(c->userData, s->x, s->y, s->x + dx0, s->y + dy0, &outX, &outY);
    if (distance >= 0) { *x = outX; *y = outY; best = distance; }
    distance = c->waterFarthestOnLine(c->userData, s->x, s->y, s->x + dx1, s->y + dy1, &outX, &outY);
    if (distance >= best) { *x = outX; *y = outY; best = distance; }
    distance = c->waterFarthestOnLine(c->userData, s->x, s->y, s->x + dx2, s->y + dy2, &outX, &outY);
    if (distance >= best) { *x = outX; *y = outY; }
    c->waterFindFreeTile(c->userData, x, y);
}

/* Complete C translation of Pharaoh.exe 0x004A5880. */
void EnemyShipPlayRamSound(const EnemyShipContext *c, int32_t divisor)
{
    if ((uint32_t)(divisor - 1) < RamDivisorMaximum)
        c->playSound(c->userData, RamSoundFirst - 1 + divisor);
}

/* Complete C translation of Pharaoh.exe 0x004A59C0. */
__declspec(noinline) int32_t EnemyShipFindShipAt(const EnemyShipContext *c,
    int32_t gridOffset, int32_t excluded)
{
    int32_t id = c->walkerGrid[gridOffset];
    while (id != 0) {
        if (id != excluded) {
            const uint8_t type = c->walkers[id].type;
            if (type == Transport || type == Warship ||
                type == FishingBoat)
                return id;
        }
        id = c->walkers[id].nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004A5C10. */
int32_t EnemyShipFindRamTarget(const EnemyShipContext *c, int32_t walkerId)
{
    const WalkerRecord *s = &c->walkers[walkerId];
    const int32_t grid = *c->gridOrigin + s->x + s->y * ShipGridStride;
    const int32_t direction = (int8_t)s->direction;
    int32_t id;
    if ((uint32_t)direction > 7)
        return 0;
    id = EnemyShipFindShipAt(c, grid, walkerId);
    if (id != 0)
        return id;
    return EnemyShipFindShipAt(c, grid + ramTileAhead[direction], walkerId);
}

/* Complete C translation of Pharaoh.exe 0x004A5560. */
int32_t ShipFindClosest(const EnemyShipContext *c,
    int32_t walkerId, int32_t size, int32_t any)
{
    const WalkerRecord *s = &c->walkers[walkerId];
    int32_t bestId = 0, bestDistance = 500000;
    int32_t row = *c->gridOrigin + s->x + s->y * ShipGridStride -
        (size / 2) * (ShipGridStride + 1);
    for (int32_t dy = size; dy > 0; --dy, row += ShipGridStride) {
        int32_t gridOffset = row;
        for (int32_t dx = size; dx > 0; --dx, ++gridOffset) {
            const int32_t id = any != 0 ?
                EnemyShipFindShipAt(c, gridOffset, walkerId) :
                c->warshipFindTargetAt(c->userData, gridOffset, walkerId);
            if (id != 0) {
                const WalkerRecord *other = &c->walkers[id];
                const uint32_t deltaX = (uint32_t)(other->x - s->x);
                const uint32_t deltaY = (uint32_t)(other->y - s->y);
                const int32_t distance = (int32_t)(deltaX * deltaX + deltaY * deltaY);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    bestId = id;
                }
            }
        }
    }
    return bestId;
}

/* Complete C translation of Pharaoh.exe 0x004AECE0. */
void EnemyShipRerouteTick(const EnemyShipContext *c)
{
    const int32_t id = *c->currentWalkerId;
    WalkerRecord *s = &c->walkers[id];
    if (++s->shipRerouteTicks >= ShipRerouteTicks) {
        s->shipRerouteTicks = 0;
        c->removeRoute(c->userData, id);
    }
}

/* Complete C translation of Pharaoh.exe 0x004AEAB0. */
uint8_t EnemyShipLandingWaterTile(const EnemyShipContext *c,
    int32_t *x, int32_t *y)
{
    for (int32_t index = 0; index < 3; ++index) {
        if (c->landingX[index] != -1 && c->landingY[index] != -1) {
            *x = c->landingX[index];
            *y = c->landingY[index];
            c->waterFindFreeTile(c->userData, x, y);
            return 1;
        }
    }
    return 0;
}
