#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

enum { CitySoundDirectionCount = 29 };

typedef struct CitySoundViewRecord {
    int32_t active;
    int32_t totalBuildings;
    int32_t reserved08;
    int32_t directionBuildings[CitySoundDirectionCount];
} CitySoundViewRecord;

typedef struct CitySoundInitializeContext {
    int32_t (*records)[32]; /* 0x00702900, 70 records */
    uint32_t *lastUpdateTick; /* 0x007028FC */
    void *clockUserData;
    uint32_t (*getTick)(void *userData); /* timeGetTime, IAT 0x0056F22C */
} CitySoundInitializeContext;

/* Completed C initializer reused from MissionSetup; native0041D730. */
void SoundCityInitialize(const CitySoundInitializeContext *c);

void SoundCityMarkBuildingView(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, int32_t direction,
    const int32_t *buildingTypeSoundIds, int32_t soundSuppressed,
    CitySoundViewRecord *soundViews);
void SoundCityPlay(int32_t records[70][32], int32_t currentTick,
    int32_t *lastPlayTick, int32_t *lastSoundId);
int32_t SoundCityBuildingAmbientCategory(int32_t buildingType);
