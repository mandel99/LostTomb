#include "pharaoh/scenario/scene_monument_images.h"
#include "pharaoh/monuments/complex_monument_tables.h"
#include "pharaoh/monuments/mausoleum_parts.h"
#include "pharaoh/monuments/royal_tomb_queries.h"
#include "pharaoh/monuments/stages.h"
#include "pharaoh/rendering/preview_construct_live.h"
#include "pharaoh/monuments/startup_geometry.h"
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

/* vtable +0x20: library 0x0040EB90, Abu Simbel 0x00401AF0 (the caesareum
   place member never asks). */
static void road_access(void *data, void *object, int32_t building, int32_t *x, int32_t *y)
{
    PharaohSceneMonumentImages *const m = data;
    if (object == &m->library_object)
        (void)pharaoh_library_work_tile(m->place.buildings,
            (const PharaohLibraryEntranceDefinition *)(const void *)
            &m->library_object.parts[0].preserved_word_2, building, x, y); /* 0x006FD62C */
    else if (object == &m->abu_simbel_object)
        (void)pharaoh_monument_entrance_offset_6_minus_8(m->place.buildings, building, x, y);
}

/* vtable +0x18: library 0x0040DCA0, caesareum and Abu Simbel 0x004017A0. */
static void update_images(void *data, void *object, int32_t building)
{
    PharaohSceneMonumentImages *const m = data;
    if (object == &m->library_object)
        pharaoh_library_update_map(&m->complex[PHARAOH_SCENE_MONUMENT_LIBRARY], building);
    else if (object == &m->caesareum_object)
        pharaoh_monument_update_image_parts(&m->complex[PHARAOH_SCENE_MONUMENT_CAESAREUM], building);
    else if (object == &m->abu_simbel_object)
        pharaoh_monument_update_image_parts(&m->complex[PHARAOH_SCENE_MONUMENT_ABU_SIMBEL], building);
}

int32_t pharaoh_scene_monument_no_progress(void *object, int32_t building, int32_t mode)
{
    (void)mode;
    return pharaoh_monument_no_progress(object, building, NULL);
}

void pharaoh_scene_bind_monument_construction(PharaohSceneMonumentImages *m,
    PharaohBuildingAllocationContext *allocation, PharaohConstructionSupportContext *support)
{
    m->place.allocation = allocation;
    m->place.support = support;
    m->mausoleum_place.allocation = allocation;
    m->mausoleum_place.support = support;
    m->tomb_construction.allocation = allocation;
    m->tomb_construction.support = support;
    m->sun_temple_construction.allocation = allocation;
    m->sun_temple_construction.support = support;
}

void pharaoh_scene_sun_temple_create(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building)
{
    pharaoh_sun_temple_construct_live(&m->sun_temple_construction, x, y, building);
}
void pharaoh_scene_library_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    pharaoh_library_place(&m->place, &m->library_object, x, y, building, preview);
}
void pharaoh_scene_caesareum_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    pharaoh_caesareum_place(&m->place, &m->caesareum_object, x, y, building, preview);
}
/* vtable +0x18 of the lighthouse, 0x004E69C0. */
static void lighthouse_update(void *data, int32_t building)
{
    PharaohSceneMonumentImages *const m = data;
    pharaoh_lighthouse_update_map(&m->complex[PHARAOH_SCENE_MONUMENT_LIGHTHOUSE], building);
}
void pharaoh_scene_lighthouse_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    pharaoh_lighthouse_construct_live(&m->sun_temple_construction, &m->lighthouse, x, y, building,
        preview);
}
void pharaoh_scene_mausoleum_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t mode)
{
    pharaoh_mausoleum_place(&m->mausoleum_place, x, y, building, mode);
}
const int32_t pharaoh_scene_royal_tomb_part_counts[4] = {0xa7, 0x9e, 0x1b5, 0x201};

/* vtable +0x18 of every royal tomb: 0x005468D0 on the receiving object. */
static void tomb_update(void *user, void *receiver, int32_t building)
{
    PharaohSceneMonumentImages *const m = user;
    for (int32_t k = 0; k < 4; ++k)
        if (m->tomb_object[k] == receiver) pharaoh_royal_tomb_update_map(&m->tomb[k], building);
}
void pharaoh_scene_royal_tomb_place(PharaohSceneMonumentImages *m, int32_t kind, int32_t x,
    int32_t y, int32_t building, uint8_t skip)
{
    void (*const place[4])(PharaohLargeConstructionContext *, void *, int32_t, int32_t, int32_t,
        uint8_t) = {pharaoh_monument_construct_e5, pharaoh_monument_construct_ea,
        pharaoh_monument_construct_eb, pharaoh_monument_construct_ec};
    place[kind](&m->tomb_construction, m->tomb_object[kind], x, y, building, skip);
}

static int32_t tomb_unwind_filter(void *context, void *exception_pointers)
{
    (void)context;
    (void)exception_pointers;
    return 0; /* EXCEPTION_CONTINUE_SEARCH */
}
static void tomb_construct_base(void *object)
{
    memset(object, 0, sizeof(PharaohMonumentObjectHeader));
}
static void tomb_destroy_base(void *object)
{
    (void)object;
}

/* The static initializers 0x00413D00 (small), 0x00413D40 (medium),
   0x00413D80 (grand) and 0x00413DC0 (large) construct the tombs in this
   order from the start of the CRT random sequence; the startup geometry
   0x004141D3 then projects their parts from the tile size. */
static void construct_royal_tombs(PharaohSceneMonumentImages *m,
    const PharaohProjectionSettings *settings)
{
    static const PharaohPreviewBindings base = {NULL, tomb_construct_base, 0x005701A0u};
    static const PharaohCrtEhVectorHost vector = {NULL, tomb_unwind_filter};
    static const PharaohLifecycleGuardLive guard = {NULL, pharaoh_lifecycle_guard_run_direct};
    static const uint32_t vtables[4] = {0x00570160u, 0x00570268u, 0x00570228u, 0x005701E8u};
    static const uint32_t parts_offset[4] = {offsetof(PharaohSmallRoyalTombObject, parts),
        offsetof(PharaohMediumRoyalTombObject, parts), offsetof(PharaohLargeRoyalTombObject, parts),
        offsetof(PharaohGrandRoyalTombObject, parts)};
    void *(*const construct[4])(const PharaohPreviewConstructLive *, void *) = {
        pharaoh_preview_construct_a7_live, pharaoh_preview_construct_9e_live,
        pharaoh_preview_construct_1b5_live, pharaoh_preview_construct_201_live};
    static const int32_t order[4] = {0, 1, 3, 2};
    PharaohCrtRandom random;
    pharaoh_crt_random_seed(&random, 1u);
    m->tomb_object[0] = (uint8_t *)m->tomb_small_object;
    m->tomb_object[1] = (uint8_t *)m->tomb_medium_object;
    m->tomb_object[2] = (uint8_t *)m->tomb_large_object;
    m->tomb_object[3] = (uint8_t *)m->tomb_grand_object;
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t k = order[i];
        const PharaohPreviewConstructLive c = {.base = &base, .vector = &vector,
            .guard = &guard, .random = &random, .destroy_base = tomb_destroy_base,
            .vtable_word = vtables[k]};
        (void)construct[k](&c, m->tomb_object[k]);
        m->tomb_parts[k] = (PharaohProjectionRecord *)(void *)(m->tomb_object[k] + parts_offset[k]);
    }
    pharaoh_small_tomb_part_geometry_initialize(m->tomb_parts[0], settings);
    pharaoh_medium_tomb_part_geometry_initialize(m->tomb_parts[1], settings);
    pharaoh_large_tomb_part_geometry_initialize(m->tomb_parts[2], settings);
    pharaoh_grand_tomb_part_geometry_initialize(m->tomb_parts[3], settings);
    for (int32_t k = 0; k < 4; ++k)
        m->tomb_placement[k] = (PharaohMonumentPlacementObject){
            .parts = (const PharaohMonumentImagePart *)(const void *)m->tomb_parts[k],
            .special_part = (const uint32_t *)(const void *)(m->tomb_object[k] + 0x50),
            .predicate = pharaoh_royal_tomb_terrain_allowed}; /* vtable +0x10 0x00547DE0 */
}

void pharaoh_scene_abu_simbel_place(PharaohSceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    pharaoh_abu_simbel_place(&m->place, &m->abu_simbel_object, x, y, building, preview);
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
    {
        /* Startup 0x004141D3..0x00414223 (after the viewport 0x004303A0):
           each part's tile offset and view offsets from the tile size. */
        const PharaohProjectionSettings settings = {(uint32_t)in->viewport->tile_half_height,
            (uint32_t)in->viewport->tile_half_width};
        pharaoh_abu_simbel_part_geometry_initialize(m->abu_simbel_object.parts, &settings);
        pharaoh_library_part_geometry_initialize(m->library_object.parts, &settings);
        pharaoh_caesareum_part_geometry_initialize(m->caesareum_object.parts, &settings);
        pharaoh_lighthouse_part_geometry_initialize(
            (PharaohProjectionRecord *)(void *)pharaoh_lighthouse_parts, &settings);
        pharaoh_sun_temple_part_geometry_initialize(
            (PharaohProjectionRecord *)(void *)pharaoh_sun_temple_parts, &settings);
        construct_royal_tombs(m, &settings);
    }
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
        .parts = pharaoh_sun_temple_parts, .libraries = libraries,
        .stage_scripts = pharaoh_sun_temple_stage_scripts}; /* 0x00603228 */
    m->sun_temple = (PharaohMonumentImageContext){.surface = in->surface,
        .parts = pharaoh_sun_temple_parts,
        .sun_parts = (const PharaohSunTemplePartDefinition *)(const void *)
            &pharaoh_sun_temple_parts[0].size}; /* 0x00601DE0 */
    pharaoh_monument_bind_image_query(&m->sun_temple, PHARAOH_QUERY_SUN_TEMPLE, &m->sun_temple_query);
    pharaoh_rotated_bind_sun_temple_image(rotated, &m->sun_temple);

    m->tile_chain = (PharaohWalkerTileChainContext){in->walkers, in->walker_grid};
    /* 0x005E2AD8 is projected in place by the startup 0x004DEE10 (0x00414228). */
    m->mausoleum_projection = (PharaohMausoleumProjectionContext){
        .initial_parts = pharaoh_mausoleum_parts, .projected_parts = pharaoh_mausoleum_parts,
        .projection_scale_x = (uint32_t)in->viewport->tile_half_width,
        .projection_scale_y = (uint32_t)in->viewport->tile_half_height};
    pharaoh_mausoleum_projection_initialize(&m->mausoleum_projection);
    m->mausoleum = (PharaohMausoleumImageContext){.surface = in->surface,
        .projection = &m->mausoleum_projection, .walkers = in->walkers,
        .slot_walkers = in->slot_walkers,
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
    /* vtable +0x10: caesareum and library 0x004E5310, lighthouse 0x004E6620,
       Abu Simbel 0x00401440. */
    pharaoh_monument_placement_bind_surface(&m->site, in->surface, &in->surface->geometry->diamond_x_min,
        &in->surface->geometry->diamond_y_min); /* 0x00BCA2E8/0x00BCA2EC */
    for (int32_t k = 0; k < PHARAOH_SCENE_MONUMENT_COUNT; ++k)
        m->placement[k] = (PharaohMonumentPlacementObject){.parts = parts[k],
            .predicate = k == PHARAOH_SCENE_MONUMENT_LIGHTHOUSE ? pharaoh_lighthouse_tile_is_free :
                k == PHARAOH_SCENE_MONUMENT_ABU_SIMBEL ? pharaoh_abu_simbel_tile_is_free :
                pharaoh_monument_tile_is_free};
    m->virtuals = (PharaohMonumentVirtuals){m, road_access, update_images};
    m->place.buildings = in->surface->buildings;
    m->place.undo = in->surface->undo;
    m->place.surface = in->surface;
    m->place.current_player = in->current_player;
    m->place.grid_start = (const int32_t *)(const void *)&in->surface->map->origin;
    m->place.virtuals = &m->virtuals;
    m->sun_temple_construction.buildings = in->surface->buildings;
    m->sun_temple_construction.map_origin = m->place.grid_start;
    m->sun_temple_construction.player = in->current_player;
    m->sun_temple_construction.sun_parts = pharaoh_sun_temple_parts; /* 0x00601DD8 */
    m->sun_temple_construction.image = &m->sun_temple;
    m->sun_temple_construction.undo = in->surface->undo;
    m->sun_temple_construction.surface = in->surface;

    m->lighthouse = (PharaohLighthouseConstructionReceiver){
        .primary_dx = &pharaoh_lighthouse_parts[0].dx, .primary_dy = &pharaoh_lighthouse_parts[0].dy,
        .primary_size = &pharaoh_lighthouse_parts[0].size, /* +0x4C/+0x50/+0x54 */
        .secondary_dx = &pharaoh_lighthouse_parts[1].dx, .secondary_dy = &pharaoh_lighthouse_parts[1].dy,
        .secondary_size = &pharaoh_lighthouse_parts[1].size,
        .secondary_subtype = &pharaoh_lighthouse_parts[1].kind, /* +0x80..+0x8C */
        .state = &m->lighthouse_pending, .user_data = m, .update_map = lighthouse_update};

    m->mausoleum_place.buildings = in->surface->buildings;
    m->mausoleum_place.projection = &m->mausoleum_projection;
    m->mausoleum_place.images = &m->mausoleum;
    m->mausoleum_place.undo = in->surface->undo;
    m->mausoleum_place.current_player = in->current_player;
    m->mausoleum_place.view_orientation = in->surface->orientation;
    m->mausoleum_place.preview_rotation = in->mausoleum_rotation;
    m->mausoleum_place.grid_start = m->place.grid_start;

    load->sphinx_stage_names = pharaoh_sphinx_stage_library_names; /* 0x00601660 */
    load->sphinx_fixed_library = pharaoh_sphinx_fixed_library_name; /* 0x005791B8 */
    m->tomb_construction.buildings = in->surface->buildings;
    m->tomb_construction.player = in->current_player;
    m->tomb_construction.map_origin = m->place.grid_start;
    m->tomb_construction.undo = in->surface->undo;
    m->tomb_construction.surface = in->surface;
    m->tomb_construction.update_map = tomb_update;
    m->tomb_construction.user = m;

    load->sun_temple_images = &m->sun_temple;
    load->mausoleum_images = &m->mausoleum;
    for (int32_t k = 0; k < PHARAOH_SCENE_MONUMENT_COUNT; ++k)
        load->monument_images[rotated_slots[k]] = &m->complex[k];
}
