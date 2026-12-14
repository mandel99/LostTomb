#include "map/BuildingAccessQueries.h"
#include "map/TerrainFlags.h"
#include <stddef.h>
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(MastabaEntranceRow)==128 &&
    sizeof(PyramidEntranceRow)==960 &&
    sizeof(PyramidEntranceDirection)==8,
    "native pyramid entrance table strides");

/* Reused typed terrain queries and prior mixed/BuildingAccessSearch C.
 * Native481060 and481210 retain rank11 and the100000 fallback cutoff. */
static int32_t RoadRegionRank(
    const RoadNetworkRank *preferredRegions, uint8_t color)
{
    int32_t rank;
    for (rank = 0; rank < 10; ++rank) {
        if (preferredRegions[rank].id == color) return rank;
    }
    return 11;
}

/* Complete native00481060. */
uint32_t BuildingFindAccess(const RoadAccessMap *map,
    int32_t x, int32_t y, uint32_t size)
{
    const int32_t base = (int32_t)((uint32_t)map->origin + (uint32_t)y * MapGridWidth + (uint32_t)x);
    int32_t bestRank = 12;
    int32_t bestIndex = 0;
    int32_t index;
    for (index = 0; index < 24; ++index) {
        const int32_t delta = map->perimeterOffsets[size][index];
        int32_t tile;
        int32_t rank;
        if (delta == 0) break;
        tile = (int32_t)((uint32_t)base + (uint32_t)delta);
        if ((map->terrain[tile] & TerrainFlagRoad) == 0 ||
            (map->terrain[tile] & TerrainFlagWater) != 0 || map->routingDistance[tile] <= 0)
            continue;
        rank = RoadRegionRank(map->preferredRegions, map->regionColor[tile]);
        if (rank < bestRank) { bestRank = rank; bestIndex = index; }
    }
    if (bestRank < 12) {
        *map->resultX = x + map->coordinateOffsets[size][bestIndex][0];
        *map->resultY = y + map->coordinateOffsets[size][bestIndex][1];
        return (uint32_t)(base + map->perimeterOffsets[size][bestIndex] + 1);
    }
    {
        int32_t bestDistance = 100000;
        int32_t bestTile = -1;
        int32_t outX = x;
        int32_t outY = y;
        for (index = 0; index < 24; ++index) {
            const int32_t delta = map->perimeterOffsets[size][index];
            int32_t tile;
            int32_t distance;
            if (delta == 0) break;
            tile = (int32_t)((uint32_t)base + (uint32_t)delta);
            distance = map->routingDistance[tile];
            if (distance > 0 && distance < bestDistance) {
                bestDistance = distance;
                bestTile = tile;
                outX = x + map->coordinateOffsets[size][index][0];
                outY = y + map->coordinateOffsets[size][index][1];
            }
        }
        if (bestTile < 0) return 0;
        *map->resultX = outX;
        *map->resultY = outY;
        return (uint32_t)(bestTile + 1);
    }
}

/* Complete native00481210. Fallback deliberately adds the winning shift twice. */
uint32_t BuildingFindWideAccess(const RoadAccessMap *map,
    int32_t x, int32_t y, uint32_t size)
{
    const int32_t base = (int32_t)((uint32_t)map->origin + (uint32_t)y * MapGridWidth + (uint32_t)x);
    int32_t bestRank = 12;
    int32_t bestIndex = 0;
    int32_t bestShift = 0;
    int32_t shift;
    for (shift = 0; shift <= 6; shift += 3) {
        int32_t index;
        for (index = 0; index < 24; ++index) {
            const int32_t delta = map->perimeterOffsets[size][index];
            int32_t tile;
            int32_t rank;
            if (delta == 0) break;
            tile = (int32_t)((uint32_t)base + (uint32_t)shift + (uint32_t)delta);
            if ((map->terrain[tile] & TerrainFlagRoad) == 0 || map->routingDistance[tile] <= 0)
                continue;
            rank = RoadRegionRank(map->preferredRegions, map->regionColor[tile]);
            if (rank < bestRank) {
                bestRank = rank; bestIndex = index; bestShift = shift;
            }
        }
    }
    if (bestRank < 12) {
        *map->resultX = x + bestShift +
            map->coordinateOffsets[size][bestIndex][0];
        *map->resultY = y + map->coordinateOffsets[size][bestIndex][1];
        return (uint32_t)(base + bestShift +
            map->perimeterOffsets[size][bestIndex] + 1);
    }
    {
        int32_t bestDistance = 100000;
        int32_t bestTile = -1;
        int32_t winningShift = 0;
        int32_t outX = x;
        int32_t outY = y;
        for (shift = 0; shift <= 6; shift += 3) {
            int32_t index;
            for (index = 0; index < 24; ++index) {
                const int32_t delta = map->perimeterOffsets[size][index];
                int32_t tile;
                int32_t distance;
                if (delta == 0) break;
                tile = (int32_t)((uint32_t)base + (uint32_t)shift + (uint32_t)delta);
                distance = map->routingDistance[tile];
                if (distance > 0 && distance < bestDistance) {
                    bestDistance = distance;
                    bestTile = tile;
                    winningShift = shift;
                    outX = x + shift + map->coordinateOffsets[size][index][0];
                    outY = y + map->coordinateOffsets[size][index][1];
                }
            }
        }
        if (bestTile < 0) return 0;
        *map->resultY = outY;
        *map->resultX = outX + winningShift;
        return (uint32_t)(bestTile + winningShift + 1);
    }
}

/* Native00487D00 returns a zero-based tile and stores Y before X. */
int32_t MapSphinxAccessTile(int32_t mapGridStart,
    int32_t x, int32_t y, int32_t *resultX, int32_t *resultY)
{
    const uint32_t accessX = (uint32_t)x + 9u;
    const uint32_t accessY = (uint32_t)y + 6u;
    *resultY = (int32_t)accessY;
    *resultX = (int32_t)accessX;
    return (int32_t)((uint32_t)mapGridStart +
        accessY * MapGridWidth + accessX);
}

/* Native004F30B0: the sole direct caller458034 tests AL; full EAX has
 * incidental pointer/base high bits. No indirect-entry coverage is claimed. */
uint8_t BuildingSpecialEntry(const SpecialEntryMap *map,
    int32_t buildingId, uint32_t *tile, int32_t *x, int32_t *y)
{
    uint32_t root=(uint32_t)buildingId-
        (uint32_t)(int32_t)map->buildings[buildingId].subtype;
    uint32_t entry;
    if (*map->pyramidStyle==5) {
        entry=root+(uint32_t)map->mastabaEntries[
            map->buildings[root].pyramidSizeVariant].entry;
        *x=map->buildings[entry].x;
        *y=(int32_t)((uint32_t)(int32_t)map->buildings[entry].y+2u);
    } else {
        entry=root+(uint32_t)map->pyramidEntries[
            map->buildings[root].pyramidSizeVariant].entry;
        const uint32_t index=
            (uint32_t)map->buildings[entry].pyramidSizeVariant*144u+
            (uint32_t)(int32_t)map->buildings[entry].subtype;
        const int32_t direction=map->layoutDirections[index].direction;
        *x=map->buildings[entry].x;
        *y=map->buildings[entry].y;
        if (direction==WalkerDirectionBottom) *x=(int32_t)((uint32_t)*x-1u);
        else if (direction==WalkerDirectionBottomLeft) *y=(int32_t)((uint32_t)*y+2u);
        else if (direction==WalkerDirectionLeft) *x=(int32_t)((uint32_t)*x+2u);
        else if (direction==WalkerDirectionTopLeft) *y=(int32_t)((uint32_t)*y-1u);
    }
    *tile=(uint32_t)*y*MapGridWidth+(uint32_t)*x+
        (uint32_t)*map->origin;
    return 1;
}

/* Native00481420 tests the low terrain BYTE and a nonzero DWORD distance. */
uint32_t BuildingHasAccessNeighbor(
    const RoadAccessMap *map,int32_t x,int32_t y,uint32_t size)
{
    const uint32_t base=(uint32_t)map->origin+
        (uint32_t)y*MapGridWidth+(uint32_t)x;
    for (uint32_t i=0;i<24;++i) {
        const uint32_t delta=(uint32_t)map->perimeterOffsets[size][i];
        if (delta==0) return 0;
        const uint32_t tile=base+delta;
        if ((map->terrain[tile]&TerrainFlagWater)!=0 && map->routingDistance[tile]!=0)
            return 1;
    }
    return 0;
}

/* Complete native0047FEB0; reused CommandMigration C. Only the first five
 * ranked networks are consulted; an unmatched road still qualifies at11. */
uint32_t MapClosestRoadWithinRadius(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t radius,uint32_t skip)
{
    uint32_t left=(uint32_t)x-(uint32_t)radius;
    uint32_t top=(uint32_t)y-(uint32_t)radius;
    uint32_t right=(uint32_t)x+size+(uint32_t)radius-1u;
    uint32_t bottom=(uint32_t)y+size+(uint32_t)radius-1u;
    if ((int32_t)left<0) left=0;
    if ((int32_t)top<0) top=0;
    if ((int32_t)right>=map->width) right=(uint32_t)map->width-1u;
    if ((int32_t)bottom>=map->height) bottom=(uint32_t)map->height-1u;
    uint32_t best=12,bestX=left,bestY=top;
    uint32_t tile=(uint32_t)map->origin+top*228u+left,bestTile=tile;
    *map->resultY=(int32_t)top;
    *map->lastTile=(int32_t)tile;
    if ((int32_t)top>(int32_t)bottom) return 0;
    do {
        uint32_t column=left;
        *map->resultX=(int32_t)column;
        while ((int32_t)column<=(int32_t)right) {
            if ((map->terrain[tile]&TerrainMaskWaterRoad)==TerrainFlagRoad && skip==0) {
                uint32_t rank=11;
                for (uint32_t i=0;i<5;++i)
                    if (map->preferredRegions[i].id==map->regionColor[tile]) {
                        rank=i;break;
                    }
                if (rank<best) {
                    best=rank;bestTile=tile;bestX=column;bestY=top;
                }
            }
            ++column;++tile;
            *map->resultX=(int32_t)column;
            *map->lastTile=(int32_t)tile;
        }
        ++top;tile+=left-right+227u;
        *map->resultY=(int32_t)top;
        *map->lastTile=(int32_t)tile;
    } while ((int32_t)top<=(int32_t)bottom);
    if (best>=12) return 0;
    *map->lastTile=(int32_t)bestTile;
    *map->resultX=(int32_t)bestX;*map->resultY=(int32_t)bestY;
    return 1;
}

/* Complete native0047FE60; reused CleanGeneratedLeaves65 C. */
uint32_t MapRoadExistsWithinDistance(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t distance)
{
    for (uint32_t radius=1;(int32_t)radius<=distance;++radius)
        if (MapClosestRoadWithinRadius(map,x,y,size,
                (int32_t)radius,0)!=0) return 1;
    return 0;
}
