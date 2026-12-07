#ifndef PHARAOH_LABORER_WORK_LIVE_H
#define PHARAOH_LABORER_WORK_LIVE_H
#include "pharaoh/building/type_queries.h"
#include <stddef.h>
typedef uint8_t (*PharaohLaborerWorkCheck)(void *,int32_t,int32_t,uint8_t);
typedef struct PharaohLaborerWorkOperations {
    void *user_data;
    uint8_t (*is_farm)(void *,int32_t); /* 0x00488030 */
    uint8_t (*active_occupant)(void *,int32_t); /* 0x004894A0 */
    uint32_t (*resource_permitted)(void *,int32_t); /* 0x00459240 */
    int32_t (*road_access)(void *,int32_t,int32_t,int32_t); /* 0x00480180 */
    int32_t (*route_exists)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00519840 */
    int32_t (*road_nearby)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    int32_t (*waiting_mason)(void *,int32_t,uint8_t); /* 0x004F29E0 */
    uint8_t (*level_tile)(void *,int32_t,int32_t *,int32_t *,uint8_t); /* 0x004F3370 */
    uint8_t (*pending_piece)(void *,int32_t); /* 0x004EFD90 */
    int32_t (*storage_source)(void *,int32_t,int32_t,int8_t); /* 0x0045BB50 */
    int32_t (*pyramid_target)(void *,int32_t,int32_t); /* 0x004F3000 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    PharaohLaborerWorkCheck sun_temple; /* 0x005421D0 */
    PharaohLaborerWorkCheck caesareum; /* 0x004176A0, this=006FD368 */
    PharaohLaborerWorkCheck lighthouse; /* 0x004E6C10, this=006DE548 */
    PharaohLaborerWorkCheck library; /* 0x0040ED70, this=006FD5D8 */
    PharaohLaborerWorkCheck mausoleum; /* 0x004E05F0 */
    PharaohLaborerWorkCheck tomb_e5; /* 0x00559110, this=006F9320 */
    PharaohLaborerWorkCheck tomb_ea; /* 0x00559110, this=006F5648 */
    PharaohLaborerWorkCheck tomb_eb; /* 0x00559110, this=006DE9E0 */
    PharaohLaborerWorkCheck tomb_ec; /* 0x00559110, this=006E9188 */
} PharaohLaborerWorkOperations;
typedef struct PharaohLaborerWorkLive {
    const int32_t *flood_state; /* 0x00D386D4 */ /* native this 0x00D05720 + 0x32FB4 */
    const int32_t *highest_building; /* 0x0078D790 */
    const int32_t *locust_countdown; /* 0x0078D79C */
    const int32_t *pyramid_style; /* 0x005E4EF4 */
    const int32_t *pyramid_parts; /* 0x0056F7D8 */
    const int32_t *mastaba_parts; /* 0x0056F7EC */
    int32_t *candidate_count; /* 0x0078D7F0 */
    int32_t *candidate_cursor; /* 0x0078D7F4 */
    int16_t *candidate_ids; /* 0x0078D9A8 */ /* 500 words */
    int32_t *distance_dx; /* 0x00D3B4FC */
    int32_t *distance_dy; /* 0x00D3B4F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohLaborerWorkOperations *ops;
} PharaohLaborerWorkLive;
void pharaoh_laborer_find_work_live(const PharaohLaborerWorkLive *c,int32_t walker_id); /* 0x004BEEB0 */
#endif
