#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "building/TypeQueries.h"

/* Native 32-bit prefix shared by all scripted monument objects. */
typedef struct MonumentAnimation {
    uint32_t vtableToken;
    int32_t frameCount;
    int32_t frame;
} MonumentAnimation;

bool MonumentAnimationTick(MonumentAnimation *state);
int32_t MonumentNoProgress(void *self, int32_t buildingId,
    int32_t *output);

int32_t SmallRoyalTombChamberCount(void);
int32_t GrandRoyalTombChamberCount(void);
int32_t LargeRoyalTombChamberCount(void);
int32_t MediumRoyalTombChamberCount(void);
uint32_t SmallRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY);
uint32_t GrandRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY);
uint32_t LargeRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY);
uint32_t MediumRoyalTombGetAccessTile(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *outX, int32_t *outY);
