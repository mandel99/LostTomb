#include "pharaoh/runtime/crt_static_constructors.h"

void pharaoh_crt_static_ctor_file_list(PharaohFileList *file_list,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_file_list_construct(file_list);
    pharaoh_static_exit_file_list(registry);
}

void pharaoh_crt_static_ctor_library(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_library(init);
    pharaoh_static_exit_library(registry);
}

void pharaoh_crt_static_ctor_caesareum(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_caesareum(init);
    pharaoh_static_exit_caesareum(registry);
}

void pharaoh_crt_static_ctor_small_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_small_royal_tomb(init);
    pharaoh_static_exit_small_royal_tomb(registry);
}

void pharaoh_crt_static_ctor_medium_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_medium_royal_tomb(init);
    pharaoh_static_exit_medium_royal_tomb(registry);
}

void pharaoh_crt_static_ctor_grand_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_grand_royal_tomb(init);
    pharaoh_static_exit_grand_royal_tomb(registry);
}

void pharaoh_crt_static_ctor_large_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_large_royal_tomb(init);
    pharaoh_static_exit_large_royal_tomb(registry);
}

void pharaoh_crt_static_ctor_abu_simbel(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_abu_simbel(init);
    pharaoh_static_exit_abu_simbel(registry);
}

void pharaoh_crt_static_ctor_lighthouse(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_lighthouse(init);
    pharaoh_static_exit_lighthouse(registry);
}

void pharaoh_crt_static_ctor_map_file_list(PharaohFileList *file_list,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_mission_file_list_construct(file_list);
    pharaoh_static_exit_map_file_list(registry);
}

void pharaoh_crt_static_ctor_empire_routes(PharaohEmpireRoute *routes,
    PharaohCrtExitRegistry *registry)
{
    pharaoh_empire_routes_static_init(routes);
    pharaoh_static_exit_empire_routes(registry);
}

void pharaoh_crt_static_ctor_event_manager(const PharaohEventManagerInitContext *event_init, uint8_t *manager,
    PharaohCrtExitRegistry *registry)
{
    (void)pharaoh_event_manager_static_init(event_init, manager);
    pharaoh_static_exit_event_manager(registry);
}

void pharaoh_crt_static_ctor_repair_queues(const PharaohStaticPoolOperations *pool, uint8_t buffers[5][0x1c], uint8_t records[5][0x1c],
    PharaohCrtExitRegistry *registry)
{
    pharaoh_static_init_repair_queues(pool, buffers, records);
    pharaoh_static_exit_repair_queues(registry);
}

int32_t pharaoh_crt_static_ctor_flood_world(const PharaohFloodWorldInitContext *flood,
    const PharaohExitRegistrationBindings *exits)
{
    (void)pharaoh_flood_world_initialize_global(flood);
    return pharaoh_static_register_flood_destructor(exits);
}

int32_t pharaoh_crt_static_ctor_object_a(const PharaohObjectStaticBindings *objects,
    const PharaohExitRegistrationBindings *exits)
{
    (void)pharaoh_static_construct_object_a(objects);
    return pharaoh_static_register_object_a_destructor(exits);
}

int32_t pharaoh_crt_static_ctor_music(PharaohMusicManager *music,
    const PharaohExitRegistrationBindings *exits)
{
    pharaoh_music_global_construct(music);
    return pharaoh_static_register_object_b_destructor(exits);
}

void pharaoh_crt_static_ctor_ferry_queues(PharaohFerryQueueRecord *queues,
    const PharaohFerryQueueStaticInitContext *ferry)
{
    pharaoh_ferry_queue_array_construct(queues);
    pharaoh_ferry_queue_static_init(ferry);
}

int32_t pharaoh_crt_static_ctor_family_file_list(PharaohFileList *file_list,
    const PharaohExitRegistrationBindings *exits)
{
    pharaoh_family_file_list_construct(file_list);
    return pharaoh_static_register_routing_destructor(exits);
}

int32_t pharaoh_crt_static_ctor_sprite_object(const PharaohObjectStaticBindings *objects,
    const PharaohExitRegistrationBindings *exits)
{
    (void)pharaoh_static_construct_sprite_object(objects);
    return pharaoh_static_register_sprite_destructor(exits);
}

void pharaoh_crt_static_ctor_screen_fade(PharaohScreenFade *fade)
{
    pharaoh_screen_fade_initialize(fade);
}

void pharaoh_crt_static_ctor_flood_scale(double *simulation_scale)
{
    pharaoh_flood_simulation_initialize_scale(simulation_scale);
}
