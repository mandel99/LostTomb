#ifndef PHARAOH_MILITARY_REQUEST_DISPATCH_H
#define PHARAOH_MILITARY_REQUEST_DISPATCH_H
#include "pharaoh/military/legion_requests.h"
#include "pharaoh/military/transport_boats.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/events/event_queries.h"

typedef struct PharaohMilitaryRequestDispatchContext {
    PharaohLegionRequestContext *legions; /* actual50x144 and2000x388 pools */
    PharaohScenarioEvent *events; /* 0x00785D74 */
    const int32_t *event_count; /* 0x00785D70 */
    const PharaohEmpireRouteRecord *routes; /* 0x00776FB0 */
    const uint32_t *current_player; /* 0x00EAAC28, full DWORD */
    const int16_t *city_x; /* 0x00EA3FF0: player +0x2780 */
    const int16_t *city_y; /* 0x00EA3FF2: player +0x2782 */
    int16_t *slot_walkers; /* 0x00D04E58 */
} PharaohMilitaryRequestDispatchContext;

/* Complete004B84B0. The child contexts borrow the same native pools and
   current-walker scratch. Their actual C children do not change the player. */
void pharaoh_formation_legions_dispatch_to_request(
    const PharaohMilitaryRequestDispatchContext *,int32_t event_id);
#endif
