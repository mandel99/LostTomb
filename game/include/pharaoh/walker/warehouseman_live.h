#ifndef PHARAOH_WAREHOUSEMAN_LIVE_H
#define PHARAOH_WAREHOUSEMAN_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_source.h"

/* Warehouseman walker (Pharaoh.exe 0x0048CE30, type 9) of storage yards and
   granaries with its granary, storage and request searches. Destination
   searches leave their road tile in result_x/result_y. */
typedef struct PharaohWarehousemanLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*cart_image)(void *,int32_t); /* 0x0048B4A0 */
    void (*detach_slot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*follow_link)(void *,int32_t); /* 0x00475B50, result unused */
    uint8_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    void (*gathering_rank)(void *,int32_t,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *); /* 0x0045B880 */
    int32_t (*find_source)(void *,int32_t,int32_t,int32_t); /* 0x0045BB50 */
    uint32_t (*monument_destination)(void *,int32_t,int32_t,uint32_t,uint32_t); /* 0x0045F7B0 */
    uint32_t (*industry_destination)(void *,uint32_t,uint32_t,uint32_t); /* 0x0045EAB0 */
    uint32_t (*food_destination)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045D9E0 */
    int32_t (*getting_destination)(void *,int32_t,int32_t,int32_t); /* 0x0045DCC0 */
    uint32_t (*storage_destination)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045ACF0 */
    int32_t (*request_destination)(void *,int32_t,int32_t,int32_t); /* 0x0045F450 */
    int32_t (*getting_source)(void *,int32_t); /* 0x0045DE80 */
    int32_t (*storage_deliver)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*granary_add)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E220 */
    int32_t (*workshop_add)(void *,int32_t,int32_t,int32_t); /* 0x0045FE20 */
    int32_t (*recruiter_add)(void *,int32_t,int32_t,int32_t); /* 0x00460890 */
    void (*unload)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0048CAA0 */
    int32_t (*take_food)(void *,int32_t,int32_t); /* 0x0045E150 */
    int32_t (*granary_remove)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E360 */
    int32_t (*storage_withdraw)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B570 */
    uint32_t (*choose_destination)(void *,int32_t,int32_t); /* 0x0048AE50 */
    int32_t (*nearest)(void *,int32_t,const int32_t *,int32_t); /* 0x004B28F0, 1-based */
    int32_t (*distance)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0045DC50 */
    const int32_t *current_walker; /* 0x00D056F8 */
    int32_t *result_x; /* 0x00D3B4E4 */
    int32_t *result_y; /* 0x00D3B4E0 */
    const uint8_t *road_networks; /* 0x00A76AEC, per tile */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8, stop flags +0x2A88 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const uint32_t *editor_active; /* 0x00784BBC */
    const int32_t *highest_building; /* 0x0078D790 */
    const int32_t *model_workers; /* 0x00705EB8, 40-byte entries */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    int32_t *candidate_count; /* 0x0096E6B0 */
    int32_t *candidate_tiles; /* 0x0096E6B4 */
    int32_t *candidate_buildings; /* 0x00972534 */
    const int16_t *granary_list; /* 0x0078D8D4 */
    const int32_t *granary_count; /* 0x0078D9A0 */
    uint32_t *picked_food; /* 0x0078D99C */
    const PharaohStorageSourceSlot *slots; /* 0x007900BC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int8_t (*cart_offsets)[2]; /* 0x005DC23C, 8 pairs */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWarehousemanLive;

int32_t pharaoh_granary_take_food_live(const PharaohWarehousemanLive *c, int32_t getter, int32_t source); /* 0x0045E150 */
int32_t pharaoh_granary_getting_destination_live(const PharaohWarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network); /* 0x0045DCC0 */
int32_t pharaoh_granary_getting_source_live(const PharaohWarehousemanLive *c, int32_t getter); /* 0x0045DE80 */
int32_t pharaoh_building_request_destination_live(const PharaohWarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network); /* 0x0045F450 */
void pharaoh_walker_warehouseman_unload_live(const PharaohWarehousemanLive *c, int32_t amount,
    int32_t walker, int32_t network, int32_t finish); /* 0x0048CAA0 */
void pharaoh_walker_warehouseman_action_live(const PharaohWarehousemanLive *c); /* 0x0048CE30 */
#endif
