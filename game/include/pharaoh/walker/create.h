#ifndef PHARAOH_WALKER_CREATE_H
#define PHARAOH_WALKER_CREATE_H

#include <stdint.h>

#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/core/ring_queue.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/tile_chain.h"

struct PharaohScenarioInvasionResetContext;

typedef struct PharaohWalkerCreateContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohFerryQueueRecord *ferry_queues; /* 0x00EAAF68 */
    const PharaohGroupChildrenRecord *group_children; /* 0x009784D8 */
    const PharaohFormationTotalsRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerNameCounters *name_counters; /* 0x00D05640 */
    PharaohCrtRandom *random; /* 0x00604950 */
    PharaohWalkerTileChainContext *tile_chain;
    PharaohTraderRecord *trader_records; /* 0x0077AF00 */
    int32_t *next_trader_record; /* 0x0077AEFC */
    int32_t *created_sequence; /* 0x00D056FC */
    int32_t *highest_walker_id; /* 0x00BCD5F0 */
    /* Native additive grid value read from DAT_00BCA2D8. */
    int32_t tile_grid_base_offset; /* 0x00BCA2D8 */
} PharaohWalkerCreateContext;

typedef struct PharaohWalkerReservedInitContext {
    PharaohWalkerCreateContext *walker_create;
    struct PharaohScenarioInvasionResetContext *invasion_reset;
    /* Cleared with the walker records; the original never reads it. */
    int32_t *cleared_counter; /* 0x00BCD5F4 */
} PharaohWalkerReservedInitContext;

/* Complete typed C translation of Pharaoh.exe 0x004B4800. */
int32_t pharaoh_walker_create(PharaohWalkerCreateContext *context,
    uint8_t owner, int32_t type, int32_t x, int32_t y, int8_t direction);

/* Complete typed C translation of Pharaoh.exe 0x004BB090. */
void pharaoh_walker_reserved_initialize(
    PharaohWalkerReservedInitContext *context);

#endif
