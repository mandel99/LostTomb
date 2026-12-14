#pragma once

#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct EmpireSupplyContext {
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const EmpireTradeAmounts *routeLimits; /* 0x0077646C */
    const int16_t *allowedBuildings; /* 0x00784CE0 */
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
} EmpireSupplyContext;

typedef struct ResourceAvailabilityContext {
    const EmpireSupplyContext *supply;
    const ScenarioEvent *events; /* 0x00785D74 */
    const uint32_t *eventCount; /* 0x00785D70 */
    int32_t *resourceCount; /* 0x00F53E6C */
    int32_t *resources; /* 0x00F53E70, 36 DWORDs */
    int32_t *foodCount; /* 0x00F53DD8 */
    int32_t *foods; /* 0x00F53DDC, 36 DWORDs */
} ResourceAvailabilityContext;

/* Complete typed reuse of EconomySupply53/ResourceAvailability. Inputs use
 * native resource indices and a valid allocated scenario event range. */
uint32_t EmpireCanProduceResource(
    const EmpireSupplyContext *c, int32_t resource);
uint32_t EmpireCanProduceResourcePotentially(
    const EmpireSupplyContext *c, int32_t resource);
uint8_t CityResourceAvailableFromEvents(
    const ResourceAvailabilityContext *c, int32_t resource);
void CityResourceDetermineAvailable(
    const ResourceAvailabilityContext *c);
