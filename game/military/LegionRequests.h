#pragma once

#include "core/PercentageScale.h"
#include "military/LegionOrders.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include <stdint.h>
#include "military/FormationRecord.h"

typedef struct TroopRequestDefinition {
    uint8_t reserved[12];
    int16_t requiredStrength;
    uint8_t reserved2[0x7c - 0x0e];
} TroopRequestDefinition;

typedef struct LegionRequestContext {
    FormationRecord *formations;                      /* 0x00BCB9C8 */
    size_t formationCount;                                     /* 50 records */
    WalkerRecord *walkers;                          /* 0x00BCD5F8 */
    size_t walkerCount;                                        /* 2000 records */
    uint8_t currentPlayer;                                     /* 0x00EAAC28 */
    int32_t *currentWalkerId;                                 /* 0x00D056F8 */
    int32_t *forceRequestResolution;  /* 0x00EA61FC, the current player's cell */
    const TroopRequestDefinition *requestDefinitions;   /* 0x00785D74 */
    int32_t requestDefinitionCount;                           /* 0x00785D70 */
} LegionRequestContext;

int32_t WalkerFindLegionTransportShip(
    LegionRequestContext *context, int32_t formationId);
int32_t FormationRequestStrength(
    const LegionRequestContext *context, int32_t requestId,
    int32_t *warshipStrength, int32_t *legionStrength);
void FormationRequestLosses(LegionRequestContext *context,
    int32_t percentage, int32_t requestId);
/* 0x00446260: 1 when the legions were dispatched to the request. */
int32_t ScenarioTroopsRequestDispatched(
    LegionRequestContext *context, int32_t requestId);
