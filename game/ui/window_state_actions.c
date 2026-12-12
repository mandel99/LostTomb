#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/ui/menu_mode_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/ui/generic_button_focus.h"
#include <stddef.h>

#include "pharaoh/core/static_objects.h"
#include "pharaoh/core/percentage_scale.h"

/* Complete C translation of Pharaoh.exe 0x00402BB0. */
void pharaoh_editor_menu_exit(
    uint8_t *current_window, uint8_t *redraw_requested)
{
    *current_window = WindowFrontMenu;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x004062F0. */
void pharaoh_building_info_show_orders(
    int32_t *orders_active, uint8_t *redraw_requested)
{
    *orders_active = 1;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0041D3D0. */
void pharaoh_window_cheat_input_show(int32_t *return_pressed,
    uint32_t *return_window, uint8_t *current_window)
{
    *return_pressed = 0;
    *return_window = *current_window;
    *current_window = WindowCheatInput;
}

/* Complete C translation of Pharaoh.exe 0x00426B00. */
void pharaoh_city_ratings_store_culture_lowest(
    int32_t *culture_explanation, int32_t culture_lowest)
{
    *culture_explanation = culture_lowest;
}

/* Complete C translation of Pharaoh.exe 0x00448CF0. */
void pharaoh_event_editor_back(uint8_t return_window,
    uint8_t *current_window, uint8_t *redraw_requested)
{
    *redraw_requested = 1;
    *current_window = return_window;
}

/* Complete C translation of Pharaoh.exe 0x004260D0. */
void pharaoh_menu_bar_clear(const PharaohMenuBarState *c)
{
    *c->hovered_item=0;
    *c->selected_header=0;
    *c->active_header=NULL;
    *c->refresh_mode=1;
    *c->redraw_requested=1;
}

/* Complete C translation of Pharaoh.exe 0x00485200. */
void pharaoh_game_undo_finish_build(uint32_t placement_cursor,
    uint32_t *undo_cursor, int32_t *undo_ticks,
    int32_t *undo_ready, uint8_t *redraw_requested)
{
    *undo_ready = 1;
    *undo_ticks = 500;
    *undo_cursor = placement_cursor;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x004CA980. */
void pharaoh_tooltip_invalidate(int32_t current_tick,
    int32_t *tooltip_id, int32_t *tooltip_tick)
{
    *tooltip_id = 0;
    *tooltip_tick = current_tick;
}

/* Complete C translation of Pharaoh.exe 0x00406190. */
void pharaoh_build_sidebar_hover_update(int32_t mouse_x, int32_t mouse_y,
    int32_t left, int32_t top, int32_t right, int32_t bottom,
    int32_t *hovered)
{
    *hovered = mouse_x >= left && mouse_x < right &&
        mouse_y >= top && mouse_y < bottom;
}

/* Complete C translation of Pharaoh.exe 0x00521060. */
void pharaoh_window_advisors_draw_foreground(
    int32_t *foreground_state, uint8_t *redraw_requested)
{
    if (*foreground_state < 6) {
        *foreground_state = 6;
        *redraw_requested = 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00403320. */
void pharaoh_settings_change_game_speed(uint32_t button_parameter,
    uint32_t editor_mode, int32_t *game_speed,
    uint8_t *redraw_requested)
{
    if (editor_mode == EditorModeMapEditor) return;
    if (button_parameter == 1u) *game_speed -= 10;
    else if (button_parameter == 0u) *game_speed += 10;
    if (*game_speed < 10) *game_speed = 10;
    if (*game_speed > 100) *game_speed = 100;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00416BA0. */
void pharaoh_hotkey_change_game_speed(uint32_t down,
    uint8_t current_window, uint32_t *button_parameter, uint32_t editor_mode,
    int32_t *game_speed, uint8_t *redraw_requested)
{
    if (current_window == WindowCity) {
        *button_parameter = down;
        pharaoh_settings_change_game_speed(down, editor_mode, game_speed,
            redraw_requested);
    }
}

static uint32_t select_warship(PharaohCityShipSelectionState *state,
    int32_t walker_id)
{
    state->selected_warship_id = walker_id;
    state->selected_warship_active = 1;
    state->redraw_requested = 1;
    state->current_window = WindowWarshipCommand;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B6D0. */
uint32_t pharaoh_city_select_warship(
    PharaohCityShipSelectionState *state)
{
    int32_t head_index;
    int32_t walker_id;

    if ((state->current_window == WindowCity &&
         state->editor_construction_tool != 0) ||
        state->selected_grid == 0) {
        return 0;
    }
    head_index = state->cursor_x + state->cursor_y * 228 +
        state->grid_start;
    walker_id = pharaoh_walker_find_linked_type_78(state->walkers,
        state->walker_heads, head_index);
    if (walker_id > 0 && state->walkers[walker_id].request_event_id >= 0) {
        return select_warship(state, walker_id);
    }
    for (int32_t i = 0; i < 8; ++i) {
        walker_id = pharaoh_walker_find_linked_type_78(state->walkers,
            state->walker_heads, head_index + state->direction_deltas[i]);
        if (walker_id > 0 &&
            state->walkers[walker_id].request_event_id < 0) {
            return select_warship(state, walker_id);
        }
    }
    return 0;
}

static uint32_t select_transport(PharaohCityShipSelectionState *state,
    int32_t walker_id)
{
    state->selected_transport_id = walker_id;
    state->selected_transport_active = 1;
    state->redraw_requested = 1;
    state->current_window = WindowTransportCommand;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B790. */
uint32_t pharaoh_city_select_transport(
    PharaohCityShipSelectionState *state)
{
    int32_t head_index;
    int32_t walker_id;

    if ((state->current_window == WindowCity &&
         state->editor_construction_tool != 0) ||
        state->selected_grid == 0) {
        return 0;
    }
    head_index = state->cursor_x + state->cursor_y * 228 +
        state->grid_start;
    walker_id = pharaoh_walker_find_linked_type_77(state->walkers,
        state->walker_heads, head_index);
    if (walker_id > 0) return select_transport(state, walker_id);
    for (int32_t i = 0; i < 8; ++i) {
        walker_id = pharaoh_walker_find_linked_type_77(state->walkers,
            state->walker_heads, head_index + state->direction_deltas[i]);
        if (walker_id > 0) return select_transport(state, walker_id);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00409E40. */
uint32_t pharaoh_overlay_menu_handle_submenu(
    PharaohOverlaySubmenuState *state)
{
    if (state->focused_formation == 0 && state->focused_walker == 0) {
        if ((int32_t)((uint32_t)state->current_tick -
            (uint32_t)state->last_focus_tick) > 500) {
            state->submenu_open = 0;
            state->submenu_count = 0;
        }
        return 0;
    }
    state->last_focus_tick = state->current_tick;
    if (state->focused_formation != 0) {
        state->submenu_index = state->focused_formation - 1;
        state->submenu_open = state->submenu_ids[state->focused_formation];
        state->submenu_count = pharaoh_submenu_item_count(
            state->submenu_rows, state->submenu_open);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00406B40. */
void pharaoh_transport_ship_button(PharaohTransportShipButtonState *state)
{
    PharaohWalkerQueryRecord *walker;
    int32_t percentage;

    const int32_t transport_id = *state->transport_id;

    *state->selected_transport_id = (uint32_t)transport_id;
    if (transport_id <= 0 || *state->input_locked != 0u) return;
    walker = &state->walkers[transport_id];
    percentage = pharaoh_scale_value_to_percent(walker->hit_points,
        walker->maximum_hit_points).value;
    if ((walker->action_state == TransportShipActionSailingToDock ||
         walker->action_state == TransportShipActionDocked) &&
        percentage <= 15) return;
    if (*state->button_parameter == 3u &&
        (walker->action_state == TransportShipActionSailingToDock ||
         walker->action_state == TransportShipActionDocked ||
         percentage == 100)) return;
    switch (*state->button_parameter) {
        case 0:
            walker->action_state = TransportShipActionHoldingPosition;
            *state->selected_transport_active = 1;
            *state->current_window = WindowTransportCommand;
            *state->redraw_requested = 1;
            break;
        case 1:
            walker->action_state = TransportShipActionEvading;
            walker->wait_ticks = 75;
            walker->transport_order_15c = 16;
            *state->selected_transport_active = 0;
            *state->current_window = WindowCity;
            *state->redraw_requested = 1;
            break;
        case 2:
            walker->action_state = (uint8_t)(TransportShipActionSailingToLegion +
                (walker->transport_state_130 != 0u));
            *state->selected_transport_active = 1;
            *state->current_window = WindowTransportCommand;
            *state->redraw_requested = 1;
            break;
        case 3:
            *state->selected_transport_active = 0;
            state->assign_building(state->callback_context,
                transport_id);
            *state->current_window = WindowTransportCommand;
            *state->redraw_requested = 1;
            break;
        default:
            break;
    }
}

/* Complete C translation of Pharaoh.exe 0x00406E80. */
void pharaoh_transport_ship_return_button(
    PharaohTransportShipButtonState *state,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int16_t *slot_walkers, int32_t selected_walker_id,
    PharaohBuildingTileResolver resolve_tile, void *resolve_context)
{
    PharaohWalkerQueryRecord *walker;
    int32_t percentage;

    const int32_t transport_id = *state->transport_id;

    *state->selected_transport_id = (uint32_t)transport_id;
    if (transport_id <= 0) return;
    walker = &state->walkers[transport_id];
    percentage = pharaoh_scale_value_to_percent(walker->hit_points,
        walker->maximum_hit_points).value;
    if ((walker->action_state == TransportShipActionSailingToDock ||
         walker->action_state == TransportShipActionDocked) &&
        percentage <= 15) return;
    if (*state->button_parameter == 4u) {
        int16_t destination_x;
        int16_t destination_y;
        const int32_t building_id = walker->building_id;

        if (pharaoh_ship_is_docked(state->walkers, buildings,
            transport_id)) return;
        /* The native callback reloads buttonParameter after the query. */
        if (*state->button_parameter == 4u) {
            walker->action_state = TransportShipActionMoving;
            *state->selected_transport_active = 0;
            resolve_tile(resolve_context, buildings[building_id].x,
                buildings[building_id].y, buildings[building_id].size,
                &destination_x, &destination_y);
            walker->source_x = walker->x;
            walker->source_y = walker->y;
            walker->destination_x = destination_x;
            walker->destination_y = destination_y;
            pharaoh_walker_detach_slot_link(state->walkers, slot_walkers,
                selected_walker_id);
        }
    }
    *state->current_window = WindowCity;
    *state->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00406250. left_edges is the native
   block 0x00F53DBC: cell 1 tests F53DC4 ([2]), cell 2 F53DC0, cell 3 F53DBC. */
void pharaoh_top_menu_hover_index(int32_t mouse_x, int32_t mouse_y,
    const int32_t left_edges[3], int32_t *hovered)
{
    int32_t index;
    *hovered = 0;
    if (mouse_y <= 3 || mouse_y >= 18) return;
    for (index = 0; index < 3; ++index) {
        const int32_t edge = left_edges[2 - index];
        if (mouse_x > edge && mouse_x < edge + 128)
            *hovered = index + 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0040C760. */
void pharaoh_trade_advisor_scroll(uint32_t button_parameter,
    int32_t item_count, int32_t *first_visible, uint8_t *redraw_requested)
{
    if (button_parameter == 0u) {
        if (--*first_visible < 1) *first_visible = 1;
    } else {
        ++*first_visible;
        if (*first_visible + 13 > item_count)
            *first_visible = item_count - 13;
    }
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00416B10. */
void pharaoh_window_sample_map_value(
    PharaohMapSampleState *state, int32_t sample_index)
{
    if (state->current_window == WindowLegionCommand || state->current_window == WindowFortLegionCommand ||
        state->current_window == WindowTransportCommand || state->current_window == WindowWarshipCommand)
        state->current_window = WindowCity;
    else if (state->current_window != WindowCity) return;
    if (sample_index >= 0 && sample_index < 5) {
        const int32_t offset = state->view_y / 2 +
            (state->view_x / 2 + state->map_base_y) * 231 +
            state->map_base_x;
        state->sampled_values[sample_index * 2] = state->map_values[offset];
    }
}

/* Complete C translation of Pharaoh.exe 0x00426090. */
void pharaoh_menu_bar_close(const PharaohMenuBarState *c)
{
    *c->current_window=(uint8_t)*c->return_window;
    *c->flag_de1=2;
    *c->flag_de0=1;
    *c->hovered_item=0;
    *c->selected_header=0;
    *c->active_header=NULL;
    *c->refresh_mode=1;
    *c->redraw_requested=1;
}

/* Complete C translation of Pharaoh.exe 0x00426030. */
int32_t pharaoh_menu_bar_select(const PharaohMenuBarState *c,
    const PharaohMenuBarFocusRecord *headers)
{
    if(*c->left_pressed==0 || *c->hovered_header<1) return 0;
    *c->hovered_item=0;
    *c->return_window=*c->current_window;
    *c->current_window=WindowCityTopMenu;
    const uint32_t offset_bits=(*c->selected_header-1u)*16u;
    const int64_t offset=offset_bits<=INT32_MAX?(int64_t)offset_bits:
        (int64_t)offset_bits-INT64_C(0x100000000);
    *c->active_header=headers+(ptrdiff_t)(offset/16);
    *c->refresh_mode=1;
    *c->redraw_requested=1;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004264D0. */
void pharaoh_popup_window_open(PharaohPopupWindowState *state,
    uint32_t key, void (*callback)(void), uint32_t mode)
{
    state->previous_window = state->current_window;
    state->popup_y = state->origin_y + 0x50;
    state->popup_x = state->origin_x + 0x50;
    state->current_window = WindowPopup;
    state->popup_flag = 0;
    state->callback = callback;
    state->callback_uses_context = 0;
    state->callback_context = 0;
    state->key = key;
    state->mode = mode;
    state->redraw_requested = 1;
}

void pharaoh_popup_window_open_context(PharaohPopupWindowState *state,
    uint32_t key,void (*callback)(const void *),const void *context,uint32_t mode)
{
    pharaoh_popup_window_open(state,key,0,mode);
    state->context_callback=callback;
    state->callback_context=context;
    state->callback_uses_context=1;
}

void pharaoh_popup_window_invoke_callback(const PharaohPopupWindowState *state)
{
    if (state->callback_uses_context)
        state->context_callback(state->callback_context);
    else state->callback();
}

/* Complete C translation of Pharaoh.exe 0x00426590. */
void PopUpValidationConfirm(PharaohPopupWindowState *state)
{
    state->popup_flag = 1;
    pharaoh_popup_window_invoke_callback(state);
    state->redraw_requested = 1;
    state->current_window = (uint8_t)state->previous_window;
}

/* Complete C translation of Pharaoh.exe 0x004265B0. */
void PopUpValidationCancel(PharaohPopupWindowState *state)
{
    state->popup_flag = 0;
    pharaoh_popup_window_invoke_callback(state);
    state->redraw_requested = 1;
    state->current_window = (uint8_t)state->previous_window;
}

/* Complete C translation of Pharaoh.exe 0x0040A6C0. */
void pharaoh_labor_advisor_open_priority(const int32_t *category_records,
    int32_t button_parameter, int32_t *selected_category, int32_t *priority_limit,
    uint8_t *current_window, uint8_t *redraw_requested)
{
    int32_t used = 0;
    *selected_category = button_parameter;
    for (int32_t i = 0; i < PHARAOH_LABOR_CATEGORIES; ++i)
        if (category_records[i * PHARAOH_LABOR_CATEGORY_STRIDE] > 0) ++used;
    *priority_limit = used;
    if (used < 9 && category_records[button_parameter * PHARAOH_LABOR_CATEGORY_STRIDE] == 0)
        *priority_limit = used + 1;
    *current_window = WindowLaborPriority;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A260. */
void pharaoh_finance_advisor_change_tax(int32_t button_parameter, int32_t *tax_rate,
    void (*estimate_taxes)(void *), const PharaohLaborActionOperations *operations,
    uint8_t *redraw_requested)
{
    if (button_parameter == 1) --*tax_rate;
    else if (button_parameter == 0) ++*tax_rate;
    if (*tax_rate < 0) *tax_rate = 0;
    else if (*tax_rate > 25) *tax_rate = 25;
    estimate_taxes(operations->user_data);
    operations->finance_totals(operations->user_data);
    operations->finance_tribute(operations->user_data);
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A1D0. */
void pharaoh_labor_advisor_change_wages(int32_t button_parameter, int32_t *wage_rate,
    const PharaohLaborActionOperations *operations, uint8_t *redraw_requested)
{
    if (button_parameter == 1) --*wage_rate;
    else if (button_parameter == 0) ++*wage_rate;
    if (*wage_rate < 0) *wage_rate = 0;
    else if (*wage_rate > 100) *wage_rate = 100;
    operations->estimate_wages(operations->user_data);
    operations->finance_totals(operations->user_data);
    operations->finance_tribute(operations->user_data);
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040A730. */
void pharaoh_labor_advisor_set_priority(int32_t *category_records,
    int32_t button_parameter, int32_t selected_category, int32_t order[9],
    const PharaohLaborActionOperations *operations, uint8_t *current_window,
    uint8_t *redraw_requested)
{
#define PRIORITY(i) category_records[(i) * PHARAOH_LABOR_CATEGORY_STRIDE]
    int32_t direction;
    const int32_t old = PRIORITY(selected_category);
    *current_window = WindowAdvisors;
    *redraw_requested = 1;
    if (old == button_parameter) return;
    if (old == 0 && button_parameter != 0) direction = 1;
    else if (old != 0 && button_parameter == 0) direction = -1;
    else direction = old >= button_parameter ? 1 : -1;
    PRIORITY(selected_category) = button_parameter;
    for (int32_t i = 0; i < 9; ++i) order[i] = i;
    for (int32_t pass = 0; pass < 9; ++pass) {
        for (int32_t i = 1; i < 9; ++i) {
            const int32_t current = order[i], previous = order[i - 1];
            const int32_t current_priority = PRIORITY(current);
            if (current_priority == 0) continue;
            const int32_t previous_priority = PRIORITY(previous);
            int32_t swap = previous_priority == 0 || previous_priority > current_priority;
            if (previous_priority == current_priority)
                swap = (selected_category == current && direction == 1) ||
                    (selected_category == previous && direction == -1);
            if (swap) {
                order[i - 1] = current;
                order[i] = previous;
            }
        }
    }
    for (int32_t i = 0; i < 9; ++i)
        if (PRIORITY(order[i]) != 0) PRIORITY(order[i]) = i + 1;
#undef PRIORITY
    operations->allocate_categories(operations->user_data);
    operations->rebuild_shares(operations->user_data);
    operations->no_operation(operations->user_data);
    operations->no_operation(operations->user_data);
    operations->assign_buildings(operations->user_data);
}

/* Request page dialog actions: complete C translations of the native bodies named
   at each function. PLAYER() names a field of the current player record. */
#define PLAYER(f) (((PharaohScenarioPlayerRuntime *)(void *)c->player)->f)
static int32_t req_add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
void pharaoh_request_open_donate(const PharaohRequestDialogContext *c)
{
    *c->current_window = WindowDonate;
    if (PLAYER(donation_amount) > PLAYER(personal_savings)) PLAYER(donation_amount) = PLAYER(personal_savings);
    *c->redraw_requested = 1;
}
void pharaoh_request_open_salary(const PharaohRequestDialogContext *c)
{
    if (PLAYER(salary_enabled) == 0) return;
    if (c->button_parameter == 0) { *c->current_window = WindowSalary; *c->redraw_requested = 1; return; }
    if (c->title_panel != NULL) c->title_panel(c->user_data);
    *c->current_window = WindowSalaryFromInfo;
    *c->redraw_requested = 1;
}
void pharaoh_request_open_gift(const PharaohRequestDialogContext *c)
{
    *c->current_window = WindowGift;
    if (PLAYER(gift_choice) == 2 && PLAYER(gift_cost[2]) > PLAYER(personal_savings)) PLAYER(gift_choice) = 1;
    if (PLAYER(gift_choice) == 1 && PLAYER(gift_cost[1]) > PLAYER(personal_savings)) PLAYER(gift_choice) = 0;
    *c->redraw_requested = 1;
}
void pharaoh_request_salary_back(const PharaohRequestDialogContext *c)
{
    if (*c->current_window == WindowSalary) *c->current_window = WindowAdvisors;
    else if (*c->current_window == WindowSalaryFromInfo) *c->current_window = WindowBuildingInfo;
    *c->redraw_requested = 1;
}
void pharaoh_request_set_salary(const PharaohRequestDialogContext *c)
{
    if (PLAYER(countdown_value) > 0) return;
    PLAYER(rank_clamped) = c->button_parameter;
    PLAYER(salary) = c->rate_values[c->button_parameter];
    c->estimate_salary(c->user_data);
    c->kingdom_explanation(c->user_data);
    *c->redraw_requested = 1;
    *c->current_window = *c->current_window == WindowSalary ? 7 : 9;
}
void pharaoh_request_donate(const PharaohRequestDialogContext *c)
{
    PLAYER(treasury) = req_add(PLAYER(treasury), PLAYER(donation_amount));
    PLAYER(carried_income_current_year) = (uint32_t)req_add((int32_t)PLAYER(carried_income_current_year), PLAYER(donation_amount));
    PLAYER(personal_savings) = (int32_t)((uint32_t)PLAYER(personal_savings) - (uint32_t)PLAYER(donation_amount));
    c->finance_totals(c->user_data);
    c->finance_tribute(c->user_data);
    *c->current_window = WindowAdvisors;
    *c->redraw_requested = 1;
}
void pharaoh_request_donation_amount(const PharaohRequestDialogContext *c)
{
    static const int32_t amounts[5] = {0, 500, 2000, 5000, 1000000};
    if (c->button_parameter >= 0 && c->button_parameter <= 4)
        PLAYER(donation_amount) = amounts[c->button_parameter];
    if (PLAYER(donation_amount) > PLAYER(personal_savings)) PLAYER(donation_amount) = PLAYER(personal_savings);
    if (PLAYER(donation_amount) < 0) PLAYER(donation_amount) = 0;
    *c->redraw_requested = 1;
}
void pharaoh_request_donation_step(const PharaohRequestDialogContext *c)
{
    if (c->button_parameter == 1) PLAYER(donation_amount) = req_add(PLAYER(donation_amount), -10);
    else if (c->button_parameter == 0) PLAYER(donation_amount) = req_add(PLAYER(donation_amount), 10);
    if (PLAYER(donation_amount) > PLAYER(personal_savings)) PLAYER(donation_amount) = PLAYER(personal_savings);
    if (PLAYER(donation_amount) < 0) PLAYER(donation_amount) = 0;
    *c->redraw_requested = 1;
}
void pharaoh_request_select_gift(const PharaohRequestDialogContext *c)
{
    const int32_t p = c->button_parameter;
    if (p >= 1 && p <= 3 && PLAYER(gift_cost[p - 1]) > PLAYER(personal_savings)) return;
    PLAYER(gift_choice) = req_add(p, -1);
    *c->redraw_requested = 1;
}
void pharaoh_request_send_gift(const PharaohRequestDialogContext *c)
{
    if (PLAYER(gift_cost[0]) > PLAYER(personal_savings)) return;
    pharaoh_request_apply_gift(c);
    *c->current_window = WindowAdvisors;
    *c->redraw_requested = 1;
}
void pharaoh_request_apply_gift(const PharaohRequestDialogContext *c)
{
    const int32_t gift = PLAYER(gift_choice);
    const int32_t cost = gift == 0 ? PLAYER(gift_cost[0]) : gift == 1 ? PLAYER(gift_cost[1]) :
        PLAYER(gift_cost[2]);
    if (cost > PLAYER(personal_savings)) return;
    /* 0x004E96C0 by gifts already sent this year (+0x4560, set to sent+1) and size. */
    static const int8_t bonus[4][3] = {{3, 5, 10}, {1, 3, 5}, {0, 1, 3}, {0, 0, 1}};
    const int32_t sent = PLAYER(gift_count);
    const int32_t row = sent <= 0 ? 0 : sent;
    if (row <= 3) {
        PLAYER(gift_count) = row + 1;
        if (gift >= 0 && gift <= 2) pharaoh_city_ratings_change_kingdom(c->kingdom_rating, bonus[row][gift]);
    }
    PLAYER(gift_sent) = 0;
    if (gift >= 0 && gift <= 2) PLAYER(gift_name_index[gift]) = req_add(PLAYER(gift_name_index[gift]), 1);
    for (int32_t i = 0; i < 3; ++i) if (PLAYER(gift_name_index[i]) >= 4) PLAYER(gift_name_index[i]) = 0;
    PLAYER(personal_savings) = (int32_t)((uint32_t)PLAYER(personal_savings) - (uint32_t)cost);
}
void pharaoh_request_dialog_back(const PharaohRequestDialogContext *c)
{
    *c->current_window = WindowAdvisors;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040CF20: an unfinished monument
   (progress below 100) centres the city view on it. The player's monument
   list is +0x473C; the building type selects the progress check. */
void pharaoh_monument_advisor_goto(const PharaohMonumentGotoContext *c)
{
    int32_t building, type, grid_offset, progress = 0;
    int16_t word;
    PharaohPyramidProgressReport report;
    building = ((const PharaohScenarioPlayerRuntime *)(const void *)c->player)->monument_building_ids[c->button_parameter];
    const PharaohBuildingTypeRecord *const b =
        (const PharaohBuildingTypeRecord *)(const void *)c->buildings + building;
    type = b->building_type;
    void *const u = c->user_data;
    switch (type) {
    case 183: c->pyramid_report(u, building, (uint8_t *)&report); progress = report.percent; break;
    case 207: case 208: progress = b->pyramid_work_phase; break;
    case 210: word = ((const PharaohScenarioPlayerRuntime *)(const void *)c->player)->sphinx_stage; progress = word >= 16 ? 100 : 0; break;
    case 213: progress = c->sun_temple_progress(u, building, 0); break;
    case 222: progress = c->mausoleum_progress(u, building, 0); break;
    case 225: progress = c->library_progress(u, building, 0); break;
    case 227: progress = c->caesareum_progress(u, building, 0); break;
    case 228: progress = c->lighthouse_progress(u, building, 0); break;
    case 229: progress = c->small_tomb_progress(u, building, 0); break;
    case 230: progress = c->abu_simbel_progress(u, building, 0); break;
    case 234: progress = c->medium_tomb_progress(u, building, 0); break;
    case 235: progress = c->large_tomb_progress(u, building, 0); break;
    case 236: progress = c->grand_tomb_progress(u, building, 0); break;
    default: return;
    }
    if (progress >= 100) return;
    grid_offset = b->grid_offset;
    c->focus_tile(u, grid_offset);
    *c->current_window = WindowCity;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040ACE0: the selected rating. */
void pharaoh_ratings_advisor_select(uint8_t *player, int32_t button_parameter,
    uint8_t *redraw_requested)
{
    *redraw_requested = 1;
    ((PharaohScenarioPlayerRuntime *)(void *)player)->selected_rating = button_parameter;
}
/* Complete C translation of Pharaoh.exe 0x00559860: the resource list filter byte. */
void pharaoh_resource_advisor_toggle_filter(uint8_t *player, uint8_t *redraw_requested)
{
    *redraw_requested = 1;
    PharaohScenarioPlayerRuntime *const record = (PharaohScenarioPlayerRuntime *)(void *)player;
    record->resource_list_filter = (uint8_t)(record->resource_list_filter == 0);
}

void pharaoh_festival_select_god(const PharaohFestivalDialogContext *c)
{
    if (c->gods_enabled[c->button_parameter] != 0) PLAYER(festival_god_choice) = c->button_parameter;
    *c->redraw_requested = 1;
}
void pharaoh_festival_select_size(const PharaohFestivalDialogContext *c)
{
    if (PLAYER(treasury) <= -5000) return;
    if (PLAYER(festival_grand_unavailable) != 0 && c->button_parameter == 3) return; /* grand unavailable */
    if (PLAYER(festival_square_x) == -1 || PLAYER(festival_square_y) == -1) return; /* festival square */
    PLAYER(festival_size_choice) = c->button_parameter;
    *c->festival_cost_step = c->button_parameter * 10;
    *c->redraw_requested = 1;
}
void pharaoh_festival_hold(const PharaohFestivalDialogContext *c)
{
    if (PLAYER(treasury) <= -5000) return;
    const int32_t size = PLAYER(festival_size_choice);
    PLAYER(festival_god) = PLAYER(festival_god_choice);
    PLAYER(festival_size) = size;
    PLAYER(festival_months_left) = size == 1 ? 2 : size == 2 ? 3 : 4;
    if (PLAYER(festival_wait_a) == 0) PLAYER(festival_wait_a) = 12;
    else if (PLAYER(festival_wait_b) == 0) PLAYER(festival_wait_b) = 12;
    else PLAYER(festival_months_left) += PLAYER(festival_wait_a);
    const int32_t cost = size == 1 ? PLAYER(festival_small_cost) : size == 2 ? PLAYER(festival_large_cost) : PLAYER(festival_grand_cost);
    PLAYER(treasury) -= cost;
    PLAYER(special_expenses_current_year) += (uint32_t)cost;
    if (size == 3 && c->withdraw_city != NULL)
        c->withdraw_city(c->user_data, c->current_player, 0x0f, PLAYER(festival_grand_beer));
    *c->current_window = (uint8_t)(c->secondary_parameter != 0 ? WindowBuildingInfo : WindowAdvisors);
    *c->redraw_requested = 1;
}
void pharaoh_festival_back(const PharaohFestivalDialogContext *c)
{
    *c->redraw_requested = 1;
    *c->current_window = (uint8_t)(c->secondary_parameter != 0 ? WindowBuildingInfo : WindowAdvisors);
}

#define RESOURCE_SETTING(f) (((PharaohScenarioPlayerRuntime *)(void *)c->player)->f[c->resource])
void pharaoh_resource_settings_toggle_industry(const PharaohResourceSettingsActionContext *c)
{
    const int32_t i = c->resource == ResourceStraw ? 1 : c->resource;
    if (c->industry_total[i] > 0) RESOURCE_SETTING(resource_permissions) = (int16_t)(RESOURCE_SETTING(resource_permissions) == 0);
}
static void trade_amount_from_keep(const PharaohResourceSettingsActionContext *c)
{
    c->export_keep_update(c->user_data);
    RESOURCE_SETTING(trade_amount_hundreds) = (int16_t)(c->export_keep[c->resource] / 100);
}
static void trade_warning(const PharaohResourceSettingsActionContext *c, int32_t title, int32_t body)
{
    c->select_text(c->user_data, 5, title);
    c->select_text_secondary(c->user_data, 5, body);
    (void)c->message_box(c->user_data, *c->current_text, *c->secondary_text, 0);
}
void pharaoh_resource_settings_import(const PharaohResourceSettingsActionContext *c)
{
    if (!c->potential_import(c->user_data, c->resource)) {
        trade_warning(c, 0x70, 0x71);
        return;
    }
    if (!c->can_import(c->user_data, c->resource)) {
        trade_warning(c, 0x74, 0x76);
        return;
    }
    switch (RESOURCE_SETTING(trade_status)) {
    case 1: RESOURCE_SETTING(trade_status) = 0; break;
    case 3: RESOURCE_SETTING(trade_status) = 1; trade_amount_from_keep(c); break;
    case 0: case 2: case 4: RESOURCE_SETTING(trade_status) = 3; break;
    default: break;
    }
}
void pharaoh_resource_settings_export(const PharaohResourceSettingsActionContext *c)
{
    if (!c->potential_export(c->user_data, c->resource)) {
        trade_warning(c, 0x72, 0x73);
        return;
    }
    if (!c->can_export(c->user_data, c->resource)) {
        trade_warning(c, 0x74, 0x75);
        return;
    }
    switch (RESOURCE_SETTING(trade_status)) {
    case 2: RESOURCE_SETTING(trade_status) = 0; break;
    case 4: RESOURCE_SETTING(trade_status) = 2; trade_amount_from_keep(c); break;
    case 0: case 1: case 3: RESOURCE_SETTING(resource_stockpiled) = 0; RESOURCE_SETTING(trade_status) = 4; break;
    default: break;
    }
}
/* 0x00559C60: clamp to 0..limit; resources 10..30 use table 559CAC, others 15000. */
static int32_t trade_amount_limit(int32_t resource, int32_t amount)
{
    static const uint8_t kind[21] = {0,2,1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,2,0,2,1};
    static const int32_t limit[3] = {10000, 30000, 15000};
    if (amount < 0) return 0;
    const int32_t l = (uint32_t)(resource - 10) <= 20u ? limit[kind[resource - 10]] : 15000;
    return amount > l ? l : amount;
}
void pharaoh_resource_settings_amount(const PharaohResourceSettingsActionContext *c)
{
    if (c->button_parameter == 1) --RESOURCE_SETTING(trade_amount_hundreds);
    else if (c->button_parameter == 0) ++RESOURCE_SETTING(trade_amount_hundreds);
    RESOURCE_SETTING(trade_amount_hundreds) = (int16_t)(trade_amount_limit(c->resource, RESOURCE_SETTING(trade_amount_hundreds) * 100) / 100);
}
void pharaoh_resource_settings_stockpile(const PharaohResourceSettingsActionContext *c)
{
    if (RESOURCE_SETTING(resource_stockpiled) != 0) RESOURCE_SETTING(resource_stockpiled) = 0;
    else {
        RESOURCE_SETTING(resource_stockpiled) = 1;
        if (RESOURCE_SETTING(trade_status) == 2 || RESOURCE_SETTING(trade_status) == 4) RESOURCE_SETTING(trade_status) = 0;
    }
    *c->redraw_requested = 1;
}
/* Complete C translation of Pharaoh.exe 0x005598F0: none, import, export in
   turn, skipping a direction the resource cannot trade; export clears the
   stockpile flag. */
void pharaoh_resource_settings_cycle_trade(const PharaohResourceSettingsActionContext *c)
{
    RESOURCE_SETTING(trade_status) = (int16_t)(RESOURCE_SETTING(trade_status) + 1);
    if (RESOURCE_SETTING(trade_status) >= 3) RESOURCE_SETTING(trade_status) = 0;
    if (RESOURCE_SETTING(trade_status) == 1 && !c->can_import(c->user_data, c->resource))
        RESOURCE_SETTING(trade_status) = 2;
    if (RESOURCE_SETTING(trade_status) != 2) return;
    if (!c->can_export(c->user_data, c->resource)) RESOURCE_SETTING(trade_status) = 0;
    RESOURCE_SETTING(resource_stockpiled) = 0;
}
#undef RESOURCE_SETTING
#undef PLAYER

void pharaoh_resource_advisor_select(const PharaohResourceSelectContext *c)
{
    const int32_t scroll = ((const PharaohScenarioPlayerRuntime *)(const void *)c->player)->resource_scroll;
    const int32_t resource = c->resource_list[scroll + c->button_parameter];
    *c->resource = resource;
    (void)c->trade_status_update(c->user_data, resource);
    *c->current_window = WindowResourceSettings;
    *c->redraw_requested = 1;
}

void pharaoh_resource_settings_return(const PharaohResourceSelectContext *c)
{
    c->enter_city(c->user_data);
    *c->redraw_requested = 1;
}
