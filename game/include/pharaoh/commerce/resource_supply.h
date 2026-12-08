#ifndef PHARAOH_COMMERCE_RESOURCE_SUPPLY_H
#define PHARAOH_COMMERCE_RESOURCE_SUPPLY_H

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohEmpireSupplyContext {
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const PharaohEmpireTradeAmounts *route_limits; /* 0x0077646C */
    const int16_t *allowed_buildings; /* 0x00784CE0 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
} PharaohEmpireSupplyContext;

typedef struct PharaohResourceAvailabilityContext {
    const PharaohEmpireSupplyContext *supply;
    const PharaohScenarioEvent *events; /* 0x00785D74 */
    const uint32_t *event_count; /* 0x00785D70 */
    int32_t *resource_count; /* 0x00F53E6C */
    int32_t *resources; /* 0x00F53E70, 36 DWORDs */
    int32_t *food_count; /* 0x00F53DD8 */
    int32_t *foods; /* 0x00F53DDC, 36 DWORDs */
} PharaohResourceAvailabilityContext;

/* Complete typed reuse of EconomySupply53/ResourceAvailability. Inputs use
 * native resource indices and a valid allocated scenario event range. */
uint32_t pharaoh_empire_can_produce_resource(
    const PharaohEmpireSupplyContext *c, int32_t resource);
uint32_t pharaoh_empire_can_produce_resource_potentially(
    const PharaohEmpireSupplyContext *c, int32_t resource);
uint8_t pharaoh_city_resource_available_from_events(
    const PharaohResourceAvailabilityContext *c, int32_t resource);
void pharaoh_city_resource_determine_available(
    const PharaohResourceAvailabilityContext *c);

#endif
