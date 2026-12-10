#ifndef PHARAOH_SCENARIO_SCENE_MONUMENT_IMAGES_H
#define PHARAOH_SCENARIO_SCENE_MONUMENT_IMAGES_H
#include <stdint.h>
#include "pharaoh/building/construction_load.h"
#include "pharaoh/map/rotated_buildings.h"
#include "pharaoh/monuments/image_queries.h"
#include "pharaoh/monuments/mausoleum_images.h"
#include "pharaoh/monuments/monument_objects.h"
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
} PharaohSceneMonumentImages;

typedef struct PharaohSceneMonumentImageInputs {
    PharaohMapSurfaceContext *surface;
    const PharaohSceneMonumentAssets *assets;
    PharaohWalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
    int16_t *walker_grid;                 /* 0x00B350DC */
    int16_t *slot_walkers;                /* native slot walker WORDs */
    const int32_t *current_walker;        /* 0x00D056F8 */
} PharaohSceneMonumentImageInputs;

/* Constructs the caesareum, library and Abu Simbel objects through their C
   constructors, binds every image query and publishes the contexts to the
   construction loader and the rotated-building operations. The royal tomb
   contexts stay with their own owners. */
void pharaoh_scene_bind_monument_images(PharaohSceneMonumentImages *m,
    const PharaohSceneMonumentImageInputs *in, PharaohConstructionLoadContext *load,
    PharaohRotatedBuildingOperations *rotated);

#endif
