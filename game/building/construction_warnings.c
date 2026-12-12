#include "pharaoh/building/construction_warnings.h"
#include "pharaoh/map/terrain_flags.h"

enum { RESOURCE_NONE = 0 };

typedef struct WarningRule {
    int32_t tool, industry_input, stored_product, stored_input;
    int32_t produced_input, imported_input;
    int32_t missing_message, producer_message;
    int32_t import_disabled_message, no_route_message;
} WarningRule;

static void check_warning(PharaohConstructionWarningState *state,
    int32_t tool, const WarningRule *rule)
{
    int16_t trade;
    if (state->editor_active == 1u || tool != rule->tool ||
        state->industry_active[rule->industry_input] > 0) return;
    if (state->stored[rule->stored_product] > 0 ||
        (rule->stored_input != RESOURCE_NONE &&
         state->stored[rule->stored_input] > 0)) return;
    state->show_warning(state->user_data, rule->missing_message, 0, 0);
    if (state->can_produce(state->user_data, rule->produced_input) != 0) {
        state->show_warning(state->user_data, rule->producer_message, 0, 0);
        return;
    }
    if (state->can_import(state->user_data, rule->imported_input) != 0) {
        trade = state->trade_status[rule->imported_input];
        if (trade == 1 || trade == 3) return;
        state->show_warning(state->user_data,
            rule->import_disabled_message, 0, 0);
        return;
    }
    state->show_warning(state->user_data, rule->no_route_message, 0, 0);
}

/* Complete C translation of Pharaoh.exe 0x004E2D30. */
void pharaoh_warning_workers(
    PharaohConstructionWarningState *state, int32_t tool)
{
    if (state->editor_active != 1u && tool != 0x5c &&
        state->warning_shown == 0 &&
        state->building_required_workers[tool] > 0 &&
        state->workers_unemployed > 9) {
        state->show_warning(state->user_data, 0x11, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2D80. */
void pharaoh_warning_unemployment(PharaohConstructionWarningState *state)
{
    if (state->editor_active != 1u &&
        (state->scenario_mode != 0 || state->mission_id != 0) &&
        state->population > 299 && state->unemployment_percentage > 10) {
        state->show_warning(state->user_data, 0x5c, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2DD0. */
void pharaoh_warning_labor_need(PharaohConstructionWarningState *state)
{
    if (state->editor_active != 1u && state->population > 299 &&
        state->labor_available <= state->labor_needed / 2) {
        state->show_warning(state->user_data, 0x5d, 0, 0);
    }
}

static void check_missing_building(PharaohConstructionWarningState *state,
    int32_t tool, int32_t required_tool, int32_t count, int32_t message)
{
    if (state->editor_active != 1u && state->warning_shown == 0 &&
        tool == required_tool && count < 1) {
        state->show_warning(state->user_data, message, 0, 0);
    }
}

/* Complete C translations of Pharaoh.exe 0x004E3100, 0x004E3140,
 * 0x004E3180, 0x004E31C0, 0x004E3200 and 0x004E3240. */
void pharaoh_warning_granary(PharaohConstructionWarningState *state,
    int32_t tool)
{
    check_missing_building(state, tool, 0x47, state->granary_count, 0x13);
}

void pharaoh_warning_booth(PharaohConstructionWarningState *state,
    int32_t tool)
{
    check_missing_building(state, tool, 0x1f, state->booth_count, 0x2c);
}

void pharaoh_warning_bandstand(PharaohConstructionWarningState *state,
    int32_t tool)
{
    check_missing_building(state, tool, 0x1e, state->bandstand_count, 0x2d);
}

void pharaoh_warning_pavilion(PharaohConstructionWarningState *state,
    int32_t tool)
{
    check_missing_building(state, tool, 0x21, state->pavilion_count, 0x2e);
}

void pharaoh_warning_fort(PharaohConstructionWarningState *state,
    int32_t tool)
{
    if (state->editor_active != 1u && state->warning_shown == 0 &&
        (tool == 0x28 || tool == 0x2c || tool == 0x2d) &&
        state->fort_count < 1) {
        state->show_warning(state->user_data, 0x2a, 0, 0);
    }
}

void pharaoh_warning_recruiter(PharaohConstructionWarningState *state,
    int32_t tool)
{
    check_missing_building(state, tool, 0x5f, state->recruiter_count, 0x2b);
}

/* Complete C translation of Pharaoh.exe 0x004E32E0. */
void pharaoh_warning_well(PharaohConstructionWarningState *state,
    int32_t tool, int32_t x, int32_t y)
{
    const int32_t tile = state->map_origin + y * 228 + x;
    if (state->editor_active != 1u && state->warning_shown == 0 &&
        tool == 0x5c && (state->terrain[tile] & TerrainFlagGroundwater) == 0) {
        state->show_warning(state->user_data, 0x26, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4E10. */
void pharaoh_warning_sandstone(PharaohConstructionWarningState *state,
    int32_t tool)
{
    if (state->editor_active == 1u ||
        (tool != 0xd5 && tool != 0xde) ||
        state->industry_active[30] > 0 || state->stored[30] > 0) return;
    state->show_warning(state->user_data, 0xa4, 0, 0);
    if (state->can_produce(state->user_data, 30) != 0) {
        state->show_warning(state->user_data, 0xa5, 0, 0);
    } else if (state->can_import(state->user_data, 30) == 0) {
        state->show_warning(state->user_data, 0x1f, 0, 0);
    } else if (state->trade_status[30] != 1 &&
               state->trade_status[30] != 3) {
        state->show_warning(state->user_data, 0x20, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4ED0. */
void pharaoh_warning_ptolemaic(PharaohConstructionWarningState *state,
    int32_t tool)
{
    if (state->editor_active == 1u ||
        (tool != 0xe4 && tool != 0xe3 && tool != 0xe1)) return;
    if (state->stored[35] == 0) {
        state->show_warning(state->user_data, 0xf2, 0, 0);
        if (state->can_import(state->user_data, 35) == 0) {
            state->show_warning(state->user_data, 0x1f, 0, 0);
        } else if (state->trade_status[35] != 1 &&
                   state->trade_status[35] != 3) {
            state->show_warning(state->user_data, 0x20, 0, 0);
        }
    }
    if (tool == 0xe1) {
        if (state->industry_active[29] != 0 || state->stored[29] != 0) return;
        state->show_warning(state->user_data, 0xf1, 0, 0);
        if (state->can_import(state->user_data, 29) != 0) {
            if (state->trade_status[29] != 1 &&
                state->trade_status[29] != 3) {
                state->show_warning(state->user_data, 0x20, 0, 0);
            }
            return;
        }
    } else {
        if (tool != 0xe3) return;
        if (state->industry_active[26] != 0 || state->stored[26] != 0) return;
        state->show_warning(state->user_data, 0xf8, 0, 0);
        if (state->can_import(state->user_data, 26) != 0) {
            if (state->trade_status[26] != 1 &&
                state->trade_status[26] != 3) {
                state->show_warning(state->user_data, 0x20, 0, 0);
            }
            return;
        }
    }
    state->show_warning(state->user_data, 0x1f, 0, 0);
}

#define WARNING_FUNCTION(name, ...) \
    void pharaoh_warning_##name(PharaohConstructionWarningState *state, \
        int32_t tool) { static const WarningRule rule = { __VA_ARGS__ }; \
        check_warning(state, tool, &rule); }

/* Complete C translations of Pharaoh.exe 0x004E33A0, 0x004E3460,
 * 0x004E3520, 0x004E35E0, 0x004E36A0, 0x004E39D0, 0x004E3CF0 and
 * 0x004E4490 respectively. */
WARNING_FUNCTION(brewery, 0x6e, 14, 15, 14, 14, 14, 0x1b, 0x22, 0x20, 0x1f)
WARNING_FUNCTION(weaver, 0x6f, 16, 17, 16, 16, 16, 0x1c, 0x23, 0x20, 0x1f)
WARNING_FUNCTION(jeweler, 0x71, 18, 19, 18, 18, 18, 0x1e, 0x25, 0x20, 0x1f)
WARNING_FUNCTION(potter, 0x72, 11, 13, 11, 11, 11, 0x1d, 0x24, 0x20, 0x1f)
WARNING_FUNCTION(papyrus, 0xcb, 22, 23, 22, 22, 22, 0x50, 0x51, 0x20, 0x1f)
WARNING_FUNCTION(paint, 0xe9, 32, 33, 32, 32, 32, 0x105, 0x106, 0x107, 0x108)
WARNING_FUNCTION(cattle, 0xc2, 1, 9, RESOURCE_NONE, 1, 9, 0x52, 0x53, 0x20, 0x1f)
WARNING_FUNCTION(carpenters, 0xb1, 20, 20, RESOURCE_NONE, 20, 20, 0x8f, 0x90, 0x20, 0x1f)

#undef WARNING_FUNCTION
