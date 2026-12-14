/* Tile collapse and robbery losses (Pharaoh.exe 0x004690F0, 0x00469140, 0x00469F80). */
#include "city/CellCollapse.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "core/PercentageAdjust.h"
#include "building/BuildingStateIds.h"

enum {
    GridWidth = 228
};

static BuildingTypeRecord *Building(CellCollapseContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static ScenarioPlayerRuntime *Player(CellCollapseContext *c)
{
    return (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
}

static void AddPlayer(int32_t *cell, int32_t delta)
{
    *cell += delta;
}

void CityCellAddHeat(CellCollapseContext *c, int32_t cell, int32_t threshold)
{
    ++c->heat[cell];
    if (threshold < c->heat[cell])
        CityCellCollapse(c, (cell - *c->gridStart) % GridWidth,
            (cell - *c->gridStart) / GridWidth, cell);
}

static int KeepsProperty(int16_t type)
{
    switch (type) {
    case HouseCrudeHut: case HouseSturdyHut: case FortGround: case PoliceStation: case Fort: case MudGatehouse: case MudTower: case ArchitectPost:
    case Well: case BrickGatehouse: case Gatehouse: case BrickTower: case Tower: case MudGatehouseUp: case BrickGatehouseUp: case GatehouseUp:
        return 1;
    default:
        return 0;
    }
}

static void RobberyLosses(CellCollapseContext *c, int32_t id)
{
    static const int32_t rates[5] = { 0, 15, 30, 60, 100 };
    const BuildingTypeRecord *records = (const BuildingTypeRecord *)c->buildings;
    int32_t amount;
    if (BuildingIsMansion(records, id)) {
        AddPlayer(&Player(c)->collapseCount, 1);
        amount = AdjustByPercentage(Player(c)->personalSavings,
            rates[*c->difficulty]);
        if (amount != 0) {
            AddPlayer(&Player(c)->personalSavings, -amount);
            AddPlayer(&Player(c)->savingsLost, amount);
            c->postWarning(c->user, 199, 0, 0);
        }
        return;
    }
    if (!BuildingStoresTreasuryFunds(records, id)) {
        AddPlayer(&Player(c)->collapseCount, 1);
        return;
    }
    AddPlayer(&Player(c)->collapseCount, 1);
    amount = AdjustByPercentage((int32_t)Building(c, id)->moneyValue,
        rates[*c->difficulty]);
    if (amount == 0)
        return;
    c->refreshMoneyValues(c->user);
    *c->moneyPopup = 1;
    {
        ScenarioPlayerRuntime *p = Player(c);
        p->robberyCount = (int16_t)(p->robberyCount + 1);
    }
    AddPlayer(&Player(c)->stolenAmountTotal, amount);
    AddPlayer(&Player(c)->stolenAmountCurrentYear, amount);
    AddPlayer(&Player(c)->treasury, -amount);
    switch (Building(c, id)->buildingType) {
    case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp:
        c->postWarning(c->user, 201, 0, 0);
        break;
    case Courthouse:
        c->postWarning(c->user, 202, 0, 0);
        break;
    case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        c->postWarning(c->user, 200, 0, 0);
        break;
    default:
        break;
    }
}

void CityCellCollapse(CellCollapseContext *c, int32_t x, int32_t y, int32_t cell)
{
    const BuildingTypeRecord *records = (const BuildingTypeRecord *)c->buildings;
    if (c->buildingIds[cell] < 1) {
        if (c->terrain[cell] & TerrainFlagWall)
            c->killSentriesAt(c->user, x, y);
        c->clearBuildingRect(c->user, 0, x, y, 1, 1);
    } else {
        const int32_t id = BuildingFollowLink(records, c->buildingIds[cell]);
        BuildingTypeRecord *b = Building(c, id);
        int16_t type = b->buildingType;
        if ((uint8_t)BuildingTypeIsMonument(type) != 0)
            return;
        if (type == GatehouseUp) {
            c->complexClearParts(c->user, id);
        } else if (type == Booth || type == Bandstand || type == Pavilion || type == FestivalSquare) {
            const int32_t main = BuildingMainPartId(records, id);
            if (main > 0) {
                *c->undoVenueFlag = 1;
                c->undoVenueRemove(c->user, main, Building(c, main)->buildingType);
            }
        } else {
            c->clearBuildingRect(c->user, id, b->x, b->y,
                b->size, b->size);
        }
        if (b->state == BuildingStateInUse) {
            type = b->buildingType;
            if (!KeepsProperty(type))
                RobberyLosses(c, id);
            if (Player(c)->collapseCount >= 12)
                Player(c)->collapseCount = 12;
            b->state = BuildingStateRubble;
            c->spawnDust(c->user, b->x, b->y,
                b->size, 1);
            c->destroyLinkedParts(c->user, id, 0);
        }
    }
    c->repairSentries(c->user);
    c->refreshWallRegion(c->user, x, y, 3);
    c->refreshChannelRegion(c->user, x - 2, y - 2, x + 2, y + 2, 0);
    c->routingInitCitizen(c->user);
    c->routingInitNoncitizen(c->user);
    c->routingInitWalls(c->user);
}

int32_t CityDestroyFirstOfType(CellCollapseContext *c, int32_t type)
{
    int32_t id;
    for (id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = Building(c, id);
        int32_t grid, size;
        if (b->state != BuildingStateInUse || b->buildingType != type)
            continue;
        *c->routingDirty = 0;
        grid = b->gridOffset;
        b->state = BuildingStateRubble;
        c->clearBuildingRect(c->user, id, b->x, b->y,
            b->size, b->size);
        c->playSound(c->user, 0x11);
        size = b->size;
        c->routingUpdateCitizenRect(c->user, b->x - size,
            b->y - size, b->x + size,
            b->y + size, 1);
        size = b->size;
        c->routingUpdateNoncitizenRect(c->user, b->x - size,
            b->y - size, b->x + size,
            b->y + size);
        return grid;
    }
    return 0;
}
