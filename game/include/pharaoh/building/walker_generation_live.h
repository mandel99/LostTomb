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
    PharaohBuildingTypeRecord *buildings; /* 007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 00BCD5F8 */
    const PharaohBuildingModelRecord *models; /* 00705EA4 */
    const int32_t *highest_building; /* 0078D790 */
    int32_t *soldiers_available; /* 00BCB9AC */
    int32_t *special_spawned; /* 0078D584 */
    uint8_t *reset_player_flag; /* 00BCA348 */
    uint8_t *players; /* 00EA1870, stride 49D8 */
    const int32_t *current_player; /* 00EAAC28 */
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
    const int8_t *desirability; /* 00AC2D4C */
    const uint8_t *water_image_flags; /* 00ACF85C */
    uint32_t *image_grid; /* 00B7482C */
    const int32_t *water_image_base; /* 00F569D4 */
    const int32_t *tutorial_override; /* 00E38EBC */
    const int8_t *mission_id; /* 00E38EA8 */
    const int32_t *tutorial_mission; /* 00579600 */
    const uint8_t *tutorial_blocked, *tutorial_ready; /* 007027C4/C3 */
    int32_t *tutorial_counter; /* 0078D828 */
    const uint8_t *gatherer_enabled_4b,*gatherer_enabled_5a; /* 00978D98/9A */
    PharaohRandomGeneratorContext *random; /* 00D3B364,00D3B1C8,00D3B1C4 */
    /* Shipwright and ferry owners: adapters share the live road result. */
    const int32_t *free_boats; /* 00605A0C */
    const int32_t *fishing_boat_work; /* 00709648 */
    int32_t *ferry_path_words; /* 009784DC, 11 DWORD stride */
    int32_t (*boat_destination)(void *,uint32_t);
    uint8_t (*boat_needed)(void *,int32_t *);
    uint8_t (*boat_order_pop)(void *,int32_t,int32_t *);
    uint32_t (*water_next)(void *,int32_t,int32_t,uint32_t);
    void (*boat_init_transport)(void *,int32_t);
    void (*boat_init_combat)(void *,int32_t);
    int32_t (*ferry_allocate)(void *);
    int32_t *priest_name_counters; /* 00D056A0..00D056B0, reverse group order */
    int32_t (*temple_road)(void *,int32_t,int32_t,int32_t); /* 00480460 */
    const int32_t *market_food_count,*market_foods; /* 00F53DD8/DDC */
    const int32_t *market_tick; /* 0078D7C4 */
    uint8_t (*market_image)(void *,int32_t); /* 004673C0 */
    void (*market_supply)(void *,int32_t,int32_t); /* 00455CC0 */
    int32_t (*market_destination)(void *,int32_t,uint8_t,int32_t *,uint8_t *); /* 00456FC0 */
    const uint8_t *storage_resource_states; /* 007900C2, stride 0xC4 */
    int32_t (*granary_road)(void *,int32_t,int32_t); /* 004806A0 */
    /* 0045B880 lies outside the 439-function pack: explicit native owner
       adapter, with six independent DWORD output cells in native order. */
    void (*storage_requests)(void *,int32_t,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *);
    int32_t (*storage_send)(void *,int32_t,int32_t,bool); /* 0045BF00 / 0045CE90 */
    int32_t (*yard_amount)(void *,int32_t,int32_t); /* 0045D510 */
    void (*storage_remove)(void *,int32_t,int32_t,int32_t,int32_t,bool); /* 0045B570 / 0045E360 */
    int32_t (*storage_count)(void *,int32_t,int32_t); /* 0045BB30 */
    void (*storage_choose)(void *,int32_t,int32_t,int32_t,uint8_t *,uint8_t *,uint32_t *); /* 004611D0 */
    void *user;
    uint32_t (*time_get_time)(void *); /* IAT 0x0056F22C */
    /* Existing industry clean owner uses a separate compact view; integration
       adapters bind 00455BF0/00455C30 with native building IDs. */
    int32_t (*produced)(void *,int32_t);
    void (*start_production)(void *,int32_t);
    /* Additional owners with state outside this module's reconstructed fields. */
    void (*native_crops)(void *,int32_t); /* 0047C260 */
    void (*recruit_type)(void *,int32_t); /* 004B76B0 */
    void (*recruit_soldier)(void *,int32_t); /* 004B70C0, prior batch owner */
} PharaohWalkerGenerationLive;
/* Native logical void return. Original incidental EAX is not modeled. */
void pharaoh_walker_generation_live(PharaohWalkerGenerationLive *c);
#endif
