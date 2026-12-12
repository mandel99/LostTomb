#include "pharaoh/monuments/stages.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/monuments/monument_objects.h"
#include "pharaoh/rendering/monument_scene_data.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/monuments/definitions.h"

_Static_assert(offsetof(PharaohBuildingTypeRecord, monument_remaining_blocks)
    == 0xc8, "native signed remaining-block count");

/* Complete hot-C translation of native 0x004F6020. */
bool pharaoh_pyramid_is_complete(const PharaohBuildingTypeRecord *buildings,
    int32_t building_id, const PharaohPyramidCompletionOperations *operations)
{
    const PharaohBuildingTypeRecord *part = &buildings[building_id];
    if (part->building_type != BuildingPyramid) return false;
    const PharaohBuildingTypeRecord *main =
        &buildings[(int32_t)((uint32_t)building_id - (uint32_t)part->subtype)];
    const int32_t size = main->pyramid_size_variant;
    if (main->monument_remaining_blocks >= 1) return false;
    if (operations->has_complex_temple(operations->user_data, size))
        return operations->complex_temple_free_tile(operations->user_data,
            main, size) == 0;
    return true;
}

_Static_assert(sizeof(PharaohPyramidWorkDescriptor) == 20,
    "native pyramid work descriptor must remain five DWORDs");
_Static_assert(sizeof(PharaohMonumentLayoutPair) == 8,
    "native monument layout pair must remain two DWORDs");
_Static_assert(sizeof(PharaohPyramidWorkSegment) == 16,
    "native pyramid work segment must remain four DWORDs");

/* Complete logical-byte one-callee C translation of Pharaoh.exe 0x004F28B0. */
uint8_t pharaoh_pyramid_part_is_pair_second(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count)
{
    uint8_t second_side = (uint8_t)building_id;
    if (pharaoh_pyramid_find_paired_work_piece(buildings, building_id,
            pyramid_style, regular_pairs, style_five_pairs, frontier_parts,
            frontier_count, &second_side) < 1)
        return 0;
    return second_side != 0;
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004F28E0. */
int32_t pharaoh_pyramid_pair_waiting_mason(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count)
{
    uint8_t second_side = (uint8_t)building_id;
    const int32_t paired_id = pharaoh_pyramid_find_paired_work_piece(
        buildings, building_id, pyramid_style, regular_pairs,
        style_five_pairs, frontier_parts, frontier_count, &second_side);
    int32_t walker_id;
    if (paired_id < 1) return -1;
    walker_id = buildings[paired_id].walker_id;
    if (walker_id != 0) {
        if (walkers[walker_id].type == WalkerTypeBricklayer)
            return walkers[walker_id].action_state == BricklayerActionWaiting ? walker_id : 0;
        if (walkers[walker_id].type == WalkerTypeStoneMason)
            return walkers[walker_id].action_state == StonemasonActionSelectingPiece ? walker_id : 0;
    }
    return 0;
}
_Static_assert(sizeof(PharaohPyramidSpecialStageEntry) == 8,
    "native pyramid special-stage entry must remain two DWORDs");

_Static_assert(offsetof(PharaohMonumentSpotAssignment, walker_id) == 0x12 &&
    offsetof(PharaohMonumentSpotAssignment, action_state) == 0x14,
    "native monument spot assignment layout");
_Static_assert(offsetof(PharaohObeliskWorkSpot, walker_type) == 4 &&
    offsetof(PharaohObeliskWorkSpot, assignment) == 8 &&
    sizeof(PharaohObeliskWorkSpot) == 0x10,
    "native obelisk work spot layout");
_Static_assert(sizeof(PharaohMonumentMenuOption) == 16,
    "native monument menu option value layout");

enum {
    LIBRARY_PARTS = 25, LIBRARY_PREPARED = 2, LIBRARY_COMPLETE = 21,
    LIBRARY_WORK_TICKS = 100, CAESAREUM_PARTS = 9,
    CAESAREUM_COMPLETE = 19, ABU_SIMBEL_PARTS = 16,
    ABU_SIMBEL_COMPLETE = 56, LIGHTHOUSE_COMPLETE = 9,
    PART_KIND_WORKED = 0, PART_KIND_TOWER = 0, WORK_COMPLETE = 1,
    WALKER_LABORER = 85, ACTION_LABORER_IDLE = 8,
    KEPT_FROM_EARLIER_MISSION = 0xFFFF, SPOTS_PER_TABLE = 3,
    TOMB_NEIGHBOURS = 6, TOMB_OPENS_NEIGHBOURS = 3, TOMB_DONE = 4,
    TOMB_STOCK_FULL = 400,
    PROGRESS_COMPLETE = 100, SMALL_TOMB_PARTS = 167,
    MEDIUM_TOMB_PARTS = 158, LARGE_TOMB_PARTS = 437,
    GRAND_TOMB_PARTS = 513, TYPE_SMALL_TOMB = 229,
    TYPE_MEDIUM_TOMB = 234, TYPE_LARGE_TOMB = 235, TYPE_GRAND_TOMB = 236
};

/* Complete C translation of Pharaoh.exe 0x004F08C0. */
void pharaoh_monument_part_coordinates(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t step,
    int32_t pyramid_style, int32_t tile_pixel_width,
    int32_t tile_pixel_height, int32_t view_orientation,
    const PharaohMonumentCoordinateTables *tables, int32_t *x, int32_t *y)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    int32_t tier, height, index, orientation, rotation, slot;
    if (step < 1) {
        *x = 0;
        *y = 15;
        return;
    }
    tier = (step - 1) / 6;
    height = pyramid_style == 1 ?
        tables->style_one_heights[tier + building->pyramid_size_variant * 6] :
        tier * 90;
    *x = tile_pixel_width + 1;
    *y = -(tile_pixel_height + height);

    if (pyramid_style == 5) {
        index = building->subtype + building->pyramid_size_variant * 36;
        orientation = tables->style_five_orientations[index * 2];
    } else {
        index = building->subtype + building->pyramid_size_variant * 144;
        orientation = tables->regular_orientations[index * 2];
    }
    rotation = view_orientation / 2;
    if (orientation < 4) {
        orientation += rotation;
        if (orientation >= 4) orientation -= 4;
    } else if (orientation < 8) {
        orientation += rotation;
        if (orientation >= 8) orientation -= 4;
    }
    if (orientation < 9) {
        if (building->pyramid_work_row < building->pyramid_target_layers) orientation = 8;
        slot = (step - 1) % 6 + orientation * 6;
        if (pyramid_style == 3) {
            index = slot * 4;
            if (building->origin_x == 0) {
                *x += tables->style_three_offsets[index];
                height = tables->style_three_offsets[index + 1];
            } else {
                *x += tables->style_three_offsets[index + 2];
                height = tables->style_three_offsets[index + 3];
            }
            *y += height;
            *x += 5;
            *y += 8;
            *x += 1;
            *y += 19;
            return;
        }
        index = slot * 2;
        *x += tables->regular_offsets[index];
        *y += tables->regular_offsets[index + 1];
        if (building->origin_x != 0) {
            *x += tables->main_part_offsets[orientation * 2];
            *y += tables->main_part_offsets[orientation * 2 + 1];
        }
    }
    *x += 1;
    *y += 19;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x0040CB40. */
uint8_t pharaoh_monument_menu_option_allowed(
    uint32_t phase, PharaohMonumentMenuOption option)
{
    const uint16_t kind = (uint16_t)option.words[0];
    const uint16_t subtype = (uint16_t)(option.words[0] >> 16);
    if (phase == 0u) return 0;
    if (kind == MonumentKindMonument &&
        (subtype == MonumentSphinx || subtype == MonumentMausoleum ||
         subtype == MonumentObelisk || subtype == MonumentSunTemple))
        return 1;
    if (phase == 3u)
        return kind != MonumentKindPyramid &&
            (subtype == MonumentAlexandriaLibrary ||
             subtype == MonumentCaesareum ||
             subtype == MonumentPharosLighthouse);
    if (phase == 2u)
        return kind != MonumentKindPyramid &&
            (subtype == MonumentSmallRoyalTomb ||
             subtype == MonumentMediumRoyalTomb ||
             subtype == MonumentLargeRoyalTomb ||
             subtype == MonumentGrandRoyalTomb);
    if (phase == 4u)
        return kind != MonumentKindPyramid && subtype == MonumentAbuSimbel;
    if (phase == 1u && kind != MonumentKindPyramid) return 0;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004F3360. */
int32_t pharaoh_pyramid_level_stage_next(int32_t stage)
{
    ++stage;
    return stage == 3 ? 4 : stage;
}

/* Complete C translation of Pharaoh.exe 0x0041F8B0. */
int32_t pharaoh_library_spot_table_variant(int32_t animation_counter)
{
    return (animation_counter / 2) & 1;
}

/* Complete C translation of Pharaoh.exe 0x0041F8C0. */
void pharaoh_library_spot_table_set_variant(int32_t building_variant,
    int32_t *active_variant, uint32_t destination[888],
    const uint32_t standard_source[888],
    const uint32_t alternate_source[888])
{
    if (building_variant != 0 && building_variant != 4) {
        *active_variant = 2;
        memcpy(destination, alternate_source, 888 * sizeof(uint32_t));
    } else {
        *active_variant = 0;
        memcpy(destination, standard_source, 888 * sizeof(uint32_t));
    }
}

/* Complete C translation of Pharaoh.exe 0x0041FD80. */
void pharaoh_monument_spot_attach_figure(
    PharaohMonumentSpotAssignment *spot,
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id)
{
    spot->walker_id = (int16_t)walker_id;
    if (walker_id != 0)
        spot->action_state = (uint8_t)walkers[walker_id].action_state;
}

/* Body of Pharaoh.exe 0x004E6070 for a known building type. */
void pharaoh_obelisk_count_assigned_for_type(int32_t walker_type,
    int32_t *count, int32_t building_type,
    const PharaohObeliskWorkSpot *small_spots,
    const PharaohObeliskWorkSpot *large_spots)
{
    const int32_t small_obelisk = 0xcf;
    const int32_t spot_count = building_type == small_obelisk ?
        10 : 18;
    const PharaohObeliskWorkSpot *spots =
        building_type == small_obelisk ? small_spots : large_spots;
    int32_t index;
    *count = 0;
    for (index = 0; index < spot_count; ++index) {
        if (spots[index].assignment->walker_id != 0 &&
            spots[index].walker_type == walker_type) {
            ++*count;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004E6070. */
void pharaoh_obelisk_count_assigned_walkers(int32_t walker_type,
    int32_t *count,int32_t building_id,const PharaohBuildingTypeRecord *buildings,
    const PharaohObeliskWorkSpot *small_spots,const PharaohObeliskWorkSpot *large_spots)
{
    pharaoh_obelisk_count_assigned_for_type(walker_type,count,buildings[building_id].building_type,small_spots,large_spots);
}

/* Complete C translation of Pharaoh.exe 0x00401AF0. */
uint8_t pharaoh_monument_entrance_offset_6_minus_8(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *x, int32_t *y)
{
    const PharaohBuildingTypeRecord *root =
        &buildings[building_id - buildings[building_id].subtype];
    *x = root->x + 6;
    *y = root->y - 8;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040EB90. */
uint8_t pharaoh_library_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    const PharaohLibraryEntranceDefinition *definitions,
    int32_t building_id, int32_t *x, int32_t *y)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    if (building->monument_stage < 3) {
        const int32_t half =
            definitions[building->subtype].width / 2;
        *x = building->x + half;
        *y = building->y + half;
    } else {
        building = &buildings[building_id - building->subtype];
        *x = building->x + 3;
        *y = building->y + 11;
    }
    return 1;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004E6AE0. */
uint8_t pharaoh_lighthouse_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    int32_t building_id, int32_t *x, int32_t *y)
{
    *x = buildings[building_id].x + 2;
    *y = buildings[building_id].y + 6;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00417490. */
uint8_t pharaoh_caesareum_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    int32_t map_view_orientation, int32_t building_id,
    int32_t *x, int32_t *y)
{
    const PharaohBuildingTypeRecord *root =
        &buildings[building_id - buildings[building_id].subtype];
    switch (map_view_orientation / 2) {
    case 0: *x = root->x + 8;  *y = root->y + 15; break;
    case 1: *x = root->x - 1;  *y = root->y + 8;  break;
    case 2: *x = root->x + 6;  *y = root->y - 1;  break;
    case 3: *x = root->x + 15; *y = root->y + 6;  break;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004ECEA0. */


/* Complete full-EAX C translation of Pharaoh.exe 0x004F2720. */
int32_t pharaoh_monument_find_layout_pair(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    const uint32_t variant = building->pyramid_size_variant;
    const int32_t part = building->subtype;
    const int32_t root = building_id - part;
    const PharaohMonumentLayoutPair *pair = pyramid_style == 5u ?
        &style_five_pairs[variant * 20u] :
        &regular_pairs[variant * 78u];
    while (pair->left_part >= 0) {
        if (pair->right_part == part) return root + pair->left_part;
        if (pair->left_part == part) return root + pair->right_part;
        ++pair;
    }
    return -1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004F2190. */
int32_t pharaoh_pyramid_next_work_piece(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, const PharaohPyramidWorkSegment segments[6])
{
    const int32_t part = buildings[building_id].subtype;
    const int32_t root = building_id - part;
    int32_t index;
    for (index = 0; index < 6; ++index) {
        const PharaohPyramidWorkSegment *segment = &segments[index];
        if (part < segment->low || part > segment->high) continue;
        if (part >= segment->low && part <= segment->descending_end) {
            if (part == segment->low)
                return root + segment->descending_end + 1;
            return building_id - 1;
        }
        if (part >= segment->ascending_start && part <= segment->high) {
            if (part == segment->high)
                return root + segment->ascending_start - 1;
            return building_id + 1;
        }
        return building_id + ((part & 1) != 0 ? -2 : 2);
    }
    return building_id;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004F27B0. */
int32_t pharaoh_pyramid_find_paired_work_piece(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count,
    uint8_t *second_side)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    const uint32_t variant = building->pyramid_size_variant;
    const int32_t part = building->subtype;
    const PharaohMonumentLayoutPair *pair = pyramid_style == 5u ?
        &style_five_pairs[variant * 20u] :
        &regular_pairs[variant * 78u];
    int32_t target = 0;
    uint8_t side = 0;
    int32_t index;
    *second_side = 0;
    while (pair->left_part >= 0) {
        if (part == pair->right_part) {
            target = pair->left_part;
            side = 1;
            break;
        }
        if (part == pair->left_part) {
            target = pair->right_part;
            side = 0;
            break;
        }
        ++pair;
    }
    if (pair->left_part < 0) return -1;
    for (index = 0; index < frontier_count; ++index) {
        const int32_t candidate = frontier_parts[index];
        if (buildings[candidate].subtype == target) {
            *second_side = side;
            return candidate;
        }
    }
    return -1;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004F3D70. */


/* Complete one-callee C translation of Pharaoh.exe 0x004F4420. */
int32_t pharaoh_pyramid_tile_storage_capacity(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int16_t *building_id_grid, uint32_t cell, uint32_t pyramid_style,
    const PharaohPyramidSpecialStageTable *regular_tables,
    const PharaohPyramidSpecialStageTable *style_five_tables)
{
    const int32_t stage = pharaoh_pyramid_effective_tile_stage(buildings,
        building_id_grid, cell, pyramid_style, regular_tables,
        style_five_tables);
    return stage >= 2 && stage <= 12 ? 50 : 0;
}

/* Complete C translations of Pharaoh.exe 0x004F4A60 and 0x004F4A80. */
void pharaoh_city_set_monument_building_id(
    int32_t *monument_building_ids, int32_t building_id, int32_t slot)
{
    monument_building_ids[slot] = building_id;
}

void pharaoh_city_clear_monument_building_id(
    int32_t *monument_building_ids, int32_t ignored_building_id, int32_t slot)
{
    (void)ignored_building_id;
    monument_building_ids[slot] = 0;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004F4AA0. */
int32_t pharaoh_city_find_monument_slot(
    const int32_t monument_building_ids[3], int32_t building_id)
{
    for (int32_t slot = 0; slot < 3; ++slot) {
        if (monument_building_ids[slot] == building_id) return slot;
    }
    return -1;
}

static bool all_parts_prepared(const PharaohMonumentStageContext *c, int32_t main)
{
    int32_t id;
    for (id = main; id < main + LIBRARY_PARTS; ++id)
        if (c->buildings[id].stage < LIBRARY_PREPARED) return false;
    return true;
}

void pharaoh_caesareum_walker_work_tick(PharaohMonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    (void)object;
    if (c->caesareum_parts[c->buildings[building].subtype].kind == PART_KIND_WORKED)
        c->caesareum_spot_tick(c->user_data, building, walker, done);
}

void pharaoh_library_walker_work_tick(PharaohMonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    PharaohWalkerQueryRecord *w = &c->walkers[walker];
    int32_t main = building - b->subtype;
    int32_t id;
    if (all_parts_prepared(c, main)) {
        c->library_spot_tick(c->user_data, building, walker, done); return;
    }
    if (w->type != WALKER_LABORER || b->stage >= LIBRARY_PREPARED) {
        w->action_state = done; return;
    }
    /* 0x0040F0D0 increments the signed WORD counter before its test. */
    if (++w->wait_ticks <= LIBRARY_WORK_TICKS) return;
    w->wait_ticks = 0; w->action_state = ACTION_LABORER_IDLE; b->stage++;
    c->update_image(c->user_data, object, building);
    main = building - b->subtype;
    if (!all_parts_prepared(c, main)) return;
    pharaoh_library_advance_stage(c, object, main);
    for (id = main; id < main + LIBRARY_PARTS; ++id) {
        int32_t x, y;
        c->get_work_tile(c->user_data, object, id, &x, &y);
        c->buildings[id].road_access_x = (int16_t)x;
        c->buildings[id].road_access_y = (int16_t)y;
        c->update_image(c->user_data, object, id);
    }
}

void pharaoh_lighthouse_walker_work_tick(PharaohMonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t done)
{
    (void)object;
    if (c->lighthouse_parts[c->buildings[building].subtype].kind == PART_KIND_TOWER)
        c->lighthouse_spot_tick(c->user_data, building, walker, done);
}

void pharaoh_library_set_completed(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t id;
    for (id = building; id < building + LIBRARY_PARTS; ++id) {
        PharaohMonumentStageBuilding *part = &c->buildings[id];
        part->stage = LIBRARY_COMPLETE; part->is_main_part = 1;
        part->completion_shown = 1; part->created_sequence = KEPT_FROM_EARLIER_MISSION;
        c->update_image(c->user_data, object, id);
    }
}

void pharaoh_lighthouse_complete_instant(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    PharaohMonumentStageBuilding *part = &c->buildings[building];
    part->stage = LIGHTHOUSE_COMPLETE; part->work_flags = WORK_COMPLETE;
    part->is_main_part = 3; part->completion_shown = 1;
    part->created_sequence = KEPT_FROM_EARLIER_MISSION;
    c->update_image(c->user_data, object, building);
}

void pharaoh_library_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = pharaoh_monument_stage_main_part(c, building);
    int32_t stage = c->buildings[main].stage;
    int32_t id;
    if (stage >= LIBRARY_COMPLETE) return;
    /* 0x0040ECF0 re-reads the subtype for the loop bound after each image. */
    for (id = main; id < pharaoh_monument_stage_main_part(c, building) +
            LIBRARY_PARTS; ++id) {
        c->buildings[id].stage = stage + 1;
        c->update_image(c->user_data, object, id);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00542DD0. */
void pharaoh_sun_temple_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    if (b->stage >= 13) return;
    ++b->stage;
    if (b->stage == 13) b->work_flags |= 1;
    c->update_image(c->user_data, object, building);
}

void pharaoh_abu_simbel_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = pharaoh_monument_stage_main_part(c, building);
    PharaohMonumentStageBuilding *b = &c->buildings[main];
    int32_t stage = b->city_slot, id, part = main;
    const uint8_t *entry;
    if (stage >= ABU_SIMBEL_COMPLETE) return;
    entry = c->abu_simbel_stage_table + stage * 4;
    if (entry[1] == 0) b->built_parts[entry[3] - 1] = entry[0] == 3;
    else {
        static const int8_t offsets[6] = { 0, 14, 11, 13, 15, 12 };
        if (entry[2] <= 5) part = main + offsets[entry[2]];
        c->buildings[part].stage = entry[3];
    }
    for (id = main; id < main + ABU_SIMBEL_PARTS; ++id) {
        c->buildings[id].city_slot = stage + 1;
        c->update_image(c->user_data, object, id);
    }
}

void pharaoh_caesareum_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = pharaoh_monument_stage_main_part(c, building), i;
    PharaohMonumentStageBuilding *b = &c->buildings[main];
    if (b->stage >= CAESAREUM_COMPLETE) return;
    if (++b->stage == CAESAREUM_COMPLETE) b->work_flags |= WORK_COMPLETE;
    for (i = 0; i < CAESAREUM_PARTS; ++i)
        c->update_image(c->user_data, object, main + i);
}

void pharaoh_lighthouse_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    if (b->stage >= LIGHTHOUSE_COMPLETE) return;
    if (++b->stage == LIGHTHOUSE_COMPLETE) b->work_flags |= WORK_COMPLETE;
    c->update_image(c->user_data, object, building);
}

static void tomb_advance_for_type(PharaohMonumentStageContext *c, int32_t building)
{
    switch (c->buildings[building].type) {
    case TYPE_SMALL_TOMB:
        pharaoh_small_royal_tomb_part_advance(c, c->small_tomb_object, building);
        break;
    case TYPE_MEDIUM_TOMB:
        pharaoh_medium_royal_tomb_part_advance(c, c->medium_tomb_object, building);
        break;
    case TYPE_LARGE_TOMB:
        pharaoh_large_royal_tomb_part_advance(c, c->large_tomb_object, building);
        break;
    case TYPE_GRAND_TOMB:
        pharaoh_grand_royal_tomb_part_advance(c, c->grand_tomb_object, building);
        break;
    default:
        break;
    }
}

/* Complete C translation of Pharaoh.exe 0x004223F0: the part's stage is
 * done once no row of its chamber table still has work for that stage. */
void pharaoh_royal_tomb_part_check_stage_done(
    PharaohMonumentStageContext *c, int32_t building)
{
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    int32_t stage = b->tomb_stage;
    int32_t table = pharaoh_royal_tomb_spot_table(b->tomb_chamber_kind), s;
    if (table >= 0) for (s = 0; s < SPOTS_PER_TABLE; ++s)
        if (c->tomb_work_entries[table * SPOTS_PER_TABLE + s].stage == stage &&
            b->tomb_remaining_work[stage - 1] > 0) return;
    tomb_advance_for_type(c, building);
}

/* Shared body of the 25 native table callbacks (0x004233F0 for table 0):
 * the walker keeps its own row while the stage holds, otherwise it takes a
 * free row of its type that still has work for the part's stage. */
void pharaoh_royal_tomb_work_table_tick(PharaohMonumentStageContext *c,
    int32_t table, int32_t building, int32_t walker, uint8_t next)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker];
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    PharaohMonumentWorkEntry *rows = &c->tomb_work_entries[table * SPOTS_PER_TABLE];
    PharaohMonumentWorkEntry *entry = NULL;
    int32_t s, stage = b->tomb_stage;
    w->is_ghost = 1;
    for (s = 0; s < SPOTS_PER_TABLE; ++s)
        if (rows[s].spot->walker_id == walker) { entry = &rows[s]; break; }
    if (entry != NULL) {
        if (entry->stage != stage) { w->action_state = next; return; }
    } else {
        for (s = 0; s < SPOTS_PER_TABLE; ++s)
            if (rows[s].spot->walker_id == 0 && rows[s].stage == stage &&
                rows[s].walker_type == (int32_t)w->type &&
                b->tomb_remaining_work[stage - 1] >= 1) {
                entry = &rows[s]; break;
            }
        if (entry == NULL) { w->action_state = next; return; }
    }
    if (entry->spot->walker_id == 0) {
        pharaoh_monument_spot_attach_figure(
            (PharaohMonumentSpotAssignment *)(void *)entry->spot,
            c->walkers, walker);
        pharaoh_monument_spot_start(entry->spot, 0, c->scripts,
            c->script_count, c->random);
    }
    if (--b->tomb_remaining_work[stage - 1] > 0) return;
    b->tomb_worker_id = 0;
    pharaoh_royal_tomb_part_check_stage_done(c, building);
    w->action_state = next;
}

/* Complete shared C owners for the 25 native royal-tomb work callbacks at
 * 0x004233F0..0x004251F0. Their non-linear descriptor-table order is native. */
#define DEFINE_TOMB_WORK_TICK(suffix, table) \
    void pharaoh_royal_tomb_work_table_##suffix##_tick( \
        PharaohMonumentStageContext *c, int32_t building, \
        int32_t walker, uint8_t next) \
    { pharaoh_royal_tomb_work_table_tick(c, table, building, walker, next); }
DEFINE_TOMB_WORK_TICK(00, 0)
DEFINE_TOMB_WORK_TICK(01, 1)
DEFINE_TOMB_WORK_TICK(02, 2)
DEFINE_TOMB_WORK_TICK(12, 12)
DEFINE_TOMB_WORK_TICK(13, 13)
DEFINE_TOMB_WORK_TICK(03, 3)
DEFINE_TOMB_WORK_TICK(04, 4)
DEFINE_TOMB_WORK_TICK(05, 5)
DEFINE_TOMB_WORK_TICK(06, 6)
DEFINE_TOMB_WORK_TICK(14, 14)
DEFINE_TOMB_WORK_TICK(15, 15)
DEFINE_TOMB_WORK_TICK(07, 7)
DEFINE_TOMB_WORK_TICK(08, 8)
DEFINE_TOMB_WORK_TICK(19, 19)
DEFINE_TOMB_WORK_TICK(16, 16)
DEFINE_TOMB_WORK_TICK(20, 20)
DEFINE_TOMB_WORK_TICK(21, 21)
DEFINE_TOMB_WORK_TICK(09, 9)
DEFINE_TOMB_WORK_TICK(10, 10)
DEFINE_TOMB_WORK_TICK(11, 11)
DEFINE_TOMB_WORK_TICK(17, 17)
DEFINE_TOMB_WORK_TICK(18, 18)
DEFINE_TOMB_WORK_TICK(22, 22)
DEFINE_TOMB_WORK_TICK(23, 23)
DEFINE_TOMB_WORK_TICK(24, 24)
#undef DEFINE_TOMB_WORK_TICK

/* Complete C translation of Pharaoh.exe 0x00547E20 (the royal tomb virtual
 * walker work tick; its receiver is unused). */
void pharaoh_royal_tomb_walker_work_tick(PharaohMonumentStageContext *c,
    void *object, int32_t building, int32_t walker, uint8_t next)
{
    int32_t table;
    (void)object;
    table = pharaoh_royal_tomb_spot_table(c->buildings[building].tomb_chamber_kind);
    if (table >= 0)
        pharaoh_royal_tomb_work_table_tick(c, table, building, walker, next);
}

/* Complete C translation of Pharaoh.exe 0x00547870. */
void pharaoh_royal_tomb_part_advance_stage(PharaohMonumentStageContext *c,
    void *object, int32_t building, int32_t part_count)
{
    PharaohMonumentStageBuilding *b = &c->buildings[building];
    int32_t main = building - b->subtype, i;
    void *tomb;
    PharaohTombProgressFunction progress;
    if (b->tomb_stage < TOMB_DONE) {
        b->tomb_stage++;
        if (b->tomb_stage == TOMB_OPENS_NEIGHBOURS) {
            for (i = 0; i < TOMB_NEIGHBOURS; ++i) {
                int32_t offset = b->tomb_neighbour_offsets[i];
                if (offset > -1) {
                    c->buildings[main + offset].tomb_stage++;
                    c->buildings[main + offset].tomb_can_take_workers = 1;
                }
            }
        }
        if (b->tomb_stage == TOMB_DONE) b->tomb_can_take_workers = 0;
        for (i = 0; i < part_count; ++i)
            c->update_image(c->user_data, object, main + i);
    }
    if (b->tomb_can_take_workers != 0 ||
        !c->victory_goals_reached(c->user_data)) return;
    main = building - b->subtype;
    switch (c->buildings[main].type) {
    case TYPE_SMALL_TOMB:
        tomb = c->small_tomb_object; progress = c->small_tomb_progress; break;
    case TYPE_MEDIUM_TOMB:
        tomb = c->medium_tomb_object; progress = c->medium_tomb_progress; break;
    case TYPE_LARGE_TOMB:
        tomb = c->large_tomb_object; progress = c->large_tomb_progress; break;
    case TYPE_GRAND_TOMB:
        tomb = c->grand_tomb_object; progress = c->grand_tomb_progress; break;
    default:
        return;
    }
    if (progress(c->user_data, tomb, main, 0) == PROGRESS_COMPLETE) {
        c->buildings[main].tomb_completed = 1;
        /* The native calls the tomb image update 0x005468D0 directly. */
        c->update_image(c->user_data, tomb, main);
    }
}

void pharaoh_royal_tomb_set_completed(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = pharaoh_monument_stage_main_part(c, building);
    int32_t end = main + c->object_part_count(c->user_data, object), id;
    c->buildings[main].tomb_stock = TOMB_STOCK_FULL;
    c->buildings[main].tomb_completed = 1;
    for (id = main; id < end; ++id) {
        PharaohMonumentStageBuilding *b = &c->buildings[id];
        if (b->tomb_chamber_kind != PHARAOH_TOMB_CHAMBER_GROUND) b->tomb_stage = TOMB_DONE;
        b->created_sequence = KEPT_FROM_EARLIER_MISSION;
        b->tomb_completion_shown = 1;
    }
    for (id = main; id < end; ++id) c->update_image(c->user_data, object, id);
}

void pharaoh_royal_tomb_update_part_images(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{
    int32_t main = pharaoh_monument_stage_main_part(c, building);
    int32_t end = main + c->object_chamber_count(c->user_data, object), id;
    for (id = main; id < end; ++id) c->update_image(c->user_data, object, id);
}

void pharaoh_small_royal_tomb_part_advance(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{ pharaoh_royal_tomb_part_advance_stage(c, object, building, SMALL_TOMB_PARTS); }
void pharaoh_medium_royal_tomb_part_advance(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{ pharaoh_royal_tomb_part_advance_stage(c, object, building, MEDIUM_TOMB_PARTS); }
void pharaoh_large_royal_tomb_part_advance(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{ pharaoh_royal_tomb_part_advance_stage(c, object, building, LARGE_TOMB_PARTS); }
void pharaoh_grand_royal_tomb_part_advance(PharaohMonumentStageContext *c,
    void *object, int32_t building)
{ pharaoh_royal_tomb_part_advance_stage(c, object, building, GRAND_TOMB_PARTS); }

_Static_assert(offsetof(PharaohMonumentWorkSpot, work_remaining) == 0x0c &&
    offsetof(PharaohMonumentWorkSpot, walker_id) == 0x12, "native work spot fields");

static const PharaohMonumentWorkSpot *spot_of(const uint8_t *row_pointer)
{
    return (const PharaohMonumentWorkSpot *)(const void *)row_pointer;
}

/* Complete C translation of Pharaoh.exe 0x004204D0. */
void pharaoh_sphinx_count_assigned(
    const PharaohSphinxAssignment assignments[22], int32_t worker_type,
    int32_t *count)
{
    int32_t index;
    *count = 0;
    for (index = 0; index < 22; ++index)
        if (spot_of(assignments[index].building)->walker_id != 0 &&
            assignments[index].worker_type == worker_type) ++*count;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00420550. */
uint8_t pharaoh_sphinx_has_free_spot_for_type(
    const PharaohSphinxAssignment assignments[22],
    int32_t current_monument_id, int32_t worker_type)
{
    int32_t index;
    for (index = 0; index < 22; ++index) {
        const PharaohSphinxAssignment *a = &assignments[index];
        if (spot_of(a->building)->walker_id == 0 &&
            a->monument_id == current_monument_id &&
            a->worker_type == worker_type &&
            spot_of(a->building)->work_remaining > 0) return 1;
    }
    return 0;
}

static uint8_t monument_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment *assignments, int32_t count,
    int32_t current_monument_id, int32_t worker_type)
{
    int32_t index;
    for (index = 0; index < count; ++index) {
        const PharaohMonumentWorkAssignment *a = &assignments[index];
        if (spot_of(a->building)->walker_id == 0 &&
            a->monument_id == current_monument_id &&
            a->worker_type == worker_type &&
            spot_of(a->building)->work_remaining > 0) return 1;
    }
    return 0;
}

/* Complete logical-byte translations of Pharaoh.exe 0x004205B0,
 * 0x00420990, 0x00420CC0, 0x00420FC0 and 0x004212A0. */
uint8_t pharaoh_sun_temple_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[13],
    int32_t current_monument_id, int32_t worker_type)
{
    return monument_has_free_spot_for_type(
        assignments, 13, current_monument_id, worker_type);
}

uint8_t pharaoh_library_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[27],
    int32_t current_monument_id, int32_t worker_type)
{
    return monument_has_free_spot_for_type(
        assignments, 27, current_monument_id, worker_type);
}

uint8_t pharaoh_abu_simbel_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[56],
    int32_t current_monument_id, int32_t worker_type)
{
    return monument_has_free_spot_for_type(
        assignments, 56, current_monument_id, worker_type);
}

uint8_t pharaoh_caesareum_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[27],
    int32_t current_monument_id, int32_t worker_type)
{
    return monument_has_free_spot_for_type(
        assignments, 27, current_monument_id, worker_type);
}

uint8_t pharaoh_lighthouse_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[15],
    int32_t current_monument_id, int32_t worker_type)
{
    return monument_has_free_spot_for_type(
        assignments, 15, current_monument_id, worker_type);
}

static int32_t monument_find_work_for_walker(
    const PharaohMonumentWorkAssignment *assignments, int32_t count,
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    const int32_t phase = buildings[building_id].monument_stage;
    for (int32_t index = 0; index < count; ++index) {
        const PharaohMonumentWorkAssignment *a = &assignments[index];
        const PharaohMonumentWorkSpot *spot = spot_of(a->building);
        if (spot->walker_id != 0 ||
            a->monument_id != phase) continue;
        /* Native reads the actor BYTE only after both descriptor gates. */
        const uint8_t worker_type =
            *(const volatile uint8_t *)&walkers[walker_id].type;
        if (a->worker_type != worker_type) continue;
        if (spot->work_remaining > 0) return building_id;
    }
    return 0;
}

/* Complete C translations of Pharaoh.exe 0x00420430, 0x00420910,
 * 0x00420C40, 0x00420F50 and 0x00421230. Native building/walker table
 * lookups are represented by the explicit current-monument and worker type. */
int32_t pharaoh_sun_temple_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[13],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    return monument_find_work_for_walker(
        assignments, 13, buildings, walkers, building_id, walker_id);
}

int32_t pharaoh_library_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[27],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    return monument_find_work_for_walker(
        assignments, 27, buildings, walkers, building_id, walker_id);
}

int32_t pharaoh_abu_simbel_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[56],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    return monument_find_work_for_walker(
        assignments, 56, buildings, walkers, building_id, walker_id);
}

int32_t pharaoh_caesareum_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[27],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    return monument_find_work_for_walker(
        assignments, 27, buildings, walkers, building_id, walker_id);
}

int32_t pharaoh_lighthouse_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[15],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id)
{
    return monument_find_work_for_walker(
        assignments, 15, buildings, walkers, building_id, walker_id);
}

static int32_t monument_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_type, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work)
{
    int32_t building_id;
    for (building_id = 1; building_id < PHARAOH_BUILDING_RECORD_COUNT;
         ++building_id) {
        const PharaohBuildingTypeRecord *building = &buildings[building_id];
        if (building->state == BuildingStateInUse && building->building_type == building_type &&
            check_work(object, building_id, walker_id, 1)) {
            return building_id;
        }
    }
    return 0;
}

/* Complete typed translations of Pharaoh.exe 0x0040F070, 0x004178E0 and
 * 0x004E6E10. The native x/y arguments are intentionally unused. */
int32_t pharaoh_library_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work)
{
    (void)x;
    (void)y;
    return monument_find_building_for_walker(
        object, buildings, BuildingAlexandriaLibrary, walker_id, check_work);
}

int32_t pharaoh_caesareum_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work)
{
    (void)x;
    (void)y;
    return monument_find_building_for_walker(
        object, buildings, BuildingCaesareum, walker_id, check_work);
}

int32_t pharaoh_lighthouse_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work)
{
    (void)x;
    (void)y;
    return monument_find_building_for_walker(
        object, buildings, BuildingLighthouse, walker_id, check_work);
}

/* Complete typed translation of Pharaoh.exe 0x004E5790. */
uint8_t pharaoh_monument_object_has_incomplete(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_type, int32_t building_count,
    PharaohMonumentExistingProgress progress)
{
    int32_t building_id;
    for (building_id = 1; building_id < building_count; ++building_id) {
        const PharaohBuildingTypeRecord *building = &buildings[building_id];
        if (building->state == BuildingStateInUse && building->building_type == building_type)
            return progress(object, building_id, 0) < 100;
    }
    return 0;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00547BA0: the native
   writes only AL and its caller 0x005468FD masks the result to a byte. */
uint8_t pharaoh_royal_tomb_is_idle(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, PharaohRoyalTombChamberCount chamber_count,
    PharaohRoyalTombHasWorker has_worker)
{
    const int32_t main_id = building_id - buildings[building_id].subtype;
    int32_t count;
    int32_t index;
    if (buildings[main_id].royal_tomb_stock > 0) return 0;
    count = chamber_count(object);
    for (index = 0; index < count; ++index) {
        if (has_worker(object, building_id + index) != 0) return 0;
    }
    return 1;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004F5770. */
uint8_t pharaoh_monument_resource_unavailable(
    const int32_t *available_amounts, const int32_t *blocked_resources,
    int32_t resource, int32_t required_amount)
{
    if (required_amount <= available_amounts[resource] &&
        (required_amount < 1 || blocked_resources[resource] == 0)) return 0;
    return 1;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x004EA930. */
uint8_t pharaoh_monument_resources_complete(
    const int32_t *stored_amounts, const int32_t *required_amounts)
{
    static const uint8_t resources[15] = {
        1, 8, 10, 13, 15, 17, 18, 19, 20, 23, 24, 25, 26, 28, 30
    };
    uint32_t index;
    for (index = 0; index < 15u; ++index) {
        const uint32_t resource = resources[index];
        if (stored_amounts[resource] < required_amounts[resource]) return 0;
    }
    return 1;
}

/* Complete C owner of the native jump thunk at Pharaoh.exe 0x00545FB0,
 * whose sole target is 0x004EA930. */
uint8_t pharaoh_monument_resources_complete_thunk(
    const int32_t *stored_amounts, const int32_t *required_amounts)
{
    return pharaoh_monument_resources_complete(
        stored_amounts, required_amounts);
}
