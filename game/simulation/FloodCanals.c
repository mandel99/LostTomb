/* Canal filling from the flood lists and the flood prediction message. */
#include "map/TerrainFlags.h"
#include "simulation/FloodCanals.h"
#include "building/BuildingTypeIds.h"

#include "core/MemoryFill.h"
#include "simulation/FloodSimulation.h"
#include "ui/MessageIds.h"
#include "simulation/FloodStateIds.h"
#include "scenario/PlayerRecord.h"

enum {
    /* Canal images: the second set of this many follows the first. */
    CanalImageSetSize = 0x30,
    QueueSize = 1000,
    FillSteps = 0xcb10,
    Grid = 0xe4,
    FloodLists = 30
};

static int CanalUnvisited(const FloodCanalContext *c, int32_t tile)
{
    return (c->terrain[tile] & TerrainFlagCanal) != 0 && c->visited[tile] == 0;
}

/* Mark the 5x5 area centred on `tile` (terrain byte 3 bit 0). */
static void MarkArea(FloodCanalContext *c, int32_t tile)
{
    *c->markCursor = tile - (2 * Grid + 2);
    for (int32_t row = 0; row < 5; ++row) {
        for (int32_t col = 0; col < 5; ++col) {
            c->terrain[*c->markCursor + col] |= TerrainFlagIrrigated;
        }
        *c->markCursor += Grid;
    }
}

/* 0x00468590: breadth-first fill of connected canal tiles from `tile`. A tile
   blocked by terrain bit 4 repeats until the native step limit, as natively. */
void CanalFloodFill(FloodCanalContext *c, int32_t tile)
{
    int32_t threshold;
    int32_t step = 1;
    int more;

    if ((c->terrain[tile] & TerrainFlagCanal) == 0) {
        return;
    }
    threshold = *c->canalImageBase + CanalImageSetSize;
    MemoryFillBytes((uint32_t *)(void *)c->queue, 4000, 0);
    *c->queueHead = 0;
    *c->queueTail = 0;
    do {
        if ((c->terrain[tile] & TerrainFlagWater) == 0) {
            const int32_t id = c->buildingIds[tile];
            int32_t next = -1;

            if ((id == 0 || c->buildings[id].buildingType == Roadblock) &&
                    threshold <= (int32_t)c->tileImages[tile] &&
                    (c->footprintFlags[tile] & 0x80) == 0) {
                c->tileImages[tile] -= CanalImageSetSize;
            }
            c->visited[tile] = 1;
            for (int32_t k = 0; k < 4; ++k) {
                const int32_t neighbor = tile + c->neighborOffsets[k];
                const int32_t nid = c->buildingIds[neighbor];

                if (nid != 0 && c->buildings[nid].buildingType == WaterLift) {
                    uint8_t *flag = &c->buildings[nid].farmWaterAccess;
                    if (*flag == 0) {
                        *flag = 2;
                        MapUpdateWaterLiftImage(c->surface, c->footprintMap,
                            c->waterLift, nid);
                    }
                } else if (CanalUnvisited(c, neighbor)) {
                    MarkArea(c, neighbor);
                    if (next == -1) {
                        next = neighbor;
                    } else {
                        c->queue[(*c->queueTail)++] = neighbor;
                        if (*c->queueTail > QueueSize - 1) {
                            *c->queueTail = 0;
                        }
                    }
                }
            }
            if (next == -1) {
                if (*c->queueHead == *c->queueTail) {
                    return;
                }
                next = c->queue[(*c->queueHead)++];
                if (*c->queueHead > QueueSize - 1) {
                    *c->queueHead = 0;
                }
            }
            tile = next;
            if (tile < 0) {
                return;
            }
        }
        more = step < FillSteps;
        ++step;
    } while (more);
}

/* 0x004BECC0 */
void FillCanalAt(FloodCanalContext *c, const FloodTile *t)
{
    if (CanalUnvisited(c, t->gridOffset)) {
        CanalFloodFill(c, t->gridOffset);
    }
}

static void FillList(FloodCanalContext *c, const FloodList *list)
{
    if (list->count == 0) {
        return;
    }
    for (const FloodSortedLink *link = list->headLink; link != NULL;) {
        const FloodTile *item = link->item;
        link = link->next;
        if (item == NULL) {
            break;
        }
        FillCanalAt(c, item);
    }
}

/* 0x004BEB90: fill canals from the current flood list and the next two. */
void FloodsFillCanals(FloodCanalContext *c)
{
    FloodWorld *w = c->world;
    const int32_t current = w->currentList;

    FillList(c, &w->lists[current < FloodLists ? current : FloodLists - 1]);
    if (w->currentList + 1 < FloodLists) {
        FillList(c, &w->lists[w->currentList + 1]);
    }
    if (w->currentList + 2 < FloodLists) {
        FillList(c, &w->lists[w->currentList + 2]);
    }
}

/* 0x004BE640: announce the predicted flood quality when the flood state is 5. */
void FloodManagerFloodPredictionNotification(FloodCanalContext *c)
{
    const FloodWorld *w = c->world;
    const CityRecord *p = &c->players[*c->currentPlayer];
    int32_t message;

    if (w->state != FloodStateEnded || w->hasFloodplain == 0) {
        return;
    }
    *c->event54Popup = 1;
    switch ((FloodManagerGetFloodQuality(
                &w->settings,
                c->buildings, p->templeComplexBuildingId, p->templeComplexPlaced) + 0x13) / 0x14) {
    case 0: message = MessageNilometerPredictionNoInundation; break;
    case 1: message = c->godsEnabled[0] == 0 ? MessageNilometerPredictionPoor : MessageNilometerPredictionPoorOsiris; break;
    case 2: message = c->godsEnabled[0] == 0 ? MessageNilometerPredictionMediocre : MessageNilometerPredictionMediocreOsiris; break;
    case 3: message = MessageNilometerPredictionGood; break;
    case 4: message = MessageNilometerPredictionExcellent; break;
    case 5: message = MessageNilometerPredictionPerfect; break;
    default: return;
    }
    CityMessagePost(c->messages, message, 0, 0, NULL, 0);
}
