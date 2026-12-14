#pragma once
#include "building/TypeQueries.h"
#include "core/CrtRandom.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
typedef struct GodMoodLive {
    /* Player records 0x49D8 bytes apart. */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *scenarioMode; /* 0x00E38EBC */
    /* 2 bytes. */
    const uint8_t *tutorialFlags; /* 0x007027BC */
    const int8_t *warningText; /* 0x00E38EA8 */
    const uint8_t *warningMode; /* 0x00E38EA9 */
    const int32_t *tutorialText; /* 0x0057953C */
    /* 5 words. */
    const int16_t *godStatus; /* 0x007848E2 */
    /* 5 DWORDs, low bytes used. */
    const int32_t *godCoverage; /* 0x0078D620 */
    /* Native range 0..4. */
    const int32_t *difficulty; /* 0x00E39080 */
    const int32_t *effectsEnabled; /* 0x00E39084 */
    const int32_t *day; /* 0x0078D7C4 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    CrtRandom *random; /* 0x00604950 */
    void *user;
    void (*tutorialComplete)(void *,int32_t); /* 0x00417AE0 */
    void (*decreaseEffectTimers)(void *); /* 0x004C51D0 */
    /* Native EAX. */
    int32_t (*selectAngriest)(void *); /* 0x004E9F50 */
    /* Third stack argument -1 preserved. */
    void (*applyEffect)(void *,int32_t,int32_t,int32_t); /* 0x004C47A0 */
} GodMoodLive;
void CityGodsUpdateMoodLive(const GodMoodLive *,int32_t); /* 004E9890 */
