#include "pharaoh/religion/building_types.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    PHARAOH_GODS_WITH_TEMPLE_TYPES = 10
};

/* Complete zero-callee C translation of Pharaoh.exe 0x004C45A0.
 * The native building-array global is an explicit input here. */
int32_t pharaoh_city_gods_compare_house_levels(
    const PharaohBuildingTypeRecord *buildings,
    const int32_t *first_building_id,
    const int32_t *second_building_id)
{
    const int32_t first_level = buildings[*first_building_id].subtype;
    const int32_t second_level = buildings[*second_building_id].subtype;
    if (first_level < second_level)
        return -1;
    return first_level > second_level;
}

static int32_t ptah_blessing_capacity(int32_t type)
{
    switch (type) {
    case 0x20: case 0x33: return 300;
    case 0x2f: case 0x35: return 500;
    case 0x54: case 0x55: case 0x56: case 0x57:
    case 0xb8: case 0xbb: case 0xbc: case 0xbd:
        return 100000;
    default:
        return 200;
    }
}

static int32_t ptah_blessing_resource(int32_t subtype)
{
    static const int8_t resources[27] = {
        -1, 0x10, -1, 0x18, 0x14, 0x0b, 0x19, 0x0c, 10,
        0x0e, 0x12, 0x16, 0x17, 9, 0x1c, 0x15, 0x11, 0x1d,
        0x1e, -1, 0x20, 2, 8, 0x1f, 0x0d, 0x21, 0x22
    };
    return subtype >= 1 && subtype <= 26 ? resources[subtype] : -1;
}

/* Complete two-callee C translation of Pharaoh.exe 0x004C3AC0. */
int32_t pharaoh_ptah_minor_blessing(
    PharaohBuildingTypeRecord *buildings,
    const int32_t *building_count_total,
    const int32_t *building_count_industry_active,
    PharaohCrtRandom *random,
    PharaohWorkshopInputState *workshop_state)
{
    int32_t types[3] = { 0x4a, 0x6f, 0x71 };
    static const int32_t industries[3] = { -1, 0x11, 0x13 };
    int32_t count = 0;

    for (int32_t index = 0; index < 3; ++index) {
        if (building_count_total[types[index]] > 0 ||
            (industries[index] > 0 &&
             building_count_industry_active[industries[index]] > 0)) {
            ++count;
        } else {
            types[index] = 0;
        }
    }
    if (count == 0) return 0;
    const int32_t choice =
        (int32_t)(pharaoh_crt_random_next(random) % (uint32_t)count);
    int32_t seen = 0;
    for (int32_t index = 0; index < 3; ++index) {
        const int32_t type = types[index];
        if (type == 0) continue;
        if (seen != choice) {
            ++seen;
            continue;
        }
        for (int32_t building_id = 1;
             building_id < PHARAOH_BUILDING_RECORD_COUNT; ++building_id) {
            PharaohBuildingTypeRecord *const building =
                &buildings[building_id];
            if (building->state == BuildingStateInUse && building->building_type == type) {
                int32_t amount =
                    ptah_blessing_capacity(type) - building->loads_stored;
                if (amount < 0) amount = 0;
                (void)pharaoh_building_workshop_add_input(
                    buildings, building_id, amount,
                    ptah_blessing_resource(building->subtype),
                    workshop_state);
            }
        }
        return 1;
    }
    return 0;
}

int32_t pharaoh_religion_building_type_for_god(
    int32_t god, PharaohGodBuildingKind kind)
{
    static const int16_t temples[PHARAOH_GODS_WITH_TEMPLE_TYPES] = {
        60, 61, 62, 63, 64, 151, 152, 153, 154, 155
    };
    static const int16_t complexes[PHARAOH_GODS_WITH_TEMPLE_TYPES] = {
        65, 66, 67, 68, 69, 156, 157, 158, 159, 160
    };

    if (god < 0 || god >= PHARAOH_GODS_WITH_TEMPLE_TYPES) {
        return -1;
    }
    switch (kind) {
        case PHARAOH_GOD_BUILDING_TEMPLE:
            return temples[god];
        case PHARAOH_GOD_BUILDING_TEMPLE_COMPLEX:
            return complexes[god];
        case PHARAOH_GOD_BUILDING_SHRINE:
            return BuildingShrineOsiris + god;
        default:
            return -1;
    }
}

void pharaoh_city_gods_init(PharaohGodState *state)
{
    int32_t god;
    for (god = 0; god < 5; ++god) {
        state->target_mood[god] = 50;
        state->mood[god] = 50;
        state->wrath_bolts[god] = 0;
        state->happy_bolts[god] = 0;
        state->extra_state1[god] = 0;
        state->extra_state2[god] = 0;
        state->extra_state3[god] = 0;
        state->months_since_festival[god] = 0;
    }
    state->ra_trade_bonus_months = -1;
    state->ra_trade_penalty_months = -1;
    state->ra_trade_minor_penalty_months = -1;
    state->ra_exports_bonus_months = -1;
    state->ra_no_traders_months = -1;
    state->gods_angry_message_delay = 0;
}

int32_t pharaoh_city_god_with_status(
    const int16_t statuses[5], int32_t status)
{
    int32_t god;
    for (god = 0; god < 5; ++god) {
        if (statuses[god] == status) return god;
    }
    return -1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004E9F50. */
uint32_t pharaoh_city_gods_select_angriest(
    const int16_t active[5], const int8_t wrath[5], const int8_t mood[5],
    int32_t *selected_god)
{
    int32_t god;
    int32_t selected = 0;
    int32_t best = 0;
    for (god = 0; god < 5; ++god) {
        if (active[god] != 0 && wrath[god] > best) {
            best = wrath[god];
            selected = god + 1;
        }
    }
    if (selected == 0) {
        best = 40;
        for (god = 0; god < 5; ++god) {
            if (active[god] != 0 && mood[god] < best) {
                best = mood[god];
                selected = god + 1;
            }
        }
    }
    *selected_god = selected;
    return selected > 0 ? 1u : 0u;
}
