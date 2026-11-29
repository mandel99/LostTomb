/* Pyramid construction: site levelling, block placement and ramps. */
#include "pharaoh/monuments/pyramid_construction.h"

#include "pharaoh/monuments/pyramid_tile_query.h"
#include "pharaoh/monuments/pyramid_work_queries.h"
#include "pharaoh/monuments/stages.h"

enum {
    STATE_IN_USE = 1,
    PYRAMID = 0xb7,
    MASTABA_STYLE = 5,
    RECORDS = 4000,
    PREP_DONE = 0x0f,
    FAR = 99999,
    GRID = 0xe4,
    LEVELLED_TERRAIN = 0x10000008
};

static PharaohBuildingTypeRecord *bld(PharaohPyramidConstructionContext *c, int32_t id)
{
    return &c->summary->buildings[id];
}

static int32_t style(const PharaohPyramidConstructionContext *c)
{
    return *c->summary->style;
}

static int32_t part_count(const PharaohPyramidConstructionContext *c, uint8_t variant)
{
    return style(c) == MASTABA_STYLE ? c->summary->mastaba_part_counts[variant]
                                     : c->summary->part_counts[variant];
}

static int32_t worker_slot(PharaohPyramidConstructionContext *c, int32_t part)
{
    return pharaoh_pyramid_available_worker_slot(c->summary->buildings, part,
        (uint32_t)style(c), c->summary->descriptor_counts, c->summary->descriptors);
}

static void level_tile_image(PharaohPyramidConstructionContext *c, int32_t tile, int32_t base)
{
    c->terrain[tile] = LEVELLED_TERRAIN;
    c->tile_images[tile] = (uint32_t)(c->tile_random[tile] & 7u) + (uint32_t)base;
}

/* 0x004EE5D0 */
void pharaoh_pyramid_start_block_phase(PharaohPyramidConstructionContext *c, int32_t root)
{
    const int32_t current_style = style(c);
    const uint8_t variant = bld(c, root)->pyramid_size_variant;

    for (int32_t i = 0;; ++i) {
        const int32_t count = current_style == MASTABA_STYLE ?
            c->summary->mastaba_part_counts[variant] : c->summary->part_counts[variant];
        if (count <= i) {
            break;
        }
        bld(c, root + i)->pyramid_work_phase = 0;
    }
    pharaoh_pyramid_refresh_part_images(c->images, root);
}

/* 0x004EE630: start block placement once every part's site is levelled. */
void pharaoh_pyramid_check_site_prepared(PharaohPyramidConstructionContext *c, int32_t root)
{
    for (int32_t i = 0;; ++i) {
        const PharaohBuildingTypeRecord *b = bld(c, root + i);

        if (part_count(c, bld(c, root)->pyramid_size_variant) <= i) {
            pharaoh_pyramid_start_block_phase(c, root);
            return;
        }
        if (style(c) == MASTABA_STYLE) {
            if (b->pyramid_work_phase < 5 || b->pyramid_prep_mask < PREP_DONE) {
                return;
            }
        } else if (i < 4) {
            if (b->pyramid_work_phase < 11) {
                return;
            }
        } else if (b->pyramid_work_phase < 10 || b->pyramid_prep_mask < PREP_DONE) {
            return;
        }
    }
}

/* 0x004EF200: raise the part's ramp when the block level reaches a ramp entry. */
void pharaoh_pyramid_build_ramp(PharaohPyramidConstructionContext *c, int32_t part)
{
    PharaohBuildingTypeRecord *b = bld(c, part);
    const uint8_t variant = b->pyramid_size_variant;
    int32_t height = 0, link = 0, first = 0, n;

    if (style(c) == MASTABA_STYLE || worker_slot(c, part) == 0) {
        return;
    }
    n = c->ramp_counts[variant];
    for (int32_t k = 0; k < n; ++k) {
        const PharaohPyramidRampEntry *e = &c->ramps[variant][k];
        const int32_t level = b->pyramid_work_column + b->pyramid_work_row * 6;

        if (b->subtype != e->part) {
            continue;
        }
        if (e->first_height < 1 || level < e->first_height || b->pyramid_ramp1_height != 0) {
            if (e->second_height > 0 && e->second_height <= level && b->pyramid_ramp2_height == 0) {
                link = e->second_link;
                b->pyramid_ramp2_height = (uint8_t)e->second_height;
                first = 0;
                height = e->second_height;
            }
        } else {
            link = e->first_link;
            b->pyramid_ramp1_height = (uint8_t)e->first_height;
            first = 1;
            height = e->first_height;
        }
        if (height != 0) {
            const int32_t rotation = *c->view_orientation / 2;
            pharaoh_pyramid_update_piece_image(c->images, part, rotation, variant);
            if (style(c) != 3 || link == 0) {
                return;
            }
            link += part - b->subtype;
            if (first) {
                bld(c, link)->pyramid_ramp1_height = (uint8_t)height;
            } else {
                bld(c, link)->pyramid_ramp2_height = (uint8_t)height;
            }
            pharaoh_pyramid_update_piece_image(c->images, link, rotation, variant);
            return;
        }
    }
}

/* 0x004F31F0: one block placed (phase 0) or removed (phase 1) on a part. */
void pharaoh_pyramid_add_block(PharaohPyramidConstructionContext *c, int32_t part)
{
    PharaohBuildingTypeRecord *b = bld(c, part);
    const int32_t root_id = part - b->subtype;
    PharaohBuildingTypeRecord *root = bld(c, root_id);
    const uint8_t variant = root->pyramid_size_variant;
    const int32_t current_style = style(c);

    --root->monument_remaining_blocks;
    if (b->pyramid_work_phase == 0) {
        const uint8_t column = ++b->pyramid_work_column;
        int32_t limit;

        if (current_style == 1) {
            limit = c->step_flags[variant * 6u + b->pyramid_work_row] != 0 ? 3 : 6;
        } else if (current_style == MASTABA_STYLE && root_id == part) {
            limit = 1;
        } else {
            limit = 6;
        }
        if (limit <= column) {
            if (b->pyramid_work_row < b->pyramid_target_layers) {
                if (limit < column) {
                    ++b->pyramid_work_row;
                    b->pyramid_work_column = 1;
                }
            } else {
                b->pyramid_work_phase = 1;
                b->pyramid_work_column = (uint8_t)(limit < 1 ? 1 : limit);
            }
        }
    } else {
        --b->pyramid_work_column;
        if (b->pyramid_work_column < b->pyramid_ramp1_height) {
            b->pyramid_ramp1_height = 0;
        }
        if (b->pyramid_work_column < b->pyramid_ramp2_height) {
            b->pyramid_ramp2_height = 0;
        }
    }
    if (root->monument_remaining_blocks == 0) {
        pharaoh_pyramid_update_auxiliary_reservation(c->demolition, root_id, 0);
    }
    if (style(c) == 3 && root->monument_remaining_blocks == 0) {
        const int32_t count = c->summary->part_counts[variant]; /* regular table, as natively */
        for (int32_t i = 0; i < count; ++i) {
            PharaohBuildingTypeRecord *p = bld(c, root_id + i);
            if (p->pyramid_ramp1_height != 0 || p->pyramid_ramp2_height != 0) {
                p->pyramid_ramp1_height = 0;
                p->pyramid_ramp2_height = 0;
            }
        }
    }
}

static int32_t square(int32_t v)
{
    return v * v;
}

/* 0x004F3370: choose the next corner tile to level (lowest stage, then distance). */
uint8_t pharaoh_pyramid_find_level_tile(PharaohPyramidConstructionContext *c, int32_t root,
    int32_t *x, int32_t *y, uint8_t check_workers)
{
    const PharaohBuildingTypeRecord *r = bld(c, root);
    const uint8_t variant = r->pyramid_size_variant;
    const PharaohBuildingTypeRecord *far = bld(c, c->far_part_offsets[variant] + root);
    const int32_t stage_limit = style(c) != MASTABA_STYLE ? 10 : 5;
    int32_t best_part = 0, best_stage = 0, best_distance = FAR;
    int busy = 0;

    for (int32_t part = root;; ++part) {
        const PharaohBuildingTypeRecord *b = bld(c, part);
        int32_t stage, mask;

        if (part_count(c, variant) + root <= part) {
            if (best_part != 0) {
                return 1;
            }
            if (!busy && style(c) != MASTABA_STYLE && r->pyramid_work_phase == 10 &&
                    r->pyramid_prep_mask == PREP_DONE) {
                if (check_workers != 0) {
                    for (int32_t k = 0; k < 4; ++k) {
                        if (bld(c, root + k)->pyramid_worker_id_64 > 0 &&
                                pharaoh_pyramid_worker_claim_active(c->summary, root + k) != 0) {
                            return 0;
                        }
                    }
                }
                *x = r->x + 1;
                *y = r->y + 1;
                return 1;
            }
            return 0;
        }
        if (check_workers != 0 && b->pyramid_worker_id_64 >= 1 &&
                pharaoh_pyramid_worker_claim_active(c->summary, part) != 0) {
            busy = 1;
            continue;
        }
        stage = b->pyramid_work_phase;
        if (stage == 3) {
            stage = 4;
        }
        mask = b->pyramid_prep_mask;
        if (mask == PREP_DONE) {
            mask = 0;
            stage = pharaoh_pyramid_level_stage_next(stage);
        }
        if (stage > stage_limit) {
            continue;
        }
        {
            int32_t local_best = FAR, local_x = 0, local_y = 0;
            for (int32_t k = 0; k < 4; ++k) {
                int32_t tx, ty, mode, distance;
                if ((mask & (1 << k)) != 0) {
                    continue;
                }
                tx = b->x + c->corner_dx[k];
                ty = b->y + c->corner_dy[k];
                mode = c->stage_distance_mode[stage];
                if (mode == 0) {
                    distance = square(ty - r->y) + square(tx - r->x);
                } else if (mode == 1) {
                    distance = square(ty - far->y) + square(tx - far->x);
                } else if (mode == 2) {
                    distance = (1000 - square(ty - far->y)) - square(tx - far->x);
                } else {
                    distance = FAR;
                }
                if (distance < local_best) {
                    local_best = distance;
                    local_x = tx;
                    local_y = ty;
                }
            }
            if (best_part == 0 || (stage == best_stage ? local_best < best_distance : stage < best_stage)) {
                best_distance = local_best;
                *x = local_x;
                *y = local_y;
                best_part = part;
                best_stage = stage;
            }
        }
    }
}

/* 0x004F3690: level one corner tile; returns the part id or 0. */
int32_t pharaoh_pyramid_level_tile(PharaohPyramidConstructionContext *c, int32_t x, int32_t y)
{
    const int32_t tile = *c->grid_start + y * GRID + x;
    const int32_t part = c->summary->tile_building_ids[tile];
    PharaohBuildingTypeRecord *b = bld(c, part);
    uint8_t bit = 0;

    for (int32_t k = 0; k < 4; ++k) {
        if (b->grid_offset + c->corner_offsets[k] == tile) {
            bit = (uint8_t)(1u << k);
            break;
        }
    }
    if (b->pyramid_prep_mask == PREP_DONE) {
        const uint8_t phase = b->pyramid_work_phase;
        if (phase < 10) {
            const uint8_t next = (uint8_t)pharaoh_pyramid_level_stage_next(phase);
            b->pyramid_work_phase = next;
            if (next == 5) {
                bit = PREP_DONE;
            }
            b->pyramid_prep_mask = bit;
        } else {
            if (b->subtype != 0) {
                return 0;
            }
            if (phase + 1 < 12) {
                for (int32_t k = 0; k < 4; ++k) {
                    bld(c, part + k)->pyramid_work_phase = (uint8_t)(phase + 1);
                    bld(c, part + k)->pyramid_prep_mask = PREP_DONE;
                }
                pharaoh_pyramid_refresh_part_images(c->images, part);
                pharaoh_pyramid_check_site_prepared(c, part);
                return part;
            }
        }
    } else {
        const int32_t base = *c->ground_image_base;
        if (b->pyramid_work_phase == 5) {
            bit = PREP_DONE;
        }
        b->pyramid_prep_mask |= bit;
        if (b->pyramid_work_phase == 3) {
            b->pyramid_work_phase = 4;
            for (int32_t k = 0; k < 4; ++k) {
                level_tile_image(c, b->grid_offset + c->corner_offsets[k], base);
            }
        }
    }
    if (b->pyramid_work_phase < 5) {
        level_tile_image(c, tile, *c->ground_image_base);
    }
    pharaoh_pyramid_check_site_prepared(c, part - b->subtype);
    pharaoh_pyramid_refresh_part_images(c->images, part - b->subtype);
    return part;
}

/* 0x004F3850 */
uint8_t pharaoh_pyramid_level_one_tile(PharaohPyramidConstructionContext *c, int32_t root)
{
    int32_t x, y;

    if (pharaoh_pyramid_find_level_tile(c, root, &x, &y, 0) != 0) {
        (void)pharaoh_pyramid_level_tile(c, x, y);
        return 1;
    }
    return 0;
}

static void place_complex_temple(PharaohPyramidConstructionContext *c, const PharaohBuildingTypeRecord *b)
{
    const uint8_t variant = b->pyramid_size_variant;
    int32_t relative, x, y, building;
    const uint32_t player = *c->current_player;

    if (!pharaoh_pyramid_has_complex_temple(style(c), c->complex_temple_by_variant, variant)) {
        return;
    }
    relative = (c->variant_entry_offsets[variant] + b->grid_offset) - *c->grid_start;
    pharaoh_pyramid_map_segment_update(c->surface, relative % GRID, relative / GRID, 3, 0);
    if (*c->segment_blocked == 0) {
        return;
    }
    x = (*c->segment_blocked - *c->grid_start) % GRID;
    y = (*c->segment_blocked - *c->grid_start) / GRID;
    building = pharaoh_building_allocate(c->allocation, player, (uint32_t)*c->segment_kind, x, y, 0, 0);
    pharaoh_building_construction_add_to_map(c->construction, *c->current_player, *c->segment_kind,
        building, x, y, 2, 1, 0);
    pharaoh_map_refresh_channel_region(c->surface, 0, 0, *c->map_width - 1, *c->map_height - 1, 0);
    pharaoh_map_routing_initialize_citizen(c->routing);
    pharaoh_map_routing_initialize_noncitizen(c->routing);
}

/* 0x004F3890: advance every pyramid by one levelling or block step. */
void pharaoh_pyramid_construction_tick(PharaohPyramidConstructionContext *c)
{
    const int32_t rotation = *c->view_orientation / 2;

    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohBuildingTypeRecord *b = bld(c, id);

        if (b->state != STATE_IN_USE || b->building_type != PYRAMID) {
            continue;
        }
        if (b->pyramid_work_phase <= 1) {
            PharaohPyramidFrontierSortState *sort = c->frontier_sort;

            pharaoh_pyramid_collect_work_pieces(c->summary->buildings, id, (uint32_t)style(c),
                c->summary->part_counts, c->summary->mastaba_part_counts,
                c->summary->frontier_parts, c->summary->frontier_count);
            /* The sort state snapshots the live globals it reads natively. */
            sort->frontier_parts = c->summary->frontier_parts;
            sort->frontier_count = *c->summary->frontier_count;
            sort->pyramid_style = style(c);
            pharaoh_pyramid_sort_work_list(sort);
            if (*c->summary->frontier_count < 1) {
                place_complex_temple(c, b);
            } else {
                const int32_t part = c->summary->frontier_parts[0];
                pharaoh_pyramid_add_block(c, part);
                if (worker_slot(c, part) != 0) {
                    pharaoh_pyramid_build_ramp(c, part);
                }
                pharaoh_pyramid_update_piece_image(c->images, part, rotation,
                    bld(c, part - bld(c, part)->subtype)->pyramid_size_variant);
            }
        } else {
            if (pharaoh_pyramid_level_one_tile(c, id) == 0) {
                pharaoh_pyramid_start_block_phase(c, id);
            }
            pharaoh_map_routing_initialize_citizen(c->routing);
        }
        id += part_count(c, b->pyramid_size_variant) - 1;
    }
}
