#ifndef PHARAOH_REQUEST_RECALL_LIVE_H
#define PHARAOH_REQUEST_RECALL_LIVE_H
#include "pharaoh/military/legion_requests.h"
#include "pharaoh/military/native_orders.h"
#include "pharaoh/map/ferry_routing.h"
#include "pharaoh/building/type_queries.h"
typedef struct PharaohRequestRecallLive {
    PharaohLegionRequestContext *legions;
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohNativeOrderLineContext *line;
    PharaohFerryMapContext *ferry;
    const int32_t *current_player; /* 0x00EAAC28 */
    int32_t *map_result_x; /* 0x00D3B4E4, the ferry search result */
    int32_t *map_result_y; /* 0x00D3B4E0 */
} PharaohRequestRecallLive;
void pharaoh_formation_recall_request_live(const PharaohRequestRecallLive *,int32_t); /* 0x004B8690 */
#endif
