/* Water lift propagation and well service refresh. */
#include "pharaoh/map/water_lift_propagation.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"

#include <stddef.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/building/building_state_ids.h"

static PharaohBuildingTypeRecord *bld(const PharaohWaterLiftContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

void pharaoh_water_lift_propagation_rebuild(const PharaohWaterLiftContext *c,
    const PharaohWaterLiftOperations *o)
{
    int32_t limit;
    uint8_t changed;

    pharaoh_memory_and_u32(c->terrain, 0xcb10, 0xfeffdfffu);
    o->reset_water_tiles(o->user_data);
    pharaoh_memory_fill_bytes((uint32_t *)(void *)c->work_list, 8000u, 0);
    *c->work_cursor = 0;
    *c->work_count = 0;
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = bld(c, id);
        uint8_t before;
        if (b->state != BuildingStateInUse || b->building_type != BuildingWaterLift) {
            continue;
        }
        c->work_list[(*c->work_count)++] = (int16_t)id;
        before = b->water_access_state;
        b->water_access_state = *c->lifts_disabled == 0 && o->lift_has_source(o->user_data, id) != 0 ? 2 : 0;
        if (b->water_access_state != before) {
            o->lift_state_changed(o->user_data, id);
        }
    }
    o->refresh_floods(o->user_data);
    limit = *c->work_count;
    do {
        changed = 0;
        *c->work_cursor = 0;
        if (limit < 1) {
            break;
        }
        do {
            const int32_t id = c->work_list[(*c->work_cursor)++];
            PharaohBuildingTypeRecord *b = bld(c, id);
            if (b->water_access_state == 2 && b->num_workers > 0) {
                b->water_access_state = 1;
                changed = 1;
                (void)o->water_orientation(o->user_data, b->x, b->y, 0, 1);
                *c->lift_orientation = b->industry_orientation;
                o->irrigate_from(o->user_data,
                    b->grid_offset + c->front_offsets[*c->lift_orientation ^ 2]);
                o->irrigate_from(o->user_data,
                    b->grid_offset + c->back_offsets[*c->lift_orientation ^ 2]);
                limit = *c->work_count;
            }
        } while (*c->work_cursor < limit);
    } while (changed);
    *c->work_cursor = 0;
    for (int32_t index = 0; index < limit; index = *c->work_cursor) {
        PharaohBuildingTypeRecord *b;
        *c->work_cursor = index + 1;
        b = bld(c, c->work_list[index]);
        if (b->num_workers > 0 && b->water_access_state != 0) {
            o->mark_terrain(o->user_data, b->x, b->y, 2, 2, 0x1000000u);
            limit = *c->work_count;
        }
    }
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = bld(c, id);
        const int16_t type = b->building_type;
        int32_t image;
        if (b->state != BuildingStateInUse || (type != BuildingWell && type != BuildingWaterSupply)) {
            continue;
        }
        image = type == BuildingWell ? *c->well_image : *c->fountain_image;
        if (c->desirability[b->grid_offset] >= 30) {
            image += 2;
        }
        if (type == BuildingWell) {
            o->set_building_image(o->user_data, (uint16_t)id, b->x, b->y, 1, 1, image, 8);
            o->mark_terrain(o->user_data, b->x, b->y, 1, 2, TerrainFlagWellAccess);
        } else {
            o->set_building_image(o->user_data, (uint16_t)id, b->x, b->y, 2, 2, image, 8);
        }
        b->water_access_state = 1;
    }
}
