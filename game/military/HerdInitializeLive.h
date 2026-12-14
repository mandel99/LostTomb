#pragma once
#include "military/ArmyUpdate.h"
#include "military/FormationRecord.h"
typedef struct HerdSpawnRule {
    int32_t walkerType;
    uint8_t reserved[4];
    int32_t memberCount;
    uint8_t reserved2[0x20];
    int32_t allocationMode;
} HerdSpawnRule;
_Static_assert(sizeof(HerdSpawnRule)==0x30 &&
    offsetof(HerdSpawnRule, allocationMode)==0x2c, "herd rule layout");
typedef struct HerdSpawnOffset { int32_t x,y; } HerdSpawnOffset;
_Static_assert(sizeof(HerdSpawnOffset)==8, "offset stride");
typedef struct HerdInitializeLive {
    const uint32_t *difficulty; /* 0x00784CB0, low byte */
    const int16_t *variant; /* 0x00784B94 */
    const int32_t *suppress; /* 0x00605A3C */
    const HerdSpawnRule *wideRules; /* 0x005E4C20 */
    const HerdSpawnRule *shortRules; /* 0x005E4CB0 */
    const int16_t *shortX, *shortY; /* 0x00784B64, 0x00784B6C */
    const int32_t *wideX, *wideY; /* 0x00784CC0, 0x00784CD0 */
    const HerdSpawnOffset *shortOffsets; /* 0x005CD978 */
    const HerdSpawnOffset *wideOffsets; /* 0x005CDB78 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const RandomGeneratorContext *random;
    void *userData;
    /* Raw-width adapters preserve native arguments and live global re-reads. */
    int32_t (*allocate)(void *, int32_t type,int32_t mode,int32_t orientation,int32_t x,int32_t y); /* 004B6FF0 */
    uint32_t (*terrainAllowed)(void *,uint32_t terrain,int8_t mode); /* 004EC410 */
    int32_t (*create)(void *,uint8_t owner,int32_t type,int32_t x,int32_t y,int8_t direction); /* 004B4800 */
} HerdInitializeLive;
void HerdsInitializeLive(const HerdInitializeLive *c); /* 004BB3F0 */
