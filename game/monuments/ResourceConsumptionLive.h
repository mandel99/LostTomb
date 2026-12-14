#pragma once
#include "commerce/TraderRecords.h"
#include "monuments/ImageUpdates.h"
typedef struct MonumentResourceConsumeContext {
    int32_t *amounts; /* 0x00784E78, 36 slots */
    const int32_t *required; /* 0x00784DE8 */
    const TradePrice *prices; /* 0x005D2C48 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    const volatile int32_t *highestBuildingId; /* 0x0078D790 */
    MonumentImageContext *smallRoyalTomb; /* receiver 0x006F9320 */
    MonumentImageContext *mediumRoyalTomb; /* receiver 0x006F5648 */
    MonumentImageContext *largeRoyalTomb; /* receiver 0x006DE9E0 */
    MonumentImageContext *grandRoyalTomb; /* receiver 0x006E9188 */
} MonumentResourceConsumeContext;
void MonumentConsumeMostValuableResource(const MonumentResourceConsumeContext *c); /* 0x00492FC0 */
/* 0x004E5AE0: meaning of this type-dependent numeric query is not established. */
int64_t BuildingTypeScaledValue(const BuildingRecord *buildings, int32_t buildingId);
