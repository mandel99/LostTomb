#include "scenario/MissionSchema.h"

#include "scenario/SavedChunks.h"

#include <stddef.h>

/* The chunks of the map file table 0x005E17D8 that these entries set. */
enum { MapChunkFloodplain = 21, MapChunkEnemyTable = 22, MapChunkGrassGrowth = 23 };
enum {
    SchemaMapCells = 228 * 228,
    SchemaRoutingChunks = ChunkTutorialFlags - ChunkArchitectNames, /* 16 */
    SchemaTailChunks = SavedSceneChunks - ChunkTutorialFlags        /* 15 */
};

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
    static const struct { uint32_t codec; int32_t size, count; } tail[SchemaTailChunks] = {
        {0,1,26}, {0,1,15}, {1,1,SchemaMapCells}, {0,1,1}, {1,1,SchemaMapCells},
        {0,24,10}, {0,24,18}, {0,4,1}, {0,4,1}, {0,12,1},
        {0,24,27}, {0,24,27}, {0,24,15}, {0,24,56}, {0,24,75}
    };
    c->saved[ChunkFloodplain].destination = c->floodplainSettings;
    c->saved[ChunkFloodplain].elementSize = 36;
    c->saved[ChunkFloodplain].elementCount = 1;
    c->saved[ChunkFloodplain].migrations = NULL;
    SetDescriptor(&c->saved[ChunkServiceVisits], 1, c->serviceVisitGrid, 4, SchemaMapCells);
    SetDescriptor(&c->saved[ChunkSunTempleSpots], 0, c->sunTempleSpots, 24, 13);
    for (uint32_t i = 0; i < SchemaRoutingChunks; ++i)
        SetDescriptor(&c->saved[ChunkArchitectNames + i], 0, c->routingFields[i], 4, 1);
    for (uint32_t i = 0; i < SchemaTailChunks; ++i)
        SetDescriptor(&c->saved[ChunkTutorialFlags + i], tail[i].codec, c->savedTail[i],
            tail[i].size, tail[i].count);
}

void SavedGameSchemaStart(const MissionSchemaContext *c)
{
    SavedGameSchemaFinish(c);
}

void MapSchemaFinish(const MissionSchemaContext *c)
{
    c->map[MapChunkFloodplain].destination = c->floodplainSettings;
    c->map[MapChunkFloodplain].elementSize = 36;
    c->map[MapChunkFloodplain].elementCount = 1;
    c->map[MapChunkFloodplain].migrations = NULL;
    SetDescriptor(&c->map[MapChunkEnemyTable], 0, c->mapEnemyTable, 8, 36);
    SetDescriptor(&c->map[MapChunkGrassGrowth], 1, c->grassGrowthGrid, 1, SchemaMapCells);
}

void MapSchemaStart(const MissionSchemaContext *c)
{
    MapSchemaFinish(c);
}
