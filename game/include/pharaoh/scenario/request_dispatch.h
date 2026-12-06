#ifndef PHARAOH_SCENARIO_REQUEST_DISPATCH_H
#define PHARAOH_SCENARIO_REQUEST_DISPATCH_H
#include "pharaoh/scenario/request_travel.h"
#include "pharaoh/military/request_dispatch.h"
#include "pharaoh/commerce/storage_withdraw.h"
#include "pharaoh/runtime/random_generator.h"

/* Genuine contiguous D3B1C4..D3B387 storage. Unused bytes stay opaque. */
typedef struct PharaohRequestDispatchContext {
    PharaohScenarioEvent *events;
    const int32_t *event_count;
    const PharaohRandomGeneratorContext *random; /* pool D3B1C8, index D3B1C4, values D3B364 */
    uint32_t *treasury;         /* 0x00EA187C: player +0x0C */
    uint32_t *request_expenses; /* 0x00EA5FC8: player +0x4758 */
    const PharaohRequestTravelContext *travel;
    const PharaohMilitaryRequestDispatchContext *military;
    PharaohStorageWithdrawContext *storage;
    const int32_t *current_player; /* 0x00EAAC28 */
} PharaohRequestDispatchContext;

/* Complete0044C1A0. All children use real, shared event/player storage. */
void pharaoh_scenario_request_dispatch(const PharaohRequestDispatchContext *,
    int32_t event_id);
#endif
