#ifndef PHARAOH_SCENARIO_SCENE_MONUMENT_IMAGES_H
#define PHARAOH_SCENARIO_SCENE_MONUMENT_IMAGES_H
#include <stdint.h>
#include "pharaoh/building/construction_load.h"
#include "pharaoh/map/rotated_buildings.h"
#include "pharaoh/monuments/image_queries.h"
#include "pharaoh/monuments/mausoleum_images.h"
#include "pharaoh/monuments/construction_live.h"
#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/monuments/monument_placement.h"
#include "pharaoh/monuments/placement.h"
#include "pharaoh/monuments/royal_tomb_images.h"
#include "pharaoh/monuments/large_construction_live.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/scenario/scene_assets.h"
#include "pharaoh/walker/tile_chain.h"

/* Complex monument order of the image contexts below (the walker work and its
   monument job objects use the same order). */
enum {
    PHARAOH_SCENE_MONUMENT_CAESAREUM,
    PHARAOH_SCENE_MONUMENT_LIGHTHOUSE,
    PHARAOH_SCENE_MONUMENT_LIBRARY,
    PHARAOH_SCENE_MONUMENT_ABU_SIMBEL,
    PHARAOH_SCENE_MONUMENT_COUNT
};

/* The monument objects' part records and image methods that the construction
   loader 0x00470990, the rotated-building refresh 0x0046D840 and the walker
   work share. The native keeps them in the static monument objects. */
typedef struct PharaohSceneMonumentImages {
    PharaohCaesareumObject caesareum_object;  /* 0x006FD368 */
    PharaohLibraryObject library_object;      /* 0x006FD5D8 */
    PharaohAbuSimbelObject abu_simbel_object; /* 0x006DE650 */
    PharaohMonumentQueryContext sun_temple_query;
    PharaohMonumentQueryContext complex_query[PHARAOH_SCENE_MONUMENT_COUNT];
    PharaohMonumentImageContext sun_temple; /* 0x00541920 */
    PharaohMonumentImageContext complex[PHARAOH_SCENE_MONUMENT_COUNT];
    PharaohMausoleumProjectionContext mausoleum_projection;
    PharaohMausoleumImageContext mausoleum; /* 0x004DFBB0, 0x004DFD90 */
    PharaohWalkerTileChainContext tile_chain;
    /* Small, medium, large and grand royal tombs (0x005468D0). */
    uint32_t tomb_idle[4]; /* +0x54 of the tomb objects 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188 */
    PharaohRoyalTombImageContext tomb_query[4];
    PharaohMapRockVariantContext tomb_rock;
    PharaohMonumentImageContext tomb[4];
    /* Placement through the commit 0x004728A0 and the loader's place members:
       each object's vtable +0x10 site predicate, +0x18 image update and +0x20
       road access tile. The construction host supplies the allocation. */
    PharaohMonumentPlacementContext site;
    PharaohMonumentPlacementObject placement[PHARAOH_SCENE_MONUMENT_COUNT];
    PharaohMonumentVirtuals virtuals;
    PharaohMonumentObjectPlaceContext place;
    PharaohMonumentConstructionLive sun_temple_construction;
    /* Lighthouse object 0x006DE548: parts at +0x4C (pharaoh_lighthouse_parts)
       and the pending word +0x08 its place member clears. */
    int32_t lighthouse_pending;
    PharaohLighthouseConstructionReceiver lighthouse;
    PharaohMausoleumPlacementContext mausoleum_place;
    /* The royal tomb objects 0x006F9320 (small), 0x006F5648 (medium),
       0x006DE9E0 (large) and 0x006E9188 (grand) in their native layouts,
       built by 0x005430E0/0x005567D0/0x0054FEF0/0x005480E0. */
    uint32_t tomb_small_object[0x4048 / 4];
    uint32_t tomb_medium_object[0x3cd4 / 4];
    uint32_t tomb_large_object[0xa7a4 / 4];
    uint32_t tomb_grand_object[0xc4bc / 4];
    uint8_t *tomb_object[4];
    PharaohProjectionRecord *tomb_parts[4];
    PharaohMonumentPlacementObject tomb_placement[4];
    PharaohLargeConstructionContext tomb_construction;
} PharaohSceneMonumentImages;

typedef struct PharaohSceneMonumentImageInputs {
    PharaohMapSurfaceContext *surface;
    const PharaohSceneMonumentAssets *assets;
    PharaohWalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
    int16_t *walker_grid;                 /* 0x00B350DC */
    int16_t *slot_walkers;                /* native slot walker WORDs */
    const int32_t *current_walker;        /* 0x00D056F8 */
    const int32_t *overlay;               /* current overlay */
    const int32_t *tombs_delivered;       /* 0x00784E78 */
    const int32_t *tombs_required;        /* 0x00784DE8 */
    const uint32_t *current_player;       /* 0x00EAAC28 */
    const PharaohCityViewportGeometry *viewport; /* 0x0070E44C/0x0070E45C */
    const uint32_t *mausoleum_rotation;   /* 0x00702798, carried mausoleum record */
} PharaohSceneMonumentImageInputs;

/* Constructs the caesareum, library and Abu Simbel objects through their C
   constructors, binds every image query and publishes the contexts to the
   construction loader and the rotated-building operations. Bound again after
   every read, because the surface's grid pointers follow the loaded scene. */
void pharaoh_scene_bind_monument_images(PharaohSceneMonumentImages *m,
    const PharaohSceneMonumentImageInputs *in, PharaohConstructionLoadContext *load,
    PharaohRotatedBuildingOperations *rotated);

/* Allocation and support owners of the place members (the construction host
   binds them once; the scene rebinds everything else per read). */
void pharaoh_scene_bind_monument_construction(PharaohSceneMonumentImages *m,
    PharaohBuildingAllocationContext *allocation, PharaohConstructionSupportContext *support);

/* Loader members 0x005417B0, 0x0040DA90, 0x00417180 and 0x004015A0. */
void pharaoh_scene_sun_temple_create(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building);
void pharaoh_scene_library_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
void pharaoh_scene_caesareum_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
void pharaoh_scene_lighthouse_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview); /* 0x004E6840 */
void pharaoh_scene_mausoleum_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t mode); /* 0x004DF9D0 */
/* Royal tomb place members 0x00545C30/0x00559130/0x00556480/0x0054FBA0
   (kind 0 small, 1 medium, 2 large, 3 grand). */
void pharaoh_scene_royal_tomb_place(PharaohSceneMonumentImages *m, int32_t kind, int32_t x,
    int32_t y, int32_t building, uint8_t skip);
extern const int32_t pharaoh_scene_royal_tomb_part_counts[4];
void pharaoh_scene_abu_simbel_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
/* Object +0x0C progress (vtable +0x0C, 0x004E52D0) of the complex monuments. */
int32_t pharaoh_scene_monument_no_progress(void *object, int32_t building, int32_t mode);

#endif
