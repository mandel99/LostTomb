#ifndef PHARAOH_WALKER_GENERATION_LIVE_H
#define PHARAOH_WALKER_GENERATION_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/work_camp.h"
#include "pharaoh/monuments/guild_spawners.h"
#include "pharaoh/military/recruiter_spawn.h"
#include "pharaoh/building/farm_harvest.h"
#include "pharaoh/map/water_building_images.h"
#include "pharaoh/map/native_leaf_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Complete target routine 00462180, with explicit bindings for the live
 * state and original helper owners. */
typedef struct PharaohWalkerGenerationLive {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingModelRecord *models; /* 0x00705EA4 */
    const int32_t *highest_building; /* 0x0078D790 */
    int32_t *soldiers_available; /* 0x00BCB9AC */
    int32_t *special_spawned; /* 0x0078D584 */
    uint8_t *reset_player_flag; /* 0x00BCA348 */
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohRoadAccessContext *road; /* shared D3B4E4/D3B4E0 result */
    PharaohWalkerCreateContext *create;
    PharaohWorkCampContext *camp;
    PharaohGodEffectContext *patrol;
    PharaohGuildSpawnContext *guild;
    PharaohFarmHarvestContext *farm;
    PharaohWaterSupplyImageContext *water_supply;
    PharaohRecruiterSpawnContext *recruiter;
    const PharaohWaterTargetContext *water;
    PharaohMapSurfaceContext *surface;
    const PharaohTutorialCompletionContext *tutorial;
    const int8_t *desirability; /* 0x00AC2D4C */
    const uint8_t *water_image_flags; /* 0x00ACF85C */
    uint32_t *image_grid; /* 0x00B7482C */
    const int32_t *water_image_base; /* 0x00F569D4 */
    const int32_t *tutorial_override; /* 0x00E38EBC */
    const int8_t *mission_id; /* 0x00E38EA8 */
    const int32_t *tutorial_mission; /* 0x00579600 */
    const uint8_t *tutorial_blocked; /* 0x007027C4 */
    const uint8_t *tutorial_ready; /* 0x007027C3 */
    int32_t *tutorial_counter; /* 0x0078D828 */
    const uint8_t *gatherer_enabled_4b; /* 0x00978D98 */
    const uint8_t *gatherer_enabled_5a; /* 0x00978D9A */
    PharaohRandomGeneratorContext *random; /* 00D3B364,00D3B1C8,00D3B1C4 */
    /* Shipwright and ferry owners: adapters share the live road result. */
    const int32_t *free_boats; /* 0x00605A0C */
    const int32_t *fishing_boat_work; /* 0x00709648 */
    int32_t *ferry_path_words; /* 0x009784DC, 11 DWORD stride */
    int32_t (*boat_destination)(void *,uint32_t); /* 0x00460EA0 */
    uint8_t (*boat_needed)(void *,int32_t *); /* 0x00460FB0 */
    uint8_t (*boat_order_pop)(void *,int32_t,int32_t *); /* 0x00460F70 */
    uint32_t (*water_next)(void *,int32_t,int32_t,uint32_t); /* 0x004806C0 */
    void (*boat_init_transport)(void *,int32_t); /* 0x004620C0 */
    void (*boat_init_combat)(void *,int32_t); /* 0x00461F90 */
    int32_t (*ferry_allocate)(void *); /* 0x0046F140 */
    int32_t *priest_name_counters; /* 0x00D056A0, through 00D056B0 in reverse group order */
    int32_t (*temple_road)(void *,int32_t,int32_t,int32_t); /* 0x00480460 */
    const int32_t *market_food_count; /* 0x00F53DD8 */
    const int32_t *market_foods; /* 0x00F53DDC */
    const int32_t *market_tick; /* 0x0078D7C4 */
    uint8_t (*market_image)(void *,int32_t); /* 0x004673C0 */
    void (*market_supply)(void *,int32_t,int32_t); /* 0x00455CC0 */
    int32_t (*market_destination)(void *,int32_t,uint8_t,int32_t *,uint8_t *); /* 0x00456FC0 */
    const uint8_t *storage_resource_states; /* 0x007900C2, stride 0xC4 */
    int32_t (*granary_road)(void *,int32_t,int32_t); /* 0x004806A0 */
    /* 0045B880 lies outside the 439-function pack: explicit native owner
       adapter, with six independent DWORD output cells in native order. */
    void (*storage_requests)(void *,int32_t,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *); /* 0x0045B880 */
    int32_t (*storage_send)(void *,int32_t,int32_t,bool); /* 0045BF00 / 0045CE90 */
    int32_t (*yard_amount)(void *,int32_t,int32_t); /* 0x0045D510 */
    void (*storage_remove)(void *,int32_t,int32_t,int32_t,int32_t,bool); /* 0045B570 / 0045E360 */
    int32_t (*storage_count)(void *,int32_t,int32_t); /* 0x0045BB30 */
    void (*storage_choose)(void *,int32_t,int32_t,int32_t,uint8_t *,uint8_t *,uint32_t *); /* 0x004611D0 */
    void *user;
    uint32_t (*time_get_time)(void *); /* IAT 0x0056F22C */
    /* Existing industry clean owner uses a separate compact view; integration
       adapters bind 00455BF0/00455C30 with native building IDs. */
    int32_t (*produced)(void *,int32_t); /* 0x00455BF0 */
    void (*start_production)(void *,int32_t); /* 0x00455C30 */
    /* Additional owners with state outside this module's reconstructed fields. */
    void (*native_crops)(void *,int32_t); /* 0x0047C260 */
    void (*recruit_type)(void *,int32_t); /* 0x004B76B0 */
    void (*recruit_soldier)(void *,int32_t); /* 0x004B70C0, prior batch owner */
} PharaohWalkerGenerationLive;
/* Native logical void return. Original incidental EAX is not modeled. */
void pharaoh_walker_generation_live(PharaohWalkerGenerationLive *c);
#endif
