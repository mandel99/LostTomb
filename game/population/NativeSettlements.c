/* Native settlements from map images (Pharaoh.exe 0x0046D480). */
#include "population/NativeSettlements.h"
#include "ui/MenuModeIds.h"
#include "map/TerrainFlags.h"

#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

enum {
     Meeting = 0x59, Crops = 0x5d, MaxMeetings = 499, GridWidth = 228
};

static BuildingTypeRecord *Building(NativeSettlementContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static void ConvertTile(NativeSettlementContext *c, int32_t offset, int32_t x, int32_t y)
{
    int32_t variant = c->tileVariant[offset] & 1, type, id;
    int32_t *image = &c->images[offset];
    BuildingTypeRecord *b;
    if (*c->mapEditorMode == EditorModeMapEditor)
        variant = 0;
    if (*image == *c->hutImage) {
        type = NativeHut;
        *image = *c->nativeGroup;
    } else if (*image == *c->hutImage + 1) {
        type = NativeHut;
        *image = *c->nativeGroup + 1;
    } else if (*image == *c->meetingImage) {
        type = Meeting;
        *image = *c->nativeGroup + 2;
    } else if (*image == *c->cropsImage) {
        type = Crops;
        *image = *c->cropsGroup + variant;
    } else {
        c->clearTiles(c->user, 0, x, y);
        return;
    }
    id = c->allocate(c->user, 1, type, x, y, 0, 0);
    c->buildingIds[offset] = (int16_t)id;
    b = Building(c, id);
    b->state = BuildingStateInUse;
    if (type == Crops) {
        b->nativeCropsVariant = (int16_t)variant;
    } else if (type == Meeting) {
        ScenarioPlayerRuntime *p;
        c->buildingIds[offset + 1] = (int16_t)id;
        c->buildingIds[offset + GridWidth] = (int16_t)id;
        c->buildingIds[offset + GridWidth + 1] = (int16_t)id;
        b->houseSentiment = 100;
        if (*c->mapEditorMode == EditorModeGame)
            c->landMark(c->user, b->x, b->y, 2, 6);
        else
            c->landUnmark(c->user, b->x, b->y, 2, 8);
        p = (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
        if (p->meetingPointX == 0) {
            p->meetingPointX = b->x;
            p->meetingPointY = b->y;
        }
    } else {
        const int32_t editor = *c->mapEditorMode;
        b->houseSentiment = 100;
        b->walkerSpawnDelay = (uint8_t)variant;
        if (editor == 0)
            c->landMark(c->user, b->x, b->y, 1, 3);
        else
            c->landUnmark(c->user, b->x, b->y, 1, 5);
    }
}

static int32_t Difference(int32_t a, int32_t b)
{
    return a > b ? a - b : b > a ? b - a : 0;
}

void NativeSettlementsBuild(NativeSettlementContext *c)
{
    int32_t y, offset = *c->gridStart, highest, id, count = 0;
    for (y = 0; y < *c->mapHeight; ++y) {
        int32_t x;
        for (x = 0; x < *c->mapWidth; ++x, ++offset)
            if ((c->terrain[offset] & TerrainFlagBuilding) && c->buildingIds[offset] == 0)
                ConvertTile(c, offset, x, y);
        offset += *c->gridRowSkip;
    }
    highest = *c->highestBuilding;
    *c->meetingCount = 0;
    if (highest <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        const BuildingTypeRecord *b = Building(c, id);
        if (b->state == BuildingStateInUse && b->buildingType == Meeting) {
            c->meetingIds[count++] = (int16_t)id;
            *c->meetingCount = count;
            if (count > MaxMeetings) {
                *c->meetingCount = MaxMeetings;
                count = MaxMeetings;
            }
        }
    }
    if (count <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        BuildingTypeRecord *b = Building(c, id);
        int32_t best = 1000, nearest = 0, i;
        if (b->state != BuildingStateInUse || b->buildingType != NativeHut)
            continue;
        *c->meetingScanCount = 0;
        for (i = 0; i < count; ++i) {
            const int32_t meeting = c->meetingIds[i];
            const BuildingTypeRecord *m = Building(c, meeting);
            int32_t d;
            *c->meetingScanCount = count;
            *c->distanceX = Difference(b->x, m->x);
            *c->distanceY = Difference(b->y, m->y);
            d = *c->distanceY <= *c->distanceX ? *c->distanceX : *c->distanceY;
            if (d < best) {
                nearest = meeting;
                best = d;
            }
        }
        b->subtype = (int16_t)nearest;
    }
}
