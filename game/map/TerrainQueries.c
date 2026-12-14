#include "map/TerrainQueries.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "map/RoadAccess.h"
#include "simulation/FloodSimulation.h"
#include "map/OrientationIds.h"
#include "walker/WalkerMotionIds.h"

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004806A0. */
int32_t MapHasRoadAccessGranary(
    RoadAccessContext *context, int32_t x, int32_t y)
{
    return MapHasRoadAccess(context, x, y, 4);
}

/* Complete typed translation of Pharaoh.exe 0x00482720. */
int32_t MapRegionMatchesPredicate(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, MapTerrainPredicate predicate,
    void *userData, int32_t *resultX, int32_t *resultY)
{
    int32_t left = x - radius;
    int32_t right = x + size - 1 + radius;
    int32_t bottom = y + size - 1 + radius;
    uint32_t tile;

    *resultY = y - radius;
    if (left < 0) left = 0;
    if (*resultY < 0) *resultY = 0;
    if (right >= map->width) right = map->width - 1;
    if (bottom >= map->height) bottom = map->height - 1;
    tile = (uint32_t)map->origin +
        (uint32_t)*resultY * MapGridWidth + (uint32_t)left;
    for (;;) {
        if (*resultY > bottom) return 0;
        *resultX = left;
        if (left <= right) {
            do {
                if ((uint8_t)predicate(map->terrain[tile], userData) != 0u)
                    return 1;
                ++tile;
                ++*resultX;
            } while (*resultX <= right);
        }
        tile += (uint32_t)(left - right + MapGridWidth - 1);
        ++*resultY;
    }
}

/* Complete existing Unit01206/RvBounds C, relocated from the native map bank.
 * 004829B0 publishes end counters before reading tiles; do not early-return
 * when the threshold is reached, because subtraction is a wrapping DWORD. */
uint32_t MapRegionTerrainCountReached(
    const MapTerrainView *map,int32_t x,int32_t y,int32_t size,
    int32_t radius,uint32_t bits,int32_t required,
    int32_t *resultX,int32_t *resultY)
{
    int32_t left=(int32_t)((uint32_t)x-(uint32_t)radius);
    int32_t right=(int32_t)((uint32_t)x+(uint32_t)size+(uint32_t)radius-1u);
    int32_t top=(int32_t)((uint32_t)y-(uint32_t)radius);
    int32_t bottom=(int32_t)((uint32_t)y+(uint32_t)size+(uint32_t)radius-1u);
    if(left<0)left=0;
    if(top<0)top=0;
    if(right>=map->width)right=(int32_t)((uint32_t)map->width-1u);
    if(bottom>=map->height)bottom=(int32_t)((uint32_t)map->height-1u);
    *resultY=top;
    uint32_t index=(uint32_t)map->origin+(uint32_t)top*228u+(uint32_t)left;
    const uint32_t stride=(uint32_t)left-(uint32_t)right+227u;
    uint32_t remaining=(uint32_t)required;
    if(top<=bottom){
        uint32_t rows=(uint32_t)bottom-(uint32_t)top+1u;
        *resultY=(int32_t)(rows+(uint32_t)top);
        do {
            *resultX=left;
            if(left<=right){
                uint32_t columns=(uint32_t)right-(uint32_t)left+1u;
                uint32_t tile=index;index+=columns;
                *resultX=(int32_t)(columns+(uint32_t)left);
                do {if((map->terrain[tile]&bits)!=0u)--remaining;++tile;--columns;}while(columns!=0u);
            }
            index+=stride;--rows;
        }while(rows!=0u);
    }
    return remaining==0u || (remaining&UINT32_C(0x80000000))!=0u;
}


/* Complete leaf translation of Pharaoh.exe 0x0051CBA0; the native returns
   the direction in AL only. */
uint8_t MapGeneralDirection(
    int32_t fromX, int32_t fromY, int32_t toX, int32_t toY)
{
    if (toX < fromX) {
        if (toY < fromY) return 7;
        if (toY == fromY) return 6;
        return 5;
    }
    if (toX == fromX) {
        if (toY < fromY) return 0;
        if (toY > fromY) return 4;
        return 8;
    }
    if (toY < fromY) return 1;
    if (toY == fromY) return 2;
    return 3;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x00487DC0. */


/* Complete full-EAX C translation of Pharaoh.exe 0x00487E30. */


/* Complete typed translation of Pharaoh.exe 0x004ED0D0. */
void MapVisitDiamondRings(
    const MapGridGeometry *geometry, int32_t centerTile,
    int32_t radius, MapRingVisitor visitor, void *context)
{
    int32_t rawTop = centerTile / MapGridWidth;
    int32_t rawBottom = rawTop;
    const int32_t diagonal = centerTile % MapGridWidth - rawTop;
    int32_t ring;

    for (ring = 0; ring < radius; ++ring, --rawTop, ++rawBottom) {
        int32_t left = diagonal + rawTop;
        int32_t right = diagonal + rawBottom;
        int32_t top = rawTop;
        int32_t bottom = rawBottom;
        const int32_t leftInside = left >= geometry->diamondXMin;
        const int32_t rightInside = right <= geometry->diamondXMax;
        const int32_t topInside = top >= geometry->diamondYMin;
        const int32_t bottomInside = bottom <= geometry->diamondYMax;
        int32_t coordinate;

        if (!leftInside) left = geometry->diamondXMin;
        if (!rightInside) right = geometry->diamondXMax;
        if (!topInside) top = geometry->diamondYMin;
        if (!bottomInside) bottom = geometry->diamondYMax;
        if (topInside || bottomInside) {
            for (coordinate = left; coordinate <= right; ++coordinate) {
                if (topInside &&
                    (uint8_t)visitor((uint32_t)(coordinate +
                        top * MapGridWidth),
                        coordinate, top, context) == 0u) return;
                if (bottomInside && top < bottom &&
                    (uint8_t)visitor((uint32_t)(coordinate +
                        bottom * MapGridWidth),
                        coordinate, bottom, context) == 0u) return;
            }
        }
        if (leftInside || rightInside) {
            for (coordinate = top + 1; coordinate <= bottom - 1; ++coordinate) {
                if (leftInside &&
                    (uint8_t)visitor((uint32_t)(left +
                        coordinate * MapGridWidth),
                        left, coordinate, context) == 0u) return;
                if (rightInside && left < right &&
                    (uint8_t)visitor((uint32_t)(right +
                        coordinate * MapGridWidth),
                        right, coordinate, context) == 0u) return;
            }
        }
    }
}

static int32_t FreeLandTile(const int8_t *landRouting,
    const int16_t *buildingIds, int32_t tile)
{
    const int8_t routing = landRouting[tile];
    return routing >= 0 && routing < 5 &&
        (((uint8_t)routing & UINT8_C(1)) == 0) && buildingIds[tile] == 0;
}

/* Native004AD880 logical AL; all4 known direct users discard the return. */
bool MapFindNearestFreeLandTile(
    const MapGridGeometry *geometry, int32_t mapOrigin,
    const int8_t *landRouting, const int16_t *buildingIds,
    int32_t *x, int32_t *y)
{
    const int32_t inputX = *x;
    const int32_t inputY = *y;
    int32_t tile = mapOrigin + inputY * MapGridWidth + inputX;

    if (FreeLandTile(landRouting, buildingIds, tile)) {
        return true;
    }

    for (int32_t radius = 1; radius <= 227; ++radius) {
        const int32_t rawLeft = inputX - radius + geometry->diamondXMin;
        const int32_t rawRight = inputX + radius + geometry->diamondXMin;
        const int32_t rawTop = inputY - radius + geometry->diamondYMin;
        const int32_t rawBottom = inputY + radius + geometry->diamondYMin;
        const int32_t left = rawLeft < geometry->diamondXMin ?
            geometry->diamondXMin : rawLeft;
        const int32_t right = rawRight > geometry->diamondXMax ?
            geometry->diamondXMax : rawRight;
        const int32_t top = rawTop < geometry->diamondYMin ?
            geometry->diamondYMin : rawTop;
        const int32_t bottom = rawBottom > geometry->diamondYMax ?
            geometry->diamondYMax : rawBottom;

        if (rawTop >= geometry->diamondYMin && left <= right) {
            for (int32_t candidateX = left; candidateX <= right;
                 ++candidateX) {
                tile = candidateX + top * MapGridWidth;
                if (FreeLandTile(landRouting, buildingIds, tile)) {
                    *x = candidateX - geometry->diamondXMin;
                    *y = top - geometry->diamondYMin;
                    return true;
                }
            }
        }
        if (rawBottom <= geometry->diamondYMax && left <= right) {
            for (int32_t candidateX = left; candidateX <= right;
                 ++candidateX) {
                tile = candidateX + bottom * MapGridWidth;
                if (FreeLandTile(landRouting, buildingIds, tile)) {
                    *x = candidateX - geometry->diamondXMin;
                    *y = bottom - geometry->diamondYMin;
                    return true;
                }
            }
        }
        if (rawLeft >= geometry->diamondXMin && top <= bottom) {
            for (int32_t candidateY = top; candidateY <= bottom;
                 ++candidateY) {
                tile = left + candidateY * MapGridWidth;
                if (FreeLandTile(landRouting, buildingIds, tile)) {
                    *x = left - geometry->diamondXMin;
                    *y = candidateY - geometry->diamondYMin;
                    return true;
                }
            }
        }
        if (rawRight <= geometry->diamondXMax && top <= bottom) {
            for (int32_t candidateY = top; candidateY <= bottom;
                 ++candidateY) {
                tile = right + candidateY * MapGridWidth;
                if (FreeLandTile(landRouting, buildingIds, tile)) {
                    *x = right - geometry->diamondXMin;
                    *y = candidateY - geometry->diamondYMin;
                    return true;
                }
            }
        }
    }

    return false;
}

/* Returns nonzero when the native search ends on this tile; the result is
 * the actor, or kindCount + 1 for a flagged tile (0 when kindCount is -1). */
static int32_t RingSearchTile(const MapRingActorSearchContext *state,
    int32_t x, int32_t y, int32_t kindCount, const uint32_t *kinds,
    uint32_t flagMask, int32_t excludedActor, int32_t *result)
{
    int32_t kindIndex;
    const uint32_t tile = *state->searchTile;
    if (x < 0 || y < 0 || x >= state->width || y >= state->height) return 0;
    for (kindIndex = 0; kindIndex < kindCount; ++kindIndex) {
        int32_t actor = state->tileActorIds[tile];
        while (actor != 0) {
            if ((uint32_t)(uint8_t)state->walkers[actor].type ==
                    kinds[kindIndex] &&
                actor != excludedActor) {
                *result = actor;
                return 1;
            }
            actor = state->walkers[actor].nextWalkerIdOnSameTile;
        }
    }
    if ((state->tileFlags[tile] & TerrainFlagOutsideMap) == 0u &&
        (state->tileFlags[tile] & flagMask) != 0u) {
        *result = kindCount + 1;
        return 1;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004EB800. */
int32_t MapRingActorSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t kindCount, const uint32_t *kinds, uint32_t flagMask,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    int32_t excludedActor)
{
    int32_t ringNumber = 0;
    int32_t ringLength = 1;
    int32_t ringOrigin = state->gridStart + y * MapGridWidth + x;
    *foundX = x;
    *foundY = y;
    for (;;) {
        int32_t step, result;
        *state->searchTile = (uint32_t)ringOrigin;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchTile(state, *foundX, *foundY, kindCount,
                kinds, flagMask, excludedActor, &result)) return result;
            ++*state->searchTile;
            ++*foundX;
        }
        --*state->searchTile;
        --*foundX;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchTile(state, *foundX, *foundY, kindCount,
                kinds, flagMask, excludedActor, &result)) return result;
            *state->searchTile += MapGridWidth;
            ++*foundY;
        }
        *state->searchTile -= MapGridWidth;
        --*foundY;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchTile(state, *foundX, *foundY, kindCount,
                kinds, flagMask, excludedActor, &result)) return result;
            --*state->searchTile;
            --*foundX;
        }
        ++*state->searchTile;
        ++*foundX;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchTile(state, *foundX, *foundY, kindCount,
                kinds, flagMask, excludedActor, &result)) return result;
            *state->searchTile -= MapGridWidth;
            --*foundY;
        }
        *state->searchTile += MapGridWidth;
        ++*foundY;
        if (remainingRings == 0) return 0;
        ++ringNumber;
        ringLength += 2;
        ringOrigin -= MapGridWidth + 1;
        --*foundX;
        --*foundY;
        --remainingRings;
        if (ringNumber > MapGridWidth - 1) return 0;
    }
}

static int32_t SpiralCallbackTile(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    uint32_t callbackContext, MapRingTileCallback callback)
{
    const uint32_t tile = *state->searchTile;
    if (x < 0 || y < 0 || x >= state->width || y >= state->height) return 0;
    if ((state->tileFlags[tile] & TerrainFlagOutsideMap) != 0u) return 0;
    return callback(tile, callbackContext);
}

/* Complete typed translation of Pharaoh.exe 0x004EC0F0. */
int32_t MapSpiralCallbackSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    uint32_t callbackContext, MapRingTileCallback callback)
{
    int32_t ringNumber = 0;
    int32_t ringLength = 1;
    uint32_t ringOrigin = (uint32_t)state->gridStart +
        (uint32_t)y * MapGridWidth + (uint32_t)x;
    *foundX = x;
    *foundY = y;
    for (;;) {
        int32_t step, result;
        *state->searchTile = ringOrigin;
        for (step = 0; step < ringLength; ++step) {
            result = SpiralCallbackTile(state, *foundX, *foundY,
                callbackContext, callback);
            if (result != 0) return result;
            ++*state->searchTile;
            ++*foundX;
        }
        --*state->searchTile;
        --*foundX;
        for (step = 0; step < ringLength; ++step) {
            result = SpiralCallbackTile(state, *foundX, *foundY,
                callbackContext, callback);
            if (result != 0) return result;
            *state->searchTile += MapGridWidth;
            ++*foundY;
        }
        *state->searchTile -= MapGridWidth;
        --*foundY;
        for (step = 0; step < ringLength; ++step) {
            result = SpiralCallbackTile(state, *foundX, *foundY,
                callbackContext, callback);
            if (result != 0) return result;
            --*state->searchTile;
            --*foundX;
        }
        ++*state->searchTile;
        ++*foundX;
        for (step = 0; step < ringLength; ++step) {
            result = SpiralCallbackTile(state, *foundX, *foundY,
                callbackContext, callback);
            if (result != 0) return result;
            *state->searchTile -= MapGridWidth;
            --*foundY;
        }
        *state->searchTile += MapGridWidth;
        ++*foundY;
        if (remainingRings == 0) return 0;
        ++ringNumber;
        ringLength += 2;
        ringOrigin -= MapGridWidth + 1u;
        --*foundX;
        --*foundY;
        --remainingRings;
        if (ringNumber >= MapGridWidth) return 0;
    }
}

/* Returns nonzero when the native search stops on this tile; *result is
   its return value (kindCount + 1 for terrain may itself be 0). */
static int32_t RingSearchActorStateTile(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t kindCount, const uint32_t *kinds, uint32_t flagMask,
    int32_t excludedActor, uint32_t actionState, int32_t checkTerrain,
    int32_t *result)
{
    const uint32_t tile = *state->searchTile;
    if (x < 0 || y < 0 || x >= state->width || y >= state->height) return 0;
    for (int32_t kindIndex = 0; kindIndex < kindCount; ++kindIndex) {
        int32_t actor = state->tileActorIds[tile];
        while (actor != 0) {
            const WalkerRecord *walker = &state->walkers[actor];
            if ((uint32_t)walker->type == kinds[kindIndex] &&
                actor != excludedActor &&
                (uint32_t)walker->actionState == actionState) {
                *result = actor;
                return 1;
            }
            actor = walker->nextWalkerIdOnSameTile;
        }
    }
    if (checkTerrain != 0 &&
        (state->tileFlags[tile] & TerrainFlagOutsideMap) == 0u &&
        (state->tileFlags[tile] & flagMask) != 0u) {
        *result = (int32_t)((uint32_t)kindCount + 1u);
        return 1;
    }
    return 0;
}

/* Complete full-EAX zero-direct-callee C translation of Pharaoh.exe
 * 0x004EBC90. The native global result-Y decrement after the second edge is
 * intentionally distinct from the caller-provided foundY output. */
int32_t MapRingActorStateSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t kindCount, const uint32_t *kinds, uint32_t flagMask,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    int32_t excludedActor, uint32_t actionState,
    int32_t *globalResultY)
{
    int32_t ringNumber = 0;
    int32_t ringLength = 1;
    int32_t ringOrigin = state->gridStart + y * MapGridWidth + x;
    *foundX = x;
    *foundY = y;
    for (;;) {
        int32_t step, result = 0;
        *state->searchTile = (uint32_t)ringOrigin;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchActorStateTile(state, *foundX, *foundY,
                kindCount, kinds, flagMask, excludedActor, actionState, 1,
                &result)) return result;
            ++*state->searchTile;
            ++*foundX;
        }
        --*state->searchTile;
        --*foundX;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchActorStateTile(state, *foundX, *foundY,
                kindCount, kinds, flagMask, excludedActor, actionState, 0,
                &result)) return result;
            *state->searchTile += MapGridWidth;
            ++*foundY;
        }
        *state->searchTile -= MapGridWidth;
        --*globalResultY;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchActorStateTile(state, *foundX, *foundY,
                kindCount, kinds, flagMask, excludedActor, actionState, 0,
                &result)) return result;
            --*state->searchTile;
            --*foundX;
        }
        ++*state->searchTile;
        ++*foundX;
        for (step = 0; step < ringLength; ++step) {
            if (RingSearchActorStateTile(state, *foundX, *foundY,
                kindCount, kinds, flagMask, excludedActor, actionState, 0,
                &result)) return result;
            *state->searchTile -= MapGridWidth;
            --*foundY;
        }
        *state->searchTile += MapGridWidth;
        ++*foundY;
        if (remainingRings == 0) return 0;
        ++ringNumber;
        ringLength += 2;
        ringOrigin -= MapGridWidth + 1;
        --*foundX;
        --*foundY;
        --remainingRings;
        if (ringNumber >= MapGridWidth) return 0;
    }
}



static int WaterTileIsFree(const MapWaterSearch *map,
                              int32_t x, int32_t y)
{
    const int32_t offset = y * MapGridWidth + x;
    return map->water[offset] >= 0 && map->walkerIds[offset] == 0;
}

static int SelectFreeWaterTile(const MapWaterSearch *map,
                                  int32_t tileX, int32_t tileY,
                                  int32_t *x, int32_t *y)
{
    if (!WaterTileIsFree(map, tileX, tileY)) return 0;
    *x = tileX - map->minimumX;
    *y = tileY - map->minimumY;
    return 1;
}



/* Complete logical-byte translation of Pharaoh.exe 0x00487260. */


/* Complete full-EAX translation of Pharaoh.exe 0x00487300. */


/* Complete full-EAX translation of Pharaoh.exe 0x00487390. */


int32_t MapFerryLandingAt(
    const FerryLandingQueries *map, int32_t x, int32_t y)
{
    int32_t tile;
    int32_t buildingId;

    if (map->viewOrientation == OrientationLeft) --y;
    else if (map->viewOrientation == OrientationBottom) { --x; --y; }
    else if (map->viewOrientation == OrientationRight) --x;

    if (x < 0 || y < 0 || x + 1 >= map->width || y + 1 >= map->height)
        return 999;
    tile = map->origin + y * MapGridWidth + x;
    buildingId = map->buildingIds[tile];
    if (buildingId == 0 || map->buildings[buildingId].buildingType != FerryLanding)
        return 0;
    if (map->buildingIds[tile + 1] != buildingId ||
        map->buildingIds[tile + MapGridWidth] != buildingId ||
        map->buildingIds[tile + MapGridWidth + 1] != buildingId)
        return 0;
    return 1;
}

/* Complete full-EAX translation of Pharaoh.exe 0x00486CF0. */
int32_t MapIsFerryLandingAtOffset(
    const FerryLandingQueries *map, int32_t gridOffset)
{
    const int32_t relative = gridOffset - map->origin;
    return MapFerryLandingAt(
        map, relative % MapGridWidth,
        relative / MapGridWidth);
}

int32_t MapFindUnmarkedTile(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t radius,
    int32_t *resultTile, int32_t *resultX, int32_t *resultY)
{
    int32_t minimumX = x - radius;
    int32_t maximumX = x + size - 1 + radius;
    int32_t minimumY = y - radius;
    int32_t maximumY = y + size - 1 + radius;
    int32_t row;

    if (minimumX < 0) minimumX = 0;
    if (minimumY < 0) minimumY = 0;
    if (maximumX >= width) maximumX = width - 1;
    if (maximumY >= height) maximumY = height - 1;
    /* Native stores the cells as it steps: past the end they hold the
       maximum plus one. */
    *resultY = minimumY;
    *resultTile = origin + minimumY * MapGridWidth + minimumX;
    for (row = minimumY; row <= maximumY;) {
        int32_t column = minimumX;
        *resultX = column;
        while (column <= maximumX) {
            if (marks[*resultTile] == 0) return 1;
            ++column;
            *resultX = column;
            ++*resultTile;
        }
        ++row;
        *resultTile += minimumX - maximumX + MapGridWidth - 1;
        *resultY = row;
    }
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x00480060. */
int32_t MapFindUnmarkedTileWithinRadius(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t maximumRadius,
    int32_t *resultTile, int32_t *resultX, int32_t *resultY)
{
    int32_t radius;
    for (radius = 1; radius <= maximumRadius; ++radius) {
        if (MapFindUnmarkedTile(marks, origin, width, height,
            x, y, size, radius, resultTile, resultX, resultY)) return 1;
    }
    return 0;
}









/* Complete logical-byte C translation of Pharaoh.exe 0x004467A0. */
bool MapWaterFindFreeTile(
    const MapWaterSearch *map, int32_t *x, int32_t *y)
{
    if (map->water[map->origin + *y * MapGridWidth + *x] >= 0 &&
        map->walkerIds[map->origin + *y * MapGridWidth + *x] == 0)
        return true;

    int32_t left = *x - 1 + map->minimumX;
    int32_t right = *x + 1 + map->minimumX;
    int32_t top = *y - 1 + map->minimumY;
    int32_t bottom = *y + 1 + map->minimumY;
    for (int32_t radius = 1; radius < MapGridWidth;
         ++radius, --left, ++right, --top, ++bottom) {
        const int32_t firstX = left < map->minimumX ? map->minimumX : left;
        const int32_t lastX = right > map->maximumX ? map->maximumX : right;
        const int32_t firstY = top < map->minimumY ? map->minimumY : top;
        const int32_t lastY = bottom > map->maximumY ? map->maximumY : bottom;

        if (top >= map->minimumY)
            for (int32_t tileX = firstX; tileX <= lastX; ++tileX)
                if (SelectFreeWaterTile(map, tileX, firstY, x, y))
                    return true;
        if (bottom <= map->maximumY)
            for (int32_t tileX = firstX; tileX <= lastX; ++tileX)
                if (SelectFreeWaterTile(map, tileX, lastY, x, y))
                    return true;
        if (left >= map->minimumX)
            for (int32_t tileY = firstY; tileY <= lastY; ++tileY)
                if (SelectFreeWaterTile(map, firstX, tileY, x, y))
                    return true;
        if (right <= map->maximumX)
            for (int32_t tileY = firstY; tileY <= lastY; ++tileY)
                if (SelectFreeWaterTile(map, lastX, tileY, x, y))
                    return true;
    }
    return false;
}

/* Complete C translation of Pharaoh.exe 0x004816B0. */


/* Complete C translation of Pharaoh.exe 0x00481770. */


/* Complete C translation of Pharaoh.exe 0x00487730. */


/* Complete C translation of Pharaoh.exe 0x00487790. */


/* Complete C translation of Pharaoh.exe 0x0051C5F0. */


/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x0051C390. */
int32_t MapCanPlaceRoadUnderCanal(
    const uint32_t *terrain, const int32_t *imageIds,
    int32_t canalGroupFirstImage, int32_t viewOrientation,
    int32_t tile)
{
    int32_t imageOffset = imageIds[tile] - canalGroupFirstImage;
    int32_t eastWest;

    if (imageOffset > 47) imageOffset -= 48;
    switch (imageOffset) {
        case 0: case 7: case 9: case 15: case 17:
        case 19: case 21: case 28: case 30: case 36:
        case 38: case 40: case 42: case 44: case 46:
            eastWest = 1;
            break;
        case 1: case 6: case 8: case 16: case 18:
        case 20: case 22: case 27: case 29: case 37:
        case 39: case 41: case 43: case 45: case 47:
            eastWest = 0;
            break;
        default:
            return 0;
    }
    if (viewOrientation == OrientationRight || viewOrientation == OrientationLeft)
        eastWest ^= 1;
    if (eastWest != 0) {
        if ((terrain[tile + 1] & TerrainFlagRoad) != 0) return 0;
        if ((terrain[tile - 1] & TerrainFlagRoad) != 0) return 0;
    } else {
        if ((terrain[tile - MapGridWidth] & TerrainFlagRoad) != 0) return 0;
        if ((terrain[tile + MapGridWidth] & TerrainFlagRoad) != 0) return 0;
    }
    return 1;
}









/* Complete C translation of Pharaoh.exe 0x00487D00. */


/* Complete C translation of Pharaoh.exe 0x00477BD0. */
void EditorTileSetFloodplain(uint32_t *terrain,
    const uint8_t *blockedTiles, int32_t mapOrigin,
    int32_t x, int32_t y, int32_t *lastTile, int32_t *terrainChanged)
{
    const uint32_t tile = (uint32_t)mapOrigin +
        (uint32_t)y * MapGridWidth + (uint32_t)x;
    *lastTile = (int32_t)tile;
    if (blockedTiles[tile] == 0) {
        *terrainChanged = 1;
        terrain[tile] = (terrain[tile] & (~TerrainMaskSurfaceKinds|TerrainFlagFloodplain)) | TerrainFlagFloodplain;
    }
}

/* Complete C translation of Pharaoh.exe 0x0051C620. */


/* Complete C translations of Pharaoh.exe 0x0047ED00 and 0x0047ED30. */
int32_t MapTerrainHasAdjacentX(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    if ((terrain[offset + 1] & mask) != 0) return 1;
    return (terrain[offset - 1] & mask) != 0;
}

int32_t MapTerrainHasAdjacentY(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    if ((terrain[offset - MapGridWidth] & mask) != 0) return 1;
    return (terrain[offset + MapGridWidth] & mask) != 0;
}

/* Complete C translations of Pharaoh.exe 0x00484F00, 0x00484F20 and
 * 0x00484F40. */






/* Complete logical-byte translations of Pharaoh.exe 0x0047B8E0 and
 * 0x0047B920. */
uint8_t MapTileIsBuildableForEditorAt(
    const uint32_t *terrain, const int8_t *heightValues, int32_t offset)
{
    if ((terrain[offset] & TerrainFlagFloodplain) != 0) return 0;
    if (heightValues[offset] > 4) return 1;
    if (heightValues[offset] < 1) return 0;
    return (uint8_t)((terrain[offset] >> 13) & 1u);
}



/* Complete logical-byte translation of Pharaoh.exe 0x0047A1F0. */


/* Complete logical-byte translation of Pharaoh.exe 0x0047A1C0, reused from
 * the prior LostTomb MapSweepHasPassed.c owner. */


/* Complete C translation of Pharaoh.exe 0x0047ED60. */
int32_t MapWaterCornerAt(
    const uint32_t *terrain, int32_t offset)
{
    return (terrain[offset - MapGridWidth] & TerrainFlagWater) != 0 &&
        (terrain[offset + 1] & TerrainFlagWater) != 0 &&
        (terrain[offset + MapGridWidth] & TerrainFlagWater) != 0 &&
        (terrain[offset - 1] & TerrainFlagWater) != 0;
}

/* Complete C translation of Pharaoh.exe 0x0047E090. */
int32_t MapDiagonalPairHasMask(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    return ((terrain[offset - MapGridWidth] & mask) != 0 ||
            (terrain[offset + MapGridWidth] & mask) != 0) &&
        ((terrain[offset + 1] & mask) != 0 ||
         (terrain[offset - 1] & mask) != 0);
}

/* Complete C translation of Pharaoh.exe 0x004872C0. */


/* Complete C translations of Pharaoh.exe 0x0047EC80 and 0x0047ECC0. */
uint8_t MapCardinalNeighborCount(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    uint8_t count = 0;
    count += (terrain[offset - MapGridWidth] & mask) != 0;
    count += (terrain[offset + 1] & mask) != 0;
    count += (terrain[offset + MapGridWidth] & mask) != 0;
    count += (terrain[offset - 1] & mask) != 0;
    return count;
}

uint8_t MapDiagonalNeighborCount(
    const uint32_t *terrain, int32_t offset, uint32_t mask)
{
    uint8_t count = 0;
    count += (terrain[offset - MapGridWidth + 1] & mask) != 0;
    count += (terrain[offset + MapGridWidth + 1] & mask) != 0;
    count += (terrain[offset + MapGridWidth - 1] & mask) != 0;
    count += (terrain[offset - MapGridWidth - 1] & mask) != 0;
    return count;
}

static int32_t PatternHasMask(const uint32_t *terrain, int32_t mapOrigin,
    int32_t x, int32_t y, const int32_t patternOffsets[][24],
    int32_t pattern, uint32_t mask)
{
    int32_t index;
    const int32_t base = mapOrigin + y * MapGridWidth + x;
    for (index = 0; index < 24 && patternOffsets[pattern][index] != 0; ++index)
        if ((terrain[base + patternOffsets[pattern][index]] & mask) != 0) return 1;
    return 0;
}

/* Complete C translations of Pharaoh.exe 0x00481000 and 0x00480770. */
int32_t MapPatternHasWater(
    const uint32_t *terrain, int32_t mapOrigin, int32_t x, int32_t y,
    const int32_t patternOffsets[][24], int32_t pattern)
{
    return PatternHasMask(terrain, mapOrigin, x, y, patternOffsets, pattern, TerrainFlagWater);
}

int32_t MapPatternHasWall(
    const uint32_t *terrain, int32_t mapOrigin, int32_t x, int32_t y,
    const int32_t patternOffsets[][24], int32_t pattern)
{
    return PatternHasMask(terrain, mapOrigin, x, y, patternOffsets, pattern, TerrainFlagWall);
}

/* Complete logical-byte translation of Pharaoh.exe 0x0043F3A0. */
uint8_t ConstructionVenuePattern(
    int32_t x, int32_t y, int32_t size,
    const uint8_t *const patternsBySize[4])
{
    if (size < 2 || size > 5) return 1;
    return patternsBySize[size - 2][x * size + y];
}



/* Complete C translation of Pharaoh.exe 0x004775F0. */


static void AreaBounds(const MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius,
    int32_t *left, int32_t *top, int32_t *right, int32_t *bottom)
{
    *left = x - radius;
    *top = y - radius;
    *right = x + size - 1 + radius;
    *bottom = y + size - 1 + radius;
    if (*left < 0) *left = 0;
    if (*top < 0) *top = 0;
    if (*right >= map->width) *right = map->width - 1;
    if (*bottom >= map->height) *bottom = map->height - 1;
}

static void MapAreaApply(MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    int32_t useAnd, MapAreaCursor *cursor)
{
    int32_t left, top, right, bottom, row, column;
    AreaBounds(map, x, y, size, radius, &left, &top, &right, &bottom);
    (*cursor->offset) = map->origin + top * MapGridWidth + left;
    (*cursor->y) = top;
    if (top > bottom) return;
    (*cursor->y) = bottom + 1;
    for (row = top; row <= bottom; ++row) {
        (*cursor->x) = left;
        for (column = left; column <= right; ++column) {
            if (useAnd) map->terrain[(*cursor->offset)] &= mask;
            else map->terrain[(*cursor->offset)] |= mask;
            ++(*cursor->offset);
            ++(*cursor->x);
        }
        (*cursor->offset) += MapGridWidth - (right - left + 1);
    }
}

/* Complete C translations of Pharaoh.exe 0x004824B0 and 0x00482580. */
void MapTerrainOrArea(MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor)
{
    MapAreaApply(map, x, y, size, radius, mask, 0, cursor);
}

void MapTerrainAndArea(MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor)
{
    MapAreaApply(map, x, y, size, radius, mask, 1, cursor);
}



/* Complete C translations of Pharaoh.exe 0x00482650 and 0x004828E0. */










/* Complete logical-byte translation of Pharaoh.exe 0x0046F930. */


/* Complete typed translation of Pharaoh.exe 0x0046FC30. */
void MapTerrainInitializeOutside(
    const MapGridGeometry *geometry, uint32_t *terrain)
{
    for (int32_t y = 0; y < MapGridWidth; ++y) {
        for (int32_t x = 0; x < MapGridWidth; ++x) {
            if (MapGridIsInside(geometry, x, y) == 0u) {
                terrain[y * MapGridWidth + x] = (TerrainFlagTree|TerrainFlagWater|TerrainFlagOutsideMap);
            }
        }
    }
}

/* Complete logical translation of Pharaoh.exe 0x0046F9A0. The native
 * result is true when an inside anchor expanded by size crosses its nearest
 * diamond boundary; the historical "IsInsideSize" name was misleading. */


/* Complete logical translation of Pharaoh.exe 0x00475670. */


/* Complete C translation of Pharaoh.exe 0x00468790. */
void MapWaterSupplyClearCanals(
    const uint32_t *terrain, uint8_t *propertyFlags,
    uint8_t *canalWater, uint32_t *imageIds,
    const int16_t *buildingIds,
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t gridStart, int32_t gridWidth, int32_t gridHeight,
    int32_t gridBorderSize, int32_t firstDryCanalImage)
{
    int32_t tile = gridStart;
    int32_t y;
    for (y = 0; y < gridHeight; ++y) {
        int32_t x;
        for (x = 0; x < gridWidth; ++x, ++tile) {
            const uint32_t flags = terrain[tile];
            int32_t buildingId;
            if ((flags & TerrainFlagWater) != 0 || (flags & TerrainFlagCanal) == 0) continue;
            buildingId = buildingIds[tile];
            if (buildingId == 0 ||
                buildings[buildingId].buildingType == Roadblock) {
                canalWater[tile] = 0;
                if ((propertyFlags[tile] & 0x80u) == 0 &&
                    buildingId == 0 &&
                    (int32_t)imageIds[tile] < firstDryCanalImage) {
                    imageIds[tile] += 48u;
                }
            }
        }
        tile += gridBorderSize;
    }
}

/* Complete C translation of Pharaoh.exe 0x00475B80. */
void MapPropertyInitAlternateTerrain(
    const uint8_t *randomValues, uint8_t *propertyFlags,
    uint32_t *imageIds, int32_t rowCount,
    const int32_t *rowXStart, const int32_t *rowXEnd,
    const int32_t *rowStartOffset, int32_t firstGrassImage)
{
    int32_t row;
    for (row = 0; row < rowCount; ++row) {
        int32_t tile = rowStartOffset[row];
        int32_t remaining = rowXEnd[row] - rowXStart[row];
        while (remaining > 0) {
            const uint8_t random = randomValues[tile];
            imageIds[tile] = (uint32_t)((random & 7u) + firstGrassImage);
            if ((random & 1u) != 0) propertyFlags[tile] |= 0x20u;
            ++tile;
            --remaining;
        }
    }
}




/* Complete C translation of Pharaoh.exe 0x00477960. */
void EditorTileClear(uint32_t *terrain,
    uint8_t *overlayValues, uint8_t *propertyFlags,
    int16_t *buildingIds, int16_t *secondaryIds,
    uint8_t *secondaryValues, uint8_t *tileStates,
    int32_t gridStart, int32_t x, int32_t y,
    int32_t *selectedTile, int32_t *changed, int32_t *blocked)
{
    const int32_t tile = gridStart + y * 228 + x;
    uint32_t flags = terrain[tile];
    uint8_t value;

    *selectedTile = tile;
    if (flags == 0) {
        *blocked = 1;
        return;
    }
    overlayValues[tile] = 0;
    terrain[tile] = flags & ~TerrainMaskSurfaceKinds;
    value = propertyFlags[tile];
    buildingIds[tile] = 0;
    propertyFlags[tile] = value & 0xe0u;
    value = tileStates[tile];
    secondaryIds[tile] = 0;
    secondaryValues[tile] = 0;
    tileStates[tile] = (value & 0xc0u) | 0x40u;
    *changed = 1;
}

/* Complete logical translation of Pharaoh.exe 0x00477D40. */
uint32_t EditorTileDeepWaterEdge(
    const uint32_t *terrain, int32_t gridStart, int32_t x, int32_t y)
{
    static const int32_t delta[8] = {
        -228, -227, 1, 229, 228, 227, -1, -229
    };
    const int32_t tile = gridStart + y * 228 + x;
    int32_t direction;
    if ((terrain[tile] & TerrainFlagWater) == 0 ||
        (terrain[tile] & TerrainFlagDeepWater) == 0) return 0;
    for (direction = WalkerDirectionTop; direction < 8; ++direction)
        if ((terrain[tile + delta[direction]] & TerrainFlagDeepWater) == 0) return 1;
    return 0;
}



static void MapRandomGenerateNext(MapRandomState *random)
{
    int32_t shift;
    random->pool[random->poolIndex++] = random->random17bit;
    if (random->poolIndex >= 100) random->poolIndex = 0;
    for (shift = 0; shift < 31; ++shift) {
        const uint32_t feedback1 = ((random->iv1 >> 4) ^ random->iv1) & 1u;
        const uint32_t feedback2 = ((random->iv2 >> 4) ^ random->iv2) & 1u;
        random->iv1 >>= 1;
        random->iv2 >>= 1;
        if (feedback1 != 0) random->iv1 |= 0x40000000u;
        if (feedback2 != 0) random->iv2 |= 0x40000000u;
    }
    random->random13bit = random->iv1 & 7u;
    random->random17bit = random->iv1 & 0x7fu;
    random->random115bit = random->iv1 & 0x7fffu;
    random->random23bit = random->iv2 & 7u;
    random->random27bit = random->iv2 & 0x7fu;
    random->random215bit = random->iv2 & 0x7fffu;
}

/* Complete C translation of Pharaoh.exe 0x0046FC80, adapted from the
 * complete prior LostTomb owner MapRandomInit.c and its inline RNG. */
void MapRandomInit(
    uint8_t randomValues[MapGridWidth * MapGridWidth],
    MapRandomState *random)
{
    int32_t offset;
    for (offset = 0;
         offset < MapGridWidth * MapGridWidth; ++offset) {
        MapRandomGenerateNext(random);
        randomValues[offset] = (uint8_t)random->iv1;
    }
}

/* Complete logical-byte C translation of Pharaoh.exe 0x00470900. */
uint8_t ConstructionAreaHasEntryPoint(
    const ConstructionEntryPoints *points,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    const int32_t left = x1 < x2 ? x1 : x2;
    const int32_t right = x1 > x2 ? x1 : x2;
    const int32_t top = y1 < y2 ? y1 : y2;
    const int32_t bottom = y1 > y2 ? y1 : y2;
    int32_t index;
    for (index = 0; index < 4; ++index)
        if (points->primaryX[index] >= left &&
            points->primaryX[index] <= right &&
            points->primaryY[index] >= top &&
            points->primaryY[index] <= bottom) return 1;
    for (index = 0; index < 4; ++index)
        if (points->secondaryX[index] >= left &&
            points->secondaryX[index] <= right &&
            points->secondaryY[index] >= top &&
            points->secondaryY[index] <= bottom) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0047D4D0, reused from the complete
 * prior LostTomb ConstructionMarks49.c owner. */
void ConstructionMarkCurrentSquare(
    uint8_t *propertyFlags, int32_t cursorOffset,
    int32_t footprintWidth, int32_t footprintHeight,
    const int32_t squareOffsets[6][6], int32_t *constructionPlaceOk)
{
    int32_t row;
    *constructionPlaceOk = 1;
    for (row = 0; row < footprintHeight; ++row) {
        int32_t column;
        for (column = 0; column < footprintWidth; ++column)
            propertyFlags[cursorOffset + squareOffsets[row][column]] |= 0x10u;
    }
}



/* Complete C translations of Pharaoh.exe 0x0047CF00 and 0x0047D1F0,
 * reused from the prior LostTomb BuildingFootprint.c owner. */




/* Complete C translation of Pharaoh.exe 0x0047D060, verified against REA and
 * the prior LostTomb MenuDragFootprint.c owner. */
/* 3x3 grid offsets, the shore edge of each of the four orientations, and
 * the two tiles beyond that edge which must also be water. */
const int32_t waterSize3FootprintOffsets[9]={0,1,2,228,229,230,456,457,458};
const int32_t waterSize3OrientationMasks[4][9]={
    {1,1,1,0,0,0,0,0,0},{0,0,1,0,0,1,0,0,1},{0,0,0,0,0,0,1,1,1},{1,0,0,1,0,0,1,0,0}};
const int32_t waterSize3AccessOffsets[4][2]={{-1,3},{-226,686},{459,455},{-228,684}};

int32_t MapWaterDetermineOrientationSize3(
    WaterOrientationMap *map, int32_t x, int32_t y,
    uint8_t rotateWithView)
{
    int32_t candidate;
    if (rotateWithView == 1 && *map->viewOrientation != OrientationTop) {
        if (*map->viewOrientation == OrientationLeft) y -= 2;
        else if (*map->viewOrientation == OrientationBottom) {
            x -= 2;
            y -= 2;
        } else if (*map->viewOrientation == OrientationRight) x -= 2;
    }
    if (x < 0 || y < 0 || x + 2 >= *map->width || y + 2 >= *map->height)
        return 999;
    const int32_t base = *map->origin + y * MapGridWidth + x;
    *map->adjustedOrientation = OrientationTop;
    for (candidate = 0; candidate < 4; ++candidate) {
        int32_t validCells = 0;
        int32_t markedCells = 0;
        int32_t index;
        for (index = 0; index < 9; ++index) {
            const int32_t tile = base + map->footprintOffsets[index];
            const uint32_t flags = map->terrain[tile];
            if (map->orientationMasks[candidate][index] == 0) {
                if ((flags & (TerrainFlagWater|TerrainFlagFloodplain)) != 0) break;
                const struct FloodTile *const flood = map->floodTiles[tile];
                if (flood != NULL && flood->isFloodplain == 0u) break;
                if ((flags & TerrainFlagRoad) == 0 && (flags & TerrainMaskObstacle) == 0) {
                    if ((flags & TerrainFlagBuilding) != 0) ++markedCells;
                } else {
                    ++markedCells;
                }
            } else {
                if ((flags & TerrainFlagWater) == 0) break;
                if ((flags & TerrainFlagRoad) != 0) ++markedCells;
                if ((flags & TerrainFlagTree) != 0) ++markedCells;
            }
            ++validCells;
        }
        if ((map->terrain[base + map->accessOffsets[candidate][0]] & TerrainFlagWater) == 0 ||
            (map->terrain[base + map->accessOffsets[candidate][1]] & TerrainFlagWater) == 0)
            validCells = 0;
        if (validCells == 9) {
            int32_t adjusted = candidate - *map->viewOrientation / 2;
            if (adjusted < 0) adjusted += 4;
            *map->rawOrientation = candidate;
            *map->adjustedOrientation = adjusted;
            return markedCells;
        }
        *map->adjustedOrientation = candidate + 1;
    }
    return 999;
}

_Static_assert(sizeof(WalkerRecord)==388 && offsetof(WalkerRecord,nextWalkerIdOnSameTile)==8 && offsetof(WalkerRecord,type)==10,"native ring-search walker view");
