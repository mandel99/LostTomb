/* Pyramid entry tile and mausoleum part chain placement. */
#include "pharaoh/monuments/monument_placement.h"

#include <stddef.h>
#include <string.h>

_Static_assert(offsetof(PharaohBuildingTypeRecord, pyramid_size_variant) == 0x54 &&
    offsetof(PharaohBuildingTypeRecord, monument_stage) == 0x58 &&
    offsetof(PharaohBuildingTypeRecord, monument_worker_id) == 0x5c,
    "native monument record fields");

enum {
    PYRAMID = 0xb7,
    PYRAMID_ENTRY = 0xd7,
    MAUSOLEUM_PART = 0xde,
    MAUSOLEUM_PARTS = 0x74,
    MASTABA_STYLE = 5,
    GRID = 0xe4
};

/* 0x004F5F10: the entry tile of a pyramid's root, relative to the map diamond. */
void pharaoh_pyramid_create_entry_tile(PharaohPyramidEntryContext *c, int32_t building_id)
{
    PharaohPyramidConstructionContext *p = c->pyramid;
    PharaohBuildingTypeRecord *buildings = p->summary->buildings;
    const int32_t size = *c->entry_size;
    int32_t root, tile, x, y, entry;

    if (buildings[building_id].building_type != PYRAMID) {
        return;
    }
    root = building_id - buildings[building_id].subtype;
    tile = buildings[root].grid_offset + (*p->summary->style == MASTABA_STYLE ?
        c->mastaba_entry_offsets[buildings[root].pyramid_size_variant] :
        c->entry_offsets[buildings[root].pyramid_size_variant]);
    x = tile % GRID - *c->diamond_x_min;
    y = tile / GRID - *c->diamond_y_min;
    entry = pharaoh_building_allocate(p->allocation, *p->current_player, PYRAMID_ENTRY, x, y, 0, 0);
    pharaoh_map_building_undo_capture(c->undo, entry);
    pharaoh_building_construction_add_to_map(p->construction, *p->current_player, PYRAMID_ENTRY,
        entry, x, y, size, 0, 0);
    buildings[entry].subtype = (int16_t)root;
}

_Static_assert(offsetof(PharaohBuildingTypeRecord, monument_registration) == 0x54 &&
    offsetof(PharaohBuildingTypeRecord, monument_stage) == 0x58 &&
    offsetof(PharaohBuildingTypeRecord, monument_worker_id) == 0x5c &&
    offsetof(PharaohBuildingTypeRecord, monument_is_root) == 0x60 &&
    offsetof(PharaohBuildingTypeRecord, origin_x) == 0x68 &&
    offsetof(PharaohBuildingTypeRecord, origin_y) == 0x6c &&
    offsetof(PharaohBuildingTypeRecord, mausoleum_orientation) == 0x70,
    "monument part fields keep the native offsets");

/* Shared monument fields of a mausoleum part: registration, stage, worker,
   anchor and orientation (DWORDs +0x54..+0x70). */
static void init_part(PharaohBuildingTypeRecord *b, int32_t size, int32_t registration,
    int32_t root_flag, int32_t x, int32_t y, uint32_t orientation)
{
    b->size = (uint8_t)size;
    b->monument_registration = registration;
    b->monument_stage = 0;
    b->monument_is_root = root_flag;
    b->monument_worker_id = 0;
    b->origin_x = x;
    b->origin_y = y;
    b->mausoleum_orientation = orientation;
}

/* 0x004DF9D0: the root and 115 linked parts (type 0xDE) of a mausoleum. A real
   placement registers the monument; a preview takes its rotation from the
   cursor state. */
void pharaoh_mausoleum_place(PharaohMausoleumPlacementContext *c, int32_t x, int32_t y,
    int32_t building_id, uint8_t preview)
{
    PharaohMausoleumPartDescriptor d;
    PharaohBuildingTypeRecord *root = &c->buildings[building_id];
    int32_t registration = 0;
    uint32_t orientation;
    int32_t previous = building_id;

    if (preview == 0) {
        registration = pharaoh_construction_monument_register(c->support, building_id);
        orientation = (uint32_t)*c->view_orientation;
    } else {
        orientation = (*c->preview_rotation & 0xffffu) >> 13;
    }
    pharaoh_mausoleum_part_describe(c->projection, &d, 0, *c->view_orientation,
        (int32_t)orientation);
    root->x = (int16_t)(d.dx + x);
    root->y = (int16_t)(d.dy + y);
    root->grid_offset = *c->grid_start + (d.dy + y) * GRID + d.dx + x;
    root->subtype = 0;
    root->runtime_value_038 = 0;
    init_part(root, d.size, registration, 1, x, y, orientation);
    pharaoh_mausoleum_update_map(c->images, building_id);
    pharaoh_map_building_undo_capture(c->undo, building_id);
    for (int32_t part = 1; part < MAUSOLEUM_PARTS; ++part) {
        int32_t id;
        PharaohBuildingTypeRecord *b;

        pharaoh_mausoleum_part_describe(c->projection, &d, part, *c->view_orientation,
            (int32_t)orientation);
        id = pharaoh_building_allocate(c->allocation, *c->current_player, MAUSOLEUM_PART,
            d.dx + x, d.dy + y, 0, previous + 1);
        b = &c->buildings[id];
        b->runtime_value_038 = (int16_t)previous;
        b->next_part_building_id = 0;
        c->buildings[previous].next_part_building_id = (int16_t)id;
        b->subtype = (int16_t)part;
        init_part(b, d.size, registration, 0, x, y, orientation);
        pharaoh_mausoleum_update_map(c->images, id);
        pharaoh_map_building_undo_capture(c->undo, id);
        previous = id;
    }
}

static int32_t pyramid_style(const PharaohPyramidPartsContext *c)
{
    return *c->entry->pyramid->summary->style;
}

/* 0x004F3C90: corner parts enter phase 3 and redraw; a complex temple's entry
   segment is refreshed in mode 2. */
void pharaoh_pyramid_mark_corners(PharaohPyramidPartsContext *c, int32_t root)
{
    PharaohPyramidConstructionContext *p = c->entry->pyramid;
    PharaohBuildingTypeRecord *buildings = p->summary->buildings;
    const uint8_t variant = buildings[root].pyramid_size_variant;
    const int32_t rotation = *p->view_orientation / 2;
    const PharaohPyramidCornerList *list = &(pyramid_style(c) != MASTABA_STYLE ?
        c->corner_lists : c->mastaba_corner_lists)[variant];

    for (int32_t i = 0; i < list->count; ++i) {
        const int32_t part = list->entries[i][0] + root;
        buildings[part].pyramid_work_phase = 3;
        buildings[part].pyramid_prep_mask = 0;
        pharaoh_pyramid_update_piece_image(p->images, part, rotation, variant);
    }
    if (pharaoh_pyramid_has_complex_temple(pyramid_style(c), p->complex_temple_by_variant, variant)) {
        const int32_t tile = (p->variant_entry_offsets[variant] + buildings[root].grid_offset) -
            *p->grid_start;
        pharaoh_pyramid_map_segment_update(p->surface, tile % GRID, tile / GRID, 2, 0);
    }
}

/* Native 0x004EE7D4/0x004EE7DF read the entry's second DWORD (+4), its layers. */
static uint8_t layout_layers(const PharaohPyramidPartsContext *c, int32_t variant, int32_t part)
{
    const PharaohPyramidSummaryContext *s = c->entry->pyramid->summary;
    return (uint8_t)(pyramid_style(c) == MASTABA_STYLE ? s->mastaba_layout[variant][part].layers :
        s->pyramid_layout[variant][part].layers);
}

/* Work state shared by every new pyramid part (+0x54..+0x68). */
static void init_pyramid_part(PharaohPyramidPartsContext *c, PharaohBuildingTypeRecord *b, int32_t part)
{
    const int32_t variant = *c->variant;

    b->pyramid_size_variant = (uint8_t)variant;
    b->pyramid_work_phase = 2;
    b->pyramid_work_column = 0;
    b->pyramid_worker_id_64 = 0;
    b->pyramid_work_row = 0;
    b->pyramid_target_layers = layout_layers(c, variant, part);
    b->pyramid_ramp1_height = 0;
    b->pyramid_ramp2_height = 0;
    b->pyramid_prep_mask = 0x0f;
    b->pyramid_worker_x_a = 0;
    b->pyramid_worker_y_a = 0;
    b->pyramid_worker_x_b = 0;
    b->pyramid_worker_y_b = 0;
    b->pyramid_worker_image = 0;
}

static int32_t block_total(const PharaohPyramidPartsContext *c, int32_t variant)
{
    const PharaohPyramidSummaryContext *s = c->entry->pyramid->summary;
    switch (pyramid_style(c)) {
    case 1: return s->bent_block_totals[variant];
    case 2: case 4: return s->block_totals[variant];
    case 3: return s->stepped_block_totals[variant];
    case 5: return s->mastaba_block_totals[variant];
    default: return 0;
    }
}

static void stamp(PharaohPyramidPartsContext *c, int32_t id)
{
    const PharaohPyramidConstructionContext *p = c->entry->pyramid;
    pharaoh_pyramid_stamp_footprint(p->summary->buildings, id, *p->map_width, *p->map_height,
        *p->grid_start, c->farm_display_tile_offsets, c->terrain, c->building_ids, c->mark_cursor);
}

/* 0x004EE780: initialise the root, register it, allocate the remaining parts
   of the selected size variant as a linked chain, then mark the corners and
   create the entry tile. */
void pharaoh_pyramid_create_parts(PharaohPyramidPartsContext *c, uint32_t owner, int32_t x,
    int32_t y, int32_t unused, int32_t root)
{
    PharaohPyramidConstructionContext *p = c->entry->pyramid;
    PharaohBuildingTypeRecord *buildings = p->summary->buildings;
    PharaohBuildingTypeRecord *r = &buildings[root];
    int32_t previous = root;

    (void)unused;
    r->runtime_value_038 = 0;
    init_pyramid_part(c, r, 0);
    /* The native WORD store keeps the low half of the DWORD total. */
    r->monument_remaining_blocks = (int16_t)block_total(c, *c->variant);
    r->subtype = 0;
    r->size = 2;
    stamp(c, root);
    pharaoh_construction_monument_register(c->support, root);
    for (int32_t part = 1;; ++part) {
        const int32_t count = pyramid_style(c) == MASTABA_STYLE ?
            p->summary->mastaba_part_counts[*c->variant] : p->summary->part_counts[*c->variant];
        const int32_t (*offsets)[2];
        int32_t id;
        PharaohBuildingTypeRecord *b;

        if (part >= count) {
            break;
        }
        offsets = pyramid_style(c) == MASTABA_STYLE ? c->mastaba_part_offsets : c->part_offsets;
        id = pharaoh_building_allocate(p->allocation, owner, PYRAMID, offsets[part - 1][0] + x,
            offsets[part - 1][1] + y, 0, previous + 1);
        pharaoh_map_building_undo_capture(c->entry->undo, id);
        b = &buildings[id];
        b->runtime_value_038 = (int16_t)previous;
        buildings[previous].next_part_building_id = (int16_t)id;
        b->next_part_building_id = 0;
        b->subtype = (int16_t)part;
        b->size = 2;
        init_pyramid_part(c, b, part);
        stamp(c, id);
        previous = id;
    }
    previous -= buildings[previous].subtype;
    pharaoh_pyramid_mark_corners(c, previous);
    pharaoh_pyramid_create_entry_tile(c->entry, previous);
}
