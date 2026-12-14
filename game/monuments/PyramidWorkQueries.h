#pragma once

#include "building/TypeQueries.h"

typedef struct PyramidWorkDescriptor {
    int32_t part;
    int32_t firstWorkerThreshold;
    int32_t secondWorkerThreshold;
    int32_t reserved;
    int32_t reserved2;
} PyramidWorkDescriptor;

uint8_t PyramidPieceHasPendingWork(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const uint8_t *styleOneThreeColumnRows);
int32_t PyramidAvailableWorkerSlot(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const int32_t *descriptorCounts,
    const PyramidWorkDescriptor *descriptorsByVariant);
void PyramidCollectWorkPieces(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const int32_t *regularPartCounts,
    const int32_t *styleFivePartCounts,
    int32_t *frontierParts, int32_t *frontierCount);

uint8_t PyramidLinkedWorkerActive(
    const WalkerQueryRecord *walkers, int32_t walkerId, int32_t ownerId);
