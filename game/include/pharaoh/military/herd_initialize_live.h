#ifndef PHARAOH_HERD_INITIALIZE_LIVE_H
#define PHARAOH_HERD_INITIALIZE_LIVE_H
#include "pharaoh/military/army_update.h"
typedef struct PharaohHerdSpawnRule {
    int32_t walker_type;
    uint8_t reserved_04[4];
    int32_t member_count;
    uint8_t reserved_0c[0x20];
    int32_t allocation_mode;
} PharaohHerdSpawnRule;
_Static_assert(sizeof(PharaohHerdSpawnRule)==0x30 &&
    offsetof(PharaohHerdSpawnRule, allocation_mode)==0x2c, "herd rule layout");
typedef struct PharaohHerdSpawnOffset { int32_t x,y; } PharaohHerdSpawnOffset;
_Static_assert(sizeof(PharaohHerdSpawnOffset)==8, "offset stride");
typedef struct PharaohHerdInitializeLive {
    const uint32_t *difficulty; /* 0x00784CB0, low byte */
    const int16_t *variant; /* 0x00784B94 */
    const int32_t *suppress; /* 0x00605A3C */
    const PharaohHerdSpawnRule *wide_rules; /* 0x005E4C20 */
    const PharaohHerdSpawnRule *short_rules; /* 0x005E4CB0 */
    const int16_t *short_x, *short_y; /* 0x00784B64, 0x00784B6C */
    const int32_t *wide_x, *wide_y; /* 0x00784CC0, 0x00784CD0 */
    const PharaohHerdSpawnOffset *short_offsets; /* 0x005CD978 */
    const PharaohHerdSpawnOffset *wide_offsets; /* 0x005CDB78 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    PharaohArmyFormation *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohRandomGeneratorContext *random;
    void *user_data;
    /* Raw-width adapters preserve native arguments and live global re-reads. */
    int32_t (*allocate)(void *, int32_t type,int32_t mode,int32_t orientation,int32_t x,int32_t y); /* 004B6FF0 */
    uint32_t (*terrain_allowed)(void *,uint32_t terrain,int8_t mode); /* 004EC410 */
    int32_t (*create)(void *,uint8_t owner,int32_t type,int32_t x,int32_t y,int8_t direction); /* 004B4800 */
} PharaohHerdInitializeLive;
void pharaoh_herds_initialize_live(const PharaohHerdInitializeLive *c); /* 004BB3F0 */
#endif
