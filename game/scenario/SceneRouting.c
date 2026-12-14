#include "map/TerrainFlags.h"
#include "scenario/SceneRouting.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"

#include <string.h>
#include "map/OrientationIds.h"

enum { RoutingCells = 0xcb10, RoutingGridWidth = 228 };

/* Complete typed zero-callee C translation of Pharaoh.exe 0x00517690. */
void MapRoutingUpdateWaterRect(const SceneRouting *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    const SavedGameGeometry *const g = c->geometry;
    const uint32_t *const terrain = c->terrain;
    const uint8_t *const tileDirection = c->tileDirection;
    uint8_t *const waterRouting = c->water;
    const int32_t mapWidth = g->width, mapHeight = g->height;
    static const int32_t neighbors[8] = {
        -228, -227, 1, 229, 228, 227, -1, -229
    };
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= mapWidth) x2 = mapWidth - 1;
    if (y2 >= mapHeight) y2 = mapHeight - 1;

    /* The native starts at origin+y1*228+x1 and then advances each row by
       width+gridBorder (0x00BCA2DC). */
    int32_t row = g->gridStart + y1 * RoutingGridWidth + x1;
    for (int32_t y = y1; y <= y2; ++y, row += mapWidth + g->gridBorder) {
        int32_t tile = row;
        for (int32_t x = x1; x <= x2; ++x, ++tile) {
            uint8_t value;
            const uint32_t flags = terrain[tile];
            if ((flags & TerrainFlagWater) == 0) {
                value = 0xfcu;
            } else if ((flags & TerrainFlagOutsideMap) != 0) {
                value = 0xffu;
            } else {
                int32_t neighbor;
                for (neighbor = 0; neighbor < 8; ++neighbor)
                    if ((terrain[tile + neighbors[neighbor]] & TerrainFlagWater) == 0)
                        break;
                if (neighbor < 8) value = 0xffu;
                else if (y < 1 || x < 1 || y > mapHeight - 2 ||
                         x > mapWidth - 2) value = 0xfeu;
                else if (tileDirection[tile] == 13u) value = 0xffu;
                else if (tileDirection[tile] == 5u ||
                         tileDirection[tile] == 2u) value = 0xfdu;
                else value = 0;
            }
            waterRouting[tile] = value;
        }
    }
}

static int32_t NoncitizenBlockedBuildingType(int32_t type)
{
    switch (type) {
        case NativeHut: case NativeMeeting: case NativeCrops: case BurningRuin: case FerryLanding:
        case Pyramid: case SmallObelisk: case LargeObelisk: case Sphinx: case SunTemple:
        case PyramidEntryTile: case Mausoleum: case AlexandriaLibrary: case Caesareum: case Lighthouse:
        case SmallRoyalTomb: case AbuSimbel: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb:
            return 1;
        default:
            return 0;
    }
}

static uint8_t NoncitizenRoutingValue(uint32_t flags,
    const int16_t *buildingIds, const BuildingRecord *buildings,
    int32_t tile)
{
    if ((flags & 0x80000u) != 0 || (flags & 0x10004u) == 0x10004u)
        return 0xffu;
    if ((flags & 0x8000u) != 0) return 4;
    if ((flags & 0x40u) != 0 || (flags & 0x40000000u) != 0) return 0;
    if ((flags & 0x20u) != 0) return 0;
    if ((flags & 0x400u) != 0) return 2;
    if ((flags & 8u) != 0) {
        const int32_t type = buildings[buildingIds[tile]].buildingType;
        if (type == StorageYard) return 1;
        if (type == GatehouseUp) return 4;
        if (NoncitizenBlockedBuildingType(type)) return 0xffu;
        if (type == Fort) return 5;
        if (type == FortGround) return 0;
        return 1;
    }
    if ((flags & 0x100u) != 0) return 0;
    if ((flags & 0x4000u) != 0) return 3;
    if ((flags & 0x2040011u) != 0) return 0;
    if ((flags & 0x1000u) != 0) return 0;
    return (flags & 0xeefed77fu) != 0 ? 0xffu : 0;
}

/* Complete typed zero-callee C translation of Pharaoh.exe 0x005173A0. */
void MapRoutingUpdateLandNoncitizenRect(
    const SceneRouting *c, int32_t x1, int32_t y1, int32_t x2,
    int32_t y2)
{
    const SavedGameGeometry *const g = c->geometry;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= g->width) x2 = g->width - 1;
    if (y2 >= g->height) y2 = g->height - 1;
    /* Rows advance by width+gridBorder, as in the water rect. */
    int32_t row = g->gridStart + y1 * RoutingGridWidth + x1;
    for (int32_t y = y1; y <= y2; ++y, row += g->width + g->gridBorder) {
        int32_t tile = row;
        for (int32_t x = x1; x <= x2; ++x, ++tile)
            c->noncitizen[tile] = NoncitizenRoutingValue(
                c->terrain[tile], c->buildingIds, c->buildings, tile);
    }
}

/* Reused completed MapCommitConnect C; native00516F90. */
void MapRoutingUpdateCitizenRect(SceneRouting *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t updateLinks)
{
    const SavedGameGeometry *const g = c->geometry;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= g->width) x2 = g->width - 1;
    if (y2 >= g->height) y2 = g->height - 1;
    for (int32_t y = y1; y <= y2; ++y) {
        int32_t tile = g->gridStart + y * 228 + x1;
        for (int32_t x = x1; x <= x2; ++x, ++tile) {
            uint32_t flags = c->terrain[tile];
            uint8_t cost;
            if (updateLinks != 0 && (flags & (TerrainFlagWater|TerrainFlagRoad|TerrainFlagFloodplain)) == (TerrainFlagWater|TerrainFlagRoad) &&
                c->tileDirection[tile] == 0) {
                flags &= ~TerrainFlagRoad;
                c->terrain[tile] = flags;
            }
            if ((flags & TerrainFlagOutsideMap) != 0 ||
                (flags & (TerrainFlagWater|TerrainFlagFloodplain)) == (TerrainFlagWater|TerrainFlagFloodplain)) cost = 0xff;
            else if ((flags & (TerrainFlagRoad|TerrainFlagMonumentFloor)) != 0) cost = 0;
            else if ((flags & TerrainFlagAccessRamp) != 0) cost = 2;
            else if ((flags & TerrainFlagMonumentSite) != 0) cost = 5;
            else if ((flags & (TerrainFlagBuilding|TerrainFlagGatehouse)) != 0) {
                const int32_t id = c->buildingIds[tile];
                if (id == 0) {
                    c->terrain[tile] = flags & ~TerrainFlagBuilding;
                    c->noncitizen[tile] = 4;
                    c->images[tile] = (c->random[tile] & 7u) +
                        *c->clearedBuildingImage;
                    c->edges[tile] = 0x40;
                    c->footprints[tile] &= 0xf0;
                    ++*c->buildingsWithoutIdCleared;
                    continue; /* Native leaves this citizen cell untouched. */
                }
                const BuildingRecord *const b = &c->buildings[id];
                switch (b->buildingType) {
                case Roadblock: case PyramidEntryTile: case FerryLanding: cost = 0; break;
                case FortGround: cost = 6; break;
                case FestivalSquare: cost = 4; break;
                case WaterLift:
                    cost = ((uint32_t)b->orientation -
                        (uint32_t)(*c->mapOrientation / 2)) & 1u ?
                        0xfc : 0xfa;
                    break;
                default: cost = 0xff; break;
                }
            } else if ((flags & TerrainFlagCanal) != 0) cost = 4;
            else if (c->floodTiles[tile] != NULL &&
                     c->floodTiles[tile]->isFloodplain == 0) {
                const uint32_t image = c->images[tile] - *c->floodImageBase;
                if ((int32_t)image < 48) cost = 4;
                else if (image == 52 || image == 48 || image == 54 || image == 50)
                    cost = 0xfb;
                else cost = 0xff;
            } else if ((flags & (TerrainFlagTree|TerrainFlagShrub|TerrainFlagFloodplain|TerrainFlagMarshland|TerrainFlagDune)) != 0) cost = 4;
            else if ((flags & TerrainFlagRubble) != 0) cost = 2;
            else cost = (flags & TerrainMaskNotClearOrFloodplain) != 0 ? 0xff : 4;
            c->citizen[tile] = cost;
        }
    }
    if (updateLinks != 0) {
        for (int32_t id = 0; id < BuildingRecordCount; ++id) {
            const BuildingRecord *const b = &c->buildings[id];
            if (b->buildingType != FerryLanding || (b->state != BuildingStateInUse && b->state != BuildingStateCreated))
                continue;
            if (b->numWorkers != 0 &&
                c->buildings[b->linkedFerryBuildingId].numWorkers > 0) {
                c->updateFerryTiles(c->ferryUserData, id, 1, 1);
            } else {
                c->updateFerryTiles(c->ferryUserData, id, 1, 3);
                c->detachFerry(c->ferryUserData, id);
            }
        }
    }
}

void MapRoutingInitializeCitizen(SceneRouting *c)
{
    memset(c->citizen, 0xff, RoutingCells);
    MapRoutingUpdateCitizenRect(c, 0, 0,
        c->geometry->width - 1, c->geometry->height - 1, 1);
}

void MapRoutingInitializeNoncitizen(SceneRouting *c)
{
    const SavedGameGeometry *const g = c->geometry;
    memset(c->noncitizen, 0xff, RoutingCells);
    MapRoutingUpdateLandNoncitizenRect(c,0,0,g->width - 1,g->height - 1);
}

void MapRoutingInitializeWater(SceneRouting *c)
{
    const SavedGameGeometry *const g = c->geometry;
    memset(c->water, 0xff, RoutingCells);
    MapRoutingUpdateWaterRect(c, 0, 0, g->width - 1,
        g->height - 1);
}

/* Reused complete RestoreRebuildAccessMapResult algorithm; native005178E0.
 * The native consumers discard EAX, so the C contract is void. */
void MapRoutingInitializeWalls(SceneRouting *c)
{
    static const int32_t neighbors[4][3] = {
        {228, 229, 1}, {228, 227, -1}, {-228, -229, -1}, {-228, -227, 1}
    };
    const SavedGameGeometry *const g = c->geometry;
    memset(c->walls, 0xff, RoutingCells);
    const int32_t orientation = *c->cityOrientation;
    int32_t tile = g->gridStart;
    for (int32_t y = 0; y < g->height; ++y) {
        for (int32_t x = 0; x < g->width; ++x, ++tile) {
            const uint32_t flags = c->terrain[tile];
            uint8_t value = 0xff;
            if ((flags & TerrainFlagWall) != 0) {
                if (orientation == OrientationTop || orientation == OrientationRight ||
                    orientation == OrientationBottom || orientation == OrientationLeft) {
                    int32_t count = 0;
                    for (int32_t n = 0; n < 3; ++n)
                        count += (c->terrain[tile + neighbors[orientation / 2][n]] &
                            0xc000u) != 0;
                    if (count == 3) value = 0;
                }
            } else if ((flags & TerrainFlagGatehouse) != 0) value = 0;
            c->walls[tile] = value;
        }
        tile += g->gridBorder;
    }
}

static void InitializeCitizen(void *c) { MapRoutingInitializeCitizen(c); }
static void Noncitizen(void *c) { MapRoutingInitializeNoncitizen(c); }
static void Water(void *c) { MapRoutingInitializeWater(c); }
static void Walls(void *c) { MapRoutingInitializeWalls(c); }

void SavedGameBindRouteSteps(
    SavedGameInitializeOperations *ops, SceneRouting *c)
{
    ops->step[InitWaterRoutes] = (SavedGameStepBinding){c, Water};
    ops->step[InitCitizenRoutes] = (SavedGameStepBinding){c, InitializeCitizen};
    ops->step[InitNoncitizenRoutes] = (SavedGameStepBinding){c, Noncitizen};
    ops->step[InitWallRoutes] = (SavedGameStepBinding){c, Walls};
}
