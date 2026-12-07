#ifndef PHARAOH_MILITARY_LEGION_REQUESTS_H
#define PHARAOH_MILITARY_LEGION_REQUESTS_H

#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/military/legion_orders.h"
#include "pharaoh/walker/record_queries.h"

#include <stddef.h>
#include <stdint.h>

typedef struct PharaohTroopRequestDefinition {
    uint8_t reserved_00[12];
    int16_t required_strength;
    uint8_t reserved_0e[0x7c - 0x0e];
} PharaohTroopRequestDefinition;

typedef struct PharaohLegionRequestContext {
    PharaohNativeLegionRecord *formations;                      /* 0x00BCB9C8 */
    size_t formation_count;                                     /* 50 records */
    PharaohWalkerQueryRecord *walkers;                          /* 0x00BCD5F8 */
    size_t walker_count;                                        /* 2000 records */
    uint8_t current_player;                                     /* 0x00EAAC28 */
    int32_t *current_walker_id;                                 /* 0x00D056F8 */
    int32_t *force_request_resolution;  /* 0x00EA61FC, the current player's cell */
    const PharaohTroopRequestDefinition *request_definitions;   /* 0x00785D74 */
    int32_t request_definition_count;                           /* 0x00785D70 */
} PharaohLegionRequestContext;

int32_t pharaoh_walker_find_legion_transport_ship(
    PharaohLegionRequestContext *context, int32_t formation_id);
int32_t pharaoh_formation_request_strength(
    const PharaohLegionRequestContext *context, int32_t request_id,
    int32_t *warship_strength, int32_t *legion_strength);
void pharaoh_formation_request_losses(PharaohLegionRequestContext *context,
    int32_t percentage, int32_t request_id);
/* 0x00446260: 1 when the legions were dispatched to the request. */
int32_t pharaoh_scenario_troops_request_dispatched(
    PharaohLegionRequestContext *context, int32_t request_id);

#endif
