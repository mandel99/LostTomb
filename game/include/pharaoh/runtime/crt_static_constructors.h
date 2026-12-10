#ifndef PHARAOH_RUNTIME_CRT_STATIC_CONSTRUCTORS_H
#define PHARAOH_RUNTIME_CRT_STATIC_CONSTRUCTORS_H
#include "pharaoh/core/static_lifetimes.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/core/ring_queue.h"
#include "pharaoh/core/dynamic_queue_growth.h"
#include "pharaoh/events/event_wrappers.h"
#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/rendering/preview_wrappers.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/runtime/file_list.h"
#include "pharaoh/runtime/music_manager.h"
#include "pharaoh/simulation/flood_season_updates.h"
#include "pharaoh/simulation/flood_simulation.h"

/* C++ static constructors of the CRT initializer table 0x00576000. Each
   builds one global object and registers its destructor; the native calls
   the constructor and tail-jumps to the registration. */
/* 0x00402360: the scenario file list. */
void pharaoh_crt_static_ctor_file_list(PharaohFileList *file_list,
    PharaohCrtExitRegistry *registry);
/* 0x00413C70: the library 0x006FD5D8. */
void pharaoh_crt_static_ctor_library(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413CB0: the caesareum 0x006FD368. */
void pharaoh_crt_static_ctor_caesareum(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413CF0: the small royal tomb 0x006F9320. */
void pharaoh_crt_static_ctor_small_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413D30: the medium royal tomb. */
void pharaoh_crt_static_ctor_medium_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413D70: the grand royal tomb. */
void pharaoh_crt_static_ctor_grand_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413DB0: the large royal tomb. */
void pharaoh_crt_static_ctor_large_royal_tomb(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413DF0: Abu Simbel 0x006DE650. */
void pharaoh_crt_static_ctor_abu_simbel(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x00413E30: the lighthouse 0x006DE548. */
void pharaoh_crt_static_ctor_lighthouse(const PharaohStaticObjectInitContext *init,
    PharaohCrtExitRegistry *registry);
/* 0x0041E050: the map file list. */
void pharaoh_crt_static_ctor_map_file_list(PharaohFileList *file_list,
    PharaohCrtExitRegistry *registry);
/* 0x004424A0: the empire routes. */
void pharaoh_crt_static_ctor_empire_routes(PharaohEmpireRoute *routes,
    PharaohCrtExitRegistry *registry);
/* 0x00448390: the event manager. */
void pharaoh_crt_static_ctor_event_manager(const PharaohEventManagerInitContext *event_init, uint8_t *manager,
    PharaohCrtExitRegistry *registry);
/* 0x00451A60: the five repair queues. */
void pharaoh_crt_static_ctor_repair_queues(const PharaohStaticPoolOperations *pool, uint8_t buffers[5][0x1c], uint8_t records[5][0x1c],
    PharaohCrtExitRegistry *registry);
/* 0x004BD270: the flood world. */
int32_t pharaoh_crt_static_ctor_flood_world(const PharaohFloodWorldInitContext *flood,
    const PharaohExitRegistrationBindings *exits);
/* 0x004CDF70: static object A. */
int32_t pharaoh_crt_static_ctor_object_a(const PharaohObjectStaticBindings *objects,
    const PharaohExitRegistrationBindings *exits);
/* 0x004CDFB0: the music manager. */
int32_t pharaoh_crt_static_ctor_music(PharaohMusicManager *music,
    const PharaohExitRegistrationBindings *exits);
/* 0x004F64A0: the ferry queues. */
void pharaoh_crt_static_ctor_ferry_queues(PharaohFerryQueueRecord *queues,
    const PharaohFerryQueueStaticInitContext *ferry);
/* 0x00516570: the family file list. */
int32_t pharaoh_crt_static_ctor_family_file_list(PharaohFileList *file_list,
    const PharaohExitRegistrationBindings *exits);
/* 0x0053DA50: the sprite object. */
int32_t pharaoh_crt_static_ctor_sprite_object(const PharaohObjectStaticBindings *objects,
    const PharaohExitRegistrationBindings *exits);
/* 0x00413E70: the screen fade object. */
void pharaoh_crt_static_ctor_screen_fade(PharaohScreenFade *fade);
/* 0x004BD300: the flood simulation scale. */
void pharaoh_crt_static_ctor_flood_scale(double *simulation_scale);

#endif
