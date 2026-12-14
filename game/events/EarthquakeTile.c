/* One earthquake step on a tile. */
#include "events/EarthquakeTile.h"
#include "building/BuildingStateIds.h"

void EarthquakeBreakTile(const EarthquakeTileState *s,
    const EarthquakeTileOperations *o, int32_t x, int32_t y)
{
    const int32_t tile = *s->gridStart + y * 0xe4 + x;
    const int32_t building = s->buildingIds[tile];

    if (building != 0) {
        o->destroyByFire(o->userData, building, 0);
        o->destroyLinked(o->userData, building, 1);
        o->sound(o->userData, 0x11);
    }
    if (s->buildingIds[tile] != 0) {
        s->buildings[s->buildingIds[tile]].state = BuildingStateDeletedByGame;
    }
    s->terrain[tile] = 0;
    o->setFaultImage(o->userData, x, y, 1);
    o->refreshGardens(o->userData);
    o->refreshRoads(o->userData);
    o->refreshPaved(o->userData, 0, 0, *s->mapWidth - 1, *s->mapHeight - 1, 1);
    o->routingCitizen(o->userData, x - 1, y - 1, x + 1, y + 1, 1);
    o->routingNoncitizen(o->userData, x - 1, y - 1, x + 1, y + 1);
    o->routingWalls(o->userData);
    o->spawnDust(o->userData, x, y, 1, 1);
}
