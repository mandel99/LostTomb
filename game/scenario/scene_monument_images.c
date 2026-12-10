#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/monuments/complex_monument_tables.h"
#include "pharaoh/monuments/mausoleum_parts.h"
#include "pharaoh/monuments/sun_temple_parts.h"
#include <string.h>

/* Special part (+0x50) each tomb object's constructor stores: 0x0054314B,
   0x00556837, 0x0054FF57 and 0x00548147 (vtables 570160/570268/570228/5701E8). */
static const int32_t tomb_last_part[4] = {166, 10, 436, 31};

/* The base constructor 0x004E5210 fills the header (vtable, mode, base part
   and names); the image and work paths read only the derived part records. */
static void construct_base(void *user_data, PharaohMonumentObjectHeader *object)
{
    (void)user_data;
    memset(object, 0, sizeof *object);
}

void pharaoh_scene_bind_monument_images(PharaohSceneMonumentImages *m,
    const PharaohSceneMonumentImageInputs *in, PharaohConstructionLoadContext *load,
    PharaohRotatedBuildingOperations *rotated)
{
    static const enum PharaohMonumentQueryMethod queries[PHARAOH_SCENE_MONUMENT_COUNT] = {
        PHARAOH_QUERY_CAESAREUM, PHARAOH_QUERY_LIGHTHOUSE, PHARAOH_QUERY_LIBRARY,
        PHARAOH_QUERY_ABU_SIMBEL};
    /* vtable +0x18: caesareum and Abu Simbel 0x004017A0, lighthouse 0x004E69C0,
       library 0x0040DCA0. */
    static const enum PharaohMonumentImageMethod methods[PHARAOH_SCENE_MONUMENT_COUNT] = {
        PHARAOH_IMAGE_PARTS, PHARAOH_IMAGE_LIGHTHOUSE, PHARAOH_IMAGE_LIBRARY, PHARAOH_IMAGE_PARTS};
    static const int32_t rotated_slots[PHARAOH_SCENE_MONUMENT_COUNT] = {
        PHARAOH_ROTATED_CAESAREUM, PHARAOH_ROTATED_LIGHTHOUSE, PHARAOH_ROTATED_LIBRARY,
        PHARAOH_ROTATED_ABU_SIMBEL};
    const PharaohMonumentObjectOperations ops = {.construct_base = construct_base};
    const PharaohSpriteLibraryLoadContext *libraries = in->assets->libraries; /* 0x00F55BB0 */
    const PharaohMonumentImagePart *parts[PHARAOH_SCENE_MONUMENT_COUNT];

    (void)pharaoh_caesareum_object_construct(&ops, &m->caesareum_object);
    (void)pharaoh_library_object_construct(&ops, &m->library_object);
    (void)pharaoh_abu_simbel_object_construct(&ops, &m->abu_simbel_object);
    parts[PHARAOH_SCENE_MONUMENT_CAESAREUM] =
        (const PharaohMonumentImagePart *)(const void *)m->caesareum_object.parts;
    parts[PHARAOH_SCENE_MONUMENT_LIGHTHOUSE] = pharaoh_lighthouse_parts;
    parts[PHARAOH_SCENE_MONUMENT_LIBRARY] =
        (const PharaohMonumentImagePart *)(const void *)m->library_object.parts;
    parts[PHARAOH_SCENE_MONUMENT_ABU_SIMBEL] =
        (const PharaohMonumentImagePart *)(const void *)m->abu_simbel_object.parts;
    for (int32_t k = 0; k < PHARAOH_SCENE_MONUMENT_COUNT; ++k) {
        m->complex_query[k] = (PharaohMonumentQueryContext){.surface = in->surface,
            .parts = parts[k], .libraries = libraries,
            .stage_scripts = k == PHARAOH_SCENE_MONUMENT_CAESAREUM ? pharaoh_caesareum_stage_names :
                k == PHARAOH_SCENE_MONUMENT_LIGHTHOUSE ? pharaoh_lighthouse_stage_names : NULL};
        m->complex[k] = (PharaohMonumentImageContext){.surface = in->surface, .parts = parts[k]};
        pharaoh_monument_bind_image_query(&m->complex[k], queries[k], &m->complex_query[k]);
        rotated->monument[rotated_slots[k]] = pharaoh_monument_image_binding(methods[k], &m->complex[k]);
    }

    m->sun_temple_query = (PharaohMonumentQueryContext){.surface = in->surface,
        .parts = pharaoh_sun_temple_parts, .libraries = libraries};
    m->sun_temple = (PharaohMonumentImageContext){.surface = in->surface,
        .parts = pharaoh_sun_temple_parts,
        .sun_parts = (const PharaohSunTemplePartDefinition *)(const void *)
            &pharaoh_sun_temple_parts[0].size}; /* 0x00601DE0 */
    pharaoh_monument_bind_image_query(&m->sun_temple, PHARAOH_QUERY_SUN_TEMPLE, &m->sun_temple_query);
    pharaoh_rotated_bind_sun_temple_image(rotated, &m->sun_temple);

    m->tile_chain = (PharaohWalkerTileChainContext){in->walkers, in->walker_grid};
    m->mausoleum_projection = (PharaohMausoleumProjectionContext){
        .initial_parts = pharaoh_mausoleum_parts}; /* 0x005E2AD8 */
    m->mausoleum = (PharaohMausoleumImageContext){.surface = in->surface,
        .projection = &m->mausoleum_projection, .slot_walkers = in->slot_walkers,
        .current_walker_id = in->current_walker, .libraries = libraries,
        .mausoleum_size = in->assets->mausoleum_size, /* 0x00E94E18 */
        .animation_set = in->assets->animation_set}; /* 0x00784CBC */
    pharaoh_mausoleum_bind_image_query(&m->mausoleum);
    pharaoh_mausoleum_bind_tile_chains(&m->mausoleum, &m->tile_chain);
    pharaoh_rotated_bind_mausoleum_image(rotated, &m->mausoleum);

    m->tomb_rock = (PharaohMapRockVariantContext){.adjacent = in->surface->adjacent,
        .current_tile = in->surface->current_tile, .terrain = in->surface->map->terrain,
        .building_ids = in->surface->building_ids, .buildings = in->surface->buildings,
        .random = in->surface->random};
    {
        PharaohMonumentImageContext *images[4];
        PharaohRoyalTombImageContext *tomb_queries[4];
        for (int32_t k = 0; k < 4; ++k) {
            m->tomb_query[k] = (PharaohRoyalTombImageContext){.surface = in->surface,
                .walkers = in->walkers, .last_part = &tomb_last_part[k], .idle = &m->tomb_idle[k],
                .stored_resources = in->tombs_delivered, .required_resources = in->tombs_required};
            m->tomb[k] = (PharaohMonumentImageContext){.surface = in->surface,
                .city_overlay = in->overlay, .last_part = &tomb_last_part[k],
                .idle = &m->tomb_idle[k], .rock = &m->tomb_rock};
            images[k] = &m->tomb[k];
            tomb_queries[k] = &m->tomb_query[k];
            load->monument_images[PHARAOH_ROTATED_SMALL_TOMB + k] = &m->tomb[k];
        }
        pharaoh_rotated_bind_royal_tomb_images(rotated, images, tomb_queries);
    }
    load->sun_temple_images = &m->sun_temple;
    load->mausoleum_images = &m->mausoleum;
    for (int32_t k = 0; k < PHARAOH_SCENE_MONUMENT_COUNT; ++k)
        load->monument_images[rotated_slots[k]] = &m->complex[k];
}
