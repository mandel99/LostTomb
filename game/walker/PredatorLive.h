#pragma once
#include <stdint.h>
#include "runtime/RandomGenerator.h"
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"

/* Live context of the predator walker actions of table 0x005DC28C. */
typedef struct PredatorLive {
    void *userData;
    void (*sound)(void *, int32_t walker, int32_t sound, int32_t variant); /* 0x0053B4A0 */
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t);                                  /* 0x004B3250 */
    void (*chooseAction)(void *, int32_t);                                /* 0x004ECD40 */
    void (*hunt)(void *, int32_t);                                         /* 0x004EAEC0 */
    void (*dieSound)(void *, int32_t);                                    /* 0x004B5050 */
    int32_t (*findSpot)(void *, int32_t x, int32_t y, int32_t start, int32_t fromX,
        int32_t fromY, int32_t kind);                                     /* 0x004EAB10 */
    void (*fallback)(void *, int32_t);                                     /* 0x004EC7C0 */
    void (*searchTarget)(void *, int32_t);                                /* 0x004EC990 */
    RandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8 */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const uint32_t *currentPlayer;    /* 0x00EAAC28 */
    CityRecord *players;                  /* 0x00EA1870, animals WORD +0x447A */
    const uint32_t *terrain;           /* 0x00AF598C */
    const FormationRecord *formations;         /* 0x00BCB9C8, stride 144 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const int32_t (*spotOffsets)[2];  /* 0x005CD978, 16 pairs */
    const int32_t (*farOffsets)[2];   /* 0x005CDB78, 16 pairs */
    const uint8_t *sideShow;          /* 0x007027E1 */
    const int32_t *walkerTypeStats;  /* 0x007090D0, 56-byte entries */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} PredatorLive;

void WalkerCrocodileActionLive(const PredatorLive *c); /* 0x0049D0F0 */
void WalkerHyenaActionLive(const PredatorLive *c);     /* 0x0049DC50 */
void WalkerHippoActionLive(const PredatorLive *c);     /* 0x0049E8B0 */
void WalkerAspActionLive(const PredatorLive *c);       /* 0x004A1130 */
void WalkerLionActionLive(const PredatorLive *c);      /* 0x004A04D0 */
void WalkerScorpionActionLive(const PredatorLive *c);  /* 0x0049F710 */
