/* Laborer monument job finders (pyramid ramps, obelisks). */
#include "pharaoh/monuments/laborer_job_finders.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/walker/walker_action_ids.h"

#include "pharaoh/monuments/pyramid_work_queries.h"

enum {
    STATE_IN_USE = 1,
    PYRAMID = 0xb7,
    OBELISK_SINGLE = 0xcf,
    MASTABA_STYLE = 5,
    RECORDS = 4000
};

/* 0x004F01E0: claim the first free ramp part of any pyramid. */
int32_t pharaoh_laborer_find_pyramid_ramp_job(PharaohLaborerJobContext *c, int32_t walker_id)
{
    PharaohBuildingTypeRecord *buildings = c->summary->buildings;
    const int32_t style = *c->summary->style;

    if (style == MASTABA_STYLE) {
        return 0;
    }
    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohBuildingTypeRecord *root = &buildings[id];
        int32_t count;

        if (root->state != STATE_IN_USE || root->building_type != PYRAMID) {
            continue;
        }
        {
            const uint8_t variant = root->pyramid_size_variant;
            for (int32_t k = 0; k < c->ramp_counts[variant]; ++k) {
                const int32_t part = c->ramps[root->pyramid_size_variant][k].part + id;
                if (pharaoh_pyramid_available_worker_slot(buildings, part, (uint32_t)*c->summary->style,
                        c->summary->descriptor_counts, c->summary->descriptors) == 0) {
                    continue;
                }
                if (buildings[part].pyramid_worker_id_64 == 0 ||
                        pharaoh_pyramid_worker_claim_active(c->summary, part) == 0) {
                    buildings[part].pyramid_worker_id_64 = (int16_t)walker_id;
                    return pharaoh_laborer_pyramid_set_layout_target(c->walkers, buildings, walker_id,
                        part, *c->summary->style, c->mastaba_first_part_by_size,
                        c->pyramid_first_part_by_size);
                }
                break;
            }
        }
        count = *c->summary->style == MASTABA_STYLE ?
            c->summary->mastaba_part_counts[root->pyramid_size_variant] :
            c->summary->part_counts[root->pyramid_size_variant];
        id += count - 1;
    }
    return 0;
}

/* 0x004E5C00: send the laborer to a free obelisk work spot of the current stage. */
int32_t pharaoh_laborer_find_obelisk_job(PharaohLaborerJobContext *c, int32_t walker_id)
{
    const PharaohBuildingTypeRecord *buildings = c->summary->buildings;
    const int32_t id = pharaoh_obelisk_first_unfinished(buildings, c->players, c->current_player);
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];

    if (id == 0) {
        return 0;
    }
    for (int32_t k = 0; k < (buildings[id].building_type != OBELISK_SINGLE ? 18 : 10); ++k) {
        const PharaohAbuSimbelWorkEntry *e = buildings[id].building_type != OBELISK_SINGLE ?
            &c->obelisk_pair_entries[k] : &c->obelisk_single_entries[k];

        if (e->spot->walker_id == 0 &&
                e->stage == pharaoh_building_obelisk_part_number(buildings, id) &&
                (uint32_t)e->walker_type == w->type &&
                e->spot->work_remaining > 0) {
            w->destination_x = buildings[id].road_access_x;
            w->destination_y = buildings[id].road_access_y;
            w->destination_grid_offset = buildings[id].grid_offset;
            w->roam_length = 0;
            return id;
        }
    }
    return 0;
}

/* 0x004A9730 */
/* The native returns AL only; its caller 0x004AABD5 tests AL. */
uint8_t pharaoh_laborer_partner_is_working(PharaohLaborerJobContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *const laborer = &c->walkers[walker_id];
    const int32_t mason_id = laborer->leading_walker_id;
    PharaohBuildingTypeRecord *const buildings = c->summary->buildings;
    uint8_t active;
    if (mason_id == 0) {
        laborer->action_state = LaborerActionIdle;
        return 0;
    }
    const int32_t part_id = c->summary->tile_building_ids[
        c->walkers[mason_id].destination_grid_offset];
    PharaohBuildingTypeRecord *const part = &buildings[part_id];
    switch (part->building_type) {
    case BuildingPyramid:
        active = pharaoh_pyramid_worker_claim_active(c->summary, part_id);
        break;
    case BuildingSunTemple:
        active = pharaoh_sun_temple_monument_worker_active(
            buildings, c->walkers, part_id);
        break;
    case BuildingAlexandriaLibrary:
        active = pharaoh_library_monument_worker_active(
            buildings, c->walkers, part_id);
        break;
    case BuildingCaesareum:
        active = pharaoh_caesareum_monument_worker_active(
            buildings, c->walkers, part_id);
        break;
    case BuildingLighthouse:
        active = pharaoh_lighthouse_monument_worker_active(
            buildings, c->walkers, part_id);
        break;
    case BuildingMausoleum:
        if (pharaoh_mausoleum_monument_worker_active(
                buildings, c->walkers, part_id) != 0) return 1;
        laborer->action_state = LaborerActionIdle;
        return 0;
    default:
        laborer->action_state = LaborerActionIdle;
        return 0;
    }
    if (active != 0) return 1;
    const int32_t new_mason = pharaoh_pyramid_find_waiting_mason(
        c->pyramid_selection, part_id, 1);
    if (new_mason != 0) {
        laborer->leading_walker_id = (int16_t)new_mason;
        c->walkers[new_mason].leading_walker_id = (int16_t)walker_id;
        return 1;
    }
    if (part->monument_remaining_blocks == 0) laborer->action_state = LaborerActionIdle;
    return 0;
}
