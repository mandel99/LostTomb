#ifndef PHARAOH_FORMATION_CREATE_LIVE_H
#define PHARAOH_FORMATION_CREATE_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/create.h"
typedef struct PharaohFormationCreateLive {
    PharaohFormationTotalsRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerCreateContext *create;
    int32_t *legion_count; /* 0x00BCB9B4 */
    int32_t *last_legion_id; /* 0x00BCB9B8, written by the totals 0x004B77D0 */
    int32_t *kind13_count; /* 0x00EA5F08, the current player's cell */
    int32_t *highest_formation_id; /* 0x00BCB9BC */
    const uint32_t *reserved_legion_id_0; /* 0x006FDCE4 */
    const uint32_t *reserved_legion_id_1; /* 0x006FDCF0 */
    const uint32_t *reserved_legion_id_2; /* 0x006FDCFC */
    const int32_t *current_player; /* 0x00EAAC28 */
} PharaohFormationCreateLive;
int32_t pharaoh_formation_create_legion_live(const PharaohFormationCreateLive *,int32_t); /* 0x004B6E10 */
#endif
