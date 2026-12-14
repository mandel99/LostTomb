#pragma once
#include "scenario/TutorialComplete.h"
#include "building/TypeQueries.h"
#include "ui/CityMessagePublish.h"
#include "scenario/PlayerRecord.h"
typedef struct MissionOutcomeLive {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const uint16_t *disabled; /* 0x00784B60 */
    uint8_t *populationFailure; /* 0x00EA17FC */
    int8_t *outcome; /* 0x00E38DD9 */
    const uint8_t *ratingEnabled; /* 0x00784C3C, four adjacent bytes */
    const int32_t *ratingThreshold; /* 0x00784C24, four adjacent dwords */
    const int32_t *populationEnabled; /* 0x00784C58 */
    const int32_t *populationThreshold; /* 0x00784C5C */
    const int32_t *buildingCount; /* 0x00784C34 */
    const int32_t *buildingKind; /* 0x00784C38 */
    const int32_t *survivalMode; /* 0x00784C48 */
    const int32_t *deadlineMode; /* 0x00784C50 */
    const int32_t *deadlineYear; /* 0x0078D7B8 */
    const int32_t *year; /* 0x0078D7BC */
    const int8_t *missionId; /* 0x00E38EA8 */
    const int32_t *advisorOverride; /* 0x00E38EBC */
    const int32_t *tutorialMission; /* 0x005795E4 */
    const uint8_t *tutorialRequired; /* 0x007027C2 */
    const uint8_t *tutorialCompleted; /* 0x007027C3 */
    const int32_t *suppressOutcome; /* 0x00605A3C */
    uint8_t *forceWin; /* 0x00E38DD8 */
    uint8_t *gameSpeedFlag; /* 0x00E3908C */
    uint8_t *windowId; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    int32_t *constructionTool; /* 0x006059E8 */
    int32_t *popup; /* 0x00E950DC */
    uint8_t *videoFlagA; /* 0x00E38E07 */
    uint8_t *videoFlagB; /* 0x00E38DF8 */
    uint8_t *videoFlagC; /* 0x00E38E04 */
    int32_t *videoMode; /* 0x00F54118 */
    int32_t *victoryAlternate; /* 0x00E3907C */
    const int32_t *screenWidth; /* 0x00E38DB0 */
    const int32_t *screenHeight; /* 0x00E38DAC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const TutorialCompletionContext *tutorial;
    const CityMessagePublishContext *messages;
    void *user;
    uint8_t (*resourcesComplete)(void *); /* 0x004EA930, bound owner */
    void (*checkSlot)(void *,int32_t); /* 0x004F52F0, bound owner */
    void (*losePrepare)(void *); /* 0x004EA920 */
    void (*timedTransition)(void *,int32_t,int32_t,int32_t); /* 0x0041AA20 */
    void (*clearVideo)(void *); /* 0x004CF1C0 */
    void (*startVideo)(void *,const char *,int32_t,int32_t,int32_t,int32_t); /* 0x00538DC0 */
} MissionOutcomeLive;
void MissionEvaluateOutcomeLive(const MissionOutcomeLive *); /* 0x004EA2C0 */
