#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "walker/Create.h"
#include "military/FormationRecord.h"
typedef struct FormationCreateLive {
    FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const BuildingRecord *buildings; /* 0x007999D8 */
    WalkerCreateContext *create;
    int32_t *legionCount; /* 0x00BCB9B4 */
    int32_t *lastLegionId; /* 0x00BCB9B8, written by the totals 0x004B77D0 */
    int32_t *charioteerFormationCount; /* 0x00EA5F08, the current player's cell */
    int32_t *highestFormationId; /* 0x00BCB9BC */
    const uint8_t *reservedLegionId0; /* 0x006FDCE4 */
    const uint8_t *reservedLegionId1; /* 0x006FDCF0 */
    const uint8_t *reservedLegionId2; /* 0x006FDCFC */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
} FormationCreateLive;
int32_t FormationCreateLegionLive(const FormationCreateLive *,int32_t); /* 0x004B6E10 */
