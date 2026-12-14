#pragma once
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"

typedef struct BedouinLive {
    void *userData;
    void (*removeWalker)(void *,int32_t); /* 0x004BD250 */
    void (*soldierTick)(void *); /* 0x004991A0 */
    void (*playSound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F56E24 */
    const int32_t *deathImage; /* 0x00F56E2C */
    const int32_t *fightImage; /* 0x00F56E34 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} BedouinLive;
void WalkerBedouinActionLive(const BedouinLive *c); /* 0x004AF7C0 */
