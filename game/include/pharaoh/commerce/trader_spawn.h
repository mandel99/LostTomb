#ifndef PHARAOH_COMMERCE_TRADER_SPAWN_H
#define PHARAOH_COMMERCE_TRADER_SPAWN_H

#include <stdint.h>

typedef struct PharaohTraderSpawnOperations {
    void *user_data;
    int32_t (*count_luxury_kinds)(void *, uint32_t counts[16]);                 /* 0x00559FC0 */
    void (*post)(void *, int32_t message);                                      /* 0x004E0CF0 (m,0,0,0,0) */
    uint8_t (*has_trade_limit)(void *, int32_t city, int32_t resource);         /* 0x00447790 AL */
    int32_t (*create_walker)(void *, uint8_t owner, int32_t type, int32_t x, int32_t y, int32_t direction); /* 0x004B4800 */
} PharaohTraderSpawnOperations;

typedef struct PharaohTraderSpawnContext {
    uint8_t *players;                    /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    const int32_t *population_marker;    /* 0x0078D728 */
    uint8_t *cities;                     /* 0x0077DE00, stride 0x6A, entries 1..60 */
    const int32_t *trade_fees;           /* 0x0077646C, [route * 36 + resource] */
    const int32_t *dock_count;           /* 0x00705C1C */
    int32_t *dock_warning_timer;         /* 0x00E9519C */
    uint32_t *event_popup;               /* 0x00E950DC */
    const int16_t *river_entry_x, *river_entry_y; /* 0x00784C8C/0x00784C8E */
    uint8_t *walkers;                    /* 0x00BCD5F8, stride 0x184 */
} PharaohTraderSpawnContext;

/* Complete typed C translation of Pharaoh.exe 0x00444C20: monthly trade
   visit counters and cooldowns, then for each open trading city (+5) with
   goods to exchange the first free trader slot (by trade fee weight) is
   filled after the city timer: a ship (type 20) from the river entry or a
   caravan (type 19 with two 21 donkeys) from the land entry. The first
   spawn ends the update; no docks repeats warning 0x13C every 384 calls. */
void pharaoh_trader_spawn_update(const PharaohTraderSpawnContext *c,
    const PharaohTraderSpawnOperations *o);

#endif
