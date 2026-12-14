#pragma once

#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"
#include "walker/AnimalChoices.h"
#include "walker/SpeedScheduleLive.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"

/* Herd animals of table 0x005DC28C: ostrich (69) and antelope (70). */
typedef struct HerdAnimalContext {
    WalkerRecord *walkers;            /* 0x00BCD5F8 */
    const BuildingRecord *buildings;   /* 0x007999D8 */
    const int32_t *currentWalker;                /* 0x00D056F8 */
    const WalkerTypeProperties *properties;/* 0x007090CC */
    CityRecord *players;                             /* 0x00EA1870, animals WORD +0x447A */
    const uint32_t *currentPlayer;               /* 0x00EAAC28 */
    const FormationRecord *formations;                    /* 0x00BCB9C8, stride 144, destination +0x3A/+0x3C */
    const int32_t *viewOrientation;              /* 0x00BCA2E0 */
    int32_t *imageDirection;                     /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];             /* 0x00F55BB4, stride 8 */
    RandomGeneratorContext random;         /* 0x00D3B364, pool 0x00D3B1C8 */
    int16_t *slotWalkers;                        /* 0x00D04E58 */
    const SpeedScheduleContext *speed;     /* 0x004A5DA0 */
    const AnimalCandidateContext *candidate; /* 0x004EAB10 */
    void *user;
    void (*melee)(void *, int32_t walker);        /* 0x004B17D0 */
    void (*react)(void *, int32_t walker);        /* 0x004EB000 */
    void (*dieSound)(void *, int32_t walker);    /* 0x004B5050 */
} HerdAnimalContext;

void WalkerOstrichAction(const HerdAnimalContext *c);  /* 0x0049BD40 */
void WalkerAntelopeAction(const HerdAnimalContext *c); /* 0x0049C750 */
