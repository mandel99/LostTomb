/* House merging, expansion and splitting (Pharaoh.exe 0x0046B840..0x0046CCF0). */
#include "building/HouseMerge.h"
#include "map/TerrainFlags.h"

#include "building/TypeQueries.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

enum {
    StockSlots = 12, GridWidth = 228, House1x1 = 0x13
};

static BuildingRecord *Building(HouseMergeContext *c, int32_t id)
{
    return c->buildings + id;
}

static int32_t LevelImage(HouseMergeContext *c, const BuildingRecord *b)
{
    const int16_t level = b->subtype;
    return c->imageGroups[c->levelGroup[level] * 2] + c->levelOffset[level];
}

static int32_t Parity(HouseMergeContext *c, const BuildingRecord *b)
{
    return c->tileVariant[b->gridOffset] & 1;
}

int32_t HouseTryMerge(HouseMergeContext *c, int32_t buildingId)
{
    BuildingRecord *b = Building(c, buildingId);
    int32_t matches = 0, i;
    if (b->houseIsMerged != 0 || (c->tileVariant[b->gridOffset] & 7) >= 5)
        return 0;
    for (i = 0; i < 4; ++i) {
        const int32_t tile = c->tileOffsets[i] + b->gridOffset;
        int32_t other;
        const BuildingRecord *o;
        if (!(c->terrain[tile] & TerrainFlagBuilding))
            continue;
        other = c->buildingIds[tile];
        o = Building(c, other);
        if (other == buildingId || (o->state == BuildingStateInUse &&
                o->houseSize != 0 &&
                o->subtype == b->subtype &&
                o->houseIsMerged == 0))
            ++matches;
    }
    if (matches != 4)
        return 0;
    *c->expansionX = b->x + c->expansionDelta[0];
    *c->expansionY = b->y + c->expansionDelta[1];
    HouseMergeTo2x2(c, buildingId, (int16_t)c->collectStock(c->user, buildingId, 4));
    return 1;
}

void HouseSplitNeighbours(HouseMergeContext *c, int32_t buildingId,
    int32_t tiles)
{
    const int32_t origin = *c->expansionX + *c->expansionY * GridWidth + *c->gridStart;
    int32_t i;
    for (i = 0; i < tiles; ++i) {
        const int32_t tile = c->tileOffsets[i] + origin;
        int32_t other;
        const BuildingRecord *o;
        if (!(c->terrain[tile] & TerrainFlagBuilding))
            continue;
        other = c->buildingIds[tile];
        o = Building(c, other);
        if (other == buildingId || o->houseSize == 0)
            continue;
        if (o->houseIsMerged == 1)
            HouseSplitMerged(c, other);
        else if (o->size == 2)
            HouseSplit2x2(c, other);
        else if (o->size == 3)
            HouseSplit3x3(c, other);
    }
}

static void Absorb(HouseMergeContext *c, BuildingRecord *b, int16_t people)
{
    int32_t i;
    b->housePopulation = (int16_t)(b->housePopulation + people);
    for (i = 0; i < StockSlots; ++i)
        b->houseInventory[i] =
            (int16_t)(b->houseInventory[i] + (int16_t)c->stockTotals[i]);
}

static void MoveToExpansion(HouseMergeContext *c, int32_t id, BuildingRecord *b)
{
    c->clearTiles(c->user, id, b->x, b->y);
    b->x = (int16_t)*c->expansionX;
    b->y = (int16_t)*c->expansionY;
    b->gridOffset = *c->gridStart + *c->expansionY * GridWidth + *c->expansionX;
}

static void Expand(HouseMergeContext *c, int32_t id, int16_t people, int16_t type,
    int16_t level, uint8_t size, int withParity)
{
    BuildingRecord *b = Building(c, id);
    int32_t image;
    b->buildingType = type;
    b->subtype = level;
    b->size = size;
    b->houseSize = size;
    Absorb(c, b, people);
    image = (withParity ? Parity(c, b) : 0) + LevelImage(c, b);
    MoveToExpansion(c, id, b);
    c->placeSquare(c->user, id, b->x, b->y, size, size,
        image, TerrainFlagBuilding);
}

void HouseExpandTo2x2(HouseMergeContext *c, int32_t buildingId, int16_t people)
{
    Expand(c, buildingId, people, HouseCommonResidence, 10, 2, 1);
}

void HouseExpandTo3x3(HouseMergeContext *c, int32_t buildingId, int16_t people)
{
    Expand(c, buildingId, people, HouseCommonManor, 0xe, 3, 0);
}

void HouseExpandTo4x4(HouseMergeContext *c, int32_t buildingId, int16_t people)
{
    Expand(c, buildingId, people, HouseModestEstate, 0x12, 4, 0);
}

void HouseMergeTo2x2(HouseMergeContext *c, int32_t buildingId, int16_t people)
{
    BuildingRecord *b = Building(c, buildingId);
    const int16_t level = b->subtype;
    int32_t image;
    b->size = 2;
    b->houseSize = 2;
    Absorb(c, b, people);
    image = c->imageGroups[c->levelGroup[level] * 2] + (c->levelOffset[level] != 0 ? 5 : 4);
    MoveToExpansion(c, buildingId, b);
    b->houseIsMerged = 1;
    c->placeSquare(c->user, buildingId, b->x, b->y, 2, 2,
        image, TerrainFlagBuilding);
}

/* Shared split: the parent keeps remainder + quotient, every child gets the
   quotient; children are allocated in row order over an n x n footprint. */
static void Split(HouseMergeContext *c, int32_t id, int32_t n, int16_t newType)
{
    BuildingRecord *b = Building(c, id);
    const int32_t parts = n * n;
    const int32_t people = b->housePopulation;
    int32_t share[StockSlots], rest[StockSlots], i, baseImage, x, y, row, col;
    for (i = 0; i < StockSlots; ++i) {
        const int32_t v = b->houseInventory[i];
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clearTiles(c->user, id, b->x, b->y);
    if (newType >= 0) {
        b->buildingType = newType;
        b->subtype = 9;
    }
    b->size = 1;
    b->houseSize = 1;
    b->houseIsMerged = 0;
    b->housePopulation = (int16_t)(people % parts + people / parts);
    for (i = 0; i < StockSlots; ++i)
        b->houseInventory[i] = (int16_t)((int16_t)rest[i] + (int16_t)share[i]);
    b->distanceFromEntry = 0;
    baseImage = LevelImage(c, b);
    c->placeSquare(c->user, id, b->x, b->y, 1, 1,
        Parity(c, b) + baseImage, TerrainFlagBuilding);
    x = b->x;
    y = b->y;
    for (row = 0; row < n; ++row) {
        for (col = row == 0 ? 1 : 0; col < n; ++col) {
            const int32_t child = c->allocate(c->user, *c->currentPlayer,
                newType >= 0 ? newType : b->buildingType, x + col, y + row, 0, 0);
            BuildingRecord *k = Building(c, child);
            k->housePopulation = (int16_t)(people / parts);
            for (i = 0; i < StockSlots; ++i)
                k->houseInventory[i] = (int16_t)share[i];
            k->distanceFromEntry = 0;
            c->placeSquare(c->user, child, k->x, k->y, 1, 1,
                Parity(c, k) + baseImage, TerrainFlagBuilding);
        }
    }
}

void HouseSplitMerged(HouseMergeContext *c, int32_t buildingId)
{
    Split(c, buildingId, 2, -1);
}

void HouseSplit2x2(HouseMergeContext *c, int32_t buildingId)
{
    Split(c, buildingId, 2, House1x1);
}

void HouseSplit3x3(HouseMergeContext *c, int32_t buildingId)
{
    Split(c, buildingId, 3, House1x1);
}

/* Shrink n x n to (n-1) x (n-1) with the given type/level; parts = 6 or 8. */
static void Shrink(HouseMergeContext *c, int32_t id, int32_t n, int32_t parts,
    int16_t type, int16_t level, int withParity)
{
    BuildingRecord *b = Building(c, id);
    const int32_t people = b->housePopulation, m = n - 1;
    int32_t share[StockSlots], rest[StockSlots], i, x, y, origin, image;
    for (i = 0; i < StockSlots; ++i) {
        const int32_t v = b->houseInventory[i];
        share[i] = v / parts;
        rest[i] = v % parts;
    }
    c->clearTiles(c->user, id, b->x, b->y);
    b->buildingType = type;
    b->subtype = level;
    b->size = (uint8_t)m;
    b->houseSize = (uint8_t)m;
    b->houseIsMerged = 0;
    b->housePopulation = (int16_t)(people / parts + people % parts);
    for (i = 0; i < StockSlots; ++i)
        b->houseInventory[i] = (int16_t)((int16_t)rest[i] + (int16_t)share[i]);
    b->distanceFromEntry = 0;
    image = (withParity ? Parity(c, b) : 0) + LevelImage(c, b);
    c->placeSquare(c->user, id, b->x, b->y, m, m, image, TerrainFlagBuilding);
    x = b->x;
    y = b->y;
    origin = *c->gridStart + y * GridWidth + x;
    for (i = 0; i < n; ++i) {
        c->terrain[origin + m + i * GridWidth] |= TerrainFlagGarden;
        c->terrain[origin + m * GridWidth + i] |= TerrainFlagGarden;
    }
    c->refreshGardens(c->user);
    c->routingUpdateCitizenRect(c->user, x, y, x + m, y + m, 1);
    c->routingUpdateNoncitizenRect(c->user, x, y, x + m, y + m);
}

void HouseShrink3x3(HouseMergeContext *c, int32_t buildingId)
{
    Shrink(c, buildingId, 3, 6, HouseFancyResidence, 0xd, 1);
}

void HouseShrink4x4(HouseMergeContext *c, int32_t buildingId)
{
    Shrink(c, buildingId, 4, 8, HouseStatelyManor, 0x11, 0);
}
