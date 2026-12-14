#include "scenario/MissionSchema.h"

#include "scenario/SavedChunks.h"

#include <stddef.h>

static void SetDescriptor(ChunkDescriptor *d, uint32_t codec,
    void *destination, int32_t size, int32_t count)
{
    d->codec = codec;
    d->destination = destination;
    d->elementSize = size;
    d->elementCount = count;
    d->migrations = NULL;
}

/* Completed C algorithm reused from MissionSchema.c; no legacy-save repair
 * shim is part of these native constructor entries. */
void SavedGameSchemaFinish(const MissionSchemaContext *c)
{
    static const struct { uint32_t codec; int32_t size, count; } tail[15] = {
        {0,1,26}, {0,1,15}, {1,1,51984}, {0,1,1}, {1,1,51984},
        {0,24,10}, {0,24,18}, {0,4,1}, {0,4,1}, {0,12,1},
        {0,24,27}, {0,24,27}, {0,24,15}, {0,24,56}, {0,24,75}
    };
    c->saved[ChunkFloodplain].destination = c->floodplainSettings;
    c->saved[ChunkFloodplain].elementSize = 36;
    c->saved[ChunkFloodplain].elementCount = 1;
    c->saved[ChunkFloodplain].migrations = NULL;
    SetDescriptor(&c->saved[ChunkServiceVisits], 1, c->serviceVisitGrid, 4, 51984);
    SetDescriptor(&c->saved[ChunkSunTempleSpots], 0, c->sunTempleSpots, 24, 13);
    for (uint32_t i = 0; i < 16; ++i)
        SetDescriptor(&c->saved[150 + i], 0, c->routingFields[i], 4, 1);
    for (uint32_t i = 0; i < 15; ++i)
        SetDescriptor(&c->saved[166 + i], tail[i].codec, c->savedTail[i],
            tail[i].size, tail[i].count);
}

void SavedGameSchemaStart(const MissionSchemaContext *c)
{
    SavedGameSchemaFinish(c);
}

void MapSchemaFinish(const MissionSchemaContext *c)
{
    c->map[21].destination = c->floodplainSettings;
    c->map[21].elementSize = 36;
    c->map[21].elementCount = 1;
    c->map[21].migrations = NULL;
    SetDescriptor(&c->map[22], 0, c->mapEnemyTable, 8, 36);
    SetDescriptor(&c->map[23], 1, c->grassGrowthGrid, 1, 51984);
}

void MapSchemaStart(const MissionSchemaContext *c)
{
    MapSchemaFinish(c);
}
