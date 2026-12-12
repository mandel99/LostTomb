#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>
#include <string.h>

enum {
    GRID_STRIDE = 0xe4,
    ABU_SIMBEL_PART = BuildingAbuSimbel,
    LIBRARY_PART = BuildingAlexandriaLibrary,
    CAESAREUM_PART = BuildingCaesareum
};

typedef struct PartSeed {
    int8_t dx, dy, size, kind;
} PartSeed;

/* Parts 0..10 are cliff pieces (cliff kinds 0..6), 11 the back of the
   middle cut, 12 its front, 13 the stairs and 14..15 the statue pairs. */
static const PartSeed abu_simbel_seeds[16] = {
    {1, 7, 3, 5}, {1, -11, 3, 6}, {-5, 4, 3, 0}, {-5, 1, 3, 0}, {-5, -2, 3, 0},
    {-5, -5, 3, 0}, {-5, -8, 3, 0}, {-2, 7, 3, 1}, {-2, -11, 3, 2}, {-5, 7, 3, 3},
    {-5, -11, 3, 4}, {-2, -2, 3, PHARAOH_ABU_SIMBEL_MIDCUT_BACK},
    {1, -2, 3, PHARAOH_ABU_SIMBEL_MIDCUT_FRONT}, {4, -2, 3, PHARAOH_ABU_SIMBEL_STAIRS},
    {-2, 1, 6, PHARAOH_ABU_SIMBEL_STATUES_FIRST}, {-2, -8, 6, PHARAOH_ABU_SIMBEL_STATUES_SECOND}
};

static const PartSeed library_seeds[25] = {
    {-3, -4, 1, 23}, {2, -4, 1, 24}, {-3, -3, 6, 0}, {-2, 3, 4, 1}, {-2, -7, 4, 2},
    {-3, 3, 1, 7}, {2, 3, 1, 8}, {-4, -2, 1, 17}, {3, -2, 1, 18}, {-5, -1, 2, 13},
    {3, -1, 2, 14}, {-4, 1, 1, 10}, {3, 1, 1, 11}, {-5, 4, 3, 3}, {2, 4, 3, 4},
    {-5, -7, 3, 21}, {2, -7, 3, 22}, {3, 2, 2, 6}, {-5, 2, 2, 5}, {-5, -4, 2, 19},
    {3, -4, 2, 20}, {-5, 1, 1, 9}, {4, 1, 1, 12}, {-5, -2, 1, 15}, {4, -2, 1, 16}
};

static const PartSeed caesareum_seeds[9] = {
    {-7, -7, 5, 0}, {-7, -2, 5, 1}, {-7, 3, 5, 2}, {-2, -7, 5, 3}, {-2, -2, 5, 4},
    {-2, 3, 5, 5}, {3, -7, 5, 6}, {3, -2, 5, 7}, {3, 3, 5, 8}
};

/* Native vtable+0 per class and the "caesareumN" strings 0x005793DC..0x005792F8
   (twelve-byte steps downwards). */
static const uint32_t caesareum_names[20] = {
    0x005793dcu, 0x005793d0u, 0x005793c4u, 0x005793b8u, 0x005793acu,
    0x005793a0u, 0x00579394u, 0x00579388u, 0x0057937cu, 0x00579370u,
    0x00579364u, 0x00579358u, 0x0057934cu, 0x00579340u, 0x00579334u,
    0x00579328u, 0x0057931cu, 0x00579310u, 0x00579304u, 0x005792f8u
};

/* The vector constructor 0x00561441 runs element constructor 0x004E50F0 (all
   thirteen words zero); each part is then copied from a CRect-style temporary
   (0x004E5120 sets words 0..3, 0x004E5140 copies). Words 4..12 of that
   temporary are uninitialized native stack and are taken as zero here; the
   view-geometry member rewrites them before use. */
static void seed_parts(PharaohProjectionRecord *parts, const PartSeed *seeds, int32_t count)
{
    memset(parts, 0, sizeof *parts * (size_t)count);
    for (int32_t i = 0; i < count; ++i) {
        parts[i].map_x = (uint32_t)(int32_t)seeds[i].dx;
        parts[i].map_y = (uint32_t)(int32_t)seeds[i].dy;
        parts[i].preserved_word_2 = (uint32_t)(int32_t)seeds[i].size;
        parts[i].preserved_word_3 = (uint32_t)(int32_t)seeds[i].kind;
    }
}

PharaohAbuSimbelObject *pharaoh_abu_simbel_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohAbuSimbelObject *self)
{
    ops->construct_base(ops->user_data, &self->header);
    self->header.vtable = 0x0056f438u;
    seed_parts(self->parts, abu_simbel_seeds, 16);
    self->header.mode = 0;
    return self;
}

PharaohLibraryObject *pharaoh_library_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohLibraryObject *self)
{
    ops->construct_base(ops->user_data, &self->header);
    self->header.vtable = 0x0056f48cu;
    seed_parts(self->parts, library_seeds, 25);
    self->header.mode = 2;
    return self;
}

PharaohCaesareumObject *pharaoh_caesareum_object_construct(
    const PharaohMonumentObjectOperations *ops, PharaohCaesareumObject *self)
{
    ops->construct_base(ops->user_data, &self->header);
    self->header.vtable = 0x0056f4dcu;
    memcpy(self->part_asset_names, caesareum_names, sizeof caesareum_names);
    seed_parts(self->parts, caesareum_seeds, 9);
    self->header.mode = 2;
    return self;
}

void pharaoh_abu_simbel_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohAbuSimbelObject *self)
{
    ops->update_part_views(ops->user_data, &self->header, self->parts, 16);
}

void pharaoh_library_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohLibraryObject *self)
{
    ops->update_part_views(ops->user_data, &self->header, self->parts, 25);
}

void pharaoh_caesareum_update_part_views(const PharaohMonumentObjectOperations *ops,
    PharaohCaesareumObject *self)
{
    ops->update_part_views(ops->user_data, &self->header, self->parts, 9);
}


typedef enum PlaceStyle {
    STYLE_ABU_SIMBEL,   /* no registration stored, built parts cleared, refresh */
    STYLE_LIBRARY,      /* registration, stage 1 and root, road access */
    STYLE_CAESAREUM     /* registration and root, no road access */
} PlaceStyle;

static void init_monument_fields(PharaohBuildingTypeRecord *b, PlaceStyle style,
    int32_t registration)
{
    if (style == STYLE_ABU_SIMBEL) {
        b->monument_registration = 0;
        b->monument_worker_id = 0;
        b->monument_stage = 0;
    } else {
        b->monument_registration = registration;
        b->monument_stage = style == STYLE_LIBRARY ? 1 : 0;
        b->monument_is_root = 1;
        b->monument_worker_id = 0;
    }
}

static void finish_part(const PharaohMonumentObjectPlaceContext *c, void *self,
    PharaohBuildingTypeRecord *b, int32_t id, PlaceStyle style,
    const PharaohProjectionRecord *part)
{
    if (style != STYLE_CAESAREUM) {
        int32_t ax = (int32_t)part->map_x, ay = (int32_t)part->map_y;

        c->virtuals->road_access(c->virtuals->user_data, self, id, &ax, &ay);
        b->road_access_x = (int16_t)ax;
        b->road_access_y = (int16_t)ay;
    }
    if (style == STYLE_ABU_SIMBEL)
        memset(b->abu_simbel_built_parts, 0, sizeof b->abu_simbel_built_parts);
    c->virtuals->update_images(c->virtuals->user_data, self, id);
    pharaoh_map_building_undo_capture(c->undo, id);
}

static void place_parts(const PharaohMonumentObjectPlaceContext *c,
    PharaohMonumentObjectHeader *self, const PharaohProjectionRecord *parts, int32_t count,
    uint32_t part_type, PlaceStyle style, int32_t x, int32_t y, int32_t building,
    uint8_t preview)
{
    PharaohBuildingTypeRecord *root = &c->buildings[building];
    int32_t registration = 0;
    int32_t previous = building;
    int32_t dx = (int32_t)parts[0].map_x, dy = (int32_t)parts[0].map_y;

    if (preview == 0) {
        int32_t r = pharaoh_construction_monument_register(c->support, building);

        if (style != STYLE_ABU_SIMBEL)
            registration = r;
    }
    root->x = (int16_t)(x + dx);
    root->y = (int16_t)(y + dy);
    root->grid_offset = *c->grid_start + (dy + y) * GRID_STRIDE + dx + x;
    root->subtype = 0;
    root->size = (uint8_t)parts[0].preserved_word_2;
    root->runtime_value_038 = 0;
    init_monument_fields(root, style, registration);
    finish_part(c, self, root, building, style, &parts[0]);
    self->pending = 0;
    for (int32_t i = 1; i < count; ++i) {
        const PharaohProjectionRecord *part = &parts[i];
        int32_t id = pharaoh_building_allocate(c->allocation, *c->current_player, part_type,
            x + (int32_t)part->map_x, y + (int32_t)part->map_y, 0, previous + 1);
        PharaohBuildingTypeRecord *b = &c->buildings[id];

        b->runtime_value_038 = (int16_t)previous;
        c->buildings[previous].next_part_building_id = (int16_t)id;
        b->next_part_building_id = 0;
        b->subtype = (int16_t)i;
        b->size = (uint8_t)part->preserved_word_2;
        init_monument_fields(b, style, registration);
        finish_part(c, self, b, id, style, part);
        previous = id;
    }
    if (style == STYLE_ABU_SIMBEL)
        pharaoh_map_refresh_all_tiles(c->surface);
}

void pharaoh_abu_simbel_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohAbuSimbelObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    place_parts(c, &self->header, self->parts, 16, ABU_SIMBEL_PART, STYLE_ABU_SIMBEL,
        x, y, building, preview);
}

void pharaoh_library_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohLibraryObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    place_parts(c, &self->header, self->parts, 25, LIBRARY_PART, STYLE_LIBRARY,
        x, y, building, preview);
}

void pharaoh_caesareum_place(const PharaohMonumentObjectPlaceContext *c,
    PharaohCaesareumObject *self, int32_t x, int32_t y, int32_t building, uint8_t preview)
{
    place_parts(c, &self->header, self->parts, 9, CAESAREUM_PART, STYLE_CAESAREUM,
        x, y, building, preview);
}

static void run_static_init(const PharaohStaticObjectInitContext *init)
{
    init->construct(init->object);
}

void pharaoh_static_init_library(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_caesareum(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_small_royal_tomb(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_medium_royal_tomb(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_grand_royal_tomb(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_large_royal_tomb(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_abu_simbel(const PharaohStaticObjectInitContext *init) { run_static_init(init); }
void pharaoh_static_init_lighthouse(const PharaohStaticObjectInitContext *init) { run_static_init(init); }

void pharaoh_static_exit_file_list(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_FILE_LIST); }
void pharaoh_static_exit_library(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_LIBRARY); }
void pharaoh_static_exit_caesareum(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_CAESAREUM); }
void pharaoh_static_exit_small_royal_tomb(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_SMALL_ROYAL_TOMB); }
void pharaoh_static_exit_medium_royal_tomb(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_MEDIUM_ROYAL_TOMB); }
void pharaoh_static_exit_grand_royal_tomb(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_GRAND_ROYAL_TOMB); }
void pharaoh_static_exit_large_royal_tomb(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_LARGE_ROYAL_TOMB); }
void pharaoh_static_exit_abu_simbel(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_ABU_SIMBEL); }
void pharaoh_static_exit_lighthouse(PharaohCrtExitRegistry *registry)
{ (void)pharaoh_crt_register_exit_callback(registry, PHARAOH_EXIT_STUB_LIGHTHOUSE); }
