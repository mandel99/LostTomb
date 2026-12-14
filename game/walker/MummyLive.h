#pragma once
#include "walker/RecordQueries.h"
#include "runtime/RandomGenerator.h"

typedef struct MummyLive {
    void *userData;
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*create)(void *,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4800 */
    void (*initRoaming)(void *,int32_t); /* 0x004B1DF0 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*roadWithin)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*roamTicks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    RandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *mummyLimit; /* 0x0078D798 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *walkImage; /* 0x00F5718C */
    const int32_t *deathImage; /* 0x00F57194 */
    const int32_t *attackImage; /* 0x00F5719C */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} MummyLive;
void WalkerMummyActionLive(const MummyLive *c); /* 0x004B0EC0 */
