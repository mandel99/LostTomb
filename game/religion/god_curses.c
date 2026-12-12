/* God curses and plagues under the god effect dispatcher 0x004C47A0. */
#include "pharaoh/religion/god_effects.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/commerce/resource_ids.h"

#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/core/crt_qsort.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/simulation/disease.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    STATE_IN_USE = 1,
    YARD = 0x48,
    YARD_UPGRADED = 0xc1,
    RECORDS = 4000,
    SOUND_COLLAPSE = 0x11,
    HOUSE_LIST = 20
};

static const PharaohBuildingTypeRecord *records(const PharaohGodEffectContext *c)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings;
}

static int is_yard(const PharaohGodEffectBuilding *b)
{
    return b->type == YARD || b->type == YARD_UPGRADED;
}

/* Destroy, play the collapse sound and refresh routing around the building. */
static void destroy_with_routing(PharaohGodEffectContext *c, int32_t id)
{
    PharaohLifecycleContext *l = c->lifecycle;
    const PharaohGodEffectBuilding *b;
    int32_t size;

    *l->message_flag = 0;
    pharaoh_building_destroy_by_fire(l, id, 0);
    pharaoh_building_destroy_linked_parts(l, id, 1);
    pharaoh_sound_effect_request(l->sound, l->sound_operations, SOUND_COLLAPSE);
    b = &c->buildings[id];
    size = b->size;
    pharaoh_map_routing_update_citizen_rect(l->routing, b->x - size, b->y - size,
        b->x + size, size + b->y, 1);
    size = b->size;
    pharaoh_map_routing_update_land_noncitizen_rect(l->routing,b->x - size,b->y - size,b->x + size,size + b->y);
}

/* 0x0042FCF0: start a plague in the chosen (or a random occupied) house. */
uint8_t pharaoh_city_start_plague(PharaohGodEffectContext *c, uint8_t force)
{
    int32_t house = pharaoh_city_health_find_plague_house(records(c), *c->highest_building_id);

    if (force != 0 && house == 0) {
        int32_t seen = 0;
        for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
            const PharaohGodEffectBuilding *b = &c->buildings[id];
            if (b->state == BuildingStateUnused || b->house_population == 0 || b->house_size == 0) {
                continue;
            }
            ++seen;
            pharaoh_random_generator_advance(c->random);
            if ((int32_t)((int64_t)c->random->values->random_1_15_bit % (int64_t)seen) == 0) {
                house = id;
            }
        }
    }
    if ((uint8_t)pharaoh_house_plague_spawn(c, house) == 0) {
        return 0;
    }
    *c->plague_house = house;
    *c->plague_active = 1;
    return 1;
}

static int32_t slot_capacity(const PharaohGodEffectContext *c, int32_t building_id, int32_t resource)
{
    const PharaohBuildingStorageRecord *storage = (const PharaohBuildingStorageRecord *)(const void *)
        (c->storage_slots - offsetof(PharaohBuildingStorageRecord, in_use)) +
        c->buildings[building_id].storage_slot;
    return storage->accept_amount[resource];
}

/* 0x004C3950: refill the least-stocked luxury of the poorest stocked yard. */
int32_t pharaoh_seth_storage_curse(PharaohGodEffectContext *c)
{
    static const int32_t luxuries[6] = { 0x12, 0x0b, 0x0d, 0x10, 0x11, 0x13 };
    int32_t best_total = 10000, best_yard = 0;

    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohGodEffectBuilding *b = &c->buildings[id];
        int32_t total = 0;
        if (b->state != STATE_IN_USE || !is_yard(b)) {
            continue;
        }
        for (int32_t i = 0; i < 6; ++i) {
            total += pharaoh_storageyard_resource_amount(records(c), id, luxuries[i]);
        }
        if (total != 0 && total < best_total) {
            best_yard = id;
            best_total = total;
        }
    }
    if (best_yard != 0 && best_total != 0) {
        int32_t lowest = 10000, resource = 0;
        for (int32_t i = 0; i < 6; ++i) {
            const int32_t amount = pharaoh_storageyard_resource_amount(records(c), best_yard, luxuries[i]);
            if (amount != 0 && amount < lowest) {
                lowest = amount;
                resource = luxuries[i];
            }
        }
        if (resource != ResourceNone) {
            const int32_t missing = slot_capacity(c, best_yard, resource) - lowest;
            pharaoh_city_undo_storage_deliver(c->storage_deliver, *c->current_player, best_yard,
                resource, missing < 0 ? 0 : missing);
        }
    }
    return best_yard;
}

/* 0x004C41B0: kill the strongest fortified formation and burn its record id.
   Native reuses the formation's WORD +6 as both formation index and building id. */
uint32_t pharaoh_seth_destroy_strongest_fort(PharaohGodEffectContext *c)
{
    int16_t strongest = 0;
    int32_t target = 0;

    for (int32_t f = 1; f < 50; ++f) {
        const PharaohGodFormation *formation = &c->formations[f];
        if (formation->in_use == 1 && formation->has_fort != 0 && strongest <= formation->strength) {
            target = formation->building_id;
            strongest = formation->strength;
        }
    }
    if (target == 0) {
        return 0;
    }
    *c->lifecycle->message_flag = 0;
    for (int32_t i = 0; i < 16; ++i) {
        const int16_t walker = c->formations[target].walkers[i];
        if (walker == 0) {
            break;
        }
        c->walkers[walker].state = 2;
    }
    destroy_with_routing(c, target);
    return 1;
}

static const PharaohGodEffectBuilding *sort_buildings;

static int compare_house_level(const void *left, const void *right)
{
    const int16_t a = sort_buildings[*(const int32_t *)left].subtype;
    const int16_t b = sort_buildings[*(const int32_t *)right].subtype;
    return a < b ? -1 : (a > b);
}

static int is_house(const PharaohGodEffectBuilding *b)
{
    return b->type > 9 && b->type < 0x1e;
}

/* 0x004C45E0: destroy twenty houses chosen by house level (native list logic). */
void pharaoh_destroy_best_houses(PharaohGodEffectContext *c)
{
    int32_t list[HOUSE_LIST];
    int32_t count = 0;
    int32_t insert_at = HOUSE_LIST - 1;

    for (int32_t id = 1; id < RECORDS && count < HOUSE_LIST; ++id) {
        if (is_house(&c->buildings[id]) && c->buildings[id].state == STATE_IN_USE) {
            list[count++] = id;
        }
    }
    if (count >= HOUSE_LIST) {
        sort_buildings = c->buildings;
        pharaoh_crt_qsort(list, HOUSE_LIST, sizeof(list[0]), compare_house_level);
        /* Native resumes at record 21 regardless of where the first twenty were found. */
        for (int32_t id = HOUSE_LIST + 1; id < RECORDS; ++id) {
            const PharaohGodEffectBuilding *b = &c->buildings[id];
            if (!is_house(b) || b->state != STATE_IN_USE ||
                c->buildings[list[HOUSE_LIST - 1]].subtype >= b->subtype) {
                continue;
            }
            for (int32_t i = 0; i < HOUSE_LIST; ++i) {
                if (c->buildings[list[i]].subtype < b->subtype) {
                    insert_at = i;
                    break;
                }
            }
            for (int32_t i = HOUSE_LIST - 1; i > insert_at; --i) {
                list[i] = list[i - 1];
            }
            list[insert_at] = id;
        }
    }
    for (int32_t i = 0; i < count; ++i) {
        destroy_with_routing(c, list[i]);
    }
}

static void play_ambient(PharaohGodEffectContext *c, const char *file)
{
    if (pharaoh_digital_sound_stream_is_playing(c->sound_device, 0, c->sound_stream_operations)) {
        pharaoh_digital_sound_stream_close(c->sound_device, 0, c->sound_stream_operations);
    }
    *c->ambient_override = 1;
    if (pharaoh_digital_sound_stream_is_playing(c->sound_device, 2, c->sound_stream_operations)) {
        pharaoh_digital_sound_stream_close(c->sound_device, 2, c->sound_stream_operations);
    }
    (void)pharaoh_digital_sound_stream_play(c->sound_device, file, 2, 1, c->sound_stream_operations);
    pharaoh_building_adjust_active_rating_004e8e80((PharaohBuildingTypeRecord *)(void *)c->buildings, -15);
}

/* 0x004E6ED0: hail kills walkers by kind-dependent chance. */
void pharaoh_hailstorm(PharaohGodEffectContext *c)
{
    for (int32_t id = 1; id < 2000; ++id) {
        PharaohGodEffectWalker *w = &c->walkers[id];
        uint32_t roll;
        int32_t chance;
        const uint8_t type = w->type;
        if (w->state == WalkerStateUnused) {
            continue;
        }
        pharaoh_random_generator_advance(c->random);
        roll = c->random->values->random_1_15_bit % 100u;
        if (w->action_state == 8) {
            chance = 0x19;
        } else if (type == WalkerTypeArcher || type == WalkerTypeInfantry || type == WalkerTypeCharioteer ||
                   (type > WalkerTypeEnemyArcher - 1 && type < WalkerTypeKingdomSoldier + 1) || type == WalkerTypeBedouinInfantry) {
            chance = 0x32;
        } else if (WalkerTypeIsDangerousAnimal(type) != 0) {
            chance = 0x32;
        } else {
            chance = WalkerTypeIsBoat(type) != 0 ? 0x32 : 0x4b;
        }
        if ((int32_t)roll <= chance) {
            w->action_state = WalkerActionDying;
        }
    }
    play_ambient(c, "audio\\ambient\\hailstorm.mp3");
    *c->hail_ticks = 0x198;
}

/* 0x004E70B0: frogs at 65 % of the population, best house level first. */
void pharaoh_frog_plague(PharaohGodEffectContext *c, int32_t strength)
{
    PharaohMigrationContext *m = c->migration;
    int32_t level = 0, total = 0, affected = 0;

    *c->frog_plague_scratch = strength * 0x330;
    pharaoh_house_population_rebuild_list(records(c), *c->highest_building_id, m->house_ids,
        m->house_count);
    *m->house_index = 0;
    if (*m->house_count > 0) {
        *m->house_index = *m->house_count;
        for (int32_t i = 0; i < *m->house_count; ++i) {
            const PharaohGodEffectBuilding *b = &c->buildings[m->house_ids[i]];
            if (level < b->type) {
                level = b->type;
            }
            total += b->house_population;
        }
    }
    if (level > 9) {
        const int32_t target = (total * 0x41) / 100;
        do {
            if (target <= affected) {
                break;
            }
            *m->house_index = 0;
            for (int32_t i = 0; i < *m->house_count; i = *m->house_index) {
                const int32_t id = m->house_ids[i];
                *m->house_index = i + 1;
                if (c->buildings[id].type == level) {
                    affected += c->buildings[id].house_population;
                    if (affected <= target) {
                        pharaoh_frog_try_spawn(c, id);
                    }
                }
            }
            --level;
        } while (level > 9);
    }
    play_ambient(c, "audio\\ambient\\frogs.mp3");
}

/* 0x004C3ED0: destroy every building of one random present industry. */
uint32_t pharaoh_ptah_major_curse(PharaohGodEffectContext *c)
{
    int32_t types[6] = { 0xa1, 0xa2, 0x6d, 0x4a, 0x6f, 0x71 };
    static const int32_t industries[6] = { 0x15, 0x12, 0x0b, -1, 0x11, 0x13 };
    int32_t count = 0, seen = 0, roll;

    for (int32_t i = 0; i < 6; ++i) {
        if (c->building_count_total[types[i]] >= 1) {
            ++count;
        } else if (industries[i] < 1 || c->industry_active_count[industries[i]] < 1) {
            types[i] = 0;
        } else {
            ++count;
        }
    }
    if (count == 0) {
        return 0;
    }
    roll = (int32_t)pharaoh_crt_random_next(c->crt_random);
    for (int32_t i = 0; i < 6; ++i) {
        if (types[i] == 0) {
            continue;
        }
        if (seen == roll % count) {
            const int32_t type = types[i];
            PharaohLifecycleContext *l = c->lifecycle;
            if (type == -1) {
                return 0;
            }
            for (int32_t id = 1; id < RECORDS; ++id) {
                if (c->buildings[id].state == STATE_IN_USE && c->buildings[id].type == type) {
                    pharaoh_building_destroy_by_fire(l, id, 0);
                    pharaoh_building_destroy_linked_parts(l, id, 1);
                }
            }
            *l->message_flag = 0;
            pharaoh_sound_effect_request(l->sound, l->sound_operations, SOUND_COLLAPSE);
            pharaoh_map_routing_initialize_citizen(l->routing);
            pharaoh_map_routing_initialize_noncitizen(l->routing);
            return 1;
        }
        ++seen;
    }
    return 0;
}

/* 0x004C4020: the fullest storage yard collapses or loses sixteen loads. */
void pharaoh_ptah_minor_curse(PharaohGodEffectContext *c, int32_t destroy)
{
    int32_t most = 0, yard = 0;

    for (int32_t id = 1; id < RECORDS; ++id) {
        const PharaohGodEffectBuilding *b = &c->buildings[id];
        int32_t total = 0;
        if (b->state != STATE_IN_USE || !is_yard(b)) {
            continue;
        }
        for (int32_t resource = 1; resource < 0x24; ++resource) {
            total += pharaoh_storageyard_resource_amount(records(c), id, resource);
        }
        if (most <= total) {
            yard = id;
            most = total;
        }
    }
    if (yard == 0) {
        return;
    }
    if (destroy == 1) {
        destroy_with_routing(c, yard);
        return;
    }
    if (is_yard(&c->buildings[yard])) {
        pharaoh_storage_remove_loads(c, yard, 0x10);
    }
}

/* 0x0045B700: remove loads from the yard's eight rooms and refresh pile images. */
void pharaoh_storage_remove_loads(PharaohGodEffectContext *c, int32_t building_id, int32_t loads)
{
    PharaohGodEffectCity *city;
    int32_t room = building_id;

    if (!is_yard(&c->buildings[building_id])) {
        return;
    }
    city = &c->cities[*c->current_player];
    for (int32_t i = 0; i < 8; ++i) {
        PharaohGodEffectBuilding *r;
        int32_t resource;
        uint32_t image;
        if (loads < 1) {
            return;
        }
        room = c->buildings[room].next_part;
        if (room <= 0 || c->buildings[room].loads_stored <= 0) {
            continue;
        }
        r = &c->buildings[room];
        resource = r->subtype;
        if (loads < r->loads_stored) {
            r->loads_stored = (int16_t)(r->loads_stored - loads);
            city->storage_space[resource] += loads;
            city->storage_stored[resource] -= loads;
            loads = 0;
        } else {
            loads -= r->loads_stored;
            city->storage_space[resource] += r->loads_stored;
            city->storage_stored[resource] -= r->loads_stored;
            r->loads_stored = 0;
            r->subtype = 0;
        }
        image = *c->empty_pile_image;
        if (r->loads_stored > 0) {
            image = resource < 0x1f ? *c->pile_image_first - 4 + (uint32_t)resource * 4
                                    : *c->extended_pile_image_first - 0x7c + (uint32_t)resource * 4;
            image += pharaoh_native_return_zero_0047d350();
            image += (uint32_t)pharaoh_storage_image_level(r->loads_stored);
            city = &c->cities[*c->current_player];
        }
        c->tile_images[r->grid_offset] = image;
    }
}
