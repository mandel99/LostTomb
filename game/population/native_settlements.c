/* Native settlements from map images (Pharaoh.exe 0x0046D480). */
#include "pharaoh/population/native_settlements.h"
#include "pharaoh/ui/menu_mode_ids.h"
#include "pharaoh/map/terrain_flags.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    HUT = 0x58, MEETING = 0x59, CROPS = 0x5d, MAX_MEETINGS = 499, GRID_WIDTH = 228
};

static PharaohBuildingTypeRecord *building(PharaohNativeSettlementContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static void convert_tile(PharaohNativeSettlementContext *c, int32_t offset, int32_t x, int32_t y)
{
    int32_t variant = c->tile_variant[offset] & 1, type, id;
    int32_t *image = &c->images[offset];
    PharaohBuildingTypeRecord *b;
    if (*c->map_editor_mode == EditorModeMapEditor)
        variant = 0;
    if (*image == *c->hut_image) {
        type = HUT;
        *image = *c->native_group;
    } else if (*image == *c->hut_image + 1) {
        type = HUT;
        *image = *c->native_group + 1;
    } else if (*image == *c->meeting_image) {
        type = MEETING;
        *image = *c->native_group + 2;
    } else if (*image == *c->crops_image) {
        type = CROPS;
        *image = *c->crops_group + variant;
    } else {
        c->clear_tiles(c->user, 0, x, y);
        return;
    }
    id = c->allocate(c->user, 1, type, x, y, 0, 0);
    c->building_ids[offset] = (int16_t)id;
    b = building(c, id);
    b->state = 1;
    if (type == CROPS) {
        b->native_crops_variant = (int16_t)variant;
    } else if (type == MEETING) {
        PharaohScenarioPlayerRuntime *p;
        c->building_ids[offset + 1] = (int16_t)id;
        c->building_ids[offset + GRID_WIDTH] = (int16_t)id;
        c->building_ids[offset + GRID_WIDTH + 1] = (int16_t)id;
        b->house_sentiment = 100;
        if (*c->map_editor_mode == 0)
            c->land_mark(c->user, b->x, b->y, 2, 6);
        else
            c->land_unmark(c->user, b->x, b->y, 2, 8);
        p = (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
        if (p->meeting_point_x == 0) {
            p->meeting_point_x = b->x;
            p->meeting_point_y = b->y;
        }
    } else {
        const int32_t editor = *c->map_editor_mode;
        b->house_sentiment = 100;
        b->walker_spawn_delay = (uint8_t)variant;
        if (editor == 0)
            c->land_mark(c->user, b->x, b->y, 1, 3);
        else
            c->land_unmark(c->user, b->x, b->y, 1, 5);
    }
}

static int32_t difference(int32_t a, int32_t b)
{
    return a > b ? a - b : b > a ? b - a : 0;
}

void pharaoh_native_settlements_build(PharaohNativeSettlementContext *c)
{
    int32_t y, offset = *c->grid_start, highest, id, count = 0;
    for (y = 0; y < *c->map_height; ++y) {
        int32_t x;
        for (x = 0; x < *c->map_width; ++x, ++offset)
            if ((c->terrain[offset] & TerrainFlagBuilding) && c->building_ids[offset] == 0)
                convert_tile(c, offset, x, y);
        offset += *c->grid_row_skip;
    }
    highest = *c->highest_building;
    *c->meeting_count = 0;
    if (highest <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        const PharaohBuildingTypeRecord *b = building(c, id);
        if (b->state == BuildingStateInUse && b->building_type == MEETING) {
            c->meeting_ids[count++] = (int16_t)id;
            *c->meeting_count = count;
            if (count > MAX_MEETINGS) {
                *c->meeting_count = MAX_MEETINGS;
                count = MAX_MEETINGS;
            }
        }
    }
    if (count <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        PharaohBuildingTypeRecord *b = building(c, id);
        int32_t best = 1000, nearest = 0, i;
        if (b->state != BuildingStateInUse || b->building_type != HUT)
            continue;
        *c->meeting_scan_count = 0;
        for (i = 0; i < count; ++i) {
            const int32_t meeting = c->meeting_ids[i];
            const PharaohBuildingTypeRecord *m = building(c, meeting);
            int32_t d;
            *c->meeting_scan_count = count;
            *c->distance_x = difference(b->x, m->x);
            *c->distance_y = difference(b->y, m->y);
            d = *c->distance_y <= *c->distance_x ? *c->distance_x : *c->distance_y;
            if (d < best) {
                nearest = meeting;
                best = d;
            }
        }
        b->subtype = (int16_t)nearest;
    }
}
