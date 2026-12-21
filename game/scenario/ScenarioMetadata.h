#pragma once

#include <stddef.h>
#include <stdint.h>

/* Qualified fields in saved-scene metadata chunk 75. Unnamed bytes remain
 * serialized scenario data until their consumers establish a typed owner. */
typedef struct ScenarioMetadata {
    int16_t startYear;                     /* 007848D8 */
    uint8_t reserved[0x04 - 0x02];
    int16_t environment;                    /* 007848DC, the map's empire file slot (0x00784F10 copy) */
    uint8_t reserved2[0x0a - 0x06];
    uint16_t godStatus[5];                 /* 007848E2, the gods window's first column */
    uint8_t reserved3[0x20 - 0x14];
    int32_t initialFunds;                  /* 007848F8 */
    int16_t enemyKind;                     /* 007848FC */
    uint8_t reserved4[0x2c - 0x26];
    int32_t mapWidth, mapHeight;          /* 00784904, 00784908 */
    int32_t mapGridStart, mapGridBorder; /* 0078490C, 00784910 */
    char title[0x40];                       /* 00784914, text field 5 */
    char description[0x200];                /* 00784954 */
    uint8_t reserved5[0x286 - 0x27c];
    int16_t briefImage;                    /* 00784B5E, 0..26 */
    int16_t kingdomFixed;                  /* 00784B60 */
    int16_t initialRank;                   /* 00784B62, a text 32 rank */
    int16_t shortEntryX[4];
    int16_t shortEntryY[4];
    int16_t fishingPointX[8];             /* 00784B74 */
    int16_t fishingPointY[8];             /* 00784B84 */
    int16_t predatorVariant;               /* 00784B94 */
    uint8_t reserved6[0x2e4 - 0x2be];
    uint32_t kingdomSuppliesGrain;        /* 00784BBC */
    int16_t invasionPointX[16];           /* 00784BC0, land 0..7, sea 8..15 */
    int16_t invasionPointY[16];           /* 00784BE0 */
    uint8_t reserved7[0x34c - 0x328];
    int32_t ratingGoals[4],houseGoal,houseLevel; /* 00784C34 houses wanted of level 00784C38 */
    uint8_t ratingGoalEnabled[4];
    uint8_t reserved8[0x370 - 0x368];
    int32_t survivalMode, survivalYears;  /* 00784C48 */
    int32_t deadlineMode, deadlineYears;  /* 00784C50 */
    int32_t populationGoalEnabled,populationGoal;
    int16_t earthquakeX, earthquakeY;     /* 00784C60 */
    int16_t landEntryX, landEntryY;       /* 00784C64 */
    int16_t landExitX, landExitY;               /* 00784C68, also the invasion entry */
    uint8_t reserved9[0x3b4 - 0x394];
    int16_t riverEntryX, riverEntryY;   /* 00784C8C */
    int16_t riverExitX, riverExitY;     /* 00784C90 */
    int32_t bailoutAmount;                 /* 00784C94 */
    int32_t ratingMilestoneYears[3];
    int32_t hutImage, meetingImage, cropsImage; /* 00784CA4 */
    union {
        int32_t savedDifficulty;           /* 00784CB0 */
        struct { uint8_t difficultyLevel, scenarioFlag; };
    };
    int32_t empireExpanded;                /* 00784CB4, the empire objects' second positions apply */
    uint8_t reserved10[0x3e4 - 0x3e0];
    uint8_t monumentEra;                   /* 00784CBC, a text 311 era */
    uint8_t openPlay;                      /* 00784CBD */
    uint8_t openPlayScenarioId;          /* 00784CBE, the win criteria's open play number */
    uint8_t reserved11;
    int32_t wideEntryX[4];
    int32_t wideEntryY[4];
    uint16_t allowedBuildings[100];        /* 00784CE0, the first 50 set by default */
    uint8_t reserved12[0x4d8 - 0x4d0];
    uint16_t templeComplexes[5];           /* 00784DB0, the gods window's second column */
    uint8_t reserved13[0x4ec - 0x4e2];
    int32_t seaLandingX[3];               /* 00784DC4 */
    int32_t seaLandingY[3];               /* 00784DD0 */
    int32_t debtInterestRate;             /* 00784DDC */
    int16_t goalDefinitionIds[3];
    uint8_t reserved14[0x510 - 0x50e];
    int32_t monumentRequiredAmounts[36];  /* 00784DE8, the provisions a monument needs */
    int32_t monumentStoredAmounts[36];    /* 00784E78, the provisions delivered */
    int32_t currentPharaoh;                /* 00784F08, a text 151 entry */
    int32_t playerTitle;                   /* 00784F0C, a text 0x98 entry */
} ScenarioMetadata;

_Static_assert(offsetof(ScenarioMetadata, environment) == 0x04 &&
    offsetof(ScenarioMetadata, godStatus) == 0x0a &&
    offsetof(ScenarioMetadata, initialFunds) == 0x20 &&
    offsetof(ScenarioMetadata, enemyKind) == 0x24 &&
    offsetof(ScenarioMetadata, mapWidth) == 0x2c &&
    offsetof(ScenarioMetadata, mapHeight) == 0x30 &&
    offsetof(ScenarioMetadata, mapGridStart) == 0x34 &&
    offsetof(ScenarioMetadata, mapGridBorder) == 0x38 &&
    offsetof(ScenarioMetadata, title) == 0x3c &&
    offsetof(ScenarioMetadata, briefImage) == 0x286 &&
    offsetof(ScenarioMetadata, kingdomFixed) == 0x288 &&
    offsetof(ScenarioMetadata, initialRank) == 0x28a &&
    offsetof(ScenarioMetadata, shortEntryX) == 0x28c &&
    offsetof(ScenarioMetadata, shortEntryY) == 0x294 &&
    offsetof(ScenarioMetadata, fishingPointX) == 0x29c &&
    offsetof(ScenarioMetadata, fishingPointY) == 0x2ac &&
    offsetof(ScenarioMetadata, predatorVariant) == 0x2bc &&
    offsetof(ScenarioMetadata, invasionPointX) == 0x2e8 &&
    offsetof(ScenarioMetadata, invasionPointY) == 0x308 &&
    offsetof(ScenarioMetadata, ratingGoals) == 0x34c &&
    offsetof(ScenarioMetadata, houseGoal) == 0x35c &&
    offsetof(ScenarioMetadata, ratingGoalEnabled) == 0x364 &&
    offsetof(ScenarioMetadata, survivalMode) == 0x370 &&
    offsetof(ScenarioMetadata, deadlineMode) == 0x378 &&
    offsetof(ScenarioMetadata, populationGoalEnabled) == 0x380 &&
    offsetof(ScenarioMetadata, earthquakeX) == 0x388 &&
    offsetof(ScenarioMetadata, landEntryX) == 0x38c &&
    offsetof(ScenarioMetadata, landExitX) == 0x390 &&
    offsetof(ScenarioMetadata, riverEntryX) == 0x3b4 &&
    offsetof(ScenarioMetadata, riverExitX) == 0x3b8 &&
    offsetof(ScenarioMetadata, bailoutAmount) == 0x3bc &&
    offsetof(ScenarioMetadata, ratingMilestoneYears) == 0x3c0 &&
    offsetof(ScenarioMetadata, hutImage) == 0x3cc &&
    offsetof(ScenarioMetadata, savedDifficulty) == 0x3d8 &&
    offsetof(ScenarioMetadata, scenarioFlag) == 0x3d9 &&
    offsetof(ScenarioMetadata, empireExpanded) == 0x3dc &&
    offsetof(ScenarioMetadata, monumentEra) == 0x3e4 &&
    offsetof(ScenarioMetadata, openPlay) == 0x3e5 &&
    offsetof(ScenarioMetadata, openPlayScenarioId) == 0x3e6 &&
    offsetof(ScenarioMetadata, allowedBuildings) == 0x408 &&
    offsetof(ScenarioMetadata, templeComplexes) == 0x4d8 &&
    offsetof(ScenarioMetadata, debtInterestRate) == 0x504 &&
    offsetof(ScenarioMetadata, wideEntryX) == 0x3e8 &&
    offsetof(ScenarioMetadata, wideEntryY) == 0x3f8 &&
    offsetof(ScenarioMetadata, seaLandingX) == 0x4ec &&
    offsetof(ScenarioMetadata, seaLandingY) == 0x4f8 &&
    offsetof(ScenarioMetadata, goalDefinitionIds) == 0x508 &&
    offsetof(ScenarioMetadata, monumentRequiredAmounts) == 0x510 &&
    offsetof(ScenarioMetadata, monumentStoredAmounts) == 0x5a0 &&
    offsetof(ScenarioMetadata, currentPharaoh) == 0x630 &&
    offsetof(ScenarioMetadata, playerTitle) == 0x634 &&
    sizeof(ScenarioMetadata) == 0x638,
    "native scenario metadata fields");
