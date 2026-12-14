#pragma once

#include "simulation/FloodSimulation.h"
#include "simulation/FloodSettings.h"
#include "map/SurfaceTiles.h"
#include "runtime/CrtHeapAlloc.h"
#include <stddef.h>

typedef struct FloodSortedLink {
    struct FloodSortedLink *next, *previous;
    int32_t key;
    FloodTile *item;
} FloodSortedLink;

typedef struct FloodWorld {
    FloodTile *tiles[51984];
    FloodplainSettings settings; /* 0x00D38360, saved chunk 147 */
    FloodList lists[30];
    int32_t currentList, seasonMonth;
    int32_t state;
    int32_t progress;
    uint8_t hasFloodplain;
} FloodWorld;

_Static_assert(offsetof(FloodWorld,settings)==0x32c40 &&
    offsetof(FloodWorld,state)==0x32fb4 &&
    sizeof(FloodWorld)==0x32fc0,
    "native Floods.state offset and Floods record size");

typedef struct FloodMemory {
    void *userData;
    void *(*allocate)(void *userData, uint32_t bytes);
    void (*release)(void *userData, void *allocation);
} FloodMemory;

typedef struct FloodListsContext {
    FloodWorld *world; /* 0x00D05720 */
    const uint8_t *random; /* 0x00ACF85C */
    const FloodMemory *memory; /* NULL selects the CRT heap. */
    /* The native allocates list records with operator new 0x00561A1D and
       frees them with 0x00561A2B; when set, this heap takes precedence. */
    CrtHeapAllocContext *heap;
} FloodListsContext;

typedef struct FloodBuildOperations {
    void *userData;
    void (*reset)(void *userData); /* 004BE0F0, native world receiver */
    FloodTile *(*insert)(void *userData, FloodList *list,
        int32_t tile, int32_t x, int32_t y, int32_t depth,
        uint8_t isFloodplain); /* 004BD740, native list receiver */
} FloodBuildOperations;

typedef struct FloodBuildContext {
    const MapTerrainView *map;
    MapSurfaceContext *surface;
    FloodList *lists; /* 0x00D38384, 30 records, 28 bytes each on Win32 */
    FloodTile **tiles; /* 0x00D05720, 51984 live tile pointers */
    int32_t *progress; /* 0x00D386D8 */
    uint8_t *hasFloodplain; /* 0x00D386DC */
    const FloodBuildOperations *operations;
} FloodBuildContext;

/* Complete typed reuse of Unit01558.c, qualified against native004BE160.
 * The native map border makes every eight-neighbor access valid. */
void FloodsBuild(FloodBuildContext *context,
    int32_t x0, int32_t y0, int32_t x1, int32_t y1);

void FloodListClear(FloodListsContext *context,
    FloodList *list); /*004BD6A0 */
FloodTile *FloodListInsert(FloodListsContext *context,
    FloodList *list, int32_t tile, int32_t x, int32_t y,
    int32_t depth, uint8_t isFloodplain); /*004BD740 */
void FloodsReset(FloodListsContext *context); /*004BE0F0 */
void FloodBuildBindLists(FloodBuildContext *build,
    FloodBuildOperations *operations, FloodListsContext *lists);
