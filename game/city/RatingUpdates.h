#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"

/* Native state of the city rating updates 0x0046E180..0x0046EF50. Player
   records are 0x00EA1870 + player * 0x49D8; the ratings are DWORDs at
   +0x42CC culture, +0x42D0 prosperity, +0x42D4 monument, +0x42D8 kingdom. */
typedef struct CityRatingContext {
    CityRecord *players;                 /* 0x00EA1870 */
    const uint32_t *currentPlayer;   /* 0x00EAAC28 */
    const int32_t *currentMonth;     /* 0x0078D7C0 */
    const int32_t *currentYear;      /* 0x0078D7BC */
    const int16_t *startYear;        /* 0x007848D8 */
    const int16_t *kingdomFixed;     /* 0x00784B60 */
    const int8_t *robberWarning;     /* 0x00E38EA8 */
    const int32_t *kingdomPenalty;   /* 0x00E38EBC */
    const int32_t *milestoneYears;   /* 0x00784C98: 25%, 50%, 75% */
    const int32_t *goals;             /* 0x00784C24: culture, prosperity, monument, kingdom */
    const uint8_t *goalEnabled;      /* 0x00784C3C: four BYTE flags */
    const int32_t *populationEnabled;/* 0x00784C58 */
    const int32_t *populationGoal;   /* 0x00784C5C */
    void *user;
    void (*updateCulture)(void *user);                        /* 0x0046E1C0 */
    void (*updateProsperityCap)(void *user);                 /* 0x0046E7C0 */
    int32_t (*templeWageBonus)(void *user);                  /* 0x004C38F0 */
    uint8_t (*hasCompletedMonument)(void *user);             /* 0x00451B10 */
    void (*prosperityExplanation)(void *user);                /* 0x0046E410 */
    void (*kingdomClearYearly)(void *user);                  /* 0x0046E930 */
    void (*kingdomExplanation)(void *user);                   /* 0x0046EC70 */
    double (*monumentRatingValue)(void *user, int32_t arg);  /* 0x004F78A0, ST(0) */
} CityRatingContext;

/* 0x0046E180: culture, kingdom, monument and prosperity cap; prosperity only in
   months 0, 3, 6 and 9. */
void CityRatingsUpdate(CityRatingContext *c, int32_t yearly);
/* 0x0046E1E0: quarterly prosperity rating change. */
void CityRatingsUpdateProsperity(CityRatingContext *c);
/* 0x0046E970: kingdom rating update (yearly part when yearly != 0). */
void CityRatingsUpdateKingdom(CityRatingContext *c, int32_t yearly);
/* 0x0046EF50: monument rating from 0x004F78A0, clamped to 0..100. */
void CityRatingsUpdateMonument(CityRatingContext *c);
