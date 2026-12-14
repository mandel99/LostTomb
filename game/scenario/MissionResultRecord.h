#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"

/* Native 0x4C-byte mission result record (0x007009DC + mission * 0x4C). */
typedef struct MissionResultRecordContext {
    int32_t scoreValue;          /* +0x00 */
    int32_t mission;              /* +0x04 */
    char playerName[0x20];       /* +0x08 */
    int32_t culture;              /* +0x28 player +0x42CC */
    int32_t prosperity;           /* +0x2C player +0x42D0 */
    int32_t kingdom;              /* +0x30 player +0x42D8 */
    int32_t population;           /* +0x34 player +0x24 */
    int32_t treasury;             /* +0x38 player +0x0C */
    int32_t months;               /* +0x3C */
    int32_t monuments;            /* +0x40 player +0x47A8 */
    int32_t rank;                 /* +0x44 */
    int32_t completed;            /* +0x48 */
} MissionResultRecordContext;

typedef struct MissionResultContext {
    MissionResultRecordContext *records;   /* 0x007009DC */
    const CityRecord *players;                /* 0x00EA1870 */
    const uint32_t *currentPlayer;        /* 0x00EAAC28 */
    const char *playerName;               /* 0x00E38E74 */
    void *campaign;                        /* 0x006FDD08 */
    void *userData;
    const char *(*recordPath)(void *);    /* 0x00516A20 */
    /* Profile save on the campaign (thiscall); its result is unused. */
    uint8_t (*saveProfile)(void *campaign, const char *path); /* 0x0041B8A0 */
} MissionResultContext;

/* Complete typed C translation of Pharaoh.exe 0x0041C600: record the current
   player's mission result and save the campaign profile. */
void MissionResultRecord(const MissionResultContext *c, int32_t mission,
    int32_t rank, int32_t scoreValue, int32_t months);
