#pragma once
#include "military/LegionRequests.h"
#include "military/TransportBoats.h"
#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"

typedef struct MilitaryRequestDispatchContext {
    LegionRequestContext *legions; /* actual50x144 and2000x388 pools */
    ScenarioEvent *events; /* 0x00785D74 */
    const int32_t *eventCount; /* 0x00785D70 */
    const EmpireRouteRecord *routes; /* 0x00776FB0 */
    const uint32_t *currentPlayer; /* 0x00EAAC28, full DWORD */
    const int16_t *cityX; /* 0x00EA3FF0: player +0x2780 */
    const int16_t *cityY; /* 0x00EA3FF2: player +0x2782 */
    int16_t *slotWalkers; /* 0x00D04E58 */
} MilitaryRequestDispatchContext;

/* Complete004B84B0. The child contexts borrow the same native pools and
   current-walker scratch. Their actual C children do not change the player. */
void FormationLegionsDispatchToRequest(
    const MilitaryRequestDispatchContext *,int32_t eventId);
