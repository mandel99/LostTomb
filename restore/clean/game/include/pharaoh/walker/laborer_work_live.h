#ifndef PHARAOH_LABORER_WORK_LIVE_H
#define PHARAOH_LABORER_WORK_LIVE_H
#include "pharaoh/building/type_queries.h"
#include <stddef.h>
typedef uint8_t (*PharaohLaborerWorkCheck)(void *,int32_t,int32_t,uint8_t);
typedef struct PharaohLaborerWorkOperations {
    void *user_data;
    uint8_t (*is_farm)(void *,int32_t); /* 00488030 */
    uint8_t (*active_occupant)(void *,int32_t); /* 004894A0 */
    uint32_t (*resource_permitted)(void *,int32_t); /* 00459240 */
    int32_t (*road_access)(void *,int32_t,int32_t,int32_t); /* 00480180 */
    int32_t (*route_exists)(void *,int32_t,int32_t,int32_t,int32_t); /* 00519840 */
    int32_t (*road_nearby)(void *,int32_t,int32_t,int32_t,int32_t); /* 0047FE60 */
    int32_t (*waiting_mason)(void *,int32_t,uint8_t); /* 004F29E0 */
    uint8_t (*level_tile)(void *,int32_t,int32_t *,int32_t *,uint8_t); /* 004F3370 */
    uint8_t (*pending_piece)(void *,int32_t); /* 004EFD90 */
    int32_t (*storage_source)(void *,int32_t,int32_t,int8_t); /* 0045BB50 */
    int32_t (*pyramid_target)(void *,int32_t,int32_t); /* 004F3000 */
    void (*detach_slot)(void *,int32_t); /* 004B3250 */
    PharaohLaborerWorkCheck sun_temple; /* 005421D0 */
    PharaohLaborerWorkCheck caesareum; /* 004176A0, this=006FD368 */
    PharaohLaborerWorkCheck lighthouse; /* 004E6C10, this=006DE548 */
    PharaohLaborerWorkCheck library; /* 0040ED70, this=006FD5D8 */
    PharaohLaborerWorkCheck mausoleum; /* 004E05F0 */
    PharaohLaborerWorkCheck tomb_e5; /* 00559110, this=006F9320 */
    PharaohLaborerWorkCheck tomb_ea; /* 00559110, this=006F5648 */
    PharaohLaborerWorkCheck tomb_eb; /* 00559110, this=006DE9E0 */
    PharaohLaborerWorkCheck tomb_ec; /* 00559110, this=006E9188 */
} PharaohLaborerWorkOperations;
typedef struct PharaohLaborerWorkLive {
    const int32_t *flood_state; /* native this + 0x32FB4 */
    const int32_t *highest_building; /* 0078D790 */
    const int32_t *locust_countdown; /* 0078D79C */
    const int32_t *pyramid_style; /* 005E4EF4 */
    const int32_t *pyramid_parts,*mastaba_parts; /* 0056F7D8, 0056F7EC */
    int32_t *candidate_count,*candidate_cursor; /* 0078D7F0, 0078D7F4 */
    int16_t *candidate_ids; /* 0078D9A8, 500 words */
    int32_t *distance_dx,*distance_dy; /* 00D3B4FC, 00D3B4F8 */
    const int32_t *result_x,*result_y; /* 00D3B4E4, 00D3B4E0 */
    const int32_t *current_walker; /* 00D056F8 */
    const int16_t *building_grid; /* 00B4E6FC */
    PharaohBuildingTypeRecord *buildings; /* 007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 00BCD5F8 */
    const PharaohLaborerWorkOperations *ops;
} PharaohLaborerWorkLive;
void pharaoh_laborer_find_work_live(const PharaohLaborerWorkLive *c,int32_t walker_id); /* 004BEEB0 */
#endif
