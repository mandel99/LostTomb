#include "commerce/ResourceIds.h"
#include "core/OriginalBugFixes.h"
#include "building/Lifecycle.h"
#include "map/TerrainFlags.h"

#include <string.h>

#include "core/MemoryFill.h"
#include "core/StaticObjects.h"
#include "monuments/Stages.h"
#include "population/AgeCounts.h"
#include "ui/WindowStateActions.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "commerce/WorkshopInputIds.h"
#include "map/OrientationIds.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"
#include "commerce/EmpireQueries.h"

enum {
    ToolUndoBuild = 9
};


static CityRecord *CurrentCity(const LifecycleContext *c)
{
    return &c->cities[*c->currentPlayer];
}

/* 0x004F6950 (__thiscall): remove the first occurrence of value. The
   native returns its result in AL only. */
uint8_t DynamicQueueRemoveValue(DynamicQueueHeader *queue, int32_t value)
{
    int32_t index = queue->head;
    int32_t scanned = 0;

    if (queue->count > 0) {
        do {
            if (queue->items[index] == value) {
                break;
            }
            ++index;
            DynamicQueueWrapIndex(queue, &index);
            ++scanned;
        } while (scanned < queue->count);
    }
    if (scanned == queue->count) {
        return 0;
    }
    for (; scanned < queue->count - 1; ++scanned) {
        int32_t next = index + 1;
        DynamicQueueWrapIndex(queue, &next);
        queue->items[index] = queue->items[next];
        ++index;
        DynamicQueueWrapIndex(queue, &index);
    }
    --queue->tail;
    --queue->count;
    DynamicQueueWrapIndex(queue, &queue->tail);
    return 1;
}

/* 0x004A43A0: AL result. */
__declspec(noinline) uint8_t WalkerLeaveDockQueue(LifecycleContext *c, int32_t walkerId)
{
    const uint8_t queueId =
        c->buildings[c->walkers[walkerId].destinationBuildingId].repairQueueId;
    if (queueId == 0 || queueId >= 10) {
        return 0;
    }
    (void)DynamicQueueRemoveValue(&c->shipQueues[queueId - 1].queue, walkerId);
    return 1;
}

static int32_t WorkshopResourceForKind(int16_t kind)
{
    switch (kind) {
    case WorkshopInputFlax: return Flax;  case WorkshopInputPlainStone: return PlainStone;  case WorkshopInputWood: return Wood;  case WorkshopInputClay: return Clay;
    case WorkshopInputLimestone: return Limestone;  case WorkshopInputBricks: return Bricks;  case WorkshopInputWeapons: return Weapons;  case WorkshopInputBarley: return Barley;
    case WorkshopInputGems: return Gems; case WorkshopInputReeds: return Reeds; case WorkshopInputPapyrus: return Papyrus; case WorkshopInputStraw: return Straw;
    case WorkshopInputChariots: return Chariots; case WorkshopInputGold: return Gold; case WorkshopInputLinen: return Linen; case WorkshopInputCopper: return Copper;
    case WorkshopInputSandstone: return Sandstone; case WorkshopInputHenna: return Henna; case WorkshopInputMeat: return Meat; case WorkshopInputGameMeat: return GameMeat;
    case WorkshopInputOil: return Oil; case WorkshopInputPottery: return Pottery; case WorkshopInputPaint: return Paint; case WorkshopInputLamps: return Lamps;
    default: return -1;
    }
}

static int IsIndustryTarget(int16_t type)
{
    if (type >= Brewery && type <= Potter) {
        return 1;
    }
    switch (type) {
    case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case Jeweler: case CarpentersGuild: case BricklayersGuild:
    case VillagePalaceUp: case TownPalaceUp: case CityPalace: case CattleRanch: case PapyrusMaker: case Brickworks: case ChariotMaker: case Zoo:
    case ArtisansGuild: case LampMaker: case PaintMaker:
        return 1;
    default:
        return 0;
    }
}

static int WalkerHasNoHomeCleanup(uint8_t type)
{
    switch (type) {
    case Explosion: case StandardBearer: case Arrow: case Javelin: case Bolt: case Spear: case Seagulls: case Birds:
    case Crocodile: case Antelope: case Hippo: case Hyena: case Lion: case Scorpion: case Asp: case Mummy:
    case DeliveryBoy: case Scribe:
        return 1;
    default:
        return 0;
    }
}

/* Walker-type specific cleanup before the shared tail; returns when done. */
static void ReleaseWalkerLinks(LifecycleContext *c, int32_t id)
{
    WalkerRecord *w = &c->walkers[id];
    CityRecord *city = CurrentCity(c);
    const uint8_t type = w->type;
    int32_t home;

    if (type == KingdomSoldier) {
        ++CurrentCity(c)->rescuedCount;
    }
    if (type == EnemyWarship || type == EgyptianWarship) {
        --city->boatsOut;
    }
    if ((type == EnemyTransport || type == EgyptianTransport || type == Transport) && w->shipFormationId != 0) {
        c->formations[w->shipFormationId].shipWalkerId = 0;
    }
    if (type == Citizen || type == BazaarBuyer) {
        if (w->buildingId != 0) {
            c->buildings[w->buildingId].walkerId2 = 0;
        }
        return;
    }
    if (type == Warship || type == Transport) {
        (void)WalkerLeaveDockQueue(c, id);
        return;
    }
    if (type == Ballista) {
        c->buildings[w->buildingId].walkerId4 = 0;
        return;
    }
    if (WalkerHasNoHomeCleanup(type)) {
        return;
    }
    if (type == Lumberjack || type == ReedGathererWalker ||
        (type == Hunter && c->buildings[w->buildingId].assignedWalkerCount != 0)) {
        --c->buildings[w->buildingId].assignedWalkerCount;
        return;
    }
    if (type == PlaguedCitizen) {
        city->plagueWalkers = city->plagueWalkers < 1 ? 0 : city->plagueWalkers - 1;
        return;
    }
    if (type >= Juggler && type <= Dancer) {
        c->buildings[w->buildingId].entertainerWalkerIds[type - Juggler] = 0;
        return;
    }
    if (type == Laborer) {
        const int16_t building = w->destinationBuildingId;
        if (BuildingIsFloodplainFarm(c->industry, building) != 0) {
            c->buildings[building].boatWalkerId = 0;
        }
        return;
    }
    home = w->buildingId;
    if (type == Docker) {
        for (int32_t slot = 0; slot < 3; ++slot) {
            if (c->buildings[home].dockWalkerIds[slot] == id) {
                c->buildings[home].dockWalkerIds[slot] = 0;
            }
        }
        return;
    }
    if (home == 0) {
        return;
    }
    if (c->buildings[home].walkerId == id) {
        c->buildings[home].walkerId = 0;
    } else if (c->buildings[home].thirdStorageWalkerId == id) {
        c->buildings[home].thirdStorageWalkerId = 0;
    }
    if (type != DeliveryMan && type != Warehouseman) {
        return;
    }
    {
        /* Native reads the global current walker, not the deleted one, here. */
        const WalkerRecord *current = &c->walkers[*c->currentWalkerId];
        BuildingRecord *target = &c->buildings[w->destinationBuildingId];
        if (IsIndustryTarget(target->buildingType) && current->carriedAmount != 0) {
            const int32_t resource = WorkshopResourceForKind(
                c->buildings[current->destinationBuildingId].secondaryResourceModel);
            if (target->buildingType == Brickworks && (int32_t)w->resourceId == resource) {
                --target->destinationPayloadTotal;
            } else {
                --target->destinationWalkerCount;
            }
            return;
        }
        target = &c->buildings[current->destinationBuildingId];
        if (target->buildingType == Granary && current->carriedAmount != 0) {
            --target->destinationWalkerCount;
            target->destinationPayloadTotal = (int16_t)(target->destinationPayloadTotal - current->carriedAmount);
        }
    }
}

/* 0x004B4980 */
__declspec(noinline) void WalkerDelete(LifecycleContext *c, int32_t walkerId)
{
    WalkerRecord *w = &c->walkers[walkerId];

    ReleaseWalkerLinks(c, walkerId);
    if (w->tradeCityId != 0) {
        EmpireCityRecord *route = &c->routes[w->tradeCityId];
        route->traderBlocked = 0;
        for (int32_t slot = 0; slot < 3; ++slot) {
            if (route->traderWalkers[slot] == walkerId) {
                route->traderWalkers[slot] = 0;
                break;
            }
        }
    }
    if (w->childGroupId != 0) {
        c->boatSlots[w->childGroupId].active = 0;
    }
    if (w->targetBuildingId != 0) {
        c->buildings[w->buildingId].immigrantWalkerId = 0;
    }
    WalkerDetachSlotLink(c->walkers,
        c->slotWalkers, walkerId);
    WalkerDetachFromTile(c->tileChain, walkerId);
    memset(w, 0, sizeof(*w));
}

/* 0x004F4AE0 */
__declspec(noinline) void MonumentUnlink(LifecycleContext *c, int32_t buildingId)
{
    CityRecord *city;
    int32_t slot = 0;

    if (c->buildings[buildingId].prevPartBuildingId != 0) {
        return;
    }
    city = CurrentCity(c);
    while (city->monumentBuildingIds[slot] != buildingId) {
        if (++slot > 2) {
            return;
        }
    }
    CurrentCity(c)->monumentDefinitionIds[slot] = 0;
    if (c->buildings[buildingId].buildingType == SmallObelisk || c->buildings[buildingId].buildingType == LargeObelisk) {
        SceneLoadObeliskLibrary(c->monumentAssets, slot);
    }
    CityClearMonumentBuildingId(CurrentCity(c)->monumentBuildingIds, buildingId, slot);
}

/* 0x004E5830 */
__declspec(noinline) void MonumentUnlinkThunk(LifecycleContext *c, int32_t buildingId)
{
    MonumentUnlink(c, buildingId);
}

/* 0x004B82E0 */
__declspec(noinline) void FormationClear(LifecycleContext *c, int32_t formationId)
{
    FormationRecord *formation;

    if (formationId <= 0) {
        return;
    }
    formation = &c->formations[formationId];
    if (formation->state == 0) {
        return;
    }
    if (formation->standardWalkerId != 0) {
        WalkerDelete(c, formation->standardWalkerId);
    }
    MemoryFillBytes((uint32_t *)(void *)formation, sizeof(*formation), 0);
    FormationCalculateLegionTotals(c->formations,
        c->walkers, c->legionCount,
        c->lastLegionId, c->charioteerFormationCount);
}

/* 0x004C0920: clear a 13x13 oriented monument footprint and refresh the area. */
__declspec(noinline) void MonumentAreaClear(LifecycleContext *c, int32_t buildingId)
{
    const LifecycleGrids *g = &c->grids;
    const BuildingRecord *b = &c->buildings[buildingId];
    const uint32_t orientation = b->orientation;
    const int32_t x0 = b->x + g->cornerOffsets[(int32_t)orientation >> 1][0];
    const int32_t y0 = b->y + g->cornerOffsets[(int32_t)orientation >> 1][1];
    const LifecycleMaskCell *cell = g->mask;
    int32_t rowX = x0, rowY = y0;
    int32_t x1 = 0, y1 = 0;

    /* The mask table holds 91 cells: 7 rows of 13 (native stops past 0x005E00CB). */
    for (int32_t row = 0; row < 7; ++row) {
        int32_t down = y0, across = x0;
        for (int32_t column = 0; column < 13; ++column, ++cell, --down, ++across) {
            int32_t tx, ty, tile;
            if (orientation == OrientationTop) {
                x1 = x0 + 13; y1 = y0 + 7; ty = rowY; tx = across;
            } else if (orientation == OrientationRight) {
                x1 = x0 - 7; y1 = y0 - 13; tx = rowX; ty = down;
            } else if (orientation == OrientationBottom) {
                x1 = x0 - 13; y1 = y0 - 7;
                ty = rowX + (y0 - x0); tx = (x0 - y0) + down;
            } else {
                x1 = x0 + 7; y1 = y0 + 13;
                ty = across + (y0 - x0); tx = rowY + (x0 - y0);
            }
            tile = *g->gridStart + ty * 0xe4 + tx;
            if (cell->used == 0) {
                continue;
            }
            if (buildingId != 0) {
                if (g->buildingIds[tile] != buildingId &&
                    BuildingFollowLink(c->buildings,
                        g->buildingIds[tile]) != buildingId) {
                    continue;
                }
                if (b->buildingType != BurningRuin) {
                    g->buildingTypes[tile] = (uint8_t)b->buildingType;
                }
            }
            {
                const uint32_t terrain = g->terrain[tile];
                g->footprint[tile] &= 0xe0;
                g->buildingIds[tile] = 0;
                g->wallValues[tile] = 0;
                g->edge[tile] = (uint8_t)((g->edge[tile] & 0xc0) | 0x40);
                g->sprites[tile] = 0;
                g->terrain[tile] = terrain & ~(uint32_t)TerrainFlagBuilding;
                g->canals[tile] = 0;
                if ((terrain & TerrainFlagWater) == 0 || (terrain & TerrainFlagFloodplain) != 0) {
                    g->images[tile] = (uint32_t)(g->random[tile] & 7) + *g->landImageBase;
                    g->terrain[tile] = terrain & (TerrainMaskKeptOnClear|(uint32_t)TerrainFlagWater);
                } else {
                    g->terrain[tile] = terrain & TerrainFlagWater;
                    MapSetWaterImage(c->surface, tx, ty, 1);
                }
            }
        }
        --rowX;
        ++rowY;
    }
    MapRefreshRoadRegion(c->surface, x0, y0, x1, y1);
    MapRefreshEmptyRegion(c->surface, x0, y0, x1, y1, 0, 0);
    MapRefreshMeadow(c->surface, x0, y0, x1, y1);
    MapRefreshFloodplain(c->surface, x0, y0, x1, y1);
    MapRefreshWater(c->surface, x0, y0, x1, y1, 1);
    MapRefreshMarshland(c->surface, x0, y0, x1, y1);
    MapRefreshRubble(c->surface, x0, y0, x1, y1);
    *c->redrawRequested = 1;
}

static void RefreshAfterMonument(LifecycleContext *c)
{
    MapRefreshAllTiles(c->surface);
    *c->redrawRequested = 1;
}

/* 0x0046AC50: detach every global reference to a building before it is wiped. */
__declspec(noinline) void BuildingReleaseLinks(LifecycleContext *c, int32_t buildingId)
{
    BuildingRecord *b = &c->buildings[buildingId];
    CityRecord *city;
    int32_t type;
    int16_t expected = -1;

    if (b->storageId != 0) {
        const uint8_t slot = b->storageId;
        b->storageId = 0;
        if (OriginalBugFixes) {
            /* Fix of an original game bug: demolition already freed the special
               orders slot, and a store built since may own it now. Free it again
               only when it belongs to this building or to nobody. */
            if (c->storages[slot].buildingId == 0 || c->storages[slot].buildingId == buildingId)
                c->storages[slot].inUse = 0;
        } else {
            c->storages[slot].inUse = 0;
        }
    }
    if (b->ferryQueueId != 0) {
        const uint8_t slot = b->ferryQueueId;
        b->ferryQueueId = 0;
        c->ferrySlots[slot].active = 0;
    }
    if (b->repairQueueId != 0) {
        BuildingRepairQueueRemove(c->buildings,
            buildingId, c->repairQueue);
        b->repairQueueId = 0;
    }
    city = CurrentCity(c);
    type = b->buildingType;
    switch (type) {
    case DistributionCenter:
        if (b->gridOffset == city->distributionCenterGridOffset) {
            city->distributionCenterGridOffset = 0; city->distributionCenterX = 0; city->distributionCenterY = 0; city->distributionCenterPlaced = 0;
        }
        return;
    case Fort:
        FormationClear(c, b->formationId);
        return;
    case Shipwright:
        BuildingRepairQueueRemove(c->buildings,
            buildingId, c->repairQueue);
        return;
    case PersonalMansion: case FamilyMansion: case DynastyMansion:
        city->mansionPlaced = 0;
        return;
    case MilitaryAcademy:
        city->militaryAcademyPlaced = 0;
        return;
    case Recruiter:
        if (b->gridOffset == city->recruiterGridOffset) {
            city->recruiterGridOffset = 0; city->recruiterX = 0; city->recruiterY = 0; city->recruiterPlaced = 0;
        }
        return;
    case FerryLanding:
        if (b->linkedFerryBuildingId > 0) {
            c->buildings[b->linkedFerryBuildingId].linkedFerryBuildingId = -1;
            FerryQueuesRelease(c->ferry, buildingId);
        }
        return;
    case Roadblock: case PyramidEntryTile:
        MapRefreshRoadRegion(c->surface, b->x, b->y, b->x, b->y);
        MapUpdateChannelImages(c->surface, b->x, b->y, b->x, b->y);
        return;
    case WarshipWharf:
        --*c->dockCount;
        return;
    case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        if (b->gridOffset == city->palaceGridOffset) {
            city->palaceGridOffset = 0; city->palaceX = 0; city->palaceY = 0;
            city->palacePlaced = 0;
        }
        return;
    case FestivalSquare:
        city->festivalSquareX = -1; city->festivalSquareY = -1; city->festivalSquarePlaced = 0;
        *c->obeliskState = 0;
        return;
    case Sphinx:
        city->sphinxStageBeforeDelete = city->sphinxStage;
        city->sphinxStage = 0;
        /* fall through */
    case Pyramid: case SunTemple: case Mausoleum: case AlexandriaLibrary: case Caesareum:
        MonumentUnlink(c, buildingId);
        return;
    case Lighthouse: expected = 1; break;
    case SmallRoyalTomb: expected = 0xa6; break;
    case AbuSimbel: expected = 0x0f; break;
    case MediumRoyalTomb: expected = 0x9d; break;
    case LargeRoyalTomb: expected = 0x1b4; break;
    case GrandRoyalTomb: expected = 0x200; break;
    default:
        if (type == SmallObelisk || type == LargeObelisk) {
            MonumentUnlinkThunk(c, buildingId);
            return;
        }
        if (type >= TempleComplexOsiris && type <= TempleComplexBast) {
            city->templeComplexPlaced = 0;
            city->templeComplexUpgrades = 0;
            MonumentAreaClear(c,
                BuildingFollowLink(c->buildings,
                    buildingId));
            CurrentCity(c)->templeComplexBuildingId = 0;
        }
        return;
    }
    MonumentUnlink(c, buildingId);
    if (b->subtype == expected) {
        RefreshAfterMonument(c);
    }
}

/* 0x0046AC10 */
__declspec(noinline) void BuildingDelete(LifecycleContext *c, int32_t buildingId)
{
    BuildingReleaseLinks(c, buildingId);
    MemoryFillBytes((uint32_t *)(void *)&c->buildings[buildingId],
        sizeof(BuildingRecord), 0);
    if (*c->buildingTool == ToolUndoBuild) {
        GameUndoFinishBuild(*c->placementCursor, c->undoCursor, c->undoTicks,
            c->undoReady, c->redrawRequested);
    }
}

/* 0x004E9170 */
__declspec(noinline) void CityPopulationRemovePeople(LifecycleContext *c, int32_t player, int32_t people)
{
    CityRecord *city = &c->cities[player];
    int32_t total = 0;

    city->homelessRemovedThisYear = (int32_t)((uint32_t)city->homelessRemovedThisYear + (uint32_t)people);
    PopulationRemoveFromCensus(city->peopleAtAge, people, c->randomPool,
        *c->randomPoolIndex);
    city->population = 0;
    for (int32_t age = 0; age < CensusAgeCount; ++age) {
        total = (int32_t)((uint32_t)city->population + (uint32_t)(int32_t)city->peopleAtAge[age]);
        city->population = total;
    }
    if (city->highestPopulation < total) {
        city->highestPopulation = total;
    }
}

static int IsMonumentRemoval(int16_t type)
{
    return type == AlexandriaLibrary || type == AbuSimbel || type == Caesareum || type == Lighthouse || type == SmallRoyalTomb ||
        type == MediumRoyalTomb || type == LargeRoyalTomb || type == GrandRoyalTomb;
}

/* Removed buildings in state 2 or 6. Sets the canal/routing refresh flags. */
static void RemoveBuilding(LifecycleContext *c, int32_t id, int *canals, int *routing,
    int *floods)
{
    BuildingRecord *b = &c->buildings[id];
    const int16_t type = b->buildingType;

    if (type == MudTower || type == BrickTower || type == Tower || type == MudGatehouse || type == BrickGatehouse ||
        type == MudGatehouseUp || type == BrickGatehouseUp) {
        *canals = 1;
    }
    if (type == Gatehouse || type == GatehouseUp) {
        CityUndoGatehouseRemove(c->undo, id);
        BuildingDelete(c, id);
        *canals = 1;
        *routing = 1;
        return;
    }
    if (type == FestivalSquare || type == Bandstand || type == Booth || type == Pavilion) {
        if (BuildingFollowLink(c->buildings, id) == id) {
            CityUndoVenueRemove(c->undo, id, type);
            *routing = 1;
        }
        BuildingDelete(c, id);
        return;
    }
    if (type == Pyramid) {
        *floods = 1;
    }
    switch (type) {
    case AlexandriaLibrary: LibraryRemoveTiles(c->monumentTiles, c->monumentParts->library, id); break;
    case AbuSimbel: AbuSimbelRemoveTiles(c->monumentTiles, c->monumentParts->abuSimbel, id); break;
    case Caesareum: CaesareumRemoveTiles(c->monumentTiles, c->monumentParts->caesareum, id); break;
    case Lighthouse: LighthouseRemoveTiles(c->monumentTiles, c->monumentParts->lighthouse, id); break;
    case SmallRoyalTomb: SmallRoyalTombClearTiles(c->monumentTiles, id); break;
    case MediumRoyalTomb: MediumRoyalTombClearTiles(c->monumentTiles, id); break;
    case LargeRoyalTomb: LargeRoyalTombClearTiles(c->monumentTiles, id); break;
    case GrandRoyalTomb: GrandRoyalTombClearTiles(c->monumentTiles, id); break;
    default: MapClearBuildingTiles(c->tiles, id, b->x, b->y); break;
    }
    *routing = 1;
    if ((*c->buildingTool == ToolUndoBuild && b->buildingType == AbuSimbel) ||
        (b->buildingType != AbuSimbel && IsMonumentRemoval(b->buildingType))) {
        *c->buildingToolPending = 0;
    }
    BuildingDelete(c, id);
}

/* 0x004525F0 */
__declspec(noinline) void BuildingUpdateLifecycle(LifecycleContext *c)
{
    int canals = 0, routing = 0, floods = 0;

    if (*c->highestBuildingId <= 0) {
        return;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingRecord *b = &c->buildings[id];
        if (b->state == BuildingStateCreated) {
            b->state = BuildingStateInUse;
        }
        if (b->state == BuildingStateInUse && b->houseSize != 0) {
            continue;
        }
        if (b->state == BuildingStateUndo || b->state == BuildingStateDeletedByPlayer) {
            RemoveBuilding(c, id, &canals, &routing, &floods);
        } else if (b->state == BuildingStateRubble) {
            if (b->houseSize != 0) {
                CityPopulationRemovePeople(c, (int32_t)*c->currentPlayer,
                    b->housePopulation);
            }
            BuildingDelete(c, id);
        } else if (b->state == BuildingStateDeletedByGame) {
            BuildingDelete(c, id);
        }
    }
    if (floods) {
        *c->floodRevalidation = 1;
        MapRevalidateWaterImages(c->surface);
    }
    if (canals) {
        MapRefreshCanals(c->surface);
    }
    if (routing) {
        MapRoutingInitializeCitizen(c->routing);
        MapRoutingInitializeNoncitizen(c->routing);
    }
}

/* 0x004528B0: per-house evolve dispatch and twice-monthly consumption. */
__declspec(noinline) void HouseTickEvolve(LifecycleContext *c)
{
    CityHousesResetDemands(CurrentCity(c));
    *c->routingDirty = 0;
    for (*c->houseCursor = 1; *c->houseCursor < 4000; ++*c->houseCursor) {
        const int32_t id = *c->houseCursor;
        const BuildingRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || b->buildingType < HouseCrudeHut || b->buildingType > HousePalatialEstate) {
            continue;
        }
        BuildingHouseRepairMapPosition(c->expansion, c->grids.buildingIds, id,
            *c->grids.gridStart, c->gridWidth, c->gridHeight, c->gridBorder,
            c->repairAttempts, c->repairFailures);
        *c->houseTickScratch = 0;
        c->evolveByType[c->buildings[id].buildingType](c->evolveUserData);
        if (*c->gameDay == 0) {
            HouseConsumeGoods(c->consumption, *c->houseCursor);
        }
        if (*c->gameDay == 7) {
            HouseConsumeGoods(c->consumption, *c->houseCursor);
        }
    }
    if (*c->routingDirty != 0) {
        MapRoutingInitializeCitizen(c->routing);
        MapRoutingInitializeNoncitizen(c->routing);
    }
}

/* 0x00455430: wells, farm irrigation and fountain water access. */
__declspec(noinline) void CityUpdateWaterAccess(LifecycleContext *c)
{
    enum {  MaxWells = 499, WellRadius = 2 };

    *c->wellCount = 0;
    if (*c->highestBuildingId <= 0) {
        return;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse) {
            continue;
        }
        if (b->buildingType == Well) {
            c->wellList[*c->wellCount] = (int16_t)id;
            if (++*c->wellCount > MaxWells) {
                *c->wellCount = MaxWells;
            }
        } else if (b->houseSize == 0) {
            if ((uint8_t)BuildingIsFarm(
                    c->buildings, id) != 0) {
                if (MapTerrainAnyTileInSquareWith(c->terrain, b->x, b->y, b->size,
                        TerrainFlagIrrigated) != 0) {
                    b->waterAccessState = 1;
                } else {
                    b->waterAccessState = 0;
                }
            }
        } else {
            b->waterAccessState = 0;
            b->hasWellAccess = 0;
            if (b->houseWaterService != 0) {
                b->waterAccessState = 1;
            }
        }
    }
    if (*c->wellCount > 0) {
        *c->wellIndex = 0;
        for (int32_t index = 0; index < *c->wellCount; index = *c->wellIndex) {
            *c->wellIndex = index + 1;
            MapMarkWellAccess(c->mapLeaf, c->wellList[index], WellRadius);
        }
    }
}

static int32_t WorkshopCapacity(int16_t type)
{
    switch (type) {
    case SenetHouse: case ScribalSchool: return 300;
    case Mortuary: case Library: return 500;
    case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp: case Courthouse: case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        return 100000;
    default: return 200;
    }
}

/* 0x0045E6E0: per-resource free space and stock in connected workshops. */
__declspec(noinline) void CityWorkshopStockRebuild(LifecycleContext *c, int32_t player)
{
    CityRecord *city = &c->cities[player];

    for (int32_t resource = 0; resource < UnusedResource; ++resource) {
        city->workshopStock[resource] = 0;
        city->workshopSpace[resource] = 0;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingRecord *b = &c->buildings[id];
        int32_t space;
        if (b->state != BuildingStateInUse || !IsIndustryTarget(b->buildingType)) {
            continue;
        }
        b->hasRoadAccess = 0;
        if (MapHasRoadAccess(c->roadAccess, b->x, b->y, b->size) == 0) {
            continue;
        }
        b->hasRoadAccess = 1;
        space = WorkshopCapacity(b->buildingType) - b->storedAmount;
        city->workshopSpace[b->subtype] += space < 0 ? 0 : space;
        city->workshopStock[b->subtype] += b->storedAmount;
        if (b->secondaryResourceModel != WorkshopInputNone) {
            space = WorkshopCapacity(b->buildingType) - b->secondaryInputStock;
            city->workshopSpace[b->secondaryResourceModel] += space < 0 ? 0 : space;
            city->workshopStock[b->secondaryResourceModel] += b->secondaryInputStock;
        }
    }
}

/* 0x0045E6C0 */
__declspec(noinline) void CityWorkshopStockUpdate(LifecycleContext *c)
{
    if (c->cities[1].playerActive != 0) {
        CityWorkshopStockRebuild(c, 1);
    }
}
