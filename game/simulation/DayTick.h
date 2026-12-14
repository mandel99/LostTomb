#pragma once

#include <stdint.h>
#include "scenario/PlayerRecord.h"

/* Argument-free native steps of the day tick, in native call order. */
typedef enum DayTickStep {
    DayStepHealthRating,      /* 0x004E81D0 */
    DayStepTaxes,       /* 0x004599D0 */
    DayStepWages,       /* 0x0045A2E0 */
    DayStepInterest,    /* 0x0045A350 */
    DayStepSalary,      /* 0x0045A3F0 */
    DayStepDebt,        /* 0x00452160 */
    DayStepTradeStats, /* 0x004474E0 */
    DayStepHouseFood,      /* 0x0045E420 */
    DayStepInvasions,   /* 0x004464F0 */
    DayStepEvents,      /* 0x0044BA90 on 0x00785D70 */
    DayStepSurvivalCountdown,      /* 0x004EA740 */
    DayStepMorale,      /* 0x004B7960 */
    DayStepMessageDelays,      /* 0x004E1850 */
    DayStepRoads,       /* 0x0047B570 */
    DayStepLandRoutes,      /* 0x00517370 */
    DayStepSortMessages,      /* 0x004E1640 */
    DayStepLocusts,      /* 0x004E7700 */
    DayStepDestinations,/* 0x004BC7A0 */
    DayStepTombMaterials, /* 0x00452200 */
    DayStepYearHousePopulation,      /* 0x004E8630, year */
    DayStepYearFinance,/* 0x00459E50 */
    DayStepRollWages,  /* 0x0045A450 */
    DayStepRollTrade,  /* 0x0045A490 */
    DayStepRollConstruction, /* 0x0045A4D0 */
    DayStepRollInterest, /* 0x0045A500 */
    DayStepRollSalary, /* 0x0045A530 */
    DayStepRollSundries, /* 0x0045A560 */
    DayStepRollRequests, /* 0x0045A5A0 */
    DayStepTribute,     /* 0x0045A5D0 */
    DayStepYearlyTrade,/* 0x004448E0 */
    DayStepFireDirection, /* 0x00455530 */
    DayStepKingdomGroup,      /* 0x004C5300, year */
    DayStepPopulationHistory,      /* 0x004E9700 */
    DayStepFestivals,      /* 0x004EA000 */
    DayStepSentiment,      /* 0x004E8840, days 0 and 8 */
    DayStepFloodPrediction, /* 0x004BE640 on 0x00D05720, day 8 */
    DayStepHousePopulation       /* 0x004E8DB0, every day */
} DayTickStep;

typedef struct DayTickOperations {
    void *userData;
    void (*step)(void *, DayTickStep step);
    void (*refreshWater)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t flags); /* 0x00475CC0 */
    void (*updateRatings)(void *, int32_t yearly);                                  /* 0x0046E180 */
    void (*autosave)(void *, const char *file);                                      /* 0x004D4E20 */
    void (*post)(void *, int32_t message);                                           /* 0x004E0CF0 (m,0,0,0,0) */
    void (*tutorialFlag)(void *, int32_t tutorial);                                 /* 0x00417AE0 */
} DayTickOperations;

typedef struct DayTickContext {
    int32_t *day;                     /* 0x0078D7C4, 0..15 */
    int32_t *totalDays;              /* 0x0078D7C8 */
    int32_t *month;                   /* 0x0078D7C0 */
    int32_t *year;                    /* 0x0078D7BC */
    CityRecord *players;                 /* 0x00EA1870 */
    const uint32_t *currentPlayer;   /* 0x00EAAC28 */
    const int32_t *mapWidth, *mapHeight; /* 0x00BCA2D0/0x00BCA2D4 */
    uint8_t *autosaveDone;           /* 0x00E3908C */
    int32_t *yearlyCounter;          /* 0x00BC9694 */
    const uint8_t *autosaveEnabled;  /* 0x00E38EC2 */
    const char *autosaveFile;        /* 0x005DBB94 "last.sav" */
    const uint8_t *tutorialA, *tutorialB, *tutorialC; /* 0x007027B8/0x007027BE/0x007027B9 */
    uint32_t *eventPopup;            /* 0x00E950DC */
} DayTickContext;

/* Complete typed C translation of Pharaoh.exe 0x00452370: advances the
   16-day month; the month and year rollovers run the finance, trade, event,
   map and rating updates in native order (the empty 0x0051F780 is omitted),
   then the half-month and daily updates and tutorial milestones. */
void GameDayTick(const DayTickContext *c, const DayTickOperations *o);
