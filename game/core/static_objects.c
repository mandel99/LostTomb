#include "pharaoh/core/static_objects.h"

#include "pharaoh/military/legion_orders.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/commerce/empire_queries.h"

#include <stddef.h>
#include <string.h>
#include "pharaoh/military/formation_ids.h"

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohScreenFade, width) == 0x08 &&
    offsetof(PharaohScreenFade, pixel_format) == 0x10 &&
    offsetof(PharaohScreenFade, mode) == 0x14 &&
    offsetof(PharaohScreenFade, jitter) == 0x18 &&
    offsetof(PharaohScreenFade, front_surface) == 0x1c &&
    offsetof(PharaohScreenFade, back_surface) == 0x20 &&
    offsetof(PharaohScreenFade, pixels) == 0x24,
    "native fade initialization offsets");
_Static_assert(offsetof(PharaohEmpireRoute, path_length) == 0x134 &&
    offsetof(PharaohEmpireRoute, path_capacity) == 0x138 &&
    offsetof(PharaohEmpireRoute, first_object) == 0x13c &&
    offsetof(PharaohEmpireRoute, point_count) == 0x141 &&
    offsetof(PharaohEmpireRoute, in_use) == 0x142,
    "native route constructor offsets");
#endif

void pharaoh_empire_route_construct(PharaohEmpireRoute *route)
{
    route->path_length = 0;
    route->path = NULL;
    route->point_count = 0;
    route->path_capacity = 0;
    route->in_use = 0;
    route->step = 5;
    route->first_object = -1;
    route->last_object = -1;
    route->kind = EmpireRouteLand;
}

void pharaoh_screen_fade_initialize(PharaohScreenFade *fade)
{
    fade->pixel_format = PHARAOH_SCREEN_FADE_FORMAT_UNSUPPORTED;
    fade->steps = 0;
    /* Native 00413E91/00413E96: the back, then the front surface. */
    fade->back_surface = NULL;
    fade->front_surface = NULL;
    fade->pixels[1] = NULL;
    fade->pixels[0] = NULL;
}

/* Complete C translation of Pharaoh.exe 0x00401D30. The sole native caller
 * passes two arguments; the body is exactly RET 8 and has no side effects. */
void pharaoh_native_noop_00401d30(void *unused_first, void *unused_second)
{
    (void)unused_first;
    (void)unused_second;
}

/* Complete C translation of Pharaoh.exe 0x0041DF60. */
void pharaoh_native_state_pair_reset_0041df60(
    uint32_t *first, uint32_t *second)
{
    *first = 0;
    *second = 0;
}

/* Complete C translation of Pharaoh.exe 0x00433C80. */
uint32_t pharaoh_native_return_one_00433c80(void)
{
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00452150. */
void pharaoh_native_flag_reset_00452150(uint32_t *flag)
{
    *flag = 0;
}

/* Complete C translation of Pharaoh.exe 0x00477F60. */
uint8_t pharaoh_native_return_zero_byte_00477f60(void)
{
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0047D350. */
uint32_t pharaoh_native_return_zero_0047d350(void)
{
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00489500. */
void pharaoh_native_noop_00489500(void)
{
}

/* Complete C translation of Pharaoh.exe 0x004E7E10. */
void pharaoh_native_flag_zero_004e7e10(uint32_t *flag)
{
    *flag = 0;
}

/* Complete C translation of Pharaoh.exe 0x004E7E20. */
void pharaoh_native_flag_from_byte_004e7e20(
    uint32_t *flag, uint8_t enabled)
{
    *flag = enabled != 0;
}

/* Complete C translation of Pharaoh.exe 0x00404330. */
void pharaoh_native_fill_ones_00404330(uint32_t values[1140])
{
    int32_t index;
    for (index = 0; index < 1140; ++index) values[index] = 1;
}

/* Complete C translations of Pharaoh.exe 0x004D3F40 and 0x004D1840. */
void pharaoh_native_record90_clear_byte_004d3f40(
    PharaohNativeRecord90 records[49], int32_t byte_offset)
{
    int32_t index;
    for (index = 0; index < 49; ++index)
        records[index].bytes[byte_offset] = 0;
}

void pharaoh_native_record90_set_word_minus_one_004d1840(
    PharaohNativeRecord90 records[49], int32_t word_offset)
{
    int32_t index;
    for (index = 0; index < 49; ++index)
        *(int16_t *)(records[index].bytes + word_offset) = -1;
}

/* Complete C translation of Pharaoh.exe 0x004D1860. */
void pharaoh_native_record30_set_three_words_minus_one_004d1860(
    PharaohNativeRecord30 records[1000], int32_t word_offset)
{
    int32_t index;
    for (index = 0; index < 1000; ++index) {
        int16_t *words = (int16_t *)(records[index].bytes + word_offset);
        words[-1] = -1;
        words[0] = -1;
        words[1] = -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x004D4080. */
void pharaoh_native_building_field_clear_004d4080(
    uint8_t *records, int32_t count, int32_t stride, int32_t byte_offset)
{
    int32_t index;
    for (index = 0; index < count; ++index)
        records[index * stride + byte_offset] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004D40A0. */
void pharaoh_native_two_words_clear_004d40a0(uint8_t *players)
{
    for (int32_t player = 0; player < 2; ++player) {
        PharaohScenarioPlayerRuntime *const record =
            (PharaohScenarioPlayerRuntime *)(void *)players + player;
        record->festival_square_shows = 0;
        record->festival_square_no_shows = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E1850. */
void pharaoh_native_positive_counters_decrement_004e1850(
    int32_t counters[20])
{
    int32_t index;
    for (index = 0; index < 20; ++index)
        if (counters[index] > 0) --counters[index];
}

/* Complete C translation of Pharaoh.exe 0x0046A260. */
void pharaoh_native_ship_records_reset_0046a260(
    PharaohShipPlayerResetRecord records[10])
{
    int32_t index;
    for (index = 0; index < 10; ++index) {
        records[index].enabled = 0;
        records[index].value = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004DE140. */
void pharaoh_native_pairs_set_minus_one_004de140(int32_t pairs[4][2])
{
    int32_t index;
    for (index = 0; index < 4; ++index) {
        pairs[index][0] = -1;
        pairs[index][1] = -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00517A20. */
void pharaoh_native_dwords_set_minus_one_00517a20(int32_t values[12996])
{
    int32_t index;
    for (index = 0; index < 12996; ++index) values[index] = -1;
}

/* Complete C translation of Pharaoh.exe 0x0053B670. */
void pharaoh_native_ambient_scores_clear_0053b670(
    uint32_t scores[12], uint32_t *active)
{
    int32_t index;
    for (index = 0; index < 12; ++index) scores[index] = 0;
    *active = 0;
}

/* Complete C translation of Pharaoh.exe 0x005013A0. */
uint32_t pharaoh_native_type_is_supported_005013a0(uint32_t type)
{
    switch (type) {
    case 1: case 2: case 3: case 4: case 5: case 6:
    case 7: case 8: case 13: case 15: case 17: case 19:
        return 1;
    default:
        return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA740. */
void pharaoh_native_active_counter_decrement_004ea740(
    int32_t active, int32_t *counter)
{
    if (active != 0) *counter = (int32_t)((uint32_t)*counter - UINT32_C(1));
}

/* Complete C translation of Pharaoh.exe 0x0041D6F0. */
void pharaoh_native_service_records_decay_0041d6f0(int32_t records[69][32])
{
    int32_t record, field;
    for (record = 0; record < 69; ++record) {
        for (field = 2; field <= 6; ++field) records[record][field] = 0;
        records[record][0] /= 2;
    }
}

/* Complete C translations of Pharaoh.exe 0x004B7590 and 0x004B78F0. */
int32_t pharaoh_native_record90_has_ready_004b7590(
    const uint8_t *records, int32_t count)
{
    const PharaohNativeLegionRecord *legion = (const PharaohNativeLegionRecord *)(const void *)records;
    int32_t index;
    for (index = 0; index < count; ++index, ++legion)
        if (legion->state == FormationStateInUse && legion->kind != 0 && legion->recruit_type > 0) return 1;
    return 0;
}

int32_t pharaoh_native_record90_active_count_004b78f0(
    const uint8_t *records, int32_t count)
{
    const PharaohNativeLegionRecord *legion = (const PharaohNativeLegionRecord *)(const void *)records;
    int32_t index, result = 0;
    for (index = 0; index < count; ++index, ++legion)
        if (legion->state == FormationStateInUse && legion->kind != 0) ++result;
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004B78B0. */
int32_t pharaoh_native_record90_nth_active_004b78b0(
    const uint8_t *records, int32_t count, int32_t ordinal)
{
    int32_t index, found = 1;
    for (index = 1; index < count; ++index) {
        const PharaohNativeLegionRecord *record =
            (const PharaohNativeLegionRecord *)(const void *)records + index;
        if (record->state == FormationStateInUse && record->kind != 0) {
            if (found == ordinal) return index;
            ++found;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0040F250. */
void pharaoh_native_tables_clear_0040f250(
    uint32_t first[51], uint8_t second[51])
{
    int32_t index;
    for (index = 0; index < 51; ++index) first[index] = 0;
    for (index = 0; index < 51; ++index) second[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004D1880: the save upgrade that
   moves the first seven granary food totals to their current place. */
void pharaoh_native_player_copy_seven_dwords_004d1880(
    PharaohScenarioPlayerRuntime *players, int32_t count)
{
    int32_t player, index;
    for (player = 0; player < count; ++player) {
        PharaohScenarioPlayerRuntime *p = &players[player];
        for (index = 0; index < 7; ++index)
            p->granary_food_totals[index] = p->legacy_granary_food_totals[index];
    }
}

/* Complete C translation of Pharaoh.exe 0x004D1A70: the save upgrade that
   widens the twenty WORD workshop entries and clears the twenty new ones. */
void pharaoh_native_player_expand_word_tables_004d1a70(PharaohScenarioPlayerRuntime *players)
{
    enum { LegacyWorkshopEntries = 20 };
    int32_t player, index;
    for (player = 0; player < 2; ++player) {
        PharaohScenarioPlayerRuntime *p = &players[player];
        for (index = 0; index < LegacyWorkshopEntries; ++index) {
            p->workshop_stock[index] = p->legacy_workshop_stock[index];
            p->workshop_space[index] = p->legacy_workshop_space[index];
        }
        for (index = 0; index < LegacyWorkshopEntries; ++index) {
            p->workshop_stock[LegacyWorkshopEntries + index] = 0;
            p->workshop_space[LegacyWorkshopEntries + index] = 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004D4040: the save upgrade that
   forgets which foods and resources the current player has seen. */
void pharaoh_native_current_player_block_clear_004d4040(PharaohScenarioPlayerRuntime *player)
{
    memset(player->food_known, 0, sizeof player->food_known);
    memset(player->resource_known, 0, sizeof player->resource_known);
}

_Static_assert(offsetof(PharaohScenarioPlayerRuntime, houses_missing_more_entertainment) == 0x430c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_entertainment) == 0x4388 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_more_education) == 0x4310 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_education) == 0x4314 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_religion) == 0x4350 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_third_religion) == 0x4358 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_dentist) == 0x4324 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_courthouse) == 0x4328 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_missing_health) == 0x433c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_school) == 0x4318 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_library) == 0x431c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_dentist) == 0x4344 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_courthouse) == 0x4348 &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_health) == 0x434c &&
    offsetof(PharaohScenarioPlayerRuntime, houses_requiring_religion) == 0x435c &&
    offsetof(PharaohScenarioPlayerRuntime, food_known) == 0x298c &&
    offsetof(PharaohScenarioPlayerRuntime, resource_known) == 0x2995 &&
    offsetof(PharaohScenarioPlayerRuntime, granary_food_totals) == 0x483c,
    "house demand counters keep the native offsets");

/* Complete C translation of Pharaoh.exe 0x00454D70, in the native store order. */
void pharaoh_city_houses_reset_demands(PharaohScenarioPlayerRuntime *player)
{
    int32_t i;
    for (i = 0; i < 4; ++i) player->unused_demand_counters[i][0] = 0;
    player->houses_missing_water = 0;
    player->houses_missing_well = 0;
    player->houses_missing_more_entertainment = 0;
    player->houses_missing_entertainment = 0;
    player->houses_missing_more_education = 0;
    player->houses_missing_education = 0;
    player->houses_missing_religion = 0;
    player->houses_missing_second_religion = 0;
    player->houses_missing_third_religion = 0;
    player->unused_house_demand = 0;
    player->houses_missing_dentist = 0;
    player->houses_missing_courthouse = 0;
    player->houses_missing_health = 0;
    player->houses_missing_more_health = 0;
    player->houses_missing_food = 0;
    player->houses_requiring_school = 0;
    player->houses_requiring_library = 0;
    player->houses_requiring_dentist = 0;
    player->houses_requiring_courthouse = 0;
    player->houses_requiring_health = 0;
    player->houses_requiring_religion = 0;
    player->houses_missing_any_courthouse = 0;
    player->houses_requiring_more_courthouse = 0;
}

/* Complete C translation of Pharaoh.exe 0x00405170. */
int32_t pharaoh_submenu_item_count(const int32_t rows[][30], int32_t row)
{
    int32_t index;
    for (index = 0; index < 30; ++index)
        if (rows[row][index] < 1) return index;
    return 30;
}

/* Complete C translation of Pharaoh.exe 0x004F5020. */
int32_t pharaoh_native_three_nonzero_count_004f5020(
    const int32_t values[3])
{
    int32_t index, count = 0;
    for (index = 0; index < 3; ++index) if (values[index] != 0) ++count;
    return count;
}

/* Complete full-width translation of Pharaoh.exe 0x004C5190. */
uint32_t pharaoh_native_player_milestone_code_004c5190(
    int16_t first, int16_t second, int16_t third)
{
    uint32_t result = first > 0;
    if (second > 0) result -= 2u;
    if (third > 0) result -= 1u;
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004C5240. */
int32_t pharaoh_gods_ra_adjust_value(int32_t value,
    int16_t first, int16_t second, int16_t third)
{
    const uint32_t raw_code =
        pharaoh_native_player_milestone_code_004c5190(first, second, third);
    const int32_t code = (int32_t)raw_code;
    if (value == 0) return 0;
    if (code == 1) {
        if (value == 25) return 40;
        if (value == 15) return 25;
        return value < 15 ? 15 : value;
    }
    if (code > 1) {
        if (value == 25 || value == 15) return 40;
        return value < 15 ? 25 : value;
    }
    if (raw_code == UINT32_MAX) {
        if (value == 40) return 25;
        if (value == 25) return 15;
        if (value == 15) return 0;
        return value;
    }
    if (code >= -1) return value;
    if (value == 40) return 15;
    if (value == 25 || value == 15) return 0;
    return value;
}

/* Complete C translation of Pharaoh.exe 0x004B32A0. */
void pharaoh_native_large_tables_clear_004b32a0(
    uint32_t first[125000], uint32_t second[500])
{
    int32_t index;
    for (index = 0; index < 125000; ++index) first[index] = 0;
    for (index = 0; index < 500; ++index) second[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x0046A080. */
void pharaoh_native_ten_dwords_clear_0046a080(uint32_t values[10])
{
    int32_t index;
    for (index = 0; index < 10; ++index) values[index] = 0;
}

/* Complete C translation of Pharaoh.exe 0x004851B0. */
int32_t pharaoh_native_undo_contains_004851b0(
    int32_t id, int32_t undo_ready, int32_t mode,
    int32_t count, const int16_t values[525])
{
    int32_t index;
    if (id <= 0 || undo_ready != 1 || mode != 1 || count <= 0) return 0;
    for (index = 0; index < 525; ++index)
        if (values[index] == id) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00407340. */
int32_t pharaoh_native_empire_free_slot_00407340(uint8_t *records)
{
    int32_t index;
    for (index = 1; index <= 19; ++index, records += 0x144) {
        if (records[0] < 2) records[1] = 0;
        if (records[1] == 0) return index;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x00442500. */
void pharaoh_native_empire_hit_index_update_00442500(
    const uint8_t *in_use, int32_t stride, int32_t *index)
{
    *index = 0;
    while (*index < 200 && in_use[*index * stride] >= 2) ++*index;
    if (*index > 199) *index = 199;
}

/* Complete C translation of Pharaoh.exe 0x004D5EF0. */
int32_t pharaoh_native_metric_select_004d5ef0(
    int32_t key, const int32_t values[6])
{
    switch (key) {
    case 1: return values[0]; case 2: return values[1];
    case 3: return values[2]; case 4: return values[3];
    case 7: return values[4]; case 10: return values[5];
    default: return 10;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA880. */
int32_t pharaoh_native_scenario_state_004ea880(
    uint8_t first_flag, uint8_t second_flag,
    int32_t housing_goal_enabled, int32_t housing_goal_value)
{
    if (first_flag == 0) {
        if (second_flag == 0) return 1;
        if (housing_goal_enabled != 0 && housing_goal_value > 0) return 3;
    }
    return second_flag == 0 ? 1 : 2;
}
