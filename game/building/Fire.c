/* Fire, collapse and rubble branch of the city tick (0x00468B70 / 0x00469730). */
#include "core/OriginalBugFixes.h"
#include "building/Lifecycle.h"
#include "population/HouseFreezeIds.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerTypeIds.h"

#include "walker/CrossCountrySetup.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

static CityRecord *CurrentCity(const LifecycleContext *c)
{
    return &c->cities[*c->currentPlayer];
}

static const BuildingRecord *Records(const LifecycleContext *c)
{
    return c->buildings;
}

static uint32_t RubbleImage(const LifecycleContext *c, int32_t buildingId)
{
    const uint32_t base = *c->rubbleImageBase;
    switch (c->grids.random[c->buildings[buildingId].gridOffset] & 3) {
    case 0: return base;
    case 1: return base + 9;
    case 2: return base + 0x12;
    default: return base + 0x1b;
    }
}

static void MarkRubble(BuildingRecord *b)
{
    b->ruinTimer = (uint16_t)((b->spawnWaitRandom & 7) + 1);
    b->walkerId4 = 0;
    b->isFireProof = 1;
}

/* Allocate one rubble tile; image 0 selects the random rubble variant. */
static int32_t AddRubbleTile(LifecycleContext *c, int32_t x, int32_t y, uint32_t image)
{
    const int32_t id = BuildingAllocate(c->allocation, *c->currentPlayer, BurningRuin, x, y, 0, 0);
    const BuildingRecord *b = &c->buildings[id];
    MapPlaceSurfaceSquare(c->surface, (uint16_t)id, b->x, b->y, 1, 1,
        image ? image : RubbleImage(c, id), TerrainFlagBuilding);
    return id;
}

/* 0x0047C2B0: clear the tiles of a rectangle still owned by buildingId. */
__declspec(noinline) void MapClearBuildingRect(LifecycleContext *c, int32_t buildingId,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    const LifecycleGrids *g = &c->grids;
    int32_t rowBase;

    if (x < 0 || y < 0 || *c->mapWidth <= x - 1 + width || y - 1 + height >= *c->mapHeight) {
        *c->tilesOutOfRange = 1;
        return;
    }
    rowBase = *g->gridStart + y * 0xe4;
    for (int32_t row = 0; row < height; ++row) {
        for (int32_t column = 0; column < width; ++column) {
            const int32_t tile = c->tileRows[row].offsets[column][0] + rowBase + x;
            uint32_t terrain;
            if (g->buildingIds[tile] != buildingId) {
                continue;
            }
            if (buildingId != 0 && c->buildings[buildingId].buildingType != BurningRuin) {
                g->buildingTypes[tile] = (uint8_t)c->buildings[buildingId].buildingType;
            }
            g->canals[tile] = 0;
            g->footprint[tile] &= 0xe0;
            terrain = g->terrain[tile];
            g->buildingIds[tile] = 0;
            g->wallValues[tile] = 0;
            g->sprites[tile] = 0;
            g->edge[tile] = 0x40;
            if ((terrain & TerrainFlagWater) == 0) {
                g->terrain[tile] = (terrain & TerrainMaskKeptOnClear) | TerrainFlagRubble;
                g->images[tile] = (uint32_t)(g->random[tile] & 7) + *c->clearedImageBase;
            } else {
                /* Fix of an original game bug: the original keeps only the water
                   bit (0x0047C3E0), so a ruin cleared under the flood took the
                   floodplain flag away from its tile. Keep both. */
                g->terrain[tile] = terrain & (OriginalBugFixes ?
                    TerrainMaskWaterFloodplain : (uint32_t)TerrainFlagWater);
                MapSetWaterImage(c->surface, column + x, row + y, 1);
            }
        }
    }
}

static void ComplexPartOrigin(const LifecycleContext *c, const BuildingRecord *b,
    int32_t selector, int32_t part, int32_t *x, int32_t *y)
{
    const LifecyclePartRect *rect = &c->partRects[part];
    if (selector == 0) {
        *x = b->x + rect->offsetB;
        *y = b->y + rect->offsetA;
    } else if (selector == 1) {
        *x = b->x + rect->offsetA;
        *y = b->y + rect->offsetB;
    } else {
        *x = b->x;
        *y = b->y;
    }
}

static int32_t ViewOrientationOf(const LifecycleContext *c, const BuildingRecord *b)
{
    const int32_t o = (int32_t)b->orientation + *c->viewOrientation;
    return o > 7 ? o - 8 : o;
}

/* 0x004C04A0: turn a four-part complex into rubble tiles. */
__declspec(noinline) void BuildingComplexToRubble(LifecycleContext *c, int32_t buildingId)
{
    BuildingRecord *b = &c->buildings[buildingId];
    int32_t o;

    *c->buildingToolPending = 0;
    b->fireRisk = 0;
    b->damageRisk = 0;
    b->resourceId = 0;
    b->distanceFromEntry = 0;
    BuildingReleaseLinks(c, buildingId);
    CityUndoGatehouseRemove(c->undo, buildingId);
    b->buildingType = BurningRuin;
    b->walkerId4 = 0;
    b->ruinTimer = (uint16_t)((b->spawnWaitRandom & 7) + 1);
    o = ViewOrientationOf(c, b);
    b->isFireProof = 1;
    b->size = 1;
    for (int32_t k = 0; k < 4; ++k) {
        const int32_t part = c->complexParts[o][k];
        int32_t px, py;
        ComplexPartOrigin(c, b, o, part, &px, &py);
        for (int32_t i = 0; i < c->partRects[part].size; ++i) {
            const int32_t id = AddRubbleTile(c, c->squareOffsets[i][0] + px,
                py + c->squareOffsets[i][1], 0);
            MarkRubble(&c->buildings[id]);
        }
    }
}

/* 0x004C03D0: native selects part offsets by the raw orientation byte. */
__declspec(noinline) void BuildingComplexClearParts(LifecycleContext *c, int32_t buildingId)
{
    const BuildingRecord *b = &c->buildings[buildingId];
    const int32_t o = ViewOrientationOf(c, b);
    for (int32_t k = 0; k < 4; ++k) {
        const int32_t part = c->complexParts[o][k];
        int32_t px, py;
        ComplexPartOrigin(c, b, b->orientation, part, &px, &py);
        MapClearBuildingRect(c, buildingId, px, py,
            c->partRects[part].size, c->partRects[part].size);
    }
}

/* 0x0046D100 */
__declspec(noinline) void BuildingDestroyByFire(LifecycleContext *c, int32_t buildingId, uint8_t origin)
{
    BuildingRecord *b = &c->buildings[buildingId];
    int waterNetwork, smallHouse;
    int32_t area;
    int16_t type;

    if (b->buildingType == GatehouseUp) {
        BuildingComplexToRubble(c, buildingId);
        return;
    }
    b->fireRisk = 0;
    b->damageRisk = 0;
    *c->buildingToolPending = 0;
    if (b->houseSize != 0 && b->housePopulation != 0) {
        CityPopulationRemovePeople(c, (int32_t)*c->currentPlayer, b->housePopulation);
    }
    b->housePopulation = 0;
    b->houseSize = 0;
    b->resourceId = 0;
    b->distanceFromEntry = 0;
    BuildingReleaseLinks(c, buildingId);
    type = b->buildingType;
    if (type == Booth || type == Bandstand || type == Pavilion || type == FestivalSquare) {
        const int32_t main = BuildingMainPartId(Records(c), buildingId);
        if (main > 0 && main == buildingId) {
            CityUndoVenueRemove(c->undo, main, c->buildings[main].buildingType);
        }
    }
    type = b->buildingType;
    waterNetwork = type == Dock || type == FishingWharf || type == Shipwright || type == TransportWharf ||
        type == WarshipWharf || type == DockUp;
    /* houseSize was cleared above, so this native small-house test is always false. */
    smallHouse = b->houseSize != 0 && b->subtype <= 1;
    switch (b->size) {
    case 2: area = 4; break;
    case 3: area = 9; break;
    case 4: area = 16; break;
    case 5: area = 25; break;
    case 6: area = 36; break;
    default: area = 0; break;
    }
    MapClearBuildingTiles(c->tiles, buildingId, b->x, b->y);
    if ((c->grids.terrain[b->gridOffset] & TerrainFlagWater) == 0) {
        b->buildingType = BurningRuin;
        MarkRubble(b);
        b->size = 1;
        b->ruinHasPlague = origin;
        MapPlaceSurfaceSquare(c->surface, (uint16_t)buildingId, b->x, b->y, 1, 1,
            smallHouse ? *c->houseRubbleImageBase : RubbleImage(c, buildingId), TerrainFlagBuilding);
    } else {
        b->state = BuildingStateDeletedByGame;
    }
    for (int32_t i = 1; i < area; ++i) {
        const int32_t px = c->squareOffsets[i][0] + b->x;
        const int32_t py = b->y + c->squareOffsets[i][1];
        if ((c->grids.terrain[*c->grids.gridStart + py * 0xe4 + px] & TerrainFlagWater) == 0) {
            const int32_t id = AddRubbleTile(c, px, py,
                smallHouse ? *c->houseRubbleImageBase : 0);
            MarkRubble(&c->buildings[id]);
            c->buildings[id].ruinHasPlague = origin;
        }
    }
    if (waterNetwork) {
        MapRoutingInitializeWater(c->routing);
    }
}

static void DestroyChainPart(LifecycleContext *c, int32_t id, int32_t burn)
{
    BuildingRecord *b = &c->buildings[id];
    if (burn == 0) {
        MapClearBuildingRect(c, id, b->x, b->y, b->size, b->size);
        b->state = BuildingStateRubble;
    } else {
        BuildingDestroyByFire(c, id, 0);
    }
}

/* 0x004695D0: walk both part chains, at most 0x20D links each. */
__declspec(noinline) void BuildingDestroyLinkedParts(LifecycleContext *c, int32_t buildingId, int32_t burn)
{
    int32_t id = buildingId;
    for (int32_t n = 0; n < 0x20d; ++n) {
        id = c->buildings[id].prevPartBuildingId;
        if (id < 1) {
            break;
        }
        DestroyChainPart(c, id, burn);
    }
    id = buildingId;
    for (int32_t n = 0; n < 0x20d; ++n) {
        id = c->buildings[id].nextPartBuildingId;
        if (id < 1) {
            return;
        }
        DestroyChainPart(c, id, burn);
    }
}

/* 0x00468B20 */
__declspec(noinline) void BuildingBurnComplex(LifecycleContext *c, int32_t buildingId)
{
    int32_t id = BuildingFollowLink(Records(c), buildingId);
    for (;;) {
        c->buildings[id].ruinTimer = 1;
        c->buildings[id].fireRisk = 1000;
        BuildingDestroyByFire(c, id, 0);
        if (c->buildings[id].nextPartBuildingId < 1) {
            break;
        }
        id = c->buildings[id].nextPartBuildingId;
    }
}

/* 0x0048C0E0: dust walkers flying out of a collapsed building. */
__declspec(noinline) void BuildingSpawnDust(LifecycleContext *c, int32_t x, int32_t y, int32_t size, uint8_t collapse)
{
    const int32_t center = c->dustCenter[size];
    const int32_t pixel = c->dustPixel[size];
    const int32_t count = collapse ? 16 : 4;

    for (int32_t i = 0; i < count; ++i) {
        const int32_t id = WalkerCreate(c->walkerCreate, (uint8_t)*c->currentPlayer,
            Explosion, center + x, y + center, WalkerDirectionTop);
        if (id != 0) {
            WalkerRecord *w = &c->walkers[id];
            w->crossCountryX = (int16_t)(w->crossCountryX + pixel);
            w->crossCountryY = (int16_t)(w->crossCountryY + pixel);
            w->destinationX = (int16_t)(w->destinationX + c->dustOffsets[i].dx);
            w->destinationY = (int16_t)(w->destinationY + c->dustOffsets[i].dy);
            WalkerCrossCountrySetup(w, w->crossCountryX,
                w->crossCountryY, pixel + w->destinationX * 15, pixel + w->destinationY * 15, 0);
            w->crossCountrySetup.speedMultiplier = c->dustFlags[i].direction;
            w->dustIsSlow = (uint32_t)(c->dustFlags[i].direction < 3);
        }
    }
    if (collapse) {
        SoundEffectRequest(c->sound, c->soundOperations, 0x11);
    }
}

static void PostDisaster(LifecycleContext *c, int32_t *cooldown, int32_t message,
    const BuildingRecord *b, int32_t *counter)
{
    if (*cooldown < 1) {
        *c->messages->ui->popup = 1;
        *cooldown = 12;
    }
    CityMessagePost(c->messages, message, (uint32_t)b->buildingType,
        (uint32_t)b->gridOffset, NULL, 0);
    ++*counter;
}

static int CanDamage(const LifecycleContext *c, int32_t id, const BuildingRecord *b)
{
    const int16_t t = b->buildingType;
    if (b->state != BuildingStateInUse || t == BurningRuin || b->ruinTimer != 0 || t == StorageRoom) {
        return 0;
    }
    if ((t == SenetHouse || t == Zoo || t == Sphinx || (t >= TempleComplexOsiris && t <= TempleComplexBast)) && b->prevPartBuildingId != 0) {
        return 0;
    }
    return BuildingFollowLink(Records(c), id) == id;
}

/* 0x00468B70: accumulate fire/damage risk; start fires and collapses. */
void BuildingUpdateRisks(LifecycleContext *c)
{
    enum { MessageGap = 0x3a99, MessageFire = 0x6f, MessageCollapse = 0x70 };
    CityRecord *city = CurrentCity(c);
    int routing = 0;
    uint32_t phase;

    city->unusedRiskTotal = 0;
    city->walkerContactCounter = 0;
    if (*c->housesFrozen == HousesFrozen) {
        return;
    }
    RandomGeneratorAdvance(c->random);
    phase = c->random->values->seed1 & 7u;
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingRecord *b = &c->buildings[id];
        const BuildingModelRecord *model;
        uint8_t seed;
        if (!CanDamage(c, id, b)) {
            continue;
        }
        model = &c->models[b->buildingType];
        seed = c->grids.random[b->gridOffset];
        b->damageRisk = (int16_t)((int16_t)model->damageRiskIncrement + b->damageRisk);
        if (b->ruinTimer != 0) { /* unreachable: the filter requires a zero timer */
            b->damageRisk = (int16_t)((int16_t)model->damageRiskIncrement * 10 + b->damageRisk);
        }
        if (b->houseSize != 0 && b->subtype < 2) {
            b->damageRisk = 0;
        }
        if ((c->grids.terrain[b->gridOffset] & TerrainFlagFloodplain) != 0) {
            b->damageRisk = 0;
        }
        if (b->damageRisk < 1000) {
            int16_t factor;
            RandomGeneratorAdvance(c->random);
            factor = (int16_t)(c->random->values->random1_15Bit % 5u + 1u);
            if ((((uint32_t)seed + (uint32_t)id) & 7u) != phase) {
                continue;
            }
            if (b->houseSize == 0) {
                if (*c->difficulty == 2 && model->fireRiskIncrement != 0) {
                    b->fireRisk = (int16_t)(b->fireRisk + 3);
                }
                b->fireRisk = (int16_t)(b->fireRisk + (int16_t)model->fireRiskIncrement * factor);
                if (model->fireRiskIncrement == 0) {
                    b->fireRisk = 0;
                }
            } else if (b->housePopulation < 1) {
                b->fireRisk = 0;
            } else {
                b->fireRisk = (int16_t)(b->fireRisk + (int16_t)model->fireRiskIncrement * factor);
            }
            if (b->fireRisk > 999) {
                const int32_t tick = *c->gameTick;
                int32_t last = *c->lastFireMessageTick;
                int16_t type;
                b->ruinTimer = 1;
                if (tick - last < MessageGap) {
                    *c->messageFlag = 0;
                } else {
                    *c->lastFireMessageTick = tick;
                    last = tick;
                }
                if (c->tutorial->flags[0] == 0) {
                    TutorialSetFlag(c->tutorial, 0);
                } else {
                    if (tick - last < MessageGap) {
                        *c->messageFlag = 0;
                    } else {
                        *c->lastFireMessageTick = tick;
                    }
                    PostDisaster(c, c->fireMessageCooldown, MessageFire, b, c->fireCount);
                }
                type = b->buildingType;
                if (type == Booth || type == Bandstand || type == Pavilion || type == FestivalSquare ||
                    (type > TempleComplexOsiris - 1 && type < TempleComplexBast + 1)) {
                    BuildingBurnComplex(c, id);
                } else {
                    b->ruinTimer = 1;
                    BuildingDestroyByFire(c, id, 0);
                    BuildingDestroyLinkedParts(c, id, 1);
                }
            }
        } else {
            const int32_t tick = *c->gameTick;
            if (tick - *c->lastCollapseMessageTick < MessageGap) {
                *c->messageFlag = 0;
            } else {
                *c->lastCollapseMessageTick = tick;
            }
            if (c->tutorial->flags[3] == 0) {
                TutorialSetFlag(c->tutorial, 3);
            } else {
                PostDisaster(c, c->collapseMessageCooldown, MessageCollapse, b, c->collapseCount);
            }
            b->state = BuildingStateRubble;
            *c->buildingToolPending = 0;
            if (b->buildingType == GatehouseUp) {
                BuildingComplexClearParts(c, id);
            } else {
                MapClearBuildingRect(c, id, b->x, b->y, b->size, b->size);
            }
            BuildingSpawnDust(c, b->x, b->y, b->size, 1);
            BuildingDestroyLinkedParts(c, id, 0);
            routing = 1;
        }
    }
    if (routing) {
        MapRoutingInitializeCitizen(c->routing);
        MapRoutingInitializeNoncitizen(c->routing);
    }
}

static int32_t FlammableNeighbour(const LifecycleContext *c, int32_t grid, int32_t direction)
{
    const int32_t id = c->grids.buildingIds[c->neighbourOffsets[direction] + grid];
    if (id != 0 && c->buildings[id].isFireProof == 0 &&
        BuildingIsNotMonument(Records(c), id) != 0) {
        return id;
    }
    return 0;
}

/* 0x00469730: age burning ruins and let fire spread to neighbours. */
void FireManagerProcessBurningBuildings(LifecycleContext *c)
{
    int routing = 0;

    *c->burningScratch = 0;
    *c->burningCount = 0;
    *c->burningTotal = 0;
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingRecord *b = &c->buildings[id];
        uint16_t timer;
        if (b->state != BuildingStateInUse || b->buildingType != BurningRuin) {
            continue;
        }
        if ((int16_t)b->ruinTimer < 0) {
            b->ruinTimer = 0;
        }
        timer = (uint16_t)(b->ruinTimer + 1);
        b->ruinTimer = timer;
        if ((int16_t)timer >= 0x21) {
            b->state = BuildingStateRubble;
            *c->buildingToolPending = 0;
            MapClearBuildingRect(c, id, b->x, b->y, b->size, b->size);
            routing = 1;
            continue;
        }
        if (b->ruinHasPlague != 0) {
            continue;
        }
        {
            const int32_t slot = *c->burningCount;
            c->burningList[slot] = (int16_t)id;
            ++*c->burningTotal;
            *c->burningCount = slot + 1 > 499 ? 499 : slot + 1;
        }
        if (((*c->difficulty == 2) ? (timer & 3u) : (timer & 7u)) != 0) {
            continue;
        }
        RandomGeneratorAdvance(c->random);
        if ((b->spawnWaitRandom & 3u) == (c->random->values->seed1 & 3u)) {
            const int32_t d = *c->spreadDirection;
            const int32_t left = d - 1 < 0 ? 7 : d - 1;
            const int32_t right = d + 1 > 7 ? 0 : d + 1;
            int32_t target = FlammableNeighbour(c, b->gridOffset, d);
            if (!target) {
                target = FlammableNeighbour(c, b->gridOffset, left);
            }
            if (!target) {
                target = FlammableNeighbour(c, b->gridOffset, right);
            }
            if (target) {
                BuildingDestroyByFire(c, target, 0);
                BuildingDestroyLinkedParts(c, target, 1);
                SoundEffectRequest(c->sound, c->soundOperations, 0x12);
                routing = 1;
            }
        }
    }
    if (routing) {
        MapRoutingInitializeCitizen(c->routing);
        MapRoutingInitializeNoncitizen(c->routing);
    }
}
