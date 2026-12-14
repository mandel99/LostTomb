#pragma once
#include "scenario/RequestTravel.h"
#include "military/RequestDispatch.h"
#include "commerce/StorageWithdraw.h"
#include "runtime/RandomGenerator.h"

/* Genuine contiguous D3B1C4..D3B387 storage. Unused bytes stay opaque. */
typedef struct RequestDispatchContext {
    ScenarioEvent *events;
    const int32_t *eventCount;
    const RandomGeneratorContext *random; /* pool D3B1C8, index D3B1C4, values D3B364 */
    uint32_t *treasury;         /* 0x00EA187C: player +0x0C */
    uint32_t *requestExpenses; /* 0x00EA5FC8: player +0x4758 */
    const RequestTravelContext *travel;
    const MilitaryRequestDispatchContext *military;
    StorageWithdrawContext *storage;
    const int32_t *currentPlayer; /* 0x00EAAC28 */
} RequestDispatchContext;

/* Complete0044C1A0. All children use real, shared event/player storage. */
void ScenarioRequestDispatch(const RequestDispatchContext *,
    int32_t eventId);
