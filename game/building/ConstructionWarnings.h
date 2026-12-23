#pragma once

#include <stdint.h>

enum { WarningResourceCapacity = 64 };

typedef struct ConstructionWarningState {
    uint8_t editorActive;
    uint8_t missionId;
    int32_t warningShown;
    int32_t scenarioMode;
    int32_t population;
    int32_t workersUnemployed;
    int32_t unemploymentPercentage;
    int32_t laborAvailable;
    int32_t laborNeeded;
    int32_t granaryCount;
    int32_t boothCount;
    int32_t bandstandCount;
    int32_t pavilionCount;
    int32_t fortCount;
    int32_t weaponsStored; /* signed player weapons stock 0x004E3240 tests */
    int32_t mapOrigin;
    const int32_t *buildingRequiredWorkers;
    const uint32_t *terrain;
    int32_t industryActive[WarningResourceCapacity];
    int32_t stored[WarningResourceCapacity];
    int16_t tradeStatus[WarningResourceCapacity];
    int32_t (*canProduce)(void *userData, int32_t resource);
    int32_t (*canImport)(void *userData, int32_t resource);
    void (*showWarning)(void *userData, int32_t message,
        int32_t value, int32_t extra); /* 0x004E2970 */
    void *userData;
} ConstructionWarningState;

void WarningWorkers(ConstructionWarningState *, int32_t);
void WarningUnemployment(ConstructionWarningState *);
void WarningLaborNeed(ConstructionWarningState *);
void WarningGranary(ConstructionWarningState *, int32_t);
void WarningBooth(ConstructionWarningState *, int32_t);
void WarningBandstand(ConstructionWarningState *, int32_t);
void WarningPavilion(ConstructionWarningState *, int32_t);
void WarningFort(ConstructionWarningState *, int32_t);
void WarningRecruiter(ConstructionWarningState *, int32_t);
void WarningWell(ConstructionWarningState *,
    int32_t, int32_t, int32_t);
void WarningSandstone(ConstructionWarningState *, int32_t);
void WarningPtolemaic(ConstructionWarningState *, int32_t);
void WarningBrewery(ConstructionWarningState *, int32_t);
void WarningWeaver(ConstructionWarningState *, int32_t);
void WarningJeweler(ConstructionWarningState *, int32_t);
void WarningPotter(ConstructionWarningState *, int32_t);
void WarningPapyrus(ConstructionWarningState *, int32_t);
void WarningPaint(ConstructionWarningState *, int32_t);
void WarningCattle(ConstructionWarningState *, int32_t);
void WarningCarpenters(ConstructionWarningState *, int32_t);
