/* God effect dispatcher 0x004C47A0, festivals and the pyramid hurry blessing. */
#include "pharaoh/religion/god_effects.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/core/integer_clamp.h"
#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/ui/message_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    STATE_IN_USE = 1,
    WALKER_CELEBRANT = 0x5b,
    WALKER_SLOTS = 2000,
    PYRAMID = 0xb7,
    NO_LIMIT = 999999,
    CELEBRANT_GROUPS = 4,
    GODS = 5
};

static PharaohBuildingTypeRecord *records(PharaohGodEffectContext *c)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings;
}

static PharaohGodEffectCity *city(PharaohGodEffectContext *c)
{
    return &c->cities[*c->current_player];
}

static void post(PharaohGodEffectContext *c, int32_t message)
{
    pharaoh_city_message_post(c->messages, message, 0, 0, NULL, 0);
}

/* CRT rand() parity and remainders use signed C semantics, as natively. */
static int32_t crt_rand(PharaohGodEffectContext *c)
{
    return (int32_t)pharaoh_crt_random_next(c->crt_random);
}

static int coin(PharaohGodEffectContext *c)
{
    return crt_rand(c) % 2 == 0;
}

static void ReligionManagerUpdateDeityMood(PharaohGodEffectCity *p, int32_t god, int32_t delta)
{
    p->god_mood[god] = (int8_t)(uint8_t)((uint8_t)p->god_mood[god] + (uint8_t)delta);
}

static int32_t part_count(const PharaohGodEffectContext *c, uint8_t variant)
{
    return c->pyramid_style == 5 ? c->style_five_part_counts[variant]
                                 : c->regular_part_counts[variant];
}

/* Celebrant counter slots: DWORD index from 0x00D0569C. */
static void sequence_next(PharaohGodEffectContext *c, PharaohGodEffectWalker *w,
    int32_t slot, int32_t group, int32_t limit)
{
    int32_t *counter = &c->celebrant_counters[slot];

    w->sequence = (int16_t)*counter;
    ++*counter;
    w->graphic_group = group;
    if (*counter > limit) {
        *counter = 0;
    }
}

/* 0x00461B20: spawn one festival celebrant from a building with road access. */
void UniqueBuildingSpawnCelebrant(PharaohGodEffectContext *c, int32_t building_id)
{
    PharaohGodEffectBuilding *b = &c->buildings[building_id];
    PharaohGodEffectWalker *w;
    int32_t walker_id;
    uint8_t variant;

    if (pharaoh_map_has_road_access(c->road_access, b->x, b->y, b->size) == 0) {
        return;
    }
    walker_id = pharaoh_walker_create(c->walker_create, b->owner, WALKER_CELEBRANT,
        c->road_access->result_x, c->road_access->result_y, 0);
    b->celebrant_walker_id = (int16_t)walker_id;
    w = &c->walkers[walker_id];
    w->action_state = FestivalPriestActionCreated;
    w->home_building = (int16_t)building_id;
    w->wait_ticks = 0;
    switch (b->type) {
    case 0x1e: case 0x22:
        variant = 0x10;
        break;
    case 0x1f: case 0x20: case 0x24: case 0xe2:
        variant = 0x0f;
        break;
    case 0x21: case 0x23:
        variant = 0x11;
        break;
    case 0x33: case 0x35:
        variant = 0x1d;
        break;
    case 0x3c: case 0x3d: case 0x3e: case 0x3f: case 0x40: case 0x41:
    case 0x42: case 0x43: case 0x44: case 0x45: case 0x97: case 0x9c:
        variant = 0x1b;
        break;
    default:
        variant = 0x28;
        break;
    }
    w->variant = variant;
    /* Native cases 5 and 0x1E are unreachable from the variants above. */
    switch (variant) {
    case 0x0f: sequence_next(c, w, 8, 0x107, 0x1f); break;
    case 0x10: sequence_next(c, w, 7, 0x108, 0x1f); break;
    case 0x11: sequence_next(c, w, 6, 0x109, 0x0f); break;
    case 0x1b:
        switch (pharaoh_building_group_index(records(c), w->home_building)) {
        case 0: sequence_next(c, w, 5, 0x10a, 0x0f); break;
        case 1: sequence_next(c, w, 4, 0x10b, 0x0f); break;
        case 2: sequence_next(c, w, 3, 0x10c, 0x0f); break;
        case 3: sequence_next(c, w, 2, 0x10d, 0x0f); break;
        case 4: sequence_next(c, w, 1, 0x10e, 0x0f); break;
        default: break;
        }
        break;
    case 0x1d: sequence_next(c, w, 0, 0x10f, 0x1f); break;
    default: sequence_next(c, w, 14, 0x101, 0x1f); break; /* 0x28 */
    }
}

/* 0x00461950: distribute `total` celebrants over four building groups. */
void UniqueBuildingSpawnCelebrants(PharaohGodEffectContext *c, int32_t total)
{
    int32_t quota[CELEBRANT_GROUPS] = {0};
    int32_t pending[CELEBRANT_GROUPS];

    for (int32_t g = 0; g < CELEBRANT_GROUPS; ++g) {
        const int32_t share = (c->celebrant_percent[g] * total) / 100;
        quota[g] = g == 0 ? share : quota[g] + share;
        pending[g] = 0;
        for (const int32_t *t = c->celebrant_types[g]; *t != 0; ++t) {
            pending[g] += c->active_building_counts[*t];
        }
        if (g != 3) {
            quota[g + 1] = 0;
        }
        if (quota[g] < pending[g]) {
            pending[g] = quota[g];
        } else if (pending[g] < quota[g] && g != 3) {
            quota[g + 1] = quota[g] - pending[g]; /* overflow to the next group */
        }
    }
    for (int32_t id = 0; id <= *c->highest_building_id; ++id) {
        const PharaohGodEffectBuilding *b = &c->buildings[id];
        const PharaohGodEffectBuilding *main;
        int done = 1;

        if (b->state != STATE_IN_USE) {
            continue;
        }
        main = &c->buildings[pharaoh_building_follow_link(records(c), id)];
        if (main->num_workers == 0 && main->house_size == 0) {
            continue;
        }
        if (main->house_size != 0 && main->house_population == 0) {
            continue;
        }
        for (int32_t g = 0; g < CELEBRANT_GROUPS; ++g) {
            if (pending[g] == 0) {
                continue;
            }
            done = 0;
            for (const int32_t *t = c->celebrant_types[g]; *t != 0; ++t) {
                if (b->type == *t) {
                    --pending[g];
                    UniqueBuildingSpawnCelebrant(c, id);
                }
                if (pending[g] == 0) {
                    break;
                }
            }
        }
        if (done) {
            return;
        }
    }
}

/* 0x004F3AA0: hurry pyramid construction; records the smallest remaining work. */
void MonumentHurryWork(PharaohGodEffectContext *c, int32_t months)
{
    int32_t best = NO_LIMIT;

    for (int32_t id = 1; id < *c->highest_building_id; ++id) {
        const PharaohGodEffectBuilding *b = &c->buildings[id];
        int32_t remaining = NO_LIMIT;

        if (b->state != STATE_IN_USE || b->type != PYRAMID) {
            continue;
        }
        for (int32_t walker_id = 1; walker_id < WALKER_SLOTS; ++walker_id) {
            PharaohGodEffectWalker *w = &c->walkers[walker_id];
            const uint8_t type = w->type;

            if (w->state == WalkerStateUnused) {
                continue;
            }
            if (type == WalkerTypeLaborer) {
                if (w->pyramid_part < id) {
                    continue;
                }
            } else if (type != WalkerTypeStoneMason && type != WalkerTypeCarpenter && type != WalkerTypeBricklayer && type != WalkerTypeSledPuller) {
                continue;
            }
            if (w->pyramid_part < part_count(c, b->pyramid_variant) + id) {
                w->action_state = WalkerActionDying;
                pharaoh_walker_detach_from_tile(c->tile_chain, walker_id);
            }
        }
        if (b->pyramid_work_phase < 2) {
            if (pharaoh_pyramid_ready_for_completion(c, id) == 0) {
                remaining = part_count(c, b->pyramid_variant) * months;
            }
        } else {
            PharaohPyramidProgressReport report;
            int32_t limit;

            pharaoh_pyramid_build_progress_report(c->pyramid_summary, id, &report);
            remaining = (report.prepTotal - report.prepDone) + 1;
            limit = part_count(c, b->pyramid_variant) * months * 2;
            if (limit < remaining) {
                remaining = limit;
            }
        }
        if (remaining < best) {
            best = remaining;
        }
        id += part_count(c, b->pyramid_variant) - 1;
    }
    if (*c->highest_building_id > 1 && best != NO_LIMIT) {
        *c->pyramid_hurry_flag = 1;
        *c->pyramid_hurry_parts = best;
    }
}

/* 0x004EA000: monthly festival countdown; holds the festival when it expires. */
void ReligionManagerFestivalMonthlyUpdate(PharaohGodEffectContext *c)
{
    PharaohGodEffectCity *p = city(c);
    int32_t message = 0;

    if (p->festival_wait_a != 0) {
        --p->festival_wait_a;
    }
    if (p->festival_wait_b != 0) {
        --p->festival_wait_b;
    }
    if (p->festival_size < 1) {
        return;
    }
    if (--p->festival_months_left > 0) {
        return;
    }
    if (p->festival_wait_a < 1) {
        switch (p->festival_size) {
        case 1:
            pharaoh_building_adjust_active_rating_004e8e80(records(c), 6);
            ReligionManagerUpdateDeityMood(p, p->festival_god, 1);
            break;
        case 2:
            pharaoh_building_adjust_active_rating_004e8e80(records(c), 10);
            ReligionManagerUpdateDeityMood(p, p->festival_god, 2);
            break;
        case 3:
            pharaoh_building_adjust_active_rating_004e8e80(records(c), 15);
            ReligionManagerUpdateDeityMood(p, p->festival_god, 3);
            break;
        case 4:
            pharaoh_building_adjust_active_rating_004e8e80(records(c), 15);
            for (int32_t god = 0; god < GODS; ++god) {
                if (god != 4) {
                    ReligionManagerUpdateDeityMood(p, god, 3);
                }
            }
            break;
        default:
            break;
        }
    } else if (p->festival_wait_b < 1) {
        int32_t delta;
        switch (p->festival_size) {
        case 1: delta = 2; ReligionManagerUpdateDeityMood(p, p->festival_god, 1); break;
        case 2: delta = 3; ReligionManagerUpdateDeityMood(p, p->festival_god, 2); break;
        case 3: delta = 5; ReligionManagerUpdateDeityMood(p, p->festival_god, 5); break;
        default: delta = 0; break;
        }
        if (delta != 0) {
            pharaoh_building_adjust_active_rating_004e8e80(records(c), (int8_t)delta);
        }
    }
    *c->event54_popup = 1;
    p->god_status_changed = 1;
    p->months_since_festival[p->festival_god] = 0;
    switch (p->festival_size) {
    case 1: message = MessageCommonFestival; break;
    case 2: message = MessageLavishFestival; break;
    case 3: message = MessageGrandFestival; break;
    default: break;
    }
    if (message != 0) {
        post(c, message);
    }
    UniqueBuildingSpawnCelebrants(c, p->festival_size * 10);
    p->festival_size = 0;
    p->festival_months_left = 0;
}

/* Pyramid-hurry message: native passes a 15-WORD block of which only words
   0, 1 and 8 are written; the remaining stack words are unobserved (zero here). */
static void ReligionManagerPostMonumentHurry(PharaohGodEffectContext *c, int32_t god, int16_t kind)
{
    static const int16_t god_names[GODS] = {0x254, 0x255, 0x256, 0x257, 0x258};
    int16_t parameters[15] = {0};

    parameters[0] = kind;
    parameters[1] = 0x251;
    parameters[8] = god_names[god];
    *c->event54_popup = 1;
    pharaoh_city_message_post(c->messages, MessageTextTemplate, 0, 0, parameters, 0);
}

static void ReligionManagerMajorBlessing(PharaohGodEffectContext *c, int32_t god)
{
    PharaohGodEffectCity *p = city(c);

    if ((uint32_t)god > 4) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case 0:
        if (!coin(c)) {
            post(c, MessageOsirisBlessesYou);
            pharaoh_int32_add_clamped_0_100(c->flood_quality, ((crt_rand(c) % 3) * 5 + 10) * 2);
            return;
        }
        post(c, MessageBlessingFromOsiris);
        p->effect_4994 = 1;
        return;
    case 1:
        if (!coin(c)) {
            post(c, MessageBlessingFromRaReputation);
            pharaoh_city_ratings_change_kingdom(&p->kingdom, 15);
            return;
        }
        post(c, MessageBlessingFromRaTrade);
        p->effect_45cc = 12;
        return;
    case 2:
        post(c, pharaoh_seth_storage_curse(c) == 0 ? MessageBlessingFromPtahNoRoom : MessageBlessingFromPtahStorageYard);
        return;
    case 3:
        post(c, MessageBlessingFromSeth);
        p->effect_45d0 = 10;
        return;
    default:
        post(c, MessageBlessingFromBast);
        pharaoh_bast_major_blessing(c->bast);
        return;
    }
}

static void ReligionManagerMinorBlessing(PharaohGodEffectContext *c, int32_t god)
{
    PharaohGodEffectCity *p = city(c);

    if ((uint32_t)god > 4) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case 0:
        post(c, MessageSmallBlessingFromOsiris);
        pharaoh_int32_add_clamped_0_100(c->flood_quality, (crt_rand(c) % 4) * 5 + 5);
        return;
    case 1:
        if (!coin(c)) {
            post(c, MessageMinorBlessingFromRaReputation);
            pharaoh_city_ratings_change_kingdom(&p->kingdom, 5);
            return;
        }
        post(c, MessageMinorBlessingFromRaTrade);
        p->effect_4984 = 12;
        return;
    case 2:
        post(c, MessageMinorBlessingFromPtah);
        (void)pharaoh_ptah_minor_blessing(records(c), c->building_count_total,
            c->industry_active_count, c->crt_random, c->workshop_state);
        return;
    case 3:
        post(c, MessageMinorBlessingFromSeth);
        p->effect_498c = 10;
        return;
    default:
        post(c, MessageSmallBlessingFromBast);
        p->festival_size = 4;
        p->festival_months_left = 1;
        p->festival_wait_a = 1;
        p->festival_god = 0;
        ReligionManagerFestivalMonthlyUpdate(c);
        p = city(c);
        p->months_since_festival[1] = 0;
        p->months_since_festival[2] = 0;
        p->months_since_festival[3] = 0;
        return;
    }
}

static void ReligionManagerMajorWrath(PharaohGodEffectContext *c, int32_t god)
{
    PharaohGodEffectCity *p = city(c);

    if ((uint32_t)god > 4) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case 0:
        if (!coin(c)) {
            post(c, MessageWrathOfOsirisLocusts);
            pharaoh_city_locusts_start(records(c), c->locust_countdown);
            return;
        }
        post(c, MessageWrathOfOsirisNoFlood);
        pharaoh_int32_add_clamped_0_100(c->flood_quality, (-2 - crt_rand(c) % 3) * 10);
        return;
    case 1:
        if (crt_rand(c) % 3 == 0) {
            post(c, MessageWrathOfRaLessTrade);
            p->effect_4986 = 12;
            return;
        }
        if (crt_rand(c) % 3 != 1) {
            post(c, MessageWrathOfRaNoTrade);
            p->effect_47b4 = 12;
            return;
        }
        post(c, MessageWrathOfRaReputation);
        pharaoh_city_ratings_change_kingdom(&p->kingdom, -15);
        return;
    case 2:
        if (!coin(c)) {
            post(c, MessageWrathOfPtahFrogs);
            pharaoh_frog_plague(c, 6);
            return;
        }
        post(c, pharaoh_ptah_major_curse(c) != 0 ? MessageWrathOfPtahIndustriesDestroyed : MessageWrathOfPtahNoIndustries);
        return;
    case 3:
        if (!coin(c)) {
            post(c, MessageWrathOfSethHailstorm);
            pharaoh_hailstorm(c);
            return;
        }
        post(c, MessageWrathOfSethShips);
        pharaoh_walker_sink_all_ships((PharaohWalkerQueryRecord *)(void *)c->walkers, records(c));
        return;
    default:
        post(c, MessageWrathOfBast);
        pharaoh_destroy_best_houses(c);
        return;
    }
}

static void ReligionManagerMinorWrath(PharaohGodEffectContext *c, int32_t god)
{
    PharaohGodEffectCity *p = city(c);

    if ((uint32_t)god > 4) return; /* the native jump tables: ja past the dispatcher */
    switch (god) {
    case 0:
        if (!coin(c)) {
            post(c, MessageWrathOfOsirisPoorerFlood);
            pharaoh_int32_add_clamped_0_100(c->flood_quality, (-1 - crt_rand(c) % 4) * 5);
            return;
        }
        post(c, MessageOsirisIsUpset);
        p->effect_4998 = 1;
        return;
    case 1:
        if (!coin(c)) {
            post(c, MessageRaIsUpsetReputation);
            pharaoh_city_ratings_change_kingdom(&p->kingdom, -5);
            return;
        }
        post(c, MessageRaIsUpsetTrade);
        p->effect_4988 = 12;
        return;
    case 2:
        /* Ptah needs a storage yard to curse. */
        if (c->building_count_total[BuildingStorageYardUp] + c->building_count_total[BuildingStorageYard] != 0) {
            post(c, MessagePtahIsUpset);
            pharaoh_ptah_minor_curse(c, 1);
            return;
        }
        post(c, MessageWrathOfPtahNoIndustries);
        return;
    case 3:
        post(c, pharaoh_seth_destroy_strongest_fort(c) == 0 ? MessageWrathOfSethNoMilitary : MessageSethIsUpset);
        return;
    default:
        post(c, MessageBastIsUpset);
        (void)pharaoh_city_start_plague(c, 1);
        return;
    }
}

/* 0x004C47A0: apply a god's blessing or curse. `forced` -1 evaluates the
   god's state; 1..4 force major blessing, minor blessing, major curse,
   minor curse. `forced` is the native third stack argument (ESP+0x3C at
   0x004C47C9); the second is unused. */
void ReligionManagerCheckBlessingWrathTrigger(PharaohGodEffectContext *c, int32_t god, int32_t forced)
{
    PharaohGodEffectCity *p;
    int8_t blessing;
    int32_t months;

    if (god >= GODS || c->gods_enabled[god] == 0) {
        return;
    }
    p = city(c);
    blessing = p->god_blessing[god];
    months = p->months_since_festival[god];
    if ((blessing == 50 && months < 15 && forced == -1) || forced == 1) {
        p->god_blessing[god] = 0;
        *c->event54_popup = 1;
        ReligionManagerUpdateDeityMood(p, god, -30);
        if (pharaoh_pyramid_progress_band(c) != 0 && coin(c)) {
            ReligionManagerPostMonumentHurry(c, god, 0x252);
            MonumentHurryWork(c, pharaoh_pyramid_progress_band(c) != 2 ? 1 : 2);
            return;
        }
        ReligionManagerMajorBlessing(c, god);
        return;
    }
    if ((blessing >= 20 && months <= 14 && forced == -1) || forced == 2) {
        p->god_blessing[god] = 0;
        *c->event54_popup = 1;
        ReligionManagerUpdateDeityMood(p, god, -12);
        if (pharaoh_pyramid_progress_band(c) == 2 && coin(c)) {
            ReligionManagerPostMonumentHurry(c, god, 0x253);
            MonumentHurryWork(c, 1);
            return;
        }
        ReligionManagerMinorBlessing(c, god);
        return;
    }
    if ((p->god_wrath[god] == 50 && months > 3 && forced == -1) || forced == 3) {
        p->god_wrath[god] = 0;
        ReligionManagerUpdateDeityMood(p, god, 30);
        *c->event54_popup = 1;
        ReligionManagerMajorWrath(c, god);
        return;
    }
    if ((p->god_wrath[god] > 19 && months > 3 && forced == -1) || forced == 4) {
        p->god_wrath[god] = 0;
        *c->event54_popup = 1;
        ReligionManagerUpdateDeityMood(p, god, 12);
        ReligionManagerMinorWrath(c, god);
    }
}
